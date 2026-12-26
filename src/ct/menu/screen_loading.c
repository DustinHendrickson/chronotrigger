/* Getting the picture ready for the menus: the picture unit's registers, tiles, colours, and empty
   sprites. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E, PROGRAM = 0xC2, MENU_DATA = 0xFF,
    ZERO_WORD = VER(0x9510, 0x950D)     /* two bytes of 0 in the program's bank, to fill memory from */
};

static void copy_ram(u16 to, u16 from, u16 bytes)
{
    move_up(AT(WORK_RAM, to), AT(WORK_RAM, from), bytes);
}

static void copy_rom(u16 to, u8 bank, u16 from, u16 bytes)
{
    move_up(AT(WORK_RAM, to), AT(bank, from), bytes);
}

/*
 * @routine C2:940D MenuResetPicture
 * WHAT IT DOES: Darkens the screen, gives all registers of the picture unit the menus' first values and
 * clears memory.
 * HOW: The screen mode is 1 with the third layer in front, sprites from $4000, tile maps from $5800, $6000
 * and $6800. Every scroll register is written twice. Interrupts and transfers are switched off and the fast
 * ROM on. Then nearly all of the video memory and of the first 64K of work RAM but the stack and the tasks'
 * places, up to the shared places of the game, is cleared by transfers that read the same word over and over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuResetPicture(void)
{
    /* The registers cleared after the turning ones, in the order they are written. */
    static const u32 cleared[] = {
        M7X, M7X, M7Y, M7Y, CGADD, W12SEL, W34SEL, WOBJSEL, WH0, WH1, WH2, WH3,
        WBGLOG, WOBJLOG, TM, TS, TMW, TSW, CGWSEL, CGADSUB, SETINI
    };
    static const u32 scrolls[] = {
        BG1HOFS, BG1VOFS, BG2HOFS, BG2VOFS, BG3HOFS, BG3VOFS, BG4HOFS, BG4VOFS
    };
    u32 i;

    wr8(INIDISP, 0x80);
    wr8(OBSEL, 0x02);
    wr8(BGMODE, 0x09);
    wr8(BG1SC, 0x5A);
    wr8(BG2SC, 0x62);
    wr8(BG3SC, 0x6A);
    wr8(BG4SC, 0);
    wr8(BG12NBA, 0);
    wr8(BG34NBA, 0x07);
    wr8(MOSAIC, 0);
    for (i = 0; i < sizeof scrolls / sizeof scrolls[0]; i++) {
        wr8(scrolls[i], 0);
        wr8(scrolls[i], 0);
    }
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0);
    /* The turning layer's numbers: 1, 0, 0, 1. */
    wr8(M7SEL, 0);
    wr8(M7A, 0);
    wr8(M7A, 1);
    wr8(M7B, 0);
    wr8(M7B, 0);
    wr8(M7C, 0);
    wr8(M7C, 0);
    wr8(M7D, 0);
    wr8(M7D, 1);
    for (i = 0; i < sizeof cleared / sizeof cleared[0]; i++) {
        wr8(cleared[i], 0);
    }
    wr8(COLDATA, 0xE0);

    wr8(NMITIMEN, 0);
    wr16(HTIMEL, 0);
    wr16(VTIMEL, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(MEMSEL, 1);
    wr16(RDMPYL, 0);
    wr16(JOY1L, 0);

    wr16(DMAP0, 0x1809);        /* the same two bytes again and again to VMDATAL */
    wr16(DAS0L, 0xFFFF);
    wr16(A1T0L, ZERO_WORD);
    wr8(A1B0, PROGRAM);
    wr8(MDMAEN, 0x01);
    MenuClearMemory(0x0C00, 0x1200);
    MenuClearMemory(0x2E00, 0xD200);
    MenuClearMemory(0x0000, 0x0100);
}

/*
 * @routine C2:9512 MenuClearMemory
 * WHAT IT DOES: Clears a stretch of the first 64K of work RAM.
 * HOW: By a transfer on channel 0 that reads the same byte of 0 again and again. The line transfers are
 * switched off.
 * WAITS: no.
 * Entry: where; how many bytes. Exit: nothing.
 */
void MenuClearMemory(u16 to, u16 bytes)
{
    wr8(HDMAEN, 0);
    wr16(WMADDL, to);
    wr8(WMADDH, 0);
    wr16(DAS0L, bytes);
    wr16(DMAP0, 0x8008);        /* the same byte again and again to WMDATA */
    wr16(A1T0L, ZERO_WORD);
    wr8(A1B0, PROGRAM);
    wr8(MDMAEN, 0x01);
}

/*
 * @routine C2:9542 MenuLoadTiles
 * WHAT IT DOES: Copies a large piece of the menus' data from the ROM to work RAM.
 * HOW: By a transfer on channel 0 from bank $FF.
 * WAITS: no.
 * Entry: where in the bank; where to in the first 64K; how many bytes. Exit: nothing.
 */
