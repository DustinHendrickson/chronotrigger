/*
 * What battle does with its picture once a frame, after the transfers: glowing colours, the frame counters,
 * the button combinations, damage numbers that bounce, steps and trails of the figures.
 *
 * There are eleven figures: 0 to 2 the party, 3 to 10 the enemies.
 */
#include "ct.h"

enum { FIGURES = 11, ENEMIES = 8 };

/* Turns twelve colours of one sprite palette round by one place. */
static void turn_sprite_colours(void)
{
    u16 at = 0x0016;

    wr16(mover_now, rd16(shown_sprite_palettes + 152));
    do {
        wr16(shown_sprite_palettes + 130 + at, rd16(shown_sprite_palettes + 128 + at));
        at -= 2;
    } while (!(at & 0x8000));
    wr16(shown_sprite_palettes + 130, rd16(mover_now));
}

/* Moves colours up one place, from the last of a row down; the row's last one comes back in below them. The
   count is in the scratch word already. */
static void turn_row(u16 last)
{
    u16 at = last;

    wr16(mover_now, rd16(shown_palettes + at));
    at -= 2;
    do {
        wr16(shown_palettes + 2 + at, rd16(shown_palettes + at));
        at -= 2;
    } while (dec16(mover_word_offset) != 0);
    wr16(shown_palettes + 2 + at, rd16(mover_now));
}

/* The same for a stretch of the background's colours: from a first colour to the end of its row, then all
   rows that follow, without their colour 0. */
static void turn_background_colours(void)
{
    u16 last;
    u16 next;

    wr8(mover_now, rd8(special_enemy_colours) & 0x0F);
    wr16(mover_word_offset, (u8)(0x0F - rd8(mover_now)));
    last = (u16)((rd8(special_enemy_colours) | 0x0F) << 1);
    wr16(mover_long_offset, last);
    turn_row(last);

    wr16(mover_long_offset, (u16)((u8)((rd8(special_enemy_colours) | 0x0F) + 0x10) << 1));
    do {
        wr16(mover_word_offset, 14);
        turn_row(rd16(mover_long_offset));
        next = (u16)(rd16(mover_long_offset) + 0x20);
        wr16(mover_long_offset, next);
    } while ((next & 0xFF00) == 0);
}

/* Gives one of the pointer's four sprites the figures' priority. */
static void set_pointer_priority(u32 attributes)
{
    u8 kept = rd8(attributes) & 0xF1;

    wr8(attributes, kept | rd8(cursor_sprite_marks));
}

/* In a battle that plays by itself any button ends it, after a countdown of brightness. True when it is
   over. */
static bool demo_was_ended(void)
{
    u8 left;

    if ((rd8(battle_setup_flags) & 0x20) == 0) {
        return false;
    }
    left = rd8(JOY1L);
    if ((left | rd8(JOY1H)) != 0) {
        wr8(demo_button_pressed, 1);
    }
    if (rd8(demo_button_pressed) == 0) {
        return false;
    }
    left = (u8)(rd8(battle_brightness) - 1);
    wr8(battle_brightness, left);
    if (left != 0) {
        return false;
    }
    wr8(colour_band_blue + 122, 0x80);
    return true;
}

/* L and R held together: after two seconds the party tries to run, more every frame. */
static void count_escape(void)
{
    enum { L_AND_R = 0x30, TWO_SECONDS = 0x78, NO_ESCAPE = 0x0080 };

    if ((rd8(JOY1L) & L_AND_R) == L_AND_R) {
        inc16(escape_held_frames);
        if (rd16(escape_held_frames) >= TWO_SECONDS && (rd16(battle_setup_flags) & NO_ESCAPE) == 0) {
            inc16(escape_effort);
        }
    } else {
        wr8(escape_tried, 0);
        wr8(escape_held_frames, 0);
        wr8(escape_held_frames + 1, 0);
    }
}

/*
 * @routine CF:E58A BattleGfxFrameWork
 * WHAT IT DOES: One frame of battle's picture: colours that glow or turn, the timers, the demo's end, running
 * away with L and R, moves of figures and effects, and at last the new sprite list.
 * HOW: The flag that lets low hit points blink flips every 12 frames; the pointer's colour goes through 62
 * steps. A 32-bit frame counter runs for the length of the battle. A script can have twelve colours of one
 * sprite palette, and a stretch of the background's, turn round at a rate. The sprite list is not made anew
 * while it is held. Clearing the wait flag at the end lets the main program go on.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing. When a button ended a demo battle it goes to the
 * restart of the game and does not come back.
 */
