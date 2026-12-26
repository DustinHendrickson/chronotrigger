/* What the scenes send in the vertical blank: sprites, colours, pictures, and the setting up of line
   transfers. */
#include "ct.h"

enum {
    START_TRANSFER = 0x80,
    SPRITE_BYTES = 0x0200,
    HIGH_BYTES = 0x20,
    CHANNEL = 0x10,             /* from one channel's registers to the next one's */
    ENTRY = 5,
    LIST_END = 0x00FF,
    OFF_SCREEN = 0xE0           /* the line where a sprite is not seen */
};

/*
 * @routine 7E:36CC SceneSetLineTransfers
 * WHAT IT DOES: Sets up the line transfers of a scene.
 * HOW: Goes through a list in the program: five bytes for each channel from the first on, the way, the
 * register, the table's address and bank; the bank serves for the table's pointers too. A way of $FF ends it.
 * WAITS: no.
 * Entry: list where it lies in bank $7E. Exit: where it ended.
 */
u16 SceneSetLineTransfers(u16 list)
{
    u16 channel = 0;

    while (LO(rd16(AT(0x7E, list))) != LIST_END) {
        u32 entry = AT(0x7E, list);
        u16 bank;

        wr16(AT(0x00, DMAP0 + channel), rd16(entry));
        wr16(AT(0x00, A1T0L + channel), rd16(entry + 2));
        bank = rd16(entry + 4);
        wr16(AT(0x00, A1B0 + channel), bank);
        wr16(AT(0x00, DASB0 + channel), bank);
        channel += CHANNEL;
        list += ENTRY;
    }
    return list;
}

/*
 * @routine 7E:380B SceneSendSprites
 * WHAT IT DOES: A blank task: sends the sprite table and starts a new one.
 * HOW: Finishes the last byte of the high table first. After the transfer the sprite that goes in front is
 * set, and the places for the next frame's first sprite.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneSendSprites(void)
{
    (void)SceneFinishHighTable();
    wr16(OAMADDL, 0);
    wr8(A1B7, 0);
    wr16(DMAP7, 0x0400);
    wr16(A1T7L, PTR(sprite_table));
    wr16(DAS7L, SPRITE_BYTES + HIGH_BYTES);
    wr8(MDMAEN, START_TRANSFER);
    wr8(OAMADDH, 0x80);
    wr8(OAMADDL, rd8(front_sprite));
    wr16(sprite_list_next, 0);
    wr16(sprite_bits_next, PTR(sprite_high_table));
}

/*
 * @routine 7E:3843 SceneHideSprites
 * WHAT IT DOES: A blank task: puts every sprite of the table in work RAM below the screen.
 * HOW: Makes the matrix product $E0 and lets a transfer write its low byte 512 times, so that column, tile
 * and attributes are $E0 too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneHideSprites(void)
{
    wr8(M7A, 1);
    wr8(M7A, 0);
    wr8(M7B, OFF_SCREEN);
    wr8(A1B7, 0);
    wr8(BBAD7, 0x34);
    wr16(A1T7L, PTR(sprite_table));
    wr16(DAS7L, SPRITE_BYTES);
    wr8(DMAP7, 0x80);
    wr8(MDMAEN, START_TRANSFER);
    wr8(M7B, 0);
}

/*
 * @routine 7E:3870 SceneFinishHighTable
 * WHAT IT DOES: Finishes the last byte of the sprites' high table, which the sprites drawn may have filled in
 * part.
 * HOW: The bits come in from above two at a time; for each sprite missing of the four a pair is shifted in
 * that puts the sprite beyond the left rim.
 * WAITS: no.
 * Entry: the places in both tables in work RAM. Exit: 4, carry set.
 */
struct r_x8_c SceneFinishHighTable(void)
{
    u8 filled = rd8(sprite_list_next) >> 2 & 3;
    u8 bits = rd8(AT(0x00, rd16(sprite_bits_next)));

    while (filled != 4) {
        filled++;
        bits = (u8)((bits >> 1 | 0x80) >> 1);
    }
    wr8(AT(0x00, rd16(sprite_bits_next)), bits);
    return (struct r_x8_c){ filled, true };
}

/*
 * @routine 7E:388B SceneSendColours
 * WHAT IT DOES: A blank task: sends all 256 colours.
 * HOW: One transfer.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneSendColours(void)
{
    wr8(DMAP7, 0);
    wr8(CGADD, 0);
    wr8(A1B7, 0x7E);
    wr8(BBAD7, 0x22);
    wr16(A1T7L, PTR(shown_palettes));
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, START_TRANSFER);
}

/*
 * @routine 7E:38C3 SceneSendGiven
 * WHAT IT DOES: Sends any piece of memory to a register, as told in work RAM.
 * HOW: One transfer.
 * WAITS: no; the light is off or it is the vertical blank.
 * Entry: the way, the register, the address with its bank and the length in work RAM. Exit: nothing.
 */
void SceneSendGiven(void)
{
    wr8(DMAP7, rd8(scene_scratch));
    wr8(BBAD7, rd8(scene_scratch + 2));
    wr16(A1T7L, rd16(scene_scratch + 4));
    wr8(A1B7, rd8(scene_scratch + 6));
    wr16(DAS7L, rd16(scene_scratch + 8));
    wr8(MDMAEN, START_TRANSFER);
}

/*
 * @routine 7E:38E7 SceneSendUnpacked
 * WHAT IT DOES: Sends what was unpacked last to a register, mostly to video memory.
 * HOW: One transfer; address and length are those of the unpacker.
 * WAITS: no; the light is off or it is the vertical blank.
 * Entry: the way and the register in work RAM. Exit: nothing.
 */
void SceneSendUnpacked(void)
{
    wr8(DMAP7, rd8(scene_scratch));
    wr8(BBAD7, rd8(scene_scratch + 2));
    wr16(A1T7L, rd16(unpack_target));
    wr8(A1B7, rd8(unpack_target_high + 1));
    wr16(DAS7L, rd16(unpacked_size));
    wr8(MDMAEN, START_TRANSFER);
}

/*
 * @routine 7E:390B SceneShowPlaneFromPads
 * WHAT IT DOES: Sets the plane's scroll and the point it turns about from low work RAM. Nothing found calls
 * it; the places now hold the joypads and the frame counter.
 * HOW: Writes the registers a byte at a time.
 * WAITS: no.
 * Entry: the four words in work RAM. Exit: nothing.
 */
void SceneShowPlaneFromPads(void)
{
    wr8(BG1HOFS, rd8(pad_buttons));
    wr8(BG1HOFS, rd8(pad_buttons + 1));
    wr8(BG1VOFS, rd8(pad_buttons_put_aside));
    wr8(BG1VOFS, rd8(pad_buttons_put_aside + 1));
    wr8(M7X, rd8(held_buttons));
    wr8(M7X, rd8(held_buttons + 1));
    wr8(M7Y, rd8(frame_count));
    wr8(M7Y, rd8(frame_count + 1));
}
