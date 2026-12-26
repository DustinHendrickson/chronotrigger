/* Far routines world scripts call to move and place their objects, and the test for places where the
   Epoch may not come down. */
#include "ct.h"

/* Adds a number of 32 bits, low word first, to another. The carry goes on. */
static bool add_long(u32 low, u32 high, u32 more_low, u32 more_high)
{
    bool c = false;
    u16 v;

    v = rd16(low);
    wr16(low, add16(v, rd16(more_low), &c));
    v = rd16(high);
    wr16(high, add16(v, rd16(more_high), &c));
    return c;
}

/* Adds a fixed fraction to a speed. */
static bool speed_up(u32 fraction, u32 whole, u16 more)
{
    bool c = false;

    wr16(fraction, add16(rd16(fraction), more, &c));
    wr16(whole, add16(rd16(whole), 0, &c));
    return c;
}

/*
 * @routine C6:E2B5 WorldLayer3DriftFaster
 * WHAT IT DOES: Scrolls layer 3 by the running object's speed, along with the party's steps, and makes the
 * object faster.
 * HOW: The object's places across and down only lend their fractions; the whole dots go into the layer's
 * scroll. The dots the map moved are added and taken as used. Then the speed grows by $0DDB
 * parts of 65536 across and by $0800 down.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, set if the speed down ran over.
 */
struct r_x16_c WorldLayer3DriftFaster(void)
{
    enum { MORE_ACROSS = 0x0DDB, MORE_DOWN = 0x0800 };
    u16 object = rd16(world_current_object);
    u16 v;
    bool c;

    (void)add_long(world_object_x_fraction + object, world_object_member_or_tiles,
        world_object_x_speed_fraction + object, world_object_x_speed + object);
    (void)add_long(world_object_y_fraction + object, world_object_target_x,
        world_object_y_speed_fraction + object, world_object_y_speed + object);
    v = rd16(world_object_member_or_tiles);
    wr16(world_object_member_or_tiles, (u16)(v + rd16(world_moved_x)));
    v = rd16(world_object_target_x);
    wr16(world_object_target_x, (u16)(v + rd16(world_moved_y)));
    wr16(world_moved_x, 0);
    wr16(world_moved_y, 0);
    (void)speed_up(world_object_x_speed_fraction + object, world_object_x_speed + object, MORE_ACROSS);
    c = speed_up(world_object_y_speed_fraction + object, world_object_y_speed + object, MORE_DOWN);
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C6:E583 WorldShakeLayer2
 * WHAT IT DOES: Moves layer 2 up or down by two dots, by whether the running object's first own byte is
 * even or odd. Nothing is known to call it.
 * HOW: The low byte of the layer's downward scroll is counted twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldShakeLayer2(void)
{
    if ((rd8(world_object_tiles_above + rd16(world_current_object)) & 1) == 0) {
        (void)inc8(world_object_way);
        (void)inc8(world_object_way);
    } else {
        (void)dec8(world_object_way);
        (void)dec8(world_object_way);
    }
}

/*
 * @routine C6:E694 WorldPlaceByChanceInView
 * WHAT IT DOES: Puts the running object somewhere by chance in a middle part of the screen's width.
 * HOW: Two chance bytes give 0 to 127 dots to the right of a line 64 dots from the screen's left edge,
 * and 0 to 63 dots below line 96 of the world.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry clear.
 */
struct r_x16_c WorldPlaceByChanceInView(void)
{
    u8 at = rd8(world_chance_place);
    u16 object, left;
    bool c;

    wr8(world_look_x, rd8(random_numbers + at) & 0x7F);
    at++;
    wr8(world_look_y_or_script_wait, rd8(random_numbers + at) & 0x3F);
    at++;
    wr8(world_chance_place, at);
    wr8(world_object_script_bank, 0);
    wr8(world_object_animation, 0);
    object = rd16(world_current_object);
    left = rd16(world_layer2_column);
    c = (left & 0x2000) != 0;
    left = add16((u16)(left << 3), rd16(world_look_x), &c);
    wr16(world_object_x + object, (u16)(left + 0x40));
    c = false;
    wr16(world_object_y + object, add16(0x60, rd16(world_look_y_or_script_wait), &c));
    return (struct r_x16_c){ object, c };
}

/* The share of the distance at $0A that a sine of 128 to the whole takes, added to a place. */
static void move_by_share(u16 sine, u32 place)
{
    bool back = (sine & 0x8000) != 0;
    u16 object, v;

    if (back) {
        sine = (u16)-sine;
    }
    wr8(WRMPYA, LO(sine));
    wr8(WRMPYB, rd8(world_look_y_or_script_wait));
    object = rd16(world_current_object);
    v = HI(rd16(RDMPYL));
    if (back) {
        v = (u16)-v;
    }
    wr16(place + object, (u16)(v + rd16(place + object)));
}

/*
 * @routine C6:E6D0 WorldScatterByChance
 * WHAT IT DOES: Moves the running object by chance in any direction, up to 31 dots far. Nothing is known to
 * call it.
 * HOW: One chance byte is the angle, 256 to the circle, the other the distance of 0 to 63. Cosine and sine
 * reach 128, so half the distance is what comes out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldScatterByChance(void)
{
    u8 at = rd8(world_chance_place);

    wr8(world_look_x, rd8(random_numbers + at));
    wr8(world_object_script_bank, 0);
    at++;
    wr8(world_look_y_or_script_wait, rd8(random_numbers + at) & 0x3F);
    at++;
    wr8(world_chance_place, at);
    move_by_share(WorldCosine(LO(rd16(world_look_x))), world_object_x);
    move_by_share(WorldSine(LO(rd16(world_look_x))), world_object_y);
}

/*
 * @routine C6:E77F WorldSpeedUpBySlot
 * WHAT IT DOES: Makes the running object faster downwards by what it carries itself.
 * HOW: Its own bytes 0 to 3 are a fraction and a whole number that are added to its speed.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, set if the speed ran over.
 */
struct r_x16_c WorldSpeedUpBySlot(void)
{
    u16 object = rd16(world_current_object);
    bool c = add_long(world_object_y_speed_fraction + object, world_object_y_speed + object,
        world_object_tiles_above + object, world_object_member_or_tiles + object);

