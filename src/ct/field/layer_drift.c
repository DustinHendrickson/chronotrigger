/* Backgrounds that drift along by themselves, such as clouds and water, while the battle keeps the
   positions. */
#include "ct.h"

enum { DRIFT_BACKGROUND_2 = 0x02, DRIFT_BACKGROUND_3 = 0x04 };

/*
 * Turns the whole pixels in a count of sixteenths into movement of the layer and leaves the rest in the
 * count. The count is signed; what is left keeps its sign.
 */
static void move_layer(u8 count, u32 count_place, u32 position, u32 shown_position)
{
    u16 at;
    u8 rest;

    if (count & 0x80) {
        bool no_borrow = true;

        wr8(field_scratch_word, (u8)((u8)(0 - count) >> 4));
        wr8(field_scratch_word + 1, 0);
        at = rd16(position);
        at = sub16(at, rd16(field_scratch_word), &no_borrow);
    } else {
        at = rd16(position);
        at = (u16)(at + (count >> 4));
    }
    wr16(position, at);
    wr16(shown_position, at);

    rest = rd8(count_place) & 0x0F;
    if (rest != 0) {
        rest = rd8(count_place);
        rest = (rest & 0x80) ? (rest | 0xF0) : (rest & 0x0F);
    }
    wr8(count_place, rest);
}

/* Adds a layer's speed to its count of sixteenths of a pixel. */
static void add_speed(u32 speed, u32 count_place)
{
    u8 step = rd8(speed);

    wr8(count_place, (u8)(step + rd8(count_place)));
}

/*
 * @routine C0:2C41 FieldDriftLayers
 * WHAT IT DOES: Moves the second and third background on by one frame, if they drift by themselves.
 * HOW: Two bits say which of the two drift. Each direction has a signed speed in sixteenths of a pixel,
 * which is added to a count; whole pixels go from the count to the background's position, which is kept
 * twice. Only the second background's sideways movement is passed over when its count is 0; the others
 * then add nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDriftLayers(void)
{
    u8 count;

    if (rd8(battle_drifting_layers) & DRIFT_BACKGROUND_2) {
        add_speed(battle_bg2_drift_across, battle_bg2_rest_across);
        add_speed(battle_bg2_drift_down, battle_bg2_rest_down);
        count = rd8(battle_bg2_rest_across);
        if (count != 0) {
            move_layer(count, battle_bg2_rest_across, battle_bg2_across, battle_scroll_home + 4);
        }
        move_layer(rd8(battle_bg2_rest_down), battle_bg2_rest_down, battle_bg2_down, battle_scroll_home + 6);
    }
    if (rd8(battle_drifting_layers) & DRIFT_BACKGROUND_3) {
        add_speed(battle_bg3_drift_across, battle_bg3_rest_across);
        add_speed(battle_bg3_drift_down, battle_bg3_rest_down);
        move_layer(rd8(battle_bg3_rest_across), battle_bg3_rest_across, battle_bg3_across,
            battle_scroll_home + 8);
        move_layer(rd8(battle_bg3_rest_down), battle_bg3_rest_down, battle_bg3_down, battle_scroll_home + 10);
    }
}
