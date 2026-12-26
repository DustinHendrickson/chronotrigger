/* The battle's messages: a text is printed into a buffer of its own and shown in the band above the
   picture. */
#include "ct.h"

enum {
    BATTLE_TEXTS = 0xEF11,      /* the list of the battle's own messages */
    BATTLE_TEXTS_BANK = 0xCE,
    OTHER_TEXTS_BANK = 0xCC,
    BAND_OPEN = 0x10            /* the message band is shown */
};

/*
 * @routine CD:01A5 BattleGfxMessageTime
 * WHAT IT DOES: How long a message stays, by the player's setting of the message speed.
 * HOW: Bits 3 to 5 of a setting pick one of eight numbers of frames, $20 to $FF.
 * WAITS: no.
 * Entry: a, of which only the high byte goes into the table's index. Exit: a the frames; c bit 2 of the
 * setting.
 */
struct r_a8_c BattleGfxMessageTime(u16 a)
{
    u8 setting = rd8(message_settings);

    return (struct r_a8_c){ rd8(message_times + W(HI(a), (setting >> 3) & 7)), (setting >> 2) & 1 };
}

/*
 * @routine CD:01B3 BattleGfxMessage
 * WHAT IT DOES: Shows a battle message, waits until its time is over or a button is pressed, and takes it
 * away.
 * HOW: Some messages have a sound, from a table by message. After 16 frames the time by the player's setting
 * begins; a button ends it early. Message 8 always stays 60 frames. Another 16 frames pass after the band has
 * closed.
 * WAITS: for the message's time or the A button, and 34 frames besides.
 * Entry: a the message; its high byte goes into the table's index. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxMessage(u16 a)
{
    enum { NO_SOUND = 0xFF, IN_THE_MIDDLE = 0x80, FIXED_TIME_MESSAGE = 8, FIXED_TIME = 60 };
    struct r_a8_c time;
    struct r_a16_c r;
    u16 h;
    u8 sound, frames, message = LO(a);

    wr16(text_list_pointer, BATTLE_TEXTS);
    wr8(text_list_bank, BATTLE_TEXTS_BANK);
    sound = rd8(message_sounds + a);
    if (sound != NO_SOUND) {
        BattleGfxPlaySound(sound, IN_THE_MIDDLE);
    }
    h = BattleGfxPrepareMessage(message);
    h = BattleGfxPrintMessage(LO(h));
    r = BattleGfxWaitSixteenFrames(h, false);
    time = BattleGfxMessageTime(r.a);
    wr8(shake_setting, time.a);
    r.c = message >= FIXED_TIME_MESSAGE;
    if (message == FIXED_TIME_MESSAGE) {
        r = BattleGfxWaitFrames(W(HI(r.a), FIXED_TIME), r.c);
    } else {
        frames = rd8(shake_setting);
        do {
            r = BattleGfxWaitFrameWithMenus(W(HI(r.a), frames), r.c);
            if (rd8(battle_buttons) & 0x80) {
                break;
            }
            frames--;
        } while (frames != 0);
    }
    wr8(message_band_open, 0);
    wr8(message_timed, 0);
    inc8(load_line_tables);
    return BattleGfxWaitSixteenFrames(r.a, r.c);
}

/*
 * @routine CD:020A BattleGfxWaitSixteenFrames
 * WHAT IT DOES: Lets 16 frames pass.
 * HOW: Calls the routine that waits for a frame and does the menu's work in it.
 * WAITS: 16 frames.
 * Entry: a, of which only the high byte counts, and carry. Exit: both as the last frame leaves them.
 */
struct r_a16_c BattleGfxWaitSixteenFrames(u16 a, bool c)
{
    struct r_a16_c r = { a, c };
    u8 frames;

    for (frames = 0x10; frames != 0; frames--) {
        r = BattleGfxWaitFrameWithMenus(W(HI(r.a), frames), r.c);
    }
    r.a = W(HI(r.a), 0);
    return r;
}

/*
 * @routine CD:0215 BattleGfxMessageStay
 * WHAT IT DOES: Shows a battle message and goes on with the battle; the frame routine takes it away in time.
 * HOW: Prints it, leaves the number of frames for the countdown and starts that. Nothing is known to use
 * this.
 * WAITS: three frames.
 * Entry: a the message. Exit: nothing.
 */
