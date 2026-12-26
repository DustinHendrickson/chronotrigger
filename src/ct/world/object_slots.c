/* The world map's objects: 64 slots of 64 bytes, each with a routine that runs once a frame. */
#include "ct.h"

enum { SLOT_SIZE = 0x40, SLOTS = 64 };

/* Where the slots begin and end. The first four are kept for objects that ask for them. */
enum { SLOTS_BEGIN = 0x0B30, FREE_SLOTS_BEGIN = 0x0C30, SLOTS_END = 0x1B30 };

/* A slot's fields. A slot is known by its address in low work RAM, which is added to these;
   the engine uses the same places at the very start of work RAM as scratch. */
enum {
    OBJECT_ROUTINE = world_argument_1,      /* 16 bits, 0 for a free slot */
    OBJECT_STATE = world_object_state,
    /* 16 bits, frames since the slot was filled or this was cleared */
    OBJECT_FRAMES = world_object_frames,
    OBJECT_COPIED = 5,              /* from here to the end a new object takes over its maker's fields */
    OBJECT_SCRIPT = world_object_script,       /* 24 bits */
    OBJECT_WAIT = world_look_y_or_script_wait
};

/*
 * @routine C2:0471 WorldClearObjects
 * WHAT IT DOES: Frees all 64 object slots.
 * HOW: Clears each slot's routine, and makes the first slot the current one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearObjects(void)
{
    u16 slot = SLOTS_BEGIN;
    int left;

    wr16(world_current_object, SLOTS_BEGIN);
    for (left = SLOTS; left != 0; left--) {
        wr16(OBJECT_ROUTINE + slot, 0);
        slot += SLOT_SIZE;
    }
}

/*
 * @routine C2:048A WorldStartObject
 * WHAT IT DOES: Starts an object in the first free slot after the four kept ones.
 * HOW: Goes on into the search, with 60 slots to look at.
 * WAITS: no.
 * Entry: x, the object's routine. Exit: x, the end of the slot (its address and 64); if
 * none was free, the end of the last slot. Carry as the last sum left it: clear.
 */
struct r_x16_c WorldStartObject(u16 x)
{
    wr16(world_look_x, x);
    return WorldFillFreeSlot(FREE_SLOTS_BEGIN, SLOTS - 4);
}

/*
 * @routine C2:0494 WorldFillFreeSlot
 * WHAT IT DOES: Finds a free slot and puts an object into it.
 * HOW: The new object starts with no frames counted and in state 0. The rest of its slot,
 * from the return address of scripts on, is copied from the object that runs now, so it
 * starts at the same place with the same picture and script. The routine wanted waits at $08.
 * If no slot is free nothing is started, and the caller is not told: one that goes on
 * writing to "its" slot writes to the last one.
 * WAITS: no.
 * Entry: x, the first slot to look at; y, how many. Exit: x, the end of the slot filled, or
 * the end of the last one looked at; the carry of the last address sum, clear in practice.
 */
struct r_x16_c WorldFillFreeSlot(u16 x, u16 y)
{
    u16 slot = x;
    u16 left = y;
    u16 source, target;
    bool carry;

    while (rd16(OBJECT_ROUTINE + slot) != 0) {
        carry = false;
        slot = add16(slot, SLOT_SIZE, &carry);
        left--;
        if (left == 0) {
            return (struct r_x16_c){ slot, carry };
        }
    }
    wr16(OBJECT_ROUTINE + slot, rd16(world_look_x));
    wr16(OBJECT_FRAMES + slot, 0);
    wr8(OBJECT_STATE + slot, 0);
    target = (u16)(slot + OBJECT_COPIED);
    carry = false;
    source = add16(rd16(world_current_object), OBJECT_COPIED, &carry);
    move_up(AT(0x00, target), AT(0x00, source), SLOT_SIZE - OBJECT_COPIED);
    return (struct r_x16_c){ (u16)(slot + SLOT_SIZE), carry };
}

