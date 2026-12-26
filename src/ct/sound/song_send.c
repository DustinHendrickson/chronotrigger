/* A song on its way to the sound program: samples, their tables, the notes, the drum kit. */
#include "ct.h"

enum {
    SLOTS_END = 16 * 2,         /* sixteen samples a song, a word each */
    FIRST_COUNT = 0xE0,         /* ends a block and opens the next one */
    TRIES = 0x0400,
    PAIRS = 2, THREES = 3, THREES_WITH_MUSIC = 5,       /* kinds of block */
    SONG_DIRECTORY = 0x1E80, SONG_TUNINGS = 0x1F40, SONG_ENVELOPES = 0x1FC0,
    SONG = 0x2000, DRUM_KIT = 0xF120,
    DATA_BANK = 0xC7
};

/* Hands the next count to the sound program and waits for it to be taken. */
static void step(void)
{
    u8 count = rd8(sound_step_count);

    wr8(sound_step_count, SoundStep(count));
}

/* Puts the head of a block into the ports. */
static void put_head(u8 kind, u16 address)
{
    wr8(APUIO3, HI(address));
    wr8(APUIO2, LO(address));
    wr8(APUIO1, kind);
}

/*
 * Sends the head of a block. Hands back whether the sound program has taken it; if not, the block is ended.
 */
static bool open_block(u8 kind, u16 address)
{
    put_head(kind, address);
    step();
    if (rd8(APUIO1) == kind) {
        return true;
    }
    SoundEndBlock();
    return false;
}

/* Puts a word into ports 1 and 2. */
static void put_pair(u16 value)
{
    wr8(APUIO1, LO(value));
    wr8(APUIO2, HI(value));
}

/* Moves on by a byte; past the bank's end into the next bank, where the data can go over it. */
static u16 next_byte(u16 at, bool crosses)
{
    at++;
    if (crosses && at == 0) {
        inc8(sound_data_bank);
    }
    return at;
}

/* Sends three bytes in a step. */
static u16 send_three(u16 at, bool crosses)
{
    wr8(APUIO1, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, crosses);
    wr8(APUIO2, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, crosses);
    wr8(APUIO3, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, crosses);
    step();
    return at;
}

/*
 * Finds a piece of data by its entry in a table of 24-bit addresses. The offset is handed back, the pointer
 * has the bank.
 */
static u16 find_data(u32 table)
{
    u16 at;

    wr8(sound_data_pointer, rd8(table));
    wr8(sound_data_pointer + 1, rd8(table + 1));
    wr8(sound_data_bank, rd8(table + 2));
    at = rd16(sound_data_pointer);
    wr8(sound_data_pointer, 0);
    wr8(sound_data_pointer + 1, 0);
    return at;
}

/* Whether data that begins here goes over the end of its bank. */
static bool goes_over(u16 at)
{
    return at + rd16(sound_length_scratch) > 0xFFFF;
}

/* The entry of a sample in a table of words, by its number in the song's list. */
static u16 sample_entry(u16 slot)
{
    return (u16)((u16)(rd16(sound_needed_samples + slot) - 1) * 2);
}

/*
 * @routine C7:0008 SoundDoorSamples
 * WHAT IT DOES: Door to the sending of the missing samples.
 * HOW: A jump at a fixed place at the head of the bank. Nothing found calls it.
 * WAITS: for the sound program, as the routine behind it does.
 * Entry: the caller's Y, X and A, saved before. Exit: nothing.
 */
void SoundDoorSamples(u16 s1, u16 s2, u16 s3)
{
    SoundSendSamples(s1, s2, s3);
}

/*
 * @routine C7:000C SoundDoorSong
 * WHAT IT DOES: Door to the sending of a song without its samples.
 * HOW: A jump at a fixed place at the head of the bank. Nothing found calls it.
 * WAITS: for the sound program, as the routine behind it does.
 * Entry: the caller's Y, X and A, saved before. Exit: nothing.
 */
void SoundDoorSong(u16 s1, u16 s2, u16 s3)
{
    SoundSendSong(s1, s2, s3);
}

