/* Copies through the screen's transfer hardware that are described in one small record: from memory to video
   memory, and the quick way to fill work RAM with zeros. */
#include "ct.h"

enum {
    LAST_CHANNEL = 0x80,        /* channel 7, as the start register wants it */
    TO_VIDEO_DATA = 0x18,       /* the low half of the video data port */
    FROM_PRODUCT = 0x34         /* the low byte of the screen chip's product */
};

/* The record's memory address and length, and off it goes. Hands back the length. */
static u16 run_transfer(void)
{
    u16 length;

    wr16(A1T7L, rd16(video_copy_from));
    wr8(A1B7, rd8(video_copy_bank));
    length = rd16(video_copy_size);
    wr16(DAS7L, length);
    wr8(MDMAEN, LAST_CHANNEL);
    return length;
}

/*
 * @routine C0:2DC8 FieldCopyToVideo
 * WHAT IT DOES: Copies a block of memory to video memory.
 * HOW: Everything comes from the transfer record: where in video memory, the kind of transfer, the memory
 * address with its bank, and the length.
 * WAITS: no; the screen must be off or in its vertical blank.
 * Entry: the record is filled in. Exit: nothing.
 */
void FieldCopyToVideo(void)
{
    wr16(VMADDL, rd16(video_copy_place));
    wr8(VMAIN, 0x80);
    wr8(DMAP7, rd8(video_copy_mode));
    wr8(BBAD7, TO_VIDEO_DATA);
    run_transfer();
}

/*
 * @routine C0:2DF1 FieldClearMemory
 * WHAT IT DOES: Fills a block of memory with zeros.
 * HOW: The screen chip is given 0 times 0 to multiply, and its product is then copied over the block again
 * and again by the transfer hardware, which goes backwards here, from the port to memory.
 * WAITS: no.
 * Entry: the address, its bank and the length in the transfer record. Exit: a = $80, x = the length.
 */
struct r_a8_x16 FieldClearMemory(void)
{
    u16 length;

    wr8(M7A, 0);
    wr8(M7A, 0);
    wr8(M7B, 0);
    wr8(M7B, 0);
    wr8(DMAP7, 0x80);
    wr8(BBAD7, FROM_PRODUCT);
    length = run_transfer();
    return (struct r_a8_x16){ LAST_CHANNEL, length };
}
