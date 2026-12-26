/* The objects' new pictures on their way to video memory. */
#include "ct.h"

/*
 * @routine C0:B1B2 ObjectPicturesUpload
 * WHAT IT DOES: Sends the pictures of the objects that have taken a new step of their moving picture to video
 * memory.
 * HOW: Goes through a short list, two transfers for each entry, with channel 7. The list ends with an entry
 * of 0, and is marked as empty afterwards.
 * WAITS: no; the transfers hold the processor until they are over.
 * Entry: the list; y = the caller's. Exit: y, or the low byte of the last transfer's size.
 */
u8 ObjectPicturesUpload(u8 y)
{
    u16 entry = 0;

    wr8(VMAIN, 0x80);
    wr8(BBAD7, 0x18);
    wr8(DMAP7, 0x01);
    wr8(A1B7, 0x7F);
    while (rd8(DP(object_upload_waiting, entry)) != 0) {
        u16 size;

        wr16(VMADDL, rd16(DP(object_upload_place, entry)));
        wr16(A1T7L, rd16(DP(object_upload_from, entry)));
        wr16(DAS7L, rd16(DP(object_upload_size, entry)));
        wr8(MDMAEN, 0x80);
        wr16(VMADDL, rd16(DP(object_upload_place_second, entry)));
        wr16(A1T7L, rd16(DP(object_upload_from_second, entry)));
        size = rd16(DP(object_upload_size_second, entry));
        wr16(DAS7L, size);
        wr8(MDMAEN, 0x80);
        y = LO(size);
        entry = (u16)(entry + 2);
    }
    wr8(object_upload_waiting, 0);
    return y;
}
