/* How a follower on the world map gets to its target: a way of one or two straight legs, across
 * first or up and down first, over tiles that can be walked on. */
#include "ct.h"

/* The plan: which way first, and how many legs. */
enum { ACROSS = 0x10, VERTICAL = 0x20, ONE_LEG = 0x01, TWO_LEGS = 0x02 };
enum { ACROSS_FIRST_BLOCKED = 0x01, VERTICAL_FIRST_BLOCKED = 0x02 };

/* The size of a signed number. */
static u16 size_of(u16 number)
{
    return (number & 0x8000) != 0 ? (u16)-number : number;
}

/*
 * @routine C2:3FBC WorldFollowerPlan
 * WHAT IT DOES: Plans the follower's way to the party.
 * HOW: The tiles of the follower and of the party's place are put side by side as four bytes, both
 * ways of two legs are tried on the map, and what was found blocked picks the handler. The way is
 * tried to where the party is, though the target may be a place on the trail.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: the slot.
 */
u16 WorldFollowerPlan(void)
{
    u16 slot = rd16(world_current_object);

    wr16(world_look_x, rd16(world_object_x + slot) >> 3);
    wr16(world_object_script_bank, rd16(world_walker_places) >> 3);
    wr16(world_look_y_or_script_wait, rd16(world_object_y + slot) >> 3);
    wr16(world_object_animation, rd16(world_walker_places + 2) >> 3);
    return WorldFollowerPlanPick(WorldFollowerTryWays());
}

/*
 * @routine C2:3FE3 WorldFollowerPlanPick
 * WHAT IT DOES: Makes the plan that suits what is blocked.
 * HOW: 0 neither way, 1 across first, 2 up and down first, 3 both.
 * WAITS: no.
 * Entry: a: what is blocked. Exit: the slot.
 */
u16 WorldFollowerPlanPick(u16 a)
{
    return WorldFollowerPlanKind(W(HI(a), LO(a) << 1));
}

/*
 * @routine C2:3FF0 WorldFollowerPlanFree
 * WHAT IT DOES: Both ways are free: the follower goes the longer leg first.
 * HOW: With no distance across or none down there is one leg only.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: the slot.
 */
u16 WorldFollowerPlanFree(void)
{
    u16 slot = rd16(world_current_object);
    u16 distance = rd16(world_object_x_distance_or_tiles + slot);

    if (distance == 0) {
        WorldFollowerPlanVerticalOnly(slot);
        return slot;
    }
    wr16(world_look_x, size_of(distance));
    distance = rd16(world_object_y_distance + slot);
    if (distance == 0) {
        WorldFollowerPlanAcrossOnly(slot);
        return slot;
    }
    if (size_of(distance) >= rd16(world_look_x)) {
        WorldFollowerPlanVerticalThenAcross(slot);
    } else {
        WorldFollowerPlanAcrossThenVertical(slot);
    }
    return slot;
}

/*
 * @routine C2:4012 WorldFollowerPlanShortFirst
 * WHAT IT DOES: Plans the shorter leg first. Nothing found in the game uses it.
 * HOW: Like the plan with both ways free, with the two last choices changed about.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: nothing.
 */
void WorldFollowerPlanShortFirst(void)
{
    u16 slot = rd16(world_current_object);
    u16 distance = rd16(world_object_x_distance_or_tiles + slot);

    if (distance == 0) {
        WorldFollowerPlanVerticalOnly(slot);
        return;
    }
    wr16(world_look_x, size_of(distance));
    distance = rd16(world_object_y_distance + slot);
    if (distance == 0) {
        WorldFollowerPlanAcrossOnly(slot);
        return;
    }
    if (size_of(distance) >= rd16(world_look_x)) {
        WorldFollowerPlanAcrossThenVertical(slot);
    } else {
        WorldFollowerPlanVerticalThenAcross(slot);
    }
}

