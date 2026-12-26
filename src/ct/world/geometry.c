/* Sums for the world map: sines, the direction between two places, chance numbers, and whether two
   things touch. */
#include "ct.h"

/* The map goes on at its other side: 1536 by 1024 pixels. */
enum { MAP_WIDTH = 0x600, MAP_HEIGHT = 0x400 };

/*
 * @routine C2:225A WorldCosineFine
 * WHAT IT DOES: The cosine of an angle, with 1024 steps to a full turn.
 * HOW: The sine a quarter of a turn on.
 * WAITS: no.
 * Entry: a, the angle. Exit: a, the cosine, -255 to 255.
 */
u16 WorldCosineFine(u16 a)
{
    return WorldSineFine((u16)(a + 0x100)).a;
}

/*
 * @routine C2:225E WorldSineFine
 * WHAT IT DOES: The sine of an angle, with 1024 steps to a full turn.
 * HOW: A table of bytes; in the second half of the turn the value is made negative.
 * WAITS: no.
 * Entry: a, the angle. Exit: a, the sine, -255 to 255; carry set in the second half.
 */
struct r_a16_c WorldSineFine(u16 a)
{
    u16 angle = a & 0x3FF;
    u16 value = rd16(fine_sine_table + angle) & 0xFF;
    bool second_half = angle >= 0x200;

    if (second_half) {
        value = (u16)((value ^ 0xFFFF) + 1);
    }
    return (struct r_a16_c){ value, second_half };
}

/*
 * @routine C2:2273 WorldCosine
 * WHAT IT DOES: The cosine of an angle, with 256 steps to a full turn.
 * HOW: The sine a quarter of a turn on.
 * WAITS: no.
 * Entry: a, the angle. Exit: a, the cosine, -128 to 128.
 */
u16 WorldCosine(u8 a)
{
    return WorldSine((u8)(a + 0x40));
}

/*
 * @routine C2:2277 WorldSine
 * WHAT IT DOES: The sine of an angle, with 256 steps to a full turn.
 * HOW: A table of signed bytes. The two ends, 128 and -128, do not both fit in one and are
 * given apart.
 * WAITS: no.
 * Entry: a, the angle. Exit: a, the sine, -128 to 128.
 */
u16 WorldSine(u8 a)
{
    u16 value;

    if (a == 0x40) {
        return 0x0080;
    }
    if (a == 0xC0) {
        return 0xFF80;
    }
    value = rd16(sine_table + a);
    return value & 0x80 ? value | 0xFF00 : value & 0xFF;
}

static u16 negative(u16 value)
{
    return (u16)((value ^ 0xFFFF) + 1);
}

/* The distance from one coordinate to another, with its sign and without, the short way
   round a map of `size`. The one with the sign is turned around when that way is shorter. */
static void short_way(u16 distance, u16 size, u32 with_sign, u32 length)
{
    u16 long_way;

    wr16(with_sign, distance);
    long_way = distance & 0x8000 ? negative(distance) : distance;
    wr16(length, long_way);
    if (long_way >= size / 2) {
        wr16(length, negative((u16)(long_way - size)));
        wr16(with_sign, negative(rd16(with_sign)));
    }
}

/*
 * @routine C2:229D WorldDirectionBetween
 * WHAT IT DOES: The direction from one place of the map to another, with 256 steps to a full
 * turn, the short way round the map.
 * HOW: Both distances, a quarter as fine, are the row and the column in a table of angles
 * inside a quarter turn. The signs of the distances then say which quarter it is. The table is read
 * through bank 0.
 * WAITS: no.
 * Entry: one place at $08 (x) and $0A (y), the other at $0C and $0E. Exit: a, the direction, 0
 * to $100; x, the offset in the table.
 */
struct r_a16_x16 WorldDirectionBetween(void)
{
    u16 distance, table_at, across, angle;

    distance = rd16(world_look_y_or_script_wait);
    distance -= rd16(world_other_y_or_animation_wait);
    short_way(distance, MAP_HEIGHT, world_argument_1, world_object_state);
    distance = rd16(world_look_x);
    distance -= rd16(world_other_x);
    short_way(distance, MAP_WIDTH, world_sprite_x_or_work_word, world_try_y);

    wr16(world_try_y, rd16(world_try_y) >> 2);
    table_at = (u16)((rd16(world_object_state) & 0xFFFC) << 3);
    table_at += rd16(world_try_y);
    wr8(world_try_y, rd8(AT(0x00, PTR(quarter_directions)) + table_at));

