/*
 * transfer.c: taking songs, samples, tables and effects from the S-CPU while
 * the driver runs.
 *
 * The S-CPU sends blocks. A block opens with a kind in port 1 and an address
 * in ports 2 and 3; each step after it brings one to three bytes. Port 0
 * counts the steps, always below $80, and the driver answers each with the
 * same count. $E0 in port 0 ends a block and brings the next one's kind and
 * address; $E0 in port 1 then ends the transfer.
 *
 * The routines that take data are quick because they store with fixed
 * addresses that they write into their own instructions first. The C keeps
 * such an address in a variable and writes the instructions as they do.
 */
#include "driver.h"

enum {
    BLOCK_END = 0xE0, TRANSFER_END = 0xE0,
    MODE_RESET = 0xF0, RESET_COUNT = 0xFF,
    DATA_COUNTS = 0x7F,             /* counts of data steps: bit 7 is clear */
    STEP_READY = 0xEE,              /* in port 1: the first step was seen */
    LOWEST_PAGE = SampleDirectory >> 8,     /* below it lies the driver */
    EFFECTS_PAGE = EffectTracks >> 8,
    HALF_PAGE = 0x80
};

/* The S-CPU was reset and wants the boot program: SetDriverMode does not
   come back from this. */
static void give_up_if_reset(u8 count)
{
    if (count == RESET_COUNT && rd8(PORT1) == MODE_RESET) {
        wr8(zParam1, MODE_RESET);
        SetDriverMode();
    }
}

/* Port 0, read until two reads agree. */
static u8 steady_count(void)
{
    u8 count;

    do {
        count = rd8(PORT0);
    } while (rd8(PORT0) != count);
    return count;
}

/* Waits for the next step; false at the end of the block. While the music
   plays on, timer 0 is looked at too. */
static bool next_step(u8 *count, bool playing)
{
    for (;;) {
        do {
            if (playing && rd8(COUNTER0) != 0)
                TickInTransfer();
        } while (rd8(PORT0) == *count);
        *count = steady_count();
        if (*count <= DATA_COUNTS)
            return true;
        if (*count == BLOCK_END)
            return false;
        give_up_if_reset(*count);
    }
}

/*
 * @routine SPC:100E ReceiveTransfer
 * WHAT IT DOES: Command $FE, and part of starting a song: takes blocks of data from the
 * S-CPU into memory.
 * HOW: Waits for the count that follows the last one; the last one itself is answered
 * again, in case the S-CPU missed it. Port 1 is the block's kind, answered in port 1:
 * $E0 ends the transfer, else its low three bits pick from TransferModes: 1 to 3 for
 * that many bytes a step, 5 for three with the music playing on, 7 for moves within
 * memory, the rest skip. An address below $1E00 is skipped too, to protect the driver.
 * One in page $2F brings new effects, so those that play are stopped first. The kind's
 * routine is entered by RET once the S-CPU has moved on, with the way back to the next
 * block at $1029 pushed before it; port 1 then says $EE. While a song is being started
 * the echo's time is counted between blocks.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the last count, for a command its number. Exit: nothing kept; the ports
 * cleared.
 */
void ReceiveTransfer(u8 last)
{
    u8 count;

    wr8(zTemp, (last + 1) & DATA_COUNTS);
    for (;;) {
        count = rd8(PORT0);
        if (count == 0 || rd8(PORT0) != count)
            continue;
        if (rd8(PORT0) == last)
            wr8(PORT0, last);
        else if (count == rd8(zTemp))
            break;
    }

    for (;;) {
        u16 to;
        u8 kind;

        if (rd8(zModeFlags) & MODE_ECHO_WAIT)
            CountEchoTime();
        to = rd16(PORT2);
        wr16(zTransferTo, to);
        kind = rd8(PORT1);
        if (kind == TRANSFER_END)
            break;
        wr8(PORT1, kind);
        wr8(PORT0, count);
        kind &= 7;
        if (high_byte(to) < LOWEST_PAGE) {
            kind = 0;
        } else if (high_byte(to) == EFFECTS_PAGE) {
            StopUpperEffects();
            StopLowerEffects();
        }
        (void)rd16_high_first(TransferModes + 2 * kind);
        while (rd8(PORT0) == count)
            ;
        count = steady_count();
        wr8(PORT1, STEP_READY);
        switch (kind) {
        case 1: ReceiveBytes(&count); break;
        case 2: ReceiveWords(&count); break;
        case 3: ReceiveTriples(&count); break;
        case 5: ReceiveWhilePlaying(&count); break;
        case 7: MoveBlocks(&count); break;
        default: SkipTransfer(&count); break;
        }
    }
    wr8(PORT1, 0);
    wr8(PORT0, count);
    ClearPorts();
}

