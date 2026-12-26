/* The Epoch's time travel screen: seven eras round a dial, and a needle the player turns to choose one. */
#include "ct.h"

enum { ENGINE_BANK = 0xC2, WORK_BANK = 0x7E, STATE_WALK = 7, STATE_DIAL = 8 };

/* An object script that fades the screen out. */
enum { SCRIPT_LEAVE = VER(0x74B3, 0x7407) };

enum { ERAS = 7, NO_ERA = 0xFFFF, NEEDLE_SPEED = 4 };

/* The lists that move the window's edges line by line: two, taken in turn. */
enum { EDGES_ONE = 0x8B56, EDGES_TWO = 0x8DF6, LINES_CHANNEL = 0x02 };

/* The eras' places: two lists of seven, the second for later in the story. */
enum { ERAS_EARLY = VER(0x6C97, 0x6BEB), ERAS_LATE = VER(0x6CA5, 0x6BF9), STORY_LATE = 0xCC };

/*
 * @routine C2:6A34 WorldShowEpochDial
 * WHAT IT DOES: The screen on which the player chooses the era the Epoch flies to.
 * HOW: The caller has saved the world map. Mode 7 and its scroll and matrix are noted, the
 * needle is shown through a window that lets the fixed colour through, the graphics are loaded
 * and the objects started; they run until one of them sets another state. Then a script fades out,
 * and mode 1 is noted again.
 * WAITS: every vertical blank until the state changes, and 18 each for the two fades.
 * Entry: the screen is dark and the interrupts are off. Exit: the same.
 */
