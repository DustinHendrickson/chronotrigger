/* Event commands that ask who is in the party, change who is, and give somebody a piece of equipment. */
#include "ct.h"

enum { NOBODY = 0x80 };         /* that place in the party is empty */

/* The kinds of object the party's characters are. */
enum { TYPE_LEADER, TYPE_SECOND, TYPE_THIRD, TYPE_NOT_WITH_US };

/* The services of the menu bank that keep the list of the party and of those who wait at the end of time. */
enum {
    SERVICE_IS_IN_PARTY,
    SERVICE_JOIN_PARTY,
    SERVICE_LEAVE_PARTY,
    SERVICE_IS_AVAILABLE,
    SERVICE_MAKE_AVAILABLE,
    SERVICE_MAKE_UNAVAILABLE,
    SERVICE_EQUIP = 10
};

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* Asks or tells the menu bank something about the character in the command. Keeps the place after it. */
static struct r_a16_x8_y8 call_for_character(u16 command, u8 service)
{
    u8 character = operand(command, 1);
    u16 at = (u16)(command + 2);

    wr16(script_position_kept, at);
    return MenuFieldHelperEntry(service, (u8)at, character);
}

/*
 * The two conditions. The byte after the character says how far to go when the answer is no, counted from
 * that byte itself. The menu bank answers 0 for yes.
 */
static struct r_x16_y8_c go_on_if(u16 command, u8 service)
{
    struct r_a16_x8_y8 answer = call_for_character(command, service);
    u16 at = rd16(script_position_kept);

    if (LO(answer.a) == 0) {
        return (struct r_x16_y8_c){ (u16)(at + 1), answer.y, true };
    }
    wr16(field_scratch_word, rd8(script_data + at));
    return (struct r_x16_y8_c){ (u16)(at + rd16(field_scratch_word)), answer.y, true };
}

/*
 * @routine C0:388D EventIfAvailable
 * WHAT IT DOES: Event command $CF: goes on if a character can be chosen for the party, and jumps ahead if
 * not.
 * HOW: The menu bank looks through its list.
 * WAITS: no.
 * Entry: y = the command. Exit: x = where the script goes on, y's low byte as the service leaves it, carry
 * set.
 */
struct r_x16_y8_c EventIfAvailable(u16 y)
{
    return go_on_if(y, SERVICE_IS_AVAILABLE);
}

/*
 * @routine C0:38BE EventMakeAvailable
 * WHAT IT DOES: Event command $D0: from now on a character can be chosen for the party.
 * HOW: A service of the menu bank.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
 */
struct r_x16_y8 EventMakeAvailable(u16 y)
{
    struct r_a16_x8_y8 r = call_for_character(y, SERVICE_MAKE_AVAILABLE);

    return (struct r_x16_y8){ rd16(script_position_kept), r.y };
}

/*
 * @routine C0:38D3 EventMakeUnavailable
 * WHAT IT DOES: Event command $D1: from now on a character cannot be chosen for the party.
 * HOW: A service of the menu bank, which marks the character wherever it is in the list.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
 */
struct r_x16_y8 EventMakeUnavailable(u16 y)
{
    struct r_a16_x8_y8 r = call_for_character(y, SERVICE_MAKE_UNAVAILABLE);

    return (struct r_x16_y8){ rd16(script_position_kept), r.y };
}

/*
 * @routine C0:38E8 EventIfInParty
 * WHAT IT DOES: Event command $D2: goes on if a character is one of the three now in the party, and jumps
 * ahead if not.
 * HOW: The menu bank looks through its list.
 * WAITS: no.
 * Entry: y = the command. Exit: x = where the script goes on, y's low byte as the service leaves it, carry
 * set.
 */
struct r_x16_y8_c EventIfInParty(u16 y)
{
    return go_on_if(y, SERVICE_IS_IN_PARTY);
}

/*
 * @routine C0:3919 EventJoinParty
 * WHAT IT DOES: Event command $D3: a character joins the party.
 * HOW: The menu bank puts the character into the list; then the character's object, if this place has one,
 * gets the second place, or the third if the second is taken. A flag asks for the followers to be set up
 * anew.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
 */
struct r_x16_y8 EventJoinParty(u16 y)
{
    u8 character = operand(y, 1);
    u16 at = (u16)(y + 2);
    struct r_a16_x8_y8 r;
    u8 object;

    wr16(script_position_kept, at);
    wr8(field_scratch_word, character);
    wr8(field_scratch_word + 1, 0);
    r = MenuFieldHelperEntry(SERVICE_JOIN_PARTY, (u8)at, character);
    wr8(party_placed_flag, 1);
    object = rd8(DP(character_objects, rd16(field_scratch_word)));
    if (!(object & NOBODY)) {
        wr8(field_scratch_count, object);
        if (rd8(second_member_object) & NOBODY) {
            wr8(second_member_object, rd8(field_scratch_count));
        } else {
            wr8(third_member_object, rd8(field_scratch_count));
        }
    }
    return (struct r_x16_y8){ rd16(script_position_kept), r.y };
}

/*
 * @routine C0:394E EventLeaveParty
 * WHAT IT DOES: Event command $D4: a character leaves the party, and those behind move up.
 * HOW: Looks for the character's object in the three places. The object becomes that of somebody not with
 * the party, the followers' objects and palettes move up one place, and last the menu bank changes its
 * list, whether an object was found or not. If the second place is empty the third moves up into it in any
 * case.
 * WAITS: no.
 * Entry: y = the command, carry goes on. Exit: x = the next command, y's low byte as the service leaves it,
 * carry as the last compare left it, or as it came in.
 */
