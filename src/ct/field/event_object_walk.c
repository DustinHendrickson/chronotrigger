/* Event commands that let an object walk to a tile or to another object. Each is read again every frame
   and takes one step at a time, so an object can walk after a goal that moves itself. */
#include "ct.h"

enum {
    OUT_OF_PLAY = 0x80,
    EXACTLY_TO_TILE = 0x01,     /* on the goal's tile, go on to the right place in it */
    EXACTLY_TO_OBJECT = 0x02,
    SIDESTEP = 0x30,            /* added to the direction when somebody stands in the way */
    ONE_PIXEL_ON = 0x10,        /* speeds, in 16ths of a pixel */
    ONE_PIXEL_BACK = 0xF0
};

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* The value of one of the script's own variables, whose number is a byte of the command. */
static u8 variable_named(u16 command, u8 n)
{
    u16 number = operand(command, n);

    return rd8(event_script_variables + (u16)(number * 2));
}

/* The command is read again in the next frame. */
static struct r_x16_y8_c wait_here(u16 command)
{
    return (struct r_x16_y8_c){ command, (u8)command, false };
}

/* The walk is over and the script goes on. */
static struct r_x16_y8_c arrived(u16 command, u8 length)
{
    return (struct r_x16_y8_c){ (u16)(command + length), (u8)command, true };
}

/* While a step is under way there is nothing to do. */
static bool in_step(void)
{
    return rd8(object_steps_left + rd16(current_object)) != 0;
}

/*
 * @routine C0:305D ObjectStepToMiddle
 * WHAT IT DOES: Brings an object that has reached its goal's tile to the middle of the tile's lower edge.
 * HOW: Compares the place within the tile with $80 across and $F0 down, in steps of one pixel, and sets
 * the speeds for one frame. The place down can never be greater, so the branch for the way up is never
 * taken.
 * WAITS: no.
 * Entry: nothing. Exit: x = the object at work; carry set if it still had to move.
 */
struct r_x16_c ObjectStepToMiddle(void)
{
    u16 object = rd16(current_object);
    u8 across, down;
    bool moves;

    wr8(object_step_x + object, 0);
    wr8(object_step_y + object, 0);
    across = rd8(object_map_x + object) & 0xF0;
    moves = across != 0x80;
    if (moves) {
        wr8(object_step_x + object, across > 0x80 ? ONE_PIXEL_BACK : ONE_PIXEL_ON);
    }
    down = rd8(object_map_y + object) & 0xF0;
    if (down != 0xF0) {
        wr8(object_step_y + object, down > 0xF0 ? ONE_PIXEL_BACK : ONE_PIXEL_ON);
        moves = true;
    }
    if (moves) {
        wr8(object_steps_left + object, 1);
    }
    return (struct r_x16_c){ object, moves };
}

/* One direction of the next routine: is the object at work short of the goal, past it, or there? */
static u8 speed_to_goal(u32 position)
{
    u16 own, goal;

    wr16(field_scratch_word, rd16(position + rd16(current_object)) & 0xFFF0);
    goal = rd16(position + rd16(other_object)) & 0xFFF0;
    own = rd16(field_scratch_word);
    if (goal == own) {
        return 0;
    }
    return goal > own ? ONE_PIXEL_ON : ONE_PIXEL_BACK;
}

/*
 * @routine C0:30B3 ObjectStepOntoObject
 * WHAT IT DOES: Brings an object that is beside its goal, another object, to exactly the same place.
 * HOW: Compares the two places pixel by pixel in both directions and sets the speeds for one frame of
 * movement.
 * WAITS: no.
 * Entry: the other object in work RAM. Exit: true if the object still had to move.
 */
bool ObjectStepOntoObject(void)
{
    u16 object = rd16(current_object);
    u8 across, down;

    wr8(object_step_x + object, 0);
    wr8(object_step_y + object, 0);
    across = speed_to_goal(object_map_x);
    if (across != 0) {
        wr8(object_step_x + rd16(current_object), across);
    }
    down = speed_to_goal(object_map_y);
    if (across == 0 && down == 0) {
        return false;
    }
    object = rd16(current_object);
    if (down != 0) {
        wr8(object_step_y + object, down);
    }
    wr8(object_steps_left + object, 1);
    wr8(object_walk_state + object, 1);
    return true;
}