/*
 * @routine C7:0326 SoundSendSamples
 * WHAT IT DOES: Sends the samples a song still needs, behind those that are there.
 * HOW: Looks for the first free slot, or drops all samples when every slot is taken. Then each missing sample
 * gets the next slot and is sent. The slots behind the last one are cleared and the first free byte is noted.
 * Goes on into the sending of the song.
 * WAITS: for the sound program all the way through.
 * Entry: the list of missing samples; the caller's Y, X and A. Exit: nothing.
 */
void SoundSendSamples(u16 s1, u16 s2, u16 s3)
{
    u16 slot;
    u16 missing;

    wr8(sound_unread_flag, 0);
    for (slot = 0; slot != SLOTS_END; slot += 2) {
        if (rd8(sound_slot_samples + slot) == 0) {
            break;
        }
    }
    if (slot == SLOTS_END) {
        do {
            wr8(sound_slot_samples - 1 + slot, 0);
            slot--;
        } while (slot != 0);
    }
    missing = 0;
    do {
        u16 sample = rd16(sound_missing_samples + missing);

        if (sample == 0) {
            wr16(sound_first_free, rd16(sound_slot_places + slot));
            do {
                wr16(sound_slot_places + 2 + slot, 0);
                wr16(sound_slot_lengths + slot, 0);
                slot += 2;
            } while (slot != SLOTS_END);
            break;
        }
        wr16(sound_slot_samples + slot, sample);
        wr16(sound_slot, slot);
        wr16(sound_missing_place, missing);
        SoundSendSample();
        slot = rd16(sound_slot);
        missing = rd16(sound_missing_place);
        missing += 2;
        slot += 2;
    } while (missing != SLOTS_END);
    wr8(sound_step_count, FIRST_COUNT);
    SoundSendSong(s1, s2, s3);
}

/*
 * Works out where each of the song's samples begins and where it goes on after its end: the sample
 * directory.
 */
static void make_directory(void)
{
    enum { SEARCH_END = 0x40 };
    u16 i;

    wr16(sound_data_pointer, PTR(sound_directory));
    for (i = 0; i != SLOTS_END; i += 2) {
        u16 sample = rd16(sound_needed_samples + i);
        u16 slot;
        u16 place;

        if (sample == 0) {
            break;
        }
        /* The search goes on through the lengths behind the numbers. */
        for (slot = 0; slot != SEARCH_END; slot += 2) {
            if (rd16(sound_slot_samples + slot) == sample) {
                break;
            }
        }
        if (slot == SEARCH_END) {
            wr16(AT(0x00, rd16(sound_data_pointer)), 0);
            inc16(sound_data_pointer);
            inc16(sound_data_pointer);
            wr16(AT(0x00, rd16(sound_data_pointer)), 0);
        } else {
            place = rd16(sound_slot_places + slot);
            wr16(AT(0x00, rd16(sound_data_pointer)), place);
            inc16(sound_data_pointer);
            inc16(sound_data_pointer);
            place = (u16)(place + rd16(sound_sample_loops + (u16)((u16)(sample - 1) * 2)));
            wr16(AT(0x00, rd16(sound_data_pointer)), place);
        }
        inc16(sound_data_pointer);
        inc16(sound_data_pointer);
    }
}

/* Sends a word for each of the song's sixteen samples from a table by sample number. */
static void send_sample_words(u16 target, u32 table)
{
    u16 slot;

    while (!open_block(PAIRS, target)) {
    }
    for (slot = 0; slot != SLOTS_END; slot += 2) {
        put_pair(rd16(table + sample_entry(slot)));
        step();
    }
    wr8(sound_step_count, FIRST_COUNT);
}

