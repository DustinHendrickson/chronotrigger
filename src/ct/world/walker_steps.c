/* What everybody who walks or flies on the world map needs: the trail the followers walk in, the
 * walking and standing pictures, the four tiles at a place, and the next tile in a direction. */
#include "ct.h"

/*
 * @routine C2:391C WorldTrailFill
 * WHAT IT DOES: Fills the trail the followers walk in with the party's place, so that they start out
 * together.
 * HOW: Sixteen places, x and y in two lists.
 * WAITS: no.
 * Entry: the party's place. Exit: nothing.
 */
void WorldTrailFill(void)
{
    enum { TRAIL_PLACES = 16 };
    u16 i;

    for (i = 0; i < TRAIL_PLACES * 2; i += 2) {
        wr16(world_trail_x + i, rd16(world_walker_places));
        wr16(world_trail_y + i, rd16(world_walker_places + 2));
    }
}

/*
 * @routine C2:3934 WorldTrailAdd
 * WHAT IT DOES: The leader's place goes into the trail the followers walk in.
 * HOW: The trail is a ring of sixteen places; the index, in bytes, goes on by one place.
 * WAITS: no.
 * Entry: x: the leader's slot. Exit: nothing.
 */
void WorldTrailAdd(u16 x)
{
    u16 at = rd16(world_trail_at) & 0x00FF;

    wr16(world_trail_x + at, rd16(world_object_x + x));
    wr16(world_trail_y + at, rd16(world_object_y + x));
    wr8(world_trail_at, (u8)((at + 2) & 0x1F));
}

/* The seventh character (number 6) has pictures of the same order, twelve further on. */
static void pick_character_set(void)
{
    enum { SEVENTH = 6, FURTHER_ON = 12 };

    if (rd8(world_argument_1) == SEVENTH) {
        wr8(world_argument_2, (u8)(rd8(world_argument_2) + FURTHER_ON));
    }
}

/*
 * @routine C2:3953 WorldWalkerShowWalking
 * WHAT IT DOES: Gives the running object the picture of a character walking the way it looks.
 * HOW: Two moving pictures for each of the four ways, one starting with the left and one with the
 * right foot. The sign that somebody is walking falls out when the way is doubled.
 * WAITS: no.
 * Entry: the character's number at the first scratch place, the slot in work RAM. Exit: the slot.
 */
u16 WorldWalkerShowWalking(void)
{
    u16 slot = rd16(world_current_object);
    u8 foot;

    wr8(world_argument_2, (u8)(rd8(world_object_way + slot) << 1));
    foot = rd8(world_object_foot_or_limit + slot) & 0x01;
    wr8(world_argument_2, rd8(world_walking_pictures + (u8)(foot + rd8(world_argument_2))));
    pick_character_set();
    return WorldSetPicture(rd8(world_argument_2)).x;
}

/*
 * @routine C2:3987 WorldWalkerShowStanding
 * WHAT IT DOES: Gives the running object the picture of a character standing, the way it looks.
 * HOW: One picture for each of the four ways.
 * WAITS: no.
 * Entry: the character's number at the first scratch place, the slot in work RAM. Exit: nothing.
 */
void WorldWalkerShowStanding(void)
{
    u16 slot = rd16(world_current_object);
    u8 way = rd8(world_object_way + slot) & 0x03;

    wr8(world_argument_2, rd8(world_standing_pictures + way));
    pick_character_set();
    WorldSetPicture(rd8(world_argument_2));
}

/*
 * @routine C2:39AE WorldTileIsMarked
 * WHAT IT DOES: Says whether the running object stands on a tile with an exit or an event.
 * HOW: Bit 2 of both upper tiles at its place must be set.
 * WAITS: no.
 * Entry: the slot of the running object, its tiles looked up. Exit: carry set if marked.
 */
bool WorldTileIsMarked(void)
{
    u16 slot = rd16(world_current_object);

    return (rd16(world_object_tiles_above + slot) & 0x0404) == 0x0404;
}

/*
 * @routine C2:39C3 WorldTileBlocksWalking
 * WHAT IT DOES: Says whether the tiles looked up last cannot be walked on.
 * HOW: Bits 0 and 1 of both upper tiles must be clear for a free way.
 * WAITS: no.
 * Entry: the slot of the running object, the tiles looked up. Exit: x: the slot; carry set if
 * blocked.
 */
struct r_x16_c WorldTileBlocksWalking(void)
{
    u16 slot = rd16(world_current_object);

    return (struct r_x16_c){ slot, (rd16(world_object_tiles_above + slot) & 0x0303) != 0 };
}

