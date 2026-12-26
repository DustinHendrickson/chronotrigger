/*
 * Battle animation scripts: moving a script on, and the numbers by which scripts name a point
 * of the battle field or a direction to face.
 */
#include "ct.h"

/*
 * A command that moves a figure names the point it goes to by a number: 0 to 8 the place of a
 * fighter of the action, 9 to 17 the middle of its body, and so on; the table behind
 * the first routine for points has one entry for each. The point goes to the script's point,
 * across and down. A command that turns a figure names the direction the same way.
 *
 * The fighters of the action: the one who acts, its two helpers, then the targets. `high` is
 * the accumulator's upper half, which the bytes read into the lower half leave alone and which
 * is part of the indexes.
 */
enum {
    FACE_TOWARDS = 10, FACE_FIXED = 20,         /* first numbers of the kinds of direction */
    POINT_BODIES = 9, POINT_START_PLACES = 25, POINT_SPRITES = 28,
    POINT_BETWEEN = 36, POINT_REMEMBERED = 42, POINT_BETWEEN_HELPER = 50,
    POINT_BETWEEN_BODIES = 57, POINT_BETWEEN_SPRITE = 65,
    SPRITE_SCRIPTS = 8, IN_FRONT = 24, QUARTER_TURN = 0x40
};

/*
 * @routine C1:75BB BattleGfxScriptAdvance
 * WHAT IT DOES: Every animation command ends here: moves the script on by the number of bytes
 * given, 0 to come back to the same command in the next frame.
 * HOW: Adds the number to the 24-bit address of the script. The bank is added to as a word, so
 * the byte after the address takes part.
 * WAITS: no.
 * Entry: a, the number of bytes. Exit: 0.
 */
u16 BattleGfxScriptAdvance(u16 bytes)
{
    bool carry = false;

    wr16(anim_script_pointer, add16(bytes, rd16(anim_script_pointer), &carry));
    wr16(anim_script_pointer + 2, add16(rd16(anim_script_pointer + 2), 0, &carry));
    return 0;
}

/*
 * @routine C1:75CC BattleGfxScriptFacing
 * WHAT IT DOES: Works out the direction a script's command names.
 * HOW: By the table of the kinds of direction; the answer, 0 to 3, goes to the script's
 * direction.
 * WAITS: no.
 * Entry: a, the number of the direction; the figure's place in the scratch bytes. Exit: a, only
 * its high byte counts.
 */
u16 BattleGfxScriptFacing(u16 a)
{
    u16 index = W(HI(a), LO(a) << 1);

    return BattleGfxFacingKind(index, index, a);
}

/*
 * @routine C1:75D7 BattleGfxFacingLikeFighter
 * WHAT IT DOES: Direction 0 to 9: the same as a fighter of the action faces.
 * HOW: Copies it.
 * WAITS: no.
 * Entry: a, its high byte is part of the index; y, the fighter's place in the action. Exit:
 * nothing.
 */
void BattleGfxFacingLikeFighter(u16 a, u16 y)
{
    u16 who = (a & 0xFF00) | rd8(action_fighters + y);

    wr8(script_facing, rd8(fighter_facing + who));
}

/* From the figure's own place, which the command left in the scratch bytes. */
static void look_from_own_place(void)
{
    wr8(way_start_x, rd8(gfx_work_1));
    wr8(way_start_y, rd8(gfx_work_1 + 1));
}

/* The direction to face for the way just worked out. Hands back the accumulator. */
static u16 face_along_way(void)
{
    u16 angle = BattleGfxAngleBetween();
    u8 facing = rd8(facing_of_angle + angle);

    wr8(script_facing, facing);
    return W(HI(angle), facing);
}

/*
 * @routine C1:75E3 BattleGfxFacingTowardsFighter
 * WHAT IT DOES: Direction 10 to 19: towards a fighter of the action.
 * HOW: The angle from the figure to the fighter, by the table that gives a direction for each.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the number. Exit: a, only its high byte
 * counts.
 */
u16 BattleGfxFacingTowardsFighter(u16 a, u8 y)
{
    u16 high = a & 0xFF00;
    u16 who;

    look_from_own_place();
    who = high | rd8(action_fighters + (high | (u8)(y - FACE_TOWARDS)));
    wr8(way_end_x, rd8(fighter_x + who));
    wr8(way_end_y, rd8(fighter_y + who));
    return face_along_way();
}

/*
 * @routine C1:760A BattleGfxFacingFixed
 * WHAT IT DOES: Direction 20 to 23: one of the four directions as such.
 * HOW: The number less 20.
 * WAITS: no.
 * Entry: y, the number. Exit: nothing.
 */