/* Sends the song's sequences. */
static void send_sequences(void)
{
    enum { ROOM_BEFORE_EFFECTS = 0x0F00 };
    u16 entry;
    u16 at;
    u16 left;
    bool crosses;

    while (!open_block(THREES, SONG)) {
    }
    entry = rd16(sound_song_loading) & 0x00FF;
    wr16(sound_index_scratch, entry);
    entry = (u16)(entry * 2);
    entry = (u16)(entry + rd16(sound_index_scratch));
    at = find_data(sound_song_addresses + entry);
    wr8(sound_length_scratch, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, true);
    wr8(sound_length_scratch + 1, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, true);
    left = rd16(sound_length_scratch);
    if (left >= ROOM_BEFORE_EFFECTS) {
        inc8(sound_effects_overwritten);
    }
    crosses = goes_over(at);
    do {
        at = send_three(at, crosses);
        left -= 3;
    } while ((left & 0x8000) == 0);
    wr8(sound_step_count, FIRST_COUNT);
}

/* Sends the song's drum kit, 36 bytes. */
static void send_drum_kit(void)
{
    enum { DRUM_KITS = VER(0x1871, 0x182B), STEPS = 12 };
    u16 at;
    int i;

    do {
        at = rd16(sound_song_loading) & 0x00FF;
        wr16(sound_index_scratch, at);
        at = (u16)(at * 2);
        at = (u16)((at + rd16(sound_index_scratch)) * 4);
        wr16(sound_index_scratch, at);
        at = (u16)(at * 2);
        at = (u16)(at + rd16(sound_index_scratch));
        wr8(sound_data_pointer, LO(DRUM_KITS));
        wr8(sound_data_pointer + 1, HI(DRUM_KITS));
        wr8(sound_data_bank, DATA_BANK);
    } while (!open_block(THREES, DRUM_KIT));
    for (i = 0; i < STEPS; i++) {
        at = send_three(at, false);
    }
}

/*
 * @routine C7:037B SoundSendSong
 * WHAT IT DOES: Sends all of a song but its samples: the samples' directory, tunings and envelopes, the
 * sequences, and the drum kit; then has it play.
 * HOW: The directory is made here, the words for each sample come from tables by the sample's number. The
 * slot of the song's first sample is noted, for the exchange of it later. If another set of effects was
 * loaded meanwhile, the first is put back, and also when a song before this one was so long that it lay over
 * the effects; a song that long is noted. A block that is not taken is ended and opened again. At the end
 * echo buffer and samples are compared once more, and other requests are let through again.
 * WAITS: for the sound program all the way through; for the last answer only 1024 looks.
 * Entry: the samples are in place; the caller's Y, X and A. Exit: nothing.
 */
void SoundSendSong(u16 s1, u16 s2, u16 s3)
{
    enum { NO_SONG = 0xE0 };
    u8 first;
    u8 changed;
    u16 i;

    make_directory();
    while (!open_block(PAIRS, SONG_DIRECTORY)) {
    }
    for (i = 0; i != 0x40; i += 2) {
        wr8(APUIO1, rd8(sound_directory + i));
        wr8(APUIO2, rd8(sound_directory + 1 + i));
        step();
    }
    wr8(sound_step_count, FIRST_COUNT);
    send_sample_words(SONG_TUNINGS, sound_sample_tunings);
    send_sample_words(SONG_ENVELOPES, sound_sample_envelopes);

    first = rd8(sound_needed_samples);
    if (first != 0) {
        for (i = SLOTS_END; i != 0; i -= 2) {
            if (rd8(sound_slot_samples - 2 + i) == first) {
                break;
            }
        }
        wr16(sound_first_sample_slot, (u16)(i - 2));
    }

    changed = rd8(sound_effect_set) != 0;
    if (changed != rd8(sound_effect_set_loaded)) {
        wr8(sound_effect_set, changed);
        wr8(sound_effect_set_loaded, changed);
        inc8(sound_effects_overwritten);
    }
    if (rd8(sound_effects_overwritten) != 0) {
        SoundSendEffects();
    }
    send_sequences();
    send_drum_kit();

    wr8(APUIO1, FIRST_COUNT);
    wr8(APUIO0, FIRST_COUNT);
    for (i = TRIES; i != 0; i--) {
        if (rd8(APUIO0) == FIRST_COUNT) {
            break;
        }
    }
    wr8(sound_song_loading, NO_SONG);
    SoundForgetSamples();
    SoundRequestDone(s1, s2, s3);
}