    return (struct r_x16_c){ object, c };
}

/*
 * @routine C6:EE23 WorldAddToOwnWord
 * WHAT IT DOES: Adds a number to the running object's first own word.
 * HOW: The number is the word at $08.
 * WAITS: no.
 * Entry: the number at $08. Exit: X, the object; carry, set if the sum ran over.
 */
struct r_x16_c WorldAddToOwnWord(void)
{
    u16 object = rd16(world_current_object);
    u16 more = rd16(world_look_x);
    bool c = false;

    wr16(world_object_tiles_above + object, add16(more, rd16(world_object_tiles_above + object), &c));
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C6:E74E WorldWhereToBox
 * WHAT IT DOES: Says on which sides of a box a tile of the map lies.
 * HOW: The column is compared with the box's left and right end, the row with its top and
 * bottom. The left and the top end belong to the box, the right and the bottom one do not.
 * WAITS: no.
 * Entry: column and row at $00 and $01; the box's top, bottom, left and right at $02 to $05. Exit: $06 has
 * bit 0 set left of the box, bit 1 right of it, bit 2 above and bit 3 below; 0 inside.
 */
void WorldWhereToBox(void)
{
    enum { TO_THE_LEFT = 1, TO_THE_RIGHT = 2, ABOVE = 4, BELOW = 8 };
    u8 v;

    wr8(world_try_y, 0);
    v = rd8(world_argument_1);
    if (v < rd8(world_sprite_x_or_work_word)) {
        wr8(world_try_y, TO_THE_LEFT);
    } else if (v >= rd8(world_try_x)) {
        wr8(world_try_y, TO_THE_RIGHT);
    }
    v = rd8(world_argument_2);
    if (v < rd8(world_object_state)) {
        set8(world_try_y, ABOVE);
    } else if (v >= rd8(world_object_frames)) {
        set8(world_try_y, BELOW);
    }
}

/*
 * @routine C6:E797 WorldEpochMayNotLand
 * WHAT IT DOES: Tells whether the Epoch is over a part of the world where it may not come down.
 * HOW: Its place is turned into tiles; the world's number picks the test for the one box the world has.
 * WAITS: no.
 * Entry: the running object is the Epoch. Exit: carry set in the box.
 */
bool WorldEpochMayNotLand(void)
{
    enum { FIRST_WORLD = 0x1F0 };
    u16 object = rd16(world_current_object);

    wr16(world_argument_1, rd16(world_object_x + object) >> 3);
    wr16(world_argument_2, rd16(world_object_y + object) >> 3);
    return WorldNoLandingTest((u16)((rd16(place_number) - FIRST_WORLD) * 2));
}

/*
 * @routine C6:E7CA WorldNoLandingWorld0
 * WHAT IT DOES: The test for the world numbered $01F0.
 * HOW: The box takes the columns $41 to $71 and the rows $64 to $7E.
 * WAITS: no.
 * Entry: the tile at $00 and $01. Exit: carry set in the box.
 */
bool WorldNoLandingWorld0(void)
{
    return WorldIsInBox(0x7F64, 0x7241);
}

/*
 * @routine C6:E7D2 WorldNoLandingWorld1
 * WHAT IT DOES: The test for the world numbered $01F1.
 * HOW: The box takes the columns $60 to $6D and the rows $76 to $7E.
 * WAITS: no.
 * Entry: the tile at $00 and $01. Exit: carry set in the box.
 */
bool WorldNoLandingWorld1(void)
{
    return WorldIsInBox(0x7F76, 0x6E60);
}

/*
 * @routine C6:E7DA WorldNoLandingNowhere
 * WHAT IT DOES: The test for the worlds without such a box: $01F2 and $01F5 to $01F7.
 * HOW: It answers no.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool WorldNoLandingNowhere(void)
{
    return false;
}

/*
 * @routine C6:E7DC WorldNoLandingWorld3
 * WHAT IT DOES: The test for the world numbered $01F3.
 * HOW: The box takes the columns 0 to $0D and the rows 0 to $33.
 * WAITS: no.
 * Entry: the tile at $00 and $01. Exit: carry set in the box.
 */
bool WorldNoLandingWorld3(void)
{
    return WorldIsInBox(0x3400, 0x0E00);
}

/*
 * @routine C6:E7E4 WorldNoLandingWorld4
 * WHAT IT DOES: The test for the world numbered $01F4.
 * HOW: The box takes the columns 0 to $1F and the rows $60 to $7E.
 * WAITS: no.
 * Entry: the tile at $00 and $01. Exit: carry set in the box.
 */
bool WorldNoLandingWorld4(void)
{
    return WorldIsInBox(0x7F60, 0x2000);
}

/*
 * @routine C6:E7EA WorldIsInBox
 * WHAT IT DOES: Tells whether a tile of the map lies in a box.
 * HOW: The box is noted for the general test, and no side may be set in what that says.
 * WAITS: no.
 * Entry: the tile at $00 and $01; X, the box's bottom and top; Y, its right and left end. Exit: carry
 * set in the box.
 */
bool WorldIsInBox(u16 x, u16 y)
{
    wr16(world_object_state, x);
    wr16(world_sprite_x_or_work_word, y);
    WorldWhereToBox();
    return rd8(world_try_y) == 0;
}
