/* What stands in an object's way: the search for another solid object just ahead, and four small tests of
   where an object is on the map that the scrolling makes. */
#include "ct.h"

enum {
    ONE_TILE = 0x0100,          /* places are kept in 256ths of a tile */
    STOPS_FOR_OBJECTS = 0x02,   /* in an object's movement switches */
    SOLID = 0x01
};

/*
 * @routine C0:5B63 ObjectReachedLowerEdge
 * WHAT IT DOES: Tells whether an object stands below the row the scrolling has its lower limit at.
 * HOW: The object's tile row is compared with the limit plus 1, which is left in a scratch byte.
 * WAITS: no.
 * Entry: x = the object. Exit: true if it is at that row or below it.
 */
bool ObjectReachedLowerEdge(u16 x)
{
    u8 row;

    wr8(field_scratch_word, (u8)(rd8(scroll_limit_bottom) + 1));
    row = rd8(object_map_row + x);
    return row >= rd8(field_scratch_word);
}

/*
 * @routine C0:5B71 ObjectReachedUpperEdge
 * WHAT IT DOES: Tells whether an object stands at or above the row under the scrolling's upper limit.
 * HOW: The limit plus 1 is compared with the object's tile row.
 * WAITS: no.
 * Entry: x = the object. Exit: true if it is at that row or above it.
 */
bool ObjectReachedUpperEdge(u16 x)
{
    u8 edge = (u8)(rd8(scroll_limit_top) + 1);

    return edge >= rd8(object_map_row + x);
}

/*
 * @routine C0:5B79 ObjectReachedRightEdge
 * WHAT IT DOES: Tells whether an object stands at or beyond the column that is the scrolling's right limit.
 * HOW: The limit goes through a scratch byte.
 * WAITS: no.
 * Entry: x = the object. Exit: true if it is at that column or to the right of it.
 */
bool ObjectReachedRightEdge(u16 x)
{
    u8 column;

    wr8(field_scratch_word, rd8(scroll_limit_right));
    column = rd8(object_map_column + x);
    return column >= rd8(field_scratch_word);
}

/*
 * @routine C0:5B86 ObjectReachedLeftEdge
 * WHAT IT DOES: Tells whether an object stands at or before the column that is the scrolling's left limit.
 * HOW: One compare.
 * WAITS: no.
 * Entry: x = the object. Exit: true if it is at that column or to the left of it.
 */
bool ObjectReachedLeftEdge(u16 x)
{
    u8 edge = rd8(scroll_limit_left);

    return edge >= rd8(object_map_column + x);
}

/*
 * @routine C0:5B8D ObjectIsOneTouched
 * WHAT IT DOES: Tells whether the leading character has an object before him that he may touch.
 * HOW: The number of that object has its top bit set when there is none.
 * WAITS: no.
 * Entry: nothing. Exit: true if there is one.
 */
bool ObjectIsOneTouched(void)
{
    return !(rd8(talk_object) & 0x80);
}

/*
 * @routine C0:5B95 ObjectFindBlocker
 * WHAT IT DOES: Tells whether another solid object stands within a tile ahead of the object at work, so
 * that it must not walk on.
 * HOW: Not for an object that does not show, nor for one whose movement switches let it walk through
 * others. Its place goes to scratch memory; then every object that shows, is in play, is another and is
 * solid is put to the test for the way the one at work faces. The search goes down from twice the number of
 * objects, which is one past the last object, and leaves out object 0. The tests subtract with a borrow
 * left over from the compare with the object's own number, so that a place counts 1/256 of a tile less for
 * objects of a lower number.
 * WAITS: no.
 * Entry: a, whose high byte goes on; y = the script position. Exit: c = something is in the way, and its
 * number is in scratch memory; y as it came; of a only the high byte means anything.
 */
struct r_a16_y16_c ObjectFindBlocker(u16 a, u16 y)
{
    u16 self, row;
    u8 high = HI(a);
    u8 now, other;

    wr8(other_object_high, 0);
    self = rd16(current_object);
    now = rd8(object_on_screen + self);
    if (now == 0) {
        return (struct r_a16_y16_c){ W(high, now), y, false };
    }
    now = rd8(object_move_switches + self);
    if (!(now & STOPS_FOR_OBJECTS)) {
        return (struct r_a16_y16_c){ W(high, now), y, false };
    }
    wr16(script_position_kept, y);
    wr8(field_scratch_word, (u8)(rd8(object_facing + self) * 2));
    wr16(field_scratch_count, rd16(object_map_x + self));
    row = rd16(object_map_y + self);
    wr16(field_scratch_row, row);
    high = HI(row);