/*
 * @routine C7:0655 SoundSendSample
 * WHAT IT DOES: Sends one sample to the place its slot has.
 * HOW: A table gives the address of each sample, which begins with its length. Length and end are noted; the
 * end is the next slot's place. Three bytes go in each step. A sample that goes over the end of a bank is
 * read on in the next one.
 * WAITS: for the sound program after every step.
 * Entry: the slot, with the sample's number in it. Exit: the sample is there.
 */
void SoundSendSample(void)
{
    u16 slot;
    u16 at;
    u16 left;
    u8 length;
    bool crosses;
    bool carry = false;

    for (;;) {
        u16 entry;

        slot = rd16(sound_slot);
        entry = (u16)(rd16(DP(sound_slot_samples, slot)) - 1);
        wr16(sound_index_scratch, entry);
        entry = (u16)(entry * 2);
        entry = (u16)(entry + rd16(sound_index_scratch));
        wr8(sound_data_pointer, rd8(sound_sample_addresses + entry));
        wr8(sound_data_pointer + 1, rd8(sound_sample_addresses + 1 + entry));
        wr8(sound_data_bank, rd8(sound_sample_addresses + 2 + entry));
        at = rd16(sound_data_pointer);
        wr8(sound_data_pointer, 0);
        wr8(sound_data_pointer + 1, 0);
        slot = rd16(sound_slot);
        wr8(APUIO2, rd8(DP(sound_slot_places, slot)));
        wr8(APUIO3, rd8(DP(sound_slot_places + 1, slot)));
        wr8(APUIO1, THREES);
        step();
        if (rd8(APUIO1) == THREES) {
            break;
        }
        SoundEndBlock();
    }
    length = rd8(rd24(sound_data_pointer) + at);
    wr8(sound_length_scratch, length);
    wr8(DP(sound_slot_lengths, slot), length);
    wr8(DP(sound_slot_places + 2, slot), add8(length, rd8(DP(sound_slot_places, slot)), &carry));
    at = next_byte(at, true);
    length = rd8(rd24(sound_data_pointer) + at);
    wr8(sound_length_scratch + 1, length);
    wr8(DP(sound_slot_lengths + 1, slot), length);
    wr8(DP(sound_slot_places + 3, slot), add8(length, rd8(DP(sound_slot_places + 1, slot)), &carry));
    at = next_byte(at, true);

    left = rd16(sound_length_scratch);
    crosses = goes_over(at);
    do {
        at = send_three(at, crosses);
        left -= 3;
    } while (left != 0);
    wr8(sound_step_count, FIRST_COUNT);
}

/* Sends one word of a sample's data as a block of its own while the music plays; the count is not kept. */
static void send_one_word(u16 target, u32 table_entry)
{
    put_head(PAIRS, target);
    wr8(sound_step_count, SoundStep(FIRST_COUNT));
    put_pair(rd16(table_entry));
    (void)SoundStep(rd8(sound_step_count));
}

/*
 * @routine C7:0755 SoundOtherSample
 * WHAT IT DOES: Command $71: puts another sample in the place of the song's first one, while the song plays
 * on.
 * HOW: Only when a song's samples are there and the new one is not longer than the old. It is sent over the
 * old one, then its entries in the directory, the tunings and the envelopes. The old end stays noted.
 * WAITS: for the sound program all the way through.
 * Entry: the request: the sample's number, from 1, in the second byte; the caller's Y, X and A. Exit:
 * nothing.
 */
