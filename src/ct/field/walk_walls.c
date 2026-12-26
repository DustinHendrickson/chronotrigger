/* The leader against the walls and objects: whether the step of the frame can be made, whether the leader
   slides around a corner instead, and which half of a slanting step is left. The leader is as wide as 14
   pixels here and its place is the middle of its feet; places and steps are in 16ths of a pixel, 256 to a
   tile. */
#include "ct.h"

enum {
    BODY = 0x0070,              /* seven pixels: from the middle to the side, and from the feet up */
    MIDDLE = 0x0040,            /* four pixels: from the feet up to where objects are looked for */
    SLIDE = 0x0010,             /* sliding around a corner: one pixel */
    SLIDE_BACK = 0xFFF0
};

/*
 * @routine C0:8A6D MapStepAgainstWalls
 * WHAT IT DOES: Tests the frame's step against the map and the objects, by the way it goes.
 * HOW: The signs of the two halves of the step choose one of eight routines; a step of nothing is not tested.
 * WAITS: no.
 * Entry: the step. Exit: nothing; the step is what is left of it.
 */
void MapStepAgainstWalls(void)
{
    u8 down = rd8(frame_step_y);
    u8 right = rd8(frame_step_x);

    if (down == 0) {
        if (right == 0) {
            return;
        }
        if (right & 0x80) {
            MapStepLeft();
        } else {
            MapStepRight();
        }
    } else if (down & 0x80) {
        if (right == 0) {
            MapStepUp();
        } else if (right & 0x80) {
            MapStepUpLeft();
        } else {
            MapStepUpRight();
        }
    } else {
        if (right == 0) {
            MapStepDown();
        } else if (right & 0x80) {
            MapStepDownLeft();
        } else {
            MapStepDownRight();
        }
    }
}

/* The tile number of the spot to test: the row in the high byte, the column in the low one. */
static u16 spot_tile(void)
{
    u16 down = rd16(spot_y);

    return W(HI(down), rd8(spot_column));
}

/*
 * @routine C0:8A9E MapTestSpot
 * WHAT IT DOES: Tells whether the leader may stand at a spot of the map.
 * HOW: A treasure's tile stops the leader for good. On any other tile the shape of its walls and its height
 * are looked up for the exact spot.
 *   It is also reached with 16-bit index registers. That changes nothing: the look at the treasure's tile
 * sets the width itself, to 8 bits when it goes on.
 * WAITS: no.
 * Entry: the spot is stored. Exit: c = the spot is closed; z = false if a treasure closes it, so that no
 * sliding is tried.
 */
struct r_c_z MapTestSpot(void)
{
    if (MapTreasureOrGround(spot_tile())) {
        return (struct r_c_z){ true, false };
    }
    (void)MapGroundAtSpot(0);
    return (struct r_c_z){ MapHeightCloses(), true };
}

struct r_c_z MapTestSpot_x16(void)
{
    if (MapTreasureOrGround(spot_tile())) {
        return (struct r_c_z){ true, false };
    }
    MapGroundAtSpot_x16(0);
    return (struct r_c_z){ MapHeightCloses(), true };
}

/* Sets one coordinate of the spot, then tests it. */
static struct r_c_z test_at(u32 coordinate, u16 value)
{
    wr16(coordinate, value);
    return MapTestSpot();
}

/* The same for the first spot of a step. */
static struct r_c_z test_first_at(u32 coordinate, u16 value)
{
    wr16(coordinate, value);
    return MapTestSpot_x16();
}

static void stop_sideways(void)
{
    wr16(frame_step_x, 0);
}

static void stop_up_down(void)
{
    wr16(frame_step_y, 0);
}

/* The leader's place across with a step, at its right side. A carry of the first sum goes into the second,
   which only a place beyond the map's end would give. */
static u16 right_side(void)
{
    bool carry = false;
    u16 side = add16(rd16(strip_column_or_leader_test_x), BODY, &carry);

    return add16(side, rd16(frame_step_x), &carry);
}

/* The same at its left side. */
static u16 left_side(void)
{
    u16 side = (u16)(rd16(strip_column_or_leader_test_x) - BODY);

    return (u16)(side + rd16(frame_step_x));
}

