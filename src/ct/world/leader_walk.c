/* The party's leader on the world map: walking by the pad, standing still, and being led by a
 * script. The leader is an object with a slot of its own; its state picks what is done each frame. */
#include "ct.h"

enum { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3, WALKING = 0x80, STANDING = 0xFF };
enum { MAIN_WALK = 1, MAIN_ENTER = 3, MAIN_MENU = 5, MAIN_WORLD_PICTURE = 6, MAIN_EXCHANGE = 9 };
enum { LEADER_STANDS = 1 };

/* The speeds of the object in all directions are nothing. */
static void stop_moving(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
}

/* The leader's standing picture, for the way the leader looks. */
static void show_leader_standing(void)
{
    wr8(world_argument_1, rd8(party_members));
    WorldWalkerShowStanding();
}

/*
 * @routine C2:3404 WorldLeaderRun
 * WHAT IT DOES: The leader's object, once a frame: does what suits who has the pad now (the leader
 * on foot, the Epoch, a Dactyl, or somebody getting on or off).
 * HOW: Nothing without a leader in the party. When the means of travel or the kind of guidance has
 * just changed, the state starts over at 0. The means of travel picks the handler.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderRun(void)
{
    u16 slot;
    u8 now, index;

    if ((rd8(party_members) & 0x80) != 0) {
        return false;
    }
    slot = rd16(world_current_object);
    now = rd8(world_travel_by);
    if (now != rd8(world_travel_by_before)) {
        wr8(world_object_state + slot, 0);
    }
    now = rd8(world_guidance);
    if (now != rd8(world_guidance_before)) {
        wr8(world_object_state + slot, 0);
    }
    index = (u8)(rd8(world_travel_by) << 1);
    return WorldLeaderByTravel(index, index);
}

/*
 * @routine C2:3439 WorldLeaderOnFoot
 * WHAT IT DOES: The leader on foot, by the pad or by a script.
 * HOW: While the main loop is on its way elsewhere only the picture goes on. Otherwise eight handlers
 * times the kind of guidance (0 the pad, 1 a script), plus the object's state, pick the handler.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldLeaderOnFoot(u16 a)
{
    u8 main_state = rd8(world_main_state);
    u8 state, index;
    bool carry;

    if (main_state != MAIN_WALK && main_state != 0) {
        WorldPictureScript();
        return false;
    }
    wr8(world_argument_1, (u8)(rd8(world_guidance) << 3));
    state = rd8(world_object_state + rd16(world_current_object));
    carry = (state & 0x80) != 0;
    index = add8((u8)(state << 1), rd8(world_argument_1), &carry);
    return WorldLeaderFootState(W(HI(a), index));
}

/*
 * @routine C2:346D WorldLeaderInEpoch
 * WHAT IT DOES: The leader is in the Epoch: the party's place is the Epoch's place.
 * HOW: Copies the place, x and y.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderInEpoch(void)
{
    wr16(world_walker_places, rd16(world_epoch_x));
    wr16(world_walker_places + 2, rd16(world_epoch_y));
    return WorldLeaderNothing();
}

/*
 * @routine C2:3479 WorldLeaderNothing
 * WHAT IT DOES: Nothing this frame.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderNothing(void)
{
    return false;
}

/*
 * @routine C2:347B WorldLeaderOnDactyl
 * WHAT IT DOES: The leader rides a Dactyl: the party's place is the Dactyl's place.
 * HOW: Copies the place, x and y.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderOnDactyl(void)
{
    wr16(world_walker_places, rd16(world_dactyl_x));
    wr16(world_walker_places + 2, rd16(world_dactyl_y));
    return false;
}

/*
 * @routine C2:34F8 WorldLeaderFootStart
 * WHAT IT DOES: Puts the leader on the map, on foot, at the party's place.
 * HOW: Sets the sprite's attributes (another set in one of the worlds), the place, no speed and the
 * way to look, fills the trail the followers walk in with this one place, shows the standing
 * picture and looks at the tiles underfoot. On a marked tile the search for exits and events is
 * called for. Goes straight on to the standing state.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderFootStart(void)
{
    enum { WORLD_FIVE = 0x01F5, LOOK_AND_MARKED = 0x03 };
    u16 slot = rd16(world_current_object);

    inc8(world_object_state + slot);
    wr8(world_object_look + slot, rd16(place_number) != WORLD_FIVE ? 0xA8 : 0xB8);
    wr16(world_object_tiles + slot, 0);
    wr16(world_object_x + slot, rd16(world_walker_places));
    wr16(world_object_y + slot, rd16(world_walker_places + 2));
    stop_moving(slot);
    WorldPartyTileFromPlace();
    wr8(world_object_foot_or_limit + slot, 0);
    wr8(world_object_way + slot, rd8(party_way) & 0x03);
    wr8(world_trail_at, 0);
    WorldTrailFill();
    wr16(world_argument_1, rd16(party_members));
    WorldWalkerShowStanding();
    slot = rd16(world_current_object);
    wr16(world_look_x, rd16(world_object_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
    WorldTilesAtPlace();
    if (WorldTileIsMarked()) {
        set8(world_place_signs, LOOK_AND_MARKED);
    }
    return WorldLeaderStand();
}

/* The pad, for a leader who stands: the way to walk, or STANDING. A button that leads elsewhere
   changes the main loop's state, and the leader stands. */
