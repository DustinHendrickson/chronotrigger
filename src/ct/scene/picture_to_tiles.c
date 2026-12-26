/* The routine the game writes for itself: a drawn picture brought into the order of sprite tiles. */
#include "ct.h"

enum {
    TILE_ROWS = 8,
    ROW_BYTES = 0x0100,         /* a row of eight tiles in the drawn picture */
    TILES = 8,
    TILE_STEP = 4,              /* eight points across, a byte for each of four planes */
    PLANE_PAIR = 2,
    LINES = 8,
    LINE_STEP = 0x20            /* the drawn picture's next line */
};

/*
 * @routine 7E:B574 ScenePictureToTiles
 * WHAT IT DOES: Copies a picture of 64 by 64 points, as the scaler draws it, into the order in which sprite
 * tiles are kept.
 * HOW: 1024 loads and stores in a row in the original, which the game writes into work RAM itself. For every
 * tile come the eight lines of its first two planes, then those of the other two. The rows of tiles are taken
 * in the order 0, 2, 1, 3, 4, 6, 5, 7.
 * WAITS: no.
 * Entry: the picture in bank $7F. Exit: nothing.
 */
void ScenePictureToTiles(void)
{
    static const u8 rows[TILE_ROWS] = { 0, 2, 1, 3, 4, 6, 5, 7 };
    u16 to = 0;

    for (int row = 0; row < TILE_ROWS; row++) {
        for (int tile = 0; tile < TILES; tile++) {
            for (int planes = 0; planes < 2; planes++) {
                u32 from = scene_unpack_buffer + rows[row] * ROW_BYTES + tile * TILE_STEP
                    + planes * PLANE_PAIR;

                for (int line = 0; line < LINES; line++) {
                    wr16(scene_buffer_one + to, rd16(from + line * LINE_STEP));
                    to += 2;
                }
            }
        }
    }
}
