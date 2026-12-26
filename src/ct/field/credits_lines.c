/* Lines of large letters over the map, as the ending uses them for its credits, and the wipe of the third
   layer they are written on. */
#include "ct.h"

enum {
    /* wanted, in the byte of switches */
    WIPE_BOTH = 0x0C,
    WRITE_LINE = 0x10,
    OWN_TEXT = 0x20,        /* the open window shows one of the field's own texts */
    SEND_LINE = 0x20,       /* for the vertical blank */
    WINDOW_ROLLS_UP = 13,

    LINE_BUFFER = 0xD800,
    LETTER_LOOK = 0x2C,     /* the tiles' second byte: palette and priority */
    LETTER_BASE = 0x40,
    TILE_DOT = 0x1B,
    LINE_BREAK = 0x2F       /* a slash; a byte with the top bit set ends the whole text */
};

/* Whether a map tile lies in the view, whose edges count in small tiles. */
static bool in_view(u32 first_edge, u32 last_edge, u32 tile)
{
    u8 edge = (u8)(rd8(first_edge) >> 1);

    if (edge >= rd8(tile)) {
        return false;
    }
    edge = (u8)(rd8(last_edge) >> 1);
    return edge >= rd8(tile);
}

/* The next line of the text as tiles, into work RAM. True when the line ended the text. */
static bool write_line(u16 *at)
{
    move_up(layer3_row_or_credits_tiles, object_tiles_bank_1, 0x20);
    move_up(layer3_row_or_credits_tiles + 0x20, object_tiles_bank_1, 0x20);
    wr16(WMADDL, LINE_BUFFER);
    wr8(WMADDH, 0);
    *at = rd16(credits_text_at);
    for (;;) {
        u8 letter = rd8(staff_names + *at);
        if (letter & 0x80) {
            return true;
        }
        if (letter == LINE_BREAK) {
            return false;
        }
        if (letter == '.') {
            letter = TILE_DOT;
        } else if (letter == ' ') {
            letter = 0;
        } else {
            letter = (u8)(letter - LETTER_BASE);
        }
        wr8(WMDATA, letter);
        wr8(WMDATA, LETTER_LOOK);
        (*at)++;
    }
}

/*
 * @routine C0:274D FieldRunLetterLines
 * WHAT IT DOES: One frame of the credits' work: wipes the letters' layer when a script asks for it, or
 * writes one line of the text. Without either it watches that a chest's text is not left open when the
 * chest has gone out of view.
 * HOW: A wipe clears the tile map in work RAM and lets the vertical blank send it to one or both halves
 * of the layer. A line is turned into tiles: the letters are 64 less than their codes, and blank and full
 * stop have tiles of their own. A slash ends the line; at the end of the text the request is taken back
 * and one row more is left free. If a chest's window is open and the chest is no longer inside the view,
 * the window is made to roll up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldRunLetterLines(void)
{
    u8 switches = rd8(field_state_switches);
    u16 at;

    if (switches & WRITE_LINE) {
        if (write_line(&at)) {
            clear8(field_state_switches, WRITE_LINE);
            FieldPlaceLetterLine(at);
            inc8(credits_row);
            return;
        }
        FieldPlaceLetterLine(at);
        return;
    }
    if (switches & WIPE_BOTH) {
        set8(map_uploads_wanted, (u8)((switches & WIPE_BOTH) << 1));
        MapClearLayerBuffer();
        clear8(field_state_switches, WIPE_BOTH);
        return;
    }
    if (switches & OWN_TEXT) {
        if (!in_view(view_left, view_right, chest_x) || !in_view(view_top, view_bottom, chest_y)) {
            wr8(dialogue_step, WINDOW_ROLLS_UP);
        }
    }
}

/*
 * @routine C0:27EB FieldPlaceLetterLine
 * WHAT IT DOES: Works out where the line of letters goes on the screen and has the vertical blank send
 * it.
 * HOW: The column and row a script has set give the place in the layer's tile map. The size sent is 64
 * bytes less twice the column, up to the right edge. The row goes on by one for the next line.
 * WAITS: no.
 * Entry: x: the offset of the character that ended the line; the text goes on behind it. Exit: nothing.
 */
void FieldPlaceLetterLine(u16 x)
{
    u16 size, row;

    wr16(credits_text_at, (u16)(x + 1));
    wr16(field_scratch_word, rd8(credits_column) & 0x1F);
    row = rd16(credits_row) & 0x3F;
    wr16(credits_line_place, (u16)(row * 32 + rd16(field_scratch_word) + 0x7000));
    size = (u16)(0x40 - rd16(field_scratch_word));
    size = (u16)(size - rd16(field_scratch_word));
    wr16(credits_line_size, size);
    inc8(credits_row);
    set8(map_uploads_wanted, SEND_LINE);
}
