/* The Dactyl the leader rides on the world map: standing, taking off, hovering, flying from tile to
 * tile and landing; and the object that goes along with it. The Dactyls' status byte: bits 0 and 1
 * count who is up, bit 5 calls the other two down, bit 6 says they are under way, bit 7 that the
 * party has them. */
#include "ct.h"

enum { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3, NO_WAY = 0xFF };
enum { COMING_DOWN = 0x20, UNDER_WAY = 0x40 };
enum { DACTYL_STANDS = 1, DACTYL_HOVERS = 3, DACTYL_LANDS = 5 };
enum { MAIN_WALK = 1, MAIN_MENU = 5, MAIN_WORLD_PICTURE = 6 };
enum { ON_GROUND = 0x24, FLAPPING = 0x29 };

/* The speeds of the object in all directions are nothing. */
static void stop_moving(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
}

/* The object's place is where the tiles are looked up. */
static void look_from(u16 slot)
{
    wr16(world_look_x, rd16(world_object_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
}

/* The party looks the way the Dactyl does. */
static void party_looks_along(u16 slot)
{
    u8 rest = rd8(party_way) & 0xFC;

    wr8(party_way, rest | rd8(world_object_way + slot));
}

/*
 * @routine C2:4CC5 WorldDactylRun
 * WHAT IT DOES: The leader's Dactyl, once a frame.
 * HOW: The object's state picks the handler: start, stand, take off, hover, fly, land.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldDactylRun(u16 x)
{
    return WorldDactylState((u8)(rd8(world_object_state + x) << 1));
}

/*
 * @routine C2:4CDA WorldDactylStart
 * WHAT IT DOES: Puts the leader's Dactyl on the map as it was left: standing on the ground, or
 * hovering with the party up.
 * HOW: The status picks the case, and with it the picture, the sprite's attributes and whether the
 * drawing takes a height into account.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldDactylStart(void)
{
    u16 slot = rd16(world_current_object);

    wr16(world_object_x + slot, rd16(world_dactyl_x));
    wr16(world_object_y + slot, rd16(world_dactyl_y));
    wr16(world_object_x_fraction + slot, 0);
    wr16(world_object_y_fraction + slot, 0);
    wr16(world_object_tiles + slot, 0);
    wr8(world_object_way + slot, DOWN);
    wr8(world_object_old_way + slot, DOWN);
    if ((rd8(world_dactyl_status) & UNDER_WAY) == 0) {
        inc8(world_object_state + slot);
        wr8(world_object_look + slot, 0xA8);
        wr8(world_dactyl_is_up, 0);
        WorldSetPicture(ON_GROUND);
    } else {
        wr8(world_object_state + slot, DACTYL_HOVERS);
        wr8(world_object_look + slot, 0xB8);
        wr8(world_dactyl_is_up, 1);
        WorldSetPicture(rd8(world_dactyl_pictures + DOWN));
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:4D37 WorldDactylStand
 * WHAT IT DOES: The Dactyl stands on the ground until the party is up; then it takes off.
 * HOW: The means of travel says when everybody is up. The tiles below are looked up, and it rises half
 * a pixel a frame; the first step is done at once.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldDactylStand(void)
{
    enum { BY_DACTYL = 3 };
    u16 slot;

    if (rd8(world_travel_by) != BY_DACTYL) {
        WorldPictureScript();
        return false;
    }
    set8(world_dactyl_status, UNDER_WAY);
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    look_from(slot);
    slot = WorldTilesAtPlace();
    wr16(world_object_y_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed + slot, 0xFFFF);
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_frames + slot, 0);
    WorldSetPicture(FLAPPING);
    return WorldDactylTakeOff();
}

/*
 * @routine C2:4D79 WorldDactylTakeOff
 * WHAT IT DOES: The Dactyl rises for 48 frames and then hovers.
 * HOW: After 8 frames it is drawn in front of what stands on the ground. When it is up, its place goes
 * back to the tile it hovers over, 24 pixels down, and the drawing takes the height into account
 * from here on.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldDactylTakeOff(void)
{
    enum { RISE_FRAMES = 0x30, HEIGHT = 24, IN_AIR = 0x25 };
    u16 slot = rd16(world_current_object);

    if (rd8(world_object_frames + slot) == 8) {
        wr8(world_object_look + slot, 0xB8);
    }
    if (rd8(world_object_frames + slot) < RISE_FRAMES) {
        WorldMoveObject();
        WorldWrapPlace();
        WorldPictureScript();
        return false;
    }
    inc8(world_object_state + slot);
    wr8(world_dactyl_is_up, 1);
    wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) + HEIGHT));
    stop_moving(slot);
    wr16(world_object_frames + slot, 0);
    slot = WorldSetPicture(IN_AIR).x;
    party_looks_along(slot);
    return WorldDactylHover();
}

/* The Dactyl comes down if there is room, and says whether it does. Six tiles must be open, the two
   above must not have an exit or an event, the Epoch must not stand there, and a last test of the
   world's helpers must pass. It then sinks from 24 pixels up, looking down. */
static bool dactyl_lands(u16 slot)
{
    enum { CLOSED = 0x0707, DACTYL_BOX = 0x494E, CODE_BANK = 0xC2, HEIGHT = 24 };
    u16 tiles = rd16(world_object_tiles_above + slot);

    tiles |= rd16(world_object_member_or_tiles + slot);
    tiles |= rd16(world_object_x_distance_or_tiles + slot);
    if ((tiles & CLOSED) != 0 || WorldTileIsMarked()) {
        return false;
    }
    wr16(world_look_x, rd16(world_dactyl_x));
    wr16(world_look_y_or_script_wait, rd16(world_dactyl_y));
    wr16(world_object_tiles, DACTYL_BOX);
    wr8(world_object_x_fraction, CODE_BANK);
    if (WorldEpochIsHere()) {
        return false;
    }
    slot = rd16(world_current_object);
    wr16(world_argument_1, rd16(world_object_x + slot) >> 3);
    wr16(world_argument_2, rd16(world_object_y + slot) >> 3);
    wr8(world_object_state, 0);
    wr8(world_object_frames, 0x34);
    wr8(world_sprite_x_or_work_word, 0);
    wr8(world_try_x, 0x0E);
    WorldWhereToBox();
    if (rd8(world_try_y) == 0) {
        return false;
    }
    slot = rd16(world_current_object);
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed + slot, 0);
    wr16(world_object_frames + slot, 0);
    wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) - HEIGHT));
    slot = WorldSetPicture(FLAPPING).x;
    wr8(world_object_way + slot, DOWN);
    party_looks_along(slot);
    wr8(world_dactyl_is_up, 0);
    set8(world_dactyl_status, COMING_DOWN);
    wr8(world_object_state + slot, DACTYL_LANDS);
    return true;
}

