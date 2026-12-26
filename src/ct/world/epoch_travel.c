/* The Epoch going to another time and coming out of it, and what its flying needs besides: its
 * pictures, its music, the tiles under it, and whether another craft stands in the way. */
#include "ct.h"

enum { IN_TIME = 0x10, CAN_FLY = 0x20, UNDER_WAY = 0x40 };
enum { EPOCH_STANDS = 0, EPOCH_HOVERS = 3, EPOCH_COMES = 7, EPOCH_WAITS_EXIT = 8 };
enum { GROUND_PLAIN = 0x2D, CODE_BANK = 0xC2, DOWN = 1 };

/* The object does not move, and its count of frames starts over. */
static void hold_still(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
    wr16(world_object_frames + slot, 0);
}

/* The party will come out of the Epoch on this tile of the place it goes to. */
static void party_arrives_at(u16 tile)
{
    wr16(party_tile_x, tile);
    wr8(party_way, DOWN);
    wr8(story_byte_epoch_arrival, 0);
}

/*
 * @routine C2:4728 WorldEpochLeaveInTime
 * WHAT IT DOES: The Epoch waits for the screen for travelling through time to be left, and then does
 * what was chosen there: go away to another time, or stay.
 * HOW: The chosen world's number is 0 while there is none, and negative for staying: the Epoch then
 * hovers again, or, without wings, stands and lets the party out. For a journey it is led away by a
 * script of the world's own code bank. Some worlds are not world maps for it: two of them lead to
 * a place with a fixed tile, one of these to another place for an Epoch with wings, and a third
 * does so only without wings and leaves a mark in the story's flags. Anywhere else it comes out over
 * the same tile.
 * In that third case the original has lost the object's slot and takes the Epoch's place from
 * other memory; the journey sets the place anew. After an Epoch without wings has been told to stay
 * the last flag is cleared with a 16-bit write, so the byte after it is cleared too.
 * WAITS: no; looks again each frame until something is chosen.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochLeaveInTime(void)
{
    enum { LEAVING_SCRIPT = 0x4AAD, WORLD_TWO = 0x01F2, WORLD_SEVEN = 0x01F7, FIXED_PLACE = 0x01D9 };
    enum { WORLD_SEVEN_PLAIN = 0x01D8, WORLD_SEVEN_WINGS = 0x01B0, WORLD_TWO_PLACE = 0x00F3 };
    u16 slot = rd16(world_current_object);
    u16 chosen = rd16(world_chosen_time);
    bool wide = false;

    if ((chosen & 0x8000) != 0) {
        clear8(world_epoch_status, IN_TIME);
        if ((rd8(world_epoch_status) & CAN_FLY) == 0) {
            clear8(world_epoch_status, UNDER_WAY);
            slot = WorldSetPicture(GROUND_PLAIN).x;
            wr8(world_object_state + slot, EPOCH_WAITS_EXIT);
            hold_still(slot);
            wide = true;
        } else {
            wr8(world_object_state + slot, EPOCH_HOVERS);
        }
    } else if (chosen != 0) {
        wr8(world_object_state + slot, EPOCH_COMES);
        wr8(world_look_y_or_script_wait + slot, 0);
        wr8(world_object_script_bank + slot, CODE_BANK);
        wr16(world_object_script + slot, LEAVING_SCRIPT);
        if (chosen == FIXED_PLACE) {
            party_arrives_at(0x0807);
        } else if (chosen == WORLD_SEVEN) {
            if ((rd8(world_epoch_status) & CAN_FLY) != 0) {
                wr16(world_chosen_time, WORLD_SEVEN_WINGS);
                party_arrives_at(0x1807);
            } else {
                wr16(world_chosen_time, WORLD_SEVEN_PLAIN);
                party_arrives_at(0x0807);
            }
            slot = rd16(world_current_object);
        } else if (chosen == WORLD_TWO && (rd8(world_epoch_status) & CAN_FLY) == 0) {
            wr16(world_chosen_time, WORLD_TWO_PLACE);
            slot = 0x0C08;
            party_arrives_at(slot);
            set8(story_flags_epoch_arrival, 0x01);
        } else {
            wr16(party_tile_x, rd16(world_object_x + slot) >> 3);
            wr16(party_tile_y, rd16(world_object_y + slot) >> 3);
            wr8(party_way, rd8(world_object_way + slot));
        }
    }
    wr16(world_epoch_x, rd16(world_object_x + slot));
    wr16(world_epoch_y, rd16(world_object_y + slot));
    if (wide) {
        wr16(world_step_flag, 0);
    } else {
        wr8(world_step_flag, 0);
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:4823 WorldEpochFollowScript
 * WHAT IT DOES: A script leads the Epoch out of the world or into it.
 * HOW: Runs the object's script for this frame. At its end the Epoch is no longer in time: it hovers
 * and looks up the tiles below, or, without wings, stands on the ground. Its place is kept.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochFollowScript(void)
{
    struct r_x16_c script = WorldRunScript();
    u16 slot = script.x;

    if (script.c) {
        clear8(world_epoch_status, IN_TIME);
        if ((rd8(world_epoch_status) & CAN_FLY) == 0) {
            clear8(world_epoch_status, UNDER_WAY);
            slot = WorldSetPicture(GROUND_PLAIN).x;
            wr8(world_object_state + slot, EPOCH_STANDS);
            hold_still(slot);
        } else {
            slot = rd16(world_current_object);
            wr8(world_object_state + slot, EPOCH_HOVERS);
            wr16(world_look_x, rd16(world_object_x + slot));
            wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
            WorldTilesAtPlace();
            WorldTilesBelowPlace();
        }
        slot = WorldPictureScript();
    }
    wr16(world_epoch_x, rd16(world_object_x + slot));
    wr16(world_epoch_y, rd16(world_object_y + slot));
    wr8(world_step_flag, 0);
    return false;
}

/*
 * @routine C2:4888 WorldEpochWaitExit
 * WHAT IT DOES: The Epoch without wings stands with the party in it until they get off; then its
 * object starts over.
 * HOW: The means of travel says when the party is getting off.
 * WAITS: no; looks again each frame.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldEpochWaitExit(void)
{
    enum { GETTING_OFF = 5 };
    u16 slot;

    if (rd8(world_travel_by) == GETTING_OFF) {
        slot = rd16(world_current_object);
        wr8(world_object_state + slot, EPOCH_STANDS);
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:48A9 WorldEpochShowWay
 * WHAT IT DOES: Gives the Epoch the picture for the way it looks.
 * HOW: Two lists of four, with and without wings. Scripts call it too.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: x: the slot; carry clear.
 */