static u8 leader_orders(void)
{
    enum { ENTER = 0x0080, MENU = 0x0040, WORLD_PICTURE = 0x0004, EXCHANGE = 0x0001 };
    enum { PAD_UP = 0x0800, PAD_DOWN = 0x0400, PAD_LEFT = 0x0200, PAD_RIGHT = 0x0100 };
    enum { MEMBERS_CAN_CHANGE = 0x49 };
    u16 pad = rd16(world_pad);

    if (pad == 0) {
        return STANDING;
    }
    if ((pad & ENTER) != 0 && (rd16(world_exit_found) & 0x8000) == 0) {
        wr8(world_main_state, MAIN_ENTER);
        return STANDING;
    }
    pad = rd16(world_pad);
    if ((pad & MENU) != 0) {
        wr8(world_main_state, MAIN_MENU);
        return STANDING;
    }
    if ((pad & EXCHANGE) != 0 && rd8(story_progress) >= MEMBERS_CAN_CHANGE) {
        wr8(world_main_state, MAIN_EXCHANGE);
        return STANDING;
    }
    pad = rd16(world_pad);
    if ((pad & WORLD_PICTURE) != 0) {
        wr8(world_main_state, MAIN_WORLD_PICTURE);
        return STANDING;
    }
    if ((pad & PAD_UP) != 0) {
        return UP;
    }
    if ((pad & PAD_DOWN) != 0) {
        return DOWN;
    }
    if ((pad & PAD_LEFT) != 0) {
        return LEFT;
    }
    return (pad & PAD_RIGHT) != 0 ? RIGHT : STANDING;
}

/* The leader stands. After four seconds a waiting picture comes on and stays. */
static void leader_idles(u16 slot)
{
    enum { LONG_WAIT = 0xF0, WAITING_ON = 0xFE, WAITING_PICTURE = 0xA2 };
    u8 frames;

    wr8(world_object_way + slot, rd8(world_object_way + slot) & 0x7F);
    inc8(world_idle_frames);
    frames = rd8(world_idle_frames);
    if (frames < LONG_WAIT) {
        show_leader_standing();
        return;
    }
    if (frames != 0xFF) {
        WorldSetPicture(WAITING_PICTURE);
    }
    wr8(world_idle_frames, WAITING_ON);
}

/* One pixel a frame that way, and the walking picture if the leader did not walk that way already. */
static void leader_sets_out(u16 slot, u8 way)
{
    u16 speed = (way == UP || way == LEFT) ? 0xFFFF : 0x0001;

    if (way == UP || way == DOWN) {
        wr16(world_object_y_speed + slot, speed);
        wr16(world_object_x_speed + slot, 0);
    } else {
        wr16(world_object_x_speed + slot, speed);
        wr16(world_object_y_speed + slot, 0);
    }
    if ((rd8(world_object_way + slot) & 0x7F) != way || (rd8(world_object_way + slot) & WALKING) == 0) {
        wr8(world_object_way + slot, way | WALKING);
        wr8(world_argument_1, rd8(party_members));
        WorldWalkerShowWalking();
    }
}

