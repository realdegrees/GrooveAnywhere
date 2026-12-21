![GrooveAnywhere](assets/banner.png)

# GrooveAnywhere

Dance to your headphones, to car radios and to shop and street speakers in GTA VI.

The game lets you dance near a radio you can switch on yourself, but not to the
music in your headphones, from a car, or from the speakers that are always on in
shops and on the street. With this mod the dance action is available there too.

- Works anywhere on foot while your headphones are playing.
- Works near any standing car with its radio on. The reach follows how loud it
  is outside the car: 25 m at full volume, less with a quiet radio, with doors
  and windows closed, or with the game's music volume turned down.
- Mods that raise the music volume past 100% extend the reach, up to 150%.
- Cars that are driving do not count unless you turn that on, see Settings.
- Works near the speakers that are always on in shops and on the street. The
  reach follows how loud the speaker is, and is halved through a shop wall.
- Radios you can switch on yourself are the game's own feature and are left alone.
- Grapple and weapon input keeps priority over dancing.

## Install

Needs [Vodka](https://github.com/skuza-oss/vodka) with
[VISE](https://github.com/letilav0/VISE) 0.7.1 or newer, game build 1.0.2.1.

1. Download `GrooveAnywhere.asi` from [Releases](https://github.com/realdegrees/GrooveAnywhere/releases).
2. Put it in the `plugins` folder next to `vodka.exe`.

To uninstall, delete the file and `GrooveAnywhere.ini`.

## Settings

On first start the mod creates `GrooveAnywhere.ini` next to itself. Changes
apply the next time the game starts.

- `include_moving_cars = false`: set to `true` to let cars that are driving
  count as music too, not only cars that are standing still.

## Build

Visual Studio 2022 or newer, CMake 3.24 or newer, and a VISE checkout for its SDK headers.

```powershell
cmake -S . -B build -A x64 -DVISE_SDK_INCLUDE_DIR=<path to VISE>/sdk/include
cmake --build build --config Release
```
