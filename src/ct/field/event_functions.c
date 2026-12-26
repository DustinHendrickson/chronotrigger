/* Event commands that start another object's functions, and the one that ends a function. An object's
   script has up to 16 functions. Each runs at a level from 0 (most urgent) to 7 (nothing running); a
   function begun at a more urgent level interrupts the one under way, whose position is saved under its own
   level. */
#include "ct.h"

enum {
    IDLE_LEVEL = 7,
    LEVEL_BYTES = 0x80          /* one level's saved script positions, a word for each object */
};

/* Puts the size of a level's saved positions times `level`, plus an object, together. */
static u16 saved_slot(u8 level, u32 object_place)
{
    u16 slot;

    wr8(WRMPYA, level);
    wr8(WRMPYB, LEVEL_BYTES);
    slot = rd16(RDMPYL);
    return (u16)(slot + rd16(object_place));
}

/* The script position at which the function asked for begins: the object's row of 16 pointers, and the low
   four bits of the command's second byte. */
static u16 function_start(void)
{
    u16 row = (u16)(rd16(field_scratch_count) << 4 & 0x0FF0);
    u16 function;

    wr16(field_scratch_place_2, row);
    function = (u16)((rd16(field_scratch_row) & 0x000F) * 2);
    function = (u16)(function + rd16(field_scratch_place_2));
    return rd16(script_data + function);
}

/* The object called drops what it is at, to go on with it later, and begins the function asked for. */
static void begin_function(void)
{
    u16 at, object;

    wr16(field_scratch_e1, saved_slot(rd8(field_scratch_word), field_scratch_count));
    at = rd16(object_script_position + rd16(field_scratch_count));
    wr16(saved_script_positions + rd16(field_scratch_e1), at);
    at = function_start();
    object = rd16(field_scratch_count);
    wr16(object_script_position + object, at);
    wr8(object_script_level + object, rd8(field_scratch_df));
    wr8(object_command_under_way + object, 0);
    wr8(object_steps_left + object, 0);
}

/* Reads the level and function byte of a call, and gives the level. */
static u8 level_asked(u16 at)
{
    u8 what = rd8(script_data + at);

    wr8(field_scratch_row, what);
    wr8(field_scratch_df, what >> 4);
    return what >> 4;
}

/* Notes the object that is called. */
static void note_called(u16 a)
{
    wr8(field_scratch_count, LO(a));
    wr8(field_scratch_high, 0);
}

/* The object a call names, the byte after the command. */
static u16 object_named(u16 y)
{
    return rd8(script_data + (u16)(y + 1));
}

/*
 * @routine C0:5F74 EventReturn
 * WHAT IT DOES: Event command $00: ends the function that is running. The object goes on with what the
 * function had interrupted.
 * HOW: The place saved for the level that ends is cleared; then the levels after it are looked through for
 * the next one with a position saved. At level 7 there is nothing to go back to, and the command stays
 * where it is as the object's rest. The start-up scripts never come here: they stop at the command itself.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the position to go on at; c = go on this frame.
 */
struct r_x16_c EventReturn(u16 y)
{
    u16 object = rd16(current_object);
    u8 level = rd8(object_script_level + object);
    u16 slot, at;

    if (level == IDLE_LEVEL) {
        return (struct r_x16_c){ y, false };
    }
    slot = saved_slot(level, current_object);
    wr16(saved_script_positions + slot, 0);
    do {
        slot = (u16)(slot + LEVEL_BYTES);
        inc8(object_script_level + rd16(current_object));
        at = rd16(saved_script_positions + slot);
    } while (at == 0);
    return (struct r_x16_c){ at, true };
}

/*
 * @routine C0:5FB6 EventCall
 * WHAT IT DOES: Event command $02: has another object run one of its functions, and goes on without waiting.
 * HOW: Reads the object and leaves the rest to the common part.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventCall(u16 y)
{
    return EventCallObject(object_named(y), (u16)(y + 1));
}

/*
 * @routine C0:5FBE EventCallObject
 * WHAT IT DOES: Has an object run one of its functions at the level asked for, now or as soon as it can.
 * HOW: Nothing happens if the object's functions are switched off, it is out of play, or its script is
 * switched off. If the level is more urgent than what the object is at, it is interrupted at once. If it is
 * the same, the call is lost. If it is less urgent, the function's start is saved as if it had been
 * interrupted, so that it runs later, unless something is saved for that level already.
 * WAITS: no.
 * Entry: a = the object; y = the script position of that byte. Exit: x = the next command's; y = its low
 * byte; c = true.
 */