void BattleGfxFacingFixed(u8 y)
{
    wr8(script_facing, (u8)(y - FACE_FIXED));
}

/*
 * @routine C1:7612 BattleGfxFacingTowardsMiddle
 * WHAT IT DOES: Direction 24: towards the middle of the battle field.
 * HOW: As towards a fighter, with the point 128 across, 112 down.
 * WAITS: no.
 * Entry: the figure's place in the scratch bytes. Exit: a, only its high byte counts.
 */
u16 BattleGfxFacingTowardsMiddle(void)
{
    look_from_own_place();
    wr8(way_end_x, 0x80);
    wr8(way_end_y, 0x70);
    return face_along_way();
}

/*
 * @routine C1:762E BattleGfxScriptPoint
 * WHAT IT DOES: Works out the point of the battle field a script's command names.
 * HOW: By the table of the kinds of point; the answer goes to the script's point.
 * WAITS: no.
 * Entry: a, the number of the point. Exit: a, only its high byte counts.
 */
u16 BattleGfxScriptPoint(u16 a)
{
    u16 index = W(HI(a), LO(a) << 1);

    return BattleGfxPointKind(index, index, a);
}

/*
 * @routine C1:7639 BattleGfxPointFighter
 * WHAT IT DOES: Point 0 to 8: where a fighter of the action stands.
 * HOW: Copies its place.
 * WAITS: no.
 * Entry: a, its high byte is part of the index; y, the fighter's place in the action. Exit:
 * nothing.
 */
void BattleGfxPointFighter(u16 a, u16 y)
{
    u16 who = (a & 0xFF00) | rd8(action_fighters + y);

    wr8(script_point_x, rd8(fighter_x + who));
    wr8(script_point_y, rd8(fighter_y + who));
}

/* How far down the middle of a fighter's body is, kept inside the 256 lines. Above the top the
   whole accumulator is cleared, `high` with it. */
static u8 body_down(u16 who, u16 *high)
{
    bool upwards = rd8(fighter_body_dy + who) >= 0x80;
    bool carry = false;
    u8 down = rd8(fighter_y + who);

    down = add8(down, rd8(fighter_body_dy + who), &carry);
    if (upwards && !carry) {
        *high = 0;
        return 0;
    }
    return !upwards && carry ? 0xFF : down;
}

/* And how far across. */
static u8 body_across(u16 who)
{
    u8 across = rd8(fighter_x + who);

    return (u8)(across + rd8(fighter_body_dx + who));
}

/*
 * @routine C1:764A BattleGfxPointFighterBody
 * WHAT IT DOES: Point 9 to 17: the middle of the body of a fighter of the action.
 * HOW: Its place with the fighter's own distances from it added; down is held between 0 and
 * 255, across is not.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the number. Exit: a, only its high byte
 * counts.
 */
u16 BattleGfxPointFighterBody(u16 a, u8 y)
{
    u16 high = a & 0xFF00;
    u16 who = high | rd8(action_fighters + (high | (u8)(y - POINT_BODIES)));

    wr8(script_point_x, body_across(who));
    wr8(script_point_y, body_down(who, &high));
    return high;
}

/*
 * @routine C1:767D BattleGfxPointUnchanged
 * WHAT IT DOES: Point 18: the script's point stays what it is.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPointUnchanged(void)
{
}

/*
 * @routine C1:767E BattleGfxPointHalfWayTarget
 * WHAT IT DOES: Point 19: half way between the one who acts and the first target.
 * HOW: Names the second fighter by its place in the action, 3, and goes on with the shared part.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: 0.
 */
u16 BattleGfxPointHalfWayTarget(u16 a)
{
    wr16(gfx_work_3, 3);
    return BattleGfxPointHalfWayActor(a);
}

/*
 * @routine C1:7686 BattleGfxPointHalfWayHelper1
 * WHAT IT DOES: Point 20: half way between the one who acts and the first helper.
 * HOW: Names the second fighter by its place in the action, 1, and goes on with the shared part.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: 0.
 */
u16 BattleGfxPointHalfWayHelper1(u16 a)
{
    wr16(gfx_work_3, 1);
    return BattleGfxPointHalfWayActor(a);
}

/*
 * @routine C1:768E BattleGfxPointHalfWayHelper2
 * WHAT IT DOES: Point 21: half way between the one who acts and the second helper.
 * HOW: Names the second fighter by its place in the action, 2, and goes on with the shared part.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: 0.
 */
u16 BattleGfxPointHalfWayHelper2(u16 a)
{
    wr16(gfx_work_3, 2);
    return BattleGfxPointHalfWayActor(a);
}

