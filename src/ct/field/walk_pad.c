/* Walking by the pad: what each way of the cross pad adds to the frame's step, for walking and for running.
   */
#include "ct.h"

enum {
    RUN_BUTTON = 0x02,
    WALK = 0x10,                /* 16ths of a pixel a frame: one pixel */
    WALK_BACK = 0xF0,
    RUN = 0x20,                 /* two pixels */
    RUN_BACK = 0xE0
};

/* Adds to the frame's step in one direction. */
static void add_step(u32 step, u8 speed)
{
    wr8(step, (u8)(rd8(step) + speed));
}

/* One way of the cross pad: the speed is kept for the picture of the walker and added to the step. */
static void walk_along(u32 pad_speed, u32 step, u8 speed)
{
    wr8(pad_speed, speed);
    add_step(step, speed);
}

/* Right and down together, or left and up: both speeds are the same number and are stored before either is
   added. */
static void walk_both_same(u8 speed)
{
    wr8(pad_speed_x, speed);
    wr8(pad_speed_y, speed);
    add_step(frame_step_x, speed);
    add_step(frame_step_y, speed);
}

/* The speed for this frame, by the run button. */
static u8 pace(u8 walk, u8 run)
{
    return (rd8(action_held) & RUN_BUTTON) ? run : walk;
}

/*
 * @routine C0:88EE MapWalkByPad
 * WHAT IT DOES: Turns the cross pad into the leader's walking.
 * HOW: The pad's four direction bits choose one of the routines below. Nothing happens while the view is
 * being brought to a whole tile.
 * WAITS: no.
 * Entry: the pad's buttons as held now. Exit: nothing; the speeds and the frame's step are set.
 */
void MapWalkByPad(void)
{
    if (rd8(view_align_step) == 0) {
        MapWalkByWay((u8)((rd8(action_held_low) & 0x0F) << 1));
    }
}

/*
 * @routine C0:8924 MapWalkNone
 * WHAT IT DOES: Nothing: no direction is held, or two that cannot be held together.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkNone(void)
{
}

/*
 * @routine C0:8925 MapWalkRight
 * WHAT IT DOES: The leader walks right, or runs with the run button held.
 * HOW: One or two pixels are added to the step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkRight(void)
{
    walk_along(pad_speed_x, frame_step_x, pace(WALK, RUN));
}

/*
 * @routine C0:8944 MapWalkLeft
 * WHAT IT DOES: The leader walks left, or runs with the run button held.
 * HOW: One or two pixels are taken from the step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkLeft(void)
{
    walk_along(pad_speed_x, frame_step_x, pace(WALK_BACK, RUN_BACK));
}

/*
 * @routine C0:8963 MapWalkUp
 * WHAT IT DOES: The leader walks up, or runs with the run button held.
 * HOW: One or two pixels are taken from the step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkUp(void)
{
    walk_along(pad_speed_y, frame_step_y, pace(WALK_BACK, RUN_BACK));
}

/*
 * @routine C0:8982 MapWalkDown
 * WHAT IT DOES: The leader walks down, or runs with the run button held.
 * HOW: One or two pixels are added to the step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkDown(void)
{
    walk_along(pad_speed_y, frame_step_y, pace(WALK, RUN));
}

/*
 * @routine C0:89A1 MapWalkDownRight
 * WHAT IT DOES: The leader walks down and right, or runs with the run button held.
 * HOW: The full speed counts in both directions, so a slanting way is faster than a straight one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkDownRight(void)
{
    walk_both_same(pace(WALK, RUN));
}

/*
 * @routine C0:89D2 MapWalkDownLeft
 * WHAT IT DOES: The leader walks down and left, or runs with the run button held.
 * HOW: The full speed counts in both directions.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkDownLeft(void)
{
    if (rd8(action_held) & RUN_BUTTON) {
        walk_along(pad_speed_x, frame_step_x, RUN_BACK);
        walk_along(pad_speed_y, frame_step_y, RUN);
    } else {
        walk_along(pad_speed_x, frame_step_x, WALK_BACK);
        walk_along(pad_speed_y, frame_step_y, WALK);
    }
}

/*
 * @routine C0:8A07 MapWalkUpRight
 * WHAT IT DOES: The leader walks up and right, or runs with the run button held.
 * HOW: The full speed counts in both directions.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkUpRight(void)
{
    if (rd8(action_held) & RUN_BUTTON) {
        walk_along(pad_speed_x, frame_step_x, RUN);
        walk_along(pad_speed_y, frame_step_y, RUN_BACK);
    } else {
        walk_along(pad_speed_x, frame_step_x, WALK);
        walk_along(pad_speed_y, frame_step_y, WALK_BACK);
    }
}

/*
 * @routine C0:8A3C MapWalkUpLeft
 * WHAT IT DOES: The leader walks up and left, or runs with the run button held.
 * HOW: The full speed counts in both directions.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWalkUpLeft(void)
{
    walk_both_same(pace(WALK_BACK, RUN_BACK));
}