void BattleGfxFrameWork(u16 a)
{
    struct r_a16_y8 glow;
    u16 at;
    u16 low;
    bool carry;
    u8 step;
    u8 priority;
    u8 kept;
    u16 high;

    if (dec8(start_frame_countdown) == 0) {
        wr8(start_frame_countdown, 12);
        wr8(low_life_blink, rd8(low_life_blink) ^ 0x01);
    }
    if (rd8(joined_enemy_mark) != 0) {
        wr8(battler_palettes + 9, rd8(battler_palettes + 3));
    }
    glow = BattleGfxGlowMembers(a);
    high = glow.a & 0xFF00;

    /* The pointer's colour. */
    inc8(sort_step);
    step = rd8(sort_step);
    if (step == 0x3E) {
        step = 0;
        high = 0;
        wr8(sort_step, 0);
    }
    at = (u16)(high | (u8)(step << 1));
    if (rd8(other_palettes_count) != 0) {
        priority = rd8(cursor_sprite_marks) ^ 0x08;
    } else {
        priority = rd8(cursor_sprite_marks);
    }
    if ((priority & 0x08) == 0) {
        wr8(shown_sprite_palettes + 60, rd8(pointer_colours + at));
        wr8(shown_sprite_palettes + 61, rd8(pointer_colours + 1 + at));
    } else {
        wr8(shown_sprite_palettes + 188, rd8(pointer_colours + at));
        wr8(shown_sprite_palettes + 189, rd8(pointer_colours + 1 + at));
    }

    carry = false;
    low = add16(rd16(battle_frames), 1, &carry);
    wr16(battle_frames, low);
    low = add16(rd16(battle_frames + 2), 0, &carry);
    wr16(battle_frames + 2, low);

    if (rd8(colour_round_on) != 0 && dec8(colour_round_countdown) == 0) {
        wr8(colour_round_countdown, rd8(colour_round_period));
        turn_sprite_colours();
        if (rd8(background_colours_round) != 0) {
            turn_background_colours();
        }
    }

    set_pointer_priority(sprite_table + 3);
    set_pointer_priority(sprite_table + 7);
    set_pointer_priority(sprite_table + 11);
    set_pointer_priority(sprite_table + 15);
    kept = rd8(menu_member_or_priority);

    if (demo_was_ended()) {
        SystemReset(glow.y);
        return;
    }
    if (rd8(action_playing) == 0) {
        count_escape();
    }

    inc8(action_frame_count);
    if ((rd8(action_frame_count) & 0x03) == 0) {
        inc8(quarter_frame_count);
    }

    high = BattleGfxStepPaths(0);
    if (rd8(action_playing) != 0) {
        high = BattleGfxStepFigures();
        BattleGfxCarryEffects();
        BattleGfxKeepTrails();
        high = BattleGfxBounceNumbers(high);
    }
    if (rd8(leading_enemy_present) != 0) {
        BattleGfxKeepFormation(high);
    }
    if (rd8(sprites_held) == 0) {
        if (rd8(action_playing) != 0 && rd8(picture_send_state) == 2) {
            dec8(picture_send_state);
        }
        BattleGfxBuildSpriteList(high);
    }
    wr8(battle_frame_awaited, 0);
    wr8(menu_member_or_priority, kept);
}

/*
 * @routine CF:E781 BattleGfxBounceNumbers
 * WHAT IT DOES: Lets the damage numbers over the figures bounce, one step a frame.
 * HOW: Two tables of steps for the height, one for figures with a mark of their own; $80 ends them and with
 * it the bounce. Each figure's step is added to the height of its four digit sprites.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0 after a step, else as it came.
 */
u16 BattleGfxBounceNumbers(u16 a)
{
    u16 step;
    u16 figure;
    u16 sprite;
    u8 height;

    if (rd8(numbers_bounce) == 0) {
        return a;
    }
    step = (u16)((a & 0xFF00) | rd8(number_bounce_step));
    if (rd8(number_bounce_steps + step) == 0x80) {
        wr8(numbers_bounce, 0);
        return a;
    }
    for (figure = 0; figure != FIGURES; figure++) {
        if (rd8(shadow_off + figure) == 0) {
            wr8(number_bounce_height + figure, rd8(number_bounce_steps + step));
        } else {
            wr8(number_bounce_height + figure, rd8(number_bounce_steps_other + step));
        }
    }
    inc8(number_bounce_step);

    sprite = 0;
    for (figure = 0; figure != FIGURES; figure++) {
        wr8(mover_now, 4);
        do {
            height = rd8(number_sprites + 1 + sprite);
            height = (u8)(height + rd8(number_bounce_height + figure));
            wr8(number_sprites + 1 + sprite, height);
            sprite += 4;
        } while (dec8(mover_now) != 0);
    }
    return 0;
}

