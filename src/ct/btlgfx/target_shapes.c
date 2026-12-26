/* Areas on the battlefield: who stands in a row, a triangle, a line or a circle. What they find goes
   into the list of targets, from its second place on. */
#include "ct.h"

enum { MEMBERS = 3, FIGHTERS = 11 };

/* Which fighters to go through: the enemies, or the party if the flag for it is up; true then. */
static bool choose_range(void)
{
    BattleGfxEmptyTargets();
    wr16(gfx_work_7, FIGHTERS);
    wr16(gfx_work_11, MEMBERS);
    if (rd8(search_area_figures) != 0) {
        wr16(gfx_work_7, MEMBERS);
        wr16(gfx_work_11, 0);
        return true;
    }
    return false;
}

/* On to the next fighter; false after the last. */
static bool next_fighter(void)
{
    u8 fighter;

    inc8(gfx_work_11);
    fighter = rd8(gfx_work_11);
    return fighter != rd8(gfx_work_7);
}

/* Is he there, not hidden, not fallen and not barred? */
static bool can_be_hit(u16 fighter)
{
    return rd8(fighter_present + fighter) != 0 && !(rd8(fighter_hidden + fighter) & 0x80)
        && rd8(fighter_is_out + fighter) == 0 && rd8(fighter_sits_out + fighter) == 0;
}

static void take_fighter(u16 *found)
{
    wr8(area_fighters_found + 1 + *found, rd8(gfx_work_11));
    (*found)++;
}

/*
 * @routine C1:2332 BattleGfxFindInRow
 * WHAT IT DOES: Lists those who stand at about the same height as a certain fighter.
 * HOW: From 32 dots above him to 32 below, held inside the picture. He himself goes to the front
 * of the list.
 * WAITS: no.
 * Entry: the high byte of A; the fighter, and whether the party is meant, have places of their
 * own. Exit: 0, and the carry, always true.
 */
struct r_a16_c BattleGfxFindInRow(u16 a)
{
    enum { REACH = 0x20 };
    u16 middle = W(HI(a), rd8(search_area_figures + 1));
    u16 found = 0;
    u8 height;

    wr16(gfx_work_5, middle);
    height = rd8(fighter_y + middle);
    if (height >= REACH) {
        height = (u8)(height - REACH);
    } else {
        height = 0;
    }
    wr8(gfx_work_3 + 1, height);
    height = rd8(fighter_y + middle);
    wr8(gfx_work_4 + 1, height > 0xFF - REACH ? 0xFF : (u8)(height + REACH));
    choose_range();
    do {
        u16 fighter = rd16(gfx_work_11);

        if (fighter == rd16(gfx_work_5) || !can_be_hit(fighter)) {
            continue;
        }
        height = rd8(fighter_y + fighter);
        if (height >= rd8(gfx_work_3 + 1) && height <= rd8(gfx_work_4 + 1)) {
            take_fighter(&found);
        }
    } while (next_fighter());
    wr8(area_fighters_found, rd8(gfx_work_5));
    return (struct r_a16_c){ 0, true };
}

/* Two bytes change places; the first has been read already. */
static void swap_bytes(u8 kept, u32 one, u32 other)
{
    wr8(one, rd8(other));
    wr8(other, kept);
}

/* Two of the triangle's corners change places. A corner is two bytes, across and down. */
static void swap_corners(u8 across, u32 one, u32 other)
{
    swap_bytes(across, one, other);
    swap_bytes(rd8(one + 1), one + 1, other + 1);
}

/* The same, but the byte for down goes first. */
static void swap_corners_down_first(u8 down, u32 one, u32 other)
{
    swap_bytes(down, one + 1, other + 1);
    swap_bytes(rd8(one), one, other);
}

static void set_from(u32 corner)
{
    wr8(way_start_x, rd8(corner));
    wr8(way_start_y, rd8(corner + 1));
}

static void set_to(u32 corner)
{
    wr8(way_end_x, rd8(corner));
    wr8(way_end_y, rd8(corner + 1));
}

