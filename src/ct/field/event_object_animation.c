/* Event commands that choose an object's animation, and the choice the game makes itself when an object
   walks. */
#include "ct.h"

/*
 * What an object is doing with its animation: following its movement, looping one that a command chose,
 * playing one a number of times, or standing in one fixed picture. An object that goes back to normal after
 * a play has either a looped animation to return to or $FF, which means that there was none.
 */
enum { ANIMATE_BY_MOVEMENT, ANIMATE_LOOP, ANIMATE_TIMES, ANIMATE_STILL };
enum { NO_LOOP = 0xFF };

/* How far a play has come: not begun, all done, else so many times to go, plus one. */
enum { PLAY_NOT_BEGUN, PLAY_DONE };

enum { POSE_STAND = 0, POSE_WALK = 1, POSE_RUN = 6 };

enum { RUNNING_SPEED = 0x20, FIRST_TYPE_NOT_PARTY = 4 };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* The script goes on there at once. */
static struct r_x16_c go_on(u16 at)
{
    return (struct r_x16_c){ at, true };
}

/* The object is done for this frame, and goes on there. */
static struct r_x16_c stop_at(u16 at)
{
    return (struct r_x16_c){ at, false };
}

/*
 * @routine C0:2E67 EventLoopAnimation
 * WHAT IT DOES: Event command $AA: the object goes on repeating an animation.
 * HOW: The number of the animation is in the command; the common part does the rest.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = the command's second byte, carry set: the script
 * goes on.
 */
struct r_x16_y8_c EventLoopAnimation(u16 y)
{
    u16 at = (u16)(y + 1);
    struct r_x16_c next = EventSetLoopedAnimation(operand(y, 1), at);

    return (struct r_x16_y8_c){ next.x, (u8)at, next.c };
}

/*
 * @routine C0:2E6D EventSetLoopedAnimation
 * WHAT IT DOES: Gives the object an animation to repeat.
 * HOW: Sets the number and goes on to the part that says how it is played.
 * WAITS: no.
 * Entry: a = the animation, y = the command's last byte. Exit: x = the next command, carry set.
 */
struct r_x16_c EventSetLoopedAnimation(u8 a, u16 y)
{
    u16 object = rd16(current_object);

    wr8(object_animation + object, a);
    return EventSetAnimationMode(ANIMATE_LOOP, object, y);
}

/*
 * @routine C0:2E74 EventSetAnimationMode
 * WHAT IT DOES: Says how the object is animated from now on, and starts the animation at its beginning.
 * HOW: Any play that was under way is forgotten, and picture and countdown start again.
 * WAITS: no.
 * Entry: a = the way of animating, x = the object, y = the command's last byte. Exit: x = the next command,
 * carry set.
 */
struct r_x16_c EventSetAnimationMode(u8 a, u16 x, u16 y)
{
    wr8(object_animation_kind + x, a);
    wr8(object_pose_ticks + x, 0);
    wr8(object_animation_turns + x, PLAY_NOT_BEGUN);
    wr8(object_animation_step + x, 0);
    return go_on((u16)(y + 1));
}

/*
 * @routine C0:2E87 EventLoopStanding
 * WHAT IT DOES: Event command $B3: the object goes on repeating its first animation, standing.
 * HOW: The same as the command with a number, with the number 0.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventLoopStanding(u16 y)
{
    return EventSetLoopedAnimation(POSE_STAND, y);
}

/*
 * @routine C0:2E8B EventLoopWalking
 * WHAT IT DOES: Event command $B4: the object goes on repeating its second animation, walking.
 * HOW: The same as the command with a number, with the number 1.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventLoopWalking(u16 y)
{
    return EventSetLoopedAnimation(POSE_WALK, y);
}

/*
 * @routine C0:2E8F EventResetAnimation
 * WHAT IT DOES: Event command $AE: the object stands, and its animation follows its movement again.
 * HOW: Animation 0, and the way of animating that is the normal one.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventResetAnimation(u16 y)
{
    u16 object = rd16(current_object);

    wr8(object_animation + object, POSE_STAND);
    return EventSetAnimationMode(ANIMATE_BY_MOVEMENT, object, y);
}

/* The play is over: back to the looped animation there was before, or to following the movement. */
static void end_play(u16 object)
{
    u8 mode;

    wr8(object_animation_turns + object, PLAY_NOT_BEGUN);
    wr8(object_pose_ticks + object, 0);
    wr8(object_animation_step + object, 0);
    if (rd8(object_animation + object) != NO_LOOP) {
        mode = ANIMATE_LOOP;
    } else {
        wr8(object_animation + object, POSE_STAND);
        mode = ANIMATE_BY_MOVEMENT;
    }
    wr8(object_animation_kind + object, mode);
}

/* An animation to be played from the beginning, over whatever the object did before. */
static void begin_play(u16 object, u8 animation)
{
    wr8(object_counted_animation + object, animation);
    wr8(object_animation_step + object, 0);
    wr8(object_pose_ticks + object, 0);
    if (rd8(object_animation_kind + object) == ANIMATE_BY_MOVEMENT) {
        wr8(object_animation + object, NO_LOOP);
    }
    wr8(object_animation_kind + object, ANIMATE_TIMES);
}