struct r_x16_y8_c EventCallObject(u16 a, u16 y)
{
    u16 next = (u16)(y + 2);

    note_called(a);
    if (rd8(object_functions_off + a) == 0 && !(rd8(object_type + a) & 0x80)
        && !(rd8(object_script_delay + a) & 0x80)) {
        u8 level, now;

        wr8(field_scratch_word, rd8(object_script_level + a));
        level = level_asked((u16)(y + 1));
        now = rd8(field_scratch_word);
        if (level < now) {
            begin_function();
        } else if (level > now) {
            u16 slot = saved_slot(level, field_scratch_count);
            wr16(field_scratch_e1, slot);
            if (rd16(saved_script_positions + slot) == 0) {
                u16 at = function_start();
                wr16(saved_script_positions + rd16(field_scratch_e1), at);
            }
        }
    }
    return (struct r_x16_y8_c){ next, LO(next), true };
}

/*
 * @routine C0:607E EventCallWaitStart
 * WHAT IT DOES: Event command $03: has another object run one of its functions, and waits until the function
 * has begun.
 * HOW: Reads the object and leaves the rest to the common part.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
 */
struct r_x16_c EventCallWaitStart(u16 y)
{
    return EventCallObjectWaitStart(object_named(y), y);
}

/*
 * @routine C0:6086 EventCallObjectWaitStart
 * WHAT IT DOES: Has an object run one of its functions, and stays at the command until the object is free
 * to begin.
 * HOW: The function begins only if its level is more urgent than what the object is at; until then, and
 * while the object's functions are switched off, the command comes up again. An object out of play or with
 * its script switched off is not waited for.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: a = the object; y = the script position of the command. Exit: x = the next one, or the same; c =
 * go on this frame.
 */
struct r_x16_c EventCallObjectWaitStart(u16 a, u16 y)
{
    note_called(a);
    if (rd8(object_functions_off + a) != 0) {
        return (struct r_x16_c){ y, false };
    }
    if (!(rd8(object_type + a) & 0x80) && !(rd8(object_script_delay + a) & 0x80)) {
        u8 level;

        wr8(field_scratch_word, rd8(object_script_level + a));
        level = level_asked((u16)(y + 2));
        if (level >= rd8(field_scratch_word)) {
            return (struct r_x16_c){ y, false };
        }
        begin_function();
    }
    return (struct r_x16_c){ (u16)(y + 3), true };
}

/*
 * @routine C0:6109 EventCallWaitEnd
 * WHAT IT DOES: Event command $04: has another object run one of its functions, and waits until the function
 * is over.
 * HOW: A flag of the calling object says which half it is in: first the function has to begin, then to end.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
 */
struct r_x16_c EventCallWaitEnd(u16 y)
{
    if (rd8(object_awaits_call + rd16(current_object)) == 0) {
        return EventCallWaitEndBegin(y);
    }
    return EventCallWaitEndGoOn(y);
}

/*
 * @routine C0:6114 EventSkipCall
 * WHAT IT DOES: Goes on after a call to an object that cannot answer.
 * HOW: The command is three bytes long.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; c = true.
 */
struct r_x16_c EventSkipCall(u16 y)
{
    return (struct r_x16_c){ (u16)(y + 3), true };
}

/*
 * @routine C0:611A EventCallWaitEndBegin
 * WHAT IT DOES: The first half of a call that waits for the end: reads which object is called.
 * HOW: Leaves the rest to the common part.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
 */
struct r_x16_c EventCallWaitEndBegin(u16 y)
{
    return EventCallObjectWaitEnd(object_named(y), y);
}

/*
 * @routine C0:6122 EventCallObjectWaitEnd
 * WHAT IT DOES: Begins a function of another object for a caller that will wait until it is over.
 * HOW: As when only the beginning is waited for; but once the function has begun, the calling object's flag
 * is set and the command stays where it is, to wait for the end from the next turn on.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: a = the object; y = the script position of the command. Exit: x = the same one and c = false, or
 * the next one and c = true if the object is out of play or its script is switched off.
 */
