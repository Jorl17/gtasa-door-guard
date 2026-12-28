# Door Guard

Fixes a bug in which CJ goes through a door and ends up in an empty world that he cannot leave. This happens mostly with [Dynamic Locomotion](https://www.patreon.com/c/MrRealistic), when CJ climbs or vaults next to a door.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- Optional: [Dynamic Locomotion](https://www.patreon.com/c/MrRealistic), the build of 4 December 2026. We can end a climb at a door only in that build. The other corrections also work without it.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.DoorGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Door Guard`, and copy `AppRecipes.DoorGuard.asi` into it.
4. Start the game. Then open `AppRecipes.DoorGuard.log`, which is in the same folder. The line `1.0.0 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** A door to an interior does two things: it changes the number of the visible area, and it moves CJ into the room. When something else moves CJ out of the room at that moment, the game still shows only the area of the room, so he stands outdoors in an empty world.

[Dynamic Locomotion](https://www.patreon.com/c/MrRealistic) can cause this. While CJ climbs or vaults, his position is set in every frame, starting from the wall, even after a door has moved him.

**The fix.** When a door starts to move CJ, we end the climb. For all other causes, we compare his position after each frame with the two sides of the door that he used:

- When he is outdoors just after the door moved him, we put him in the room.
- When he is outdoors later, or after loading a save, we show the outdoors again, with the same steps that the game uses after CJ dies.
- When he falls out of the room, we load the room and put him back at the door. After the third time we put him outside.

In the log, there is a line for each time that we did something.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x4094B0` | `HIDE_OTHER_AREAS` | CStreaming::RemoveBuildingsNotInArea |
| `0x40EA10` | `LOAD_MODELS` | loads the requested models |
| `0x40EB70` | `LOAD_SCENE` | loads the map around a point |
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |
| `0x55FF20` | `STOP_ROOM_COLOURS` | called as a door that leads outdoors does |
| `0x96A720` | `DOORS` | CEntryExitManager::ms_entryExitStack |
| `0x96A7C4` | `DOOR_COUNT` | CEntryExitManager::ms_entryExitStackPosn |
| `0x96A7CC` | `DOOR_STATE` | not 0 while a door moves CJ |
| `0xB5F851` | `IN_CUTSCENE` | whether a cutscene is running |
| `0xB72914` | `AREA` | CGame::currArea, 0 outdoors |
| `0xB7CB84` | `GAME_TIME` | the time of the game in milliseconds |
| `0xB7CD98` | `PLAYER` | CWorld::Players[0].m_pPed |

### Offsets in DynamicLocomotion.asi of 4 December 2026

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0x634DC` | `CLIMB_STATE` | 0 when CJ does not jump, climb or land |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test uses the door of the trailer in Angel Pine and your own `DynamicLocomotion.asi`, which is loaded without running it:

    test_door_guard.exe <DynamicLocomotion.asi>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