/*
 * @routine C1:7693 BattleGfxPointHalfWayActor
 * WHAT IT DOES: The point half way between the one who acts and another fighter of the action.
 * HOW: Looks up who acts and goes on with the point half way between any two.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; the other's place in the action in the
 * scratch word. Exit: 0.
 */
u16 BattleGfxPointHalfWayActor(u16 a)
{
    u16 who = (a & 0xFF00) | rd8(action_fighters);

    return BattleGfxPointHalfWay(who, who);
}

/* Puts a fighter's place into a pair of scratch words. */
static void place_to_words(u16 who, u32 across, u32 down)
{
    wr8(across, rd8(fighter_x + who));
    wr8(across + 1, 0);
    wr8(down, rd8(fighter_y + who));
    wr8(down + 1, 0);
}

/*
 * @routine C1:7697 BattleGfxPointHalfWay
 * WHAT IT DOES: The point half way between two fighters.
 * HOW: Half the sum of their places, across and down.
 * WAITS: no.
 * Entry: a, its high byte is part of the index; x, the first fighter; the other's place in the
 * action in the scratch word. Exit: 0.
 */
u16 BattleGfxPointHalfWay(u16 a, u16 x)
{
    u16 other, sum;

    place_to_words(x, gfx_work_1, gfx_work_2);
    other = (a & 0xFF00) | rd8(action_fighters + rd16(gfx_work_3));
    place_to_words(other, gfx_work_3, gfx_work_4);
    sum = rd16(gfx_work_1);
    sum = (u16)(sum + rd16(gfx_work_3));
    wr16(gfx_work_1, sum >> 1);
    sum = rd16(gfx_work_2);
    sum = (u16)(sum + rd16(gfx_work_4));
    wr16(gfx_work_2, sum >> 1);
    wr8(script_point_x, rd8(gfx_work_1));
    wr8(script_point_y, rd8(gfx_work_2));
    return 0;
}

/* A third of the sum across. */
static u16 third_of_sum(u32 to)
{
    u16 a;

    wr8(dividend, rd8(gfx_work_1));
    wr8(dividend + 1, rd8(gfx_work_1 + 1));
    wr8(division_divisor, 3);
    a = BattleGfxDivide();
    wr8(to, rd8(division_quotient));
    return a;
}

/*
 * @routine C1:76D8 BattleGfxPointBetweenThree
 * WHAT IT DOES: Point 22: the middle between the one who acts and both helpers, as far as
 * across goes. Down gets the same number, a slip of the original.
 * HOW: The three places are added up, across and down, and the sum divided by 3; but the sum
 * across is divided both times.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, only its high byte counts.
 */
u16 BattleGfxPointBetweenThree(u16 a)
{
    u16 high = a & 0xFF00;
    bool carry = false;
    u16 sum;

    place_to_words(high | rd8(action_fighters), gfx_work_1, gfx_work_2);
    place_to_words(high | rd8(action_fighters + 1), gfx_work_3, gfx_work_4);
    place_to_words(high | rd8(action_fighters + 2), gfx_work_5, gfx_work_6);
    sum = rd16(gfx_work_1);
    sum = (u16)(sum + rd16(gfx_work_3));
    sum = add16(sum, rd16(gfx_work_5), &carry);
    wr16(gfx_work_1, sum);
    sum = rd16(gfx_work_2);
    sum = add16(sum, rd16(gfx_work_4), &carry);
    sum = (u16)(sum + rd16(gfx_work_6));
    wr16(gfx_work_2, sum);
    third_of_sum(script_point_x);
    return third_of_sum(script_point_y);
}

/*
 * @routine C1:774E BattleGfxPointInFront
 * WHAT IT DOES: Point 23: 24 dots in front of the figure itself, the way it is heading.
 * HOW: The sine of the heading gives how far down, of the heading and a quarter turn how far
 * across. A fighter's place is a byte each way, an effect sprite's a word; for the sprite the
 * steps are added as numbers without a sign, so to the left and upwards the point is a whole
 * field further on, which only the high byte shows.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, only its high byte counts.
 */
