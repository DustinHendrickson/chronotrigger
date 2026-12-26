/* Questions about where fighters stand, asked by the battle's logic: who is nearest or furthest, is
   one near another, to its right, in the upper half, and can one step towards the other. The answer
   is a byte that is 0 or $FF, or the number of a fighter. */
#include "ct.h"

enum { MEMBERS = 3, FIGHTERS = 11, TRUE_ANSWER = 0xFF };

/* The fighter the question is about, and the other one. */
static u16 asked_about(u16 a)
{
    return W(HI(a), rd8(search_fighter));
}

static u16 other_one(u16 a)
{
    return W(HI(a), rd8(search_other));
}

/*
 * @routine C1:2986 BattleGfxQuestion
 * WHAT IT DOES: Service 5: answers a question about where fighters stand.
 * HOW: The places of the two fighters are copied to those that a step is tried with, the answer
 * is set to 0, and the routine for the question's number does the rest: nearest member, furthest
 * member, nearest enemy, furthest enemy, near another, at another height, below another, to the
 * right of another, the way to another, in the upper or lower half, in the left or right part,
 * how differently far from two others, near another with a wider reach.
 * WAITS: no.
 * Entry: the high byte of A; the question and the fighters have places of their own. Exit: the
 * high byte of A, and the carry.
 */
struct r_a16_c BattleGfxQuestion(u16 a)
{
    u16 one = asked_about(a);
    u16 other = other_one(a);
    u16 question;

    wr8(box_middle_x + one, rd8(fighter_x + one));
    wr8(box_middle_y + one, rd8(fighter_y + one));
    wr8(box_middle_x + other, rd8(fighter_x + other));
    wr8(box_middle_y + other, rd8(fighter_y + other));
    wr8(too_far_mark, 0);
    question = W(HI(a), rd8(search_kind) << 1);
    return BattleGfxPlaceQuestion(question, question);
}

/* Measures how far it is to a fighter. False if he is not there, hidden, or has fallen. */
static bool measure(u8 fighter, u16 *a)
{
    u16 i = W(HI(*a), fighter);

    wr8(search_other, fighter);
    if (rd8(fighter_present + i) == 0 || (rd8(fighter_hidden + i) & 0x80)) {
        return false;
    }
    i = rd16(battler_record_places + W(HI(*a), fighter << 1));
    *a = 0;
    if (rd8(fighter_down_state + i) & 0x80) {
        return false;
    }
    BattleGfxAskWithin32(0);
    return true;
}

/* The fighter just measured is the best so far. */
static void keep_fighter(void)
{
    wr16(gfx_work_4, rd16(byte_product));
    wr16(found_fighter, rd16(gfx_work_3));
}

static void keep_if_nearer(void)
{
    u16 best = rd16(gfx_work_4);

    if (best >= rd16(byte_product)) {
        keep_fighter();
    }
}

static void keep_if_further(void)
{
    u16 found = rd16(byte_product);

    if (found >= rd16(gfx_work_4)) {
        keep_fighter();
    }
}

/*
 * @routine C1:29B2 BattleGfxNearestMember
 * WHAT IT DOES: Question 0: which member of the party is nearest to a fighter?
 * HOW: Measures all three who can be seen and stand, and keeps the least distance; of two the same
 * the later one.
 * WAITS: no.
 * Entry: the fighter has a place of its own. Exit: the high byte of A, 0, and the carry, always
 * true.
 */
struct r_a16_c BattleGfxNearestMember(void)
{
    u16 a = 0;

    wr16(gfx_work_3, 0);
    wr16(gfx_work_4, 0xFFFF);
    do {
        if (measure(rd8(gfx_work_3), &a)) {
            keep_if_nearer();
        }
        inc8(gfx_work_3);
    } while (rd8(gfx_work_3) != MEMBERS);
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C1:29FB BattleGfxFurthestMember
 * WHAT IT DOES: Question 1: which member of the party is furthest from a fighter?
 * HOW: Measures all three who can be seen and stand, and keeps the greatest distance; of two the
 * same the later one.
 * WAITS: no.
 * Entry: the fighter has a place of its own. Exit: the high byte of A, 0, and the carry, always
 * true.
 */
struct r_a16_c BattleGfxFurthestMember(void)
{
    u16 a = 0;