/* The side to face for a direction. a16 keeps its high byte. Hands back both. */
static u16 face_direction(u16 direction)
{
    u8 side = rd8(facing_of_angle + direction);

    wr8(object_facing + rd16(current_object), side);
    return W(HI(direction), side);
}

/*
 * Chooses the direction to the goal, and one a little beside it if another object stands in the way. The
 * object turns to it if it is to face where it goes. Hands back the command, which the look for others may
 * have kept in work RAM.
 */
static u16 choose_direction(u16 command, bool turns)
{
    struct r_a16_y16_c blocked;
    u16 a = 0;                  /* nothing depends on it unless the object turns */
    u8 direction;

    ObjectDirectionTo();
    if (turns) {
        a = face_direction(rd16(direction_or_pose_wanted));
    }
    blocked = ObjectFindBlocker(a, command);
    if (blocked.c) {
        direction = (u8)(rd8(direction_or_pose_wanted) + SIDESTEP);
        wr8(direction_or_pose_wanted, direction);
        if (turns) {
            (void)face_direction(W(HI(blocked.a), direction));
        }
    }
    return blocked.y;
}

/* Sets the frames of the step, and has the first one made. */
static struct r_x16_y8_c begin_step(u16 command, u16 object, bool turns)
{
    u8 last_y;

    wr16(script_position_kept, command);
    last_y = ObjectStepOnGround((u8)object, (u8)command);
    if (turns) {
        ObjectAnimateWalk();
    }
    return (struct r_x16_y8_c){ rd16(script_position_kept), last_y, false };
}

/* A step that lasts until the object's script has its next turn. */
static struct r_x16_y8_c step_until_turn(u16 command, bool turns)
{
    u16 object;
    u8 frames;

    command = choose_direction(command, turns);
    object = rd16(current_object);
    frames = rd8(object_script_delay + object);
    wr8(object_steps_left + object, frames);
    wr8(object_walk_state + object, frames);
    return begin_step(command, object, turns);
}

/* One step that lasts as many frames as a byte of the command says; the command ends with it. */
static struct r_x16_y8_c step_for_frames(u16 command, u8 n)
{
    u16 object;
    u8 frames;

    command = choose_direction(command, true);
    frames = operand(command, n);
    object = rd16(current_object);
    wr8(object_steps_left + object, frames);
    wr8(object_walk_state + object, frames);
    inc8(object_command_under_way + object);
    return begin_step(command, object, true);
}

/* Is the object on the goal's tile? Its own tile is kept for the choice of the direction. */
static bool on_goal_tile(u16 object)
{
    u8 row, column;

    wr8(way_from_column, rd8(object_map_column + object));
    row = rd8(object_map_row + object);
    wr8(way_from_row, row);
    if (row != rd8(way_to_row)) {
        return false;
    }
    column = rd8(way_from_column);
    return column == rd8(way_to_column);
}

/* On the goal's tile: does it still have to get to the middle of it? */
static bool still_centring(u16 object)
{
    return (rd8(object_arrival_switches + object) & EXACTLY_TO_TILE) && ObjectStepToMiddle().c;
}

/* The rest of the walks to a tile, whose goal is known. turns: the object faces where it goes, and is
   animated. */
static struct r_x16_y8_c walk_to_tile(u16 command, bool turns)
{
    u16 object = rd16(current_object);

    if (!on_goal_tile(object)) {
        return step_until_turn(command, turns);
    }
    if (still_centring(object)) {
        if (turns) {
            ObjectAnimateWalk();
        }
        return wait_here(command);
    }
    if (turns) {
        ObjectAnimateStand();
    }
    return arrived(command, 3);
}

