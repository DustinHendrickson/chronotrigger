/* The party on the map: the leader's steps are recorded, and the second and third member walk them after the
   leader. The record is a ring of 128 steps: movement across and down, speeds held by the pad, sprite
   priorities, ground marks. */
#include "ct.h"

enum {
    RING = 0x7F,
    GAP_WALKING = 0x18,         /* steps a member stays behind while the leader moves, */
    GAP_STANDING = 0x10,        /* and how near it may come when the leader stands */
    ON_LADDER = 0x04
};

/*
 * @routine C0:9DC3 PartyTrailStart
 * WHAT IT DOES: Sets the party up on a new map: an empty record of steps, and the height, sprite priorities
 * and ground marks of the place where it comes in.
 * HOW: The three places in the ring and the first movements in it are cleared. The ground is looked up at the
 * entry tile, in the middle across and at its lowest line; a height of 0 there counts as 1. The followers get
 * the lower part's priority for both of their parts.
 * WAITS: no.
 * Entry: the entry tile is stored; y = the caller's. Exit: y, or 0 if the entry tile has a slanting wall.
 */
u8 PartyTrailStart(u8 y)
{
    u8 height, priority, member;

    wr8(trail_leader_place, 0);
    wr8(trail_second_place, 0);
    wr8(trail_third_place, 0);
    wr8(trail_steps_x, 0);
    wr8(trail_steps_y, 0);
    wr8(trail_speeds_x, 0);
    wr8(trail_speeds_y, 0);

    MapGroundAt(rd16(arrival_column));
    wr8(spot_x, 0x80);
    wr8(spot_y, 0xFF);
    y = MapGroundAtSpot(y);
    height = rd8(strip_third_or_spot_height);
    if (height == 0) {
        height = 1;
    }
    wr8(leader_height, height);

    priority = rd8(strip_second_or_spot_upper_depth);
    member = rd8(leader_object);
    wr8(object_upper_depth + member, priority);
    priority = rd8(spot_lower_depth);
    wr8(object_lower_depth + member, priority);
    member = rd8(second_member_object);
    wr8(object_upper_depth + member, priority);
    wr8(object_lower_depth + member, priority);
    member = rd8(third_member_object);
    wr8(object_upper_depth + member, priority);
    wr8(object_lower_depth + member, priority);
    wr8(leader_ground_marks, rd8(strip_rest_or_ground_marks));
    return y;
}

/*
 * @routine C0:9E29 PartyLeaderStep
 * WHAT IT DOES: The leader's frame: chooses its picture, moves it, and records the step for the others.
 * HOW: If the leader does not move, its movement is cleared and nothing is recorded, so the others wait. Else
 * the ring goes on by one and gets the movement, the pad's speeds, the sprite priorities and the ground
 * marks.
 * WAITS: no.
 * Entry: the object handled is the leader; its movement has been worked out. Exit: the object's number.
 */
u8 PartyLeaderStep(void)
{
    u8 object = PartyLeaderPicture();
    u8 step, v;

    if (rd8(leader_step_x) == 0) {
        if (rd8(leader_step_y) == 0) {
            u8 standing = rd8(current_object);

            wr8(object_step_x + standing, 0);
            wr8(object_step_y + standing, 0);
            return object;
        }
    } else {
        (void)rd8(leader_step_y);
    }

    step = (u8)(rd8(trail_leader_place) + 1) & RING;
    wr8(trail_leader_place, step);
    object = rd8(current_object);
    v = rd8(leader_step_x);
    wr8(trail_steps_x + step, v);
    wr8(object_step_x + object, v);
    v = rd8(leader_step_y);
    wr8(trail_steps_y + step, v);
    wr8(object_step_y + object, v);
    wr8(trail_speeds_x + step, rd8(pad_speed_x));
    wr8(trail_speeds_y + step, rd8(pad_speed_y));
    wr8(trail_upper_depths + step, rd8(object_upper_depth + object));
    wr8(trail_lower_depths + step, rd8(object_lower_depth + object));
    wr8(trail_ground_marks + step, rd8(leader_ground_marks));
    return object;
}

/* The picture stays the same one and starts from its beginning. */
static void hold_picture(u8 object)
{
    wr8(object_animation_step + object, 0);
    wr8(object_pose_ticks + object, 0);
}

