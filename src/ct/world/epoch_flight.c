/* The Epoch on the world map: standing, taking off, hovering, flying from tile to tile and coming
 * down. The Epoch is an object with a slot of its own; its state picks what is done each frame.
 * Its status byte: bits 0 and 1 count who is aboard, bit 2 says a visit has been asked for, bit 3
 * that there is a place to visit under it, bit 4 that it travels through time, bit 5 that it can
 * fly, bit 6 that it is under way, bit 7 that it is in the world at all. */
#include "ct.h"

enum { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3 };
enum { VISIT_ASKED = 0x04, PLACE_BELOW = 0x08, IN_TIME = 0x10, CAN_FLY = 0x20, UNDER_WAY = 0x40 };
enum { EPOCH_STANDS = 0, EPOCH_HOVERS = 3, EPOCH_LANDS = 5, EPOCH_GOES_IN_TIME = 6, EPOCH_COMES = 7 };
enum { MAIN_WALK = 1, MAIN_MENU = 5, MAIN_WORLD_PICTURE = 6, MAIN_SCENE = 7, MAIN_TIME_TRAVEL = 8 };
enum { SCRIPT_BANK = 0xC2 };

/* The object's place is where the tiles are looked up. */
static void look_from(u16 slot)
{
    wr16(world_look_x, rd16(world_object_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
}

/* The speeds of the object in all directions are nothing. */
static void stop_moving(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
}

/* The party looks the way the Epoch does. */
static void party_looks_along(u16 slot)
{
    u8 rest = rd8(party_way) & 0xFC;

    wr8(party_way, rest | rd8(world_object_way + slot));
}

/*
 * @routine C2:42DD WorldEpochRun
 * WHAT IT DOES: The Epoch's object, once a frame.
 * HOW: The object's state picks the handler: start, stand, take off, hover, fly, land, go through
 * time, arrive, wait for the party to get off.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldEpochRun(u16 x)
{
    return WorldEpochState((u8)(rd8(world_object_state + x) << 1));
}

/*
 * @routine C2:42F8 WorldEpochStart
 * WHAT IT DOES: Puts the Epoch on the map as it was left: standing on the ground, hovering with the
 * party aboard, or arriving from another time.
 * HOW: The status picks the case. On the ground it has a picture with or without wings. In the air
 * it looks the party's way and the tiles below are looked up. On arrival the sound program gets
 * an order and a script of the world's own code bank leads the Epoch in.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochStart(void)
{
    enum { ARRIVAL_SCRIPT = 0x4B8C, SOUND_ORDER = 0x86 };
    enum { GROUND_WINGS = 0x18, GROUND_PLAIN = 0x2D };
    u16 slot = rd16(world_current_object);
    u8 way;

    wr16(world_object_x + slot, rd16(world_epoch_x));
    wr16(world_object_y + slot, rd16(world_epoch_y));
    wr16(world_object_x_fraction + slot, 0);
    wr16(world_object_y_fraction + slot, 0);
    wr16(world_object_tiles + slot, 0);
    if ((rd8(world_epoch_status) & UNDER_WAY) == 0) {
        inc8(world_object_state + slot);
        wr8(world_object_look + slot, 0xA0);
        wr8(world_object_way + slot, DOWN);
        wr8(world_object_old_way + slot, DOWN);
        wr8(world_epoch_is_up, 0);
        WorldSetPicture((rd8(world_epoch_status) & CAN_FLY) != 0 ? GROUND_WINGS : GROUND_PLAIN);
        WorldPictureScript();
        return false;
    }
    if ((rd8(world_epoch_status) & IN_TIME) == 0) {
        wr8(world_object_state + slot, EPOCH_HOVERS);
        wr8(world_object_look + slot, 0xB0);
        way = rd8(party_way) & 0x03;
        wr8(world_object_way + slot, way);
        wr8(world_object_old_way + slot, way);
        wr8(world_epoch_is_up, 1);
        clear8(world_epoch_status, PLACE_BELOW | VISIT_ASKED);
        WorldEpochShowWay();
        look_from(rd16(world_current_object));
        WorldTilesAtPlace();
        WorldTilesBelowPlace();
        WorldPictureScript();
        return false;
    }
    wr8(world_sound_order, SOUND_ORDER);
    wr8(world_sound_order_song, 0);
    wr8(world_sound_order_volume, 0);
    wr8(world_sound_order_rank, 0);
    WorldOrderSound();
    wr8(world_object_state + slot, EPOCH_COMES);
    wr8(world_object_look + slot, 0xB0);
    way = rd8(party_way) & 0x03;
    wr8(world_object_way + slot, way);
    wr8(world_object_old_way + slot, way);
    clear8(world_epoch_status, PLACE_BELOW | VISIT_ASKED);
    wr8(world_epoch_is_up, 1);
    wr16(world_object_script + slot, ARRIVAL_SCRIPT);
    wr8(world_object_script_bank + slot, SCRIPT_BANK);
    wr8(world_look_y_or_script_wait + slot, 0);
    return false;
}

/*
 * @routine C2:43CB WorldEpochStand
 * WHAT IT DOES: The Epoch stands on the ground until the party is aboard. Then it takes off, or, if it
 * cannot fly yet, goes to the screen for travelling through time.
 * HOW: The means of travel says when everybody is in. For taking off, the Epoch's music starts, the
 * tiles below are looked up, and it rises half a pixel a frame for 48 frames; the first is done at
 * once.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochStand(void)
{
    enum { BY_EPOCH = 2, TAKING_OFF = 0x19, RISE_FRAMES = 0x30 };
    u16 slot;

    if (rd8(world_travel_by) != BY_EPOCH) {
        WorldPictureScript();
        return false;
    }
    set8(world_epoch_status, UNDER_WAY);
    if ((rd8(world_epoch_status) & CAN_FLY) == 0) {
        set8(world_epoch_status, IN_TIME);
        wr8(world_main_state, MAIN_TIME_TRAVEL);
        slot = rd16(world_current_object);
        wr8(world_object_state + slot, EPOCH_GOES_IN_TIME);
        wr16(world_chosen_time, 0);
        return WorldEpochDrawOnly();
    }
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    WorldEpochMusic();
    look_from(slot);
    WorldTilesAtPlace();
    slot = WorldTilesBelowPlace();
    wr16(world_object_y_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed + slot, 0xFFFF);
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_frames + slot, 0);
    wr8(world_object_foot_or_limit + slot, RISE_FRAMES);
    WorldSetPicture(TAKING_OFF);
    return WorldEpochTakeOff();
}

/*
 * @routine C2:443C WorldEpochTakeOff
 * WHAT IT DOES: The Epoch rises and then hovers. At one point of the story it does not get that far:
 * a scene starts instead.
 * HOW: After 8 frames it is drawn in front of what stands on the ground. When it is up, its place
 * goes back to the tile it hovers over, 24 pixels down, and the drawing takes the height into
 * account from here on. At the story's one point, a script of the world's own code bank starts,
 * once, and the main loop waits for it.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochTakeOff(void)
{
    enum { STORY_POINT = 0xD3, TAKE_OFF_SCENE = 0x4A9B, HEIGHT = 24 };
    u16 slot = rd16(world_current_object);
    u8 frames;

    if (rd8(world_object_frames + slot) == 8) {
        wr8(world_object_look + slot, 0xB0);
    }
    frames = rd8(world_object_frames + slot);
    if (frames < rd8(world_object_foot_or_limit + slot)) {
        WorldMoveObject();
        WorldWrapPlace();
        WorldPictureScript();
        return false;
    }
    if (rd8(world_story_point) == STORY_POINT) {
        if (rd8(world_main_state) == MAIN_WALK) {
            wr8(world_main_state, MAIN_SCENE);
            WorldStartScript(SCRIPT_BANK, TAKE_OFF_SCENE);
            WorldPictureScript();
        }
        return false;
    }
    inc8(world_object_state + slot);
    slot = WorldEpochShowWay().x;
    WorldEpochMusic();
    wr8(world_epoch_is_up, 1);
    wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) + HEIGHT));
    stop_moving(slot);
    wr16(world_object_frames + slot, 0);
    party_looks_along(slot);
    return WorldEpochHover();
}

/*
 * @routine C2:44B7 WorldEpochHover
 * WHAT IT DOES: The Epoch hovers over a tile and the pad is read.
 * HOW: Only while the main loop is in its usual state. The button for landing is looked at first;
 * the rest is the orders' business.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochHover(void)
{
    enum { LAND = 0x0080 };
    u16 slot, pad;

    if (rd8(world_main_state) != MAIN_WALK) {
        return WorldEpochDrawOnly();
    }
    slot = rd16(world_current_object);
    pad = rd16(world_pad);
    if (pad == 0) {
        return WorldEpochDrawOnly();
    }
    if ((pad & LAND) != 0) {
        return WorldEpochLandOrVisit(slot);
    }
    return WorldEpochOrders();
}

/*
 * @routine C2:44CC WorldEpochOrders
 * WHAT IT DOES: Does what the pad asks of the hovering Epoch: travel through time, the menu, the
 * picture of the world, or flying one way.
 * HOW: One button after the other is tested; the first that is held counts.
 * The code would crash with an 8-bit accumulator. A landing that is refused because Dactyls stand
 * there seems to come here that way, but the test it comes from always leaves 16 bits then.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochOrders(void)
{
    enum { TIME_TRAVEL = 0x0001, WORLD_PICTURE = 0x0004, MENU = 0x0040 };
    enum { PAD_UP = 0x0800, PAD_DOWN = 0x0400, PAD_LEFT = 0x0200, PAD_RIGHT = 0x0100 };
    u16 slot = rd16(world_current_object);
    u16 pad = rd16(world_pad);

    if ((pad & TIME_TRAVEL) != 0) {
        return WorldEpochAskTimeTravel();
    }
    if ((pad & MENU) != 0) {
        return WorldEpochAskMenu();
    }
    if ((pad & WORLD_PICTURE) != 0) {
        return WorldEpochAskWorldPicture();
    }
    if ((pad & PAD_UP) != 0) {
        return WorldEpochFlyUp(slot);
    }
    if ((pad & PAD_DOWN) != 0) {
        return WorldEpochFlyDown(slot);
    }
    if ((pad & PAD_LEFT) != 0) {
        return WorldEpochFlyLeft(slot);
    }
    if ((pad & PAD_RIGHT) != 0) {
        return WorldEpochFlyRight(slot);
    }
    return WorldEpochDrawOnly();
}

/*
 * @routine C2:4509 WorldEpochDrawOnly
 * WHAT IT DOES: The Epoch's picture goes on; nothing else happens this frame.
 * HOW: Runs the object's animation.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochDrawOnly(void)
{
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:4510 WorldEpochLandOrVisit
 * WHAT IT DOES: The Epoch lands, or, over a place that can be visited from the air, the party goes
 * there.
 * HOW: Over such a place a script of the world's own code bank starts, once. Landing needs six tiles
 * that nothing marks as closed, no Dactyls there, and a last test of the world's helpers to pass;
 * otherwise the other buttons are looked at. The Epoch then sinks from 24 pixels up, half a pixel a
 * frame for 49 frames, looking down, and the world's music comes back.
 * WAITS: no.
 * Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
 */
bool WorldEpochLandOrVisit(u16 x)
{
    enum { VISIT_SCENE = 0x4C8F, EPOCH_BOX = 0x4946, CLOSED = 0x0707 };
    enum { LANDING = 0x1A, SINK_FRAMES = 0x31, HEIGHT = 24 };
    u8 status = rd8(world_epoch_status);
    u16 slot, tiles;

    if ((status & PLACE_BELOW) != 0) {
        if ((status & VISIT_ASKED) != 0) {
            return WorldEpochDrawOnly();
        }
        wr8(world_main_state, MAIN_SCENE);
        set8(world_epoch_status, VISIT_ASKED);
        WorldStartScript(SCRIPT_BANK, VISIT_SCENE);
        return WorldEpochDrawOnly();
    }
    tiles = rd16(world_object_tiles_above + x);
    tiles |= rd16(world_object_member_or_tiles + x);
    tiles |= rd16(world_object_x_distance_or_tiles + x);
    if ((tiles & CLOSED) != 0) {
        return WorldEpochOrders();
    }
    wr16(world_look_x, rd16(world_epoch_x));
    wr16(world_look_y_or_script_wait, rd16(world_epoch_y));
    wr16(world_object_tiles, EPOCH_BOX);
    wr8(world_object_x_fraction, SCRIPT_BANK);
    if (WorldDactylsAreHere()) {
        return WorldEpochOrders();
    }
    if (WorldEpochMayNotLand()) {
        return WorldEpochOrders();
    }
    slot = rd16(world_current_object);
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed + slot, 0);
    wr16(world_object_frames + slot, 0);
    wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) - HEIGHT));
    wr8(world_object_way + slot, DOWN);
    party_looks_along(slot);
    wr8(world_object_foot_or_limit + slot, SINK_FRAMES);
    WorldSetPicture(LANDING);
    wr8(world_epoch_is_up, 0);
    WorldOrderPictureSong();
    slot = rd16(world_current_object);
    wr8(world_object_state + slot, EPOCH_LANDS);
    return WorldEpochDrawOnly();
}