/* The pad, but for the button that lands: the way to fly, or NO_WAY. A button that leads elsewhere
   changes the main loop's state. */
static u8 dactyl_orders(void)
{
    enum { MENU = 0x0040, WORLD_PICTURE = 0x0004 };
    enum { PAD_UP = 0x0800, PAD_DOWN = 0x0400, PAD_LEFT = 0x0200, PAD_RIGHT = 0x0100 };
    u16 pad = rd16(world_pad);

    if ((pad & MENU) != 0) {
        wr8(world_main_state, MAIN_MENU);
        return NO_WAY;
    }
    if ((pad & WORLD_PICTURE) != 0) {
        wr8(world_main_state, MAIN_WORLD_PICTURE);
        return NO_WAY;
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
    return (pad & PAD_RIGHT) != 0 ? RIGHT : NO_WAY;
}

/* Two pixels a frame that way; on a turn, the picture for it, and the party looks along. */
static void dactyl_sets_out(u16 way)
{
    u16 slot, speeds, now;

    wr16(world_look_x, way);
    slot = rd16(world_current_object);
    speeds = (u16)(way << 2);
    wr16(world_object_x_speed + slot, rd16(world_dactyl_speeds + speeds));
    wr16(world_object_y_speed + slot, rd16(world_dactyl_speeds + 2 + speeds));
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    now = rd16(world_look_x);
    if (LO(now) != rd8(world_object_way + slot)) {
        wr8(world_object_way + slot, LO(now));
        party_looks_along(slot);
        WorldSetPicture(rd8(world_dactyl_pictures + now));
    }
}

/* Even a Dactyl cannot fly over such a tile: bits 0 and 1 are both set. */
static bool closed_to_all(u32 tile)
{
    return (rd8(tile) & 0x03) == 0x03;
}

/*
 * @routine C2:4DCF WorldDactylHover
 * WHAT IT DOES: The Dactyl hovers over a tile and the pad is read: land, menu, picture of the world, or
 * fly one way.
 * HOW: Only while the main loop is in its usual state. A landing that is not possible lets the other
 * buttons count. For flying, a list gives two pixels a frame for each way, and the target tile is
 * worked out and looked up; where the way is closed even for flying, the Dactyl only turns. A free
 * way runs on into the flying state in the same frame.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldDactylHover(void)
{
    enum { LAND = 0x0080 };
    u16 slot, pad;
    u8 way;

    if (rd8(world_main_state) != MAIN_WALK) {
        WorldPictureScript();
        return false;
    }
    slot = rd16(world_current_object);
    pad = rd16(world_pad);
    if (pad == 0 || ((pad & LAND) != 0 && dactyl_lands(slot))) {
        WorldPictureScript();
        return false;
    }
    way = dactyl_orders();
    if (way == NO_WAY) {
        WorldPictureScript();
        return false;
    }
    dactyl_sets_out(way);
    WorldTargetNextTile();
    slot = WorldTargetWrap();
    wr16(world_look_x, rd16(world_object_target_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_target_y + slot));
    slot = WorldTilesAtPlace();
    if (closed_to_all(world_object_tiles_above + slot) || closed_to_all(world_layer_2_x_high + slot)
        || closed_to_all(world_object_member_or_tiles + slot) ||
        closed_to_all(world_layer_3_x_high + slot)) {
        stop_moving(slot);
        look_from(slot);
        WorldTilesAtPlace();
        WorldPictureScript();
        return false;
    }
    wr8(world_step_flag, 0);
    inc8(world_object_state + slot);
    return WorldDactylFly();
}

/*
 * @routine C2:4F7E WorldDactylFly
 * WHAT IT DOES: The Dactyl flies towards the next tile, and the map scrolls along.
 * HOW: Moves by the speed, scrolls the two layers across and down, and keeps the Dactyl's place. On
 * the target tile it hovers again.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldDactylFly(void)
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
    wr16(world_dactyl_x, rd16(world_object_x + slot));
    wr16(world_dactyl_y, rd16(world_object_y + slot));
    place = rd16(world_object_x + slot);
    if (place == rd16(world_object_target_x + slot)) {
        place = rd16(world_object_y + slot);
        if (place == rd16(world_object_target_y + slot)) {
            wr16(world_object_state + slot, DACTYL_HOVERS);
        }
    }
    return false;
}

/*
 * @routine C2:4FEB WorldDactylLand
 * WHAT IT DOES: The Dactyl sinks to the ground for 49 frames and stands there.
 * HOW: After 32 frames it is drawn among what stands on the ground. At the end it is no longer under
 * way, the call to the other two is taken back, and it gets the picture for the ground.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldDactylLand(void)
{
    enum { NEAR_GROUND = 0x20, SINK_FRAMES = 0x31 };
    u16 slot = rd16(world_current_object);

    if (rd8(world_object_frames + slot) == NEAR_GROUND) {
        wr8(world_object_look + slot, 0xA8);
    }
    if (rd8(world_object_frames + slot) < SINK_FRAMES) {
        WorldMoveObject();
        WorldWrapPlace();
        WorldPictureScript();
        return false;
    }
    clear8(world_dactyl_status, UNDER_WAY);
    clear8(world_dactyl_status, COMING_DOWN);
    wr8(world_object_state + slot, DACTYL_STANDS);
    slot = WorldSetPicture(ON_GROUND).x;
    stop_moving(slot);
    wr16(world_object_frames + slot, 0);
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:504B WorldDactylShadowRun
 * WHAT IT DOES: The object that goes along with the leader's Dactyl, once a frame.
 * HOW: The object's state picks the handler: start, go along.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldDactylShadowRun(u16 x)
{
    u8 index = (u8)(rd8(world_object_state + x) << 1);

    return WorldDactylShadowState(index, index);
}

/*
 * @routine C2:5058 WorldDactylShadowStart
 * WHAT IT DOES: Sets the object up that goes along with the leader's Dactyl.
 * HOW: Sets the sprite's attributes and goes straight on to the next state.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldDactylShadowStart(u16 a)
{
    u16 slot = rd16(world_current_object);

    inc8(world_object_state + slot);
    wr8(world_object_look + slot, 0xB0);
    wr8(world_object_tiles + slot, 0);
    wr8(world_object_tiles_high + slot, 0);
    return WorldDactylShadowFollow(a);
}

/*
 * @routine C2:5068 WorldDactylShadowFollow
 * WHAT IT DOES: The object stays with the leader's Dactyl: 24 pixels above it with one picture while it
 * is on the ground, 24 pixels below it with another while it is in the air.
 * HOW: The sign that the Dactyl is up picks a pair from a list: how far down, and the picture.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldDactylShadowFollow(u16 a)
{
    u16 slot = rd16(world_current_object);
    u16 pair = W(HI(a), rd8(world_dactyl_is_up) << 2);
    u16 down = rd16(world_dactyl_shadow_places + pair);

    wr16(world_object_y + slot, (u16)(down + rd16(world_dactyl_y)));
    wr16(world_object_x + slot, rd16(world_dactyl_x));
    WorldSetPicture(LO(rd16(world_dactyl_shadow_places + 2 + pair)));
    WorldPictureScript();
    return false;
}
