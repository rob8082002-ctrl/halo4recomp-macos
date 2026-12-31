"""Build the Requiem tracer correction from a user's own warm shader cache."""
import argparse
import pathlib
import struct
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("upstream", type=pathlib.Path)
parser.add_argument("cache", type=pathlib.Path)
parser.add_argument("output", type=pathlib.Path)
args = parser.parse_args()
shader = "93D8BBFE33EBD208"
raw = (args.cache / (shader + ".xsh")).read_bytes()
if len(raw) < 184 or raw[:4] != b"XSH1":
    raise SystemExit("Missing XSH1 header")
version, = struct.unpack_from("<I", raw, 4)
identity, = struct.unpack_from("<Q", raw, 16)
size, = struct.unpack_from("<I", raw, 36)
if version != 30 or identity != int(shader, 16) or len(raw) != 184 + size:
    raise SystemExit("Unsupported shader cache entry")
smol = args.upstream / "third_party/rexglue/thirdparty/smol-v/source"
args.output.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(dir=args.output) as temp:
    tmp = pathlib.Path(temp)
    source = tmp / "decoder.cpp"
    source.write_text(r'''
#include <fstream>
#include <vector>
#include <smolv.h>
int main(int argc, char** argv) {
    std::ifstream file(argv[1], std::ios::binary);
    file.seekg(184);
    std::vector<char> data((std::istreambuf_iterator<char>(file)), {});
    const auto size = smolv::GetDecodedBufferSize(data.data(), data.size());
    if (!size || size > 16*1024*1024) return 1;
    std::vector<char> result(size);
    if (!smolv::Decode(data.data(), data.size(), result.data(), result.size())) return 1;
    std::ofstream out(argv[2], std::ios::binary);
    return out.write(result.data(), result.size()) ? 0 : 1;
}
''')
    def run(*cmd):
        subprocess.run(cmd, check=True)
    run("c++", "-std=c++17", "-I", smol, source, smol / "smolv.cpp", "-o", tmp / "decode")
    run(tmp / "decode", args.cache / (shader + ".xsh"), tmp / "original.spv")
    run("spirv-dis", "--raw-id", tmp / "original.spv", "-o", tmp / "source.asm")
    assembly = (tmp / "source.asm").read_text()
    anchor = "OpStore %518 %5149"
    if assembly.count(anchor) != 1 or "%5149 = OpExtInst %240 %1 NMax %5146 %5148" not in assembly:
        raise SystemExit("Unexpected shader layout")
    # The expired ribbon branch broadcasts vc32.x. A NaN must not become
    # a finite off-screen point connected to the remaining strip.
    assembly = assembly.replace(anchor, """%expired = OpIsNan %256 %5149
%culled = OpSelect %240 %expired %244 %5149
OpStore %518 %culled""")
    (tmp / "patched.asm").write_text(assembly)
    run("spirv-as", "--preserve-numeric-ids", "--target-env", "spv1.0",
        tmp / "patched.asm", "-o", tmp / "patched.spv")
    run("spirv-val", "--target-env", "vulkan1.2", tmp / "patched.spv")
    (tmp / "patched.spv").replace(args.output / (shader + ".vs.spv"))
