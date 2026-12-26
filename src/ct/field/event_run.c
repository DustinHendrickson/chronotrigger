/* Running the objects' scripts: whose turn it is, how long each may run in a frame, and the two ways the
   game itself starts one of an object's functions. */
#include "ct.h"

enum {
    LEVEL_TALK = 1,             /* the function run when the player talks to an object */
    OWN_SCRIPT_GATHER = 0x16FF, /* the first of the game's own scripts */
    LEVEL_BYTES = 0x80,         /* one level's saved script positions, a word for each object */
    LEVELS_SAVED = 8,
    NOT_QUEUED = 0x80,
    LAST_LINE = 0xF0            /* below the picture: scripts may still run there */
};

/* One command of the script of the object at work. The table is indexed by twice the command's number. */
static struct r_x16_y8_c run_command(u8 command, u16 at)
{
    u16 index = (u16)(command * 2);

    return EventCommand(index, index, index, at, false);
}

/*
 * @routine C0:595C EventRunPlaceScript
 * WHAT IT DOES: Runs the script of the place itself, object 0, from its second function up to the first 0
 * command.
 * HOW: Object 0 becomes the one at work. Commands run one after the other in one go; those that ask to wait
 * are not heeded.
 * WAITS: no.
 * Entry: y goes on to the caller if the script is empty. Exit: x and y, the low bytes of the script
 * position after the last command and of the register the commands read it from.
 */
struct r_x8_y8 EventRunPlaceScript(u8 y)
{
    u16 at;
    u8 command;

    wr16(current_object, 0);
    at = rd16(script_place_function);
    while ((command = rd8(script_data + at)) != 0) {
        struct r_x16_y8_c next = run_command(command, at);
        at = next.x;
        y = next.y;
    }
    return (struct r_x8_y8){ LO(at), y };
}

/*
 * @routine C0:597D EventRestartObject
 * WHAT IT DOES: Runs an object's start-up script again and forgets whatever else its script was doing. The
 * field does it for the characters when the party has changed.
 * HOW: Runs the first of the object's functions in one go up to its 0 command. The position after it
 * becomes the object's own, the positions saved for the eight levels become 0, and the level is 7: nothing
 * running.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: nothing.
 */
void EventRestartObject(void)
{
    u16 at = rd16(script_data + rd8(current_object) * 16);
    u16 object;
    u8 command;

    while ((command = rd8(script_data + at)) != 0) {
        at = run_command(command, at).x;
    }
    object = rd16(current_object);
    wr16(object_script_position + object, (u16)(at + 1));
    for (u16 level = 0; level < LEVELS_SAVED; level++) {
        wr16(saved_script_positions + level * LEVEL_BYTES + object, 0);
    }
    wr8(object_script_level + object, 7);
}

/* Starts an object's count of frames to its next turn anew. */
static void restart_countdown(u8 object)
{
    wr8(DP(object_script_countdown, object), rd8(DP(object_script_delay, object)));
}

/* An empty queue gets its first object. */
static void queue_alone(u8 object)
{
    wr8(script_queue_first, object);
    wr8(script_queue_last, object);
    restart_countdown(object);
}

/*
 * @routine C0:59D9 EventQueueObjects
 * WHAT IT DOES: Decides each frame which objects' scripts are due for a turn and queues them.
 * HOW: Every object has a number of frames between its turns and a count that goes down; an object whose
 * top bit is set there has its script switched off. When the count is at 0 the object joins the queue, a
 * list linked by one byte for each object: the leading character goes in front, all others at the back, and
 * those already in it are left alone. The leading character is only looked for at the front: were he
 * further back, he would be linked in a second time. Objects taken out of play are passed over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventQueueObjects(void)
{
    u8 object = 0;

    wr8(object_loop_end, (u8)(rd8(script_object_count) * 2));
    do {
        u8 type, end;
        bool due = false;

        if (!(rd8(DP(object_script_delay, object)) & 0x80)) {
            due = rd8(DP(object_script_countdown, object)) == 0;
            if (!due) {
                due = dec8(DP(object_script_countdown, object)) == 0;
            }
        }
        if (due) {
            type = rd8(object_type + object);
            if (type == 0) {
                if (object != rd8(script_queue_first)) {
                    end = rd8(script_queue_first);
                    if (end & 0x80) {
                        queue_alone(object);
                    } else {
                        wr8(DP(object_script_next, object), end);
                        wr8(script_queue_first, object);
                        restart_countdown(object);
                    }
                }
            } else if (!(type & 0x80) && object != rd8(script_queue_last)
                && rd8(DP(object_script_next, object)) & 0x80) {
                end = rd8(script_queue_last);
                if (end & 0x80) {
                    queue_alone(object);
                } else {
                    wr8(DP(object_script_next, end), object);
                    wr8(script_queue_last, object);
                    restart_countdown(object);
                }
            }
        }
        object = (u8)(object + 2);
    } while (object != rd8(object_loop_end));
}

/*
 * @routine C0:5A46 EventRunQueue
 * WHAT IT DOES: Gives the queued objects their turns, as many as there is time for in this frame.
 * HOW: Before each turn the screen's current line is read; past the line allowed, and not yet below the
 * picture, the rest stay queued for the next frame. The object is taken off the front of the queue before
 * its script runs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventRunQueue(void)
{
    (void)rd8(STAT78);
    for (;;) {
        u16 line;
        u8 object;

        (void)rd8(SLHV);
        line = rd8(OPVCT);
        line |= (u16)((rd8(OPVCT) & 0x01) << 8);
        if (line < LAST_LINE && line >= rd16(script_line_limit)) {
            return;
        }
        if (rd8(script_queue_first) & 0x80) {
            return;
        }
        object = rd8(script_queue_first);
        if (object != rd8(script_queue_last)) {
            wr8(script_queue_first, rd8(object_script_next + object));
            wr8(object_script_next + object, NOT_QUEUED);
        } else {
            wr8(object_script_next + object, NOT_QUEUED);
            wr8(script_queue_first, NOT_QUEUED);
            wr8(script_queue_last, NOT_QUEUED);
        }
        EventRunObject(object);
    }
}

/*
 * @routine C0:5A93 EventRunObject
 * WHAT IT DOES: One object's turn: runs its script until a command says that the object is done for now.
 * HOW: At most as many commands as the field allows (5 as it is set up). The position reached is kept
 * for the next turn.
 * WAITS: no.
 * Entry: x = the object, twice its number. Exit: nothing.
 */