u16 BattleGfxPointInFront(u16 a)
{
    u16 high = a & 0xFF00;
    u8 slot = rd8(anim_script_slot);
    struct r_a16_x16 part;
    u8 heading, place;

    if (slot < SPRITE_SCRIPTS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        wr16(gfx_work_1, who);
        wr8(byte_factor_2, IN_FRONT);
        heading = rd8(fighter_walk_heading + who);
        part = BattleGfxSineTimes(high | heading);
        wr8(gfx_work_2, LO(part.a));
        who = rd16(gfx_work_1);
        wr8(byte_factor_2, IN_FRONT);
        heading = rd8(fighter_walk_heading + who);
        part = BattleGfxSineTimes(W(HI(part.a), heading + QUARTER_TURN));
        wr8(gfx_work_2 + 1, LO(part.a));
        who = rd16(gfx_work_1);
        place = rd8(fighter_y + who);
        wr8(script_point_y, (u8)(place + rd8(gfx_work_2)));
        place = rd8(fighter_x + who);
        wr8(script_point_x, (u8)(place + rd8(gfx_work_2 + 1)));
        return part.a & 0xFF00;
    } else {
        u16 sprite = high | (u8)(slot - SPRITE_SCRIPTS);
        u16 word, sum;

        wr16(gfx_work_1, sprite);
        wr8(byte_factor_2, IN_FRONT);
        heading = rd8(sprite_walk_heading + sprite);
        part = BattleGfxSineTimes(high | heading);
        wr8(gfx_work_2, LO(part.a));
        wr8(gfx_work_2 + 1, 0);
        sprite = rd16(gfx_work_1);
        wr8(byte_factor_2, IN_FRONT);
        heading = rd8(sprite_walk_heading + sprite);
        part = BattleGfxSineTimes(W(HI(part.a), heading + QUARTER_TURN));
        wr8(gfx_work_3, LO(part.a));
        wr8(gfx_work_3 + 1, 0);
        word = W(HI(part.a), rd8(gfx_work_1) << 1);
        sum = rd16(sprite_y + word);
        wr16(script_point_y, (u16)(sum + rd16(gfx_work_2)));
        sum = rd16(sprite_x + word);
        wr16(script_point_x, (u16)(sum + rd16(gfx_work_3)));
        return 0;
    }
}

/*
 * @routine C1:77D1 BattleGfxPointMiddle
 * WHAT IT DOES: Point 24: the middle of the field, 128 across and 128 down.
 * HOW: Writes it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPointMiddle(void)
{
    wr8(script_point_x, 0x80);
    wr8(script_point_y, 0x80);
}

/*
 * @routine C1:77DA BattleGfxPointStartPlace
 * WHAT IT DOES: Point 25 to 27: where the one who acts, or one of the helpers, stood when the
 * action began.
 * HOW: Copies the place noted then.
 * WAITS: no.
 * Entry: a, its high byte is part of the index; y, the number. Exit: nothing.
 */
void BattleGfxPointStartPlace(u16 a, u8 y)
{
    u16 which = (a & 0xFF00) | (u8)(y - POINT_START_PLACES);

    wr8(script_point_x, rd8(action_start_x + which));
    wr8(script_point_y, rd8(action_start_y + which));
}

/*
 * @routine C1:77EC BattleGfxPointSprite
 * WHAT IT DOES: Point 28 to 35: where one of the eight effect sprites is.
 * HOW: Its place and its shift, added as words.
 * WAITS: no.
 * Entry: a, its high byte is part of the index; y, the number. Exit: 0.
 */
u16 BattleGfxPointSprite(u16 a, u8 y)
{
    u16 word = (a & 0xFF00) | (u8)((y - POINT_SPRITES) << 1);
    u16 sum;

    sum = rd16(sprite_shift_x + word);
    wr16(script_point_x, (u16)(sum + rd16(sprite_x + word)));
    sum = rd16(sprite_shift_y + word);
    wr16(script_point_y, (u16)(sum + rd16(sprite_y + word)));
    return 0;
}

/* The second share of a point between two: adds the first and divides by 8. */
static void sum_of_shares(void)
{
    u16 sum = rd16(byte_product);

    sum = (u16)(sum + rd16(gfx_work_2));
    wr16(gfx_work_2, BattleGfxOver8_a16x16(sum));
}

/* Down, the last part of a point between two: both places by their shares. */
static void share_down(void)
{
    wr8(byte_factor_1, rd8(gfx_work_3));
    wr8(byte_factor_2, rd8(gfx_work_1));
    BattleGfxMultiply();
    wr16(gfx_work_2, rd16(byte_product));
    wr8(byte_factor_1, rd8(gfx_work_3 + 1));
    wr8(byte_factor_2, rd8(gfx_work_1 + 1));
    BattleGfxMultiply();
    sum_of_shares();
    wr8(script_point_y, rd8(gfx_work_2));
}

/* A fighter's place for a point between two: across is ready to be multiplied, down goes to
   the scratch byte given. */
static void place_to_share(u16 who, bool body, u32 down)
{
    if (body) {
        u16 high = 0;

        wr8(byte_factor_1, body_across(who));
        wr8(down, body_down(who, &high));
    } else {
        wr8(byte_factor_1, rd8(fighter_x + who));
        wr8(down, rd8(fighter_y + who));
    }
}

