/*
 * field_interrupts.c: what happens at the end of every picture on the map.
 * The vertical blank brings the screen up to date; the line interrupt, some
 * lines before it, sends small changes while the screen is still being
 * finished. Here are also the entries the processor itself jumps to.
 */
#include "ct.h"

enum {
    DISPLAY_OFF = 0x80,
    INTERRUPTS_LINE = 0x81,     /* the blank only, with the pads read */
    INTERRUPTS_BOTH = 0xA1,     /* the blank and the line, with the pads read */
    START_CHANNEL_7 = 0x80
};

/* A background's whole tile map, then the end of this blank's work. */
static void send_background(u32 place_at)
{
    wr16(video_copy_place, rd16(place_at));
    MapSendPage();
    wr8(map_uploads_wanted, 0);
}

/* The first background's map place for the line tables, which write it to the
   screen's registers. */
static void show_first_map(void)
{
    wr8(lines_map_addresses, rd8(bg1_map_page) | 0x01);
}

static void end_of_uploads(void)
{
    FieldSetLineChannels();
    wr8(frame_ready, 0);
}

/* The background maps asked for, whole or a half of the third. True when one
   of them took all the time of this blank. The staff names' line does not. */
static bool send_large_piece(void)
{
    u8 wish = rd8(map_uploads_wanted);

    switch (wish) {
    case 0:
        return false;
    case 1:
        send_background(background_map_places);
        show_first_map();
        break;
    case 2:
        send_background(background_map_places + 2);
        show_first_map();
        break;
    case 3:                     /* the third background's other map */
        send_background(background_map_places + 6);
        break;
    case 4:
        send_background(background_map_places + 4);
        break;
    default:
        if ((wish & 0x08) != 0) {
            MapSendLayer3FirstPage();
            clear8(map_uploads_wanted, 0x08);
        } else if ((wish & 0x10) != 0) {
            MapSendLayer3SecondPage();
            clear8(map_uploads_wanted, 0x10);
        } else {
            if ((wish & 0x20) != 0) {
                FieldSendCreditsLine();
                clear8(map_uploads_wanted, 0x20);
            }
            return false;
        }
        break;
    }
    end_of_uploads();
    return true;
}

/* The text window's pieces: one of them each blank. */
static void send_window_piece(u8 wish)
{
    if ((wish & 0x01) != 0) {
        clear8(window_uploads_wanted, 0x01);
        WindowSendTiles();
    } else if ((wish & 0x02) != 0) {
        clear8(window_uploads_wanted, 0x02);
        WindowSendOtherTiles();
    } else if ((wish & 0x04) != 0) {
        clear8(window_uploads_wanted, 0x04);
        WindowLoadFrameTiles();
    } else if ((wish & 0x08) != 0) {
        clear8(window_uploads_wanted, 0x08);
        WindowLoadPointerTiles();
    }
}

/* One background's new strips: a flag byte with a bit for each. */
static void send_strips(u32 flags_at, void (*first)(void), void (*second)(void), void (*third)(void))
{
    u8 flags = rd8(flags_at);

    if ((flags & 0x01) != 0) {
        first();
        flags = rd8(flags_at);
    }
    if ((flags & 0x02) != 0) {
        second();
        flags = rd8(flags_at);
    }
    if ((flags & 0x04) != 0) {
        third();
    }
}

/*
 * @routine C0:EA63 FieldVerticalBlank
 * WHAT IT DOES: The vertical blank on the map: sends everything that changed to the
 * screen's memory and sets the registers for the next picture.
 * HOW: When the main loop is not done with its frame only the registers are set. Else one
 * piece of the text window goes first if any is asked for. If none is, a whole background
 * can be, or half a one, which leaves no time for anything else, or a line of the staff
 * names; and the text window's letters. Then come the palette, the sprites, the objects' new tiles and the
 * strips the scrolling uncovered: a flag byte for each kind of strip, a bit for each
 * background. The tables for line by line effects follow, and the flag the main loop
 * waits on is cleared. The second background's whole map sets the first one's place
 * again, not its own.
 * WAITS: no.
 * Entry: all registers are saved. Y is handed on to the menu's part of the blank, which
 * runs every time. Exit: they are as they were.
 */