    distance = rd16(world_argument_1);
    distance ^= rd16(world_sprite_x_or_work_word);
    across = rd16(world_sprite_x_or_work_word);
    angle = rd16(world_try_y);
    if (distance & 0x8000) {
        angle = (u16)((across & 0x8000 ? 0x100 : 0x80) - angle);
    } else if (!(across & 0x8000)) {
        angle += 0x80;
    }
    return (struct r_a16_x16){ angle, table_at };
}

/*
 * @routine C2:232A WorldLoadAngleUnused
 * WHAT IT DOES: Reads the angle the routine before it worked out. Nothing is known to call it.
 * HOW: Loads the byte and returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing anybody reads.
 */
void WorldLoadAngleUnused(void)
{
    (void)rd8(world_try_y);
}

/*
 * @routine C2:232D WorldSeedChance
 * WHAT IT DOES: Sets the world map's chance numbers to their start, so they are the same after
 * every opening of the map.
 * HOW: Clears the place in the table and the byte behind it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSeedChance(void)
{
    wr8(world_chance_place, 0);
    wr8(world_chance_spare, 0);
}

/*
 * @routine C2:2336 WorldChanceNumber
 * WHAT IT DOES: Gives a chance number from 0 to 255.
 * HOW: The next byte of a table of 256, round and round.
 * WAITS: no.
 * Entry: nothing. Exit: a, the number.
 */
u8 WorldChanceNumber(void)
{
    u8 place = rd8(world_chance_place);
    u8 number = rd8(random_numbers + place);

    inc8(world_chance_place);
    return number;
}

/*
 * @routine C2:2345 WorldThingsTouch
 * WHAT IT DOES: Says whether two things on the map touch, such as the leader and the Epoch.
 * HOW: Each has a place and a box around it: how far it reaches to the left, to the right, up and
 * down. They touch if they do both across and down. The map's edges are not thought of.
 * WAITS: no.
 * Entry: the first place at $08 and $0A, its box pointed at from $10; the second at $0C and
 * $0E, its box from $13. Exit: carry set if they touch.
 */
bool WorldThingsTouch(void)
{
    if (!WorldThingsTouchAcross()) {
        return false;
    }
    return WorldThingsTouchDown();
}

/* One side of the box that the pointer names. */
static u16 reach(u32 box, u16 side)
{
    return rd16(rd24(box) + side);
}

/* Takes both reaches off a distance; the two touch if that leaves less than nothing. */
static bool within(u16 distance, u32 near_box, u16 near_side, u32 far_box, u16 far_side)
{
    distance -= reach(near_box, near_side);
    distance -= reach(far_box, far_side);
    return (distance & 0x8000) != 0;
}

/* The sides of a box, in bytes from its start. */
enum { TO_LEFT = 0, TO_RIGHT = 2, UP = 4, DOWN = 6 };

/*
 * @routine C2:2353 WorldThingsTouchAcross
 * WHAT IT DOES: Says whether two things on the map touch sideways.
 * HOW: The distance less the reach of each towards the other has to be negative; at the same
 * x they always touch.
 * WAITS: no.
 * Entry: the places and boxes as for both ways. Exit: carry set if so.
 */
bool WorldThingsTouchAcross(void)
{
    u16 second = rd16(world_other_x);
    u16 first = rd16(world_look_x);

    if (second == first) {
        return true;
    }
    if (second > first) {
        return within((u16)(second - first), world_object_tiles, TO_RIGHT, world_tile_kinds_pointer, TO_LEFT);
    }
    return within((u16)(first - second), world_tile_kinds_pointer, TO_RIGHT, world_object_tiles, TO_LEFT);
}

/*
 * @routine C2:2379 WorldThingsTouchDown
 * WHAT IT DOES: Says whether two things on the map touch up or down.
 * HOW: As sideways, with the reach up and down.
 * WAITS: no.
 * Entry: the places and boxes as for both ways. Exit: carry set if so.
 */
bool WorldThingsTouchDown(void)
{
    u16 second = rd16(world_other_y_or_animation_wait);
    u16 first = rd16(world_look_y_or_script_wait);

    if (second == first) {
        return true;
    }
    if (second > first) {
        return within((u16)(second - first), world_object_tiles, DOWN, world_tile_kinds_pointer, UP);
    }
    return within((u16)(first - second), world_tile_kinds_pointer, DOWN, world_object_tiles, UP);
}
