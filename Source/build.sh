#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
zig cc -target x86-windows-gnu -O2 -Wall -Wextra -Werror -fno-omit-frame-pointer -shared -s \
    src/baby_names.c src/dialog.c src/picker.c src/catalog.c src/sources.c \
    -luser32 -lkernel32 -lgdi32 -lcomctl32 -lcomdlg32 -lshell32 -ladvapi32 -o MishkaMidsummer_BabyNameDice_UC.asi
