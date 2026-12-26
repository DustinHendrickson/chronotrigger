/*
 * map_tile_changes.c: single map tiles that change while the map is shown,
 * such as doors and chests, sent to video RAM before the blank.
 */
#include "ct.h"

enum {
    CHANGED_ONE = 0x02,
    CHANGED_TALL = 0x10
};

/* Four small tiles, two above two, to four places of the background's map. */
static void send_big_tile(u32 places, u32 tiles)
{
    u32 i;

    for (i = 0; i < 8; i += 2) {
        wr16(VMADDL, rd16(places + i));
        wr16(VMDATAL, rd16(tiles + i));
    }
}

/* Several big tiles whose places follow each other. */
static void send_big_tiles(const u32 *tiles, u32 count)
{
    u32 i;

    wr8(VMAIN, 0x80);
    for (i = 0; i < count; i++) {
        send_big_tile(tall_change_places + i * 8, tiles[i]);
    }
    clear8(tile_changes_wanted, CHANGED_TALL);
}

/*
 * @routine C0:ED15 FieldSendTileChanges
 * WHAT IT DOES: Sends what changed on the map to video RAM: the pointer of a choice in the
 * text window, then a thing of two big tiles' height, such as a door, or a single big
 * tile, such as a chest.
 * HOW: Each big tile is four words for four places worked out before. The tall things are
 * one, two or three big tiles wide, and their tiles stand at fixed places of the table of
 * big tiles, the lower ones first. The single tile is one of two. When a tall thing was
 * sent the single one waits for the next frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSendTileChanges(void)
{
    static const u32 one_wide[2] = { big_tile_parts + 1848, big_tile_parts + 1832 };
    static const u32 two_wide[4] = { big_tile_parts + 1896, big_tile_parts + 1864, big_tile_parts + 1912,
        big_tile_parts + 1880 };
    static const u32 three_wide[6] = {
        big_tile_parts + 2008, big_tile_parts + 1976, big_tile_parts + 1944, big_tile_parts + 2024,
            big_tile_parts + 1992, big_tile_parts + 1960
    };
    u8 changed;

    if ((rd8(choice_line) & 0x80) == 0) {
        FieldShowChoicePointer();
    }

    changed = rd8(tile_changes_wanted);
    if ((changed & CHANGED_TALL) != 0) {
        u8 width = rd8(tall_change_width);

        if (width == 0) {
            send_big_tiles(one_wide, 2);
        } else if (width == 1) {
            send_big_tiles(two_wide, 4);
        } else {
            send_big_tiles(three_wide, 6);
        }
        return;
    }
    if ((changed & CHANGED_ONE) != 0) {
        u8 second = rd8(single_change_kind);

        wr8(VMAIN, 0x80);
        send_big_tile(single_change_places, second == 0 ? big_tile_parts + 2040 : big_tile_parts + 1800);
        clear8(tile_changes_wanted, CHANGED_ONE);
    }
}
