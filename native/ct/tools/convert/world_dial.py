"""world_dial.py: the dial on which the Epoch's time is chosen, and the map of the whole era."""
from convert import pictures

ERAS, SIGNS, WORLDS, STEPS = 7, 7, 8, 32
LISTED = 64                             # sprite tiles the dial puts in an order of its own
GROUND_TILES, GROUND_SIDE = 32, 32


def build(rom, pack):
    tiles_at, _, colours_at, _, ground_at, _ = rom.u16(rom.ver(0xC27220, 0xC27174), 6)
    tiles = rom.unpack(0xC30000 | tiles_at)
    order = rom.u8(rom.ver(0xC27321, 0xC27275), LISTED)
    pack.raw('dial_sprite_tiles', pictures.tiles(b''.join(tiles[n * 32:n * 32 + 32] for n in order) + tiles[LISTED * 32:], 4), 64)
    pack.raw('dial_colours', rom.unpack(0xC60000 | colours_at), 2)
    ground = rom.unpack(0xC60000 | ground_at)
    pack.raw('dial_ground', ground[0:GROUND_SIDE * GROUND_SIDE * 2:2], GROUND_SIDE)
    dots = rom.bytes(0xC6F700, GROUND_TILES * 32)
    pack.raw('dial_ground_tiles', bytes(dot for byte in dots for dot in (byte >> 4, byte & 15)), 64)
    eras = rom.u16(rom.ver(0xC26C97, 0xC26BEB), 2 * ERAS)
    pack.numbers('dial_places', 'u16', eras)
    pack.numbers('dial_angles', 's16', rom.s16(rom.ver(0xC26CB3, 0xC26C07), ERAS))
    pack.records('dial_needle', 'bb', [tuple(rom.s8(rom.ver(0xC26F2D, 0xC26E81) + 2 * n, 2)) for n in range(3)])
    at, pictures_at = rom.ver(0xC271DD, 0xC27131), rom.ver(0xC271EB, 0xC2713F)
    pack.raw('dial_signs', b''.join(rom.bytes(at + 2 * n, 2) + rom.bytes(pictures_at + 2 * n, 2) for n in range(SIGNS)), 4)

    pack.raw('era_map_sprite_tiles', pictures.tiles(rom.bytes(0xC6F500, 64), 4), 64)
    pack.numbers('era_map_colours', 'u16', rom.u16(0xC6F540, 16))
    pack.records('era_map_sizes', 'hh', list(zip(rom.s16(0xC6F560, STEPS), rom.s16(0xC6F5A0, STEPS))))
    pack.numbers('era_map_name_places', 'u16', rom.u16(rom.ver(0xC268E4, 0xC26838), WORLDS))
    pack.raw('era_map_names', rom.bytes(rom.ver(0xC269F0, 0xC26944), WORLDS))