struct r_x16_c EventCallObjectWaitEnd(u16 a, u16 y)
{
    note_called(a);
    if (rd8(object_functions_off + a) == 0) {
        u8 level;

        if (rd8(object_type + a) & 0x80 || rd8(object_script_delay + a) & 0x80) {
            return EventSkipCall(y);
        }
        wr8(field_scratch_word, rd8(object_script_level + a));
        level = level_asked((u16)(y + 2));
        if (level < rd8(field_scratch_word)) {
            begin_function();
            wr8(object_awaits_call + rd16(current_object), 1);
        }
    }
    return (struct r_x16_c){ y, false };
}

/*
 * @routine C0:61A7 EventCallWaitEndGoOn
 * WHAT IT DOES: The second half of a call that waits for the end: reads which object is called.
 * HOW: Leaves the rest to the common part.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
 */
struct r_x16_c EventCallWaitEndGoOn(u16 y)
{
    return EventAwaitObject(object_named(y), y);
}

/*
 * @routine C0:61AF EventAwaitObject
 * WHAT IT DOES: Waits until an object is through with the function it was called for.
 * HOW: It is through when it is at a less urgent level than the call's. It is not waited for either when it
 * is out of play or its script is switched off. Then the calling object's flag is cleared.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: a = the object; y = the script position of the command. Exit: x = the next one, or the same; c =
 * go on this frame.
 */
struct r_x16_c EventAwaitObject(u16 a, u16 y)
{
    note_called(a);
    if (!(rd8(object_type + a) & 0x80) && !(rd8(object_script_delay + a) & 0x80)) {
        u8 level;

        wr8(field_scratch_word, rd8(object_script_level + a));
        level = level_asked((u16)(y + 2));
        if (level >= rd8(field_scratch_word)) {
            return (struct r_x16_c){ y, false };
        }
    }
    wr8(object_awaits_call + rd16(current_object), 0);
    return (struct r_x16_c){ (u16)(y + 3), true };
}

/*
 * @routine C0:61E9 EventCallMember
 * WHAT IT DOES: Event command $05: as $02, but the object is the party's first, second or third member.
 * HOW: The byte is twice the member's place in the party; a table gives his object. A place with nobody in
 * it is passed over.
 * WAITS: no.
 * Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
 */
struct r_x16_y8_c EventCallMember(u16 y)
{
    u8 object = rd8(DP(leader_object, object_named(y)));

    if (object & 0x80) {
        y = (u16)(y + 3);
        return (struct r_x16_y8_c){ y, LO(y), true };
    }
    return EventCallObject(object, (u16)(y + 1));
}

/*
 * @routine C0:61FE EventCallMemberWaitStart
 * WHAT IT DOES: Event command $06: as $03, but the object is the party's first, second or third member.
 * HOW: The byte is twice the member's place in the party. A place with nobody in it is passed over.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: y = the script position of the command. Exit: x = the next one, or the same; y = the low byte it
 * was read with; c = go on this frame.
 */
struct r_x16_y8_c EventCallMemberWaitStart(u16 y)
{
    u8 object = rd8(DP(leader_object, object_named(y)));
    struct r_x16_c next;

    if (object & 0x80) {
        y = (u16)(y + 3);
        return (struct r_x16_y8_c){ y, LO(y), true };
    }
    next = EventCallObjectWaitStart(object, y);
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}

/*
 * @routine C0:6214 EventCallMemberWaitEnd
 * WHAT IT DOES: Event command $07: as $04, but the object is the party's first, second or third member.
 * HOW: The byte is twice the member's place in the party. A place with nobody in it is passed over, but
 * only in the first half: once the function has begun, the place is taken as it is.
 * WAITS: no; the command is tried again in the object's next turn.
 * Entry: y = the script position of the command. Exit: x = the next one, or the same; y = the low byte it
 * was read with; c = go on this frame.
 */
struct r_x16_y8_c EventCallMemberWaitEnd(u16 y)
{
    bool begun = rd8(object_awaits_call + rd16(current_object)) != 0;
    u8 object = rd8(DP(leader_object, object_named(y)));
    struct r_x16_c next;

    if (begun) {
        next = EventAwaitObject(object, y);
    } else {
        if (object & 0x80) {
            y = (u16)(y + 3);
            return (struct r_x16_y8_c){ y, LO(y), true };
        }
        next = EventCallObjectWaitEnd(object, y);
    }
    return (struct r_x16_y8_c){ next.x, LO(y), next.c };
}