void WorldShowEpochDial(void)
{
    WorldClearVideoMemory();
    WorldClearTransfers();
    WorldClearObjects();
    wr8(world_object_y_speed_fraction, 0x07);
    wr8(OBSEL, 0x03);
    wr16(world_object_y_speed, 0xFF80);
    wr16(world_object_foot_or_limit, 0xFF90);
    wr16(world_object_tiles_above, 0);
    wr16(world_object_way, 0);
    wr16(world_object_member_or_tiles, 0);
    wr16(world_object_target_x, 0);
    wr16(world_object_x_distance_or_tiles, 0);
    wr16(world_object_y_distance, 0);
    wr16(world_middle_x_or_object_goal, 0);
    wr16(world_middle_y, 0);
    wr8(world_matrix_a_high, 1);
    wr8(world_matrix_d_high, 1);
    wr8(world_window_layers_1_2, 0);
    wr8(world_window_layers_3_4, 0);
    wr8(world_window_sprites_colour, 0x20);
    wr8(world_window_main, 0x11);
    wr8(world_window_sub, 0x11);
    wr8(world_colour_maths_where, 0x10);
    wr8(world_colour_maths_layers, 0x17);
    wr8(world_fixed_blue, 0x0F);
    wr8(world_fixed_red, 0x0F);
    wr8(world_fixed_green, 0x0F);
    wr8(world_line_lists_shown, 0);
    WorldEpochLoadDial();
    set8(world_picture_flags, 0x03);
    wr8(NMITIMEN, 0x81);
    WorldWaitFrames(18);
    do {
        WorldLoopWaitFrame();
    } while (rd8(world_main_state) == STATE_DIAL);
    WorldStartScript(ENGINE_BANK, SCRIPT_LEAVE);
    WorldWaitFrames(18);
    wr8(world_object_y_speed_fraction, 0x09);
    wr8(OBSEL, 0x60);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine C2:6AC8 WorldEpochNeedle
 * WHAT IT DOES: The object of the needle, once a frame.
 * HOW: Its state picks one of three routines: start, wait for the pad, turn.
 * WAITS: no.
 * Entry: X, the object. Exit: carry as that routine leaves it, always clear.
 */
bool WorldEpochNeedle(u16 object)
{
    return WorldEpochNeedleState((u8)(rd8(world_object_state + object) << 1));
}

/* The angle at which the needle points at an object's era. */
static u16 era_angle(u16 object)
{
    u16 era = rd16(world_object_tiles_above + object) & 0xFF;

    return rd16(epoch_dial_angles + (u16)(era << 1));
}

/*
 * @routine C2:6AD7 WorldEpochNeedleStart
 * WHAT IT DOES: Sets the needle to the era the party is in and draws it the first time.
 * HOW: Channel 1 writes the window's two edges in every line, from lists in work RAM that both begin
 * empty: a left edge right of the right one.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the next routine leaves it.
 */
bool WorldEpochNeedleStart(void)
{
    u16 object = rd16(world_current_object);
    u16 angle;
    u8 era;

    inc8(world_object_state + object);
    era = WorldEpochFindEra();
    wr8(world_object_tiles_above + rd16(world_current_object), era);
    wr8(world_channel_1_upper_lines, 0xF0);
    wr8(world_channel_1_lower_lines, 0xF0);
    wr8(world_channel_1_end, 0);
    wr8(world_object_y, WORK_BANK);
    wr16(DMAP1, 0x2641);
    wr16(A1T1L, 0x8A35);
    wr8(A1B1, WORK_BANK);
    wr8(DASB1, WORK_BANK);
    set8(world_line_channels, LINES_CHANNEL);
    wr8(world_argument_1, 0x84);
    wr8(world_argument_2, 0x70);
    wr16(world_line_list_1a, 1);
    wr16(world_line_list_1a_right, 0);
    move_up(AT(WORK_BANK, EDGES_ONE + 2), AT(WORK_BANK, EDGES_ONE), 0x1BE);
    move_up(AT(WORK_BANK, EDGES_TWO), AT(WORK_BANK, EDGES_ONE), 0x1C0);
    object = rd16(world_current_object);
    angle = era_angle(object);
    wr16(world_object_y + object, angle);
    wr16(world_object_x + object, angle);
    wr8(epoch_dial_era, rd8(world_object_tiles_above + object));
    WorldDrawNeedle();
    return WorldEpochNeedleWait();
}

/* Which way the pad turns the needle: 1 on, -1 back. One button after the other is looked at. */
static int pad_turn(u16 pad)
{
    static const u16 buttons[] = { 0x0010, 0x0020, 0x0100, 0x0200, 0x0800, 0x0400 };
    u8 i;

    for (i = 0; i < 6; i++) {
        if (pad & buttons[i]) {
            return i & 1 ? 1 : -1;
        }
    }
    return 0;
}

/*
 * @routine C2:6B5E WorldEpochNeedleWait
 * WHAT IT DOES: The needle rests on an era. The pad turns it, one button flies there and
 * another closes the screen.
 * HOW: Up, right and R go one era back in the list, down, left and L one on; past the ends the needle stays.
 * To fly, the era must be another one than the party's own: else a sound says no. The era chosen,
 * or $FFFF for none, is left for the caller, and the engine's state is set back to walking.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEpochNeedleWait(void)
{
    u16 object = rd16(world_current_object);
    u16 pad = rd16(world_pad);
    int turn = pad_turn(pad);
    u16 era;

    if (turn < 0) {
        if (dec8(world_object_tiles_above + object) & 0x80) {
            wr8(world_object_tiles_above + object, 0);
        }
        wr16(world_object_y_speed + object, (u16)-NEEDLE_SPEED);
    } else if (turn > 0) {
        inc8(world_object_tiles_above + object);
        if (rd8(world_object_tiles_above + object) >= ERAS) {
            wr8(world_object_tiles_above + object, ERAS - 1);
        }
        wr16(world_object_y_speed + object, NEEDLE_SPEED);
    } else if (pad & 0x0080) {
        wr16(world_look_x, rd16(place_number) & 0x1FF);
        era = WorldEpochEraPlace(object);
        if (era != rd16(world_look_x)) {
            wr16(world_chosen_time, era);
            wr8(world_main_state, STATE_WALK);
            return false;
        }
        wr8(sound_command, 0x18);
        wr8(sound_value_1, 0x01);
        wr8(sound_value_2, 0x80);
        SoundDoorRequest();
        return false;
    } else if (pad & 0x0008) {
        wr16(world_chosen_time, NO_ERA);
        wr8(world_main_state, STATE_WALK);
        return false;
    } else {
        return false;
    }
    wr16(world_object_x + object, era_angle(object));
    inc8(world_object_state + object);
    return WorldEpochNeedleTurn();
}

/*
 * @routine C2:6C14 WorldEpochNeedleTurn
 * WHAT IT DOES: Turns the needle to the era chosen.
 * HOW: Four steps of angle a frame. If the era it comes to is the one the party is in, it goes on to the
 * next in the same direction; at either end it turns round and stops at the one before.
 * Then the era is noted for the signs, and the needle waits for the pad again.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEpochNeedleTurn(void)
{
    u16 object = rd16(world_current_object);
    u16 angle = rd16(world_object_y + object);
    u16 here;
    u8 era;
    bool turn_round;

    if (angle != rd16(world_object_x + object)) {
        angle = rd16(world_object_y + object);
        wr16(world_object_y + object, (u16)(angle + rd16(world_object_y_speed + object)));
        WorldDrawNeedle();
        return false;
    }
    wr16(world_look_x, WorldEpochEraPlace(object));
    here = rd16(place_number) & 0x1FF;
    if (here != rd16(world_look_x)) {
        wr8(epoch_dial_era, rd8(world_object_tiles_above + object));
        wr8(world_object_state + object, 1);
        return false;
    }
    if (rd16(world_object_y_speed + object) & 0x8000) {
        dec8(world_object_tiles_above + object);
        era = rd8(world_object_tiles_above + object);
        turn_round = (era & 0x80) != 0;
        if (turn_round) {
            wr8(world_object_tiles_above + object, (u8)(era + 2));
        }
    } else {
        inc8(world_object_tiles_above + object);
        era = rd8(world_object_tiles_above + object);
        turn_round = era >= ERAS;
        if (turn_round) {
            wr8(world_object_tiles_above + object, (u8)(era - 2));
        }
    }
    if (turn_round) {
        wr16(world_object_y_speed + object, (u16)(~rd16(world_object_y_speed + object) + 1));
    }
    object = rd16(world_current_object);
    wr16(world_object_x + object, era_angle(object));
    return false;
}

/* Points $0010 at the list of the eras' places that goes with the story so far. */
static void choose_eras(void)
{
    u16 eras = ERAS_EARLY;

    if (rd8(world_story_point) >= STORY_LATE) {
        eras = ERAS_LATE;
    }
    wr16(world_object_tiles, eras);
    wr8(world_object_x_fraction, ENGINE_BANK);
}

/*
 * @routine C2:745A WorldEpochEraPlace
 * WHAT IT DOES: Says which place the era chosen on the dial leads to.
 * HOW: A list of seven, one for the time before story counter $CC and one from there on: the sixth
 * era leads to another world then.
 * WAITS: no.
 * Entry: X, the object that has the era's number. Exit: A, the place.
 */
u16 WorldEpochEraPlace(u16 object)
{
    u16 index;

    choose_eras();
    index = (u8)(rd8(world_object_tiles_above + object) << 1);
    return rd16(rd24(world_object_tiles) + index);
}

/*
 * @routine C2:747A WorldEpochFindEra
 * WHAT IT DOES: Finds the era on the dial that the party is in.
 * HOW: Looks for the place in the list of seven; if it is not there the answer is the last one.
 * WAITS: no.
 * Entry: nothing. Exit: A, the era, 0 to 6.
 */
u8 WorldEpochFindEra(void)
{
    u16 era, here;

    choose_eras();
    for (era = 0; era < ERAS; era++) {
        here = rd16(place_number) & 0x1FF;
        if (here == rd16(rd24(world_object_tiles) + 2 * era)) {
            return (u8)era;
        }
    }
    return ERAS - 1;
}