/* Two speeds make the index of the picture's table: a number for nothing, forward slow and fast, back slow
   and fast (0, 2, 4, 6, 8), across in steps of 2 and down in steps of 16. */
static u8 speed_number(u8 speed)
{
    if (speed & 0x80) {
        speed = (u8)((u8)~speed + 0x21);
    }
    return speed;
}

static void picture_by_speeds(u32 across, u32 down, u8 object)
{
    u8 v;

    wr8(field_scratch_count, speed_number(rd8(across)) >> 3);
    v = speed_number(rd8(down));
    v |= rd8(field_scratch_count);
    PartyMoveBySpeeds(v & 0x7E, object);
}

/* On a ladder: the climbing picture moves with a step up or down and stands without one. A comparison with
   the speed of running has no use. */
static void picture_on_ladder(u32 down, u8 object)
{
    if (rd8(down) == 0) {
        hold_picture(object);
    } else {
        PartyPictureClimb(object);
    }
}

/*
 * @routine C0:9E84 PartyLeaderPicture
 * WHAT IT DOES: Chooses the leader's facing and picture by the speeds the pad asks for and the ground.
 * HOW: On a ladder the climbing picture. On other marked ground, which is ground that pushes, a mark is set
 * for the running picture. Else the two speeds together are the index of a table of 65 routines.
 * WAITS: no.
 * Entry: the object handled is the leader. Exit: its number.
 */
u8 PartyLeaderPicture(void)
{
    u8 object, marks;

    wr8(field_scratch_e5, 0);
    object = rd8(current_object);
    marks = rd8(leader_ground_marks);
    if (marks & ON_LADDER) {
        picture_on_ladder(pad_speed_y, object);
        return object;
    }
    if (marks != 0) {
        inc8(field_scratch_e5);
    }
    picture_by_speeds(pad_speed_x, pad_speed_y, object);
    return object;
}

/* A follower's picture by a step of the record. */
static u8 follower_picture(u8 step)
{
    u8 object;

    wr8(field_scratch_e5, 0);
    object = rd8(current_object);
    if (rd8(trail_ground_marks + step) & ON_LADDER) {
        picture_on_ladder(trail_speeds_y + step, object);
    } else {
        picture_by_speeds(trail_speeds_x + step, trail_speeds_y + step, object);
    }
    return object;
}

/*
 * @routine C0:9ED1 PartySecondPicture
 * WHAT IT DOES: Chooses the facing and picture of the second member, who has just walked a step of the
 * record.
 * HOW: As for the leader, with the speeds and ground marks of that step; ground that pushes is not marked.
 * WAITS: no.
 * Entry: x = the step's place in the record; the object handled is the member. Exit: the object's number.
 */
u8 PartySecondPicture(u8 x)
{
    return follower_picture(x);
}

/*
 * @routine C0:9F20 PartyThirdPicture
 * WHAT IT DOES: Chooses the facing and picture of the third member, who has just walked a step of the record.
 * HOW: The same code as for the second member, a copy.
 * WAITS: no.
 * Entry: x = the step's place in the record; the object handled is the member. Exit: the object's number.
 */
u8 PartyThirdPicture(u8 x)
{
    return follower_picture(x);
}

/* A recorded movement in whole pixels: the half pixel that moving ground can add is rounded away from 0. */
static u8 whole_pixels(u8 movement)
{
    if (movement & 0x08) {
        movement = (u8)((movement & 0x80) ? movement - 0x08 : movement + 0x08);
    }
    return movement;
}

/* The pad's speed with the movement taken off: what was walked against or beyond the ground's push. */
static u8 speed_beyond(u32 movement, u32 speed)
{
    u8 v = (u8)(-whole_pixels(rd8(movement)));

    return speed_number((u8)(v + rd8(speed)));
}

/*
 * @routine C0:9F6F PartyFollowerWaitPicture
 * WHAT IT DOES: Chooses the picture of a follower who does not move this frame, being near enough to the one
 * ahead.
 * HOW: Where the step of the record has no ground marks it stands. On ground that pushes, the difference
 * between the pad's speeds and the movement recorded chooses, so that a member who was carried stands and one
 * who walked against the push goes on walking. On a ladder the climbing picture is held, unless the pad's
 * speed down and the movement differ.
 * WAITS: no.
 * Entry: x = the step's place in the record, y = the object. Exit: nothing.
 */
