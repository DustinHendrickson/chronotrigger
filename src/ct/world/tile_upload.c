/* An object of the world map that sends a large block of tiles to video memory, a part each frame. */
#include "ct.h"

/* An object's fields: its slot's address in low work RAM is added. This object uses the
   places of the picture and the movement for its own ends. */
enum {
    OBJECT_STATE = world_object_state,
    OBJECT_SCRIPT = world_object_script, OBJECT_SCRIPT_BANK = world_object_script_bank,
    UPLOAD_SOURCE = world_object_animation, UPLOAD_SOURCE_BANK = world_object_animation_bank,
    UPLOAD_TARGET = world_other_y_or_animation_wait,           /* the place in video memory, in words */
    UPLOAD_PART = world_object_x_fraction,             /* tiles of 32 bytes a frame */
    UPLOAD_LEFT = world_object_x              /* tiles to go */
};

/* The list of transfers to video memory, 8 bytes each. */
enum {
    TRANSFER_SOURCE = world_transfers, TRANSFER_BANK = world_transfers + 2,
        TRANSFER_TARGET = world_transfers + 3,
    TRANSFER_LENGTH = world_transfers + 5, TRANSFER_STEP = world_transfers + 7
};

/*
 * @routine C2:10BF WorldScriptUpload
 * WHAT IT DOES: World script command 3: starts sending a block of tiles to video memory.
 * HOW: An object is started that takes the command's data from the script itself.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 10 bytes on; x and carry as starting an object leaves
 * them; zero clear.
 */
struct r_a16_x16_c_z WorldScriptUpload(void)
{
    struct r_x16_c started = WorldStartObject(at_WorldUploadRun);

    return (struct r_a16_x16_c_z){ 10, started.x, started.c, false };
}

/*
 * @routine C2:1CF5 WorldUploadRun
 * WHAT IT DOES: The routine of the object that sends tiles: first the data, then the parts.
 * HOW: Its state picks one of two routines.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set when everything is sent.
 */
bool WorldUploadRun(u16 x)
{
    return WorldTileUploadState((u16)((rd16(OBJECT_STATE + x) & 0xFF) * 2));
}

/*
 * @routine C2:1D06 WorldUploadStart
 * WHAT IT DOES: Takes the data of the upload from the script command, and sends the first part.
 * HOW: The object was made with its maker's script pointer, which still stands at the command:
 * source (3 bytes), place in video memory, tiles a frame, tiles in all. With 0 tiles a
 * frame everything goes at once.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when everything is sent.
 */
bool WorldUploadStart(void)
{
    u16 object = rd16(world_current_object);

    inc16(OBJECT_STATE + object);
    wr16(world_object_tiles, rd16(OBJECT_SCRIPT + object));
    wr8(world_object_x_fraction, rd8(OBJECT_SCRIPT_BANK + object));
    wr8(UPLOAD_SOURCE_BANK + object, rd8(rd24(world_object_tiles) + 3));
    wr16(UPLOAD_SOURCE + object, rd16(rd24(world_object_tiles) + 1));
    wr16(UPLOAD_TARGET + object, rd16(rd24(world_object_tiles) + 4));
    wr16(UPLOAD_PART + object, rd16(rd24(world_object_tiles) + 6));
    wr16(UPLOAD_LEFT + object, rd16(rd24(world_object_tiles) + 8));
    if (rd16(UPLOAD_PART + object) == 0) {
        wr16(UPLOAD_PART + object, rd16(UPLOAD_LEFT + object));
    }
    return WorldUploadPart();
}

/*
 * @routine C2:1D4C WorldUploadPart
 * WHAT IT DOES: Puts the next part of the tiles into the list for the vertical blank.
 * HOW: A tile is 32 bytes, 16 words of video memory. Source, place and what is left move on.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when this was the last part.
 */
bool WorldUploadPart(void)
{
    u16 object = rd16(world_current_object);
    u16 tiles = rd16(UPLOAD_PART + object);
    u16 entry, bytes, left, step;

    if (tiles >= rd16(UPLOAD_LEFT + object)) {
        tiles = rd16(UPLOAD_LEFT + object);
    }
    wr16(world_look_x, tiles);
    entry = rd16(world_transfers_end) & 0xFF;
    inc8(world_transfers_being_listed);
    wr8(DP(TRANSFER_BANK, entry), rd8(UPLOAD_SOURCE_BANK + object));
    wr8(DP(TRANSFER_STEP, entry), 0x80);
    wr16(DP(TRANSFER_SOURCE, entry), rd16(UPLOAD_SOURCE + object));
    wr16(DP(TRANSFER_TARGET, entry), rd16(UPLOAD_TARGET + object));
    bytes = (u16)(rd16(world_look_x) << 5);
    wr16(DP(TRANSFER_LENGTH, entry), bytes);
    wr16(world_look_y_or_script_wait, bytes);
    wr8(world_transfers_end, (u8)(entry + 8));
    wr8(world_transfers_being_listed, 0);
    left = rd16(UPLOAD_LEFT + object);
    left -= rd16(world_look_x);
    if (left == 0) {
        return true;
    }
    wr16(UPLOAD_LEFT + object, left);
    step = rd16(world_look_y_or_script_wait);
    wr16(UPLOAD_SOURCE + object, (u16)(step + rd16(UPLOAD_SOURCE + object)));
    step = rd16(world_look_y_or_script_wait) >> 1;
    wr16(UPLOAD_TARGET + object, (u16)(step + rd16(UPLOAD_TARGET + object)));
    return false;
}
