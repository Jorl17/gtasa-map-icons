# Map Icons

Icons on the radar and the map for shops that Rockstar Games did not make. They never get into the save file.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Map Icons/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.MapIcons.asi 1.0.0: icons on the map and the radar for shops that Rockstar Games did not make, in GTA San Andreas 1.0 US.

The icons are in the INI file next to this add-on, one per line:
    [Icons]
    Icon1=7, -2140.5, -2350.0, 30.6
The first number is the icon of the game (7 is the barber), and then the position. As with the other shops, the radar shows an icon
only when it is near.

The game writes its icons to the save file. We hide ours during that, so a save stays the same as without this add-on.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |
| `0x5D1520` | `SAVE_CALL` | in CGenericGameStorage::DoWorkSave: call CRadar::Save |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_map.c`, `test_map_icons.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