    wr16(gfx_work_3, 0);
    wr16(gfx_work_4, 0);
    do {
        if (measure(rd8(gfx_work_3), &a)) {
            keep_if_further();
        }
        inc8(gfx_work_3);
    } while (rd8(gfx_work_3) != MEMBERS);
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C1:2A43 BattleGfxNearestEnemy
 * WHAT IT DOES: Question 2: which enemy is nearest to a fighter?
 * HOW: Measures all eight who can be seen and stand, but not the fighter himself, and keeps the
 * least distance; of two the same the later one.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: the high byte of A, and the
 * carry, always true.
 */
struct r_a16_c BattleGfxNearestEnemy(u16 a)
{
    wr16(gfx_work_4, 0xFFFF);
    wr16(gfx_work_3, MEMBERS);
    wr8(gfx_work_6, rd8(search_fighter));
    do {
        u8 fighter = rd8(gfx_work_3);

        if (fighter != rd8(gfx_work_6) && measure(fighter, &a)) {
            keep_if_nearer();
        }
        inc8(gfx_work_3);
    } while (rd8(gfx_work_3) != FIGHTERS);
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C1:2A98 BattleGfxFurthestEnemy
 * WHAT IT DOES: Question 3: which enemy is furthest from a fighter?
 * HOW: Measures all eight who can be seen and stand, and keeps the greatest distance; of two the
 * same the later one.
 * WAITS: no.
 * Entry: the fighter has a place of its own. Exit: the high byte of A, 0, and the carry, always
 * true.
 */
struct r_a16_c BattleGfxFurthestEnemy(void)
{
    u16 a = 0;

    wr16(gfx_work_4, 0);
    wr16(gfx_work_3, MEMBERS);
    do {
        if (measure(rd8(gfx_work_3), &a)) {
            keep_if_further();
        }
        inc8(gfx_work_3);
    } while (rd8(gfx_work_3) != FIGHTERS);
    return (struct r_a16_c){ a, true };
}

/* The most the square of the distance may be. */
static void set_reach(u8 low, u8 high)
{
    wr8(reach_squared, low);
    wr8(reach_squared + 1, high);
}

/*
 * @routine C1:2AE3 BattleGfxIsWithin40
 * WHAT IT DOES: Are two fighters no more than 40 dots apart?
 * HOW: Runs on into the measuring with 1,600, the square of 40.
 * WAITS: no.
 * Entry: x and y, the fighters. Exit: the high byte of A.
 */
u16 BattleGfxIsWithin40(u16 x, u16 y)
{
    set_reach(0x40, 0x06);
    return BattleGfxMeasure(x, y).a;
}

/*
 * @routine C1:2AEF BattleGfxIsWithin32
 * WHAT IT DOES: Are two fighters no more than 32 dots apart?
 * HOW: Runs on into the measuring with 1,024, the square of 32.
 * WAITS: no.
 * Entry: x and y, the fighters. Exit: the high byte of A.
 */
u16 BattleGfxIsWithin32(u16 x, u16 y)
{
    set_reach(0x00, 0x04);
    return BattleGfxMeasure(x, y).a;
}

/*
 * @routine C1:2AFB BattleGfxIsWithin64
 * WHAT IT DOES: Are two fighters no more than 64 dots apart?
 * HOW: Runs on into the measuring with 4,096, the square of 64.
 * WAITS: no.
 * Entry: x and y, the fighters. Exit: the high byte of A.
 */
u16 BattleGfxIsWithin64(u16 x, u16 y)
{
    set_reach(0x00, 0x10);
    return BattleGfxMeasure(x, y).a;
}

/*
 * @routine C1:2B07 BattleGfxIsWithin4
 * WHAT IT DOES: Are two fighters no more than 4 dots apart?
 * HOW: Runs on into the measuring with 16, the square of 4.
 * WAITS: no.
 * Entry: x and y, the fighters. Exit: the high byte of A.
 */
u16 BattleGfxIsWithin4(u16 x, u16 y)
{
    set_reach(0x10, 0x00);
    return BattleGfxMeasure(x, y).a;
}

/*
 * @routine C1:2B13 BattleGfxIsWithin4Again
 * WHAT IT DOES: Are two fighters no more than 4 dots apart? The same as the routine before it, for
 * another caller.
 * HOW: Runs on into the measuring with 16, the square of 4.
 * WAITS: no.
 * Entry: x and y, the fighters. Exit: the high byte of A.
 */
u16 BattleGfxIsWithin4Again(u16 x, u16 y)
{
    set_reach(0x10, 0x00);
    return BattleGfxMeasure(x, y).a;
}

/*
 * @routine C1:2B1F BattleGfxIsWithin16
 * WHAT IT DOES: Are two fighters no more than 16 dots apart?
 * HOW: Runs on into the measuring with 256, the square of 16.
 * WAITS: no.
 * Entry: x and y, the fighters. Exit: the high byte of A.
 */
u16 BattleGfxIsWithin16(u16 x, u16 y)
{
    set_reach(0x00, 0x01);
    return BattleGfxMeasure(x, y).a;
}

/*
 * @routine C1:2B2B BattleGfxAskWithin48
 * WHAT IT DOES: Question 14: are the two fighters more than 48 dots apart?
 * HOW: Runs on into the measuring with 2,304, the square of 48.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
 * the carry.
 */
struct r_a16_c BattleGfxAskWithin48(u16 a)
{
    set_reach(0x00, 0x09);
    return BattleGfxMeasureAsked(a);
}

/*
 * @routine C1:2B37 BattleGfxAskWithin32
 * WHAT IT DOES: Question 4: are the two fighters more than 32 dots apart?
 * HOW: Runs on into the measuring with 1,024, the square of 32. The questions for the nearest and
 * the furthest use it for the distance alone.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
 * the carry.
 */
struct r_a16_c BattleGfxAskWithin32(u16 a)
{
    set_reach(0x00, 0x04);
    return BattleGfxMeasureAsked(a);
}

/*
 * @routine C1:2B41 BattleGfxMeasureAsked
 * WHAT IT DOES: Measures the distance between the two fighters a question is about.
 * HOW: Picks them up and runs on into the measuring.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
 * the carry.
 */
struct r_a16_c BattleGfxMeasureAsked(u16 a)
{
    u16 one = asked_about(a);
    u16 other = other_one(a);