/*
 * @routine C2:04CD WorldStartObjectInKeptSlot
 * WHAT IT DOES: Starts an object in one of the first four slots, which are kept for the
 * objects that have to run before the others.
 * HOW: The same search as for any object, over those four.
 * WAITS: no.
 * Entry: x, the object's routine. Exit: x, the end of the slot, and the carry, as the search
 * leaves them.
 */
struct r_x16_c WorldStartObjectInKeptSlot(u16 x)
{
    wr16(world_look_x, x);
    return WorldFillFreeSlot(SLOTS_BEGIN, 4);
}

/* Gives the slot that ends at `end` the script kept at $01 and $0A. */
static struct r_x16_c give_script(u16 end)
{
    u16 slot = (u16)(end - SLOT_SIZE);

    wr16(OBJECT_SCRIPT + slot, rd16(world_look_y_or_script_wait));
    wr8(OBJECT_SCRIPT + 2 + slot, rd8(world_argument_2));
    wr8(OBJECT_WAIT + slot, 0);
    return (struct r_x16_c){ slot, end >= SLOT_SIZE };
}

/*
 * @routine C2:04D9 WorldStartScript
 * WHAT IT DOES: Starts an object that runs a script.
 * HOW: Its routine is the script interpreter; the script's address goes into the slot. If no
 * slot was free the script lands in the last slot, whatever runs there.
 * WAITS: no.
 * Entry: a, the script's bank; x, its address. Exit: x, the slot; carry set.
 */
struct r_x16_c WorldStartScript(u8 a, u16 x)
{
    struct r_x16_c started;

    wr8(world_argument_2, a);
    wr16(world_look_y_or_script_wait, x);
    started = WorldStartObject(at_WorldRunScript);
    return give_script(started.x);
}

/*
 * @routine C2:04FB WorldStartScriptInKeptSlot
 * WHAT IT DOES: Starts a script in one of the four kept slots.
 * HOW: As for any script, with the search over those four.
 * WAITS: no.
 * Entry: a, the script's bank; x, its address. Exit: x, the slot; carry set.
 */
struct r_x16_c WorldStartScriptInKeptSlot(u8 a, u16 x)
{
    struct r_x16_c started;

    wr8(world_argument_2, a);
    wr16(world_look_y_or_script_wait, x);
    started = WorldStartObjectInKeptSlot(at_WorldRunScript);
    return give_script(started.x);
}

/*
 * @routine C2:051D WorldRunObjects
 * WHAT IT DOES: Runs every object of the world map once: the leader, the followers, the
 * Epoch, the scripts, the fades.
 * HOW: Slot by slot. An object's routine is called through a pointer in work RAM. If it
 * comes back with carry set the object is over and its slot free; otherwise its frame
 * counter goes up. A slot filled during the pass runs in the same pass if it lies ahead.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRunObjects(void)
{
    u16 slot = SLOTS_BEGIN;

    do {
        if (rd16(OBJECT_ROUTINE + slot) != 0) {
            bool over;

            wr16(world_object_routine, rd16(OBJECT_ROUTINE + slot));
            wr16(world_current_object, slot);
            over = WorldCallObject(slot);
            slot = rd16(world_current_object);
            if (over) {
                wr16(OBJECT_ROUTINE + slot, 0);
            } else {
                inc16(OBJECT_FRAMES + slot);
            }
        }
        slot += SLOT_SIZE;
    } while (slot != SLOTS_END);
}

/*
 * @routine C2:0553 WorldCallObject
 * WHAT IT DOES: Calls the routine of the object whose turn it is.
 * HOW: Jumps through the pointer at $50.
 * WAITS: no.
 * Entry: x, the object's slot, also at $4E. Exit: carry set if the object is over.
 */
bool WorldCallObject(u16 x)
{
    return WorldObjectRoutine(rd16(world_object_routine), x);
}
