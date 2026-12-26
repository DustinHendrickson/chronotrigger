/*
 * Battle animation scripts: the commands that make a figure walk on in the direction it is
 * heading: until something is in the way, a number of steps, or whichever comes first.
 */
#include "ct.h"

/*
 * A command only starts a walk: it notes where the figure stands and its heading, and the
 * battle's frame work moves it from then on and reports back when it has stopped. So the
 * script stays on the command, which looks each frame how far things are.
 *
 * Script 0 to 3 move one fighter of the action, script 4 all the targets together, and
 * scripts 8 to 15 the effect sprites 0 to 7. The numbers of fighters: 0 to 2 the party,
 * 3 to 10 the enemies.
 *
 * `high` is what the accumulator's upper half holds. The bytes read into the lower half
 * leave it alone, and it is part of every index and of the length the script is moved on by.
 */
enum {
    SCRIPT_TARGETS = 4, SCRIPT_SPRITES = 8,
    MOTION_WALK = 2,
    NO_END = 0xFF,              /* a walk of as many steps as it can be */
    LOOK_AHEAD = 16,            /* how far in front the ground is looked at, in dots */
    QUARTER_TURN = 0x40,
    MAP_BLOCKED = 0xC0
};

/* The command's operand. */
static u8 operand(u16 y, u16 n)
{
    return rd8(rd24(anim_script_pointer) + (u16)(y + n));
}

/* Notes a fighter's place and heading, and turns it to face that way. Leaves `high` 0. */
static void start_walk(u16 who, u16 high)
{
    u8 heading = rd8(fighter_heading + who);

    wr8(fighter_walk_heading + who, heading);
    wr8(fighter_facing + who, rd8(facing_of_angle + (high | heading)));
    wr8(fighter_from_x + who, rd8(fighter_x + who));
    wr8(fighter_from_y + who, rd8(fighter_y + who));
    wr8(fighter_step_countdown + who, 1);
    wr8(fighter_motion + who, MOTION_WALK);
    wr8(fighter_walked + who, 0);
    wr8(fighter_motion_over + who, 0);
}

/* The same for an effect sprite, as far as its walks have it in common. */
static void start_sprite_walk(u16 sprite, u16 high)
{
    u8 heading = rd8(sprite_heading + sprite);

    wr8(sprite_walk_heading + sprite, heading);
    wr8(sprite_facing + sprite, rd8(facing_of_angle + (high | heading)));
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, MOTION_WALK);
    wr8(sprite_walked + sprite, 0);
    wr8(sprite_motion_over + sprite, 0);
}

/* Notes where an effect sprite sets out from. */
static void note_sprite_place(u16 sprite)
{
    u16 pair = (u8)(sprite << 1);

    wr8(sprite_from_x + sprite, rd8(sprite_x + pair));
    wr8(sprite_from_y + sprite, rd8(sprite_y + pair));
}

/* What the map says of the square a point lies in, the steps ahead having been worked out
   to 82 (down) and 83 (across). */
static bool square_blocked(u32 across, u32 down, u16 high)
{
    u8 row = rd8(down);
    u8 column;

    row = (u8)(row + rd8(gfx_work_2)) & 0xF0;
    wr8(gfx_work_2, row);
    column = rd8(across);
    column = (u8)(column + rd8(gfx_work_2 + 1));
    column = BattleGfxOver16(column).a;
    column |= rd8(gfx_work_2);
    return (rd8(ground_map + (high | column)) & MAP_BLOCKED) != 0;
}

/* Is the ground a step in front of a fighter blocked? */
static bool way_blocked(u16 who, u16 *high)
{
    struct r_a16_x16 part;
    u8 heading;

    wr8(byte_factor_2, LOOK_AHEAD);
    heading = rd8(fighter_walk_heading + who);
    part = BattleGfxSineTimes(*high | heading);
    wr8(gfx_work_2, LO(part.a));
    heading = rd8(fighter_walk_heading + who);
    part = BattleGfxSineTimes(W(HI(part.a), heading + QUARTER_TURN));
    wr8(gfx_work_2 + 1, LO(part.a));
    *high = part.a & 0xFF00;
    return square_blocked(fighter_x + who, fighter_y + who, *high);
}