struct r_x16_c WorldEpochShowWay(void)
{
    u16 slot = rd16(world_current_object);
    u8 way = rd8(world_object_way + slot);

    if ((rd8(world_epoch_status) & CAN_FLY) == 0) {
        return WorldSetPicture(rd8(world_epoch_pictures_plain + way));
    }
    return WorldSetPicture(rd8(world_epoch_pictures_wings + way));
}

/*
 * @routine C2:48CD WorldEpochLeapAhead
 * WHAT IT DOES: A script's own step: the object is put 512 pixels further on the way it flies, left
 * or right.
 * HOW: The sign of the speed across gives the side; the place is then brought back onto the map.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: x: the slot; carry as the map's edge left
 * it.
 */
struct r_x16_c WorldEpochLeapAhead(void)
{
    u16 slot = rd16(world_current_object);
    u16 leap = (rd16(world_object_x_speed + slot) & 0x8000) != 0 ? 0xFE00 : 0x0200;

    wr16(world_object_x + slot, (u16)(leap + rd16(world_object_x + slot)));
    return WorldWrapPlace();
}

/*
 * @routine C2:48E8 WorldEpochIsHere
 * WHAT IT DOES: Says whether the Epoch stands where something else wants to come down.
 * HOW: The Epoch must be in the game and in this very world. Its box, 8 pixels to all sides, is then
 * tested against the other's.
 * WAITS: no.
 * Entry: the other's place and box at the scratch places. Exit: carry set if they touch.
 */
