# Door Guard

CJ no longer ends up outdoors while the game thinks that he is in a room.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- Optional: [Dynamic Locomotion](https://www.patreon.com/c/MrRealistic), the build of 4 December 2026. The part that ends a climb at a door is only for that build.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Door Guard/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.DoorGuard.asi 1.0.0: CJ is never outdoors while the game thinks he is in a room, in GTA San Andreas 1.0 US.

A door that leads into another area sets the number of the visible area and then moves CJ into the room. When something moves
him out again, the game still shows only that area, so he stands in an empty world that he cannot leave.

Dynamic Locomotion does this. While he climbs or vaults, it sets his position in every frame, from the wall where he started,
and it does not notice that a door moved him. We end the climb when a door starts to move him.

For every other cause, we compare his position with both sides of the door that he used, after each frame:
- Outdoors just after the door moved him: we put him in the room.
- Outdoors later, also after loading a save: we show the outdoors again, with the steps of the game after CJ dies.
- Falling out of the room: we load the room and put him back at its door. After three times we put him outside.

AppRecipes.DoorGuard.log, next to the .asi, contains each time that we did something.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_door_guard.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
