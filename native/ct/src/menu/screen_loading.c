/* screen_loading.c: the menus' tiles and colours. */
#include <string.h>

#include "menu/menu_core.h"
#include "menu/menu_settings.h"

TileSet menu_tiles = TILES(16, MENU_TILES);
TileSet menu_front_tiles = TILES(4, MENU_FRONT_TILES);
TileSet menu_sprite_tiles = TILES(16, MENU_SPRITE_TILES);

void MenuColours(unsigned first, const u16 *colours, unsigned count)
{
    memcpy(&picture.colours[first], colours, count * sizeof *colours);
}

/* The arrows beside a number that would become more or less, not the original's: drawn here, in the letters' colours. */
static void make_arrows(void)
{
    enum { SHADOW = 1, WHITE = 3, ROWS = 8, LAST = 7 };
    static const char up[ROWS][9] = { "        ", "   #    ", "  ###   ", " #####  ", "   #    ", "   #    ", "   #    ", "        " };

    for (unsigned y = 0; y < ROWS; y++) {
        for (unsigned x = 0; x < ROWS; x++) {
            for (unsigned down = 0; down < 2; down++) {
                const char *row = up[down ? LAST - y : y];

                tile_at(&menu_tiles, TILES_CHANGE + down)->dots[y][x] = row[x] == '#' ? WHITE
                                                                      : x > 0 && row[x - 1] == '#' ? SHADOW : 0;
            }
        }
    }
    tiles_changed(&menu_tiles, TILES_CHANGE, 2);
}

/*
 * @routine C2:968D MenuLoadPictures
 * WHAT IT DOES: Loads what is there when the menus open: letters, windows, small pictures, faces, the numbers of the
 * shops and the hand, and the colours that are the same for all screens. Every kind has tiles of its own, so that no
 * screen has to load any. Last come the tiles and colours of the player's window design.
 */
void MenuLoadPictures(void)
{
    tiles_write(&menu_tiles, TILES_LOADED, menu_loaded_tiles, LOADED_TILES);
    for (unsigned face = 0; face < FACES; face++) {
        tiles_write(&menu_tiles, TILES_FACES + face * FACE_TILES, menu_face_tiles[face], FACE_TILES);
    }
    tiles_write(&menu_tiles, TILES_SHOP_NUMBERS, menu_shop_number_tiles, SHOP_NUMBER_TILES);
    make_arrows();
    tiles_write(&menu_tiles, TILES_MODE, menu_mode_tiles, MODE_TILES);
    tiles_write(&menu_front_tiles, FRONT_LOADED, menu_loaded_front_tiles, LOADED_FRONT_TILES);
    tiles_write(&menu_front_tiles, FRONT_EXCHANGE, menu_exchange_tiles, EXCHANGE_TILES);
    tiles_write(&menu_sprite_tiles, 0, menu_loaded_sprite_tiles, LOADED_SPRITE_TILES);
    MenuColours(0, menu_first_colours, COUNT(picture.colours));
    MenuSettingsLoadWindow();
}