void PartyFollowerWaitPicture(u8 x, u8 y)
{
    u8 marks, v;

    wr8(field_scratch_e5, 0);
    marks = rd8(trail_ground_marks + x);
    if (marks == 0) {
        PartyMoveNone(y);
        return;
    }
    if (!(marks & ON_LADDER)) {
        wr8(field_scratch_count, speed_beyond(trail_steps_x + x, trail_speeds_x + x) >> 3);
        v = speed_beyond(trail_steps_y + x, trail_speeds_y + x);
        v |= rd8(field_scratch_count);
        PartyMoveBySpeeds(v & 0x7E, y);
        return;
    }
    if (rd8(trail_speeds_y + x) != 0) {
        v = rd8(trail_steps_y + x);
        if (v != 0 && v != rd8(trail_speeds_y + x)) {
            return;
        }
    }
    hold_picture(y);
}

/* A follower walks one step of the record: its movement and its sprite priorities. A movement of 0 down is
   not stored when there is one across; the caller has cleared both. */
static void walk_recorded(u8 step, u8 object)
{
    bool down_is_zero = false;
    u8 v = rd8(trail_steps_x + step);

    if (v != 0) {
        wr8(object_step_x + object, v);
        down_is_zero = rd8(trail_steps_y + step) == 0;
    }
    if (!down_is_zero) {
        wr8(object_step_y + object, rd8(trail_steps_y + step));
    }
    wr8(object_upper_depth + object, rd8(trail_upper_depths + step));
    wr8(object_lower_depth + object, rd8(trail_lower_depths + step));
}

/* How many steps a follower is behind, and how many it may be. */
static u8 steps_behind(u32 ahead, u32 behind)
{
    u8 v = rd8(ahead);

    return (u8)(v - rd8(behind)) & RING;
}

static bool leader_moves(void)
{
    u8 v = rd8(leader_step_x);

    return (v | rd8(leader_step_y)) != 0;
}

/*
 * @routine C0:A26B PartySecondStep
 * WHAT IT DOES: The second member's frame: walks the leader's steps after it, at a distance.
 * HOW: The member waits while it is fewer than 24 recorded steps behind, or 16 once the leader stands, so it
 * closes up then. Else it takes the next step of the ring.
 * WAITS: no.
 * Entry: the object handled is the second member. Exit: its number.
 */
u8 PartySecondStep(void)
{
    u8 object = rd8(second_member_object);
    u8 gap, step;

    wr8(object_step_x + object, 0);
    wr8(object_step_y + object, 0);
    gap = leader_moves() ? GAP_WALKING : GAP_STANDING;
    if (steps_behind(trail_leader_place, trail_second_place) < gap) {
        PartyFollowerWaitPicture(rd8(trail_second_place), object);
        return object;
    }
    step = (u8)(rd8(trail_second_place) + 1) & RING;
    wr8(trail_second_place, step);
    object = rd8(second_member_object);
    walk_recorded(step, object);
    return PartySecondPicture(step);
}

/*
 * @routine C0:A2CE PartyThirdStep
 * WHAT IT DOES: The third member's frame: walks the same steps after the second member.
 * HOW: As for the second member, with the distance measured to the second. While waiting for a leader who
 * stands its movement is cleared a second time.
 * WAITS: no.
 * Entry: the object handled is the third member. Exit: its number.
 */
u8 PartyThirdStep(void)
{
    u8 object = rd8(third_member_object);
    u8 step;

    wr8(object_step_x + object, 0);
    wr8(object_step_y + object, 0);
    if (leader_moves()) {
        if (steps_behind(trail_second_place, trail_third_place) < GAP_WALKING) {
            PartyFollowerWaitPicture(rd8(trail_third_place), object);
            return object;
        }
    } else if (steps_behind(trail_second_place, trail_third_place) < GAP_STANDING) {
        object = rd8(third_member_object);
        wr8(object_step_x + object, 0);
        wr8(object_step_y + object, 0);
        PartyFollowerWaitPicture(rd8(trail_third_place), object);
        return object;
    }
    step = (u8)(rd8(trail_third_place) + 1) & RING;
    wr8(trail_third_place, step);
    object = rd8(third_member_object);
    walk_recorded(step, object);
    return PartyThirdPicture(step);
}