/* Is the angle that was just worked out between two others? If `turns_over` is set the two lie to
   either side of the angle 0. */
static bool is_between(u32 first, u32 last, bool turns_over)
{
    u8 angle, edge;

    if (turns_over) {
        edge = rd8(last);
        if (edge >= rd8(way_angle)) {
            return true;
        }
        angle = rd8(way_angle);
        return angle >= rd8(first);
    }
    angle = rd8(way_angle);
    if (angle < rd8(first)) {
        return false;
    }
    edge = rd8(last);
    return edge >= rd8(way_angle);
}

/* Puts the three corners in order: the leftmost is the third and the rightmost the second; then, by
   their heights, so that going round them is always the same way. */
static void order_corners(void)
{
    enum { ACROSS = 0, DOWN = 1 };
    const u32 a = gfx_work_1, b = gfx_work_2, c = gfx_work_3;
    u8 one = rd8(c + ACROSS);

    if (one >= rd8(a + ACROSS)) {
        swap_corners(one, c, a);
    }
    one = rd8(c + ACROSS);
    if (one >= rd8(b + ACROSS)) {
        swap_corners(one, c, b);
    }
    one = rd8(a + ACROSS);
    if (one >= rd8(b + ACROSS)) {
        swap_corners(one, a, b);
    }

    one = rd8(c + ACROSS);
    if (one == rd8(a + ACROSS)) {
        one = rd8(c + DOWN);
        if (one < rd8(a + DOWN)) {
            swap_corners_down_first(one, c, a);
        }
        return;
    }
    one = rd8(a + ACROSS);
    if (one == rd8(b + ACROSS)) {
        one = rd8(b + DOWN);
        if (one < rd8(a + DOWN)) {
            swap_corners_down_first(one, b, a);
        }
        return;
    }
    one = rd8(a + DOWN);
    if (one <= rd8(b + DOWN)) {
        one = rd8(a + DOWN);
        if (one <= rd8(c + DOWN)) {
            return;
        }
    }
    swap_corners(rd8(c + ACROSS), c, b);
}

/*
 * @routine C1:23A4 BattleGfxFindInTriangle
 * WHAT IT DOES: Lists the enemies who stand inside the triangle whose corners are the three
 * members of the party.
 * HOW: The corners are put in order by where they lie across the screen. From each corner the
 * angles to the two others are worked out; an enemy is inside if its angle from every corner lies
 * between those two. Where the pair goes over angle 0 a flag turns the test round.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and the carry.
 */
struct r_a16_c BattleGfxFindInTriangle(void)
{
    u16 a = 0;
    u16 found = 0;
    u8 i, last;

    wr16(gfx_work_8, 0);
    wr16(gfx_work_9, 0);
    for (i = 0; i != MEMBERS; i++) {
        wr8(gfx_work_1 + i * 2, rd8(fighter_x + i));
        wr8(gfx_work_1 + 1 + i * 2, rd8(fighter_y + i));
    }
    order_corners();

    set_from(gfx_work_1);
    set_to(gfx_work_2);
    wr8(gfx_work_4, LO(BattleGfxAngleBetween()));
    set_to(gfx_work_3);
    wr8(gfx_work_4 + 1, LO(BattleGfxAngleBetween()));
    set_from(gfx_work_2);
    wr8(gfx_work_5, LO(BattleGfxAngleBetween()));
    set_to(gfx_work_1);
    wr8(gfx_work_5 + 1, LO(BattleGfxAngleBetween()));
    set_from(gfx_work_3);
    wr8(gfx_work_6, LO(BattleGfxAngleBetween()));
    set_to(gfx_work_2);
    wr8(gfx_work_6 + 1, LO(BattleGfxAngleBetween()));
    for (i = 0; i != MEMBERS; i++) {
        last = rd8(gfx_work_4 + 1 + i * 2);
        if (last < rd8(gfx_work_4 + i * 2)) {
            inc8(gfx_work_8 + i);
        }
    }