/* The left side where the original adds the carry of the subtraction too: a 16th of a pixel more. */
static u16 left_side_and_carry(void)
{
    bool carry = true;
    u16 side = sub16(rd16(strip_column_or_leader_test_x), BODY, &carry);

    return add16(side, rd16(frame_step_x), &carry);
}

/* The leader's feet with the step, and its upper end with the step. */
static u16 lower_side(void)
{
    u16 feet = rd16(strip_row_or_leader_test_y);

    return (u16)(feet + rd16(frame_step_y));
}

static u16 upper_side(void)
{
    u16 top = (u16)(rd16(strip_row_or_leader_test_y) - BODY);

    return (u16)(top + rd16(frame_step_y));
}

static u16 upper_side_from_feet(void)
{
    u16 feet = rd16(strip_row_or_leader_test_y);

    return (u16)((u16)(feet + rd16(frame_step_y)) - BODY);
}

/* Takes the step out of one coordinate of the spot, and gives the step up: only the slide is left. */
static void give_up_step(u32 coordinate, u32 step)
{
    u16 place = rd16(coordinate);

    wr16(coordinate, (u16)(place - rd16(step)));
    wr16(step, 0);
}

/* The leader's object. Right after a treasure has closed a spot the index registers are still 16 bits
   wide, so a step that goes on from there reads the whole word. Its upper half is 0. */
static u16 leader_number(bool whole_word)
{
    return whole_word ? rd16(leader_object) : rd8(leader_object);
}

/* The leader's place, kept for the tests. */
static u16 leader_across(u16 leader)
{
    u16 place = rd16(object_map_x + leader);

    wr16(strip_column_or_leader_test_x, place);
    return place;
}

static u16 leader_down(u16 leader)
{
    u16 place = rd16(object_map_y + leader);

    wr16(strip_row_or_leader_test_y, place);
    return place;
}

/*
 * @routine C0:8AB5 MapStepRight
 * WHAT IT DOES: A step to the right.
 * HOW: An object ahead stops it. Else the two corners of the right side are tested by the routine that right
 * and left share.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepRight(void)
{
    u8 leader;
    u16 place;
    bool carry = false;

    wr8(frame_step_x_high, 0);
    wr8(frame_step_y_high, 0);
    leader = rd8(leader_object);
    place = add16(leader_across(leader), BODY, &carry);
    wr16(spot_x, add16(place, rd16(frame_step_x), &carry));
    place = leader_down(leader);
    wr16(spot_y, (u16)(place - MIDDLE));
    if (MapObjectBlocksStep()) {
        stop_sideways();
        return;
    }
    MapStepSideways();
}

/*
 * @routine C0:8AE4 MapStepSideways
 * WHAT IT DOES: A step to the right or left: goes, stops, or slides around a corner that is in the way.
 * HOW: Tests the lower corner of the side that leads, then the upper one. Both open: the leader goes. Both
 * closed: it stops. One of them closed by a wall: the leader goes with a pixel up or down as well, away from
 * the closed corner, if the corners are open there; if the leading corner still is not, it only slides that
 * pixel, and if that is closed too it stands. A treasure in the way stops the step without a slide, but only
 * where the lower corner meets it.
 * WAITS: no.
 * Entry: the leader's place, the step and the spot across are stored. Exit: nothing.
 */
void MapStepSideways(void)
{
    struct r_c_z spot = test_first_at(spot_y, rd16(strip_row_or_leader_test_y));

    if (!spot.c) {
        spot = test_at(spot_y, (u16)(rd16(strip_row_or_leader_test_y) - BODY));
        if (!spot.c) {
            MapStepTaken();
            return;
        }
        /* Only the upper corner is closed: down past it. */
        wr16(frame_step_y, SLIDE);
        spot = test_at(spot_y, (u16)(rd16(strip_row_or_leader_test_y) + SLIDE));
        if (spot.c) {
            stop_sideways();
            stop_up_down();
            return;
        }
        spot = test_at(spot_y, upper_side());
        if (spot.c) {
            give_up_step(spot_x, frame_step_x);
            spot = test_at(spot_y, lower_side());
            if (spot.c) {
                stop_up_down();
                return;
            }
        }
        MapStepTaken();
        return;
    }

    if (!spot.z) {
        stop_sideways();
        return;
    }
    spot = test_at(spot_y, (u16)(rd16(strip_row_or_leader_test_y) - BODY));
    if (spot.c) {
        stop_sideways();
        return;
    }
    /* Only the lower corner is closed: up past it. */
    wr16(frame_step_y, SLIDE_BACK);
    spot = test_at(spot_y, (u16)(rd16(strip_row_or_leader_test_y) + SLIDE_BACK));
    if (spot.c) {
        give_up_step(spot_x, frame_step_x);
        spot = test_at(spot_y, upper_side());
        if (spot.c) {
            stop_up_down();
            return;
        }
    } else {
        if (!spot.z) {
            stop_sideways();
            return;
        }
        spot = test_at(spot_y, upper_side());
        if (spot.c) {
            stop_sideways();
            stop_up_down();
            return;
        }
    }
    MapStepTaken();
}

