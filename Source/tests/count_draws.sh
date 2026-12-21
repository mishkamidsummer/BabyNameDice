#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=$(mktemp -d)
trap 'rm -rf -- "$dest"' EXIT
source_dir="${1:-src}"
gcc -std=c11 -O2 -Wall -Wextra -Werror -I"$source_dir" -Dname_equal=counted_equal -c "$source_dir/picker.c" -o "$dest/picker.o"
gcc -std=c11 -O2 -Wall -Wextra -Werror -I"$source_dir" tests/count_draws.c "$source_dir/catalog.c" "$dest/picker.o" -o "$dest/test"
"$dest/test"