/*
 * @routine C2:45B3 WorldEpochAskWorldPicture
 * WHAT IT DOES: The picture of the whole world is asked for from the Epoch.
 * HOW: Sets the main loop's state.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldEpochAskWorldPicture(void)
{
    wr8(world_main_state, MAIN_WORLD_PICTURE);
    return WorldEpochDrawOnly();
}

/*
 * @routine C2:45BD WorldEpochAskMenu
 * WHAT IT DOES: The menu is asked for from the Epoch.
 * HOW: Sets the main loop's state.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldEpochAskMenu(void)
{
    wr8(world_main_state, MAIN_MENU);
    return WorldEpochDrawOnly();
}

/*
 * @routine C2:45C7 WorldEpochAskTimeTravel
 * WHAT IT DOES: The screen for travelling through time is asked for from the Epoch.
 * HOW: Marks the Epoch as travelling, with no world chosen yet, and sets the main loop's state.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochAskTimeTravel(void)
{
    u16 slot;

    set8(world_epoch_status, IN_TIME);
    wr8(world_main_state, MAIN_TIME_TRAVEL);
    slot = rd16(world_current_object);
    wr8(world_object_state + slot, EPOCH_GOES_IN_TIME);
    wr16(world_chosen_time, 0);
    return WorldEpochDrawOnly();
}

/* The Epoch looks another way; the way it looked is kept beside it. */
static void turn_to(u16 slot, u8 way)
{
    wr8(world_object_old_way + slot, rd8(world_object_way + slot));
    wr8(world_object_way + slot, way);
}