/*
 * @routine C1:780B BattleGfxPointBetween
 * WHAT IT DOES: Point 36 to 41, 50 to 56 and 57 to 63: a point part of the way from a fighter to
 * the first target. The one who acts is the fighter, or for 50 to 56 the first helper; from 57
 * on it is the middles of the bodies that count.
 * HOW: A table gives, by the number, the shares of the two in eighths; each place is taken by
 * its share, and the sum divided by 8.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the number. Exit: 0.
 */
u16 BattleGfxPointBetween(u16 a, u16 y)
{
    u16 high = a & 0xFF00;
    bool body = y >= POINT_BETWEEN_BODIES;
    u16 shares, who;
    u8 share;

    wr8(gfx_work_2, rd8(action_fighters));
    if (y < POINT_BETWEEN_HELPER) {
        shares = high | (u8)((y - POINT_BETWEEN) << 1);
    } else if (y >= POINT_BETWEEN_BODIES) {
        shares = high | (u8)((y - POINT_BETWEEN_BODIES) << 1);
    } else {
        wr8(gfx_work_2, rd8(action_fighters + 1));
        shares = high | (u8)((y - POINT_BETWEEN_HELPER) << 1);
    }
    share = rd8(point_shares + shares);
    wr8(gfx_work_1, share);
    wr8(byte_factor_2, share);
    wr8(gfx_work_1 + 1, rd8(point_shares + 1 + shares));
    who = high | rd8(gfx_work_2);
    place_to_share(who, body, gfx_work_3);
    high = BattleGfxMultiply() & 0xFF00;
    wr16(gfx_work_2, rd16(byte_product));

    who = high | rd8(first_two_targets);
    place_to_share(who, body, gfx_work_3 + 1);
    wr8(byte_factor_2, rd8(gfx_work_1 + 1));
    BattleGfxMultiply();
    sum_of_shares();
    wr8(script_point_x, rd8(gfx_work_2));
    share_down();
    return 0;
}

/*
 * @routine C1:7901 BattleGfxPointStored
 * WHAT IT DOES: Point 42 to 49: one of the eight pairs of numbers that scripts can set.
 * HOW: Copies the pair.
 * WAITS: no.
 * Entry: a, its high byte is part of the index; y, the number. Exit: nothing.
 */
void BattleGfxPointStored(u16 a, u8 y)
{
    u16 pair = (a & 0xFF00) | (u8)((y - POINT_REMEMBERED) << 1);

    wr8(script_point_x, rd8(script_variables + pair));
    wr8(script_point_y, rd8(script_variables + 1 + pair));
}

/*
 * @routine C1:7914 BattleGfxPointHalfWayHelpers
 * WHAT IT DOES: Point 64: half way between the two helpers.
 * HOW: Names them and goes on with the point half way between any two.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: 0.
 */
u16 BattleGfxPointHalfWayHelpers(u16 a)
{
    u16 who;

    wr16(gfx_work_3, 2);
    who = (a & 0xFF00) | rd8(action_fighters + 1);
    return BattleGfxPointHalfWay(who, who);
}

/*
 * @routine C1:7920 BattleGfxPointBetweenSprite
 * WHAT IT DOES: Point 65 to 71: a point part of the way from the one who acts to the first
 * effect sprite.
 * HOW: As between two fighters, with the same table of shares. A scratch word the command may
 * still need is put back at the end.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the number. Exit: 0.
 */
u16 BattleGfxPointBetweenSprite(u16 a, u8 y)
{
    u16 high = a & 0xFF00;
    u16 kept = rd16(gfx_work_4);
    u16 shares = high | (u8)((y - POINT_BETWEEN_SPRITE) << 1);
    u16 who;
    u8 share = rd8(point_shares + shares);

    wr8(gfx_work_1, share);
    wr8(byte_factor_2, share);
    wr8(gfx_work_1 + 1, rd8(point_shares + 1 + shares));
    who = high | rd8(action_fighters);
    place_to_share(who, false, gfx_work_3);
    BattleGfxMultiply();
    wr16(gfx_work_2, rd16(byte_product));

    wr8(byte_factor_1, rd8(sprite_x));
    wr8(gfx_work_3 + 1, rd8(sprite_y));
    wr8(byte_factor_2, rd8(gfx_work_1 + 1));
    BattleGfxMultiply();
    sum_of_shares();
    wr8(script_point_x, rd8(gfx_work_2));
    share_down();
    wr16(gfx_work_4, kept);
    return 0;
}
