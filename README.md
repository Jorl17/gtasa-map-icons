# Map Icons

Shows icons on the radar and on the map at places that you choose, for example for a shop that a mod adds. The icons are never written to your save file.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.MapIcons.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Map Icons`, and copy `AppRecipes.MapIcons.asi` into it. Then make the text file `AppRecipes.MapIcons.ini` in the same folder, with your icons, see [Settings](#settings).
4. Start the game. Then open `AppRecipes.MapIcons.log`, which is in the same folder. The line `1.0.0 on, icons: 1.` means that the add-on works, with the number of your icons. Without any icon in the settings there is no log.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## Settings

This repository has no settings file, because the icons depend on your mods. Write them into `AppRecipes.MapIcons.ini` like this, one per line, with the names `Icon1` to `Icon32`:

    [Icons]
    Icon1=7, -2140.5, -2350.0, 30.6

The first number is the icon of the game, for example 7 for a barber. After it come the three coordinates of the place.

## How it works

**Showing the icons.** After each frame we check that all icons are there, because loading a save or starting a new game removes them. We add missing ones with the functions of the game, `CRadar::SetShortRangeCoordBlip` and `CRadar::SetBlipSprite`. As for the other shops, the radar shows an icon only when it is near.

**Saves.** The game writes its icons to the save file. We mark ours as unused while a save is written and put them back afterwards, so a save is the same as without this add-on. If we cannot change the place where the game saves the icons, we add none.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |
| `0x583920` | `ADD_ICON` | CRadar::SetShortRangeCoordBlip |
| `0x583D70` | `SET_SPRITE` | CRadar::SetBlipSprite |
| `0x5D1520` | `SAVE_CALL` | in CGenericGameStorage::DoWorkSave: call CRadar::Save |
| `0xBA86F0` | `TRACES` | the list of the 175 icons (CRadar::tRadarTrace) |

## Build and tests

Put the `bin` folder of llvm-mingw in `PATH` and run this in a shell such as Git Bash:

    sh build.sh

The test uses a copy of the icon list and needs no file of the game. It writes a settings file at the path that you give it:

    test_map_icons.exe <new file>

`test_map.c` is for an older version of the add-on and cannot be built with the current source.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
