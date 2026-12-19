![GrooveAnywhere](assets/banner.png)

# GrooveAnywhere

Dance to your headphones in GTA VI.

The game lets you dance near a playing radio, but not to the music in your
headphones. With this mod the dance action is also available whenever your
headphones are playing.

- Works anywhere on foot while your headphones are playing.
- Dancing near radios is the game's own feature and is left alone.
- Grapple and weapon input keeps priority over dancing.

## Install

Needs [Vodka](https://github.com/skuza-oss/vodka) with
[VISE](https://github.com/letilav0/VISE) 0.7.1 or newer, game build 1.0.2.1.

1. Download `GrooveAnywhere.asi` from [Releases](https://github.com/realdegrees/GrooveAnywhere/releases).
2. Put it in the `plugins` folder next to `vodka.exe`.

To uninstall, delete the file.

## Build

Visual Studio 2022 or newer, CMake 3.24 or newer, and a VISE checkout for its SDK headers.

```powershell
cmake -S . -B build -A x64 -DVISE_SDK_INCLUDE_DIR=<path to VISE>/sdk/include
cmake --build build --config Release
```