/* Where the world's map and the properties of its tiles lie in work RAM. */
static void point_at_map(void)
{
    wr16(world_object_tiles, 0x5800);
    wr8(world_object_x_fraction, 0x7E);
    wr16(world_tile_kinds_pointer, 0x7000);
    wr8(world_tile_kinds_bank, 0x7E);
}

/* The column left of the place, round to the right end of the map. */
static u16 column_before(void)
{
    enum { LAST_COLUMN = 0x00BF };
    u16 column = (u16)(rd16(world_look_x) - 1);

    return (column & 0x8000) != 0 ? LAST_COLUMN : column;
}

/*
 * @routine C2:39D5 WorldTilesAtPlace
 * WHAT IT DOES: Looks up what the four tiles around a place on the map are like, for the running
 * object: may one walk, land or enter there?
 * HOW: The place in pixels becomes one in tiles of 8 pixels. The tiles are the column before it and
 * its own, in the row above and its own, wrapped at the edges of a map of 192 by 128 tiles. Their
 * properties go into four bytes of the object: above left, above right, left, right.
 * WAITS: no.
 * Entry: the place, x and y, at two scratch words. Exit: the slot; the two words hold tiles now.
 */
u16 WorldTilesAtPlace(void)
{
    u16 slot;
    u8 kind;

    wr16(world_look_x, rd16(world_look_x) >> 3);
    wr16(world_look_y_or_script_wait, rd16(world_look_y_or_script_wait) >> 3);
    point_at_map();
    wr16(world_argument_1, column_before());
    wr16(world_argument_2, (u16)(rd16(world_look_y_or_script_wait) - 1) & 0x007F);
    kind = WorldReadGround();
    slot = rd16(world_current_object);
    wr8(world_object_tiles_above + slot, kind);
    wr8(world_argument_1, rd8(world_look_x));
    wr16(world_argument_2, (u16)(rd16(world_look_y_or_script_wait) - 1) & 0x007F);
    kind = WorldReadGround();
    slot = rd16(world_current_object);
    wr8(world_layer_2_x_high + slot, kind);
    wr16(world_argument_1, column_before());
    wr16(world_argument_2, rd16(world_look_y_or_script_wait));
    kind = WorldReadGround();
    slot = rd16(world_current_object);
    wr8(world_object_member_or_tiles + slot, kind);
    wr8(world_argument_1, rd8(world_look_x));
    wr8(world_argument_2, rd8(world_look_y_or_script_wait));
    kind = WorldReadGround();
    slot = rd16(world_current_object);
    wr8(world_layer_3_x_high + slot, kind);
    return slot;
}

/* The coordinate goes one tile on, the way the speed's sign says; no speed, no change. */
static void step_target(u32 target, u16 speed)
{
    if (speed != 0) {
        wr16(target, (u16)(rd16(target) + ((speed & 0x8000) != 0 ? 0xFFF8 : 0x0008)));
    }
}

/*
 * @routine C2:3A56 WorldTargetNextTile
 * WHAT IT DOES: The running object's target becomes the next tile the way it goes.
 * HOW: Its place, plus or minus 8 pixels where the speed is not 0.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: nothing.
 */
void WorldTargetNextTile(void)
{
    u16 slot = rd16(world_current_object);

    wr16(world_object_target_x + slot, rd16(world_object_x + slot));
    wr16(world_object_target_y + slot, rd16(world_object_y + slot));
    step_target(world_object_target_x + slot, rd16(world_object_x_speed + slot));
    step_target(world_object_target_y + slot, rd16(world_object_y_speed + slot));
}

/*
 * @routine C2:3A8F WorldTargetWrap
 * WHAT IT DOES: Brings the running object's target back onto the map when it lies past an edge.
 * HOW: The map is 1536 pixels wide and 1024 high, and goes round both ways.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: the slot.
 */
u16 WorldTargetWrap(void)
{
    enum { MAP_WIDTH = 0x0600 };
    u16 slot = rd16(world_current_object);
    u16 across = rd16(world_object_target_x + slot);

    if ((across & 0x8000) != 0) {
        across = (u16)(across + MAP_WIDTH);
    } else if (across >= MAP_WIDTH) {
        across = (u16)(across - MAP_WIDTH);
    }
    wr16(world_object_target_x + slot, across);
    wr16(world_object_target_y + slot, rd16(world_object_target_y + slot) & 0x03FF);
    return slot;
}

/*
 * @routine C2:3ACB WorldPartyTileFromPlace
 * WHAT IT DOES: Works out the tile the party stands on.
 * HOW: The place in pixels, by eighths; x and y are bytes side by side.
 * WAITS: no.
 * Entry: the party's place. Exit: nothing.
 */
void WorldPartyTileFromPlace(void)
{
    wr16(party_tile_x, rd16(world_walker_places) >> 3);
    wr8(party_tile_y, (u8)(rd16(world_walker_places + 2) >> 3));
}