void SoundOtherSample(u16 s1, u16 s2, u16 s3)
{
    enum { RECEIVE = 0xFE };
    u8 sample = 0;
    u16 entry;
    u16 at;
    u16 slot;
    u16 end;
    u16 left;
    u16 place;
    bool crosses;
    u16 i;

    if (rd16(sound_slot_samples) != 0) {
        sample = rd8(sound_value_1);
    }
    if (sample == 0) {
        SoundRequestDone(s1, s2, s3);
        return;
    }
    entry = (u8)(sample - 1);
    wr16(sound_index_scratch, entry);
    entry = (u16)(entry * 2);
    wr16(sound_value_2, entry);
    entry = (u16)(entry + rd16(sound_index_scratch));
    wr8(sound_data_pointer, rd8(sound_sample_addresses + entry));
    wr8(sound_data_pointer + 1, rd8(sound_sample_addresses + 1 + entry));
    wr8(sound_data_bank, rd8(sound_sample_addresses + 2 + entry));
    at = rd16(sound_data_pointer);
    wr8(sound_data_pointer, 0);
    wr8(sound_data_pointer + 1, 0);
    wr8(sound_length_scratch, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, true);
    wr8(sound_length_scratch + 1, rd8(rd24(sound_data_pointer) + at));
    at = next_byte(at, true);
    slot = rd16(sound_first_sample_slot);
    end = rd16(sound_length_scratch);
    end = (u16)(end + rd16(DP(sound_slot_places, slot)) - 1);
    if (end >= rd16(DP(sound_slot_places + 2, slot))) {
        SoundRequestDone(s1, s2, s3);
        return;
    }

    wr8(sound_step_count, SoundStep(RECEIVE));
    slot = rd16(sound_first_sample_slot);
    wr8(APUIO2, rd8(DP(sound_slot_places, slot)));
    wr8(APUIO3, rd8(DP(sound_slot_places + 1, slot)));
    wr8(APUIO1, THREES_WITH_MUSIC);
    step();
    wr16(DP(sound_slot_lengths, slot), rd16(sound_length_scratch));
    left = rd16(sound_length_scratch);
    crosses = goes_over(at);
    do {
        at = send_three(at, crosses);
        left -= 3;
    } while (left != 0);

    put_head(PAIRS, SONG_DIRECTORY);
    wr8(sound_step_count, SoundStep(FIRST_COUNT));
    slot = rd16(sound_first_sample_slot);
    put_pair(rd16(DP(sound_slot_places, slot)));
    step();
    place = rd16(DP(sound_slot_places, slot));
    entry = rd16(sound_value_2);
    put_pair((u16)(place + rd16(sound_sample_loops + entry)));
    (void)SoundStep(rd8(sound_step_count));
    send_one_word(SONG_TUNINGS, sound_sample_tunings + entry);
    send_one_word(SONG_ENVELOPES, sound_sample_envelopes + entry);

    wr8(APUIO1, FIRST_COUNT);
    wr8(APUIO0, FIRST_COUNT);
    for (i = TRIES; i != 0; i--) {
        if (rd8(APUIO0) == FIRST_COUNT) {
            break;
        }
    }
    while (rd8(APUIO0) == FIRST_COUNT) {
    }
    slot = rd16(sound_first_sample_slot);
    wr8(DP(sound_slot_samples, slot), rd8(sound_value_1));
    SoundRequestDone(s1, s2, s3);
}

/*
 * @routine C7:09DA SoundStep
 * WHAT IT DOES: One step of sending data: gives the sound program the count and waits for it to be taken.
 * HOW: The count goes into port 0 and comes back from there. The next one goes round after $7F.
 * WAITS: for the sound program, without a limit.
 * Entry: the count; the data is in the other ports. Exit: the next count.
 */
u8 SoundStep(u8 count)
{
    wr8(APUIO0, count);
    while (rd8(APUIO0) != count) {
    }
    return (u8)(count + 1) & 0x7F;
}

/*
 * @routine C7:09EA SoundEndBlock
 * WHAT IT DOES: Goes past a block that the sound program has not taken, so that it can be opened again.
 * HOW: One step with the present count; the next count is the one that ends a block.
 * WAITS: for the sound program, without a limit.
 * Entry: the count. Exit: the count is $E0.
 */
void SoundEndBlock(void)
{
    u8 count = rd8(sound_step_count);

    wr8(APUIO0, count);
    while (rd8(APUIO0) != count) {
    }
    wr8(sound_step_count, FIRST_COUNT);
}
