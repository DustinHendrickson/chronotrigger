"""field_side_rooms.py: the maps that have many rooms, with dark between them (src/field/map_rooms.c). A wide picture
shows the one that the party is in, and the dark round it. And the rooms whose walls run on past the place's edge: how
they end there.
"""
import struct

from . import field_side_leaves

LAYERS, NO_SET = 3, 0xFF

# By places: a tile of the dark, and the rooms. A room has one or more parts: the first and the last column, the first
# row and how many rows.
ROOMS = (
    ((0x047,), (32, 0), (((7, 29, 0, 22),), ((37, 59, 0, 22),), ((7, 29, 22, 22),), ((37, 59, 22, 22),),
                         ((7, 35, 44, 20),), ((43, 52, 44, 20),))),
    ((0x048,), (52, 0), (((8, 47, 0, 21),), ((55, 63, 0, 21),), ((8, 25, 21, 27),), ((34, 51, 21, 27),))),
    ((0x196,), (0, 0), (((8, 24, 0, 21),), ((30, 46, 0, 21),), ((8, 24, 21, 21),), ((30, 46, 21, 21),),
                        ((8, 24, 42, 22),), ((30, 46, 42, 22),))),
    ((0x197,), (24, 17), (((2, 17, 0, 32),), ((30, 45, 0, 32),), ((0, 47, 32, 32),))),
    ((0x1E2, 0x1E3, 0x1E4, 0x1E5), (0, 0), (
        ((3, 12, 0, 17),), ((19, 28, 0, 17),), ((33, 46, 0, 17),), ((49, 62, 0, 17),),
        ((1, 14, 17, 16),), ((17, 30, 17, 16),), ((37, 42, 17, 16),), ((53, 58, 17, 16),),
        ((2, 12, 33, 31),), ((19, 30, 33, 31),))),
    ((0x0F9,), (34, 63), (((32, 47, 46, 18),),)),
    ((0x00E,), (16, 14), (((32, 47, 0, 16),),)),
    ((0x044,), (30, 14), (((32, 63, 0, 33),),)),
    ((0x0B4,), (51, 10), (((32, 50, 0, 25),),)),
    ((0x114,), (0, 0), (((17, 30, 0, 16),),)),   # beside it the map keeps a thin line at the original screen's edge
    ((0x10C,), (24, 22), (((0, 22, 0, 48), (22, 47, 35, 13), (35, 47, 27, 8), (25, 34, 25, 10)), ((26, 47, 0, 16),))),
    ((0x0EC,), (2, 40), (((0, 47, 0, 44), (4, 47, 44, 4)),)),   # all but the pieces of a door in its corner
    ((0x015, 0x026, 0x04F, 0x078), (2, 20), (
        ((21, 42, 0, 35),), ((53, 63, 0, 13),), ((7, 55, 35, 29), (7, 19, 28, 7), (43, 55, 28, 7)))),
)
KEEP_SIDES = 0x0EC, 0x10C, 0x197        # a map as wide as this has something of its own past its edges as well
WITHOUT_SIDES = {place for places, _, _ in ROOMS for place in places} - set(KEEP_SIDES)


def column_of(layout, column, row, at, first, rows):
    """Patches: one tile again and again, down a column."""
    return ''.join('%d,%d,%d,%d,%d,1,1; ' % (layout, column, row, at, first + n) for n in range(rows))


