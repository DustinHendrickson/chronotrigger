"""world_figures.py: the numbers of the world maps: sines, directions, chance, speeds, pictures by the way one looks. The game
goes by the US version's."""
from convert.pack import share

WAYS = 4


def pairs(values):
    return [tuple(values[n:n + 2]) for n in range(0, len(values), 2)]


def build(rom, pack):
    share('world_quarter_directions', 'world_facing_of_angle', 'world_sines', 'world_fine_sines', 'world_chance_numbers',
          'world_noise')
    pack.raw('world_quarter_directions', rom.bytes(0xC0F300, 32 * 32))
    pack.raw('world_facing_of_angle', rom.bytes(0xC0F700, 256))
    pack.raw('world_sines', rom.bytes(0xC0F800, 256))
    pack.raw('world_fine_sines', rom.bytes(0xC0F900, 1024))
    pack.raw('world_chance_numbers', rom.bytes(0xC0FE00, 256))
    pack.numbers('world_noise', 's16', rom.s16(0xC00000, 224))

    pack.raw('world_way_to_look', rom.bytes(0xC22509, WAYS))
    pack.raw('world_walking_pictures', rom.bytes(0xC2397F, WAYS * 2), 2)
    pack.raw('world_standing_pictures', rom.bytes(0xC239AA, WAYS))
    pack.records('world_epoch_speeds', 'hh', pairs(rom.s16(0xC24899, WAYS * 2)))
    pack.raw('world_epoch_pictures', rom.bytes(0xC248C5, 2 * WAYS), WAYS)
    pack.records('world_dactyl_speeds', 'hh', pairs(rom.s16(0xC25037, WAYS * 2)))
    pack.raw('world_dactyl_pictures', rom.bytes(0xC25047, WAYS))
    pack.records('world_dactyl_shadows', 'hH', pairs(rom.s16(0xC2508F, 4)))
    pack.records('world_wing_places', 'hh', pairs(rom.s16(0xC2543C, WAYS * 2 * 2)))
    pack.raw('world_wing_pictures', rom.bytes(0xC2548C, 2 * WAYS), WAYS)

    speeds = rom.u32(0xC6F640, 16 * 2)
    pack.records('world_chance_speeds', 'ii', pairs([speed - (speed >> 31 << 32) for speed in speeds]))
    pack.raw('world_ground_tilts', rom.bytes(0xC6EB23, 24))
    pack.raw('world_dot_patterns', rom.bytes(rom.ver(0xC27C28, 0xC27B7C), 4 * 8), 8)
    pack.raw('world_name_sprites', rom.bytes(rom.ver(0xC257B0, 0xC257B9), 9))
    pack.raw('world_name_offsets', rom.bytes(rom.ver(0xC257B9, 0xC257C2), 9))