/*
 * @routine C0:4F61 EventWalkToTile
 * WHAT IT DOES: Event command $96: the object walks to a tile, facing where it goes.
 * HOW: Between steps the direction to the tile is worked out anew, and turned a little if another object
 * stands in the way. On the tile the object may still go to its middle, if its switch for that is set,
 * and then stands.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventWalkToTile(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    wr8(way_to_column, operand(y, 1));
    wr8(way_to_row, operand(y, 2));
    return walk_to_tile(y, true);
}

/*
 * @routine C0:4FEA EventStepToTile
 * WHAT IT DOES: Event command $9A: the object walks towards a tile for a number of frames, or until it is
 * there.
 * HOW: Like $96, but the command's last byte is the length of the only step.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventStepToTile(u16 y)
{
    u16 object = rd16(current_object);

    if (rd8(object_command_under_way + object) != 0) {
        if (rd8(object_steps_left + object) != 0) {
            return wait_here(y);
        }
    } else {
        wr8(way_to_column, operand(y, 1));
        wr8(way_to_row, operand(y, 2));
        object = rd16(current_object);
        if (!on_goal_tile(object)) {
            return step_for_frames(y, 3);
        }
        if (still_centring(object)) {
            ObjectAnimateWalk();
            return wait_here(y);
        }
    }
    wr8(object_command_under_way + object, 0);
    ObjectAnimateStand();
    return arrived(y, 4);
}

/*
 * @routine C0:5084 EventWalkToTileByVariables
 * WHAT IT DOES: Event command $97: the object walks to the tile that two of the script's variables name,
 * facing where it goes.
 * HOW: The command's bytes are the variables' numbers; the rest is as for $96.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventWalkToTileByVariables(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    wr8(way_to_column, variable_named(y, 1));
    wr8(way_to_row, variable_named(y, 2));
    return walk_to_tile(y, true);
}

/*
 * @routine C0:5129 EventSlideToTile
 * WHAT IT DOES: Event command $A0: the object moves to a tile without turning or walking.
 * HOW: Like $96, but side and animation stay as they are.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideToTile(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    wr8(way_to_column, operand(y, 1));
    wr8(way_to_row, operand(y, 2));
    return walk_to_tile(y, false);
}

/*
 * @routine C0:5191 EventSlideToTileByVariables
 * WHAT IT DOES: Event command $A1: the object moves to the tile that two of the script's variables name,
 * without turning or walking.
 * HOW: The command's bytes are the variables' numbers; the rest is as for $A0.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideToTileByVariables(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    wr8(way_to_column, variable_named(y, 1));
    wr8(way_to_row, variable_named(y, 2));
    return walk_to_tile(y, false);
}

/* No more than one tile away in one direction. */
static bool within_one(u8 own, u32 goal)
{
    return own == rd8(goal) || (u8)(own + 1) == rd8(goal) || (u8)(own - 1) == rd8(goal);
}

/*
 * The other object is the goal: keeps its tile and that of the object at work. True if the two are on the
 * same tile or next to each other, slantwise too.
 */
static bool beside_goal(u16 other)
{
    u16 object;
    u8 row;

    wr8(way_to_column, rd8(object_map_column + other));
    wr8(way_to_row, rd8(object_map_row + other));
    wr16(other_object, other);
    object = rd16(current_object);
    wr8(way_from_column, rd8(object_map_column + object));
    row = rd8(object_map_row + object);
    wr8(way_from_row, row);
    return within_one(row, way_to_row) && within_one(rd8(way_from_column), way_to_column);
}

/* Beside the goal: does it still have to get to the very same place? */
static bool still_closing_in(void)
{
    return (rd8(object_arrival_switches + rd16(current_object)) & EXACTLY_TO_OBJECT)
        && ObjectStepOntoObject();
}

/* The place of a member of the party in the command, twice counted, gives its object. */
static u8 member_named(u16 command)
{
    u8 place = operand(command, 1);

    return rd8(DP(leader_object, place));
}

/*
 * @routine C0:3546 EventFollowObject
 * WHAT IT DOES: Event command $B5: the object walks after another one for ever.
 * HOW: Does what $94 does and comes back to this command, arrived or not.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, y's low byte as the walk leaves it, carry clear.
 */