/* And in front of the effect sprite of this script? `y` is its number as read earlier. */
static bool sprite_way_blocked(u16 sprite, u16 y, u16 *high)
{
    struct r_a16_x16 part;
    u16 pair;
    u8 heading;

    wr8(byte_factor_2, LOOK_AHEAD);
    heading = rd8(sprite_walk_heading + sprite);
    part = BattleGfxSineTimes(*high | heading);
    wr8(gfx_work_2, LO(part.a));
    sprite = rd16(script_sprite);
    heading = rd8(sprite_walk_heading + sprite);
    part = BattleGfxSineTimes(W(HI(part.a), heading + QUARTER_TURN));
    wr8(gfx_work_2 + 1, LO(part.a));
    *high = part.a & 0xFF00;
    pair = *high | (u8)(y << 1);
    return square_blocked(sprite_x + pair, sprite_y + pair, *high);
}

/*
 * @routine C1:6751 BattleGfxScriptWalkOn
 * WHAT IT DOES: Animation command: the figure walks on the way it is heading until the ground
 * in front of it is blocked or it is stopped, and the script waits for that.
 * HOW: The first time the walk is started, with no end to its steps. Then, each frame, the
 * map square 16 dots ahead is looked up (one byte a square of 16 by 16 dots, its two top bits
 * for a wall and for somebody standing there). While the way is free the script stays where
 * it is. For the targets together the second loop goes on where the first one stopped, at the
 * end of the list, so nobody is counted as walking: the script goes on at once and the
 * targets, never marked as moving, stay where they are. That is how the original does it.
 * WAITS: no; the script itself stays on the command until the walk is over.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkOn(u16 a)
{
    u16 high = a & 0xFF00;
    u8 slot = rd8(anim_script_slot);
    bool walking;

    if (slot >= SCRIPT_SPRITES) {
        u16 sprite = rd16(script_sprite);
        u16 now;

        if (rd8(sprite_moving + sprite) == 0) {
            start_sprite_walk(sprite, high);
            wr8(sprite_steps_left + sprite, NO_END);
            note_sprite_place(sprite);
            high = 0;
        }
        now = rd16(script_sprite);
        if (rd8(sprite_motion_over + now) != 0) {
            wr8(sprite_moving + now, 0);
            walking = false;
        } else {
            walking = !sprite_way_blocked(now, sprite, &high);
            now = rd16(script_sprite);
            wr8(sprite_moving + now, walking);
        }
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        if (rd8(fighter_moving + who) == 0) {
            start_walk(who, high);
            wr8(fighter_steps_left + who, NO_END);
            high = 0;
        }
        walking = rd8(fighter_motion_over + who) == 0 && !way_blocked(who, &high);
        if (!walking) {
            high = 0;
        }
        wr8(fighter_moving + who, walking);
    } else {
        u8 who;

        high = 0;
        wr16(gfx_work_1, 0);
        for (;;) {
            who = rd8(action_targets + rd16(gfx_work_1));
            if (who >= 0x80 || rd8(fighter_moving + who) != 0) {
                break;
            }
            start_walk(who, 0);
            wr8(fighter_steps_left + who, NO_END);
            inc8(gfx_work_1);
        }
        wr8(gfx_work_3, 0);
        for (;;) {
            u16 target;

            who = rd8(action_targets + rd16(gfx_work_1));
            if (who >= 0x80) {
                break;
            }
            target = high | who;
            if (rd8(fighter_motion_over + target) != 0 || way_blocked(target, &high)) {
                high = 0;
                wr8(fighter_moving + target, 0);
            } else {
                wr8(fighter_moving + target, 1);
                inc8(gfx_work_3);
            }
            inc8(gfx_work_1);
        }
        walking = rd8(gfx_work_3) != 0;
    }
    return BattleGfxScriptAdvance(high | (walking ? 0 : 1));
}

/*
 * @routine C1:69C3 BattleGfxScriptWalkSteps
 * WHAT IT DOES: Animation command: the figure walks the number of steps in the operand the way
 * it is heading, and the script waits until it is there or has been stopped.
 * HOW: The first time the walk is started with its number of steps; after that the frame work
 * tells when it is over. For the targets together the script waits until the last has stopped;
 * those who have are no longer marked as moving.
 * WAITS: no; the script itself stays on the command until the walk is over.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkSteps(u16 a, u16 y)
{
    u16 high = a & 0xFF00;
    bool walking = true;
    u8 slot;

    wr8(script_walk_steps, operand(y, 1));
    slot = rd8(anim_script_slot);
    if (slot >= SCRIPT_SPRITES) {
        u16 sprite = rd16(script_sprite);

        if (rd8(sprite_moving + sprite) == 0) {
            wr8(sprite_steps_left + sprite, rd8(script_walk_steps));
            start_sprite_walk(sprite, high);
            note_sprite_place(sprite);
            high = 0;
            wr8(sprite_moving + sprite, 1);
        } else if (rd8(sprite_motion_over + sprite) != 0) {
            wr8(sprite_moving + sprite, 0);
            walking = false;
        }
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        if (rd8(fighter_moving + who) == 0) {
            wr8(fighter_steps_left + who, rd8(script_walk_steps));
            start_walk(who, high);
            high = 0;
            wr8(fighter_moving + who, 1);
        } else if (rd8(fighter_motion_over + who) != 0) {
            wr8(fighter_moving + who, 0);
            walking = false;
        }
    } else {
        bool under_way = false;
        u8 who;

        high = 0;
        wr16(gfx_work_1, 0);
        for (;;) {
            who = rd8(action_targets + rd16(gfx_work_1));
            if (who >= 0x80) {
                break;
            }
            if (rd8(fighter_moving + who) != 0) {
                under_way = true;
                break;
            }
            wr8(fighter_steps_left + who, rd8(script_walk_steps));
            start_walk(who, 0);
            wr8(fighter_moving + who, 1);
            inc8(gfx_work_1);
        }
        if (under_way) {
            u16 i;

            wr16(gfx_work_3, 0);
            for (i = 0; (who = rd8(action_targets + i)) < 0x80; i++) {
                if (rd8(fighter_motion_over + who) != 0) {
                    wr8(fighter_moving + who, 0);
                } else {
                    inc8(gfx_work_3);
                }
            }
            walking = rd8(gfx_work_3) != 0;
        }
    }
    return BattleGfxScriptAdvance(high | (walking ? 0 : 2));
}

/*
 * @routine C1:6AF0 BattleGfxScriptWalkStepsFree
 * WHAT IT DOES: Animation command: the figure walks the number of steps in the operand the way
 * it is heading, but stops as soon as the ground in front of it is blocked or it would run
 * into another figure. This part does one fighter; the targets together and the effect
 * sprites are handed on.
 * HOW: As the plain walk, and then each frame the map square ahead is looked up and the
 * figure's place compared with everybody else's. The steps are counted down here as well as in
 * the frame work.
 * WAITS: no; the script itself stays on the command until the walk is over.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkStepsFree(u16 a, u16 y)
{
    u16 high = a & 0xFF00;
    u8 slot;

    wr8(script_walk_steps, operand(y, 1));
    slot = rd8(anim_script_slot);
    if (slot >= SCRIPT_SPRITES) {
        return BattleGfxScriptWalkFreeSprite(high | slot);
    }
    if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        if (rd8(fighter_moving + who) == 0) {
            wr8(fighter_steps_left + who, rd8(script_walk_steps));
            start_walk(who, high);
            high = 0;
            wr8(fighter_moving + who, 1);
        }
        if (rd8(fighter_motion_over + who) == 0 && !way_blocked(who, &high)) {
            u16 met;

            wr16(gfx_work_1, who);
            met = BattleGfxFighterMeets(who);
            wr8(gfx_work_1, LO(met));
            if (rd8(gfx_work_1) < 0x80 && dec8(fighter_steps_left + who) != 0) {
                return BattleGfxScriptWalkFreeStay(met);
            }
        }
        wr8(fighter_moving + who, 0);
        return BattleGfxScriptWalkFreeOver(0);
    }
    wr16(gfx_work_1, 0);
    for (;;) {
        u8 who = rd8(action_targets + rd16(gfx_work_1));

        if (who >= 0x80 || rd8(fighter_moving + who) != 0) {
            break;
        }
        wr8(fighter_steps_left + who, rd8(script_walk_steps));
        start_walk(who, 0);
        wr8(fighter_moving + who, 1);
        inc8(gfx_work_1);
    }
    wr8(gfx_work_3, 0);
    return BattleGfxScriptWalkFreeTarget(0);
}

/*
 * @routine C1:6BE9 BattleGfxScriptWalkFreeTarget
 * WHAT IT DOES: The free walk of the targets together: looks whether the next one of the list
 * has to stop.
 * HOW: A target that has stopped, is blocked, has met somebody or has done its steps is marked
 * as not moving and the next is looked at; the first that can still walk ends the round. The
 * place in the list is written over by the look for others in the way, so after a target
 * whose ground was free the list goes on at a wrong place. That is the original's slip.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkFreeTarget(u16 a)
{
    u16 high = a & 0xFF00;
    u8 listed = rd8(action_targets + rd16(gfx_work_1));
    u16 who;

    if (listed >= 0x80) {
        return BattleGfxScriptWalkFreeDone(high | listed);
    }
    who = high | listed;
    if (rd8(fighter_motion_over + who) == 0 && !way_blocked(who, &high)) {
        u16 met;

        wr16(gfx_work_1, who);
        met = BattleGfxFighterMeets(who);
        wr8(gfx_work_1, LO(met));
        if (rd8(gfx_work_1) < 0x80 && dec8(fighter_steps_left + who) != 0) {
            return BattleGfxScriptWalkFreeDone(met);
        }
    }
    wr8(fighter_moving + who, 0);
    return BattleGfxScriptWalkFreeNext(0);
}

/*
 * @routine C1:6C44 BattleGfxScriptWalkFreeCount
 * WHAT IT DOES: Counts one more target as still walking and goes on to the next one. Nothing
 * reaches it, which is why the count stays 0 and the script never waits for the targets.
 * HOW: Adds 1 to the count and runs on into the step to the next target.
 * WAITS: no.
 * Entry: a, handed on. Exit: nothing.
 */
