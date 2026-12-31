# Halo 4 for iPhone — experimental 1.2.0 build 6

The first mission was completed on an iPhone with a controller and English audio. Build 6 includes the Requiem water, ripple, spray and tracer corrections. The iPhone build launched and the tester confirmed the graphics improvement. This is a development build, not a packaged game. The temporary tap-to-Y shortcut and diagnostic logging are enabled. No iPad test yet.

Use the upstream revision in README.md. Apply halo4-ios.patch followed by requiem-ios.patch to a clean checkout. Use the iOS pair only. Keep ios_main.cpp and Info.plist beside the checkout and the supplied CMakeLists.txt in a sibling guest directory. Use the Mac build instructions to generate local PPC code and warm the shader cache. The iOS build has no runtime DXC compiler. Missing shaders may cause missing graphics.

From the checkout, with Xcode 27.3, CMake, Ninja, SDL3 source (tested 3.5.0) and MoltenVK 1.4.2 (set SDL and MVK to absolute paths, MVK containing static/MoltenVK.xcframework):

```sh
git apply --check ../halo4-ios.patch
git apply ../halo4-ios.patch
git apply --check ../requiem-ios.patch
git apply ../requiem-ios.patch
python3 -I tools/shaders.py empty halo4
root=$PWD
w=$(dirname "$root")
mkdir -p "$w/ffmpeg"
(
cd "$w/ffmpeg"
ln -s "$root/third_party/xenia-gpu/third_party/FFmpeg" src
sh src/configure --target-os=darwin --arch=arm64 --enable-cross-compile --cc=clang --sysroot="$(xcrun --sdk iphoneos --show-sdk-path)" --extra-cflags='-target arm64-apple-ios17.0' --extra-ldflags='-target arm64-apple-ios17.0' --disable-everything --disable-programs --disable-doc --disable-network --disable-autodetect --disable-asm --disable-debug --enable-decoder=xmaframes --disable-avformat --disable-avdevice --disable-avfilter --disable-swresample --disable-swscale
make -j3 libavcodec/libavcodec.a libavutil/libavutil.a 'SRC_PATH=src' 'VERSION_SH=sh src/ffbuild/version.sh'
)
cmake -G Ninja -S ../guest -B ../guest-build -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0 -DPPC="$root/games/halo4/ppc" -DUPSTREAM="$root"
ninja -C ../guest-build -j4 halo_guest
cmake -G Ninja -S . -B ../native -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=18.0 -DCMAKE_BUILD_TYPE=Release -DSDL_STATIC=ON -DSDL_SHARED=OFF -DXPORT_GAME=halo4 -DHALO_MAC_FFMPEG="$w/ffmpeg" -DHALO_SDL="$SDL" -DHALO_MVK="$MVK" -DHALO_GUEST="$w/guest-build" -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG'
ninja -C ../native -j4 xport
```

Before signing, generate the patch from your locally warmed Mac shader cache. Run from the upstream checkout, substituting the actual cache path.

```sh
python3 ../make-tracer.py "$PWD" "/path/to/warmed/shaders" "../native/halo4.app/patch"
```

The app loads the generated shader from its bundle. Sign ../native/halo4.app with your own development profile and bundle ID. The private icon is omitted. Install via USB. Copy your own extracted Latin America Disc 1 files into Documents/game, with the World Disc 1 English(US) sound packs in game/sound/English(US) and **Prologue_60.bik in game/bink/English(US)**. Without the prologue, starting a campaign can leave a black screen. Use real files, not Mac symlinks. Copy the warmed Mac .xsh files into Documents/shaders. Saves live in Documents/profile. The standalone recipe has not been independently rebuilt from scratch.