struct r_x16_y8_c EventFollowObject(u16 y)
{
    struct r_x16_y8_c r;

    wr16(field_scratch_place_2, y);
    r = EventWalkToObject(y);
    return (struct r_x16_y8_c){ rd16(field_scratch_place_2), r.y, false };
}

/*
 * @routine C0:354F EventFollowMember
 * WHAT IT DOES: Event command $B6: the object walks after a member of the party for ever.
 * HOW: Does what $95 does and comes back to this command, arrived or not. Unlike $B5 it hands on the
 * walk's carry, so that the command is read again in the same frame once the object has arrived.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, y's low byte and carry as the walk leaves them.
 */
struct r_x16_y8_c EventFollowMember(u16 y)
{
    struct r_x16_y8_c r;

    wr16(field_scratch_place_2, y);
    r = EventWalkToMember(y);
    return (struct r_x16_y8_c){ rd16(field_scratch_place_2), r.y, r.c };
}

/*
 * @routine C0:5215 EventWalkToObject
 * WHAT IT DOES: Event command $94: the object walks to another one, facing where it goes.
 * HOW: The command's byte is twice the other object's number; the common part does the rest.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventWalkToObject(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    return EventWalkAfter(operand(y, 1), y);
}

/*
 * @routine C0:5228 EventWalkAfter
 * WHAT IT DOES: The common part of the commands that walk to an object: takes the next step, or ends the
 * walk.
 * HOW: The walk ends beside the other object, or, if the switch for that is set, at the very same place.
 * It also ends if the other is out of play.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: x = the other object, y = the command. Exit: x = this command again, carry clear; or the next
 * one, carry set. y's low byte as the step leaves it.
 */
struct r_x16_y8_c EventWalkAfter(u16 x, u16 y)
{
    if (!(rd8(object_type + x) & OUT_OF_PLAY)) {
        if (!beside_goal(x)) {
            return step_until_turn(y, true);
        }
        if (still_closing_in()) {
            ObjectAnimateWalk();
            return wait_here(y);
        }
    }
    ObjectAnimateStand();
    return arrived(y, 2);
}

/*
 * @routine C0:52C0 EventSlideToObject
 * WHAT IT DOES: Event command $9E: the object moves to another one without turning or walking.
 * HOW: The command's byte is twice the other object's number; the common part does the rest.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideToObject(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    return EventSlideAfter(operand(y, 1), y);
}

/*
 * @routine C0:52D3 EventSlideAfter
 * WHAT IT DOES: The common part of the commands that move to an object without turning or walking.
 * HOW: Like the part for walking, but side and animation stay as they are.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: x = the other object, y = the command. Exit: x = this command again, carry clear; or the next
 * one, carry set. y's low byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideAfter(u16 x, u16 y)
{
    if (!(rd8(object_type + x) & OUT_OF_PLAY)) {
        if (!beside_goal(x)) {
            return step_until_turn(y, false);
        }
        if (still_closing_in()) {
            return wait_here(y);
        }
    }
    return arrived(y, 2);
}

/*
 * The step of the commands with a set length: true if one is under way or has just ended, and then the
 * result is what the command hands back.
 */
static bool step_was_begun(u16 command, struct r_x16_y8_c *result)
{
    u16 object = rd16(current_object);

    if (rd8(object_command_under_way + object) == 0) {
        return false;
    }
    if (rd8(object_steps_left + object) != 0) {
        *result = wait_here(command);
    } else {
        wr8(object_command_under_way + object, 0);
        *result = arrived(command, 3);
    }
    return true;
}

