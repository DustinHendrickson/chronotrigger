/* The seven signs round the Epoch's dial: each lights up when the needle comes to its era. */
#include "ct.h"

/*
 * @routine C2:7143 WorldEpochSign
 * WHAT IT DOES: The object of one sign on the dial, once a frame.
 * HOW: Its state picks one of five routines: place it, wait dark, light up, stay lit, go dark.
 * WAITS: no.
 * Entry: X, the object. Exit: carry as that routine leaves it, always clear.
 */
bool WorldEpochSign(u16 object)
{
    u16 index = (u8)(rd8(world_object_state + object) << 1);

    return WorldEpochSignState(index, index);
}

/*
 * @routine C2:7156 WorldEpochSignStart
 * WHAT IT DOES: Puts a sign in its place on the dial.
 * HOW: A table has two bytes for each era, across and down.
 * WAITS: no.
 * Entry: the high byte of A takes part in the index; it is 0 in the game.
 * Exit: carry as the
 * next routine leaves it.
 */
bool WorldEpochSignStart(u16 a)
{
    u16 object = rd16(world_current_object);
    u16 index;

    inc8(world_object_state + object);
    wr8(world_object_look + object, 0xB0);
    wr8(world_object_tiles + object, 0);
    wr8(world_object_tiles_high + object, 0);
    index = W(HI(a), rd8(world_object_tiles_above + object) << 1);
    wr8(world_object_x + object, rd8(epoch_sign_places + index));
    wr8(world_object_y + object, rd8(epoch_sign_places_down + index));
    wr8(world_tile_kinds_bank + object, 0);
    wr8(world_trail_try + object, 0);
    return WorldEpochSignDark(a);
}

/*
 * @routine C2:7181 WorldEpochSignDark
 * WHAT IT DOES: A dark sign waits for the needle and then begins to light up.
 * HOW: Compares the era the needle rests on with its own. A table has two pictures for each era;
 * the first is the lit one.
 * WAITS: no.
 * Entry: the high byte of A takes part in the index; it is 0 in the game.
 * Exit: carry clear, the object goes on.
 */
bool WorldEpochSignDark(u16 a)
{
    u16 object = rd16(world_current_object);
    u8 era = rd8(epoch_dial_era);
    u16 index;

    if (era == rd8(world_object_tiles_above + object)) {
        inc8(world_object_state + object);
        index = W(HI(a), rd8(world_object_tiles_above + object) << 1);
        WorldSetPicture(rd8(epoch_sign_pictures + index));
        WorldPictureScript();
    }
    return false;
}

/*
 * @routine C2:719F WorldEpochSignLighting
 * WHAT IT DOES: Runs the picture of a sign that lights up.
 * HOW: When the picture's script says it has come to its end, the state moves on.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEpochSignLighting(void)
{
    u16 object = rd16(world_current_object);

    if (rd8(world_other_y_or_animation_wait + object) == 0) {
        inc8(world_object_state + object);
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:71AE WorldEpochSignLit
 * WHAT IT DOES: A lit sign waits until the needle has left its era and then begins to go dark.
 * HOW: The second picture of its era is the dark one.
 * WAITS: no.
 * Entry: the high byte of A takes part in the index; it is 0 in the game.
 * Exit: carry clear, the object goes on.
 */
bool WorldEpochSignLit(u16 a)
{
    u16 object = rd16(world_current_object);
    u8 era = rd8(epoch_dial_era);
    u16 index;

    if (era != rd8(world_object_tiles_above + object)) {
        inc8(world_object_state + object);
        index = W(HI(a), rd8(world_object_tiles_above + object) << 1);
        WorldSetPicture(rd8(epoch_sign_pictures_going_dark + index));
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:71CC WorldEpochSignDarkening
 * WHAT IT DOES: Runs the picture of a sign that goes dark.
 * HOW: When the picture's script says it has come to its end, the sign waits for the needle again.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEpochSignDarkening(void)
{
    u16 object = rd16(world_current_object);

    if (rd8(world_other_y_or_animation_wait + object) == 0) {
        wr8(world_object_state + object, 1);
    }
    WorldPictureScript();
    return false;
}