void BattleGfxMessageStay(u8 a)
{
    struct r_a8_c time;
    u16 h;

    wr16(text_list_pointer, BATTLE_TEXTS);
    wr8(text_list_bank, BATTLE_TEXTS_BANK);
    h = BattleGfxPrepareMessage(a);
    h = BattleGfxPrintMessage(LO(h));
    time = BattleGfxMessageTime(h);
    wr8(message_countdown, time.a);
    inc8(message_timed);
    BattleGfxWaitFrameWithMenus(W(HI(h), time.a), time.c);
}

/*
 * @routine CD:0235 BattleGfxClearMessageFar
 * WHAT IT DOES: Clears the message band's tiles, for callers in other banks.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearMessageFar(void)
{
    BattleGfxClearMessage();
}

/*
 * @routine CD:0239 BattleGfxClearMessage
 * WHAT IT DOES: Clears the tiles the messages are printed into.
 * HOW: 1024 bytes, eight stretches of 128 side by side, from the end of each to its beginning.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearMessage(void)
{
    u16 at, i;

    for (at = 0x80; at != 0; at -= 2) {
        for (i = 0; i < 0x400; i += 0x80) {
            wr16(message_tiles_before + i + at, 0);
        }
    }
}

/*
 * @routine CD:025E BattleGfxPrepareMessage
 * WHAT IT DOES: Gets the text printer ready to print a message into the message band's tiles.
 * HOW: Hands it the message's number and the buffer, clears the buffer and lets the printer begin.
 * WAITS: no.
 * Entry: a the message; the list of texts is chosen. Exit: a: high byte from the printer, low byte the
 * letters a call may print: $40 in the US version, $14 in the Japanese one.
 */
u16 BattleGfxPrepareMessage(u8 a)
{
    struct r_a16_x8_y8 r;

    wr8(text_number, a);
    wr8(message_timed, 0);
    wr8(text_colour_kind, 0);
    wr16(text_letters_pointer, PTR(message_tiles_upper));
    wr8(text_letters_pointer_bank, BANK(message_tiles_upper));
    wr8(text_manner, 0);
    BattleGfxClearMessage();
    r = WorldTextStartEntry();
    return W(HI(r.a), VER(0x40, 0x14));
}

/*
 * @routine CD:027F BattleGfxPrintMessage
 * WHAT IT DOES: Prints the prepared message and opens the message band.
 * HOW: The printer does the letters it was given in one call; two frames send the tiles, then the band's mark
 * is set and the screen's layout is loaded anew.
 * WAITS: two frames.
 * Entry: a the letters to print. Exit: A's high byte.
 */
u16 BattleGfxPrintMessage(u8 a)
{
    struct r_a16_c r;
    u16 h;

    wr8(text_letters_per_call, a);
    h = WorldTextStepEntry();
    r = BattleGfxEffectWaitFrame(h, false);
    r = BattleGfxEffectWaitFrame(r.a, r.c);
    wr8(message_band_open, BAND_OPEN);
    inc8(load_line_tables);
    return r.a;
}

/*
 * @routine CD:0295 BattleGfxEnemySpeech
 * WHAT IT DOES: Shows a line that an enemy speaks in battle and goes on; explanations stay away meanwhile.
 * HOW: Counts itself as a message on the screen. The line that is shown already is not printed again. The
 * time by the player's setting is left for the countdown.
 * WAITS: eleven frames if it prints.
 * Entry: a the line. Exit: A's high byte.
 */
u16 BattleGfxEnemySpeech(u16 a)
{
    struct r_a8_c time;
    struct r_a16_c r;
    u16 h;

    inc8(speech_shown);
    wr16(text_list_pointer, VER(0xCBC9, 0xD000));
    wr8(text_list_bank, OTHER_TEXTS_BANK);
    if (LO(a) == rd8(speech_line)) {
        return a;
    }
    wr8(speech_line_next, LO(a));
    h = BattleGfxPrepareMessage(LO(a));
    h = BattleGfxPrintMessage(LO(h));
    r = BattleGfxWaitFrames(W(HI(h), 8), false);
    time = BattleGfxMessageTime(r.a);
    wr8(message_countdown, time.a);
    wr8(speech_line, rd8(speech_line_next));
    inc8(message_timed);
    r = BattleGfxWaitFrameWithMenus(W(HI(r.a), time.a), time.c);
    return r.a;
}