/*
 * @routine C0:534A EventStepToObject
 * WHAT IT DOES: Event command $98: the object walks towards another one for a number of frames, or until
 * it is there.
 * HOW: The command's bytes are twice the other object's number, and the length of the only step.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventStepToObject(u16 y)
{
    struct r_x16_y8_c result;

    if (step_was_begun(y, &result)) {
        return result;
    }
    return EventStepAfter(operand(y, 1), y);
}

/*
 * @routine C0:536B EventStepAfter
 * WHAT IT DOES: The common part of the two commands that walk towards an object for a number of frames.
 * HOW: Like the part for walking all the way, but the command's last byte is the length of the only step.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: x = the other object, y = the command. Exit: x = this command again, carry clear; or the next
 * one, carry set. y's low byte as the step leaves it.
 */
struct r_x16_y8_c EventStepAfter(u16 x, u16 y)
{
    if (!(rd8(object_type + x) & OUT_OF_PLAY)) {
        if (!beside_goal(x)) {
            return step_for_frames(y, 2);
        }
        if (still_closing_in()) {
            ObjectAnimateWalk();
            return wait_here(y);
        }
    }
    wr8(object_command_under_way + rd16(current_object), 0);
    ObjectAnimateStand();
    return arrived(y, 3);
}

/*
 * @routine C0:5410 EventWalkToMember
 * WHAT IT DOES: Event command $95: the object walks to a member of the party, facing where it goes.
 * HOW: The command's byte is twice the member's place in the party, which gives the object.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventWalkToMember(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    return EventWalkAfter(member_named(y), y);
}

/*
 * @routine C0:5429 EventKeepNearMember
 * WHAT IT DOES: Event command $8F: the object stays near a member of the party: it walks after it only
 * while it is itself near the edge of the screen or beyond it.
 * HOW: The object's tile is counted from the view's corner. In the two outermost columns and lines, or
 * outside, it takes a step; otherwise, or beside the member, it stands and the script goes on.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventKeepNearMember(u16 y)
{
    u8 member, at;

    if (in_step()) {
        return wait_here(y);
    }
    member = member_named(y);
    if (!(rd8(object_type + member) & OUT_OF_PLAY) && !beside_goal(member)) {
        wr8(field_scratch_count, rd8(view_left) >> 1);
        wr8(field_scratch_row, rd8(view_top) >> 1);
        at = rd8(way_from_column);
        at = (u8)(at - rd8(field_scratch_count));
        if (at <= 1 || at >= 14) {
            return EventStepAfterMember(y);
        }
        at = rd8(way_from_row);
        at = (u8)(at - rd8(field_scratch_row));
        if (at <= 1 || at >= 13) {
            return EventStepAfterMember(y);
        }
    }
    ObjectAnimateStand();
    return arrived(y, 2);
}

/*
 * @routine C0:54B0 EventKeepWalking
 * WHAT IT DOES: Animates the object for its walk and lets the command be read again in the next frame.
 * HOW: The end that the other walking commands have for an object that is still closing in, left over
 * here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing. Nothing is known to come here.
 */
void EventKeepWalking(void)
{
    ObjectAnimateWalk();
}

/*
 * @routine C0:54B6 EventStepAfterMember
 * WHAT IT DOES: Takes the next step towards a member of the party.
 * HOW: The step that all walks share, facing where it goes.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command; the two tiles are kept already. Exit: x = this command again, y's low byte as
 * the step leaves it, carry clear.
 */
struct r_x16_y8_c EventStepAfterMember(u16 y)
{
    return step_until_turn(y, true);
}

/*
 * @routine C0:54F5 EventSlideToMember
 * WHAT IT DOES: Event command $9F: the object moves to a member of the party without turning or walking.
 * HOW: The command's byte is twice the member's place in the party, which gives the object.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideToMember(u16 y)
{
    if (in_step()) {
        return wait_here(y);
    }
    return EventSlideAfter(member_named(y), y);
}

/*
 * @routine C0:550E EventStepToMember
 * WHAT IT DOES: Event command $99: the object walks towards a member of the party for a number of frames,
 * or until it is there.
 * HOW: The command's bytes are twice the member's place in the party, and the length of the only step.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventStepToMember(u16 y)
{
    struct r_x16_y8_c result;

    if (step_was_begun(y, &result)) {
        return result;
    }
    return EventStepAfter(member_named(y), y);
}