/*
 * @routine C0:2E9A EventPlayAnimation
 * WHAT IT DOES: Event command $AB: plays an animation once and waits until it is over.
 * HOW: The first time it sets the animation going, and the same command is read again each frame until the
 * animation's part of the game says that it is done; then the object goes back to what it did before.
 * If another animation than the command's is under way, the command's is started afresh.
 * WAITS: for the animation, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventPlayAnimation(u16 y)
{
    u16 object = rd16(current_object);
    u8 progress = rd8(object_animation_turns + object);
    u8 animation;

    if (progress == PLAY_DONE) {
        end_play(object);
        return go_on((u16)(y + 2));
    }
    animation = operand(y, 1);
    object = rd16(current_object);
    if (progress == PLAY_NOT_BEGUN || animation != rd8(object_counted_animation + object)) {
        begin_play(object, animation);
        wr8(object_animation_turns + object, PLAY_DONE + 1);
    }
    return stop_at(y);
}

/*
 * @routine C0:2F01 EventPlayAnimationTimes
 * WHAT IT DOES: Event command $B7: plays an animation a number of times and waits until it is over.
 * HOW: The same as the command that plays it once, but the number of times is the command's third byte.
 * WAITS: for the animation, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventPlayAnimationTimes(u16 y)
{
    u16 object = rd16(current_object);
    u8 progress = rd8(object_animation_turns + object);
    u8 animation, times;

    if (progress == PLAY_DONE) {
        end_play(object);
        return go_on((u16)(y + 3));
    }
    animation = operand(y, 1);
    object = rd16(current_object);
    if (progress == PLAY_NOT_BEGUN || animation != rd8(object_counted_animation + object)) {
        begin_play(object, animation);
        times = operand(y, 2);
        object = rd16(current_object);
        wr8(object_animation_turns + object, (u8)(times + PLAY_DONE));
    }
    return stop_at(y);
}

/*
 * @routine C0:2F71 EventShowStillPicture
 * WHAT IT DOES: Event command $AC: the object stands in one fixed picture.
 * HOW: Notes the picture's number and stops the animation.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventShowStillPicture(u16 y)
{
    u8 picture = operand(y, 1);
    u16 object = rd16(current_object);

    wr8(object_fixed_pose + object, picture);
    wr8(object_animation_step + object, 0);
    wr8(object_pose_ticks + object, 0);
    if (rd8(object_animation_kind + object) == ANIMATE_BY_MOVEMENT) {
        wr8(object_animation + object, NO_LOOP);
    }
    wr8(object_animation_kind + object, ANIMATE_STILL);
    return stop_at((u16)(y + 2));
}

/* The animation to go with a movement, started at its beginning unless the object is already in it. */
static void take_pose(u16 object, u8 pose)
{
    if (rd8(object_animation + object) != pose) {
        wr8(object_animation + object, pose);
        wr8(object_animation_step + object, 0);
        wr8(object_pose_ticks + object, 0);
    }
}

/* How fast a signed speed is, whichever way it goes. */
static u8 size_of(u8 speed)
{
    return (speed & 0x80) ? (u8)(0 - speed) : speed;
}

/*
 * @routine C0:5614 ObjectAnimateWalk
 * WHAT IT DOES: Picks the animation that goes with an object's movement: standing, walking or running.
 * HOW: The two speeds are added up; from $20 on the party's members, and everyone of a type under 4, run,
 * and all others walk. An object that a command has given an animation is left alone, except that one in a
 * fixed picture goes back to its looped animation, or to following its movement if it has none. The
 * original reads the object's number and its scratch byte through the direct page, which is the field's in
 * every call that is known.
 * WAITS: no.
 * Entry: the object at work and its speeds. Exit: nothing.
 */
void ObjectAnimateWalk(void)
{
    u16 object = rd16(current_object);
    u8 mode = rd8(object_animation_kind + object);
    u8 speed;

    if (mode == ANIMATE_STILL) {
        if (rd8(object_animation + object) != NO_LOOP) {
            wr8(object_animation_kind + object, ANIMATE_LOOP);
            return;
        }
        wr8(object_animation_kind + object, ANIMATE_BY_MOVEMENT);
    } else if (mode != ANIMATE_BY_MOVEMENT) {
        return;
    }
    wr8(field_scratch_word, size_of(rd8(object_step_x + object)));
    speed = size_of(rd8(object_step_y + object));
    speed = (u8)(speed + rd8(field_scratch_word));
    if (speed == 0) {
        take_pose(object, POSE_STAND);
    } else if (speed >= RUNNING_SPEED && rd8(object_type + object) < FIRST_TYPE_NOT_PARTY) {
        take_pose(object, POSE_RUN);
    } else {
        take_pose(object, POSE_WALK);
    }
}

/*
 * @routine C0:568B ObjectAnimateStand
 * WHAT IT DOES: Lets an object that has arrived stand still.
 * HOW: Only if its animation follows its movement; one that a command chose stays.
 * WAITS: no.
 * Entry: the object at work. Exit: nothing.
 */
void ObjectAnimateStand(void)
{
    u16 object = rd16(current_object);

    if (rd8(object_animation_kind + object) == ANIMATE_BY_MOVEMENT) {
        take_pose(object, POSE_STAND);
    }
}
