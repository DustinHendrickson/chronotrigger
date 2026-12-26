/* Playing a song: what of its samples is there already, and the room for the others. */
#include "ct.h"

enum {
    SLOTS_END = 16 * 2,         /* sixteen samples a song, a word each */
    MOVE = 7,                   /* kind of block: moves within the sound processor's memory */
    FIRST_COUNT = 0xE0          /* ends a block and opens the next one */
};

/* Hands the next count to the sound program and waits for it to be taken. */
static void step(void)
{
    u8 count = rd8(sound_step_count);

    wr8(sound_step_count, SoundStep(count));
}

/* Puts a word into ports 2 and 3. */
static void put_word(u16 value)
{
    wr8(APUIO2, LO(value));
    wr8(APUIO3, HI(value));
}

/*
 * Copies the song's sample numbers from its list to the list of what it needs, and those not in the sound
 * processor's memory to the list of what is missing.
 */
static void list_needed(void)
{
    u16 last;
    u16 entry;
    u16 i;

    for (i = SLOTS_END; i != 0; i -= 2) {
        wr16(sound_needed_samples - 2 + i, 0);
        wr16(sound_missing_samples - 2 + i, 0);
    }
    for (last = SLOTS_END; last != 0; last -= 2) {
        if (rd16(sound_slot_samples - 2 + last) != 0) {
            break;
        }
    }
    wr16(sound_length_scratch, last);
    wr16(sound_data_pointer, PTR(sound_needed_samples));
    wr16(sound_data_bank, PTR(sound_missing_samples));
    entry = (rd16(sound_song_low_byte) & 0xFF00) >> 3;
    wr16(sound_song_list_end, (u16)(entry + SLOTS_END));
    do {
        u16 sample = rd16(sound_song_samples + entry);

        if (sample == 0) {
            break;
        }
        wr16(AT(0x00, rd16(sound_data_pointer)), sample);
        inc16(sound_data_pointer);
        inc16(sound_data_pointer);
        for (i = rd16(sound_length_scratch); i != 0; i -= 2) {
            if (rd16(sound_slot_samples - 2 + i) == sample) {
                break;
            }
        }
        if (i == 0) {
            wr16(AT(0x00, rd16(sound_data_bank)), sample);
            inc16(sound_data_bank);
            inc16(sound_data_bank);
        }
        entry += 2;
    } while (entry != rd16(sound_song_list_end));
}

/* Drops the samples the new song does not need; their places stay as gaps. */
static void drop_unneeded(void)
{
    u16 slot;

    for (slot = 0; slot != SLOTS_END; slot += 2) {
        u16 sample = rd16(sound_slot_samples + slot);
        u16 i;

        if (sample == 0) {
            break;
        }
        for (i = 0; i != SLOTS_END; i += 2) {
            if (rd16(sound_needed_samples + i) == sample) {
                break;
            }
        }
        if (i == SLOTS_END) {
            wr16(sound_slot_samples + slot, 0);
        }
    }
}

/* Whether a gap lies before the last sample that is kept. */
static bool has_gaps(void)
{
    u16 first_free;
    u16 last;

    for (first_free = 0; first_free != SLOTS_END; first_free += 2) {
        if (rd16(sound_slot_samples + first_free) == 0) {
            break;
        }
    }
    wr16(sound_length_scratch, first_free);
    for (last = SLOTS_END; last != 0; last -= 2) {
        if (rd16(sound_slot_samples - 2 + last) != 0) {
            break;
        }
    }
    return last != rd16(sound_length_scratch);
}

/*
 * The sound program does not take the moves: counts all samples as lost and lists all of the song's as
 * missing.
 */
static void start_afresh(void)
{
    u16 entry;
    u16 i;

    put_word(0);
    (void)SoundStep(rd8(sound_step_count));
    entry = (u16)((((u16)(rd16(sound_song_loading) + 1)) & 0x00FF) << 5);
    for (i = SLOTS_END; i != 0; i -= 2) {
        u16 sample = rd16(sound_song_samples - 2 + entry);

        wr16(sound_needed_samples - 2 + i, sample);
        wr16(sound_missing_samples - 2 + i, sample);
        wr16(sound_slot_samples - 2 + i, 0);
        wr16(sound_slot_lengths - 2 + i, 0);
        wr16(sound_slot_places + i, 0);
        entry -= 2;
    }
}

