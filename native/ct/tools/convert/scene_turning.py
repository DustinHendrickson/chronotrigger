"""scene_turning.py: the picture that turns before the stars, and the edge of the planet it falls to.

The edge was drawn for the screen's corner alone. What a wide window or a tall one shows more of it is made here of
the drawn piece: the edge is a circle, so that pieces of the drawn arc are turned along it, each from another place
in the arc and with an uneven seam to the one before.
"""
import math

from convert.scene_program import PART, Program, dots, map_cells, words

TILES, TILE_LIST, LISTED_TILES, STAR_TILES, MAP, COLOURS, SPRITE_COLOURS = 0x2D, 0x3F, 0x42, 0x33, 0x30, 0x3C, 0x36
MAP_COLUMNS, MAP_ROWS = 64, 7
LISTED = 0x60
EDGE_PARTS = 0x56FD
EDGE_WIDE, EDGE_HIGH, EDGE_TOP = 96, 112, 112       # the drawn piece, and the line it begins at
DARK_TILE, DARK = 36, 2                 # the planet within

# the planet, in dots from the drawn piece's corner, and between which angles its edge is drawn, in degrees
CENTRE_X, CENTRE_Y, RADIUS = -230.59, 301.40, 374.56
DRAWN_FIRST, DRAWN_LAST = 33.0, 51.5
LAP = 5.0                               # by so much a piece lies over the one before
# the pieces from the drawn one on, upward and downward: by how much later each begins in the arc, and how deep below
# the edge its coasts are seen
ON = ((2.0, 99), (7.0, 20), (0.0, 99), (5.0, 16), (1.0, 20), (6.5, 99), (3.0, 16))
BACK = ((4.0, 16), (0.5, 99), (6.0, 20))
LEFT, RIGHT, TOP, FOOT = -272, 176, -112, 160       # how far it is made, in dots from the drawn piece's corner


def nearest(number):
    return math.floor(number + 0.5)


def ragged(depth, piece):
    return 2.5 + 1.6 * math.sin(depth * 0.21 + piece * 2.1) + 0.7 * math.sin(depth * 0.73 + piece)


def pieces():
    """(angle, way, first angle in the drawn arc, size, depth)"""
    span, found = DRAWN_LAST - DRAWN_FIRST, []
    at, n = DRAWN_LAST - LAP, 0
    while at < 150:
        later, depth = ON[n % len(ON)]
        found.append((at, 1, DRAWN_FIRST + later, span - later, depth))
        at, n = at + span - later - LAP, n + 1
    at, n = DRAWN_FIRST + LAP, 0
    while at > -10:
        later, depth = BACK[n % len(BACK)]
        found.append((at, -1, DRAWN_LAST - later, span - later, depth))
        at, n = at - (span - later - LAP), n + 1
    return found


def edge_beyond(art):
    """The dots round the drawn piece, by their places."""
    laid, field = pieces(), {}

    def drawn(angle, depth):
        angle, r = math.radians(angle), RADIUS - depth
        x, y = nearest(CENTRE_X + r * math.cos(angle)), nearest(CENTRE_Y - r * math.sin(angle))
        return art.get((x, y), 0) if 0 <= x < EDGE_WIDE and y < EDGE_HIGH else DARK

    def beyond(x, y):
        across, up = x - CENTRE_X, CENTRE_Y - y
        r = math.hypot(across, up)
        depth, angle, dot = RADIUS - r, math.degrees(math.atan2(up, across)), None
        if depth < -1.5:
            return 0
        for n, (at, way, begin, size, deepest) in enumerate(laid):
            on = (angle - at) * way
            if ragged(depth, n) <= on < size and (way > 0) == (x < 0):
                dot = drawn(begin + on * way, depth) if depth < deepest else DARK
        # just beside the drawn piece its streaks run out along the circle
        run = 1 + 1.6 * ragged(depth, 5)
        if -run < x < 0:
            line = nearest(CENTRE_Y - math.sqrt(max(r * r - CENTRE_X * CENTRE_X, 0)))
            if 0 <= line < EDGE_HIGH:
                dot = art.get((-1 - x if x > -3 else 1, line), 0)
        elif EDGE_HIGH <= y < EDGE_HIGH + run and x >= 0:
            column = nearest(CENTRE_X + math.sqrt(r * r - (CENTRE_Y - EDGE_HIGH + 1) ** 2))
            if 0 <= column < EDGE_WIDE:
                dot = art.get((column, EDGE_HIGH - 1), 0)
        return DARK if dot is None or dot == 0 and depth > 3 else dot

    for y in range(TOP, FOOT):
        for x in range(LEFT, RIGHT):
            if not (0 <= x < EDGE_WIDE and 0 <= y < EDGE_HIGH):
                field[x, y] = beyond(x, y)
    return field


def dot_of(tiles, tile, x, y):
    """Of a large sprite."""
    return tiles[(tile + (x >> 3) + (y >> 3) * 16) * 64 + (y & 7) * 8 + (x & 7)]


def build(rom, pack):
    program = Program(rom)
    pack.raw('turning_tiles', bytes(dot for byte in program.piece(TILES) for dot in (byte & 15, byte >> 4)), 64)
    tiles_ = program.piece(MAP)[:MAP_COLUMNS * MAP_ROWS]
    pack.raw('turning_map', map_cells(bytes(byte for tile in tiles_ for byte in (tile, 0))), 6)
    pack.numbers('turning_colours', 'u16', words(program.plain(0x20, COLOURS)))
    pack.numbers('turning_sprite_colours', 'u16', words(program.plain(0x40, SPRITE_COLOURS)))

    listed = program.piece(LISTED_TILES)
    tiles = bytearray(dots(b''.join(listed[tile * 32:tile * 32 + 32] for tile in program.plain(LISTED, TILE_LIST))
                           + program.piece(STAR_TILES), 4))
    edge = program.parts(EDGE_PARTS, large=True)
    pack.records('turning_edge', PART, edge)

    art = {(part[0] + x, part[1] + y): dot_of(tiles, part[2], x, y)
           for part in edge for y in range(16) for x in range(16)}
    field, beyond, rows = edge_beyond(art), [], len(tiles) // (16 * 64)
    more = 0
    for top in range(TOP, FOOT, 16):
        for left in range(LEFT, RIGHT, 16):
            if (left, top) not in field:
                continue
            block = [[field[left + x, top + y] for x in range(16)] for y in range(16)]
            seen = {dot for row in block for dot in row}
            if seen == {0}:
                continue
            tile = DARK_TILE
            if seen != {DARK}:
                tile = ((rows + 1) // 2 * 2 + more // 8 * 2) * 16 + more % 8 * 2
                more += 1
                tiles += bytes(max((tile // 16 + 2) * 16 * 64 - len(tiles), 0))
                for y in range(16):
                    for x in range(16):
                        tiles[(tile + (x >> 3) + (y >> 3) * 16) * 64 + (y & 7) * 8 + (x & 7)] = block[y][x]
            beyond.append((left, top, tile, 0, 0, 0, 0, 1, 0))
    pack.raw('turning_sprite_tiles', tiles, 64)
    pack.records('turning_edge_beyond', PART, beyond)
