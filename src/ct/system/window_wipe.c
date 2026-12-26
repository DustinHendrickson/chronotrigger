/* A window whose edge runs across the screen at another speed on each line, and the random numbers it uses.
   */
#include "ct.h"

enum {
    OPENING = 1,                /* the edges go from column 0 to the right */
    CLOSING = 2,                /* and back */
    LINES = 0x00E0,
    WORK_TABLE = 0x01C0,        /* behind the two tables that are shown in turn: where each line stands */
    STEPS = 0x20,
    CLIPPED_HIGH = 0x03         /* what the clipped sum leaves in the unused half of the register */
};

/* The next number: a byte of bank $C0 at a place only the numbers before it know. */
static u8 next_number(void)
{
    u8 number = rd8(rd24(window_shape_work_55));

    wr8(window_shape_work_55, number);
    return number;
}

/*
 * @routine C3:01E4 SystemWindowWipe
 * WHAT IT DOES: One frame of a ragged wipe: each screen line's edge runs to the right (or back to the left)
 * at a speed of its own until the whole screen is covered or free.
 * HOW: The first frame fills the work table with 0, or with $FF for the way back. Each frame then moves every
 * line's edge by 8 to 11 columns, the same for a handful of lines at a time, holds it at the screen's rim and
 * writes it to the work table and to one of the two tables shown, by the step's lowest bit. The sizes of the
 * handfuls and their speeds come from a chain of bytes in bank $C0 that begins at a random place. On the way
 * back, a line that stops at the rim leaves a 3 in the high half of the count, so that the next speed drawn
 * then holds for all the lines that are left. After 32 steps the wipe stops itself.
 * WAITS: no.
 * Entry: noise any number, it stirs the random numbers; the way (0 nothing, 1, 2), the step, and the tables'
 * address and bank in work RAM. Exit: nothing; the registers are kept.
 */
void SystemWindowWipe(u8 noise)
{
    struct r_a8_c start;
    u16 line, run, shown;
    u8 step, bank, high, way;
    bool carry, more;

    if (rd8(window_shape_work_50) != 0) {
        step = rd8(window_shape_work_51);
        if (step == 0) {
            u8 table;

            wr8(window_scratch, 0);
            if (rd8(window_shape_work_50) != OPENING) {
                wr8(window_scratch, 0xFF);
            }
            line = (u16)(rd16(window_shape_work_52) + WORK_TABLE);
            table = rd16(corner_side_from_x + 1) & 1 ? 0x7F : 0x7E;
            wr16(AT(table, line), rd16(window_scratch));
            move_up(AT(table, line + 1), AT(table, line), LINES - 1);
            noise = LO(line + LINES - 1);
        }
        step++;
        wr8(window_shape_work_51, step);
        more = (u8)(step - STEPS) >> 7;
    } else {
        more = false;
        step = 0;
    }
    if (!more) {
        wr8(window_shape_work_51, 0);
        wr8(window_shape_work_50, 0);
        SystemWindowDone(0, 0);        /* the caller's registers, which nothing here changes */
        return;
    }

    wr8(corner_side_to_x, 0xC0);
    wr8(window_shape_work_55 + 1, 0xFE);
    start = SystemRandom(0xFE, noise, step >= STEPS, 0x00);
    wr8(window_shape_work_55, start.a);
    line = (u16)(rd16(window_shape_work_52) + WORK_TABLE);
    wr16(window_scratch + 4, (u16)(line + LINES));
    carry = rd16(window_shape_work_51) & 1;
    shown = rd16(window_shape_work_52);
    if (!carry) {
        shown = (u16)(shown + LINES);
    }
    wr16(WMADDL, shown);
    bank = rd8(corner_side_from_x + 1);
    wr8(WMADDH, bank);

    run = 1;
    high = 0;
    way = rd8(window_shape_work_50);
    carry = way >= CLOSING;
    do {
        u8 edge;
        u16 end;

        run--;
        if (run == 0) {
            run = W(high, add8(next_number() & 0x1F, 3, &carry));
            wr8(window_scratch + 2, add8(next_number() & 0x03, 8, &carry));
        }
        edge = rd8(AT(bank, line));
        if (way == CLOSING) {
            edge = sub8(edge, rd8(window_scratch + 2), &carry);
            if (edge & 0x80 && !carry) {
                edge = 0;
                high = CLIPPED_HIGH;
            }
        } else {
            edge = add8(edge, rd8(window_scratch + 2), &carry);
            if (carry) {
                edge = 0xFF;
            }
        }
        wr8(WMDATA, edge);
        wr8(AT(bank, line), edge);
        line++;
        end = rd16(window_scratch + 4);
        carry = line >= end;
        more = line != end;
    } while (more);
    SystemWindowDone(0, 0);
}

/* The stirring at both widths: 1 or 2 bytes. */
static u16 place_of(u32 place, bool wide)
{
    return wide ? rd16(place) : rd8(place);
}

static u16 stir(u16 number, u16 noise, bool wide, bool *carry, u8 bank)
{
    u16 mask = wide ? 0xFFFF : 0x00FF;
    int top = wide ? 15 : 7;
    u16 old, v;

#define ADD(value) do { \
        u32 total = (u32)number + ((value) & mask) + *carry; \
        *carry = total > mask; \
        number = (u16)(total & mask); \
    } while (0)
#define KEEP() do { \
        if (wide) { \
            wr16(scene_random, number); \
        } else { \
            wr8(scene_random, (u8)number); \
        } \
    } while (0)

    old = number;
    number = (u16)((number << 1 | *carry) & mask);
    *carry = old >> top & 1;
    v = place_of(scene_random, wide);
    ADD(v);
    KEEP();
    number = noise;
    v = place_of(scene_random, wide);
    ADD(v);
    v = place_of(frame_count, wide);
    ADD(v);
    v = place_of(AT(bank, SLHV), wide);
    *carry = number >= v;
    v = place_of(AT(bank, OPHCT), wide);
    ADD(v);
    v = (u16)~place_of(AT(bank, OPVCT), wide);
    ADD(v);
    v = place_of(scene_random, wide);
    ADD(v);
    v = place_of(system_scene_scratch, wide);
    ADD(v);
    number ^= place_of(system_scene_scratch + 2, wide);
    v = place_of(system_scene_scratch + 4, wide);
    ADD(v);
    v = (u16)~place_of(AT(bank, OPVCT), wide);
    ADD(v);
    KEEP();
#undef ADD
#undef KEEP
    return number;
}

/*
 * @routine C3:02DD SystemRandom
 * WHAT IT DOES: Gives a random number.
 * HOW: Stirs the last one together with what the caller had in its registers, the frame counter, three places
 * the arithmetic uses, and the point of the screen the beam has reached, which reading the latch register
 * takes down. Entered with 16-bit registers it does the same to a word, which also stirs the place after the
 * kept number. A caller whose data bank is work RAM gets what lies there at the same addresses instead of the
 * beam's place.
 * WAITS: no.
 * Entry: number and noise any numbers, carry any, the caller's data bank. Exit: the number and the last
 * carry.
 */
struct r_a8_c SystemRandom(u8 number, u8 noise, bool carry, u8 bank)
{
    u8 result = (u8)stir(number, noise, false, &carry, bank);

    return (struct r_a8_c){ result, carry };
}

struct r_a16_c SystemRandom_a16(u16 number, u16 noise, bool carry, u8 bank)
{
    u16 result = stir(number, noise, true, &carry, bank);

    return (struct r_a16_c){ result, carry };
}