/*
 * @routine C0:8BC4 MapStepLeft
 * WHAT IT DOES: A step to the left.
 * HOW: An object ahead stops it. Else the two corners of the left side are tested by the routine that right
 * and left share.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepLeft(void)
{
    u8 leader;
    u16 place;

    wr8(frame_step_x_high, 0xFF);
    wr8(frame_step_y_high, 0);
    leader = rd8(leader_object);
    place = leader_across(leader);
    place = (u16)(place + rd16(frame_step_x));
    wr16(spot_x, (u16)(place - BODY));
    place = leader_down(leader);
    wr16(spot_y, (u16)(place - MIDDLE));
    if (MapObjectBlocksStep()) {
        stop_sideways();
        return;
    }
    MapStepSideways();
}

/* A step up or down past the objects: goes, stops, or slides around a corner that is in the way. The spot's
   row is set; the left corner of the side that leads is tested, then the right one. */
static void step_up_or_down(void)
{
    struct r_c_z spot = test_first_at(spot_x, (u16)(rd16(strip_column_or_leader_test_x) - BODY));

    if (!spot.c) {
        bool carry = false;
        u16 side;

        spot = test_at(spot_x, (u16)(rd16(strip_column_or_leader_test_x) + BODY));
        if (!spot.c) {
            MapStepTaken();
            return;
        }
        if (!spot.z) {
            stop_up_down();
            return;
        }
        /* Only the right corner is closed: left past it. The carry of the first sum goes into the second. */
        wr16(frame_step_x, SLIDE_BACK);
        side = add16(SLIDE_BACK, rd16(strip_column_or_leader_test_x), &carry);
        spot = test_at(spot_x, add16(side, BODY, &carry));
        if (spot.c) {
            give_up_step(spot_y, frame_step_y);
            spot = test_at(spot_x, left_side());
            if (spot.c) {
                stop_sideways();
                return;
            }
        } else {
            spot = test_at(spot_x, left_side());
            if (spot.c) {
                stop_sideways();
                stop_up_down();
                return;
            }
        }
        MapStepTaken();
        return;
    }

    if (!spot.z) {
        stop_up_down();
        return;
    }
    spot = test_at(spot_x, (u16)(rd16(strip_column_or_leader_test_x) + BODY));
    if (spot.c) {
        stop_up_down();
        return;
    }
    /* Only the left corner is closed: right past it. */
    wr16(frame_step_x, SLIDE);
    spot = test_at(spot_x, (u16)(rd16(strip_column_or_leader_test_x) + SLIDE - BODY));
    if (spot.c) {
        give_up_step(spot_y, frame_step_y);
        spot = test_at(spot_x, right_side());
        if (spot.c) {
            stop_sideways();
            return;
        }
    } else {
        spot = test_at(spot_x, right_side());
        if (spot.c) {
            stop_sideways();
            stop_up_down();
            return;
        }
    }
    MapStepTaken();
}

/* A step up. */
static void step_up(bool after_treasure)
{
    u16 leader;
    u16 place;

    wr8(frame_step_y_high, 0xFF);
    wr8(frame_step_x_high, 0);
    leader = leader_number(after_treasure);
    wr16(spot_x, leader_across(leader));
    place = (u16)(leader_down(leader) - BODY);
    wr16(spot_y, (u16)(place + rd16(frame_step_y)));
    if (MapObjectBlocksStep()) {
        wr8(frame_step_y, 0);
        wr8(frame_step_y_high, 0);
        return;
    }
    step_up_or_down();
}

