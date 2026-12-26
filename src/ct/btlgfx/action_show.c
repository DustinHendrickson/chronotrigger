/* An action as it is seen: the loop that runs its animation, and the pictures of the fighters in it. */
#include "ct.h"

enum {
    PARTY = 3,
    FIGHTERS = 11,
    PLAY_AGAIN = 2,             /* an animation that starts over when it is through */
    HURT = 3,                   /* the kind of number that takes hit points away */
    SOUND_START = 0x18
};

/* Shows a member in the picture of one who has just fallen, the way he is facing. */
static struct r_a16_c show_fallen(u16 high, u8 member)
{
    u8 picture;

    wr8(member_falls + member, 0);
    wr8(picture_fighter, member);
    picture = (u8)(rd8(party_members + member) << 2);
    picture = (u8)(picture + rd8(fighter_facing + member));
    wr8(picture_number, rd8(fallen_pictures + W(HI(high), picture)));
    return BattleGfxBuildPicture(high);
}

/*
 * @routine C1:4058 BattleGfxShowAction
 * WHAT IT DOES: Shows one action of the battle from beginning to end: the attack, tech or item is
 * animated until its script says it is over, the enemies that were moved about are left where they
 * are, and members of the party who fell are shown falling.
 * HOW: Clears what the last action left, starts the action's script, and then every frame runs the
 * fighters' own animations, the windows, the effect's pictures and colours, the places it follows,
 * the map of taken ground and the scripts themselves. When a script ends the show, the sound is
 * faded, and the screen effect is waited for. All fighters are then set back to how they stand, one
 * after the other. Three bytes at the end of a bank of the game, all zero, would make every action a
 * critical hit, or one with the second set of scripts, or neither: a switch for testing.
 * WAITS: for the whole of the animation, and for the screen effect after it.
 * Entry: A's high byte, zero in the game. Exit: A's high byte and the carry as the last call left them.
 */
struct r_a16_c BattleGfxShowAction(u16 a)
{
    struct r_a16_c state;
    u16 high, at;
    u8 kept;

    inc8(enemy_walks_held);
    BattleGfxClearAction();
    BattleGfxWaitFrame();
    wr8(figure_tiles_allowed, 0);
    if (rd8(test_critical_switch) != 0) {
        wr8(action_critical, 0x80);
        wr8(action_script_flags, 0);
    } else if (rd8(test_second_script_switch) != 0) {
        wr8(action_script_flags, 0x40);
        wr8(action_critical, 0);
    } else if (rd8(test_plain_switch) != 0) {
        wr8(action_critical, 0);
        wr8(action_script_flags, 0);
    }

    kept = rd8(figure_tile_turn);
    wr16(second_script_mark, W(HI(a), rd8(action_script_flags) & 0x40));
    high = BattleGfxForgetPicturesSent();
    BattleGfxWaitFrame();
    high = BattleGfxMenuAndEffectStep(high);
    inc8(action_playing);
    high = BattleGfxSetActors(high);
    BattleGfxStartAction(high);
    do {
        BattleGfxWaitFrame();
        high = BattleGfxPlayFighters();
        (void)BattleGfxMenuAndEffectStep(high);
        BattleGfxStepParts();
        BattleGfxStepColourLoops();
        BattleGfxFollowPlaces();
        (void)BattleGfxMarkTakenSquares();
        high = BattleGfxFindAllBoxes().a;
        high = BattleGfxRunScriptParts(high);
    } while (rd8(action_ended) == 0);

    wr8(sound_value_1, 0xFF);
    wr8(sound_command, SOUND_START);
    SoundDoorRequest();
    do {
        BattleGfxWaitFrame();
        high = BattleGfxMenuAndEffectStep(high);
    } while (rd8(effect_running) != 0);
    wr8(figure_tile_turn, kept);
    wr8(colour_round_on, 0);
    for (int i = 0x27; i >= 0; i--) {
        wr8(sprite_animation + i, 0);
    }

    for (at = 0;; at++) {
        u8 fighter = rd8(action_fighters + at);

        if (fighter & 0x80) {
            break;
        }
        if (fighter >= PARTY) {
            wr8(enemy_walk_start_x_by_fighter + fighter, rd8(fighter_x + fighter));
            wr8(enemy_walk_start_y_by_fighter + fighter, rd8(fighter_y + fighter));
        }
    }
    BattleGfxWaitFrame();
    BattleGfxClearAction();
    kept = rd8(busy_battler);
    wr8(busy_battler, 0);
    wr8(poses_round_done, 0);
    state.a = 0;
    do {
        state = BattleGfxCheckStates(state.a);
    } while (rd8(poses_round_done) == 0);
    wr8(busy_battler, kept);
    wr8(picture_send_state, 0);
    state.a = 0;

    for (at = 0;; at++) {
        u8 target = rd8(kept_action_targets + at);

        if (target & 0x80) {
            break;
        }
        if (target < PARTY) {
            state = BattleGfxFindFallen();
            BattleGfxWaitFrame();
            for (u8 member = 0; member < PARTY; member++) {
                if (rd8(member_falls + member) != 0) {
                    state = show_fallen(state.a, member);
                }
            }
            wr8(tiles_resend_countdown, 2);
            BattleGfxWaitFrame();
            BattleGfxWaitFrame();
            break;
        }
    }
    wr8(action_playing, 0);
    return state;
}

/*
 * @routine C1:41BE BattleGfxFindFallen
 * WHAT IT DOES: Finds which members of the party this action brings down.
 * HOW: A member falls when the number to be shown over him takes hit points away, he still has some,
 * and what he has is no more than the number. The three answers go to three flags.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte zero, the carry set.
 */