# Like SIDES in field_side_patches.py, but the pieces stay as they are laid.
SIDES = (
    # The outline of the hall, and the round windows in it, as the game has them on its other halls.
    ((0x143,), '12', 32, 47, 16, 32, 18, (9, 0, 28),
     column_of(9, 1, 29, 31, 16, 7) + column_of(9, 14, 29, 48, 16, 7) + '9,0,31,30,23,2,12; 9,14,31,48,23,2,12'),
    ((0x13F,), '12', 48, 63, 15, 49, 18, (9, 0, 28),
     column_of(9, 1, 29, 47, 15, 6) + column_of(9, 14, 29, 64, 15, 6) + '9,0,31,46,21,2,12; 9,14,31,64,21,2,12'),
    # The rail round the room, that closes its open corners.
    ((0x194,), '12', 0, 15, 0, 32, 18, (179, 0, 0),
     column_of(179, 0, 22, -1, 8, 16) + column_of(179, 15, 22, 16, 8, 16)),
    # The walls of the shaft end outside as they do inside: a column of panels with its pipe, and a slope into the dark.
    ((0x134,), '1', 0, 15, 0, 48, 18, (3, 4, 46),
     '3,13,8,-1,0,1,38; 3,13,2,-1,38,1,10; 3,12,5,-2,0,1,1; 3,12,9,-2,1,1,37; 3,12,9,-2,38,1,10; '
     '3,2,0,16,0,1,48; 3,3,0,17,0,1,48'),
    ((0x134,), '2', 0, 15, 0, 32, 18, (3, 0, 0), ''),
    # The cave's rock ends unevenly.
    ((0x133,), '12', 0, 15, 0, 14, 18, (113, 5, 4),
     '39,22,14,16,0,1,1; 89,62,47,16,1,1,1; 89,62,48,16,2,1,1; 39,21,26,16,3,1,1; 116,45,20,16,4,1,1; '
     '56,40,62,16,5,1,1; 89,36,11,16,6,1,1; 56,42,46,16,7,1,1; 39,58,33,16,8,1,1; 43,27,10,16,9,1,1; '
     '151,15,10,16,10,1,1; 89,30,9,16,11,1,1; 116,20,6,16,12,1,1; 89,17,18,16,13,1,1; 39,26,9,-1,0,1,1; '
     '89,46,28,-1,1,1,1; 150,34,54,-1,2,1,1; 89,7,10,-1,3,1,1; 89,7,11,-1,4,1,1; 39,28,27,-1,5,1,1; '
     '89,10,16,-1,6,1,1; 116,27,12,-1,7,1,1; 138,3,0,-1,8,1,1; 150,51,19,-1,9,1,1; 56,3,57,-1,10,1,1; '
     '56,38,61,-1,11,1,1; 39,12,28,-1,12,1,1; 89,47,56,-1,13,1,1'),
    # The arches to both sides go on as they do in the hall: each three columns further out and a row nearer.
    ((0x1C9,), '12', 0, 15, 0, 48, 18, (21, 9, 24),
     '21,1,2,-2,3,2,10; 21,13,2,16,3,1,10; '
     + '; '.join('21,1,2,%d,%d,3,10; 21,11,2,%d,%d,3,10' % (1 - 3 * n, 2 + n, 11 + 3 * n, 2 + n) for n in range(2, 7))),
    # The stairs go on up.
    ((0x19A,), '12', 0, 25, 0, 16, 13, (173, 20, 11), '173,22,4,26,0,4,8'),
    # What the map's left edge has only the half of has its other half too (OTHER_HALVES).
    ((0x10C,), '12', 0, 47, 0, 48, 3, (134, 24, 22), column_of(134, 0, 24, -3, 24, 1) + '134,0,24,-2,24,1,1; '
     '134,0,24,-1,24,1,1'),
    # The top of the wall ends in a corner, as the one next door does.
    ((0x0ED,), '12', 0, 31, 0, 32, 10, (129, 24, 9), '128,6,36,32,18,1,12; 128,6,39,32,30,1,2'),
    # One more frame, and it has both its ends.
    ((0x086,), '12', 46, 63, 0, 16, 17, (0, 0, 0), '0,1,0,37,0,8,16; 0,13,0,45,0,1,16'),
)
AS_LAID = {place for places, *_ in SIDES for place in places}

# Tiles turned left to right: the first column that is taken, its row, where the last of them comes to stand, columns
# and rows.
OTHER_HALVES = (
    ((0x10C,), ((0, 25, -2, 25, 2, 14),)),
)