/* Moves the samples that are kept together, so that the free room is in one piece behind them. */
static void close_gaps(void)
{
    u16 to;

    wr8(APUIO1, MOVE);
    wr16(sound_length_scratch, 0);
    for (to = 0; to != SLOTS_END; to += 2) {
        u16 from;
        u16 place;
        u16 length;

        if (rd16(sound_slot_samples + to) != 0) {
            continue;
        }
        from = to;
        do {
            from += 2;
            if (from == SLOTS_END) {
                return;
            }
        } while (rd16(sound_slot_samples + from) == 0);

        /* A move is its source, its target and its length, one step each. */
        put_word(rd16(sound_slot_places + from));
        step();
        if (rd8(sound_length_scratch) == 0) {
            inc8(sound_length_scratch);
            if (rd8(APUIO1) != MOVE) {
                start_afresh();
                return;
            }
        }
        wr16(sound_slot_samples + to, rd16(sound_slot_samples + from));
        wr16(sound_slot_samples + from, 0);
        place = rd16(sound_slot_places + to);
        put_word(place);
        wr16(sound_slot_places + 2 + to, (u16)(place + rd16(sound_slot_lengths + from)));
        step();
        length = rd16(sound_slot_lengths + from);
        wr16(sound_slot_lengths + to, length);
        put_word(length);
        step();
    }
}

/*
 * @routine C7:01A1 SoundPlaySong
 * WHAT IT DOES: Commands $10, $11, $14 and $15: plays a song.
 * HOW: Tells the sound program first; when that song is playing already, it is all done with that. Of the
 * samples that were sent for the song before, those the new one needs too stay, the others are dropped, and
 * the ones that stay are moved together. Then the missing samples are sent, and the song itself. With nothing
 * missing the samples are left as they lie.
 * WAITS: for the sound program all the way through.
 * Entry: the request: song in the second byte; the caller's Y, X and A. A song past the last does nothing.
 * Exit: nothing.
 */
void SoundPlaySong(u16 s1, u16 s2, u16 s3)
{
    u8 song = rd8(sound_value_1);

    if (song >= rd8(sound_song_count)) {
        SoundRequestDone(s1, s2, s3);
        return;
    }
    SoundSongKeepsOther();
    if (SoundAnnounceSong(s1, s2, s3)) {
        return;
    }
    wr8(sound_song_loading, rd8(sound_value_1));
    list_needed();
    if (rd16(sound_missing_samples) == 0) {
        SoundSendSong(s1, s2, s3);
        return;
    }
    drop_unneeded();
    if (has_gaps()) {
        close_gaps();
        wr8(sound_step_count, FIRST_COUNT);
    }
    SoundSendSamples(s1, s2, s3);
}

/*
 * @routine C7:0A39 SoundAnnounceSong
 * WHAT IT DOES: Tells the sound program which song comes, and whether it has to be loaded at all.
 * HOW: A table gives each song's volume and echo delay; another delay than the present one changes the
 * samples' limit first. The request is sent until an answer comes. When port 1 answers with $FF the song is
 * playing already: the sound program is told to go on without data, and the request ends here.
 * WAITS: until the sound program has answered; with the song playing already also until it has gone on.
 * Entry: the request; the caller's Y, X and A. Exit: true when the request has ended, so that the caller must
 * go no further; the count for the first block is ready.
 */
bool SoundAnnounceSong(u16 s1, u16 s2, u16 s3)
{
    enum { TRIES = 0x0400, COUNT_BITS = 0x7F };
    u16 entry = (u16)((rd16(sound_value_1) & 0x007F) * 2);
    u8 delay;
    u8 command;
    u8 count;
    bool answered;

    wr8(sound_value_2, rd8(sound_song_settings + 1 + entry));
    delay = rd8(sound_song_settings + entry) & 0x0F;
    wr8(sound_value_3, delay);
    if (delay != rd8(sound_echo_delay)) {
        SoundEchoDelay(delay);
    }
    do {
        u16 tries = TRIES;

        wr8(APUIO3, rd8(sound_value_3));
        wr8(APUIO2, rd8(sound_value_2));
        wr8(APUIO1, rd8(sound_value_1));
        command = rd8(sound_command);
        wr8(APUIO0, command);
        do {
            answered = rd8(APUIO0) == command;
            tries--;
        } while (!answered && tries != 0);
    } while (!answered);

    wr8(sound_step_count, (u8)(command + 1) & COUNT_BITS);
    if ((rd8(APUIO1) & 0x80) == 0) {
        return false;
    }
    count = rd8(sound_step_count);
    wr8(APUIO0, count);
    count--;
    while (rd8(APUIO0) == count) {
    }
    SoundRequestDone(s1, s2, s3);
    return true;
}
