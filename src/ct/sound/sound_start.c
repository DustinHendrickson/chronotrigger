/* At reset: the sound program and what goes with it, sent through the sound processor's boot program. */
#include "ct.h"

/* Waits until the sound processor has answered with the number it was given. */
static void wait_for_answer(u8 count)
{
    while (rd8(APUIO0) != count) {
    }
}

/*
 * Sends one block's bytes the way the boot program takes them: the byte in port 1, its number in port 0.
 * Hands back the number that opens the next block: past the last one's, and never 0.
 */
static u8 send_boot_block(u16 block)
{
    bool carry = false;
    u8 count = 0;
    u16 offset = 2;
    u8 length;

    wr8(sound_data_pointer, rd8(sound_boot_blocks + block));
    wr8(sound_data_pointer + 1, rd8(sound_boot_blocks + 1 + block));
    wr8(sound_data_bank, BANK(sound_boot_blocks));
    /* The block starts with its length; the end is counted from that word. */
    length = rd8(rd24(sound_data_pointer));
    wr8(sound_length_scratch, add8(length, 2, &carry));
    length = rd8(rd24(sound_data_pointer) + 1);
    wr8(sound_length_scratch + 1, add8(length, 0, &carry));
    do {
        wr8(APUIO1, rd8(rd24(sound_data_pointer) + offset));
        wr8(APUIO0, count);
        wait_for_answer(count);
        count++;
        offset++;
    } while (offset != rd16(sound_length_scratch));

    count = (u8)(count + 3);
    if (count == 0) {
        count = 1;
    }
    return count;
}

/*
 * @routine C7:0000 SoundDoorStart
 * WHAT IT DOES: Door to the routine that starts the sound processor.
 * HOW: A jump at a fixed place at the head of the bank.
 * WAITS: for the sound processor, as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void SoundDoorStart(void)
{
    SoundStart();
}

/*
 * @routine C7:0038 SoundStart
 * WHAT IT DOES: Brings the sound processor up at reset: sends it the sound program, a set of effects and the
 * samples that are always there, starts it, and sets up the record of what the sound processor holds.
 * HOW: Writes $FF and $F0 to ports 0 and 1 until the boot program's $AA and $BB show: after a reset button
 * the sound program is still running, and that pair sends it back to the boot program. Six blocks follow, by
 * a table of their addresses and one of their targets: program to $0200, effects to $2F00, samples to $4700,
 * their directory to $1E00, envelopes to $1F80, tunings to $1F00. Each has its length in front. Then the boot
 * program is told to jump to $0200. The 256 bytes of the record are cleared from the top down, and the first
 * free place for a song's samples is put after the fixed ones. The echo delay starts at 5, which puts the
 * start of the echo buffer, the samples' limit, at $C900. No song is loaded.
 * WAITS: for the sound processor after every byte, without a limit; then a short fixed pause.
 * Entry: nothing. Exit: nothing; every register is as it was.
 */
void SoundStart(void)
{
    enum { BLOCKS_END = 6 * 2, FIRST_COUNT = 0xCC, PROGRAM = 0x0200, SAMPLES = 0x4700 };
    enum { RECORD_BYTES = 0x0100, ECHO_DELAY = 5, MEMORY_END = 0xF1, PAUSE = 0x0800, NO_SONG = 0xE0 };
    u8 count = FIRST_COUNT;
    u16 block;
    u16 i;
    u16 first_free;

    do {
        wr8(APUIO1, 0xF0);
        wr8(APUIO0, 0xFF);
    } while (rd16(APUIO0) != 0xBBAA);

    for (block = 0; block != BLOCKS_END; block += 2) {
        wr8(APUIO2, rd8(sound_boot_targets + block));
        wr8(APUIO3, rd8(sound_boot_targets + 1 + block));
        wr8(APUIO1, count);
        wr8(APUIO0, count);
        wait_for_answer(count);
        count = send_boot_block(block);
    }

    /* 0 in port 1 starts what is at the address. */
    wr8(APUIO3, HI(PROGRAM));
    wr8(APUIO2, LO(PROGRAM));
    wr8(APUIO1, 0);
    wr8(APUIO0, count);
    wait_for_answer(count);
    wr8(APUIO0, 0);

    for (i = RECORD_BYTES; i != 0; i--) {
        wr8(sound_command - 1 + i, 0);
    }
    first_free = (u16)(rd16(sound_fixed_samples) + SAMPLES);
    wr16(sound_song_samples_start, first_free);
    wr16(sound_slot_places, first_free);
    wr16(sound_first_free, first_free);
    /* The sound program gets a moment to set itself up. */
    for (i = PAUSE; i != 0; i--) {
    }
    wr8(sound_unread_byte, 0);
    wr8(sound_home_bank, 0xC7);
    wr8(sound_echo_delay, ECHO_DELAY);
    wr8(sound_sample_limit, MEMORY_END - ECHO_DELAY * 8);
    wr8(sound_echo_delay_high, 0);
    wr8(sound_song_loading, NO_SONG);
    /* The saved Y, X and A, which go back as they were. */
    SoundRequestDone(0, 0, 0);
}