/*
 * @routine C2:4032 WorldFollowerPlanVerticalOnly
 * WHAT IT DOES: The plan is one leg, up or down.
 * HOW: Hands the plan on to be kept.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerPlanVerticalOnly(u16 x)
{
    WorldFollowerPlanKeep(VERTICAL | ONE_LEG, x);
}

/*
 * @routine C2:4037 WorldFollowerPlanAcrossOnly
 * WHAT IT DOES: The plan is one leg, left or right.
 * HOW: Hands the plan on to be kept.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerPlanAcrossOnly(u16 x)
{
    WorldFollowerPlanKeep(ACROSS | ONE_LEG, x);
}

/*
 * @routine C2:403C WorldFollowerPlanVerticalThenAcross
 * WHAT IT DOES: The plan is two legs, the first up or down.
 * HOW: Hands the plan on to be kept.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerPlanVerticalThenAcross(u16 x)
{
    WorldFollowerPlanKeep(VERTICAL | TWO_LEGS, x);
}

/*
 * @routine C2:4041 WorldFollowerPlanAcrossThenVertical
 * WHAT IT DOES: The plan is two legs, the first left or right.
 * HOW: Hands the plan on to be kept.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerPlanAcrossThenVertical(u16 x)
{
    WorldFollowerPlanKeep(ACROSS | TWO_LEGS, x);
}

/*
 * @routine C2:4044 WorldFollowerPlanKeep
 * WHAT IT DOES: Keeps the follower's plan.
 * HOW: One byte of the object: which way first, and how many legs.
 * WAITS: no.
 * Entry: a: the plan; x: the follower's slot. Exit: nothing.
 */
void WorldFollowerPlanKeep(u8 a, u16 x)
{
    wr8(world_object_plan + x, a);
}

/*
 * @routine C2:404C WorldFollowerPlanAcrossBlocked
 * WHAT IT DOES: Going across first is blocked: the plan is up or down first.
 * HOW: Two legs in any case.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: the slot.
 */
u16 WorldFollowerPlanAcrossBlocked(void)
{
    u16 slot = rd16(world_current_object);

    wr8(world_object_plan + slot, VERTICAL | TWO_LEGS);
    return slot;
}

/*
 * @routine C2:4056 WorldFollowerPlanVerticalBlocked
 * WHAT IT DOES: Going up or down first is blocked: the plan is across first.
 * HOW: Two legs in any case.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: the slot.
 */
u16 WorldFollowerPlanVerticalBlocked(void)
{
    u16 slot = rd16(world_current_object);

    wr8(world_object_plan + slot, ACROSS | TWO_LEGS);
    return slot;
}

/*
 * @routine C2:4060 WorldFollowerPlanAlongTrail
 * WHAT IT DOES: Both ways to the party are blocked: the follower goes to a place on the leader's
 * trail instead.
 * HOW: From the newest of the sixteen places backwards, the first that can be reached with two legs
 * becomes the target, on a whole tile. If none can, the usual place on the trail is the target and
 * the plan is made as if the way were free.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: the slot.
 */
u16 WorldFollowerPlanAlongTrail(void)
{
    u16 slot, at;
    u8 blocked;

    wr8(world_object_y_fraction, 16);
    wr8(world_trail_try, (u8)(rd8(world_trail_at) - 2) & 0x1F);
    wr8(world_object_x_speed_fraction, 0);
    do {
        slot = rd16(world_current_object);
        at = rd16(world_trail_try);
        wr16(world_look_x, rd16(world_object_x + slot) >> 3);
        wr16(world_object_script_bank, rd16(world_trail_x + at) >> 3);
        wr16(world_look_y_or_script_wait, rd16(world_object_y + slot) >> 3);
        wr16(world_object_animation, rd16(world_trail_y + at) >> 3);
        blocked = LO(WorldFollowerTryWays());
        if (blocked != (ACROSS_FIRST_BLOCKED | VERTICAL_FIRST_BLOCKED)) {
            wr8(world_work_1b, blocked);
            at = rd16(world_trail_try);
            slot = rd16(world_current_object);
            wr16(world_object_target_x + slot, rd16(world_trail_x + at) & 0xFFF8);
            wr16(world_object_target_y + slot, rd16(world_trail_y + at) & 0xFFF8);
            WorldFollowerDistance(slot);
            return WorldFollowerPlanPick(rd8(world_work_1b));
        }
        wr16(world_trail_try, (u16)(rd16(world_trail_try) - 2) & 0x001F);
    } while (dec8(world_object_y_fraction) != 0);
    slot = rd16(world_current_object);
    WorldFollowerTargetTrail(slot);
    WorldFollowerDistance(slot);
    return WorldFollowerPlanPick(0);
}

/*
 * @routine C2:41B5 WorldFollowerTryWays
 * WHAT IT DOES: Tries both ways of two legs from one tile to another, and says which are blocked.
 * HOW: Across and then up or down; then up or down and then across. A leg that is blocked ends its
 * try. The place of the walker goes on with it from the first leg to the second.
 * WAITS: no.
 * Entry: the tiles, from x, to x, from y, to y, in four scratch bytes. Exit: a: bit 0 across first is
 * blocked, bit 1 up or down first is.
 */
