# Halo 4 on Apple Silicon

Experimental macOS source patch for [Jauidev/halo4recomp v1.2.0](https://github.com/Jauidev/halo4recomp/tree/a21711a53fff036a37645ea3bed77b1f98f9ab79). This is an unofficial port, not a game distribution. No game files, saves, binaries or generated guest code are provided. The patch follows the upstream GPLv3 license; bundled upstream dependencies retain their own licenses.

On an M4 Mac, a controller playthrough reached the second mission and resumed from an existing checkpoint with English audio. Known issues include rendering glitches and audio gaps during loading. This is a windowed build, not an installer. The patch includes startup diagnostics, a Metal renderer, SDL3 input and stereo output, and Xenia's XMA decoder. The Mac renderer retains some buffers until shutdown to avoid premature GPU releases, which can increase memory usage.

## Build

Use a clean Apple Silicon checkout, Xcode command-line tools, Python 3 and Homebrew under /opt/homebrew. Install CMake, Ninja, SDL3, Vulkan headers, Vulkan loader and MoltenVK. The build uses the upstream DXC library and its customized FFmpeg, not system FFmpeg.

```sh
brew install cmake ninja sdl3 vulkan-headers vulkan-loader molten-vk
git clone https://github.com/Jauidev/halo4recomp.git
cd halo4recomp
git checkout --detach a21711a53fff036a37645ea3bed77b1f98f9ab79
git apply --check ../halo4-macos.patch
git apply ../halo4-macos.patch
```

Use your own extracted Xbox 360 Disc 1 game directory. The tested executable is from Latin America Disc 1, media ID 21F53396, version 1A. The script checks its SHA-256. For English voices, use a separate local directory containing this disc's files with the US soundbank.pck and soundstream.pck from World Disc 1 in sound/English(US). In that separate directory only, point sound/Spanish(Mexico) at English(US) for the fallback lookup. Keep the original data intact. The World executable is not interchangeable.

```sh
bash tools/halo4-macos.sh build "/absolute/path/to/game-directory"
bash tools/halo4-macos.sh play "/absolute/path/to/game-directory"
```

The build script is for a fresh checkout. It generates local code and compiles the custom decoder. Use a controller and press Start. The default language is English. Saves are under work/halo4-mac/profile. Do not commit your local data. The first launch can pause while shaders compile. The standalone build recipe has not been validated end to end on a second machine.
