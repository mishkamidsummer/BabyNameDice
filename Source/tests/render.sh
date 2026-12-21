#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=$(mktemp)
trap 'rm -f -- "$dest"' EXIT
gcc -Wall -Wextra -Werror -O2 -Isrc tests/render.c -l:libcairo.so.2 -l:libfreetype.so.6 -lm -o "$dest"
layouts=(DE EN EN_Themes DE_Twins EN_Twins {DE,EN}_{Triplets,Quads}_{1,2} {DE,EN}_{Puppy,Kitten,Puppies,Kittens})
if [[ -n "${CAS_REFERENCE:-}" ]]; then layouts+=(cas_EN cas_EN_Twins); fi
for lang in "${layouts[@]}"; do
    node -e 'const [size,items]=require("./layout_"+process.argv[1]+".json")
    console.log(...size)
    for (const [op,...arr] of items) {
        if (op=="text" && arr[0]=="")continue
        if (op=="text")arr.push(arr.shift())
        console.log(op,...arr.flat())
    }' "$lang" | "$dest" "Preview_${lang}.png"
done