/*
 * @routine C0:8BF9 MapStepUp
 * WHAT IT DOES: A step up: goes, stops, or slides around a corner that is in the way.
 * HOW: An object ahead stops it. Then the two upper corners are tested. Both open: the leader goes; both
 * closed: it stops. One closed by a wall: the leader goes with a pixel to the side as well, away from the
 * closed corner; if that corner is still closed it only slides, and if there is no room to slide it stands. A
 * treasure stops the step without a slide.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepUp(void)
{
    step_up(false);
}

/* A step down. */
static void step_down(bool after_treasure)
{
    u16 leader;
    u16 place;

    wr8(frame_step_y_high, 0);
    wr8(frame_step_x_high, 0);
    leader = leader_number(after_treasure);
    wr16(spot_x, leader_across(leader));
    place = leader_down(leader);
    wr16(spot_y, (u16)(place + rd16(frame_step_y)));
    if (MapObjectBlocksStep()) {
        wr8(frame_step_y, 0);
        return;
    }
    step_up_or_down();
}

/*
 * @routine C0:8D11 MapStepDown
 * WHAT IT DOES: A step down: goes, stops, or slides around a corner that is in the way.
 * HOW: As a step up, with the two corners at the feet.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepDown(void)
{
    step_down(false);
}

/* A slanting step that cannot be made at all. */
static void stop_slanting(void)
{
    stop_up_down();
    stop_sideways();
}

/*
 * @routine C0:8E21 MapStepUpRight
 * WHAT IT DOES: A slanting step up and right: goes whole, goes in one of the two directions, or stops.
 * HOW: An object ahead stops it. Then the corner that leads is tested and the two beside it, each where the
 * step would bring it. The upper left one closed: only the way right is left, if the lower right one is open.
 * The lower right one closed: only the way up. Those go on as the straight steps do, with their sliding. Only
 * the corner that leads closed: the leader stops.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepUpRight(void)
{
    u8 leader;
    u16 place;
    bool carry = false;
    bool corner_closed;
    struct r_c_z side;

    wr8(frame_step_y_high, 0xFF);
    wr8(frame_step_x_high, 0);
    leader = rd8(leader_object);
    place = add16(leader_across(leader), BODY, &carry);
    wr16(spot_x, add16(place, rd16(frame_step_x), &carry));
    place = (u16)(leader_down(leader) - BODY);
    wr16(spot_y, (u16)(place + rd16(frame_step_y)));
    if (MapObjectBlocksStep()) {
        stop_slanting();
        return;
    }

    corner_closed = MapTestSpot_x16().c;
    if (test_at(spot_x, left_side()).c) {
        wr16(spot_x, right_side());
        if (test_at(spot_y, lower_side()).c) {
            stop_slanting();
            return;
        }
        stop_up_down();
        MapStepRight();
        return;
    }
    wr16(spot_x, right_side());
    side = test_at(spot_y, lower_side());
    if (side.c) {
        stop_sideways();
        if (side.z) {
            MapStepUp();
        } else {
            step_up(true);
        }
        return;
    }
    if (corner_closed) {
        stop_sideways();
        stop_up_down();
        return;
    }
    MapStepTaken();
}

/*
 * @routine C0:8EF1 MapStepUpLeft
 * WHAT IT DOES: A slanting step up and left: goes whole, goes in one of the two directions, or stops.
 * HOW: As the step up and right, with the sides changed. In one of the tests of the left side the carry of a
 * subtraction is added as well, so the spot is a 16th of a pixel further right.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepUpLeft(void)
{
    u8 leader;
    u16 place;
    bool corner_closed;
    struct r_c_z side;

    wr8(frame_step_y_high, 0xFF);
    wr8(frame_step_x_high, 0xFF);
    leader = rd8(leader_object);
    place = (u16)(leader_across(leader) - BODY);
    wr16(spot_x, (u16)(place + rd16(frame_step_x)));
    place = (u16)(leader_down(leader) - BODY);
    wr16(spot_y, (u16)(place + rd16(frame_step_y)));
    if (MapObjectBlocksStep()) {
        stop_slanting();
        return;
    }

    corner_closed = MapTestSpot_x16().c;
    if (test_at(spot_x, right_side()).c) {
        wr16(spot_x, left_side());
        if (test_at(spot_y, lower_side()).c) {
            stop_slanting();
            return;
        }
        stop_up_down();
        MapStepLeft();
        return;
    }
    wr16(spot_x, left_side_and_carry());
    side = test_at(spot_y, lower_side());
    if (side.c) {
        stop_sideways();
        if (side.z) {
            MapStepUp();
        } else {
            step_up(true);
        }
        return;
    }
    if (corner_closed) {
        stop_sideways();
        stop_up_down();
        return;
    }
    MapStepTaken();
}

/*
 * @routine C0:8FC1 MapStepDownLeft
 * WHAT IT DOES: A slanting step down and left: goes whole, goes in one of the two directions, or stops.
 * HOW: An object ahead stops it. Then the corner that leads is tested and the two beside it. The lower right
 * one closed: only the way left is left, if the upper left one is open. The upper left one closed: only the
 * way down. Only the corner that leads closed: the leader stops. One test of the left side is a 16th of a
 * pixel off, by a carry.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepDownLeft(void)
{
    u8 leader;
    u16 place;
    bool corner_closed;
    struct r_c_z side;

    wr8(frame_step_y_high, 0);
    wr8(frame_step_x_high, 0xFF);
    leader = rd8(leader_object);
    place = (u16)(leader_across(leader) - BODY);
    wr16(spot_x, (u16)(place + rd16(frame_step_x)));
    place = leader_down(leader);
    wr16(spot_y, (u16)(place + rd16(frame_step_y)));
    if (MapObjectBlocksStep()) {
        stop_slanting();
        return;
    }

    corner_closed = MapTestSpot_x16().c;
    if (test_at(spot_x, right_side()).c) {
        wr16(spot_x, left_side());
        if (test_at(spot_y, upper_side_from_feet()).c) {
            stop_slanting();
            return;
        }
        stop_up_down();
        MapStepLeft();
        return;
    }
    wr16(spot_x, left_side_and_carry());
    side = test_at(spot_y, upper_side_from_feet());
    if (side.c) {
        stop_sideways();
        if (side.z) {
            MapStepDown();
        } else {
            step_down(true);
        }
        return;
    }
    if (corner_closed) {
        stop_sideways();
        stop_up_down();
        return;
    }
    MapStepTaken();
}

/* The right side without the carry between the two sums. */
static u16 right_side_plain(void)
{
    u16 side = (u16)(rd16(strip_column_or_leader_test_x) + BODY);

    return (u16)(side + rd16(frame_step_x));
}

