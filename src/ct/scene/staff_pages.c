/* The short staff list: one of five pages of names, shown for a second and a half each time the scene is
   called. */
#include "ct.h"

enum {
    CHANNEL_7 = 0x80,
    PAGES = 5,
    PAGE_FRAMES = 90,
    TEXT_ENDS = 0xFF,
    LINE_ENDS = 0x00,
    SPACE = 0x20,
    TASK_FADE_IN = 0x347A,
    TASK_FADE_AND_END = 0x34E3,
    TASK_PAGE_WAIT = VER(0x6BE5, 0x6B75)
};

/*
 * @routine 7E:6B04 SceneStaffPageSetUp
 * WHAT IT DOES: Shows the next page of the short staff list: the names in the ground layer and the duties
 * above them in small sprites.
 * HOW: The page's number is counted on each time and goes from 5 back to 1. The map and the sprites are
 * emptied with blocks of the ROM and of the program, then the page's two texts are written straight to the
 * picture and the sprite memory. Two tasks see to the fade in and to the end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneStaffPageSetUp(void)
{
    enum { SPRITE_TILES = 0x0036 };
    u32 page;
    u16 number;

    wr16(VMADDL, 0x0000);
    SceneStaffLetters();
    wr16(VMADDL, 0x0100);
    wr16(unpack_target, 0x0300);
    SceneSendWidenedTiles(SPRITE_TILES);

    wr16(VMADDL, 0x0400);
    wr16(DMAP7, 0x1809);
    wr16(A1T7L, 0x0000);
    wr8(A1B7, 0xD2);
    wr16(DAS7L, 0x0800);
    wr8(MDMAEN, CHANNEL_7);
    wr16(OAMADDL, 0x0100);
    wr16(DMAP7, 0x0408);
    wr16(A1T7L, 0x0000);
    wr8(A1B7, 0xD2);
    wr16(DAS7L, 0x0020);
    wr8(MDMAEN, CHANNEL_7);
    wr16(OAMADDL, 0x0000);
    wr16(DMAP7, 0x0408);
    wr16(A1T7L, 0x4565);
    wr8(A1B7, 0x7E);
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, CHANNEL_7);
    wr8(WMADDH, 0x7E);

    number = (u16)((rd16(race_points_or_text_place) & 0x00FF) + 1);
    if (number == PAGES + 1) {
        number = 1;
    }
    wr16(race_points_or_text_place, number);
    page = 2 * (u32)(number - 1);
    wr16(WMADDL, rd16(staff_page_names + page));
    SceneStaffWriteNames();
    wr16(WMADDL, rd16(staff_page_duties + page));
    wr16(OAMADDL, 0x0000);
    SceneStaffWriteDuties();

    wr8(TM, 0x11);
    wr8(BG1SC, 0x04);
    wr8(OBSEL, 0x00);
    wr16(scene_fade_frames, 0x0101);
    SceneAddFrameTask(TASK_FADE_IN);
    SceneAddFrameTask(TASK_PAGE_WAIT);
    SceneStaffNothing();
}

/*
 * @routine 7E:6BE4 SceneStaffNothing
 * WHAT IT DOES: Nothing: the common way out of the staff page's set-up and of its task.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneStaffNothing(void)
{
}

/*
 * @routine 7E:6BE5 SceneStaffPageWait
 * WHAT IT DOES: A frame task: after 90 frames it becomes the task that fades the staff page out and ends the
 * scene.
 * HOW: Looks at the frame count. The sprite list is started over each frame.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
 */
struct r_y16_drop SceneStaffPageWait(u16 y, u16 s1)
{
    wr16(sprite_list_next, 0);
    wr16(sprite_bits_next, 0x0900);
    if (rd16(frame_count) != PAGE_FRAMES) {
        SceneStaffNothing();
        return (struct r_y16_drop){ y, false };
    }
    return (struct r_y16_drop){ SceneReplaceFrameTask(TASK_FADE_AND_END, y, s1), true };
}

/*
 * @routine 7E:6BF9 SceneStaffLetters
 * WHAT IT DOES: Sets the staff page's four shades and sends the small letters for its sprites.
 * HOW: Black, white and two greys, for the ground and for the sprites. The letters are unpacked and the first
 * 512 bytes of them sent.
 * WAITS: no.
 * Entry: the picture memory's address set. Exit: nothing.
 */
void SceneStaffLetters(void)
{
    enum { BLACK = 0x0000, WHITE = 0x77BD, LIGHT_GREY = 0x4631, DARK_GREY = 0x1CE7 };
    enum { PACKED_LETTERS = VER(0xAE, 0xB4) };

    wr16(shown_palettes, BLACK);
    wr16(sprite_shades, BLACK);
    wr16(shown_palettes + 2, WHITE);
    wr16(sprite_shades + 2, WHITE);
    wr16(shown_palettes + 4, LIGHT_GREY);
    wr16(sprite_shades + 4, LIGHT_GREY);
    wr16(shown_palettes + 6, DARK_GREY);
    wr16(sprite_shades + 6, DARK_GREY);
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    wr8(VMAIN, 0x80);
    wr8(unpack_target_high + 1, 0x7F);
    wr16(unpack_target, 0x0200);
    SceneUnpack(PACKED_LETTERS);
    wr16(unpacked_size, 0x0200);
    SceneSendUnpacked();
}

/*
 * @routine 7E:6C4D SceneStaffWriteNames
 * WHAT IT DOES: Writes a staff page's names into the ground layer's map.
 * HOW: Each line of the text begins with its place in the picture memory and ends with 0; 255 ends the text.
 * A space is the empty tile.
 * WAITS: no.
 * Entry: work RAM's reading place at the text. Exit: nothing.
 */
void SceneStaffWriteNames(void)
{
    enum { FIRST_LETTER = 0x40 };
    u8 byte;

    while ((byte = rd8(WMDATA)) != TEXT_ENDS) {
        wr8(VMADDL, byte);
        wr8(VMADDH, rd8(WMDATA));
        while ((byte = rd8(WMDATA)) != LINE_ENDS) {
            if (byte == SPACE) {
                byte = FIRST_LETTER;
            }
            wr8(VMDATAL, (u8)(byte - FIRST_LETTER));
            wr8(VMDATAH, 0);
        }
    }
}

/*
 * @routine 7E:6C71 SceneStaffWriteDuties
 * WHAT IT DOES: Writes a staff page's duties as small sprites, straight to the sprite memory.
 * HOW: Each line of the text begins with its column and its line on the screen and ends with 0; 255 ends the
 * text. Letters are 5 dots apart; a space only moves on.
 * WAITS: no.
 * Entry: work RAM's reading place at the text, the sprite memory's address set. Exit: nothing.
 */
void SceneStaffWriteDuties(void)
{
    enum { FIRST_LETTER = 0x21, LETTER_WIDTH = 5 };
    u8 byte;

    while ((byte = rd8(WMDATA)) != TEXT_ENDS) {
        wr8(sprite_offset_x, byte);
        wr8(sprite_offset_y, rd8(WMDATA));
        while ((byte = rd8(WMDATA)) != LINE_ENDS) {
            if (byte != SPACE) {
                wr8(OAMDATA, rd8(sprite_offset_x));
                wr8(OAMDATA, rd8(sprite_offset_y));
                wr8(OAMDATA, (u8)(byte - FIRST_LETTER));
                wr8(OAMDATA, 0);
            }
            wr8(sprite_offset_x, (u8)(rd8(sprite_offset_x) + LETTER_WIDTH));
        }
    }
}