    return BattleGfxMeasure(one, other);
}

/* The size of the difference between two bytes, as a word. The two are put down as words first. */
static u16 word_distance(u32 from, u32 to)
{
    u16 one;

    wr8(gfx_work_1, rd8(from));
    wr8(gfx_work_1 + 1, 0);
    wr8(gfx_work_2, rd8(to));
    wr8(gfx_work_2 + 1, 0);
    one = rd16(gfx_work_1);
    one = (u16)(one - rd16(gfx_work_2));
    return one & 0x8000 ? (u16)-one : one;
}

/*
 * @routine C1:2B49 BattleGfxMeasure
 * WHAT IT DOES: Works out the square of the distance between two fighters. The answer is $FF if it
 * is more than was allowed, else 0.
 * HOW: The squares of both differences are added. They come from the places a step is tried with.
 * WAITS: no.
 * Entry: x and y, the fighters; the greatest square has a place of its own. Exit: the high byte
 * of A, 0; and the carry of the last compare.
 */
struct r_a16_c BattleGfxMeasure(u16 x, u16 y)
{
    u16 sum, allowed;
    u8 size;

    wr16(byte_factor_1, word_distance(box_middle_x + x, box_middle_x + y));
    wr8(byte_factor_2, rd8(byte_factor_1));
    wr16(gfx_work_1, word_distance(box_middle_y + x, box_middle_y + y));
    BattleGfxMultiply();
    wr16(gfx_work_2, rd16(byte_product));
    size = rd8(gfx_work_1);
    wr8(byte_factor_1, size);
    wr8(byte_factor_2, size);
    BattleGfxMultiply();
    sum = rd16(gfx_work_2);
    sum = (u16)(sum + rd16(byte_product));
    wr16(byte_product, sum);
    allowed = rd16(reach_squared);
    wr8(too_far_mark, sum > allowed ? TRUE_ANSWER : 0);
    return (struct r_a16_c){ 0, sum >= allowed };
}

/*
 * @routine C1:2BBC BattleGfxAskOtherHeight
 * WHAT IT DOES: Question 5: do the two fighters stand more than 32 dots apart in height?
 * HOW: The difference of a byte is made positive by its top bit; more than 32 gives the answer
 * $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: the carry of the compare.
 */
bool BattleGfxAskOtherHeight(u16 a)
{
    u16 one = asked_about(a);
    u16 other = other_one(a);
    u8 apart = rd8(fighter_y + one);

    apart = (u8)(apart - rd8(fighter_y + other));
    if (apart & 0x80) {
        apart = (u8)-apart;
    }
    if (apart > 0x20) {
        dec8(too_far_mark);
    }
    return apart >= 0x20;
}

/*
 * @routine C1:2BDA BattleGfxAskBelow
 * WHAT IT DOES: Question 6: does the one fighter stand as low on the field as the other, or lower?
 * HOW: Compares their heights; yes is the answer $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: true for yes.
 */
bool BattleGfxAskBelow(u16 a)
{
    u16 one = asked_about(a);
    u16 other = other_one(a);
    u8 place = rd8(fighter_y + one);

    if (place < rd8(fighter_y + other)) {
        return false;
    }
    dec8(too_far_mark);
    return true;
}

/*
 * @routine C1:2BEE BattleGfxAskToTheRight
 * WHAT IT DOES: Question 7: does the one fighter stand as far to the right as the other, or
 * further?
 * HOW: Compares their places across the field; yes is the answer $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: true for yes.
 */
bool BattleGfxAskToTheRight(u16 a)
{
    u16 one = asked_about(a);
    u16 other = other_one(a);
    u8 place = rd8(fighter_x + one);

    if (place < rd8(fighter_x + other)) {
        return false;
    }
    dec8(too_far_mark);
    return true;
}

/* Is something in the way of the fighter at the place being tried? */
static bool runs_into_something(u16 *a)
{
    struct r_a16_n obstacle;
    struct r_a16_x16_n fighter;

    wr8(ground_free_mark, 0);
    obstacle = BattleGfxTouchesObstacle(*a);
    *a = obstacle.a;
    if (obstacle.n) {
        return true;
    }
    if (rd8(search_third) == 0) {
        return false;
    }
    fighter = BattleGfxTouchesFighter();
    *a = fighter.a;
    return fighter.n;
}

/* Puts a fighter back where he was when the question came. */
static u16 put_back(u16 a)
{
    u16 one = asked_about(a);

    wr8(fighter_x + one, rd8(gfx_work_6));
    wr8(fighter_y + one, rd8(gfx_work_6 + 1));
    return one;
}

/*
 * @routine C1:2C02 BattleGfxAskWayTo
 * WHAT IT DOES: Question 8: can the one fighter get to the other by a straight way? The answer is 0
 * if the measuring says he is there, $FF if he runs into something first.
 * HOW: The angle to the other is worked out, and places along it are tried. A place is bad if his
 * box lies over an obstacle, or, if that was asked for, touches another fighter. Two things go
 * wrong in the original: the length of the way shares its place with a factor of the measuring, so
 * from the second try on it begins with what that left there; and the measuring is given what the
 * last multiplication left in X, not the number of the other fighter.
 * WAITS: no.
 * Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
 * the carry, as the working out of his box leaves them.
 */
struct r_a16_c BattleGfxAskWayTo(u16 a)
{
    enum { QUARTER = 0x40 };
    u16 one, other;
    struct r_a16_x16 sine;
    u8 at;

