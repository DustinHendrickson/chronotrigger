/* Lines of text made of sprites: letters of different widths, small and tall. */
#include "ct.h"

enum {
    TEXT_ENDS = 0x40,           /* what the text's bytes mean besides letters */
    TEXT_PLACE = 0x00,
    TEXT_NEXT_LINE = 0x2F,
    TEXT_SPACE = 0x20,
    LINE_HEIGHT = 16,
    SPACE_WIDTH = 8,
    LARGE = 0x80,               /* a sprite's two bits, shifted in from the top */
    SMALL = 0x00,
    NARROW = 9                  /* a letter less wide than this is two small sprites, one below the other */
};

/* The sprite just written gets its size bit, and the list goes on. */
static u16 finish_sprite(u16 sprite, u8 size)
{
    u16 place = rd16(sprite_bits_next);
    u8 bits = rd8(AT(0x7E, place));

    place = rd16(sprite_bits_next);
    wr8(AT(0x7E, place), (u8)(size | bits >> 2));
    sprite += 4;
    if ((sprite & 0x0F) == 0) {
        inc16(sprite_bits_next);
    }
    return sprite;
}

/* The next letter begins one dot behind this one. */
static void step_over(u16 letter)
{
    u8 width = rd8(letter_widths + letter);

    wr8(sprite_offset_x, (u8)(width + rd8(sprite_offset_x) + 1));
}

/*
 * @routine 7E:64BF SceneFutureDrawText
 * WHAT IT DOES: A frame task: draws the words that say the future refused to change.
 * HOW: Hands the text to the routine for text.
 * WAITS: no.
 * Entry: nothing. Exit: the next free place in the sprite list.
 */
u16 SceneFutureDrawText(void)
{
    enum { TEXT_FUTURE_REFUSED = VER(0x6644, 0x65D4) };

    return SceneTextDraw(TEXT_FUTURE_REFUSED).y;
}

/*
 * @routine 7E:64C5 SceneTextEnd
 * WHAT IT DOES: The end of a text drawn with sprites: keeps the next free place in the sprite list.
 * HOW: One store.
 * WAITS: no.
 * Entry: y the place. Exit: nothing.
 */
void SceneTextEnd(u16 y)
{
    wr16(sprite_list_next, y);
}

/*
 * @routine 7E:64CA SceneTextDraw
 * WHAT IT DOES: Draws a text with sprites, letter by letter.
 * HOW: 0 sets the place of the text by the two bytes after it, a stroke begins the next line at the same
 * column, a space is 8 dots, and an at sign ends the text. The place is kept in the routine's own
 * instructions, so a text that names none goes where the last one began. A table gives each letter's width,
 * another its tile. A wide letter is one large sprite; a narrow one is two small ones.
 * WAITS: no.
 * Entry: text where it lies. Exit: x the place after the text, y the next free place in the sprite list.
 */
struct r_x16_y16 SceneTextDraw(u16 text)
{
    u16 sprite = rd16(sprite_list_next);
    u8 byte, line;

    wr8(sprite_offset_x, rd8(text_column));
    wr8(sprite_offset_y, rd8(text_line));
    while ((byte = rd8(AT(0x7E, text++))) != TEXT_ENDS) {
        if (byte == TEXT_PLACE) {
            byte = rd8(AT(0x7E, text++));
            wr8(text_column, byte);
            wr8(sprite_offset_x, byte);
            byte = rd8(AT(0x7E, text++));
            wr8(text_line, byte);
            wr8(sprite_offset_y, byte);
            continue;
        }
        if (byte == TEXT_NEXT_LINE) {
            wr8(sprite_offset_x, rd8(text_column));
            line = rd8(sprite_offset_y);
            wr8(sprite_offset_y, (u8)(line + LINE_HEIGHT));
            continue;
        }
        if (byte == TEXT_SPACE) {
            wr8(sprite_offset_x, (u8)(rd8(sprite_offset_x) + SPACE_WIDTH));
            continue;
        }
        wr8(sprite_table + 2 + sprite, rd8(letter_tiles + byte));
        wr8(sprite_table + 3 + sprite, rd8(text_attributes));
        wr8(sprite_table + sprite, rd8(sprite_offset_x));
        wr8(sprite_table + 1 + sprite, rd8(sprite_offset_y));
        if (!((u8)(rd8(letter_widths + byte) - NARROW) & 0x80)) {
            step_over(byte);
            sprite = finish_sprite(sprite, LARGE);
            continue;
        }
        sprite = finish_sprite(sprite, SMALL);
        wr8(sprite_table + sprite, rd8(sprite_offset_x));
        line = rd8(sprite_offset_y);
        wr8(sprite_table + 1 + sprite, (u8)(line + 8));
        wr8(sprite_table + 2 + sprite, (u8)(rd8(sprite_before_tile + sprite) + 0x10));
        wr8(sprite_table + 3 + sprite, rd8(sprite_before_attributes + sprite));
        step_over(byte);
        sprite = finish_sprite(sprite, SMALL);
    }
    SceneTextEnd(sprite);
    return (struct r_x16_y16){ text, sprite };
}
