/* The start of an action in battle: clears what the last one left, marks the squares that are taken and notes
   who acts on whom. */
#include "ct.h"

enum { BATTLERS = 11, PARTY_SIZE = 3 };

/* Writes `last` + 1 bytes, from the last one down. */
static void fill_down(u32 place, u16 last, u8 value)
{
    int i;

    for (i = last; i >= 0; i--) {
        wr8(place + (u32)i, value);
    }
}

/*
 * @routine CC:F06B BattleGfxClearAction
 * WHAT IT DOES: Clears the variables of an action's animation before the next one starts.
 * HOW: Sets whole ranges to 0, the target list and the eight enemies' marks to $FF, and 88 bytes of sprite
 * places to $F0, which is below the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearAction(void)
{
    enum { OFF_SCREEN = 0xF0 };
    int i;

    fill_down(script_variables, 0x8C, 0);
    fill_down(sprite_x, 0x3F, 0);
    fill_down(fighter_animation, 0x83, 0);
    for (i = BATTLERS - 1; i >= 0; i--) {
        wr8(action_fighters + (u32)i, 0xFF);
        wr8(number_sprite_marks + (u32)i, 0);
        wr8(fighter_shift_x + (u32)i, 0);
        wr8(fighter_shift_y + (u32)i, 0);
        wr8(shadow_off + (u32)i, 0);
    }
    fill_down(sprite_animation, 0x3F, 0);
    fill_down(fighter_moving, 0x71, 0);
    for (i = 3; i >= 0; i--) {
        wr8(colour_loop_on + (u32)i, 0);
        wr8(colour_loop_steps + (u32)i, 0);
        wr8(effect_point_ties + (u32)i, 0);
    }
    wr8(effect_point_ties + 4, 0);
    wr8(effect_point_ties + 5, 0);
    fill_down(sprite_order_marks, 0x57, 0);
    fill_down(sprite_leader, 7, 0xFF);
    fill_down(after_image_1_x, 0x57, OFF_SCREEN);
    wr8(numbers_shown, 0);
    wr8(action_frame_count, 0);
    wr8(action_ended, 0);
    wr8(animation_turn, 0);
    wr8(picture_send_state, 0);
    wr8(turn_speed_high, 0);
    wr8(leap_wait, 0);
    wr8(leap_wait + 1, 0);
    wr8(numbers_bounce, 0);
    wr8(part_script_mark, 0);
}

/*
 * @routine CC:F102 BattleGfxForgetPicturesSent
 * WHAT IT DOES: Makes the game send every battler's picture again: the number of the pose last sent becomes
 * one that no pose has.
 * HOW: Eleven bytes, one for each battler, are set to $55.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte is 0.
 */
u16 BattleGfxForgetPicturesSent(void)
{
    enum { NO_POSE = 0x55 };
    u16 i;

    for (i = 0; i < BATTLERS; i++) {
        wr8(shown_state_looks + i, NO_POSE);
    }
    return NO_POSE;
}

/*
 * @routine CC:F110 BattleGfxMarkTakenSquares
 * WHAT IT DOES: Makes a fresh map of the battle field's 16 by 16 squares and marks those a battler stands on.
 * HOW: Copies the field's own map and sets the square of everybody present to $40. When bit 2 of a battle
 * setting is set it begins after the party, but it still looks at eleven entries, so three past the last
 * enemy are read too.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte is 0.
 */
u16 BattleGfxMarkTakenSquares(void)
{
    enum { ENEMIES_ONLY = 0x04, TAKEN = 0x40 };
    u16 i;
    u8 square;

    move_up(taken_squares, ground_map, 0x100);
    wr8(gfx_work_1, 0);
    if (rd8(battle_setup_flags) & ENEMIES_ONLY) {
        wr8(gfx_work_1, PARTY_SIZE);
    }
    wr8(gfx_work_2, BATTLERS);
    i = rd8(gfx_work_1);
    do {
        if (rd8(fighter_present + i) != 0) {
            wr8(gfx_work_3, rd8(fighter_y + i) & 0xF0);
            square = rd8(fighter_x + i) >> 4;
            square |= rd8(gfx_work_3);
            wr8(taken_squares + square, TAKEN);
        }
        i++;
    } while (dec8(gfx_work_2) != 0);
    return 0;
}

/*
 * @routine CC:F156 BattleGfxSetActors
 * WHAT IT DOES: Notes who acts and who is aimed at, as battler numbers, and where the first three of them
 * stand.
 * HOW: The acting battler and up to two partners come from the action's record. If a party member acts, a
 * partner left open is one of the other two members. The targets come as two words with a bit for each
 * battler, the highest bit first: the first word gives the main target, the second all of them; the numbers
 * form a list ended by $FF, kept twice.
 * WAITS: no.
 * Entry: a, of which only the high byte goes into the table's index. Exit: A's high byte is 0.
 */
u16 BattleGfxSetActors(u16 a)
{
    u16 bits, i, at, pair;
    u8 who;

    wr8(action_fighters + 1, rd8(number_records + 251));
    wr8(action_fighters + 2, rd8(number_records + 252));
    who = rd8(number_records + 245);
    wr8(action_fighters, who);
    if (who < PARTY_SIZE) {
        pair = W(HI(a), who << 1);
        if (rd8(action_fighters + 1) & 0x80) {
            wr8(action_fighters + 1, rd8(other_members + pair));
        }
        if (rd8(action_fighters + 2) & 0x80) {
            wr8(action_fighters + 2, rd8(other_members + 1 + pair));
        }
    }

    i = 0;
    bits = rd16(number_records + 249);
    wr16(gfx_work_1, bits);
    if (bits != 0) {
        for (;;) {
            bits = rd16(gfx_work_1);
            wr16(gfx_work_1, (u16)(bits << 1));
            if (bits & 0x8000) {
                break;
            }
            i++;
        }
    }
    wr16(first_two_targets, i);
    wr16(kept_action_targets, i);
    i = rd16(first_two_targets) | 0xFF00;
    wr16(first_two_targets, i);
    wr16(kept_action_targets, i);

    at = 0;
    bits = rd16(number_records + 253);
    wr16(gfx_work_1, bits);
    if (bits != 0) {
        for (i = 0; i != BATTLERS; i++) {
            bits = rd16(gfx_work_1);
            wr16(gfx_work_1, (u16)(bits << 1));
            if (bits & 0x8000) {
                wr16(action_targets + at, i | 0xFF00);
                wr16(kept_action_targets + 1 + at, i | 0xFF00);
                at++;
            }
        }
    }

    for (i = 0; i != PARTY_SIZE; i++) {
        who = rd8(action_fighters + i);
        if (who & 0x80) {
            break;
        }
        wr8(action_start_x + i, rd8(fighter_x + who));
        wr8(action_start_y + i, rd8(fighter_y + who));
    }
    return 0;
}