    wr8(too_far_mark, 0);
    wr8(byte_factor_2, 0);
    one = asked_about(a);
    other = other_one(a);
    at = rd8(fighter_x + one);
    wr8(gfx_work_6, at);
    wr8(way_start_x, at);
    at = rd8(fighter_y + one);
    wr8(gfx_work_6 + 1, at);
    wr8(way_start_y, at);
    wr8(way_end_x, rd8(fighter_x + other));
    wr8(way_end_y, rd8(fighter_y + other));
    a = BattleGfxAngleBetween();
    for (;;) {
        at = rd8(fighter_step_sizes + asked_about(a));
        wr8(byte_factor_2, (u8)(at + rd8(byte_factor_2)));
        sine = BattleGfxSineTimes(W(HI(a), rd8(way_angle)));
        wr8(gfx_work_10, LO(sine.a));
        at = (u8)(rd8(way_angle) + QUARTER);
        sine = BattleGfxSineTimes(W(HI(sine.a), at));
        wr8(gfx_work_11, LO(sine.a));

        one = asked_about(sine.a);
        at = rd8(fighter_y + one);
        wr8(box_middle_y + one, (u8)(at + rd8(gfx_work_10)));
        at = rd8(fighter_x + one);
        wr8(box_middle_x + one, (u8)(at + rd8(gfx_work_11)));
        a = BattleGfxIsWithin32(sine.x, one);
        if (!(rd8(too_far_mark) & 0x80)) {
            break;
        }
        one = asked_about(a);
        wr16(gfx_work_1, one);
        a = BattleGfxFindBox(a, one).a;
        if (runs_into_something(&a)) {
            wr8(too_far_mark, TRUE_ANSWER);
            break;
        }
        put_back(a);
    }
    one = put_back(a);
    return BattleGfxFindBox(a, one);
}

/* Does the fighter stand on the far side of a line, counted in steps of 16 dots? The answer is $FF
   if he does and that was the question, or if he does not and that was. */
static bool ask_line(u32 places, u16 a, u8 line, bool beyond)
{
    u8 step = rd8(places + asked_about(a)) >> 4;

    if ((step >= line) == beyond) {
        dec8(too_far_mark);
    }
    return step >= line;
}

/*
 * @routine C1:2CA7 BattleGfxAskUpperHalf
 * WHAT IT DOES: Question 9: does a fighter stand in the upper half of the field?
 * HOW: Less than 8 squares of 16 dots down; yes is the answer $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: false for yes.
 */
bool BattleGfxAskUpperHalf(u16 a)
{
    return ask_line(fighter_y, a, 8, false);
}

/*
 * @routine C1:2CBA BattleGfxAskLowerHalf
 * WHAT IT DOES: Question 10: does a fighter stand in the lower half of the field?
 * HOW: 8 squares of 16 dots down or more; yes is the answer $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: true for yes.
 */
bool BattleGfxAskLowerHalf(u16 a)
{
    return ask_line(fighter_y, a, 8, true);
}

/*
 * @routine C1:2CCD BattleGfxAskLeftPart
 * WHAT IT DOES: Question 11: does a fighter stand in the left two thirds of the field?
 * HOW: Less than 11 squares of 16 dots across; yes is the answer $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: false for yes.
 */
bool BattleGfxAskLeftPart(u16 a)
{
    return ask_line(fighter_x, a, 11, false);
}

/*
 * @routine C1:2CE0 BattleGfxAskRightPart
 * WHAT IT DOES: Question 12: does a fighter stand in the right two thirds of the field?
 * HOW: 5 squares of 16 dots across or more; yes is the answer $FF.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: true for yes.
 */
bool BattleGfxAskRightPart(u16 a)
{
    return ask_line(fighter_x, a, 5, true);
}

/* The square of the difference between a byte put down and one of a fighter's places. The
   difference is made positive by its top bit. */
static void square_distance(u32 from, u32 place)
{
    u8 apart = rd8(from);

    apart = (u8)(apart - rd8(place));
    if (apart & 0x80) {
        apart = (u8)-apart;
    }
    wr8(byte_factor_1, apart);
    wr8(byte_factor_2, apart);
    BattleGfxMultiply();
}

/*
 * @routine C1:2CF3 BattleGfxAskDifference
 * WHAT IT DOES: Question 13: how differently far is a fighter from two others?
 * HOW: The squares of both distances are taken from each other, and the high byte of the
 * difference, without its sign, is the answer.
 * WAITS: no.
 * Entry: the high byte of A; the three fighters have places of their own. Exit: the high byte of
 * A, 0; and the last bit that was shifted out as the carry.
 */
struct r_a16_c BattleGfxAskDifference(u16 a)
{
    u16 middle = other_one(a);
    u16 one, sum;
    struct r_a16_c high;

    wr8(gfx_work_1, rd8(fighter_x + middle));
    wr8(gfx_work_1 + 1, rd8(fighter_y + middle));
    one = asked_about(a);
    square_distance(gfx_work_1, fighter_x + one);
    wr16(gfx_work_2, rd16(byte_product));
    square_distance(gfx_work_1 + 1, fighter_y + one);
    sum = rd16(byte_product);
    wr16(gfx_work_2, (u16)(sum + rd16(gfx_work_2)));

    one = rd8(search_third);
    square_distance(gfx_work_1, fighter_x + one);
    wr16(gfx_work_3, rd16(byte_product));
    square_distance(gfx_work_1 + 1, fighter_y + one);
    sum = rd16(byte_product);
    sum = (u16)(sum + rd16(gfx_work_3));
    sum = (u16)(sum - rd16(gfx_work_2));
    if (sum & 0x8000) {
        sum = (u16)-sum;
    }
    high = BattleGfxHighByte(sum);
    wr16(gfx_work_1, high.a);
    wr8(found_fighter, rd8(gfx_work_1));
    return (struct r_a16_c){ 0, high.c };
}
