/* The objects that go along with the two Dactyls of the followers on the world map, one each: above
 * them on the ground, below them in the air. */
#include "ct.h"

enum { COMING_DOWN = 0x20, UNDER_WAY = 0x40 };
enum { SHADOW_WAITS = 1, SHADOW_IN_AIR = 3, SHADOW_SINKS = 4 };
enum { ON_GROUND = 0x4E, IN_AIR = 0x1F };

/* The speeds of the object in all directions are nothing. */
static void stop_moving(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
}

/*
 * @routine C2:5494 WorldWingShadowRun
 * WHAT IT DOES: The object that goes along with a follower's Dactyl, once a frame.
 * HOW: The object's state picks the handler: start, wait on the ground, take off, go along, sink.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldWingShadowRun(u16 x)
{
    return WorldWingShadowState((u8)(rd8(world_object_state + x) << 1));
}

/*
 * @routine C2:54A7 WorldWingShadowStart
 * WHAT IT DOES: Puts the object on the map: 48 pixels below its Dactyl if that is in the air, else 24
 * pixels above the leader's Dactyl, where all three stand.
 * HOW: The Dactyls' status picks the case, and with it the picture. On the ground it goes straight on
 * to the waiting state.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingShadowStart(void)
{
    u16 slot = rd16(world_current_object);

    wr8(world_object_look + slot, 0xB0);
    if ((rd8(world_dactyl_status) & UNDER_WAY) != 0) {
        wr8(world_object_state + slot, SHADOW_IN_AIR);
        slot = WorldSetPicture(IN_AIR).x;
        if (rd16(world_object_member_or_tiles + slot) == 1) {
            wr16(world_object_x + slot, rd16(world_first_wing_x));
            wr16(world_object_y + slot, (u16)(rd16(world_first_wing_y) + 48));
        } else {
            wr16(world_object_x + slot, rd16(world_second_wing_x));
            wr16(world_object_y + slot, (u16)(rd16(world_second_wing_y) + 48));
        }
        wr16(world_object_tiles + slot, 0);
        return false;
    }
    inc8(world_object_state + slot);
    wr16(world_object_x + slot, rd16(world_dactyl_x));
    wr16(world_object_y + slot, (u16)(rd16(world_dactyl_y) - 24));
    wr16(world_object_tiles + slot, 0);
    WorldSetPicture(ON_GROUND);
    return WorldWingShadowStand();
}

/*
 * @routine C2:550E WorldWingShadowStand
 * WHAT IT DOES: The object waits on the ground until the party is up on the Dactyls; then it sets out
 * with its own.
 * HOW: The means of travel says when everybody is up. It goes half a pixel a frame to the right with
 * the first and to the left with the second, and half a pixel up; the first step is done at once.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingShadowStand(void)
{
    enum { BY_DACTYL = 3 };
    u16 slot;
    u8 which;

    if (rd8(world_travel_by) != BY_DACTYL) {
        return false;
    }
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    wr8(world_object_frames + slot, 0);
    which = rd8(world_object_member_or_tiles + slot);
    wr16(world_object_x_speed + slot, which == 1 ? 0 : 0xFFFF);
    wr16(world_object_x_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed + slot, 0xFFFF);
    return WorldWingShadowTakeOff();
}

/*
 * @routine C2:5542 WorldWingShadowTakeOff
 * WHAT IT DOES: The object goes along with its rising Dactyl for 48 frames.
 * HOW: Moves by the speed. When the Dactyl is up, the object is put 48 pixels down and gets its picture
 * for the air, and goes straight on to the next state.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingShadowTakeOff(void)
{
    enum { RISE_FRAMES = 0x30 };
    u16 slot = rd16(world_current_object);

    if (rd8(world_object_frames + slot) < RISE_FRAMES) {
        WorldMoveObject();
        WorldWrapPlace();
        WorldPictureScript();
        return false;
    }
    inc8(world_object_state + slot);
    wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) + 48));
    WorldSetPicture(IN_AIR);
    return WorldWingShadowFollow();
}

/*
 * @routine C2:556D WorldWingShadowFollow
 * WHAT IT DOES: The object stays 24 pixels below its Dactyl in the air. When the Dactyls are called
 * down, it leaves for the ground: 24 pixels above the leader's Dactyl.
 * HOW: The place its Dactyl noted is read each frame and brought back onto the map. For coming down,
 * the speed is what gets there in 48 frames.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingShadowFollow(void)
{
    u16 slot = rd16(world_current_object);
    u16 across, down;

    if ((rd8(world_dactyl_status) & COMING_DOWN) != 0) {
        wr8(world_object_state + slot, SHADOW_SINKS);
        wr8(world_object_frames + slot, 0);
        wr16(world_object_target_x + slot, rd16(world_dactyl_x));
        wr16(world_object_target_y + slot, (u16)(rd16(world_dactyl_y) - 24));
        wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) - 48));
        WorldObjectSpeedFor48Frames();
        WorldSetPicture(ON_GROUND);
        WorldPictureScript();
        return false;
    }
    if (rd8(world_object_member_or_tiles + slot) == 1) {
        across = rd16(world_first_wing_x);
        down = rd16(world_first_wing_y);
    } else {
        across = rd16(world_second_wing_x);
        down = rd16(world_second_wing_y);
    }
    wr16(world_object_x + slot, across);
    wr16(world_object_y + slot, (u16)(down + 24));
    WorldWrapPlace();
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:55D1 WorldWingShadowSink
 * WHAT IT DOES: The object goes to its place on the ground for 49 frames, and waits there.
 * HOW: Moves by the speed set before, which is then taken off.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingShadowSink(void)
{
    enum { SINK_FRAMES = 0x31 };
    u16 slot = rd16(world_current_object);

    if (rd8(world_object_frames + slot) < SINK_FRAMES) {
        WorldMoveObject();
        WorldWrapPlace();
        WorldPictureScript();
        return false;
    }
    wr8(world_object_state + slot, SHADOW_WAITS);
    wr16(world_object_x_fraction + slot, 0);
    wr16(world_object_y_fraction + slot, 0);
    stop_moving(slot);
    WorldPictureScript();
    return false;
}