void MenuLoadTiles(u16 from, u16 to, u16 bytes)
{
    wr16(A1T0L, from);
    wr16(WMADDL, to);
    wr16(DAS0L, bytes);
    wr16(DMAP0, 0x8000);        /* byte by byte to WMDATA */
    wr8(WMADDH, 0);
    wr8(A1B0, MENU_DATA);
    wr8(MDMAEN, 0x01);
}

/*
 * @routine C2:960B MenuUnpackTiles
 * WHAT IT DOES: Turns tiles of eight colours into the form for sixteen.
 * HOW: Of the 24 bytes of a tile the first sixteen are copied as they are; each of the last eight becomes a
 * word, so that the fourth plane is empty.
 * WAITS: no.
 * Entry: how many tiles; where in bank $FF; where to in work RAM. Exit: nothing.
 */
void MenuUnpackTiles(u16 tiles, u16 from, u16 to)
{
    wr16(menu_work + 2, tiles);
    do {
        copy_rom(to, MENU_DATA, from, 16);
        from += 16;
        to += 16;
        wr16(menu_work, 8);
        do {
            u16 line = rd16(menu_data + from) & 0x00FF;

            wr16(menu_work + to, line);
            from++;
            to += 2;
        } while (dec16(menu_work) != 0);
    } while (dec16(menu_work + 2) != 0);
}

/*
 * @routine C2:962E MenuFillFourthPlane
 * WHAT IT DOES: Moves what is drawn in some tiles to the upper eight of the sixteen colours.
 * HOW: For each line the first three planes are put together and written as the fourth, so that only the
 * empty dots stay as they are.
 * WAITS: no.
 * Entry: where in work RAM; how many tiles. Exit: nothing.
 */
void MenuFillFourthPlane(u16 at, u16 tiles)
{
    do {
        wr8(menu_work, 8);
        do {
            u8 line = rd8(menu_work + at);

            line |= rd8(menu_work + 1 + at);
            line |= rd8(menu_work_plane_3 + at);
            wr8(menu_work_plane_4 + at, line);
            at += 2;
        } while (dec8(menu_work) != 0);
        at += 16;
    } while (--tiles != 0);
}

/*
 * @routine C2:9653 MenuFillUpperPlanes
 * WHAT IT DOES: Moves what is drawn in some tiles of four colours to the last four of the sixteen.
 * HOW: For each line the first two planes are put together and written as the third and as the fourth.
 * WAITS: no.
 * Entry: where in work RAM; how many tiles. Exit: nothing.
 */
void MenuFillUpperPlanes(u16 at, u16 tiles)
{
    do {
        wr8(menu_work, 8);
        do {
            u8 line = rd8(menu_work + at);

            line |= rd8(menu_work + 1 + at);
            wr8(menu_work_plane_3 + at, line);
            wr8(menu_work_plane_4 + at, line);
            at += 2;
        } while (dec8(menu_work) != 0);
        at += 16;
    } while (--tiles != 0);
}

/*
 * @routine C2:9678 MenuFillThirdPlane
 * WHAT IT DOES: Moves what is drawn in one tile of four colours to the second four of the sixteen.
 * HOW: For each line the first two planes are put together and written as the third; the fourth is cleared.
 * WAITS: no.
 * Entry: where in work RAM. Exit: sixteen bytes further on.
 */
u16 MenuFillThirdPlane(u16 at)
{
    int line;

    for (line = 0; line < 8; line++) {
        u16 dots = rd16(menu_work + at);

        dots |= rd16(menu_work + 1 + at);
        wr16(menu_work_plane_3 + at, dots & 0x00FF);
        at += 2;
    }
    return at;
}

/* The letters and pictures of the layers, and the digits, which are made out of the letters. */
static void load_layer_tiles(void)
{
    enum {
        LETTERS = 0x8E60, MORE_LETTERS = VER(0xC9FC, 0xC896),
        FIRST_GREY = VER(0x4880, 0x3C60), GREY_END = VER(0x49C0, 0x3DA0),
        SEND_FIRST = VER(0xFC6F, 0xFD4E), SEND_SECOND = VER(0xFC7F, 0xFD5E),
        PICTURES = VER(0xDBE4, 0xD298), PICTURES_AT = VER(0x5400, 0x4E00),
        PICTURE_TILES = VER(0x0095, 0x0075), PICTURES_BRIGHT = VER(0x0008, 0x0018)
    };
    u16 at, from, to;

    MenuLoadTiles(LETTERS, 0x5000, 0x0E00);
    MenuLoadTiles(MORE_LETTERS, 0x5100, 0x0100);
    /* The letters have four colours: put each tile's sixteen bytes into the first half of thirty-two. */
    wr16(menu_work, 0x00F0);
    from = 0x4F00;
    to = 0x3000;
    do {
        copy_ram(to, from, 16);
        from += 16;
        to += 32;
    } while (dec16(menu_work) != 0);
    (void)MenuFillThirdPlane(0x33E0);
    at = FIRST_GREY;
    do {
        at = (u16)(MenuFillThirdPlane(at) + 16);
    } while (at < GREY_END);

    copy_rom(0x0C00, PROGRAM, SEND_FIRST, 16);
    wr16(transfer_queue_bytes, 16);
    (void)MenuSendQueue(0x10);

#if !JP
    copy_rom(0x4E00, MENU_DATA, 0xD5E4, 0x0600);
#endif
    MenuUnpackTiles(PICTURE_TILES, PICTURES, PICTURES_AT);
    MenuFillFourthPlane(PICTURES_AT, PICTURES_BRIGHT);
    copy_ram(0x2E00, 0x4E00, VER(0x12A0, 0x0EA0));
    (void)MenuSendQueue(MenuQueueTransfer(SEND_SECOND).y);
}

