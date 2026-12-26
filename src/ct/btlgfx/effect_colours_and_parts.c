/* An action's moving colours and its sprite parts: each frame they go on to the next entry of their lists. */
#include "ct.h"

/*
 * @routine CC:F1E7 BattleGfxStepColourLoops
 * WHAT IT DOES: Runs the up to four colour loops of an action: each changes one sprite palette, or part of
 * one, to the next set of colours when its time is over.
 * HOW: A loop has a countdown, a first and a last step. Each step is two bytes in the effect's list: a colour
 * set and a byte with the palette part (bits 0 and 1, 8 bytes each) and the size (bit 7: 14 bytes, else 6).
 * The set's number times its size is its offset in one of two colour tables.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStepColourLoops(void)
{
    enum { LOOPS = 4, SMALL_SET = 6, LARGE_SET = 14, LARGE = 0x80 };
    u16 loop, entry, from;
    u8 step, last, to, size, high = 0;
    u32 sets;

    wr16(gfx_work_1, 0);
    do {
        loop = rd16(gfx_work_1);
        if (rd8(colour_loop_on + loop) != 0 && dec8(colour_loop_countdowns + loop) == 0) {
            wr8(colour_loop_countdowns + loop, rd8(colour_loop_periods + loop));
            inc8(colour_loop_steps + loop);
            step = rd8(colour_loop_first + loop);
            step = (u8)(step + rd8(colour_loop_steps + loop));
            last = rd8(colour_loop_last + loop);
            if (step > last) {
                wr8(colour_loop_steps + loop, 0);
                step = rd8(colour_loop_first + loop);
            }
            entry = W(high, step << 1);
            entry = (u16)(entry + rd16(action_colour_list));
            high = 0;
            wr16(gfx_work_2, 0);
            wr8(gfx_work_2, rd8(enemy_animation_bank + entry));
            size = rd8(enemy_animation_bank + 1 + entry);
            wr8(gfx_work_3, size);
            to = (u8)((size & 3) << 3);
            if (rd8(gfx_work_3) & LARGE) {
                size = LARGE_SET;
                sets = large_colour_sets;
            } else {
                size = SMALL_SET;
                sets = small_colour_sets;
            }
            wr8(byte_factor_1, size);
            wr8(byte_factor_2, rd8(gfx_work_2));
            high = HI(BattleGfxMultiplyBytes());
            from = rd16(byte_product);
            do {
                wr8(shown_sprite_palettes + 2 + to, rd8(sets + from));
                from++;
                to++;
            } while (dec8(byte_factor_1) != 0);
        }
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != LOOPS);
}

/*
 * @routine CC:F278 BattleGfxStepParts
 * WHAT IT DOES: Counts down the eight sprite parts of an action and moves those whose time is over on to
 * their next picture.
 * HOW: First all running countdowns go down by one, then every running part at 0 takes its next entry.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStepParts(void)
{
    enum { PARTS = 8 };
    u16 part;

    for (part = 0; part != PARTS; part++) {
        if (rd8(sprite_animation + part) != 0 && rd8(sprite_picture_time + part) != 0) {
            dec8(sprite_picture_time + part);
        }
    }
    wr16(gfx_work_1, 0);
    do {
        part = rd16(gfx_work_1);
        if (rd8(sprite_animation + part) != 0 && rd8(sprite_picture_time + part) == 0) {
            BattleGfxNextPartPicture();
        }
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != PARTS);
}

/* A signed byte stored as a word: the high byte follows the sign. */
static void store_signed(u32 low, u32 high, u8 value)
{
    wr8(low, value);
    wr8(high, (value & 0x80) ? 0xFF : 0);
}

/*
 * @routine CC:F2A9 BattleGfxNextPartPicture
 * WHAT IT DOES: Takes the next entry of one sprite part's list: its picture, its place beside the part's own
 * place and how long it stays.
 * HOW: The entry has 4 bytes: picture (bits 0 to 4) and end mark (bits 5 to 7), x, y, and time (bit 7:
 * mirrored). Its place is the part's list base, plus the list's number times its length in entries, plus the
 * step. At an end mark a part that loops (state 2) starts again next time, any other stops. The list's number
 * is compared with another one, but both ways give the same number: the original writes back what it read.
 * WAITS: no.
 * Entry: the part's number in the loop's counter. Exit: nothing.
 */
void BattleGfxNextPartPicture(void)
{
    enum { LOOPING = 2, MIRRORED = 0x20, STOPPED = 0x80 };
    u16 part, twice, entry, high;
    u8 list, step, v;

    part = rd16(gfx_work_1);
    list = rd8(sprite_facing + part);
    if (list == rd8(sprite_facing_before + part)) {
        list = rd8(sprite_facing + part);
    } else {
        wr8(sprite_facing + part, list);
    }
    wr8(byte_factor_1, list);
    wr8(byte_factor_2, (u8)(rd8(sprite_frame_list_marks + part) << 2));
    high = HI(BattleGfxMultiplyBytes());
    wr16(gfx_work_2, rd16(byte_product));
    twice = W(high, rd8(gfx_work_1) << 1);
    wr16(gfx_work_3, twice);

    part = rd16(gfx_work_1);
    step = (u8)(rd8(sprite_animation_step + part) + 1);
    if (step == 0) {
        if (rd8(sprite_single_step + part) != 0) {
            wr8(sprite_animation + part, 0);
        }
        high = 0;
    }
    wr8(sprite_animation_step + part, step);
    entry = (u16)(W(high, step) << 2);
    entry = (u16)(entry + rd16(gfx_work_2));
    entry = (u16)(entry + rd16(sprite_frame_lists + twice));

    wr8(gfx_work_11, 0);
    wr8(script_command_mode, 0);
    part = rd16(gfx_work_1);
    v = rd8(party_animation_bank + 3 + entry);
    if (v & 0x80) {
        inc8(script_command_mode);
        v &= 0x7F;
    }
    wr8(sprite_picture_time + part, v);
    twice = rd16(gfx_work_3);
    store_signed(sprite_shift_x + twice, sprite_shift_x + 1 + twice, rd8(party_animation_bank + 1 + entry));
    store_signed(sprite_shift_y + twice, sprite_shift_y + 1 + twice, rd8(party_animation_bank + 2 + entry));

    part = rd16(gfx_work_1);
    if (rd8(party_animation_bank + entry) & 0xE0) {
        if (rd8(sprite_animation + part) == LOOPING) {
            wr8(sprite_animation_step + part, 0xFF);
        } else {
            wr8(sprite_animation + part, 0);
            wr8(gfx_work_11, STOPPED);
        }
    }
    v = rd8(party_animation_bank + entry) & 0x1F;
    wr8(sprite_pictures + part, v | rd8(gfx_work_11));
    if (rd8(script_command_mode) != 0) {
        set8(sprite_pictures + part, MIRRORED);
    }
}

/*
 * @routine CC:F365 BattleGfxMultiplyBytes
 * WHAT IT DOES: Multiplies two bytes for the battle graphics.
 * HOW: The hardware multiplier; each factor is also kept where the frame routine can put it back if it
 * interrupts.
 * WAITS: no.
 * Entry: the factors in their two places. Exit: the product in the word behind them, A's high byte 0.
 */
u16 BattleGfxMultiplyBytes(void)
{
    u8 factor;

    factor = rd8(byte_factor_1);
    wr8(irq_kept_factor_a, factor);
    wr8(WRMPYA, factor);
    factor = rd8(byte_factor_2);
    wr8(irq_kept_factor_b, factor);
    wr8(WRMPYB, factor);
    wr16(byte_product, rd16(RDMPYL));
    return 0;
}