struct r_a16_c BattleGfxFindFallen(void)
{
    u16 number = 0;

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    wr16(gfx_work_3, 0);
    do {
        u16 member = rd16(gfx_work_1);
        u16 record = (u16)(member << 8 | member >> 8) >> 1;

        if (rd16(shown_number_kinds + number) == HURT && rd16(fighter_hp + record) != 0) {
            u16 damage = rd16(number_records + number);

            if (damage != 0 && rd16(fighter_hp + record) <= damage) {
                inc16(DP(gfx_work_2, rd16(gfx_work_1)));
            }
        }
        number = (u16)(number + 4);
        inc16(gfx_work_1);
    } while (rd16(gfx_work_1) != PARTY);
    wr8(member_falls, rd8(gfx_work_2));
    wr8(member_falls + 1, rd8(gfx_work_2 + 1));
    wr8(member_falls + 2, rd8(gfx_work_3));
    return (struct r_a16_c){ 0, true };
}

/*
 * @routine C1:4212 BattleGfxFollowPlaces
 * WHAT IT DOES: Keeps the six points that the screen effects of an animation aim at on the fighters or
 * effect sprites they were tied to.
 * HOW: Each point may have a number that says what it is tied to, one more than the number itself; its
 * place is looked up anew every frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFollowPlaces(void)
{
    u16 high = 0;

    wr16(gfx_work_7, 0);
    do {
        u8 tied = rd8(effect_point_ties + rd16(gfx_work_7));

        if (tied != 0) {
            u16 at;

            high = BattleGfxScriptPoint(W(HI(high), tied - 1));
            at = W(HI(high), rd8(gfx_work_7) << 1);
            wr8(action_points + at, rd8(script_point_x));
            wr8(action_points + 1 + at, rd8(script_point_y));
        }
        inc8(gfx_work_7);
    } while (rd8(gfx_work_7) != 6);
}

/*
 * @routine C1:423A BattleGfxPlayFighters
 * WHAT IT DOES: Moves on the animations that an action's script has started for the fighters.
 * HOW: Counts every fighter's picture time down, then looks, beginning after the one served last, for
 * one that is due, and shows only that one its next picture: at most one new picture goes to the
 * screen's memory at a time, and none while one is still waiting. An animation has a list of times and
 * one of pictures; the time 0 ends it, or starts it over if it is of the kind that repeats. A fighter
 * can also be told to show a single step and stay with it.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte.
 */
u16 BattleGfxPlayFighters(void)
{
    struct r_a16_x16 row;
    u16 fighter, list, at, high;
    u8 looked, value;

    for (at = 0; at < FIGHTERS; at++) {
        if (rd8(fighter_picture_time + at) != 0) {
            dec8(fighter_picture_time + at);
        }
    }
    fighter = rd8(animation_turn);
    for (looked = 0; looked < FIGHTERS; looked++) {
        if (rd8(fighter_animation + fighter) != 0) {
            if (rd8(fighter_picture_time + fighter) == 0) {
                break;
            }
        }
        fighter++;
        if (fighter == FIGHTERS) {
            fighter = 0;
        }
    }
    if (looked == FIGHTERS || rd8(sprites_held) != 0 || rd8(picture_send_state) != 0) {
        return 0;
    }

    wr16(gfx_work_1, fighter);
    fighter++;
    if (fighter == FIGHTERS) {
        fighter = 0;
    }
    wr8(animation_turn, LO(fighter));

    fighter = rd16(gfx_work_1);
    value = rd8(fighter_facing + fighter);
    if (value != rd8(fighter_animation_facing + fighter)) {
        wr8(fighter_animation_facing + fighter, value);
    } else {
        value = rd8(fighter_animation_facing + fighter);
    }
    wr8(product_factor_byte, value);
    wr8(product_factor_word, rd8(pose_list_lengths + fighter));
    wr8(product_factor_word + 1, rd8(pose_list_lengths_high + fighter));
    row = BattleGfxMultiplyWord();
    high = row.a;
    wr16(gfx_work_2, rd16(word_product));
    value = rd8(gfx_work_1);
    wr8(picture_fighter, value);
    list = W(HI(high), value << 1);

    fighter = rd16(gfx_work_1);
    wr8(fighter_animation_step + fighter, rd8(fighter_animation_step + fighter) + 1);
    value = rd8(fighter_single_step + fighter);
    if (value != 0) {
        wr8(fighter_animation_step + fighter, value - 1);
        wr8(fighter_animation + fighter, 0);
    }
    for (;;) {
        at = W(HI(high), rd8(fighter_animation_step + fighter));
        at = (u16)(at + rd16(fighter_time_lists + list));
        high = 0;
        value = rd8(pose_data + at);
        fighter = rd16(gfx_work_1);
        if (value != 0) {
            break;
        }
        if (rd8(fighter_animation + fighter) != PLAY_AGAIN) {
            wr8(fighter_animation + fighter, 0);
            return high;
        }
        fighter = rd16(gfx_work_1);
        wr8(fighter_animation_step + fighter, 0);
    }
    wr8(fighter_picture_time + fighter, value);
    at = rd8(fighter_animation_step + fighter);
    at = (u16)(at + rd16(gfx_work_2));
    at = (u16)(at + rd16(fighter_picture_lists + list));
    wr8(picture_number, rd8(pose_data + at));
    high = BattleGfxBuildPicture(high).a;
    wr8(picture_send_state, 2);
    return high;
}