struct r_x16_y8_c EventLeaveParty(u16 y, bool c)
{
    struct r_a16_x8_y8 r;
    u16 object, other;
    u8 type, last_x;
    bool found;

    type = operand(y, 1);
    wr16(script_position_kept, (u16)(y + 2));
    wr8(field_scratch_word, type);

    object = rd8(leader_object);
    found = false;
    if (!(object & NOBODY)) {
        u8 character = rd8(object_kind + object);
        u8 leaving = rd8(field_scratch_word);

        c = character >= leaving;
        found = character == leaving;
    }
    if (found) {
        wr8(object_type + object, TYPE_NOT_WITH_US);
        other = rd8(second_member_object);
        if (!(other & NOBODY)) {
            wr8(object_type + other, TYPE_LEADER);
            other = rd8(third_member_object);
            if (!(other & NOBODY)) {
                wr8(object_type + other, TYPE_SECOND);
            }
        }
        wr8(leader_object, rd8(second_member_object));
        wr8(second_member_object, rd8(third_member_object));
        wr8(third_member_object, NOBODY);
        FieldMoveUpSecondPalette();
        last_x = FieldMoveUpThirdPalette();
    } else {
        object = rd8(second_member_object);
        found = true;
        if (!(object & NOBODY)) {
            u8 character = rd8(object_kind + object);
            u8 leaving = rd8(field_scratch_word);

            c = character >= leaving;
            found = character == leaving;
            if (found) {
                wr8(object_type + object, TYPE_NOT_WITH_US);
                other = rd8(third_member_object);
                if (!(other & NOBODY)) {
                    wr8(object_type + other, TYPE_SECOND);
                }
            }
        }
        if (found) {
            wr8(second_member_object, rd8(third_member_object));
            wr8(third_member_object, NOBODY);
            last_x = FieldMoveUpThirdPalette();
        } else {
            last_x = LO(object);
            object = rd8(third_member_object);
            if (!(object & NOBODY)) {
                u8 character = rd8(object_kind + object);
                u8 leaving = rd8(field_scratch_word);

                c = character >= leaving;
                last_x = LO(object);
                if (character == leaving) {
                    wr8(object_type + object, TYPE_NOT_WITH_US);
                    set8(third_member_object, NOBODY);
                }
            }
        }
    }

    r = MenuFieldHelperEntry(SERVICE_LEAVE_PARTY, last_x, rd8(field_scratch_word));
    return (struct r_x16_y8_c){ rd16(script_position_kept), r.y, c };
}

/*
 * @routine C0:39E1 FieldMoveUpSecondPalette
 * WHAT IT DOES: The colours of the party's second member become those of the leader.
 * HOW: Copies a palette of 16 colours down by one, in the colours as they are meant to be.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldMoveUpSecondPalette(void)
{
    move_up(object_colours + 158, object_colours + 190, 32);
}

/*
 * @routine C0:39F4 FieldMoveUpThirdPalette
 * WHAT IT DOES: The colours of the party's third member become those of the second.
 * HOW: Copies a palette of 16 colours down by one, in the colours as they are meant to be.
 * WAITS: no.
 * Entry: nothing. Exit: x = the low byte of the address after the last byte copied, which is 0.
 */
u8 FieldMoveUpThirdPalette(void)
{
    move_up(object_colours + 190, object_colours + 222, 32);
    return 0;
}

/* One place of the party in which the character may be: true if it was there, and the place is empty now. */
static bool take_out(u32 place, u32 listed, bool *c)
{
    u16 object = rd8(place);
    u8 character, leaving;

    if (object & NOBODY) {
        return false;
    }
    character = rd8(object_kind + object);
    leaving = rd8(field_scratch_word);
    *c = character >= leaving;
    if (character != leaving) {
        return false;
    }
    wr8(object_type + object, TYPE_NOT_WITH_US);
    wr8(place, NOBODY);
    wr8(listed, NOBODY);
    return true;
}

/*
 * @routine C0:3A07 EventDropFromParty
 * WHAT IT DOES: Event command $D6: a character is taken out of the party on the field, and nobody moves up.
 * HOW: Empties the character's place, both in the field's list of objects and in the list of who is in the
 * party.
 * WAITS: no.
 * Entry: y = the command, carry goes on. Exit: x = the next command, carry as the last compare left it, or
 * as it came in.
 */
struct r_x16_c EventDropFromParty(u16 y, bool c)
{
    u8 leaving = operand(y, 1);

    wr16(script_position_kept, (u16)(y + 2));
    wr8(field_scratch_word, leaving);
    if (!take_out(leader_object, party_members, &c) && !take_out(second_member_object, party_members + 1,
        &c)) {
        (void)take_out(third_member_object, party_members + 2, &c);
    }
    return (struct r_x16_c){ rd16(script_position_kept), c };
}

/*
 * @routine C0:3A68 EventEquip
 * WHAT IT DOES: Event command $D5: gives a character a piece of equipment to wear.
 * HOW: A service of the menu bank gets the character and the item.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
 */
struct r_x16_y8 EventEquip(u16 y)
{
    u8 character = operand(y, 1);
    u8 item = operand(y, 2);
    struct r_a16_x8_y8 r;

    wr16(script_position_kept, (u16)(y + 3));
    r = MenuFieldHelperEntry(SERVICE_EQUIP, item, character);
    return (struct r_x16_y8){ rd16(script_position_kept), r.y };
}
