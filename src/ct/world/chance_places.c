/* Small services world scripts call for the places of their objects:
   put them somewhere by chance, or ask whether they show. */
#include "ct.h"

/* Eight times a word; the last bit shifted out is what the original adds along. */
static u16 times_8(u16 v, bool *c)
{
    *c = (v & 0x2000) != 0;
    return (u16)(v << 3);
}

/* Puts the object 32 tiles below the top of the screen, wherever the map is. */
static struct r_x16_c place_below_screen(u16 object)
{
    bool c;

    wr16(world_object_y + object, times_8((u16)(rd16(world_layer2_row) + 0x20), &c));
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C2:754D WorldPlaceBelowScreen
 * WHAT IT DOES: Puts the running object just under the screen, somewhere in the middle half of it.
 * HOW: The map's column in tiles times 8, plus 64, plus 0 to 127 by chance; the row is 32 tiles
 * under the map's.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, the last bit shifted out of the row.
 */
struct r_x16_c WorldPlaceBelowScreen(void)
{
    u16 object, across;
    bool c;

    wr8(world_look_x, WorldChanceNumber() & 0x7F);
    wr8(world_object_script_bank, 0);
    object = rd16(world_current_object);
    across = times_8(rd16(world_layer2_column), &c);
    across = add16(across, rd16(world_look_x), &c);
    wr16(world_object_x + object, (u16)(across + 0x40));
    return place_below_screen(object);
}

/*
 * @routine C2:7575 WorldPlaceBelowAtSpot
 * WHAT IT DOES: Puts the running object just under the screen, near one fixed column of the world.
 * HOW: Column 47 times 8, plus 0 to 255 by chance.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, the last bit shifted out of the row.
 */
struct r_x16_c WorldPlaceBelowAtSpot(void)
{
    u16 object;

    wr8(world_look_x, WorldChanceNumber());
    wr8(world_object_script_bank, 0);
    object = rd16(world_current_object);
    wr16(world_object_x + object, (u16)(47 * 8 + rd16(world_look_x)));
    return place_below_screen(object);
}

/*
 * @routine C2:7598 WorldPickSpeed
 * WHAT IT DOES: Gives the running object one of 16 speeds by chance.
 * HOW: A table has eight bytes for each: across and down, a word of fraction and a word of dots.
 * WAITS: no.
 * Entry: nothing. Exit: X, the place in the table; carry clear.
 */
struct r_x16_c WorldPickSpeed(void)
{
    u8 chance = WorldChanceNumber();
    u16 object = rd16(world_current_object);
    u16 index = (u16)((chance & 0x0F) << 3);

    wr16(world_object_x_speed_fraction + object, rd16(world_chance_speeds + index));
    wr16(world_object_x_speed + object, rd16(world_chance_speeds_across + index));
    wr16(world_object_y_speed_fraction + object, rd16(world_chance_speeds_down_fraction + index));
    wr16(world_object_y_speed + object, rd16(world_chance_speeds_down + index));
    return (struct r_x16_c){ index, false };
}

/* How far a place is from the screen's edge, 16 dots of margin added, with the world going round. */
static u16 from_edge(u32 place, u32 scroll, u16 world)
{
    u16 v = rd16(place);

    v = (u16)(v - rd16(scroll) + 0x10);
    if (v & 0x8000) {
        v = (u16)(v + world);
    }
    return v;
}

/*
 * @routine C2:78A1 WorldIsOnScreen
 * WHAT IT DOES: Tells a script whether the running object is on the screen or not far from it.
 * HOW: Its place less the map's scroll must lie within 16 dots of the screen: the world is 1536
 * dots across and 1024 down and goes round at its edges.
 * WAITS: no.
 * Entry: nothing. Exit: the answer, 1 or 0, at $0000; X, the object; carry clear if it is.
 */
struct r_x16_c WorldIsOnScreen(void)
{
    u16 object = rd16(world_current_object);

    wr16(world_look_x, from_edge(world_object_x + object, world_object_tiles_above, 0x600));
    wr16(world_look_y_or_script_wait, from_edge(world_object_y + object, world_object_way, 0x400));
    if (rd16(world_look_x) < 0x120) {
        if (rd16(world_look_y_or_script_wait) < 0x110) {
            wr8(world_argument_1, 1);
            return (struct r_x16_c){ object, false };
        }
    }
    wr8(world_argument_1, 0);
    return (struct r_x16_c){ object, true };
}

/*
 * @routine C2:79C8 WorldSpeedUpDown
 * WHAT IT DOES: Makes the running object faster downwards, by an eighth of a dot a frame.
 * Nothing is known to call it.
 * HOW: A 32-bit sum: the fraction and the whole dots of its speed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing anybody reads.
 */
void WorldSpeedUpDown(void)
{
    u16 object = rd16(world_current_object);
    bool c = false;

    wr16(world_object_y_speed_fraction + object, add16(rd16(world_object_y_speed_fraction + object), 0x2000,
        &c));
    wr16(world_object_y_speed + object, add16(rd16(world_object_y_speed + object), 0, &c));
}

/*
 * @routine C2:79E0 WorldNudgeRight
 * WHAT IT DOES: Moves the running object 0 to 48 dots to the right by chance.
 * HOW: The chance byte times 48, divided by 256 and rounded.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, whether the place went past 65535.
 */
struct r_x16_c WorldNudgeRight(void)
{
    u16 object, sum;
    u8 dots;
    bool c = false;

    wr8(WRMPYA, WorldChanceNumber());
    wr8(WRMPYB, 0x30);
    if (rd8(RDMPYL) & 0x80) {
        dots = (u8)(rd8(RDMPYH) + 1);
    } else {
        dots = rd8(RDMPYH);
    }
    object = rd16(world_current_object);
    sum = add16(dots, rd16(world_object_x + object), &c);
    wr16(world_object_x + object, sum);
    return (struct r_x16_c){ object, c };
}

/* A place by chance: up to 255 dots from a corner, both ways. */
static struct r_x16_c place_by_chance(u16 across, u16 down)
{
    u16 object, sum;
    u8 chance = WorldChanceNumber();
    bool c = false;

    object = rd16(world_current_object);
    wr16(world_object_x + object, (u16)(across + chance));
    chance = WorldChanceNumber();
    object = rd16(world_current_object);
    sum = add16(down, chance, &c);
    wr16(world_object_y + object, sum);
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C2:7A0C WorldPlaceInFirstSquare
 * WHAT IT DOES: Puts the running object somewhere by chance in a square of the world 256 dots wide.
 * HOW: The square's corner is 544 dots across and 56 down.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry clear.
 */
struct r_x16_c WorldPlaceInFirstSquare(void)
{
    return place_by_chance(0x0220, 0x0038);
}

/*
 * @routine C2:7A31 WorldPlaceInSecondSquare
 * WHAT IT DOES: Puts the running object somewhere by chance in another square,
 * which reaches over the world's top.
 * HOW: Its corner is 224 dots across and 72 above the top.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry set if it comes to lie below the top.
 */
struct r_x16_c WorldPlaceInSecondSquare(void)
{
    return place_by_chance(0x00E0, 0xFFB8);
}
