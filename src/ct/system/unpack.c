/* The unpacker: every packed picture, map, table and program of the game goes through it. */
#include "ct.h"

enum {
    GROUP = 8,                  /* pieces one byte of flags speaks for */
    RUN_SHAPE = 0xC0,           /* the two top bits of the closing byte: clear for runs of 3 to 18 bytes */
    LEFT_OVER = 0x3F            /* the rest of it: the pieces in a last, shorter group, 0 at the very end */
};

/* A plain byte goes out through the work RAM port, which steps on by itself. */
static void put(u32 packed)
{
    wr8(WMDATA, rd8(packed));
}

/* Unpacks from x on to y on and gives back where the output ended. long_runs: a run's length has five bits
   and its distance eleven, else four and twelve. */
static u16 unpack(u8 from, u16 x, u8 to, u16 y, bool long_runs)
{
    u32 base = AT(from, 0);
    bool new_group = true;
    u16 far = long_runs ? 0x07FF : 0x0FFF;
    int shift = long_runs ? 3 : 4;

    for (;;) {
        u8 flags;
        bool run;

        if (new_group) {
            wr8(unpack_pieces_left, GROUP);
            new_group = false;
        }
        if (x == rd16(unpack_part_end)) {
            u8 left = rd8(base + x) & LEFT_OVER;

            if (left == 0) {
                return y;
            }
            wr8(unpack_pieces_left, left);
            {
                u16 end = rd16(base + 1 + x);

                wr16(unpack_part_end, (u16)(end + rd16(unpack_source)));
            }
            x += 3;
            continue;
        }
        flags = rd8(base + x);
        if (flags == 0) {
            for (int i = 1; i <= GROUP; i++) {
                put(base + i + x);
            }
            {
                bool past_bank = false;     /* data that runs over its bank's end takes the carry along */

                x = add16(x, GROUP + 1, &past_bank);
                y = add16(y, GROUP, &past_bank);
            }
            continue;
        }
        x++;
        run = flags & 1;
        wr8(unpack_flags, flags >> 1);
        for (;;) {
            if (run) {
                u16 back, count;

                wr8(unpack_run_length, (u8)((rd8(base + 1 + x) >> shift) + 2));
                wr16(unpack_run_back, rd16(base + x) & far);
                back = (u16)(y - rd16(unpack_run_back));
                wr16(unpack_run_back, x);
                count = rd16(unpack_run_length);
                move_up(AT(to, y), AT(to, back), (u32)count + 1);
                y = (u16)(y + count + 1);
                wr16(WMADDL, y);
                x = (u16)(rd16(unpack_run_back) + 2);
            } else {
                put(base + x);
                y++;
                x++;
            }
            if (dec8(unpack_pieces_left) == 0) {
                new_group = true;
                break;
            }
            flags = rd8(unpack_flags);
            wr8(unpack_flags, flags >> 1);
            run = flags & 1;
        }
    }
}

/*
 * @routine C3:0557 SystemUnpackData
 * WHAT IT DOES: Unpacks one piece of the game's packed data into work RAM.
 * HOW: The data begins with the offset of its closing byte, whose top bits choose between two shapes of run.
 * Then come groups of eight pieces, each led by a byte of flags, lowest bit first: a clear bit is a plain
 * byte, a set one a run copied from what is already unpacked, two bytes with its distance and its length less
 * three. A flag byte of 0 is eight plain bytes. At the closing byte, a count other than 0 says that one more,
 * shorter group follows, and the next word where that one ends; a count of 0 is the end. Plain bytes go
 * through the work RAM port and runs as a block move, after which the port is set again. The original has the
 * loop four times, for the two banks and the two shapes of run.
 * WAITS: no.
 * Entry: the data's 24-bit address, the address it is to go to and its bank (0 for $7E, 1 for $7F) in work
 * RAM. Exit: the length unpacked in work RAM; the registers are kept.
 */
void SystemUnpackData(void)
{
    u16 x, y;
    u8 from, bank;
    bool long_runs;

    x = (u16)(rd16(unpack_source) + 2);
    wr16(unpack_part_end, (u16)(x + rd16(rd24(unpack_source))));
    y = rd16(unpack_target);
    wr16(WMADDL, y);
    wr8(unpack_run_length + 1, 0);
    from = rd8(unpack_source_bank);
    long_runs = (rd8(AT(from, rd16(unpack_part_end))) & RUN_SHAPE) != 0;
    bank = rd8(unpack_target_bank);
    wr8(WMADDH, bank);
    y = unpack(from, x, bank & 1 ? 0x7F : 0x7E, y, long_runs);
    wr16(unpacked_size, (u16)(y - rd16(unpack_target)));
}