/*
 * @routine C2:3567 WorldLeaderStand
 * WHAT IT DOES: The leader stands on a tile and the pad is read: a direction sets out for the next
 * tile, a button enters the place, opens a menu or shows the picture of the world.
 * HOW: Entering needs an exit underfoot; the screen for changing members needs the story to have
 * come far enough. For a step, the target is one tile of 8 pixels on, wrapped at the map's edges, and
 * the four tiles there must be free: if not, the leader only turns that way. When no key is held a
 * counter runs, and after 240 frames a waiting picture is shown. A free step runs on into the
 * walking state in the same frame.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderStand(void)
{
    struct r_x16_c blocked;
    u16 slot;
    u8 way;

    if (rd8(world_main_state) != MAIN_WALK) {
        WorldPictureScript();
        return false;
    }
    slot = rd16(world_current_object);
    way = leader_orders();
    if (way == STANDING) {
        leader_idles(slot);
        WorldPictureScript();
        return false;
    }
    leader_sets_out(slot, way);
    wr8(world_idle_frames, 0);
    WorldTargetNextTile();
    slot = WorldTargetWrap();
    wr16(world_look_x, rd16(world_object_target_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_target_y + slot));
    WorldTilesAtPlace();
    blocked = WorldTileBlocksWalking();
    slot = blocked.x;
    if (blocked.c) {
        wr8(world_object_way + slot, rd8(world_object_way + slot) & 0x7F);
        stop_moving(slot);
        wr16(world_look_x, rd16(world_object_x + slot));
        wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
        WorldTilesAtPlace();
        show_leader_standing();
        WorldPictureScript();
        return false;
    }
    wr8(world_step_flag, 0);
    inc8(world_object_state + slot);
    return WorldLeaderStep();
}

/*
 * @routine C2:36ED WorldLeaderStep
 * WHAT IT DOES: The leader walks towards the next tile, and the map scrolls along.
 * HOW: Moves by the speed, scrolls the two layers across and down, and keeps the place for the party
 * and for the followers. On the target tile the place goes into the trail and the leader stands
 * again; on a marked tile the search for exits and events is called for, else the mark is off.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderStep(void)
{
    enum { MARKED = 0x02, LOOK_AND_MARKED = 0x03 };
    u16 slot, place;

    WorldMoveObject();
    slot = WorldWrapPlace().x;
    wr8(world_argument_2, rd8(world_object_x_speed + slot));
    wr8(world_argument_1, 1);
    WorldScrollAcross();
    wr8(world_argument_1, 2);
    WorldScrollAcross();
    slot = rd16(world_current_object);
    wr8(world_argument_2, rd8(world_object_y_speed + slot));
    wr8(world_argument_1, 1);
    WorldScrollUpOrDown();
    wr8(world_argument_1, 2);
    WorldScrollUpOrDown();
    slot = rd16(world_current_object);
    wr16(world_moved_x, rd16(world_object_x_speed + slot));
    wr16(world_moved_y, rd16(world_object_y_speed + slot));
    slot = WorldPictureScript();
    wr16(world_walker_places, rd16(world_object_x + slot));
    wr16(world_walker_places + 2, rd16(world_object_y + slot));
    WorldPartyTileFromPlace();
    place = rd16(world_object_x + slot);
    if (place != rd16(world_object_target_x + slot)) {
        return false;
    }
    place = rd16(world_object_y + slot);
    if (place != rd16(world_object_target_y + slot)) {
        return false;
    }
    WorldTrailAdd(slot);
    wr8(world_object_state + slot, LEADER_STANDS);
    if (WorldTileIsMarked()) {
        set8(world_place_signs, LOOK_AND_MARKED);
    } else {
        clear8(world_place_signs, MARKED);
    }
    return false;
}

/*
 * @routine C2:3772 WorldLeaderScriptStart
 * WHAT IT DOES: A script leads the leader: once it has named the leader's own script, that starts.
 * HOW: Until an address is given nothing happens. It then becomes the object's script, runs its first
 * steps at once, and the tiles underfoot are looked at.
 * WAITS: no; asks again each frame until there is an address.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderScriptStart(void)
{
    enum { SCRIPT_BANK = 0x7F };
    u16 slot = rd16(world_current_object);
    u16 script = rd16(world_walker_scripts);

    if (script == 0) {
        return false;
    }
    wr16(world_object_script + slot, script);
    wr8(world_object_script_bank + slot, SCRIPT_BANK);
    wr8(world_look_y_or_script_wait + slot, 0);
    inc8(world_object_state + slot);
    WorldRunScript();
    slot = rd16(world_current_object);
    wr16(world_look_x, rd16(world_object_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
    WorldTilesAtPlace();
    return false;
}

/*
 * @routine C2:37A1 WorldLeaderScriptRun
 * WHAT IT DOES: The leader's script goes on, and the party's place goes with the leader.
 * HOW: Runs the script for this frame; at its end the state goes on to one that does nothing.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderScriptRun(void)
{
    u16 slot;

    if (WorldRunScript().c) {
        slot = rd16(world_current_object);
        inc8(world_object_state + slot);
    }
    slot = rd16(world_current_object);
    wr16(world_walker_places, rd16(world_object_x + slot));
    wr16(world_walker_places + 2, rd16(world_object_y + slot));
    return false;
}

/*
 * @routine C2:37BB WorldLeaderScriptDone
 * WHAT IT DOES: The leader's script is over: nothing until the party is given back.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderScriptDone(void)
{
    return false;
}
