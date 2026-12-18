![GrooveAnywhere](assets/banner.png)

# GrooveAnywhere

Dance anywhere there is music in GTA VI.

The game only lets you dance in clubs. With this mod the dance action is
available whenever you have headphones on or stand near a playing radio.

- Works with headphones and with radios in the world.
- Vehicle radios not supported.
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
