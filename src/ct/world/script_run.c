/* The scripts of the world map: the interpreter, and its commands for jumping, calling, starting
   and stopping. */
#include "ct.h"

/* An object's fields: its slot's address in low work RAM is added. The engine uses the
   same places at the very start of work RAM as scratch. */
enum {
    OBJECT_RETURN = world_try_x,           /* where the script goes on after a call */
    OBJECT_SCRIPT = world_object_script,           /* 24 bits */
    OBJECT_SCRIPT_BANK = world_object_script_bank,
    /* 16 bits, for the command that runs; 0 when a new one starts */
    OBJECT_COMMAND_STATE = world_matrix_d_or_command_state
};

/* The bytes that follow the command. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(world_script) + at);
}

static u16 script_word(u16 at)
{
    return rd16(rd24(world_script) + at);
}

/*
 * @routine C2:0F63 WorldRunScript
 * WHAT IT DOES: The routine of every object that is run by a script: runs its commands
 * until one has to wait.
 * HOW: A command's byte times two is the offset in the table of 83 routines. Each hands back
 * how far the script goes on; 0 means it stops here for this frame and the same command
 * runs again in the next. When a command is done its state in the slot is cleared.
 * WAITS: no.
 * Entry: the object's slot at $4E. Exit: carry set if the script is over and the object
 * with it; x as the last command left it.
 */
struct r_x16_c WorldRunScript(void)
{
    u16 object = rd16(world_current_object);
    struct r_a16_x16_c_z next;

    wr8(world_script + 2, rd8(OBJECT_SCRIPT_BANK + object));
    wr16(world_script, rd16(OBJECT_SCRIPT + object));
    for (;;) {
        u16 index = (u16)((script_word(0) & 0xFF) * 2);
        u16 place;

        next = WorldScriptCommand(index, index, index, false);
        if (next.z) {
            break;
        }
        place = (u16)(next.a + rd16(world_script));
        wr16(world_script, place);
        object = rd16(world_current_object);
        wr16(OBJECT_SCRIPT + object, place);
        wr16(OBJECT_COMMAND_STATE + object, 0);
    }
    return (struct r_x16_c){ next.x, next.c };
}

/*
 * @routine C2:1169 WorldScriptHalt
 * WHAT IT DOES: World script command 6: the script stops here for good, its object stays.
 * HOW: It asks to stop for this frame, in every frame.
 * WAITS: no.
 * Entry: nothing. Exit: a is 0 and zero set.
 */
struct r_a16_z WorldScriptHalt(void)
{
    return (struct r_a16_z){ 0, true };
}

/*
 * @routine C2:1A2B WorldScriptHaltAgain
 * WHAT IT DOES: World script command 65: the same as command 6.
 * HOW: It asks to stop for this frame, in every frame.
 * WAITS: no.
 * Entry: nothing. Exit: a is 0 and zero set.
 */
struct r_a16_z WorldScriptHaltAgain(void)
{
    return (struct r_a16_z){ 0, true };
}

/*
 * @routine C2:1C81 WorldScriptEnd
 * WHAT IT DOES: World script command 82: the script is over and its object goes.
 * HOW: Carry set goes all the way up to the loop over the objects, which frees the slot.
 * WAITS: no.
 * Entry: nothing. Exit: a is 0, zero and carry set.
 */
struct r_a16_c_z WorldScriptEnd(void)
{
    return (struct r_a16_c_z){ 0, true, true };
}

/*
 * @routine C2:11F6 WorldScriptStartScript
 * WHAT IT DOES: World script command 9: starts another script in an object of its own.
 * HOW: The command holds the script's address and bank. The new object takes over this
 * one's place and picture.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the new slot; carry set.
 */
struct r_a16_x16_c_z WorldScriptStartScript(void)
{
    u16 address = script_word(1);
    struct r_x16_c started = WorldStartScript(script_byte(3), address);

    return (struct r_a16_x16_c_z){ 4, started.x, started.c, false };
}

/*
 * @routine C2:1A2D WorldScriptStartScriptInKeptSlot
 * WHAT IT DOES: World script command 67: starts another script in one of the four slots that
 * run before all others.
 * HOW: The command holds the script's address and bank.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 4 bytes on; x, the new slot; carry set.
 */
struct r_a16_x16_c_z WorldScriptStartScriptInKeptSlot(void)
{
    u16 address = script_word(1);
    struct r_x16_c started = WorldStartScriptInKeptSlot(script_byte(3), address);

    return (struct r_a16_x16_c_z){ 4, started.x, started.c, false };
}

/*
 * @routine C2:1839 WorldScriptStartObject
 * WHAT IT DOES: World script command 53: starts an object that is run by a routine of the
 * engine: the leader, a follower, the Epoch and so on.
 * HOW: The command holds the routine's address in this bank.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves them.
 */
