/* What happens when the leader has stepped on a marked tile of the world map: the place's name
 * comes up, a sound or a script of the world starts, or both. */
#include "ct.h"

/* The object that is running stops what it does and goes back to its waiting state. */
static void object_waits(void)
{
    u16 slot = rd16(world_current_object);

    wr8(world_object_state + slot, 1);
}

/* The script of the event underfoot starts, the event is spent, and the party is the script's. */
static void hand_over_to_script(void)
{
    enum { SCRIPT_BANK = 0x7F, EVENT_THERE = 0x80 };
    u16 event;

    WorldStartScript(SCRIPT_BANK, rd16(world_event_script));
    wr16(world_walker_scripts, 0);
    wr16(world_walker_scripts + 2, 0);
    wr16(world_walker_scripts + 4, 0);
    event = rd16(world_event_found);
    clear8(world_events + event, EVENT_THERE);
    wr8(world_guidance, 1);
}

/*
 * @routine C2:3349 WorldPlaceTriggersRun
 * WHAT IT DOES: Acts on what was found under the leader: an exit into a place, an event, a third
 * kind of mark, or several of them at once.
 * HOW: Each of the three finds is a 16-bit entry number that is negative when there is none. The
 * three signs make a number from 0 to 7, which is kept and picks the handler.
 * WAITS: no.
 * Entry: the finds in work RAM. Exit: nothing.
 */
void WorldPlaceTriggersRun(void)
{
    enum { EXIT_FOUND = 0x01, MARK_FOUND = 0x02, EVENT_FOUND = 0x04 };
    u8 found, index;

    wr8(world_place_name, 0);
    wr8(world_argument_1, 0);
    if ((rd8(world_exit_found + 1) & 0x80) == 0) {
        set8(world_argument_1, EXIT_FOUND);
    }
    if ((rd8(world_mark_found + 1) & 0x80) == 0) {
        set8(world_argument_1, MARK_FOUND);
    }
    if ((rd8(world_event_found + 1) & 0x80) == 0) {
        set8(world_argument_1, EVENT_FOUND);
    }
    found = rd8(world_argument_1);
    wr8(world_found_signs, found);
    index = (u8)(rd8(world_argument_1) << 1);
    WorldPlaceTrigger(index, index);
}

/*
 * @routine C2:338E WorldPlaceTriggerNone
 * WHAT IT DOES: Nothing: there is no mark under the leader.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPlaceTriggerNone(void)
{
}

/*
 * @routine C2:338F WorldPlaceTriggerExit
 * WHAT IT DOES: The leader stands at an exit: the place's name is put up.
 * HOW: The running object goes to its waiting state, and the exit's name number becomes the one to
 * show.
 * WAITS: no.
 * Entry: the slot of the running object. Exit: nothing.
 */
void WorldPlaceTriggerExit(void)
{
    object_waits();
    WorldReadExitName();
}

/*
 * @routine C2:339A WorldPlaceTriggerMark
 * WHAT IT DOES: The leader stands on a mark of the third kind: its number is taken down and the
 * world map's main loop leaves for the state that shuts the world down for good.
 * HOW: The running object goes to its waiting state, the mark's number is read from its record, and
 * the main loop's state is set.
 * WAITS: no.
 * Entry: the slot of the running object. Exit: nothing.
 */
void WorldPlaceTriggerMark(void)
{
    enum { MAIN_SHUT_DOWN = 4 };

    object_waits();
    WorldReadThirdRecord();
    wr8(world_main_state, MAIN_SHUT_DOWN);
}

/*
 * @routine C2:33AA WorldPlaceTriggerEvent
 * WHAT IT DOES: The leader stands on an event: its script starts and leads the party from here.
 * HOW: The event's script address is looked up and started as an object. The three orders the script
 * can give the walkers are emptied, the event's mark is taken off so that it runs only once, and the
 * party is switched to following orders.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: nothing.
 */
void WorldPlaceTriggerEvent(u16 a)
{
    WorldReadEventScript(a);
    hand_over_to_script();
}

/*
 * @routine C2:33D4 WorldPlaceTriggerExitAndEvent
 * WHAT IT DOES: The leader stands on an exit that has an event too: the place's name comes up and
 * the event's script starts.
 * HOW: Like an event alone, with the name first; the flag that would give the party back to the
 * player is cleared as well.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: nothing.
 */
void WorldPlaceTriggerExitAndEvent(u16 a)
{
    WorldReadExitName();
    WorldReadEventScript(a);
    hand_over_to_script();
    wr8(world_event_over, 0);
}