/* The sprites' tiles. */
static void load_sprite_tiles(void)
{
    enum { SPRITE_TILES = 0x9E10, SEND_SPRITES = VER(0xFC8F, 0xFD6E), HAND = VER(0x5F00, 0x5B00) };

    MenuLoadTiles(SPRITE_TILES, 0x2E00, 0x1400);
    copy_ram(0x4200, HAND, 0x01A0);
    MenuFillFourthPlane(0x2E00, 0x00A4);
    copy_rom(0x0C00, PROGRAM, SEND_SPRITES, 24);
    wr8(transfer_queue_bytes, 24);
    (void)MenuSendQueue(0x18);
}

/* The colours that are the same for all screens. */
static void load_colours(void)
{
    enum { COLOURS_3 = VER(0xCBBC, 0xCA56), COLOURS_4 = VER(0xCBC4, 0xCA5E) };

    copy_rom(0x9480, MENU_DATA, 0x9C68, 8);
    copy_rom(0x9488, MENU_DATA, 0x9C68, 8);
    copy_rom(0x94A0, MENU_DATA, 0x9C78, 8);
    copy_rom(0x94A8, MENU_DATA, COLOURS_3, 8);
    copy_rom(0x9560, MENU_DATA, COLOURS_4, 32);
}

/*
 * @routine C2:968D MenuLoadPictures
 * WHAT IT DOES: Loads all tiles and colours the menus' screens share, and the look of the windows.
 * HOW: The letters come first with four colours and are spread to sixteen; some are given other colours on
 * the way. The other tiles are unpacked behind them. Each part is built in work RAM and sent to video memory
 * at once, for the screen is dark. Last come the first colours and the windows in the style the player has
 * chosen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadPictures(void)
{
    enum {
        SEND_THIRD = VER(0xFC87, 0xFD66), BAR_TILES = VER(0x5C00, 0x5800),
        WINDOW_STYLE = 0x07
    };

    load_layer_tiles();
    load_sprite_tiles();
    load_colours();

    MenuClearMemory(0x2E00, 0x1000);
    copy_ram(0x2E80, BAR_TILES, 0x0180);
    copy_ram(0x3080, BAR_TILES + 0x0180, 0x0180);
    copy_ram(0x3200, 0x2E00, 0x0400);
    MenuFillFourthPlane(0x3200, 0x0020);
    copy_rom(0x3200, MENU_DATA, 0x9CF0, 0x40);
    copy_rom(0x3400, MENU_DATA, 0x9D30, 0x40);
    copy_rom(0x3240, MENU_DATA, 0x9D70, 0x40);
    copy_rom(0x3440, MENU_DATA, 0x9DB0, 0x40);
    MenuFillUpperPlanes(0x3200, 4);
    MenuFillUpperPlanes(0x3400, 4);
    (void)MenuSendQueue(MenuQueueTransfer(SEND_THIRD).y);
    MenuClearMemory(0x2E00, 0x4000);

    copy_rom(0x9580, MENU_DATA, 0x9DF0, 32);
    set16(palettes_changed, 1);
    MenuSendColours();
    wr16(frame_first_tile, 0x0010);
    wr8(window_design_chosen, rd8(game_settings + 1) & WINDOW_STYLE);
    MenuSettingsLoadWindow();
}

/*
 * @routine C2:984A MenuHideSprites
 * WHAT IT DOES: Takes all sprites off the screen.
 * HOW: Every one goes to line $E0, below the picture; in the table of high bits all are made large and on the
 * screen's side.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHideSprites(void)
{
    wr16(sprite_table, 0xE000);
    move_up(sprite_table + 2, sprite_table, 0x01FE);
    wr16(sprite_high_table, 0xAAAA);
    move_up(sprite_high_table + 2, sprite_high_table, 0x001E);
}