/*
 * @routine CF:E7D7 BattleGfxGlowMembers
 * WHAT IT DOES: Makes two colours in the palettes of party members glow, for those whose state asks for it.
 * HOW: A member's state picks a table of 62 colours; a place in it runs on by one colour a frame. The colour
 * goes to numbers 1 and 12 of the member's palette. Not while the screen's palettes are swapped, nor for a
 * figure that has no palette (8).
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0 after any member glowed, else as it came; y, the
 * place of member 0's palette if that member glowed, else 0.
 */
struct r_a16_y8 BattleGfxGlowMembers(u16 a)
{
    enum { MEMBERS = 3, NO_PALETTE = 8, TABLE_BYTES = 0x7C };
    u16 high = a & 0xFF00;
    u16 member;
    u16 colour;
    u16 table;
    u16 at;
    u8 palette;
    u8 y;

    wr16(mover_now, MEMBERS - 1);
    do {
        member = rd8(mover_now);
        y = (u8)member;
        if (rd8(member_glow + member) != 0 && rd8(other_palettes_count) == 0) {
            table = (u16)(high | (u8)(rd8(wanted_state_looks + member) << 1));
            at = (u16)(high | rd8(member_glow_place + member));
            colour = (u16)(at + rd16(glow_colour_places + table));
            high = 0;
            palette = rd8(battler_palettes + member);
            if (palette != NO_PALETTE) {
                y = (u8)(palette << 4);
                wr8(shown_sprite_palettes + 2 + y, rd8(glow_colours + colour));
                wr8(shown_sprite_palettes + 24 + y, rd8(glow_colours + colour));
                wr8(shown_sprite_palettes + 3 + y, rd8(glow_colours + 1 + colour));
                wr8(shown_sprite_palettes + 25 + y, rd8(glow_colours + 1 + colour));
                at = rd16(mover_now);
                inc8(member_glow_place + at);
                inc8(member_glow_place + at);
                if (rd8(member_glow_place + at) == TABLE_BYTES) {
                    wr8(member_glow_place + at, 0);
                }
            }
        }
    } while (!(dec8(mover_now) & 0x80));
    return (struct r_a16_y8){ high, y };
}