    other = (u8)(rd8(script_object_count) * 2);
    do {
        now = rd8(object_on_screen + other);
        if (now != 0) {
            now = rd8(object_type + other);
            if (!(now & 0x80)) {
                u8 own = rd8(current_object);
                if (other != own) {
                    now = rd8(object_solidity + other);
                    if (now & SOLID) {
                        struct r_a16_c ahead;
                        wr8(other_object, other);
                        ahead = ObjectAheadTest(rd8(field_scratch_word), other >= own);
                        other = rd8(other_object);
                        if (ahead.c) {
                            return (struct r_a16_y16_c){ ahead.a, rd16(script_position_kept), true };
                        }
                        now = LO(ahead.a);
                        high = HI(ahead.a);
                    }
                }
            }
        }
        other = (u8)(other - 2);
    } while (other != 0);
    return (struct r_a16_y16_c){ W(high, now), rd16(script_position_kept), false };
}

/* Whether the other object lies ahead: less than a tile further on the way that is faced (`along`), and
   less than a tile to either side (`across`). `backward` is for the ways that lead to lower numbers. The
   borrow that comes in goes through both subtractions. */
static struct r_a16_c is_ahead(bool c, u32 along, u32 own_along, u32 across, u32 own_across, bool backward)
{
    u8 other = rd8(other_object);
    u16 distance = rd16(along + other);

    distance = sub16(distance, rd16(own_along), &c);
    if (backward) {
        if (!(distance & 0x8000)) {
            return (struct r_a16_c){ distance, ObjectNotAhead() };
        }
        distance = (u16)~distance;
    } else if (distance & 0x8000) {
        return (struct r_a16_c){ distance, ObjectNotAhead() };
    }
    if (distance >= ONE_TILE) {
        return (struct r_a16_c){ distance, ObjectNotAhead() };
    }
    c = false;
    distance = rd16(across + other);
    distance = sub16(distance, rd16(own_across), &c);
    if (distance & 0x8000) {
        distance = (u16)~distance;
    }
    if (distance >= ONE_TILE) {
        return (struct r_a16_c){ distance, ObjectNotAhead() };
    }
    return (struct r_a16_c){ distance, true };
}

/*
 * @routine C0:5BFA ObjectAheadUp
 * WHAT IT DOES: The test for an object that faces up: is the other one less than a tile above it, and less
 * than a tile to either side?
 * HOW: Differences of the places in 256ths of a tile. A negative one is turned round without adding 1.
 * WAITS: no.
 * Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
 * only the high byte means anything.
 */
struct r_a16_c ObjectAheadUp(bool c)
{
    return is_ahead(c, object_map_y, field_scratch_row, object_map_x, field_scratch_count, true);
}

/*
 * @routine C0:5C20 ObjectAheadDown
 * WHAT IT DOES: The test for an object that faces down: is the other one less than a tile below it, and
 * less than a tile to either side?
 * HOW: As for facing up, with the difference the other way round.
 * WAITS: no.
 * Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
 * only the high byte means anything.
 */
struct r_a16_c ObjectAheadDown(bool c)
{
    return is_ahead(c, object_map_y, field_scratch_row, object_map_x, field_scratch_count, false);
}

/*
 * @routine C0:5C43 ObjectNotAhead
 * WHAT IT DOES: The answer "no" that the four tests share.
 * HOW: Only sets the answer.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool ObjectNotAhead(void)
{
    return false;
}

/*
 * @routine C0:5C47 ObjectAheadLeft
 * WHAT IT DOES: The test for an object that faces left: is the other one less than a tile to the left of
 * it, and less than a tile above or below?
 * HOW: As for facing up, with columns and rows changed about.
 * WAITS: no.
 * Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
 * only the high byte means anything.
 */
struct r_a16_c ObjectAheadLeft(bool c)
{
    return is_ahead(c, object_map_x, field_scratch_count, object_map_y, field_scratch_row, true);
}

/*
 * @routine C0:5C6D ObjectAheadRight
 * WHAT IT DOES: The test for an object that faces right: is the other one less than a tile to the right of
 * it, and less than a tile above or below?
 * HOW: As for facing down, with columns and rows changed about.
 * WAITS: no.
 * Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
 * only the high byte means anything.
 */
struct r_a16_c ObjectAheadRight(bool c)
{
    return is_ahead(c, object_map_x, field_scratch_count, object_map_y, field_scratch_row, false);
}
