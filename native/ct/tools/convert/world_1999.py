"""world_1999.py: the land around the map of the year 1999. No part itself: world_map.py calls `whole_map`.

The scenes of 1999 are the only place where its world is seen, and only what the console's screen showed of it was
drawn: 37 columns of the map's 96, which end in the middle of the land. A wide window shows what is beside them. In the
west the coast and the woods are those of the year 1000, of which 1999 took its land: the two maps meet without a seam.
In the east the land of 1000 lies otherwise; there it has a coast and islands of its own, put together from the same
tiles, only side by side as they are in the two maps.
"""
from convert import pictures

WIDE, HIGH, BIG = 96, 64, 256           # big tiles: a map, a set of them for one layer
FIRST_ROW, ROWS = 2, 35                 # that are drawn
WEST, EAST = 14, 50                     # the columns up to this one are missing, and from this one on
OLD, NEW = 0, 7                         # the worlds of 1000 and 1999
OLD_MAP, NEW_MAP = 0, 2                 # and which of the maps they have
SEA = (0, 205)                          # deep water: the big tiles of both layers
# four places where 1000 has a tile that 1999 has not, and one like it
INSTEAD = {(13, 6): (70, 19), (9, 10): (0, 97), (8, 15): (0, 96), (13, 36): (0, 8)}
# 17 columns from EAST on, for each the big tiles of layers 1 and 2; beyond them is the deep sea
COAST = """
00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00dd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
000700dc00dd00dd00dd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
0007000700070007000700dc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00070007000700070007000700dc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
000300050006000700070007000700cc00cd00cd00dd00dd00dd00cd00cd00cd00cd
004300360037000700070007000700dc00dd00de00070007000700dc00cd00cd00cd
0041004600070007000700070007000700070007000700070007000700dc00cd00cd
00070007000200030004000400040005001700070007000700070007000700dc00cd
00070030006e004300230023003500360037000700022504000500060007000700cc
00be0007007f002100230013002600460007002025213535003600370007000700cc
00ce0007003000310039004300360027000700113512002600460007000700bc00cd
00de000700070041004900530046000700300042003200260027000700bc00cd00cd
000700070007000700070007000700070007007f002100260037000700dc00dd00cd
0004240500070007000700bc00be00070007002000210026003700070007000700cc
0076341500160007000700cc00ce00070007003000310036003700070007000700cc
0686002300260027000700dc00ce00070007000700410046000700070007000700cc
16790022002600270007000700cc00be00070007000700070007000700bc00bd00cd
64990023001500160017000700cc00cd00bd00bd00bd00bd00bd00bd00cd00cd00cd
12a40022003500360037000700dc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
259900350067004600070007000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd
353500450055000700070007000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd
00450055000700070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
0057000700070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
000700070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
00070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
0007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd
""".split()


def big_tiles(record, blocks, big, colours):
    """The picture of each big tile of a world: for both layers its 256 dots, each a colour or None."""
    tiles = b''.join(pictures.tiles(blocks[n], 4)[:8192].ljust(8192, b'\0') if n < len(blocks) else bytes(8192)
                     for n in record[:7])
    out = []
    for number in range(2 * BIG):
        dots = []
        for cell in big[number * 4:number * 4 + 4]:
            flip = (7 if cell & 0x4000 else 0) | (56 if cell & 0x8000 else 0)
            tile = tiles[(cell & 0x3FF) * 64:][:64].ljust(64, b'\0')
            dots.append(tuple(colours[(cell >> 10 & 7) * 16 + tile[at ^ flip]] if tile[at ^ flip] else None
                              for at in range(64)))
        out.append(tuple(dots))
    return out


def whole_map(maps, looks):
    """The map of 1999 with its land around it. `looks`: big_tiles() of the worlds of 1000 and of 1999."""
    old, out = maps[OLD_MAP], bytearray(maps[NEW_MAP])
    number = {}
    for one in reversed(range(2 * BIG)):
        number[one // BIG, looks[1][one]] = one % BIG
    cells = {}
    for y in range(FIRST_ROW, FIRST_ROW + ROWS):
        for x in range(WEST):
            at = y * WIDE + x
            cells[x, y] = INSTEAD.get((x, y)) or tuple(
                number[layer, looks[0][layer * BIG + old[layer * WIDE * HIGH + at]]] for layer in range(2))
        row = bytes.fromhex(COAST[y - FIRST_ROW])
        for x in range(EAST, WIDE):
            at = 2 * (x - EAST)
            cells[x, y] = tuple(row[at:at + 2]) if at < len(row) else SEA
    for (x, y), both in cells.items():
        for layer in range(2):
            out[layer * WIDE * HIGH + y * WIDE + x] = both[layer]
    return bytes(out)
