/* What the menus send to the video memory: the queue of transfers, the colours and the shading of
   the windows. */
#include "ct.h"

enum {
    QUEUE = 0x0C00,             /* where the queue lies in work RAM; $0D11 says how much of it is used */
    ORDER_BYTES = 8,
    WORK_RAM = 0x7E,
    CHANNEL_7 = 0x80
};

/*
 * @routine C2:8385 MenuQueueTransfer
 * WHAT IT DOES: Puts one of the menus' fixed transfers into the queue for the next vertical blank.
 * HOW: Eight bytes from this bank: where in video memory, where from (address and bank), how much; the
 * eighth byte is not used.
 * WAITS: no.
 * Entry: order is the record's address in this bank. Exit: A with $FF in its high byte; x and y just past
 * the bytes read and written.
 */
struct r_a16_x8_y8 MenuQueueTransfer(u16 order)
{
    struct r_a16_y16 to = MenuQueueFree();

    move_up(AT(WORK_RAM, to.y), AT(0xC2, order), (u32)to.a + 1);
    MenuQueueCount();
    return (struct r_a16_x8_y8){ 0xFF00, LO(order + ORDER_BYTES), LO(to.y + ORDER_BYTES) };
}

/*
 * @routine C2:838E MenuQueueTransferFromRam
 * WHAT IT DOES: The same for a transfer whose record a screen has made in work RAM.
 * HOW: As above, from bank $7E.
 * WAITS: no.
 * Entry: order is the record's address in work RAM. Exit: nothing.
 */
void MenuQueueTransferFromRam(u16 order)
{
    struct r_a16_y16 to = MenuQueueFree();

    move_up(AT(WORK_RAM, to.y), AT(WORK_RAM, order), (u32)to.a + 1);
    MenuQueueCount();
}

/*
 * @routine C2:8395 MenuQueueCount
 * WHAT IT DOES: Counts the transfer just put into the queue.
 * HOW: The bytes used go up by eight.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuQueueCount(void)
{
    wr8(transfer_queue_bytes, (u8)(rd8(transfer_queue_bytes) + ORDER_BYTES));
}

/*
 * @routine C2:83A2 MenuQueueFree
 * WHAT IT DOES: Finds the first free place in the queue of transfers.
 * HOW: The queue's beginning and the bytes used.
 * WAITS: no.
 * Entry: nothing. Exit: A 7, one less than a record's length, as a block move wants it; Y the place.
 */
struct r_a16_y16 MenuQueueFree(void)
{
    u16 used = rd16(transfer_queue_bytes) & 0x00FF;

    return (struct r_a16_y16){ ORDER_BYTES - 1, (u16)(QUEUE + used) };
}

/*
 * @routine C2:8663 MenuSendQueue
 * WHAT IT DOES: Sends everything in the queue to video memory.
 * HOW: The queue is taken from its last record to its first, each by its own transfer on channel 7, two bytes
 * at a time. It is marked empty before.
 * WAITS: no.
 * Entry: y comes back if the queue is empty. Exit: the bank the first record sent from, else y.
 */
u8 MenuSendQueue(u8 y)
{
    u8 used = rd8(transfer_queue_bytes);
    u16 record;

    if (used == 0) {
        return y;
    }
    wr8(transfer_queue_bytes, 0);
    wr16(DMAP7, 0x1801);        /* two registers, VMDATAL first */
    record = (u16)(used + QUEUE - ORDER_BYTES);
    do {
        wr16(VMADDL, rd16(DP(menu_work, record)));
        wr16(A1T7L, rd16(DP(menu_work + 2, record)));
        y = rd8(DP(menu_work + 4, record));
        wr8(A1B7, y);
        wr16(DAS7L, rd16(DP(menu_work + 5, record)));
        wr8(MDMAEN, CHANNEL_7);
        record -= ORDER_BYTES;
    } while (record >= QUEUE);
    return y;
}

/*
 * @routine C2:86A9 MenuSendColours
 * WHAT IT DOES: Sends all colours to the screen if a screen has changed any.
 * HOW: The mark for it is cleared; if it was set, 512 bytes go from $9480 to the colour memory by channel 7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendColours(void)
{
    u8 changed = rd8(palettes_changed);

    wr8(palettes_changed, 0);
    if (changed == 0) {
        return;
    }
    wr16(DMAP7, 0x2200);        /* one register, CGDATA */
    wr16(A1T7L, 0x9480);
    wr16(DAS7L, 0x0200);
    wr8(A1B7, WORK_RAM);
    wr8(CGADD, 0);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C2:86DD MenuBuildWindowShading
 * WHAT IT DOES: Builds the line table that shades the menu's windows, light at the top and dark at the
 * bottom.
 * HOW: Channel 0 is set to write CGADSUB and COLDATA from work RAM. There are two tables, used in turn, so
 * that the one on the screen is never changed. A list at $9D99 says what stands on the screen from top to
 * bottom, two bytes for each part, ended by a byte with its top bit set. After a 0 comes the number of lines
 * of a gap, which gets the shade in the middle of the scale, none. After anything else comes the height of a
 * window: it is cut into sixteen strips by adding up sixteenths, each with the next shade of the scale from
 * the ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBuildWindowShading(void)
{
    enum { SHADES = 0x20 };     /* sixteen, a word each */
    u16 out = 0, part = 0;

    move_up(shading_scale, shading_scale_values, SHADES);
    wr16(DMAP0, 0x3101);
    wr16(A1B0, 0x007E);
    if (rd16(shading_table_shown) == 0) {
        out = 0x0100;
    }
    wr16(shading_table_shown, out);
    wr16(shading_height_sum, 0);

    for (;;) {
        u8 kind = rd8(shading_plan + part);

        if (kind & 0x80) {
            return;
        }
        if (kind != 0) {
            u16 i;

            wr16(shading_strip_height, (u16)((rd16(shading_plan + 1 + part) & 0x00FF) << 4));
            for (i = 0; i < SHADES; i += 2) {
                u16 sum = rd16(shading_height_sum);
                u16 sixteenth = rd16(shading_strip_height);

                sum = (u16)(sum + sixteenth);
                wr16(shading_height_sum, sum);
                wr8(shading_tables + out, HI(sum));
                wr8(shading_height_sum + 1, 0);
                wr16(shading_tables + 1 + out, rd16(shading_scale + i));
                out += 3;
            }
        } else {
            wr16(shading_tables + out, rd16(shading_plan + 1 + part));
            wr16(shading_tables + 1 + out, rd16(shading_scale + 16));
            out += 3;
        }
        part += 2;
    }
}