    BattleGfxEmptyTargets();
    wr16(gfx_work_7, FIGHTERS);
    wr16(gfx_work_11, MEMBERS);
    do {
        u16 fighter = rd16(gfx_work_11);

        if (!can_be_hit(fighter)) {
            continue;
        }
        wr8(way_end_x, rd8(fighter_x + fighter));
        wr8(way_end_y, rd8(fighter_y + fighter));
        for (i = 0; i != MEMBERS; i++) {
            set_from(gfx_work_1 + i * 2);
            a = BattleGfxAngleBetween();
            if (!is_between(gfx_work_4 + i * 2, gfx_work_4 + 1 + i * 2, rd8(gfx_work_8 + i) != 0)) {
                break;
            }
        }
        if (i == MEMBERS) {
            take_fighter(&found);
        }
    } while (next_fighter());
    return BattleGfxCloseListGap(a, true);
}

/*
 * @routine C1:25A3 BattleGfxFindInLine
 * WHAT IT DOES: Lists those who stand on a line from one fighter through another, or between the
 * two.
 * HOW: Two points are set out to either side of the line at half its width, 8 dots for each step
 * of the size: both beside the first fighter for a line that goes on for ever, one beside each for
 * an area that ends at the second. From each point there is a quarter turn within which a fighter
 * must be seen; he must be in both. The fighter aimed at is left out and goes to the front of the
 * list.
 * WAITS: no.
 * Entry: the high byte of A; the two fighters, the size and the kind have places of their own.
 * Exit: the high byte of A, and the carry.
 */
struct r_a16_c BattleGfxFindInLine(u16 a)
{
    enum { QUARTER = 0x40, HALF = 0x80, THREE_QUARTERS = 0xC0 };
    u16 found = 0;
    u16 one, other;
    struct r_a16_x16 sine;
    u8 angle, i, at;

    wr8(byte_factor_2, (u8)(rd8(search_area_figures + 3) << 3));
    one = W(HI(a), rd8(search_area_figures + 1));
    other = W(HI(a), rd8(search_area_figures + 2));
    wr8(way_start_x, rd8(fighter_x + one));
    wr8(way_start_y, rd8(fighter_y + one));
    wr8(way_end_x, rd8(fighter_x + other));
    wr8(way_end_y, rd8(fighter_y + other));

    /* the way to either side: a quarter turn on and a quarter turn back */
    sine = BattleGfxSineTimes(BattleGfxAngleBetween());
    wr8(gfx_work_1, LO(sine.a));
    for (i = 1, angle = THREE_QUARTERS; i != 4; i++, angle -= QUARTER) {
        at = (u8)(rd8(way_angle) + angle);
        sine = BattleGfxSineTimes(W(HI(sine.a), at));
        wr8(gfx_work_1 + i, LO(sine.a));
    }

    at = rd8(way_start_x);
    wr8(gfx_work_1, (u8)(at + rd8(gfx_work_1)));
    at = rd8(way_start_y);
    wr8(gfx_work_1 + 1, (u8)(at + rd8(gfx_work_1 + 1)));
    wr8(gfx_work_3, rd8(way_angle));
    wr8(gfx_work_4, (u8)(rd8(way_angle) + QUARTER));
    if (rd8(search_area_figures + 4) == 0) {
        at = rd8(way_start_x);
        wr8(gfx_work_2, (u8)(at + rd8(gfx_work_2)));
        at = rd8(way_start_y);
        wr8(gfx_work_2 + 1, (u8)(at + rd8(gfx_work_2 + 1)));
        wr8(gfx_work_5, (u8)(rd8(way_angle) + THREE_QUARTERS));
        wr8(gfx_work_6, rd8(way_angle));
    } else {
        at = rd8(way_end_x);
        wr8(gfx_work_2, (u8)(at + rd8(gfx_work_2)));
        at = rd8(way_end_y);
        wr8(gfx_work_2 + 1, (u8)(at + rd8(gfx_work_2 + 1)));
        wr8(gfx_work_5, (u8)(rd8(way_angle) + HALF));
        wr8(gfx_work_6, (u8)(rd8(way_angle) + THREE_QUARTERS));
    }
    wr8(gfx_work_10, 0);
    wr8(gfx_work_10 + 1, 0);
    if (rd8(gfx_work_3) >= THREE_QUARTERS) {
        inc8(gfx_work_10);
    }
    if (rd8(gfx_work_5) >= THREE_QUARTERS) {
        inc8(gfx_work_10 + 1);
    }

