/* The boxes fighters take up on the field, and whether they touch each other or something in the
   way. */
#include "ct.h"

enum { MEMBERS = 3, FIGHTERS = 11 };

/*
 * @routine C1:283D BattleGfxFindAllBoxes
 * WHAT IT DOES: Notes where every fighter stands and works out his box.
 * HOW: Goes through all eleven. The places are copied to those that a step is tried with.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and the carry, always true.
 */
struct r_a16_c BattleGfxFindAllBoxes(void)
{
    u16 a = 0;
    u16 fighter;

    for (fighter = 0; fighter != FIGHTERS; fighter++) {
        if (rd8(fighter_present + fighter) == 0) {
            continue;
        }
        wr8(box_middle_x + fighter, rd8(fighter_x + fighter));
        wr8(box_middle_y + fighter, rd8(fighter_y + fighter));
        a = BattleGfxFindBox(a, fighter).a;
    }
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C1:285A BattleGfxFindBox
 * WHAT IT DOES: Works out one fighter's box from the place he is tried at.
 * HOW: Left and right are half his width to either side, held at the picture's edges; the top is
 * his height up. The bottom is 8 dots below his place, or at his place with a certain setting of
 * the battle.
 * WAITS: no.
 * Entry: the high byte of A; x, the fighter. Exit: the high byte of A, 0 if an edge was held; and
 * the carry of the last sum.
 */
struct r_a16_c BattleGfxFindBox(u16 a, u16 x)
{
    enum { NO_MARGIN = 0x04 };
    bool carry;
    u8 place, edge;

    place = rd8(box_middle_x + x);
    edge = (u8)(place - rd8(fighter_half_widths + x));
    if (!(place & 0x80) && (edge & 0x80)) {
        edge = 0;
        a = 0;
    }
    wr8(box_lefts + x, edge);

    place = rd8(box_middle_x + x);
    edge = (u8)(place + rd8(fighter_half_widths + x));
    if ((place & 0x80) && !(edge & 0x80)) {
        edge = 0xFF;
    }
    wr8(box_rights + x, edge);

    place = rd8(box_middle_y + x);
    edge = rd8(fighter_box_heights + x);
    carry = place >= edge;
    edge = (u8)(place - edge);
    if (!(place & 0x80) && (edge & 0x80)) {
        edge = 0;
        a = 0;
    }
    wr8(box_tops + x, edge);

    if (rd8(battle_setup_flags) & NO_MARGIN) {
        wr8(box_bottoms + x, rd8(box_middle_y + x));
    } else {
        carry = false;
        wr8(box_bottoms + x, add8(rd8(box_middle_y + x), 8, &carry));
    }
    return (struct r_a16_c){ a, carry };
}

/* Do the boxes of two fighters touch? Either corner of the one, or the two that are left, are held
   against the other's edges. */
static bool boxes_touch(u16 one, u16 other)
{
    u8 edge = rd8(box_lefts + one);

    if (edge >= rd8(box_lefts + other)) {
        if (edge > rd8(box_rights + other)) {
            return false;
        }
    } else {
        edge = rd8(box_rights + one);
        if (edge < rd8(box_lefts + other)) {
            return false;
        }
    }
    edge = rd8(box_tops + one);
    if (edge >= rd8(box_tops + other)) {
        return edge <= rd8(box_bottoms + other);
    }
    edge = rd8(box_bottoms + one);
    return edge >= rd8(box_tops + other);
}

/*
 * @routine C1:28B0 BattleGfxTouchesFighter
 * WHAT IT DOES: Tells whether a fighter's box touches that of another one.
 * HOW: Goes through all others who are there, not hidden and not out of the way for now, and stops
 * at the first that touches.
 * WAITS: no.
 * Entry: the fighter has a place of its own. Exit: 0 if he touches nobody, $80 for one of the
 * party, $81 for an enemy; the fighter; and true if he touches somebody.
 */
struct r_a16_x16_n BattleGfxTouchesFighter(void)
{
    u16 other;
    u16 fighter = rd16(gfx_work_1);

    for (other = 0; other != FIGHTERS; other++) {
        if (other == rd16(gfx_work_1) || rd8(fighter_present + other) == 0
            || (rd8(fighter_hidden + other) & 0x80) || (rd8(fighter_in_front + other) & 0x80)) {
            continue;
        }
        if (boxes_touch(fighter, other)) {
            return (struct r_a16_x16_n){ other < MEMBERS ? 0x80 : 0x81, fighter, true };
        }
    }
    return (struct r_a16_x16_n){ 0, fighter, false };
}

/*
 * @routine C1:2926 BattleGfxTouchesObstacle
 * WHAT IT DOES: Tells whether a fighter's box lies over a part of the field he cannot stand on.
 * HOW: The box is taken in squares of 16 dots and each is looked up in the field's map of 16 by 16
 * squares: bit 6 always stops him, bit 7 unless he may pass such squares.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: 0, or $FF and true if
 * something is in the way.
 */
struct r_a16_n BattleGfxTouchesObstacle(u16 a)
{
    enum { WALL = 0x40, HOLE = 0x80 };
    u16 fighter = rd16(gfx_work_1);
    u8 across, row;

    wr8(gfx_work_2, rd8(box_tops + fighter) >> 4);
    wr8(gfx_work_2 + 1, rd8(box_lefts + fighter) >> 4);
    wr8(gfx_work_3, (u8)((rd8(box_bottoms + fighter) >> 4) + 1));
    wr8(gfx_work_3 + 1, (u8)((rd8(box_rights + fighter) >> 4) + 1));
    do {
        wr8(gfx_work_4, 0);
        do {
            bool carry = false;
            u16 square;

            row = (u8)(rd8(gfx_work_2) << 4);
            row = add8(row, rd8(gfx_work_4), &carry);
            row = add8(row, rd8(gfx_work_2 + 1), &carry);
            square = W(HI(a), row);
            if (rd8(ground_map + square) & WALL) {
                return (struct r_a16_n){ 0xFF, true };
            }
            if (rd8(ground_free_mark) == 0 && (rd8(ground_map + square) & HOLE)) {
                return (struct r_a16_n){ 0xFF, true };
            }
            inc8(gfx_work_4);
            across = rd8(gfx_work_4);
            across = (u8)(across + rd8(gfx_work_2 + 1));
        } while (across < rd8(gfx_work_3 + 1));
        inc8(gfx_work_2);
        row = rd8(gfx_work_2);
    } while (row < rd8(gfx_work_3));
    return (struct r_a16_n){ 0, false };
}