/*
 * @routine C2:45E3 WorldEpochFlyUp
 * WHAT IT DOES: The Epoch flies up the map.
 * HOW: Turns it and sets out.
 * WAITS: no.
 * Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
 */
bool WorldEpochFlyUp(u16 x)
{
    turn_to(x, UP);
    return WorldEpochSetOut();
}

/*
 * @routine C2:45F2 WorldEpochFlyDown
 * WHAT IT DOES: The Epoch flies down the map.
 * HOW: Turns it and sets out.
 * WAITS: no.
 * Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
 */
bool WorldEpochFlyDown(u16 x)
{
    turn_to(x, DOWN);
    return WorldEpochSetOut();
}

/*
 * @routine C2:4601 WorldEpochFlyLeft
 * WHAT IT DOES: The Epoch flies to the left.
 * HOW: Turns it and sets out.
 * WAITS: no.
 * Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
 */
bool WorldEpochFlyLeft(u16 x)
{
    turn_to(x, LEFT);
    return WorldEpochSetOut();
}

/*
 * @routine C2:4610 WorldEpochFlyRight
 * WHAT IT DOES: The Epoch flies to the right.
 * HOW: Turns it and sets out.
 * WAITS: no.
 * Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
 */
bool WorldEpochFlyRight(u16 x)
{
    turn_to(x, RIGHT);
    return WorldEpochSetOut();
}