void FieldVerticalBlank(u8 y)
{
    u8 wish, brightness;

    (void)rd8(RDNMI);
    wr8(HDMAEN, 0);
    wr8(NMITIMEN, INTERRUPTS_BOTH);
    wr8(BGMODE, 0x09);

    if (rd8(frame_ready) != 0) {
        bool done = false;

        wish = rd8(window_uploads_wanted);
        if (wish != 0) {
            send_window_piece(wish);
        } else {
            done = send_large_piece();
            if (!done) {
                u8 letters = rd8(letters_upload_wanted);

                if (letters != 0) {
                    if ((letters & 0x80) != 0) {
                        wr8(letters_upload_wanted, 0);
                    }
                    DialogueSendLine();
                }
            }
        }
        if (!done) {
            MapSendColours();
            FieldSendSprites();
            y = ObjectPicturesUpload(y);
            send_strips(lower_rows_wanted, MapSendLayer1LowerRow, MapSendLayer2LowerRow,
                MapSendLayer3LowerRow);
            send_strips(upper_rows_wanted, MapSendLayer1UpperRow, MapSendLayer2UpperRow,
                MapSendLayer3UpperRow);
            send_strips(right_columns_wanted, MapSendLayer1RightColumn, MapSendLayer2RightColumn,
                MapSendLayer3RightColumn);
            send_strips(left_columns_wanted, MapSendLayer1LeftColumn, MapSendLayer2LeftColumn,
                MapSendLayer3LeftColumn);
            wr16(lower_rows_wanted, 0);
            wr16(right_columns_wanted, 0);
            end_of_uploads();
        }
    }

    MenuReadPadEntry(y);
    wr8(W12SEL, rd8(window_setting_bg12));
    wr8(W34SEL, rd8(window_setting_bg34));
    wr8(WOBJSEL, rd8(window_setting_sprites));
    wr8(WH2, rd8(second_window_left));
    wr8(WH3, rd8(second_window_right));
    wr8(CGWSEL, rd8(colour_mixing_window));
    wr8(COLDATA, 0xE0);
    wr8(COLDATA, rd8(field_fixed_colour));
    wr8(HDMAEN, rd8(line_effect_channels));
    brightness = rd8(field_brightness);
    if (brightness == 0) {
        brightness = DISPLAY_OFF;
    }
    wr8(INIDISP, brightness);
}

/*
 * @routine C0:EC60 FieldWaitForBlank
 * WHAT IT DOES: Ends the main loop's frame: lets the next vertical blank send what was
 * made, and waits until it has.
 * HOW: The frame count goes on, held to its top bit and the low ten bits. The flag that
 * something is ready is raised, and the vertical blank clears it.
 * WAITS: the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FieldWaitForBlank(void)
{
    wr16(still_frame_count, (u16)(rd16(still_frame_count) + 1) & 0x83FF);
    inc8(frame_ready);
    while (rd8(frame_ready) != 0) {
    }
}

/*
 * @routine C0:EC77 FieldSendCreditsLine
 * WHAT IT DOES: Sends one line of the staff names, already made into tiles, to the third
 * background's map.
 * HOW: The line always starts at the beginning of the work area; its place on the map and
 * its length were put in work RAM by the routine that made it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSendCreditsLine(void)
{
    wr16(VMADDL, rd16(credits_line_place));
    wr8(VMAIN, 0x80);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, LO(VMDATAL));
    wr16(A1T7L, PTR(layer3_row_or_credits_tiles));
    wr8(A1B7, BANK(layer3_row_or_credits_tiles));
    wr16(DAS7L, rd16(credits_line_size));
    wr8(MDMAEN, START_CHANNEL_7);
}

/*
 * @routine C0:ECA3 FieldSendSprites
 * WHAT IT DOES: Sends the frame's sprite table to the screen.
 * HOW: All 544 bytes from page 7 of work RAM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSendSprites(void)
{
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    wr8(DMAP7, 0x00);
    wr8(BBAD7, LO(OAMDATA));
    wr16(A1T7L, PTR(sprite_table));
    wr8(A1B7, 0x00);
    wr16(DAS7L, 0x0220);
    wr8(MDMAEN, START_CHANNEL_7);
}

/*
 * @routine C0:ECCC FieldLineInterrupt
 * WHAT IT DOES: The line interrupt on the map, near the bottom of the picture: turns the
 * screen off a little early and sends small changes of the map.
 * HOW: Nothing is done while line interrupts are held off, or when the interrupt is not
 * the timer's. It switches itself off until the next vertical blank, waits for the line's
 * end and blacks the screen out. Then, frame about, the map tiles that changed go out or
 * the pictures of the map's moving tiles: the bit that says which set of line tables comes
 * next decides.
 * WAITS: the end of the line.
 * Entry: all registers are saved. Exit: they are as they were.
 */
void FieldLineInterrupt(void)
{
    if ((rd8(line_interrupt_off) & 0x80) != 0) {
        return;
    }
    if ((rd8(TIMEUP) & 0x80) == 0) {
        return;
    }
    wr8(NMITIMEN, INTERRUPTS_LINE);
    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
    wr8(INIDISP, DISPLAY_OFF);
    wr8(HDMAEN, 0);
    if ((rd8(line_table_state) & 0x01) == 0) {
        FieldSendTileChanges();
    } else {
        FieldMoveTilesEntry();
    }
}

/*
 * @routine C0:ED14 FieldNothing
 * WHAT IT DOES: Nothing. Nothing is known to call it.
 * HOW: A lone return between two routines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldNothing(void)
{
}