u16 WorldFollowerTryWays(void)
{
    wr8(world_other_y_or_animation_wait, 0);
    wr8(world_try_x, rd8(world_look_x));
    wr8(world_try_y, rd8(world_look_y_or_script_wait));
    wr8(world_object_script, rd8(world_object_script_bank));
    if (WorldFollowerTryAcross()) {
        set8(world_other_y_or_animation_wait, ACROSS_FIRST_BLOCKED);
    } else {
        wr8(world_object_script, rd8(world_object_animation));
        if (WorldFollowerTryVertical()) {
            set8(world_other_y_or_animation_wait, ACROSS_FIRST_BLOCKED);
        }
    }
    wr8(world_try_x, rd8(world_look_x));
    wr8(world_try_y, rd8(world_look_y_or_script_wait));
    wr8(world_object_script, rd8(world_object_animation));
    if (WorldFollowerTryVertical()) {
        set8(world_other_y_or_animation_wait, VERTICAL_FIRST_BLOCKED);
    } else {
        wr8(world_object_script, rd8(world_object_script_bank));
        if (WorldFollowerTryAcross()) {
            set8(world_other_y_or_animation_wait, VERTICAL_FIRST_BLOCKED);
        }
    }
    return rd8(world_other_y_or_animation_wait);
}

/* Where the world's map and the properties of its tiles lie in work RAM. */
static void point_at_map(void)
{
    wr16(world_object_tiles, 0x5800);
    wr8(world_object_x_fraction, 0x7E);
    wr16(world_tile_kinds_pointer, 0x7000);
    wr8(world_tile_kinds_bank, 0x7E);
}

/*
 * @routine C2:4205 WorldFollowerTryAcross
 * WHAT IT DOES: Tries a leg to the left or right, tile by tile.
 * HOW: Looks at the row above the walker's tile, from the next tile to the last. A tile with either
 * of the bits 0 and 1 set blocks. The sign of the 8-bit difference gives the direction, so more than
 * 127 tiles go the wrong way round.
 * WAITS: no.
 * Entry: x and y of the walker and the x to reach, in tiles, in scratch bytes. Exit: carry set if
 * blocked; x is where the try ended.
 */
bool WorldFollowerTryAcross(void)
{
    u8 goal, here;
    s8 way;

    point_at_map();
    dec8(world_try_y);
    goal = rd8(world_object_script);
    way = (s8)(u8)(goal - rd8(world_try_x));
    if (way != 0) {
        do {
            if (way < 0) {
                dec8(world_try_x);
            } else {
                inc8(world_try_x);
            }
            wr8(world_argument_1, rd8(world_try_x));
            wr8(world_argument_2, rd8(world_try_y));
            if ((WorldReadGround() & 0x03) != 0) {
                inc8(world_try_y);
                return true;
            }
            here = rd8(world_try_x);
        } while (here != rd8(world_object_script));
    }
    inc8(world_try_y);
    return false;
}

/*
 * @routine C2:425A WorldFollowerTryVertical
 * WHAT IT DOES: Tries a leg up or down, tile by tile.
 * HOW: Looks at two tiles in the row above the walker's, its own column and the one before, from the
 * next tile to the last. A tile with either of the bits 0 and 1 set blocks. The first tile's
 * properties are kept in the object meanwhile.
 * WAITS: no.
 * Entry: x and y of the walker and the y to reach, in tiles, in scratch bytes. Exit: carry set if
 * blocked; y is where the try ended.
 */
bool WorldFollowerTryVertical(void)
{
    u8 goal, here, kind;
    u16 slot;
    s8 way;

    point_at_map();
    dec8(world_try_y);
    dec8(world_object_script);
    goal = rd8(world_object_script);
    way = (s8)(u8)(goal - rd8(world_try_y));
    if (way != 0) {
        do {
            if (way < 0) {
                dec8(world_try_y);
            } else {
                inc8(world_try_y);
            }
            wr8(world_argument_1, (u8)(rd8(world_try_x) - 1));
            wr8(world_argument_2, rd8(world_try_y));
            kind = WorldReadGround();
            slot = rd16(world_current_object);
            wr8(world_object_tiles_above + slot, kind);
            wr8(world_argument_1, rd8(world_try_x));
            wr8(world_argument_2, rd8(world_try_y));
            kind = WorldReadGround();
            slot = rd16(world_current_object);
            kind |= rd8(world_object_tiles_above + slot);
            if ((kind & 0x03) != 0) {
                inc8(world_try_y);
                return true;
            }
            here = rd8(world_try_y);
        } while (here != rd8(world_object_script));
    }
    inc8(world_try_y);
    return false;
}
