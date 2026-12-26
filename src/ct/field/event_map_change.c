/* Event commands that end the player's stay for a while or for good: battles, and the ways to another
   place. */
#include "ct.h"

enum {
    BATTLE_WANTED = 0x01,       /* main loop: a battle is to begin; in the flags after it: it is over */
    CHANGE_WANTED = 0x80,       /* the party goes to another place */
    BATTLE_FLAGS = 0x21,
    FULL_BRIGHTNESS = 0x0F
};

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

/* The value of one of the script's own variables, whose number is a byte of the command. */
static u8 variable_named(u16 command, u8 n)
{
    u16 number = operand(command, n);

    return rd8(event_script_variables + (u16)(number * 2));
}

/*
 * Reads a destination out of a command: nine bits for the place, a facing in bits 9 to 12 with bit 15 as a
 * flag of its own, and the tile's two coordinates.
 */
static void read_destination(u16 command, u32 place, u32 tile, u32 facing)
{
    u16 value = rd16(script_data + (u16)(command + 1));

    wr16(field_scratch_word, value);
    wr16(place, value & 0x01FF);
    wr16(tile, rd16(script_data + (u16)(command + 3)));
    wr8(facing, (rd8(field_scratch_word + 1) >> 1) & 0x0F);
    set8(facing, rd8(field_scratch_word + 1) & 0x80);
}

/*
 * @routine C0:3A83 EventBattle
 * WHAT IT DOES: Event command $D8: starts a battle where the party stands, and waits until it is over.
 * HOW: Hands the two bytes of battle settings on and asks the main loop for the battle. When it has been
 * fought another flag is set, which this command clears.
 * WAITS: for the battle, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again or the next one, carry clear.
 */
struct r_x16_c EventBattle(u16 y)
{
    if (rd8(field_requests) & BATTLE_WANTED) {
        return stop_at(y);
    }
    if (rd8(field_requests_done) & BATTLE_WANTED) {
        clear8(field_requests_done, BATTLE_WANTED);
        return stop_at((u16)(y + 3));
    }
    wr8(battle_setup_flags, operand(y, 1));
    wr8(battle_options, operand(y, 2));
    set8(field_requests, BATTLE_FLAGS);
    wr8(player_control, 0);
    return stop_at(y);
}

/*
 * @routine C0:3AB7 EventGoToPlace
 * WHAT IT DOES: Event command $E0: the party goes to another place, at the end of the frame.
 * HOW: Keeps the destination and asks the main loop for the change; the screen goes back to full
 * brightness. The script stays at this command until the place is gone. If a change is wanted already
 * nothing is done.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear.
 */
struct r_x16_c EventGoToPlace(u16 y)
{
    if (!(rd8(field_requests) & CHANGE_WANTED)) {
        read_destination(y, exit_place_number, exit_position, exit_facing);
        set8(field_requests, CHANGE_WANTED);
        wr8(field_brightness, FULL_BRIGHTNESS);
    }
    return stop_at(y);
}

/*
 * @routine C0:3AF1 EventSetPlaceAfter
 * WHAT IT DOES: Event command $DC: sets the destination that waits as the third one, which the main loop
 * turns into the present place when it starts over.
 * HOW: Reads it like the other commands of its kind.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventSetPlaceAfter(u16 y)
{
    read_destination(y, last_entry_place, last_entry_x, last_entry_facing);
    return go_on((u16)(y + 5));
}

/*
 * @routine C0:3B1B EventSetPlace
 * WHAT IT DOES: Event command $DD: overwrites which place this is and where the party came in, without
 * going anywhere.
 * HOW: Reads the destination like the other commands of its kind, into the record of the present place.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventSetPlace(u16 y)
{
    read_destination(y, place_number, arrival_column, entry_facing);
    return go_on((u16)(y + 5));
}

/*
 * @routine C0:3B45 EventSetPlaceNoFade
 * WHAT IT DOES: Event command $DE: the same as $DD, and the next place comes up without fading in.
 * HOW: Sets the flag for that and goes on like $DD.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventSetPlaceNoFade(u16 y)
{
    wr8(no_fade_in, 1);
    return EventSetPlace(y);
}

/*
 * @routine C0:3B4B EventGoToPlaceAtOnce
 * WHAT IT DOES: Event command $E1: the party goes to another place at once.
 * HOW: Waits for the vertical blank, switches the screen's transfers off, keeps the present place as the
 * one before, makes the destination the present one, and starts the field's program over with a fresh
 * stack.
 * WAITS: for the vertical blank.
 * Entry: y = the command. Exit: none, the field starts over.
 */
void EventGoToPlaceAtOnce(u16 y)
{
    read_destination(y, exit_place_number, exit_position, exit_facing);
    while (!(rd8(RDNMI) & 0x80)) {
    }
    FieldDarkenScreen();
    wr16(left_place_number, rd16(place_number));
    wr16(left_x, rd16(arrival_column));
    wr8(left_facing, rd8(entry_facing));
    wr16(place_number, rd16(exit_place_number));
    wr16(arrival_column, rd16(exit_position));
    wr8(entry_facing, rd8(exit_facing));
    FieldEnter();
}

/*
 * @routine C0:3B98 EventGoToPlaceNoFade
 * WHAT IT DOES: Event command $DF: the party goes to another place at once, and that comes up without
 * fading in.
 * HOW: Sets the flag for that and goes on like $E1.
 * WAITS: for the vertical blank.
 * Entry: y = the command. Exit: none, the field starts over.
 */
void EventGoToPlaceNoFade(u16 y)
{
    wr8(no_fade_in, 1);
    EventGoToPlaceAtOnce(y);
}

/*
 * @routine C0:3B9E EventGoToPlaceByVariables
 * WHAT IT DOES: Event command $E2: the party goes to the place that four of the script's variables
 * describe.
 * HOW: The place takes a whole word from its variable, the coordinates and the facing one byte each. The
 * rest is as for $E0.
 * WAITS: by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, y's low byte, carry clear.
 */
struct r_x16_y8_c EventGoToPlaceByVariables(u16 y)
{
    u16 number;

    if (rd8(field_requests) & CHANGE_WANTED) {
        return (struct r_x16_y8_c){ y, (u8)y, false };
    }
    wr16(script_position_kept, y);
    number = operand(y, 1);
    wr16(exit_place_number, rd16(event_script_variables + (u16)(number * 2)));
    number = rd16(script_data + (u16)(y + 2)) & 0x00FF;
    wr8(exit_position, rd8(event_script_variables + (u16)(number * 2)));
    wr8(exit_position + 1, variable_named(y, 3));
    wr8(exit_facing, variable_named(y, 4));
    set8(field_requests, CHANGE_WANTED);
    wr8(field_brightness, FULL_BRIGHTNESS);
    return (struct r_x16_y8_c){ rd16(script_position_kept), (u8)(y + 4), false };
}

/*
 * @routine C0:3C05 EventAllowExits
 * WHAT IT DOES: Event command $E3: sets or clears the switch that lets the player leave the place, by
 * exits and by the menu.
 * HOW: The byte of the command is kept as it is; the commands for battles and for sending the party about
 * clear it too.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventAllowExits(u16 y)
{
    wr8(player_control, operand(y, 1));
    y = (u16)(y + 2);
    return (struct r_x16_y8_c){ y, (u8)y, true };
}