void EventRunObject(u8 x)
{
    struct r_x16_y8_c next;
    u16 at;

    wr8(script_commands_left, rd8(script_commands_a_turn));
    at = rd16(object_script_position + x);
    wr8(current_object, x);
    do {
        next = run_command(rd8(script_data + at), at);
        at = next.x;
    } while (next.c && dec8(script_commands_left) != 0);
    wr16(object_script_position + rd16(current_object), at);
}

/* Keeps the script position of the object the player acts on, for when the function begun now ends. */
static void save_position(u8 object, u8 level)
{
    u16 slot, at;

    wr8(WRMPYA, level);
    wr8(WRMPYB, LEVEL_BYTES);
    slot = rd16(RDMPYL);
    slot = (u16)(slot + rd16(talk_object));
    wr16(field_scratch_word, slot);
    at = rd16(object_script_position + object);
    wr16(saved_script_positions + rd16(field_scratch_word), at);
}

/* The function runs at a level of its own, from now on, and any movement under way is dropped. */
static void enter_level(u8 object, u8 level)
{
    wr8(object_script_level + object, level);
    wr8(object_command_under_way + object, 0);
    wr8(object_steps_left + object, 0);
    wr8(object_script_countdown + object, 0);
}

/*
 * @routine C0:5AC5 EventTalkToObject
 * WHAT IT DOES: Starts the script an object has for being talked to or looked at.
 * HOW: Nothing happens if the object's functions are switched off, it is out of play, its script is
 * switched off, or it is busy at level 0 or 1, which are more urgent than talk or talk itself. Otherwise
 * its position is saved for the level it was at, and it goes on at the second of its function pointers at
 * level 1.
 * WAITS: no.
 * Entry: the object the player faces, in work RAM. Exit: nothing.
 */
void EventTalkToObject(void)
{
    u8 object = rd8(talk_object);
    u8 level;
    u16 at;

    if (rd8(object_functions_off + object) != 0 || rd8(object_type + object) & 0x80
        || rd8(object_script_delay + object) & 0x80) {
        return;
    }
    level = rd8(object_script_level + object);
    if (level < LEVEL_TALK + 1) {
        return;
    }
    save_position(object, level);
    at = rd16(script_data + (u16)((u16)(rd16(talk_object) << 4) + 2));
    wr16(object_script_position + rd16(talk_object), at);
    enter_level(object, LEVEL_TALK);
}

/*
 * @routine C0:5B1F EventStartGathering
 * WHAT IT DOES: Makes one of the party's followers run the first of the game's own little scripts, which
 * comes before everything else he may be doing. Used just before the field is left.
 * HOW: As when an object is talked to, but at level 0, the most urgent, and with a fixed script position.
 * Nothing happens if the object is out of play or already at level 0.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: nothing.
 */
void EventStartGathering(void)
{
    u8 object = rd8(talk_object);
    u8 level;

    if (rd8(object_type + object) & 0x80) {
        return;
    }
    level = rd8(object_script_level + object);
    if (level == 0) {
        return;
    }
    save_position(object, level);
    wr16(object_script_position + rd16(talk_object), OWN_SCRIPT_GATHER);
    enter_level(object, 0);
}

/*
 * @routine C0:5F6E EventUnusedCommand
 * WHAT IT DOES: Stands in the command tables for every number that is no command: the game stops
 * with the error screen.
 * HOW: Error number $1639.
 * WAITS: for ever, in the error screen.
 * Entry: nothing. Exit: does not come back.
 */
void EventUnusedCommand(void)
{
    FieldErrorScreen(0x1639);
}
