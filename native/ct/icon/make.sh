#!/bin/bash
# Makes the program's icon of the game's own picture of the Epoch, the face it has in the game's menus, out of
# assets/game.dat (tools/convert.py makes that): icon_phone.png, which fills its square, as phones cut an icon to their
# own shape, and icon.png of it, which has the rounded shape and the margin of a computer's icons. Needs python3 and
# rsvg-convert (librsvg).
set -euo pipefail
cd "$(dirname "$0")"

python3 - ../assets/game.dat icon_phone.png <<'EOP'
import struct
import sys
import zlib

BOTH_LANGUAGES, EPOCH, SIDE = 0, 24, 1024      # PICTURE_FACES + 7 in src/data/shell_tables.h

data = open(sys.argv[1], 'rb').read()
magic, form, _, count, _ = struct.unpack_from('<8s4I', data)
if magic.rstrip(b'\0') != b'CTDATA' or form != 2:
    sys.exit('make.sh: assets/game.dat is not the data of this program')
sections = {}
for n in range(count):
    name, language, _, _, at, size = struct.unpack_from('<40s5I', data, 24 + 60 * n)
    if language == BOTH_LANGUAGES:
        sections[name.rstrip(b'\0').decode()] = data[at:at + size]
start, end = struct.unpack_from('<2I', sections['touch_pictures.starts'], 4 * EPOCH)
picture = sections['touch_pictures'][start:end]
wide, high = picture[0], picture[1]
if wide != high:
    sys.exit('make.sh: picture %d is not a face' % EPOCH)
colours = []
for colour in struct.unpack_from('<16H', picture, 4):
    parts = (colour >> shift & 31 for shift in (0, 5, 10))
    colours.append(tuple(part << 3 | part >> 2 for part in parts))
dots = [[colours[dot] for dot in picture[36 + row * wide:36 + row * wide + wide]] for row in range(high)]


def shares(at):
    """The dots that one pixel lies on, each with how much of the pixel."""
    first, last = at * wide / SIDE, (at + 1) * wide / SIDE
    here, following = int(first), min(int(last), wide - 1)
    if here == following:
        return ((here, 1.0),)
    edge = (following - first) / (last - first)
    return ((here, edge), (following, 1 - edge))


across = [shares(x) for x in range(SIDE)]
rows = bytearray()
for y in range(SIDE):
    rows.append(0)
    for columns in across:
        for part in range(3):
            rows.append(round(sum(dots[row][column][part] * much * share
                                  for row, much in across[y] for column, share in columns)))


def chunk(kind, body):
    return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))


with open(sys.argv[2], 'wb') as out:
    out.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>2I5B', SIDE, SIDE, 8, 2, 0, 0, 0))
              + chunk(b'IDAT', zlib.compress(bytes(rows), 9)) + chunk(b'IEND', b''))
EOP

{
    printf '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 1024 1024">'
    printf '<clipPath id="tile"><rect x="100" y="100" width="824" height="824" rx="185"/></clipPath>'
    printf '<image x="100" y="100" width="824" height="824" clip-path="url(#tile)" xlink:href="data:image/png;base64,'
    base64 < icon_phone.png | tr -d '\n'
    printf '"/></svg>'
} | rsvg-convert --unlimited -w 1024 -h 1024 -o icon.png