    if (choose_range()) {
        sine.a = 0;
    }
    wr16(gfx_work_8, W(HI(sine.a), rd8(search_area_figures + 2)));
    a = 0;
    do {
        u16 fighter = rd16(gfx_work_11);

        if (!can_be_hit(fighter) || fighter == rd16(gfx_work_8)) {
            continue;
        }
        wr8(way_end_x, rd8(fighter_x + fighter));
        wr8(way_end_y, rd8(fighter_y + fighter));
        set_from(gfx_work_1);
        a = BattleGfxAngleBetween();
        if (!is_between(gfx_work_3, gfx_work_4, rd8(gfx_work_10) != 0)) {
            continue;
        }
        set_from(gfx_work_2);
        a = BattleGfxAngleBetween();
        if (is_between(gfx_work_5, gfx_work_6, rd8(gfx_work_10 + 1) != 0)) {
            take_fighter(&found);
        }
    } while (next_fighter());
    return BattleGfxPutMiddleFirst(a);
}

/* The size of the difference of two words, put where the first was. */
static void distance(u32 from, u32 to)
{
    u16 one = rd16(from);

    one = (u16)(one - rd16(to));
    if (one & 0x8000) {
        one = (u16)-one;
    }
    wr16(from, one);
}

/*
 * @routine C1:2701 BattleGfxFindInCircle
 * WHAT IT DOES: Lists those who stand near a certain fighter.
 * HOW: Both places are taken in steps of 16 dots. The two differences are squared by a table and
 * added; the sum must not be above the size, which is the square of the circle's radius. He
 * himself is left out of the search. Runs on into the routine that puts him at the front of the
 * list if he is one of those looked for.
 * WAITS: no.
 * Entry: the high byte of A; the fighter, the size, and whether the party is meant, have places of
 * their own. Exit: the high byte of A, and the carry.
 */
struct r_a16_c BattleGfxFindInCircle(u16 a)
{
    u16 middle = W(HI(a), rd8(search_area_figures + 1));
    u16 found = 0;

    wr16(gfx_work_1, W(HI(a), BattleGfxOver16(rd8(fighter_x + middle)).a));
    wr16(gfx_work_2, W(HI(a), BattleGfxOver16(rd8(fighter_y + middle)).a));
    if (choose_range()) {
        a = 0;
    }
    wr16(gfx_work_8, W(HI(a), rd8(search_area_figures + 1)));
    do {
        u16 fighter = rd16(gfx_work_11);
        u8 square;

        if (!can_be_hit(fighter) || fighter == rd16(gfx_work_8)) {
            continue;
        }
        wr8(gfx_work_3, BattleGfxOver16(rd8(fighter_x + fighter)).a);
        wr8(gfx_work_3 + 1, 0);
        wr8(gfx_work_4, BattleGfxOver16(rd8(fighter_y + fighter)).a);
        wr8(gfx_work_4 + 1, 0);
        distance(gfx_work_3, gfx_work_1);
        distance(gfx_work_4, gfx_work_2);
        wr8(gfx_work_3, rd8(small_squares + rd8(gfx_work_3)));
        square = rd8(small_squares + rd8(gfx_work_4));
        square = (u8)(square + rd8(gfx_work_3));
        if (square <= rd8(search_area_figures + 3)) {
            take_fighter(&found);
        }
    } while (next_fighter());
    return BattleGfxPutMiddleFirst(0);
}