bool WorldEpochIsHere(void)
{
    enum { EPOCH_BOX = 0x4946 };
    u16 world;

    if ((rd8(world_epoch_status) & 0x80) == 0) {
        return false;
    }
    world = rd16(place_number);
    if (world != rd16(world_of_epoch)) {
        return false;
    }
    wr16(world_other_x, rd16(world_epoch_x));
    wr16(world_other_y_or_animation_wait, rd16(world_epoch_y));
    wr16(world_tile_kinds_pointer, EPOCH_BOX);
    wr8(world_tile_kinds_bank, CODE_BANK);
    return WorldThingsTouch();
}

/*
 * @routine C2:4917 WorldDactylsAreHere
 * WHAT IT DOES: Says whether the Dactyls stand where something else wants to come down.
 * HOW: The party must have them, and this must be their world. The box of the first, 8 pixels to all
 * sides, is then tested against the other's.
 * WAITS: no.
 * Entry: the other's place and box at the scratch places. Exit: carry set if they touch.
 */
bool WorldDactylsAreHere(void)
{
    enum { DACTYL_WORLD = 0x01F3, DACTYL_BOX = 0x494E };

    if ((rd8(world_dactyl_status) & 0x80) == 0 || rd16(place_number) != DACTYL_WORLD) {
        return false;
    }
    wr16(world_other_x, rd16(world_dactyl_x));
    wr16(world_other_y_or_animation_wait, rd16(world_dactyl_y));
    wr16(world_tile_kinds_pointer, DACTYL_BOX);
    wr8(world_tile_kinds_bank, CODE_BANK);
    return WorldThingsTouch();
}

/*
 * @routine C2:4A2A WorldEpochMusic
 * WHAT IT DOES: The Epoch's music starts.
 * HOW: Writes a full order for the sound program: play, the song, volume, balance. If the order is
 * taken, the song is noted as the world's. The Epoch with and without wings had room for two
 * songs here, but both are the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldEpochMusic(void)
{
    enum { PLAY_SONG = 0x10, EPOCH_SONG = 0x13 };

    wr8(world_sound_order, PLAY_SONG);
    wr8(world_sound_order_volume, 0xFF);
    wr8(world_sound_order_balance, 0x80);
    wr8(world_sound_order_rank, 0);
    (void)rd8(world_epoch_status);
    wr8(world_sound_order_song, EPOCH_SONG);
    if (!WorldOrderSound()) {
        wr8(world_song, rd8(world_sound_order_song));
    }
}

/*
 * @routine C2:4A58 WorldTilesBelowPlace
 * WHAT IT DOES: Looks up what two more tiles are like, in the row below a place: a craft needs a
 * larger free space for landing than a walker needs for walking.
 * HOW: The place is in tiles already. The tiles are the column before it and its own, wrapped at the
 * map's edges; their properties go into two bytes of the object.
 * WAITS: no.
 * Entry: the place in tiles, x and y, at two scratch words. Exit: the slot.
 */
u16 WorldTilesBelowPlace(void)
{
    enum { LAST_COLUMN = 0x00BF };
    u16 slot, column, row;
    u8 kind;

    wr16(world_object_tiles, 0x5800);
    wr8(world_object_x_fraction, 0x7E);
    wr16(world_tile_kinds_pointer, 0x7000);
    wr8(world_tile_kinds_bank, 0x7E);
    column = (u16)(rd16(world_look_x) - 1);
    if ((column & 0x8000) != 0) {
        column = LAST_COLUMN;
    }
    wr16(world_argument_1, column);
    row = (u16)(rd16(world_look_y_or_script_wait) + 1) & 0x007F;
    wr16(world_look_y_or_script_wait, row);
    wr16(world_argument_2, row);
    kind = WorldReadGround();
    slot = rd16(world_current_object);
    wr8(world_object_x_distance_or_tiles + slot, kind);
    wr8(world_argument_1, rd8(world_look_x));
    wr8(world_argument_2, rd8(world_look_y_or_script_wait));
    kind = WorldReadGround();
    slot = rd16(world_current_object);
    wr8(world_matrix_b_high + slot, kind);
    return slot;
}