/*
 * @routine C2:461D WorldEpochSetOut
 * WHAT IT DOES: The Epoch sets out for the next tile the way it looks.
 * HOW: A list gives two pixels a frame for each of the four ways. If it has turned, it gets the
 * picture for that way and the party looks along. The target tile is worked out and the tiles there
 * are looked up for a later landing. The first step is done at once.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochSetOut(void)
{
    u16 slot = rd16(world_current_object);
    u16 speeds = (u8)(rd8(world_object_way + slot) << 2);
    u8 way;

    wr16(world_object_x_speed + slot, rd16(world_epoch_speeds + speeds));
    wr16(world_object_y_speed + slot, rd16(world_epoch_speeds + 2 + speeds));
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    way = rd8(world_object_way + slot);
    if (way != rd8(world_object_old_way + slot)) {
        party_looks_along(slot);
        WorldEpochShowWay();
    }
    WorldTargetNextTile();
    slot = WorldTargetWrap();
    wr16(world_look_x, rd16(world_object_target_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_target_y + slot));
    WorldTilesAtPlace();
    slot = WorldTilesBelowPlace();
    wr8(world_step_flag, 0);
    inc8(world_object_state + slot);
    return WorldEpochFly();
}

/*
 * @routine C2:4675 WorldEpochFly
 * WHAT IT DOES: The Epoch flies towards the next tile, and the map scrolls along.
 * HOW: Moves by the speed, scrolls the two layers across and down, and keeps the Epoch's place. On the
 * target tile it hovers again.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochFly(void)
{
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
    wr16(world_epoch_x, rd16(world_object_x + slot));
    wr16(world_epoch_y, rd16(world_object_y + slot));
    place = rd16(world_object_x + slot);
    if (place == rd16(world_object_target_x + slot)) {
        place = rd16(world_object_y + slot);
        if (place == rd16(world_object_target_y + slot)) {
            wr16(world_object_state + slot, EPOCH_HOVERS);
        }
    }
    return false;
}

/*
 * @routine C2:46E2 WorldEpochLand
 * WHAT IT DOES: The Epoch sinks to the ground and stands there.
 * HOW: After 32 frames it is drawn among what stands on the ground. When its frames are over it is no
 * longer under way, gets the picture for the ground, and its object starts over.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochLand(void)
{
    enum { NEAR_GROUND = 0x20, GROUND_WINGS = 0x18 };
    u16 slot = rd16(world_current_object);
    u8 frames;

    if (rd8(world_object_frames + slot) == NEAR_GROUND) {
        wr8(world_object_look + slot, 0xA0);
    }
    frames = rd8(world_object_frames + slot);
    if (frames < rd8(world_object_foot_or_limit + slot)) {
        WorldMoveObject();
        WorldWrapPlace();
        WorldPictureScript();
        return false;
    }
    clear8(world_epoch_status, UNDER_WAY);
    wr8(world_object_state + slot, EPOCH_STANDS);
    slot = WorldSetPicture(GROUND_WINGS).x;
    stop_moving(slot);
    wr16(world_object_frames + slot, 0);
    WorldPictureScript();
    return false;
}