/*
 * @routine CD:02CB BattleGfxHelpMessage12
 * WHAT IT DOES: Shows battle message 12 as an explanation above the windows, unless an enemy's speech is
 * there.
 * HOW: Leaves the message's number and goes on with the common part.
 * WAITS: no.
 * Entry: a what is explained, and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxHelpMessage12(u16 a, bool c)
{
    enum { MESSAGE = 0x0C };

    if (rd16(speech_shown) != 0) {
        return (struct r_a16_c){ a, c };
    }
    wr8(shake_setting, MESSAGE);
    return BattleGfxHelpMessage(W(HI(a), MESSAGE), LO(a));
}

/*
 * @routine CD:02D8 BattleGfxHelpMessage11
 * WHAT IT DOES: Shows battle message 11 as an explanation above the windows, unless an enemy's speech is
 * there.
 * HOW: Leaves the message's number and runs into the common part.
 * WAITS: no.
 * Entry: a what is explained, and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxHelpMessage11(u16 a, bool c)
{
    enum { MESSAGE = 0x0B };

    if (rd16(speech_shown) != 0) {
        return (struct r_a16_c){ a, c };
    }
    wr8(shake_setting, MESSAGE);
    return BattleGfxHelpMessage(W(HI(a), MESSAGE), LO(a));
}

/* The explanation is prepared: open the band and let each frame print one more letter. */
static struct r_a16_c open_help(u16 h)
{
    wr8(message_band_open, BAND_OPEN);
    inc8(load_line_tables);
    wr8(help_printing, 1);
    return (struct r_a16_c){ W(HI(h), 1), false };
}

/*
 * @routine CD:02E3 BattleGfxHelpMessage
 * WHAT IT DOES: Shows one of the battle's own messages as an explanation, printed letter by letter.
 * HOW: Notes what is explained; the same thing again, or $FF for nothing, prints nothing. The frames that
 * follow print the text.
 * WAITS: no.
 * Entry: a, of which only the high byte counts; s1 what is explained, pushed before the jump. The message's
 * number lies in a scratch place. Exit: A's high byte; c set when nothing was printed.
 */
struct r_a16_c BattleGfxHelpMessage(u16 a, u8 s1)
{
    enum { NOTHING = 0xFF };
    u8 message;

    if (s1 == rd8(help_subject)) {
        return (struct r_a16_c){ W(HI(a), s1), true };
    }
    wr8(help_subject, s1);
    if (s1 == NOTHING) {
        return (struct r_a16_c){ W(HI(a), s1), true };
    }
    wr16(text_list_pointer, BATTLE_TEXTS);
    message = rd8(shake_setting);
    wr8(text_list_bank, BATTLE_TEXTS_BANK);
    return open_help(BattleGfxPrepareMessage(message));
}

/*
 * @routine CD:0310 BattleGfxTechHelp
 * WHAT IT DOES: Shows the explanation of a tech above the windows, printed letter by letter, unless an
 * enemy's speech is there.
 * HOW: As the other explanations, with the texts of the techs: the tech's number is the text's.
 * WAITS: no.
 * Entry: a the tech or $FF, and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxTechHelp(u16 a, bool c)
{
    enum { NOTHING = 0xFF };

    if (rd16(speech_shown) != 0) {
        return (struct r_a16_c){ a, c };
    }
    if (LO(a) == rd8(help_subject)) {
        return (struct r_a16_c){ a, true };
    }
    wr8(help_subject, LO(a));
    if (LO(a) == NOTHING) {
        return (struct r_a16_c){ a, true };
    }
    wr16(text_list_pointer, VER(0x3A09, 0x3800));
    wr8(text_list_bank, OTHER_TEXTS_BANK);
    return open_help(BattleGfxPrepareMessage(LO(a)));
}

/*
 * @routine CD:04DF BattleGfxPrintHelpLetter
 * WHAT IT DOES: Prints one more letter of an explanation, if one is being printed.
 * HOW: The printer says whether letters are left. The countdown that takes the text away starts anew each
 * time.
 * WAITS: no.
 * Entry: a, of which only the high byte counts, and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxPrintHelpLetter(u16 a, bool c)
{
    struct r_a8_c time;
    u16 h;

    if (rd8(help_printing) == 0) {
        return (struct r_a16_c){ W(HI(a), 0), c };
    }
    wr8(text_letters_per_call, 1);
    h = WorldTextStepEntry();
    wr8(help_printing, rd8(text_stop));
    time = BattleGfxMessageTime(h);
    wr8(message_countdown, time.a);
    inc8(message_timed);
    return (struct r_a16_c){ W(HI(h), time.a), time.c };
}
