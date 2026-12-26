/* Getting on and off the Epoch and the Dactyls: the object that watches for it and counts who is aboard. */
#include "ct.h"

/* How the party travels, at $027E. */
enum { ON_FOOT = 0, IN_EPOCH = 2, ON_DACTYLS = 3, GETTING_ON = 4, GETTING_OFF = 5 };

/* Which craft it is about, at $028F; 0 for none. */
enum { CRAFT_EPOCH = 2, CRAFT_DACTYLS = 3 };

/* A craft's flags, at $0294 and $029E: it is there, it carries the party, how many are aboard. */
enum { CRAFT_THERE = 0x80, CRAFT_IN_USE = 0x40, CRAFT_ABOARD = 0x03 };

/* The button for choosing, among those just pressed. */
enum { BUTTON_A = 0x0080 };

/* The world where the Dactyls are. */
enum { DACTYL_WORLD = 0x1F3 };

/* How far a person and a craft reach to each side, in this bank. */
enum { BOX_PERSON = 0x324C, BOX_EPOCH = 0x3254, BOX_DACTYLS = 0x325C, ENGINE_BANK = 0xC2 };

/*
 * @routine C2:309E WorldTravelRun
 * WHAT IT DOES: The routine of the object that watches for getting on and off, once a frame.
 * HOW: Only in the main loop's two walking states, and while no script leads the party. How the
 * party travels is noted, so the others can see it change, and picks one of six routines.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldTravelRun(void)
{
    u8 main_state = rd8(world_main_state);
    u16 index;

    if (main_state != 1 && main_state != 0) {
        return false;
    }
    if (rd8(world_guidance) != 0) {
        return false;
    }
    wr8(world_travel_by_before, rd8(world_travel_by));
    index = (u8)(rd8(world_travel_by) << 1);
    return WorldTravelBy(index, index);
}

/* Does the leader, set as the first thing, touch a craft? */
static bool leader_touches(u32 craft_x, u32 craft_y, u16 box)
{
    wr16(world_other_x, rd16(craft_x));
    wr16(world_other_y_or_animation_wait, rd16(craft_y));
    wr16(world_tile_kinds_pointer, box);
    wr8(world_tile_kinds_bank, ENGINE_BANK);
    return WorldThingsTouch();
}

/* No exit and no place counts any more, and no name is shown. */
static void forget_places(void)
{
    wr8(world_place_name, 0);
    wr8(world_place_name_again, 0);
    wr16(world_exit_found, 0xFFFF);
    wr16(world_event_found, 0xFFFF);
    wr16(world_mark_found, 0xFFFF);
    wr8(world_found_signs, 0);
    wr8(world_place_signs, 0);
}

/* The Epoch is in this world and the leader touches it. */
static bool leader_at_epoch(void)
{
    u16 world;

    if (!(rd8(world_epoch_status) & CRAFT_THERE)) {
        return false;
    }
    world = rd16(place_number) & 0x1FF;
    if (world != rd16(world_of_epoch)) {
        return false;
    }
    return leader_touches(world_epoch_x, world_epoch_y, BOX_EPOCH);
}

/* The Dactyls are there, this is their world, and the leader touches them. */
static bool leader_at_dactyls(void)
{
    if (!(rd8(world_dactyl_status) & CRAFT_THERE)) {
        return false;
    }
    if (rd16(place_number) != DACTYL_WORLD) {
        return false;
    }
    return leader_touches(world_dactyl_x, world_dactyl_y, BOX_DACTYLS);
}

/*
 * @routine C2:30CD WorldTravelOnFoot
 * WHAT IT DOES: On foot: if the button is pressed beside the Epoch or the Dactyls, the party gets
 * on.
 * HOW: The Epoch has to be in this world, and the leader's box has to touch it. At one point
 * of the story ($D2) a script is started instead. The Dactyls are looked at after that, only in
 * their own world.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldTravelOnFoot(void)
{
    enum { MAIN_LED_BY_SCRIPT = 7, STORY_EPOCH_SCENE = 0xD2, SCRIPT_EPOCH_SCENE = 0x31A8 };

    if (!(rd16(world_pad) & BUTTON_A)) {
        return false;
    }
    wr16(world_look_x, rd16(world_walker_places));
    wr16(world_look_y_or_script_wait, rd16(world_walker_places + 2));
    wr16(world_object_tiles, BOX_PERSON);
    wr8(world_object_x_fraction, ENGINE_BANK);
    if (leader_at_epoch()) {
        if (rd8(world_story_point) == STORY_EPOCH_SCENE) {
            wr8(world_main_state, MAIN_LED_BY_SCRIPT);
            (void)WorldStartScript(ENGINE_BANK, SCRIPT_EPOCH_SCENE);
            return false;
        }
        wr8(world_craft_kind, CRAFT_EPOCH);
        wr8(world_travel_by, GETTING_ON);
        forget_places();
        return false;
    }
    if (leader_at_dactyls()) {
        forget_places();
        wr8(world_craft_kind, CRAFT_DACTYLS);
        wr8(world_travel_by, GETTING_ON);
    }
    return false;
}

/*
 * @routine C2:31B2 WorldTravelNothing
 * WHAT IT DOES: A way to travel (1) that nothing has to be done for.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldTravelNothing(void)
{
    return false;
}

/*
 * @routine C2:31B4 WorldTravelInEpoch
 * WHAT IT DOES: In the Epoch: once it no longer carries the party, everybody gets off.
 * HOW: Looks at the flag in the Epoch's own byte.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldTravelInEpoch(void)
{
    if (!(rd8(world_epoch_status) & CRAFT_IN_USE)) {
        wr8(world_travel_by, GETTING_OFF);
    }
    return false;
}

/*
 * @routine C2:31C2 WorldTravelOnDactyls
 * WHAT IT DOES: On the Dactyls: once they no longer carry the party, everybody gets off.
 * HOW: Looks at the flag in the Dactyls' own byte.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldTravelOnDactyls(void)
{
    if (!(rd8(world_dactyl_status) & CRAFT_IN_USE)) {
        wr8(world_travel_by, GETTING_OFF);
    }
    return false;
}

/* The craft's place in a table of routines. The high byte is what A's happened to be. */
static u16 craft_index(u16 a)
{
    u8 craft = rd8(world_craft_kind);

    return W(HI(a), craft << 1);
}