/*
 * @routine C0:909C MapStepDownRight
 * WHAT IT DOES: A slanting step down and right: goes whole, goes in one of the two directions, or stops.
 * HOW: As the step down and left, with the sides changed.
 * WAITS: no.
 * Entry: the step. Exit: nothing.
 */
void MapStepDownRight(void)
{
    u8 leader;
    u16 place;
    bool corner_closed;
    struct r_c_z side;

    wr8(frame_step_y_high, 0);
    wr8(frame_step_x_high, 0);
    leader = rd8(leader_object);
    place = (u16)(leader_across(leader) + BODY);
    wr16(spot_x, (u16)(place + rd16(frame_step_x)));
    place = leader_down(leader);
    wr16(spot_y, (u16)(place + rd16(frame_step_y)));
    if (MapObjectBlocksStep()) {
        stop_slanting();
        return;
    }

    corner_closed = MapTestSpot_x16().c;
    if (test_at(spot_x, left_side_and_carry()).c) {
        wr16(spot_x, right_side_plain());
        if (test_at(spot_y, upper_side_from_feet()).c) {
            stop_slanting();
            return;
        }
        stop_up_down();
        MapStepRight();
        return;
    }
    wr16(spot_x, right_side());
    side = test_at(spot_y, upper_side_from_feet());
    if (side.c) {
        stop_sideways();
        if (side.z) {
            MapStepDown();
        } else {
            step_down(true);
        }
        return;
    }
    if (corner_closed) {
        stop_sideways();
        stop_up_down();
        return;
    }
    MapStepTaken();
}
