#!/bin/sh
# compare.sh TREE MADE US-ROM JAPANESE-ROM WORK: whether game.dat in MADE, by the Builder's converter (data_main.c), is what
# TREE/native/ct/tools/convert.py makes of the same ROMs. That takes two minutes, so what it made stays in WORK, and is made
# again only when a file it is made with has changed.
set -eu
TREE=$1 MADE=$2 US=$3 JP=$4 WORK=$5
IS=$(cd "$TREE/native/ct" && find tools/convert.py tools/convert src/data -type f ! -name '*.pyc' | LC_ALL=C sort | while IFS= read -r f; do
         md5 -r "$f"; done | md5 -q)
if [ ! -f "$WORK/of" ] || [ "$(cat "$WORK/of")" != "$IS" ]; then
    rm -rf "${WORK:?}"
    mkdir -p "$WORK/native/ct/src" "$WORK/native/ct/assets" "$WORK/references"
    cp -R "$TREE/native/ct/tools" "$WORK/native/ct/"
    cp -R "$TREE/native/ct/src/data" "$WORK/native/ct/src/"
    ln -s "$US" "$WORK/references/Chrono Trigger (USA).sfc"
    ln -s "$JP" "$WORK/references/Chrono Trigger (Japan).sfc"
    (cd "$WORK" && PYTHONDONTWRITEBYTECODE=1 python3 native/ct/tools/convert.py) >/dev/null
    echo "$IS" > "$WORK/of"
fi
cmp "$MADE/game.dat" "$WORK/native/ct/assets/game.dat" || { echo "compare.sh: the two converters differ" >&2; exit 1; }
echo "game.dat: as convert.py makes it"
