/* Watching whether the leader stands on an exit or on a place that starts something. */
#include "ct.h"

/* The lists of the world's places. Each record begins with x and y in big tiles. The top bit of
   the first byte says that it counts; the bits left out of the mask are no part of the place. */
enum { EXIT_SIZE = 7, PLACE_SIZE = 3, PLACE_ON = 0x0080, PLACE_MASK = 0x3F7F, NONE = 0xFFFF };

/* What the leader's object says at $0282: a new tile was reached; it stands on the tile. */
enum { LEADER_STEPPED = 0x01, LEADER_STANDS = 0x02 };

static void stand_on_nothing(void)
{
    wr16(world_exit_found, NONE);
    wr16(world_event_found, NONE);
    wr16(world_mark_found, NONE);
}

/*
 * @routine C2:3264 WorldPlaceWatchRun
 * WHAT IT DOES: The routine of the object that watches for exits and places, once a frame.
 * HOW: Who leads the party (0 the pad, 1 a script) is noted, so the others can see it change,
 * and picks one of two routines.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldPlaceWatchRun(void)
{
    wr8(world_guidance_before, rd8(world_guidance));
    return WorldPlaceWatchBy((u8)(rd8(world_guidance) << 1));
}

/*
 * @routine C2:3279 WorldPlaceWatchWalking
 * WHAT IT DOES: While the player walks: when the leader has reached a new tile, looks which exit
 * and places are there and does what they say.
 * HOW: The leader's object sets a flag for it, which is taken away. The place is made into
 * big tiles. While the leader does not stand on a tile, nothing counts and no name is shown.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldPlaceWatchWalking(void)
{
    if (rd8(world_place_signs) & LEADER_STEPPED) {
        clear8(world_place_signs, LEADER_STEPPED);
        wr16(world_argument_1, rd16(world_walker_places) >> 4);
        wr16(world_argument_2, rd16(world_walker_places + 2) >> 4);
        WorldFindPlacesAtTile();
        WorldPlaceTriggersRun();
    }
    if (!(rd8(world_place_signs) & LEADER_STANDS)) {
        wr8(world_place_name, 0);
        stand_on_nothing();
    }
    return false;
}

/*
 * @routine C2:32B7 WorldPlaceWatchScript
 * WHAT IT DOES: While a script leads the party: gives the pad back once the script is done.
 * HOW: The byte at $1B43 says so.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldPlaceWatchScript(void)
{
    if (rd8(world_event_over) != 0) {
        wr8(world_guidance, 0);
        stand_on_nothing();
    }
    return false;
}

/* The offset of the first record that counts and lies at the tile at $00, or NONE. */
static u16 record_at_tile(u32 list, u16 size, u32 count_at)
{
    u16 left = rd16(count_at) & 0xFF;
    u16 at = 0;

    do {
        u16 place = rd16(list + at);

        if ((place & PLACE_ON) != 0 && (place & PLACE_MASK) == rd16(world_argument_1)) {
            return at;
        }
        at += size;
        left--;
    } while (left != 0);
    return NONE;
}

/*
 * @routine C2:32CD WorldFindPlacesAtTile
 * WHAT IT DOES: Looks which exit and which two kinds of places are at a tile.
 * HOW: Goes through the three lists. The offsets of the records found are kept, $FFFF for none.
 * An empty list would be gone through as if it had 65536 records.
 * WAITS: no.
 * Entry: the tile at $00 and $01. Exit: nothing.
 */
void WorldFindPlacesAtTile(void)
{
    wr16(world_exit_found, record_at_tile(world_exits, EXIT_SIZE, world_exit_count));
    wr16(world_event_found, record_at_tile(world_events, PLACE_SIZE, world_event_count));
    wr16(world_mark_found, record_at_tile(world_marks, PLACE_SIZE, world_mark_count));
}
