/* Event commands that send the three members of the party to places of their own and bring them together
   again. */
#include "ct.h"

enum {
    NOBODY = 0x80,              /* top bit: that place in the party is empty */
    LEVEL_BYTES = 0x80,         /* the saved script positions of all objects at one level */
    GATHER_SCRIPT = 0x16FF,     /* the game's own scripts, as offsets into the script: walk to the leader */
    LEADER_SCRIPT = 0x171F,     /* and one for each member: walk to a tile, then turn */
    SECOND_SCRIPT = 0x173F,
    THIRD_SCRIPT = 0x175F,
    GATHER_UNDER_WAY = 0x01,
    ALL_STARTED = 4,            /* counts from here on mean that the members sent out were all started */
    ALL_ARRIVED = 3
};

/*
 * A member's script gives way to one of the game's own, at the most urgent level; its position is kept
 * for the level it was at. Entry: the member's object and the place that holds it.
 */
static void start_own_script(u16 object, u32 member, u16 script)
{
    u16 slot, at;

    wr8(WRMPYA, rd8(object_script_level + object));
    wr8(WRMPYB, LEVEL_BYTES);
    slot = rd16(RDMPYL);
    slot = (u16)(slot + rd16(member));
    wr16(field_scratch_word, slot);
    at = rd16(object_script_position + object);
    wr16(saved_script_positions + rd16(field_scratch_word), at);
    object = rd16(member);
    wr16(object_script_position + object, script);
    object = LO(object);
    wr8(object_script_level + object, 0);
    wr8(object_command_under_way + object, 0);
    wr8(object_steps_left + object, 0);
    wr8(object_script_countdown + object, 0);
}

/*
 * Fills in where a member walks to and how it turns. The command has a byte for each direction; the two top
 * bits together say which way the member faces afterwards. tile is the place of the two coordinates in the
 * member's script, and the facing lies three bytes after its start.
 */
static void set_goal(u16 at, u32 tile)
{
    u8 value, facing;

    value = rd8(script_data + at);
    wr8(field_scratch_count, value);
    wr8(tile, value & 0x7F);
    value = rd8(script_data + (u16)(at + 1));
    wr8(field_scratch_row, value);
    wr8(tile + 1, value & 0x7F);
    facing = (rd8(field_scratch_count) & 0x80) ? 2 : 0;
    if (rd8(field_scratch_row) & 0x80) {
        facing++;
    }
    wr8(tile + 3, facing);
}

/* The followers' trail begins anew at the leader: the newest entry is emptied and both followers are set to
   it. */
static void restart_trail(void)
{
    u8 entry = rd8(trail_leader_place);

    wr8(trail_second_place, entry);
    wr8(trail_third_place, entry);
    wr8(trail_steps_x + entry, 0);
    wr8(trail_steps_x + entry, 0);
    wr8(trail_speeds_x + entry, 0);
    wr8(trail_speeds_x + entry, 0);
    wr8(trail_ground_marks + entry, 0);
}

/* A member still on its way runs its script at level 0. */
static bool still_walking(u32 member)
{
    u8 object = rd8(member);

    return !(object & NOBODY) && rd8(object_script_level + object) == 0;
}

/*
 * @routine C0:326C EventSendParty
 * WHAT IT DOES: Event command $D9: the leader and the followers walk to a tile each and turn the way they
 * are told.
 * HOW: The first time it fills in the game's own three walking scripts and starts them for those members
 * there are; a counter then says that the walk has begun, 3 for one member, 2 for two, 1 for three. Each
 * arrival counts one up. From 4 on the command empties the followers' trail and goes on once nobody is at
 * the most urgent level any longer. The original writes the trail's zeros twice, as if for words.
 * WAITS: for the members, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again or the next one, y = y's low byte; carry clear.
 */
struct r_x16_y8_c EventSendParty(u16 y)
{
    const struct r_x16_y8_c again = { y, (u8)y, false };
    u8 state, member;

    wr16(script_position_kept, y);
    state = rd8(party_sending);
    if (state != 0) {
        if (state < ALL_STARTED) {
            return again;
        }
        restart_trail();
        if (still_walking(leader_object) || still_walking(second_member_object)
            || still_walking(third_member_object)) {
            return again;
        }
        wr8(party_sending, 0);
        y = (u16)(y + 7);
        return (struct r_x16_y8_c){ y, (u8)y, false };
    }

    wr8(player_control, 0);
    start_own_script(rd16(leader_object), leader_object, LEADER_SCRIPT);
    set_goal((u16)(rd16(script_position_kept) + 1), leader_walk_goal);
    member = rd8(second_member_object);
    if (member & NOBODY) {
        state = 3;
    } else {
        start_own_script(member, second_member_object, SECOND_SCRIPT);
        set_goal((u16)(rd16(script_position_kept) + 3), second_walk_goal);
        member = rd8(third_member_object);
        if (member & NOBODY) {
            state = 2;
        } else {
            start_own_script(member, third_member_object, THIRD_SCRIPT);
            set_goal((u16)(rd16(script_position_kept) + 5), third_walk_goal);
            state = 1;
        }
    }
    wr8(party_sending, state);
    return (struct r_x16_y8_c){ rd16(script_position_kept), (u8)y, false };
}

/*
 * @routine C0:345A EventGatherParty
 * WHAT IT DOES: Event command $DA: the followers walk to the leader, and follow again from there.
 * HOW: Both get the game's own script for walking to the leader. A counter starts at 1 for two followers
 * and 2 for one; each arrival counts one up, and at 3 the trail is emptied and the script goes on. A
 * party of one has nothing to do.
 * WAITS: for the followers, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set (clear if
 * there is no follower).
 */
struct r_x16_c EventGatherParty(u16 y)
{
    u8 member;
    u16 at;

    wr16(script_position_kept, y);
    if (rd8(second_member_object) & NOBODY) {
        return (struct r_x16_c){ (u16)(y + 1), false };
    }
    if (rd8(field_state_switches) & GATHER_UNDER_WAY) {
        if (rd8(party_gathering) < ALL_ARRIVED) {
            return (struct r_x16_c){ y, false };
        }
        clear8(field_state_switches, GATHER_UNDER_WAY);
        restart_trail();
        return (struct r_x16_c){ (u16)(rd16(script_position_kept) + 1), true };
    }

    wr16(field_scratch_c3, y);
    start_own_script(rd8(second_member_object), second_member_object, GATHER_SCRIPT);
    at = rd16(field_scratch_c3);
    member = rd8(third_member_object);
    if (member & NOBODY) {
        wr8(party_gathering, 2);
        at = rd16(script_position_kept);
    } else {
        wr16(field_scratch_c3, at);
        start_own_script(member, third_member_object, GATHER_SCRIPT);
        at = rd16(field_scratch_c3);
        wr8(party_gathering, 1);
    }
    set8(field_state_switches, GATHER_UNDER_WAY);
    return (struct r_x16_c){ at, false };
}
