#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=$(mktemp -d)
trap 'rm -rf -- "$dest"' EXIT
gcc -std=c11 -O2 -Wall -Wextra -Werror -Isrc -Dname_equal=counted_equal -c src/picker.c -o "$dest/picker.o"
gcc -std=c11 -O2 -Wall -Wextra -Werror -Isrc tests/count_draws.c src/catalog.c "$dest/picker.o" -o "$dest/test"
"$dest/test"