struct r_a16_x16_c_z WorldScriptStartObject(void)
{
    struct r_x16_c started = WorldStartObject(script_word(1));

    return (struct r_a16_x16_c_z){ 3, started.x, started.c, false };
}

/*
 * @routine C2:1A43 WorldScriptStartObjectInKeptSlot
 * WHAT IT DOES: World script command 66: starts an object that is run by a routine of the
 * engine, in one of the four slots that run before all others.
 * HOW: The command holds the routine's address in this bank.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves them.
 */
struct r_a16_x16_c_z WorldScriptStartObjectInKeptSlot(void)
{
    struct r_x16_c started = WorldStartObjectInKeptSlot(script_word(1));

    return (struct r_a16_x16_c_z){ 3, started.x, started.c, false };
}

/*
 * @routine C2:136A WorldScriptGoTo
 * WHAT IT DOES: World script command 26: goes on at another place of the script.
 * HOW: The place takes over the pointer, and the interpreter then adds 1, so the command
 * holds an address one less than the target.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 1 byte on; zero clear.
 */
struct r_a16_z WorldScriptGoTo(void)
{
    wr16(world_script, script_word(1));
    return (struct r_a16_z){ 1, false };
}

/*
 * @routine C2:1848 WorldScriptCall
 * WHAT IT DOES: World script command 54: runs a piece of script that comes back here.
 * HOW: The place after the command is kept in the object's slot, which holds one, so a called
 * piece cannot call another. The interpreter adds the 1 taken off the address.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 1 byte on; x, the slot; carry clear
 * unless the place wrapped.
 */
struct r_a16_x16_c_z WorldScriptCall(void)
{
    u16 object = rd16(world_current_object);
    bool carry = false;

    wr16(OBJECT_RETURN + object, add16(rd16(world_script), 3, &carry));
    wr16(world_script, (u16)(script_word(1) - 1));
    return (struct r_a16_x16_c_z){ 1, object, carry, false };
}

/*
 * @routine C2:185F WorldScriptReturn
 * WHAT IT DOES: World script command 55: goes back to where the piece of script was called.
 * HOW: The place kept in the slot, less the 1 the interpreter adds.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: a, 1 byte on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptReturn(void)
{
    u16 object = rd16(world_current_object);

    wr16(world_script, (u16)(rd16(OBJECT_RETURN + object) - 1));
    return (struct r_a16_x16_z){ 1, object, false };
}

/*
 * @routine C2:1807 WorldScriptRunRoutine
 * WHAT IT DOES: World script command 52: runs a routine of this bank once.
 * HOW: The command holds its address.
 * WAITS: no.
 * Entry: the script at $58; x and the carry go on to the routine. Exit: a, 3 bytes on; x and
 * carry as the routine leaves them.
 */
struct r_a16_x16_c_z WorldScriptRunRoutine(u16 x, bool c)
{
    struct r_x16_c done;

    wr16(world_script_routine, script_word(1));
    done = WorldCallScriptRoutine(x, c);
    return (struct r_a16_x16_c_z){ 3, done.x, done.c, false };
}

/*
 * @routine C2:1819 WorldCallScriptRoutine
 * WHAT IT DOES: Calls the routine a script named.
 * HOW: Jumps through the pointer at $5B.
 * WAITS: no.
 * Entry: x and the carry, handed on. Exit: x and carry as the routine leaves them.
 */
struct r_x16_c WorldCallScriptRoutine(u16 x, bool c)
{
    return WorldScriptNearRoutine(rd16(world_script_routine), x, c);
}

/*
 * @routine C2:181C WorldScriptRunFarRoutine
 * WHAT IT DOES: World script command 78: runs a routine of another bank once.
 * HOW: The command holds its address and bank. All that the game's scripts name lie in one bank.
 * WAITS: no.
 * Entry: the script at $58; x and the carry go on to the routine. Exit: a, 4 bytes on; x and
 * carry as the routine leaves them.
 */
struct r_a16_x16_c_z WorldScriptRunFarRoutine(u16 x, bool c)
{
    struct r_x16_c done;

    wr16(world_script_routine, script_word(1));
    wr8(world_script_routine + 2, script_byte(3));
    done = WorldCallFarScriptRoutine(x, c);
    return (struct r_a16_x16_c_z){ 4, done.x, done.c, false };
}

/*
 * @routine C2:1836 WorldCallFarScriptRoutine
 * WHAT IT DOES: Calls the routine in another bank that a script named.
 * HOW: Jumps through the long pointer at $5B.
 * WAITS: no.
 * Entry: x and the carry, handed on. Exit: x and carry as the routine leaves them.
 */
struct r_x16_c WorldCallFarScriptRoutine(u16 x, bool c)
{
    return WorldScriptFarRoutine(rd16(world_script_routine), x, c);
}
