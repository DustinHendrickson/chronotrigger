/* The Epoch's second object on the world map, which goes along with it on the ground and in the
 * air, and the watch for a place under the Epoch that can be visited from the air. */
#include "ct.h"

enum { IN_TIME = 0x10, CAN_FLY = 0x20 };

/*
 * @routine C2:495E WorldEpochShadowRun
 * WHAT IT DOES: The object that goes along with the Epoch, once a frame.
 * HOW: The object's state picks the handler: start, go along.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry set: the object ends.
 */
bool WorldEpochShadowRun(u16 x)
{
    return WorldEpochShadowState((u8)(rd8(world_object_state + x) << 1));
}

/*
 * @routine C2:496B WorldEpochShadowStart
 * WHAT IT DOES: Sets the object up that goes along with the Epoch, or ends it at once where the Epoch
 * is not in this world.
 * HOW: The world's number is compared with the one the Epoch was left in. Goes straight on to the
 * next state.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry set: the object ends.
 */
bool WorldEpochShadowStart(void)
{
    u16 world = rd16(place_number) & 0x01FF;
    u16 slot;

    if (world != rd16(world_of_epoch)) {
        return true;
    }
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    wr8(world_object_look + slot, 0xB0);
    wr8(world_object_tiles + slot, 0);
    wr8(world_object_tiles_high + slot, 0);
    return WorldEpochShadowFollow();
}

/*
 * @routine C2:498C WorldEpochShadowFollow
 * WHAT IT DOES: The object stays with the Epoch: 24 pixels below it with one picture while it is in
 * the air, 24 pixels above it with another while it is on the ground or has no wings.
 * HOW: The Epoch's place and the sign that it is up in the air are read each frame.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochShadowFollow(void)
{
    enum { ON_GROUND = 0x4E, IN_AIR = 0x1F, HEIGHT = 24 };
    u16 slot;

    if ((rd8(world_epoch_status) & CAN_FLY) != 0 && rd8(world_epoch_is_up) != 0) {
        slot = WorldSetPicture(IN_AIR).x;
        wr16(world_object_x + slot, rd16(world_epoch_x));
        wr16(world_object_y + slot, (u16)(rd16(world_epoch_y) + HEIGHT));
    } else {
        slot = WorldSetPicture(ON_GROUND).x;
        wr16(world_object_x + slot, rd16(world_epoch_x));
        wr16(world_object_y + slot, (u16)(rd16(world_epoch_y) - HEIGHT));
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:49CF WorldEpochPlaceWatch
 * WHAT IT DOES: Watches whether the Epoch, with the party in it, is over the one place that can be
 * visited from the air. If so, the place's name comes up and the button for landing leads there.
 * HOW: The boxes of the Epoch and of the place, 8 pixels to all sides, are tested against each other
 * each frame. The sign in the Epoch's status, the name's number and the sign that a marked place is
 * near go on and off together.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldEpochPlaceWatch(void)
{
    enum { BY_EPOCH = 2, PLACE_BELOW = 0x08, PLACE_NAME = 0x4C, MARKED = 0x02 };
    enum { CODE_BANK = 0xC2, EPOCH_BOX = 0x4946, PLACE_BOX = 0x4956 };

    if (rd8(world_travel_by) != BY_EPOCH || (rd8(world_epoch_status) & IN_TIME) != 0) {
        return false;
    }
    wr16(world_look_x, rd16(world_epoch_x));
    wr16(world_look_y_or_script_wait, rd16(world_epoch_y));
    wr16(world_object_tiles, EPOCH_BOX);
    wr8(world_object_x_fraction, CODE_BANK);
    wr16(world_other_x, rd16(world_air_place_x));
    wr16(world_other_y_or_animation_wait, rd16(world_air_place_y));
    wr16(world_tile_kinds_pointer, PLACE_BOX);
    wr8(world_tile_kinds_bank, CODE_BANK);
    if (WorldThingsTouch()) {
        set8(world_epoch_status, PLACE_BELOW);
        wr8(world_place_name, PLACE_NAME);
        set8(world_place_signs, MARKED);
    } else {
        clear8(world_epoch_status, PLACE_BELOW);
        wr8(world_place_name, 0);
        clear8(world_place_signs, MARKED);
    }
    return false;
}