/* Three bytes a step into place. first, second and third are the operands of
   the three stores, which move on by half a page at a time. */
static void receive_triples(u8 *count, u16 first, u16 second, u16 third, bool playing)
{
    u16 to = rd16(zTransferTo);
    u8 at = 0;

    wr16(first, to);
    wr16(second, to);
    wr16(third, to);
    do {
        u8 value = rd8(PORT1);

        wr8((u16)(to + at++), value);
        wr8(PORT0, *count);
        value = rd8(PORT2);
        wr8((u16)(to + at++), value);
        value = rd8(PORT3);
        wr8((u16)(to + at++), value);
        if (at >= HALF_PAGE) {
            u8 low = rd8(first) ^ HALF_PAGE;

            at -= HALF_PAGE;
            to += HALF_PAGE;
            if (low < HALF_PAGE) {
                (void)increase(first + 1);
                (void)increase(second + 1);
                (void)increase(third + 1);
            }
            wr8(first, low);
            wr8(second, low);
            wr8(third, low);
        }
    } while (next_step(count, playing));
}

/*
 * @routine SPC:107C ReceiveTriples
 * WHAT IT DOES: Takes a block of three bytes a step: samples, songs and effects.
 * HOW: Ports 1 to 3 are stored by three instructions whose addresses are written into
 * them first and moved on every 128 bytes. The answer goes out after the first byte is
 * safe, since the S-CPU writes port 1 last.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
 * at $1029, X the block's end.
 */
void ReceiveTriples(u8 *count)
{
    receive_triples(count, Triples1, Triples2, Triples3, false);
}

/*
 * @routine SPC:10EC ReceiveWhilePlaying
 * WHAT IT DOES: Takes a block of three bytes a step without stopping the music: the game
 * loads its other set of effects this way.
 * HOW: ReceiveTriples again, but while it waits for the next step it looks at timer 0
 * and gives every tick to TickInTransfer. Effects and commands stand still.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
 * at $1029, X the block's end.
 */
void ReceiveWhilePlaying(u8 *count)
{
    receive_triples(count, Playing1, Playing2, Playing3, true);
}

/*
 * @routine SPC:1167 ReceiveWords
 * WHAT IT DOES: Takes a block of two bytes a step: tables.
 * HOW: As ReceiveTriples, from ports 1 and 2, with two stores whose page is moved on
 * every 256 bytes. The answer goes out once both bytes have been read.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
 * at $1029, X the block's end.
 */
void ReceiveWords(u8 *count)
{
    u16 to = rd16(zTransferTo);
    u8 at = 0;

    wr16(Words1, to);
    wr16(Words2, to);
    do {
        u8 value = rd8(PORT1);

        wr8((u16)(to + at++), value);
        value = rd8(PORT2);
        wr8(PORT0, *count);
        wr8((u16)(to + at++), value);
        if (at == 0) {
            to += 0x100;
            (void)increase(Words1 + 1);
            (void)increase(Words2 + 1);
        }
    } while (next_step(count, false));
}

/*
 * @routine SPC:11B2 ReceiveBytes
 * WHAT IT DOES: Takes a block of one byte a step.
 * HOW: From port 1 through zTransferTo; the answer goes out before the port is read, so
 * the S-CPU may already have changed it.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
 * at $1029, X the block's end.
 */