void BattleGfxScriptWalkFreeCount(u16 a)
{
    inc8(gfx_work_3);
    BattleGfxScriptWalkFreeNext(a);
}

/*
 * @routine C1:6C46 BattleGfxScriptWalkFreeNext
 * WHAT IT DOES: The free walk of the targets together: on to the next one of the list.
 * HOW: Moves the place in the list on and looks at that target.
 * WAITS: no.
 * Entry: a, handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkFreeNext(u16 a)
{
    inc8(gfx_work_1);
    return BattleGfxScriptWalkFreeTarget(a);
}

/*
 * @routine C1:6C4A BattleGfxScriptWalkFreeDone
 * WHAT IT DOES: The free walk of the targets together: decides whether the script goes on.
 * HOW: It stays on the command while the count of walking targets is not 0; the count is
 * always 0, so it goes on.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkFreeDone(u16 a)
{
    if (rd8(gfx_work_3) != 0) {
        return BattleGfxScriptWalkFreeStay(a);
    }
    return BattleGfxScriptWalkFreeOver(a);
}

/*
 * @routine C1:6C54 BattleGfxScriptWalkFreeSprite
 * WHAT IT DOES: The free walk of an effect sprite: so many steps the way it is heading, or
 * until the ground in front of it is blocked.
 * HOW: Started the first time; then each frame the map square ahead is looked up and the steps
 * are counted down. Others in the way do not matter to it.
 * WAITS: no; the script itself stays on the command until the walk is over.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkFreeSprite(u16 a)
{
    u16 high = a & 0xFF00;
    u16 sprite = rd16(script_sprite);
    u16 now;

    if (rd8(sprite_moving + sprite) == 0) {
        wr8(sprite_steps_left + sprite, rd8(script_walk_steps));
        start_sprite_walk(sprite, high);
        note_sprite_place(sprite);
        high = 0;
        wr8(sprite_moving + sprite, 1);
    }
    now = rd16(script_sprite);
    if (rd8(sprite_motion_over + now) == 0 && !sprite_way_blocked(now, sprite, &high)) {
        now = rd16(script_sprite);
        if (dec8(sprite_steps_left + now) != 0) {
            return BattleGfxScriptWalkFreeStay(high);
        }
    }
    now = rd16(script_sprite);
    wr8(sprite_moving + now, 0);
    return BattleGfxScriptWalkFreeOver(high);
}

/*
 * @routine C1:6CE9 BattleGfxScriptWalkFreeStay
 * WHAT IT DOES: The free walk is still going on: the script stays on the command.
 * HOW: Moves the script on by 0.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkFreeStay(u16 a)
{
    return BattleGfxScriptAdvance(a & 0xFF00);
}

/*
 * @routine C1:6CEE BattleGfxScriptWalkFreeOver
 * WHAT IT DOES: The free walk is over: the script goes on after the command.
 * HOW: Moves the script on by the command's 2 bytes.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptWalkFreeOver(u16 a)
{
    return BattleGfxScriptAdvance((a & 0xFF00) | 2);
}

/*
 * @routine C1:7C2B BattleGfxFighterMeets
 * WHAT IT DOES: Looks whether a fighter stands so close to another that they touch.
 * HOW: Its place is given to the routines that put a box round it and compare that with
 * everybody else's.
 * WAITS: no.
 * Entry: the fighter, also in the script's scratch word. Exit: 0 nobody, $80 one of the party,
 * $81 an enemy; the high byte is 0.
 */
u16 BattleGfxFighterMeets(u16 who)
{
    u8 down;

    wr8(box_middle_x + who, rd8(fighter_x + who));
    down = rd8(fighter_y + who);
    wr8(box_middle_y + who, down);
    BattleGfxFindBox(down, who);
    return BattleGfxTouchesFighter().a;
}