def corner(turned):
    """The back wall of the hall of 0x142 goes on down to the side as it begins to: one arch after the other, each two
    tiles further down, and the edge of the floor below them. For each tile of ten columns: layer, the map's tile that
    it is like, and where it is."""
    wide, deep = 10, 18
    path = 4, 5                         # where one of the ways over the light begins at the edge
    for n in range(wide):
        column = -1 - n if turned else 32 + n
        arch, down = (1 - n % 2 if turned else 30 + n % 2), n // 2 * 2 + 2
        edge, below = 2 if turned else 30, n + 1
        first = 3 if turned else 4      # the row above the floor's edge where the tiles of that column begin
        for row in range(deep):
            if row < down:
                yield 0, 31, 0, column, row
            elif row - down < 7:
                yield 0, arch, row - down, column, row
            else:
                yield 0, 28, 6, column, row
            like = row - below
            if like < first + 1:
                yield 1, 28, 4, column, row
            elif n in path and like > first + 1:
                yield 1, (28 if n == path[0] else 27) if turned else 3 + n - path[0], 16 + row % 8, column, row
            else:
                yield 1, edge, min(like, 7 if turned else 8), column, row


# Two ends of the drain: the walls that stood open past the map's edge.
DRAIN = ('13,24,-1,25,1,3; 13,24,-1,36,1,8; 13,26,-1,44,1,4; '
         '46,8,48,8,1,1; 2,37,48,9,1,6; 2,37,48,15,1,3; 2,28,48,18,1,1; 1,29,48,19,1,6; '
         '25,42,49,8,1,6; 6,37,49,14,1,4; 6,28,49,18,1,5; 10,43,49,23,1,2')


def put(side, place):
    """Tiles of the place's own map, laid when all else is done."""
    if place == 0x1B4 and 0 in side.layers:
        field_side_leaves.thicket(side)
    if place == 0x008 and 0 in side.layers:
        field_side_leaves.hedge(side)
    if place in field_side_leaves.GROVES and 0 in side.layers:
        field_side_leaves.meadows(side)
    tiles = [(layer, *tile) for turned in (True, False) for layer, *tile in corner(turned)] if place == 0x142 else []
    if place == 0x0EC:
        for patch in DRAIN.split(';'):
            from_x, from_y, to_x, to_y, wide, high = (int(n) for n in patch.split(','))
            tiles += [(layer, from_x + x, from_y + y, to_x + x, to_y + y) for layer in range(2) for y in range(high)
                      for x in range(wide)]
    for layer, from_x, from_y, column, row in tiles:
        side.mended[layer, column, row] = side.look_of(layer, (side.layout, from_x, from_y))
    for places, patches in OTHER_HALVES:
        for from_x, from_y, to_x, to_y, wide, high in patches if place in places else ():
            for layer, y, x in ((layer, y, x) for layer in side.layers for y in range(high) for x in range(wide)):
                look = side.look_of(layer, (side.layout, from_x + x, from_y + y))
                there = layer, to_x + wide - 1 - x, to_y + y
                side.mended[there] = type(look)([line[::-1] for line in look.dots], [
                    (tile, palette, high_up, not across, down)
                    for tile, palette, high_up, across, down in (look.cells[n] for n in (1, 0, 3, 2))])


def records(maps, places):
    """The parts of each place's rooms, as the game reads them."""
    blocks = [b''] * places
    for of, (column, row), rooms in ROOMS:
        for place in of:
            layout, over = maps.layout(place), maps.records[place][2]
            dark = [maps.tile(layout, layer, column, row) if layer < 2 or over != NO_SET else 0
                    for layer in range(LAYERS)]
            blocks[place] = b''.join(struct.pack('<4B4H', *part, room, *dark)
                                     for room, parts in enumerate(rooms) for part in parts)
    return blocks
