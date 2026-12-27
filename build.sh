#!/bin/sh
# Builds AppRecipes.DoorGuard.asi and its test. The compilers of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.DoorGuard.asi door_guard.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -o test_door_guard.exe test_door_guard.c