/*
 * @routine CF:EC78 BattleGfxStepFigures
 * WHAT IT DOES: Moves the figures that are on a hop of eight steps.
 * HOW: A figure on a hop has the number of its last steps still to go and the number of the hop, which picks
 * eight steps across and eight down in two tables.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxStepFigures(void)
{
    enum { STEPS = 8 };
    u16 figure;
    u16 step;
    u8 way;

    for (figure = 0; figure != FIGURES; figure++) {
        if (rd8(fighter_on_path + figure) == 0 || (rd8(path_step_countdown + figure) & 0x80)) {
            continue;
        }
        wr16(mover_now, (u8)(STEPS - 1 - rd8(path_step_countdown + figure)));
        step = (u16)(rd8(path_turn + figure) << 3);
        step = (u16)(step + rd16(mover_now));
        way = rd8(hop_way_x + step);
        wr8(fighter_x + figure, (u8)(way + rd8(fighter_x + figure)));
        way = rd8(hop_way_y + step);
        wr8(fighter_y + figure, (u8)(way + rd8(fighter_y + figure)));
        wr8(path_step_countdown + figure, (u8)(rd8(path_step_countdown + figure) - 1));
    }
    return 0;
}

/*
 * @routine CF:ECC2 BattleGfxCarryEffects
 * WHAT IT DOES: Keeps the effect sprites that hang on something at their holder's place.
 * HOW: Eight effects, last one first. An effect's holder byte has bit 7 for none, bit 6 for another effect
 * (low three bits), else it is a figure. Places of effects are words.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCarryEffects(void)
{
    u8 effect;
    u8 holder;
    u8 own;

    wr16(mover_now, 7);
    do {
        effect = rd8(mover_now);
        holder = rd8(sprite_leader + effect);
        if (holder & 0x80) {
            continue;
        }
        own = (u8)(effect << 1);
        if ((holder & 0x40) == 0) {
            holder = rd8(sprite_leader + effect);
            wr8(sprite_x + own, rd8(fighter_x + holder));
            wr8(sprite_x + 1 + own, 0);
            wr8(sprite_y + own, rd8(fighter_y + holder));
            wr8(sprite_y + 1 + own, 0);
        } else {
            holder = (u8)((rd8(sprite_leader + effect) & 0x07) << 1);
            wr8(sprite_x + own, rd8(sprite_x + holder));
            wr8(sprite_x + 1 + own, rd8(sprite_x + 1 + holder));
            wr8(sprite_y + own, rd8(sprite_y + holder));
            wr8(sprite_y + 1 + own, rd8(sprite_y + 1 + holder));
        }
    } while (!(dec8(mover_now) & 0x80));
}

/*
 * @routine CF:ED18 BattleGfxKeepTrails
 * WHAT IT DOES: Remembers where the figures that leave a trail have been: four places back, for the copies
 * drawn behind them.
 * HOW: Every so many frames, each figure's places move down one in the row and the present one, with its
 * offset, goes in at the top. The high bytes tell places left or above the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxKeepTrails(void)
{
    u8 figure = FIGURES - 1;
    u8 offset;
    u8 place;
    bool carry;

    for (;; figure--) {
        if (rd8(after_image_mark + figure) != 0 && dec8(after_image_countdown + figure) == 0) {
            wr8(after_image_countdown + figure, rd8(after_image_delay + figure));

            wr8(after_image_4_x + figure, rd8(after_image_3_x + figure));
            wr8(after_image_3_x + figure, rd8(after_image_2_x + figure));
            wr8(after_image_2_x + figure, rd8(after_image_1_x + figure));
            wr8(after_image_4_x_high + figure, rd8(after_image_3_x_high + figure));
            wr8(after_image_3_x_high + figure, rd8(after_image_2_x_high + figure));
            wr8(after_image_2_x_high + figure, rd8(after_image_1_x_high + figure));
            wr8(after_image_1_x_high + figure, 0);
            offset = rd8(fighter_shift_x + figure);
            if (offset & 0x80) {
                dec8(after_image_1_x_high + figure);
            }
            carry = false;
            place = add8(offset, rd8(fighter_x + figure), &carry);
            wr8(after_image_1_x + figure, place);
            place = add8(rd8(after_image_1_x_high + figure), 0, &carry);
            wr8(after_image_1_x_high + figure, place);

            wr8(after_image_4_y + figure, rd8(after_image_3_y + figure));
            wr8(after_image_3_y + figure, rd8(after_image_2_y + figure));
            wr8(after_image_2_y + figure, rd8(after_image_1_y + figure));
            wr8(after_image_4_y_high + figure, rd8(after_image_3_y_high + figure));
            wr8(after_image_3_y_high + figure, rd8(after_image_2_y_high + figure));
            wr8(after_image_2_y_high + figure, rd8(after_image_1_y_high + figure));
            wr8(after_image_1_y_high + figure, 0);
            offset = rd8(fighter_shift_y + figure);
            if (offset & 0x80) {
                dec8(after_image_1_y_high + figure);
            }
            carry = false;
            place = add8(offset, rd8(fighter_y + figure), &carry);
            wr8(after_image_1_y + figure, place);
            place = add8(rd8(after_image_1_y_high + figure), 0, &carry);
            wr8(after_image_1_y_high + figure, place);
        }
        if (figure == 0) {
            return;
        }
    }
}

/*
 * @routine CF:F9D3 BattleGfxKeepFormation
 * WHAT IT DOES: Keeps all enemies at fixed distances from one of them, in battles where they move as one.
 * HOW: Each enemy that is there gets the leader's place plus its own two offsets, last one first; the leader
 * is placed the same way when its turn comes.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxKeepFormation(u16 a)
{
    u16 leader = (u16)((a & 0xFF00) | rd8(leading_enemy));
    u16 enemy = ENEMIES;
    u8 place;

    while (enemy-- != 0) {
        if (rd8(enemies_present + enemy) != 0) {
            place = rd8(fighter_x + 3 + leader);
            wr8(fighter_x + 3 + enemy, (u8)(place + rd8(enemy_leader_distance_x + enemy)));
            place = rd8(fighter_y + 3 + leader);
            wr8(fighter_y + 3 + enemy, (u8)(place + rd8(enemy_leader_distance_y + enemy)));
        }
    }
}
