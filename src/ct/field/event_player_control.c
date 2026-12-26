/* Event commands that hand a party member over to the player, and what happens to an object the player
   walks into. */
#include "ct.h"

enum { LEADER, SECOND_MEMBER, THIRD_MEMBER };
enum { FACE_UP, FACE_DOWN, FACE_LEFT, FACE_RIGHT };

enum {
    LEVEL_TOUCH = 2,            /* how urgent a touched object's script is; 0 is the most urgent */
    LEVEL_BYTES = 0x80,         /* the saved script positions of all objects at one level */
    TOUCH_FUNCTION = 4,         /* the third function pointer of an object */
    CAN_BE_PUSHED = 0x02,
    PUSH_UNDER_WAY = 0x02,
    PUSH_SCRIPT = 0x177F,       /* the game's own script for an object that steps aside */
    PUSH_SCRIPT_TILE = 0x1780   /* where the tile it steps to is written, in the middle of that script */
};

/*
 * @routine C0:2FFD EventControlOnce
 * WHAT IT DOES: Event command $AF: the player moves the party for one frame, and the script goes on after
 * that.
 * HOW: The same as the command that goes on for ever, one byte further.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the moves leave it, carry clear.
 */
struct r_x16_y8_c EventControlOnce(u16 y)
{
    struct r_x16_y8_c next = EventControl(y);

    next.x++;
    return next;
}

/*
 * @routine C0:3002 EventControl
 * WHAT IT DOES: Event command $B0: this member of the party is moved by the player from now on.
 * HOW: Which of the three routines moves it goes by its place in the party: the leader follows the buttons,
 * the two others follow the leader. If the leader has run into an object, that object's script for being
 * touched is started. While the field's own switch forbids it nothing moves.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, y's low byte as the moves leave it, carry clear.
 */
struct r_x16_y8_c EventControl(u16 y)
{
    u8 last_y = (u8)y;
    u8 object, member;

    if (rd8(view_align_step) != 0) {
        return (struct r_x16_y8_c){ y, last_y, false };
    }
    wr16(script_position_kept, y);
    object = rd8(current_object);
    member = rd8(object_type + object);
    if (member <= THIRD_MEMBER) {
        object = rd8(current_object);
        wr8(object_steps_left + object, 1);
        if (member == THIRD_MEMBER) {
            last_y = PartyThirdStep();
        } else if (member == SECOND_MEMBER) {
            last_y = PartySecondStep();
        } else {
            last_y = PartyLeaderStep();
            object = rd8(current_object);
            (void)rd8(object_facing + object);
            if (ObjectIsOneTouched()) {
                last_y = EventTouchObject(last_y);
            }
        }
    }
    return (struct r_x16_y8_c){ rd16(script_position_kept), last_y, false };
}

/* Where an object's script goes on, kept for the level it was at, and the place in the list where it is
   kept. */
static void save_position(u16 object)
{
    u16 slot = rd16(RDMPYL);
    u16 at;

    slot = (u16)(slot + rd16(talk_object));
    wr16(field_scratch_word, slot);
    at = rd16(object_script_position + object);
    wr16(saved_script_positions + rd16(field_scratch_word), at);
}

/* The object's script runs at this level from now on, and any movement under way is dropped. */
static void enter_level(u8 object, u8 level)
{
    wr8(object_script_level + object, level);
    wr8(object_command_under_way + object, 0);
    wr8(object_steps_left + object, 0);
    wr8(object_script_countdown + object, 0);
}

/*
 * @routine C0:3154 EventTouchObject
 * WHAT IT DOES: The leader has walked into an object: starts the script the object has for that, and may
 * push it aside.
 * HOW: Nothing happens if the object's functions are switched off, it is out of play, or its script is
 * switched off. If it was at a level less urgent than touch its position is saved for that level and its
 * third function starts at the level of touch. Pushing is tried in any case.
 * WAITS: no.
 * Entry: the object touched; y goes on. Exit: y as the pushing leaves it.
 */
u8 EventTouchObject(u8 y)
{
    u8 object = rd8(talk_object);
    u8 level;

    if (rd8(object_functions_off + object) != 0) {
        return y;
    }
    if (rd8(object_type + object) & 0x80) {
        return y;
    }
    if (rd8(object_script_delay + object) & 0x80) {
        return y;
    }
    level = rd8(object_script_level + object);
    if (level > LEVEL_TOUCH) {
        u16 pointer, at;

        wr8(WRMPYA, level);
        wr8(WRMPYB, LEVEL_BYTES);
        save_position(object);
        pointer = (u16)((rd16(talk_object) << 4) + TOUCH_FUNCTION);
        at = rd16(script_data + pointer);
        pointer = rd16(talk_object);
        wr16(object_script_position + pointer, at);
        object = (u8)pointer;
        enter_level(object, LEVEL_TOUCH);
    }
    return EventPushObject(object, y);
}

/*
 * @routine C0:31B1 EventPushObject
 * WHAT IT DOES: Pushes an object that can be pushed one tile on, the way the leader faces.
 * HOW: One push at a time, and none if the object's script is at the most urgent level. The tile next to
 * the object's own is worked out; it must lie on the map and must not be closed to objects. Its position
 * goes into the game's own little script for stepping to a tile, the object's script position is saved for
 * its level, and the little script starts at the most urgent level. The level is given to the multiplier
 * first and its other factor only when the push is sure.
 * WAITS: no.
 * Entry: x = the object, y goes on; the object in the word of the object touched too.
 * Exit: y as it was, or the object if it could be pushed at all.
 */
u8 EventPushObject(u8 x, u8 y)
{
    u8 object, level, facing, row, column;
    u16 tile, slot, at;

    if (rd8(field_state_switches) & PUSH_UNDER_WAY) {
        return y;
    }
    level = rd8(object_script_level + x);
    if (level == 0) {
        return y;
    }
    wr8(WRMPYA, level);
    object = rd8(talk_object);
    if (!(rd8(object_solidity + object) & CAN_BE_PUSHED)) {
        return object;
    }
    facing = rd8(object_facing + rd8(leader_object));
    row = rd8(object_map_row + object);
    if (facing == FACE_UP) {
        if (row == 0) {
            return object;
        }
        row--;
    } else if (facing == FACE_DOWN) {
        row++;
    }
    column = rd8(object_map_column + object);
    if (facing == FACE_LEFT) {
        if (column == 0) {
            return object;
        }
        column--;
    } else if (facing != FACE_UP && facing != FACE_DOWN) {
        column++;
    }
    tile = W(row, column);
    if (rd8(map_properties_second + tile) & 0x80) {
        return object;
    }
    wr16(script_data + PUSH_SCRIPT_TILE, tile);
    wr16(WRMPYB, LEVEL_BYTES);
    slot = rd16(RDMPYL);
    slot = (u16)(slot + rd16(talk_object));
    wr16(field_scratch_word, slot);
    at = rd16(object_script_position + rd16(talk_object));
    wr16(saved_script_positions + rd16(field_scratch_word), at);
    slot = rd16(talk_object);
    wr16(object_script_position + slot, PUSH_SCRIPT);
    enter_level((u8)slot, 0);
    set8(field_state_switches, PUSH_UNDER_WAY);
    return object;
}
