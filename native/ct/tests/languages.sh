#!/bin/sh
# Run from native/ct, with assets/game.dat there. The engine is only asked for its header.
set -eu
engine=${NSHVC_ROOT:-../../../nativeshvc}
out=$(mktemp -d)
trap 'rm -f "$out/languages"; rmdir "$out"' EXIT
cc -std=gnu11 -O1 -Wall -Wextra -Isrc -I"$engine/include" tests/languages.c src/data/*.c src/system/print.c \
    src/world/text_codes.c src/world/text_digits.c src/world/text_inserts.c src/world/text_reader.c src/world/text_start.c \
    -o "$out/languages"
cd assets
"$out/languages"