/*
 * @routine C2:31D0 WorldTravelGettingOn
 * WHAT IT DOES: While the party gets on: counts its members and goes on by the craft.
 * HOW: An empty place in the party has the top bit set. The number goes to $00.
 * WAITS: no.
 * Entry: a, whose high byte (0 in the game) joins the index. Exit: carry clear: the object
 * stays.
 */
bool WorldTravelGettingOn(u16 a)
{
    static const u32 members[3] = { party_members, party_members + 1, party_members + 2 };
    int i;

    wr8(world_argument_1, 0);
    for (i = 0; i < 3; i++) {
        if (!(rd8(members[i]) & 0x80)) {
            inc8(world_argument_1);
        }
    }
    return WorldGettingOnKind(craft_index(a));
}

/*
 * @routine C2:31FA WorldGettingOnNothing
 * WHAT IT DOES: Getting on with no craft named: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldGettingOnNothing(void)
{
    return false;
}

/* Is everybody aboard? The party's number is at $00. */
static bool all_aboard(u32 craft_flags)
{
    u8 aboard = rd8(craft_flags) & CRAFT_ABOARD;

    return aboard == rd8(world_argument_1);
}

/*
 * @routine C2:31FC WorldGettingOnEpoch
 * WHAT IT DOES: Once all members have reached the Epoch, the party travels in it.
 * HOW: The Epoch's byte holds how many are aboard.
 * WAITS: no.
 * Entry: the party's number at $00. Exit: carry clear: the object stays.
 */
bool WorldGettingOnEpoch(void)
{
    if (all_aboard(world_epoch_status)) {
        wr8(world_travel_by, IN_EPOCH);
    }
    return false;
}

/*
 * @routine C2:320C WorldGettingOnDactyls
 * WHAT IT DOES: Once all members have reached the Dactyls, the party travels on them.
 * HOW: The Dactyls' byte holds how many are aboard.
 * WAITS: no.
 * Entry: the party's number at $00. Exit: carry clear: the object stays.
 */
bool WorldGettingOnDactyls(void)
{
    if (all_aboard(world_dactyl_status)) {
        wr8(world_travel_by, ON_DACTYLS);
    }
    return false;
}

/*
 * @routine C2:321C WorldTravelGettingOff
 * WHAT IT DOES: While the party gets off: goes on by the craft.
 * HOW: The craft picks one of four routines.
 * WAITS: no.
 * Entry: a, whose high byte (0 in the game) joins the index. Exit: carry clear: the object
 * stays.
 */
bool WorldTravelGettingOff(u16 a)
{
    return WorldGettingOffKind(craft_index(a));
}

/*
 * @routine C2:322C WorldGettingOffNothing
 * WHAT IT DOES: Getting off with no craft named: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldGettingOffNothing(void)
{
    return false;
}

/* When nobody is aboard any more the party is on foot, and no craft is meant. */
static void on_foot_when_empty(u32 craft_flags)
{
    if ((rd8(craft_flags) & CRAFT_ABOARD) == 0) {
        wr8(world_travel_by, ON_FOOT);
        wr8(world_craft_kind, 0);
    }
}

/*
 * @routine C2:322E WorldGettingOffEpoch
 * WHAT IT DOES: Once all members have left the Epoch, the party is on foot again.
 * HOW: The Epoch's byte holds how many are aboard.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldGettingOffEpoch(void)
{
    on_foot_when_empty(world_epoch_status);
    return false;
}

/*
 * @routine C2:323D WorldGettingOffDactyls
 * WHAT IT DOES: Once all members have left the Dactyls, the party is on foot again.
 * HOW: The Dactyls' byte holds how many are aboard.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldGettingOffDactyls(void)
{
    on_foot_when_empty(world_dactyl_status);
    return false;
}
