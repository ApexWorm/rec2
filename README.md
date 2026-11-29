# Carmageddon 2, revisited

[![Discord Carmageddon server](https://badgen.net/badge/icon/discord?icon=discord&label)](https://discord.gg/f5StsuP)

This project attempts to document 1998's Carmageddon 2 by writing equivalent C code.

The goal is to create an implementation that works completely independent from the original game.

This will be done in two stages:
1. Matching the original: recreate the original executables as authentic as possible, duplicating as much as its behavior as possible, including bugs.
2. Add support for running the game on other platforms (desktop/mobile/console/...).
   We'd like rec2 to become the hub for all ports, so users don't have to hunt for ports in forks.

## Status

<a href="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_HW.html">
<img width="33%" src="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_HW.svg">
</a>
<a href="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_SW.html">
<img width="33%" src="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_SW.svg">
</a>
<a href="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_SW.html">
<img width="33%" src="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_CHEAT.svg">
</a>

## Requirements

- Carmageddon 2 game data (for sale at [gog.com](https://www.gog.com/en/game/carmageddon_2_carpocalypse_now) and [steam](https://store.steampowered.com/app/282030/Carmageddon_2_Carpocalypse_Now/))
- Visual C++ 5.0 SP3 (part of Visual Studio 97)

## Build requirements

- 32-bit x86 compiler:
  - MSVC 11.0 (Visual Studio 97 SP3) compiler for matching build, or
  - a modern MinGW or MSVC toolchain
- DirectX SDK: we need `ddraw`, `dinput`, `dsound` and `dxguid`.
  - MinGW provides these libraries out-of-the box
  - MSVC does not ship with a *DirectX SDK*: this [time-period correct version on archive.org](https://archive.org/details/MicrosoftDirectX7SDK) works perfect.
- [libtiff](https://libtiff.gitlab.io/libtiff/): this library is used to convert tiff images to BRender pixelmaps
- [zlib](https://zlib.net/): there is limited support for compressed textures

## Native Linux SDL3 build

Build the hardware edition as 32-bit x86. Install a C and C++ multilib
toolchain, CMake 3.25 or newer, Ninja, and 32-bit development packages for
SDL3 and SDL3_net 3.2.0 or newer. Both SDL packages are required with either
setting of `REC2_VENDORED`. If using system TIFF and zlib with
`REC2_VENDORED=OFF`, install their 32-bit development libraries too. Set
`SDL3_DIR` and `SDL3_net_DIR` to their respective 32-bit CMake package
directories if CMake cannot find them.

```sh
cmake -S . -B build/linux-i686 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/linux-i686.cmake \
  -DREC2_PLATFORM=SDL3 -DREC2_MATCHING=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build/linux-i686 --target rec2_hw
```

Passing both `-DCMAKE_C_FLAGS=-m32` and `-DCMAKE_CXX_FLAGS=-m32` selects the
same architecture without the toolchain file. The C++ flags also apply to
configure checks in the vendored TIFF project.

Use the original game installation as the working directory so that
`DATA/` is available. The SDL3 build links the `glrend` BRender driver
and needs a desktop OpenGL 2.1 context with framebuffer objects.
Standalone builds use the dummy cutscene backends. WAV sound effects
use SDL3 audio, and the GOG Ogg soundtrack currently has no decoder.

The Linux build and gameplay still need verification on a Linux host.

## Goals

- Exact same behavior as the original
- Matching binary
- Every single commit should compile and work: this enables `git-bisect` to search for regressions
- Get the game running on most platforms

## Target binaries

| Name         | version | Build timestamp     | size (bytes)    | Where to get?                                                                                                                                            |
|--------------|---------|---------------------|-----------------|----------------------------------------------------------------------------------------------------------------------------------------------------------|
| CARMA2_HW    | v1.02a  | 1998-11-30 18:25:11 | 2,680,320 bytes | [gog.com](https://www.gog.com/en/game/carmageddon_2_carpocalypse_now)/[steam](https://store.steampowered.com/app/282030/Carmageddon_2_Carpocalypse_Now/) |
| CARMA2_SW    | v1.02a  | 1998-11-30 19:02:21 | 2,656,768 bytes | [gog.com](https://www.gog.com/en/game/carmageddon_2_carpocalypse_now)/[steam](https://store.steampowered.com/app/282030/Carmageddon_2_Carpocalypse_Now/) |
| CARMA2_CHEAT | v1.01a  | 1998-11-07 18:35:26 | 2,714,112 bytes | [Road Reaction 2000](https://rr2000.cwaboard.co.uk/pc-files#c2)                                                                                          |

Checksums can be found in [`reccmp-project.yml`](/reccmp-project.yml)

## License

rec2 is licensed under the [MPL-2.0 (Mozilla Public License 2.0)](https://www.mozilla.org/en-US/MPL/)

Contributors are required to complete the steps shown in [CONTRIBUTING.md](/CONTRIBUTING.md#legal) .

## Credits

- [Stainles Games](https://www.stainlessgames.com/): the creators of the Carmageddon series
- The [Dethrace](https://github.com/dethrace-labs/dethrace/) project: Carmageddon 2 is a continuation of Carmageddon 1.
