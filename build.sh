#!/bin/sh
# Builds AppRecipes.MapIcons.asi and its test. The compilers of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.MapIcons.asi map_icons.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -o test_map_icons.exe test_map_icons.c