void ReceiveBytes(u8 *count)
{
    u8 at = 0;

    do {
        u8 value;

        wr8(PORT0, *count);
        value = rd8(PORT1);
        wr8((u16)(rd16(zTransferTo) + at), value);
        if (++at == 0)
            (void)increase(zTransferTo + 1);
    } while (next_step(count, false));
}

/*
 * @routine SPC:11E4 SkipTransfer
 * WHAT IT DOES: Lets a block pass that must not be stored.
 * HOW: Answers every count up to the block's end and stores nothing.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step. Exit: to the next block at $1029, X the block's
 * end.
 */
void SkipTransfer(u8 *count)
{
    do {
        wr8(PORT0, *count);
        while (rd8(PORT0) == *count)
            ;
        *count = steady_count();
        if (*count > DATA_COUNTS && *count != BLOCK_END)
            give_up_if_reset(*count);
    } while (*count != BLOCK_END);
}

/* One of a move's two addresses goes into the instruction that uses it. */
static u16 set_operand(u16 operand, u16 pointer)
{
    u16 address = rd16(pointer);

    wr16(operand, address);
    return address;
}

/*
 * @routine SPC:1206 MoveBlocks
 * WHAT IT DOES: Moves blocks within the memory, to close the gaps between samples a new
 * song does not need.
 * HOW: Three steps a move: the address to move from (the block's own), the one to move
 * to, and the length, each in ports 2 and 3. Whole pages are copied forwards, then the
 * rest from its end backwards, with addresses one less, by instructions that are written
 * first. The next move's address follows, or the block's end.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zTransferTo the address to move from. Exit: to
 * the next block at $1029, X the last count.
 */
void MoveBlocks(u8 *count)
{
    for (;;) {
        u16 from, to, length;
        u8 at;

        wr16(zMoveTo, rd16(PORT2));
        wr8(PORT0, *count);
        if (NextTransferWord(count))
            return;
        length = rd16(PORT2);
        wr16(zTemp, length);
        wr8(PORT0, *count);

        if (high_byte(length) != 0) {
            from = set_operand(MovePagesFrom, zTransferTo);
            to = set_operand(MovePagesTo, zMoveTo);
            do {
                at = 0;
                do {
                    copy8((u16)(to + at), (u16)(from + at));
                } while (++at != 0);
                (void)increase(zTransferTo + 1);
                (void)increase(zMoveTo + 1);
                (void)increase(MovePagesFrom + 1);
                (void)increase(MovePagesTo + 1);
                from += 0x100;
                to += 0x100;
            } while (decrease(zTemp + 1) != 0);
        }
        (void)decrease16(zTransferTo);
        (void)decrease16(zMoveTo);
        from = set_operand(MoveRestFrom, zTransferTo);
        to = set_operand(MoveRestTo, zMoveTo);
        for (at = rd8(zTemp); at != 0; at--)
            copy8((u16)(to + at), (u16)(from + at));

        if (NextTransferWord(count))
            return;
        wr16(zTransferTo, rd16(PORT2));
        wr8(PORT0, *count);
        if (NextTransferWord(count))
            return;
    }
}

/*
 * @routine SPC:1275 NextTransferWord
 * WHAT IT DOES: Waits for the next step of a move.
 * HOW: The count changed and read twice the same; a count of data that has changed again
 * in between is waited out like the one before it. The carry is set for the block's end;
 * for a step it is cleared by a CLRC that hides in the operand of a MOV.
 * WAITS: for the S-CPU.
 * Entry: X the last count. Exit: X the count now, C set at the block's end.
 */
bool NextTransferWord(u8 *count)
{
    for (;;) {
        bool steady;

        while (rd8(PORT0) == *count)
            ;
        do {
            *count = rd8(PORT0);
            steady = rd8(PORT0) == *count;
        } while (*count > DATA_COUNTS && !steady);
        if (*count <= DATA_COUNTS) {
            if (steady)
                return false;
        } else {
            if (*count == BLOCK_END)
                return true;
            give_up_if_reset(*count);
        }
    }
}
