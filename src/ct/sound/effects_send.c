/* The game's two sets of sound effects: which one the sound program has, and sending the other. */
#include "ct.h"

enum { FIRST_COUNT = 0xE0 };    /* ends a block and opens the next one */

/* Hands the next count to the sound program and waits for it to be taken. */
static void step(void)
{
    u8 count = rd8(sound_step_count);

    wr8(sound_step_count, SoundStep(count));
}

/* Sends a set, three bytes in a step. It begins with its length. */
static void send_set(u32 set)
{
    u16 at = 0;
    u16 left;

    wr8(sound_length_scratch, rd8(set));
    wr8(sound_length_scratch + 1, rd8(set + 1));
    wr8(sound_data_pointer, LO(PTR(set) + 2));
    wr8(sound_data_pointer + 1, HI(PTR(set) + 2));
    wr8(sound_data_bank, BANK(set));
    left = rd16(sound_length_scratch);
    do {
        wr8(APUIO1, rd8(rd24(sound_data_pointer) + at));
        at++;
        wr8(APUIO2, rd8(rd24(sound_data_pointer) + at));
        at++;
        wr8(APUIO3, rd8(rd24(sound_data_pointer) + at));
        at++;
        step();
        left -= 3;
    } while (left != 0);
    wr8(sound_effects_overwritten, 0);
    wr8(sound_step_count, FIRST_COUNT);
}

/*
 * @routine C7:08E3 SoundChangeEffects
 * WHAT IT DOES: Command $70: loads the other set of effects, if it is not there already, while the music
 * plays on.
 * HOW: 0 asks for the first set, anything else for the second. The sound program is told to take data,
 * then the set is sent and the transfer ended.
 * WAITS: for the sound program all the way through, and at the end until it has taken up its work again.
 * Entry: the request: the set in the second byte; the caller's Y, X and A. Exit: nothing.
 */
void SoundChangeEffects(u16 s1, u16 s2, u16 s3)
{
    enum { RECEIVE = 0xFE, TRIES = 0x0400 };
    u8 set = rd8(sound_value_1) != 0;

    if (set != rd8(sound_effect_set_loaded)) {
        u16 tries;

        wr8(sound_effect_set, set);
        wr8(sound_effect_set_loaded, set);
        wr8(APUIO0, RECEIVE);
        while (rd8(APUIO0) != RECEIVE) {
        }
        wr8(sound_step_count, (RECEIVE + 1) & 0x7F);
        SoundSendEffects();
        wr8(APUIO1, FIRST_COUNT);
        wr8(APUIO0, FIRST_COUNT);
        for (tries = TRIES; tries != 0; tries--) {
            if (rd8(APUIO0) == FIRST_COUNT) {
                break;
            }
        }
        while (rd8(APUIO0) == FIRST_COUNT) {
        }
    }
    SoundRequestDone(s1, s2, s3);
}

/*
 * @routine C7:0922 SoundSendEffects
 * WHAT IT DOES: Sends the set of effects that is wanted.
 * HOW: Goes to $2F00 of the sound processor's memory: for command $70 in the kind of block that lets the
 * music play on, else, with a song, in the plain kind. A block that is not taken is ended and opened again.
 * WAITS: for the sound program after every step.
 * Entry: which set; the command; the count. Exit: the effects are no longer marked as overwritten.
 */
void SoundSendEffects(void)
{
    enum { EFFECTS_PAGE = 0x2F, EFFECT_SET = 0x70, THREES = 3, THREES_WITH_MUSIC = 5 };

    for (;;) {
        u8 kind;

        wr8(APUIO3, EFFECTS_PAGE);
        wr8(APUIO2, 0);
        kind = rd8(sound_command) == EFFECT_SET ? THREES_WITH_MUSIC : THREES;
        wr8(APUIO1, kind);
        wr8(sound_block_kind, kind);
        step();
        kind = rd8(sound_block_kind);
        if (rd8(APUIO1) == kind) {
            break;
        }
        SoundEndBlock();
    }
    send_set(rd8(sound_effect_set) == 0 ? sound_effects_one : sound_effects_two);
}
