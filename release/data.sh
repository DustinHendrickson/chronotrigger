#!/bin/sh
# data.sh TREE OUT: what a release needs so that its setup can make the game's data of the player's own copies, and none of
# that data itself (native/ct/setup):
#
#   OUT/field_side_patches.c   the hand-made places beside the maps (native/ct/setup/convert/patches.py)
#   OUT/restored_recipe.c      the restored script, as what to take from the player's cartridges and what is ours
#                              (native/ct/tools/convert/restored/recipe.py)
#   OUT/sums.h                 the MD5 of game.dat, with the restored script and without: the setup checks its own by them
#   OUT/made/                  both game.dat, for the tests and for check_payload.py. They are never packed
#
# The setup's converter makes them here, from the ROMs in TREE's references, and what it made is compared with what the
# Python one (native/ct/tools/convert.py) makes: that takes two minutes, so it is kept in OUT, and made again only when a
# file it is made with has changed.
#   env: CT_REFERENCES   the folder with the ROMs (default: TREE/references)
#        CT_PYTHON_DAT   a game.dat of convert.py's that is known to be of this TREE, to compare with instead
set -eu
TREE=$(cd "$1" && pwd)
mkdir -p "$2"
OUT=$(cd "$2" && pwd)
REF=${CT_REFERENCES:-$TREE/references}
US="$REF/Chrono Trigger (USA).sfc" JP="$REF/Chrono Trigger (Japan).sfc" DS="$REF/Chrono Trigger (USA) (En,Fr).nds"
CT=$TREE/native/ct
export PYTHONDONTWRITEBYTECODE=1
for f in "$US" "$JP" "$DS"; do [ -f "$f" ] || { echo "data.sh: $f is not there" >&2; exit 1; }; done
IS=$({ cat "$0"; cd "$CT" && find setup/convert setup/files.[ch] setup/md5.c setup/tools tools/convert.py tools/convert localization src/data \
       -type f ! -name '*.pyc' | LC_ALL=C sort | while IFS= read -r f; do echo "$f"; cat "$f"; done; } | md5 -q)
if [ -f "$OUT/of" ] && [ "$(cat "$OUT/of")" = "$IS" ]; then
    echo "the data's recipes: as they were"
    exit 0
fi
rm -rf "$OUT/of" "$OUT/o" "$OUT/made"
mkdir -p "$OUT/o" "$OUT/made"
python3 "$CT/setup/convert/patches.py" "$OUT/field_side_patches.c"

build() {
    rm -f "$OUT"/o/*.o
    for f in "$CT"/setup/convert/*.c "$CT/setup/files.c" "$CT/setup/md5.c" "$CT/setup/tools/data_main.c" "$OUT/field_side_patches.c" \
             "$OUT/restored_recipe.c"; do
        printf '%s\0%s\0' "$f" "$OUT/o/$(basename "$f" .c).o"
    done | xargs -0 -P 3 -n 2 sh -c 'clang -std=gnu11 -O2 -ffp-contract=off -fno-tree-vectorize -fno-tree-slp-vectorize \
        -I"$0/src" -I"$0/setup/convert" -c "$1" -o "$2"' "$CT"
    clang "$OUT"/o/*.o -o "$OUT/o/data" -lm
}
# first with an empty recipe, for the American version's sections that the real one takes from
printf '#include "restored.h"\nconst u8 restored_recipe[] = { 0, 0 };\nconst size_t restored_recipe_bytes = 2;\n' > "$OUT/restored_recipe.c"
build
PLAIN=$("$OUT/o/data" "$US" "$JP" - "$OUT/made/game.dat")
python3 - "$CT" "$REF" "$OUT" <<'PY'
import sys
ct, references, out = sys.argv[1:]
sys.path.insert(0, ct + '/tools')
from convert import cartridge
from convert.restored import ds, recipe
import os
for one in (cartridge, ds):
    if hasattr(one, 'PATH'):
        one.PATH = os.path.join(references, one.FILE)
recipe.ds.DsCartridge.__init__.__defaults__ = (os.path.join(references, ds.FILE),)
cartridge.ROOT = os.path.dirname(os.path.abspath(references)) if os.path.basename(references) == 'references' else cartridge.ROOT
recipe.main(out + '/made/game.dat', out + '/restored_recipe.c')
PY
build
RESTORED=$("$OUT/o/data" "$US" "$JP" "$DS" "$OUT/made/game-restored.dat")
printf '#define GAME_MD5 "%s"\n#define GAME_RESTORED_MD5 "%s"\n' "${PLAIN%% *}" "$(echo "$RESTORED" | head -1 | cut -d' ' -f1)" > "$OUT/sums.h"
KEPT=$(echo "$RESTORED" | sed -n '2s/ .*//p')
grep -q "DS_TEXTS_MD5 \"$KEPT\"" "$CT/setup/setup.c" || { echo "data.sh: setup.c has another DS_TEXTS_MD5 than $KEPT" >&2; exit 1; }

if [ -z "${CT_PYTHON_DAT:-}" ]; then
    W=$OUT/python
    rm -rf "$W"
    mkdir -p "$W/native/ct/src" "$W/native/ct/assets" "$W/references"
    cp -R "$CT/tools" "$CT/localization" "$W/native/ct/"
    cp -R "$CT/src/data" "$W/native/ct/src/"
    for f in "$US" "$JP" "$DS"; do ln -s "$f" "$W/references/"; done
    echo "data.sh: the Python converter, to compare with"
    (cd "$W" && python3 native/ct/tools/convert.py) >/dev/null
    CT_PYTHON_DAT=$W/native/ct/assets/game.dat
fi
cmp "$OUT/made/game-restored.dat" "$CT_PYTHON_DAT" || { echo "data.sh: the two converters differ" >&2; exit 1; }
rm -rf "$OUT/o" "$OUT/python"
echo "$IS" > "$OUT/of"
echo "the data's recipes: made, and game.dat is as convert.py makes it"
