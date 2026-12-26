/* What the menus do in every vertical blank, the joypad, and the clock that counts the time played. */
#include "ct.h"

enum { SOFT_RESET = 0x3030 };   /* L, R, Select and Start together */

/*
 * @routine C2:840E MenuVerticalBlank
 * WHAT IT DOES: The menus' vertical blank: sends what the screens have got ready, reads the joypad, counts
 * the clock.
 * HOW: It works on a stack of its own at $1DFD, since the tasks' stacks are small. Where the tasks have not
 * finished the last frame ($0D01 still set) nothing is sent. Afterwards the line transfers go on again, less
 * the one-time request in their top bit, and $0D01 tells the tasks that a new frame has begun. The brightness
 * is $0D10, and 0 there switches the picture off. A short count that keeps sounds apart goes down too.
 * WAITS: for the hardware to finish reading the joypad.
 * Entry: it is an interrupt; the registers are kept for whatever it broke into. Exit: nothing.
 */
void MenuVerticalBlank(u8 a, u16 x, u16 y)
{
    enum { NO_PICTURE = 0x80 };
    u8 brightness, low_y = LO(y);

    (void)a;
    (void)x;
    wr16(interrupted_stack, stack_pointer());
    (void)rd8(RDNMI);
    inc8(menu_frame_count);
    wr8(INIDISP, NO_PICTURE);
    if (!(rd8(menu_frame_ready) & 0x80)) {
        wr8(HDMAEN, 0);
        low_y = MenuSendFrame();
        wr8(HDMAEN, rd8(line_table_marks) & 0x7F);
        wr8(menu_frame_ready, 0xFF);
    }
    MenuFrameInput(low_y);
    wr8(BGMODE, 0x09);
    brightness = rd8(menu_brightness);
    if (brightness == 0) {
        brightness = NO_PICTURE;
    }
    wr8(INIDISP, brightness);
    if (rd8(effect_pause) != 0) {
        dec8(effect_pause);
    }
    (void)rd16(interrupted_stack);       /* back to the stack it broke into */
}

/*
 * @routine C2:8472 MenuTimerInterrupt
 * WHAT IT DOES: The menus' timer interrupt, which they have no use for.
 * HOW: It returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTimerInterrupt(void)
{
}

/*
 * @routine C2:8473 MenuFrameInput
 * WHAT IT DOES: Reads the joypad for the menus and sees to buttons that repeat while they are held.
 * HOW: If a screen asks for it ($0D18) the repeat starts afresh. After the joypad and the clock have been
 * seen to, the longer a button is held the faster it repeats: $0D19 is 1 while nothing but Start is held,
 * goes down to 0 with the first repeat, and the next wait comes from a table by it. The button at $2994 held
 * together with Start is noted at $0D83, which the screens take as leaving.
 * WAITS: for the hardware to finish reading the joypad.
 * Entry: y goes along untouched. Exit: nothing.
 */
void MenuFrameInput(u8 y)
{
    enum { START = 0x01 };
    u8 stage, leaving;

    if (rd8(repeat_afresh) != 0) {
        wr8(button_repeat_next, 1);
        wr8(button_repeat_wait, 1);
    }
    MenuReadJoypad(y);
    wr16(second_pad, rd16(JOY2L));
    MenuCountClock();

    if ((rd16(pad_held) & ~START) == 0) {
        wr16(repeat_stage, 1);
    } else if (rd16(pad_repeating) != 0) {
        if (dec16(repeat_stage) & 0x8000) {
            wr16(repeat_stage, 0);
        }
    }
    stage = rd8(repeat_stage);
    wr8(button_repeat_next, rd8(repeat_waits + stage));
    wr8(repeat_afresh, 0);
    leaving = rd8(button_settings + 1) | START;
    if ((rd8(pad_held) & leaving) == leaving) {
        wr8(leave_button_held, leaving);
    }
}

/*
 * @routine C2:84D2 MenuReadPad
 * WHAT IT DOES: Reads the joypad for the field, the battles and the world map, with the buttons the player
 * chose.
 * HOW: Reads it, turns the buttons into the game's eight actions, and counts the clock. All registers are
 * kept.
 * WAITS: for the hardware to finish reading the joypad.
 * Entry: y goes along untouched. Exit: nothing.
 */
void MenuReadPad(u8 y)
{
    MenuReadJoypad(y);
    MenuTranslateButtons();
    MenuCountClock();
}

/*
 * @routine C2:84EC MenuReadJoypad
 * WHAT IT DOES: Reads the first joypad: what is held, what is newly pressed, and what repeats.
 * HOW: The buttons are packed so that A, X, L and R stand beside B, Y, Select and Start in one byte, and the
 * directions in the next. L, R, Select and Start together start the game over. $F0 has what is new, $F4 the
 * same and, each time the wait at $FD runs out, all that is held; the wait begins again from $FC.
 * WAITS: for the hardware to finish reading the joypad.
 * Entry: y goes along to the start of the game. Exit: nothing.
 */
void MenuReadJoypad(u8 y)
{
    u16 held, before, fresh;
    u8 wait;

    while (rd8(HVBJOY) & 0x01) {
    }
    wr16(pad_held_before, rd16(pad_held));
    wr8(pad_held, rd8(JOY1L) & 0xF0);
    wr8(pad_held + 1, rd8(JOY1H) & 0x0F);
    set8(pad_held, rd8(JOY1H) >> 4);
    if (rd16(JOY1L) == SOFT_RESET) {
        SystemReset(y);
        return;
    }

    held = rd16(pad_held);
    before = rd16(pad_held_before);
    fresh = (u16)(held ^ before);
    fresh &= rd16(pad_held);
    wr16(pad_pressed, fresh);
    wr16(pad_repeating, fresh);

    wait = rd8(button_repeat_wait);
    held = rd16(pad_held);
    before = rd16(pad_held_before);
    held &= before;
    if (held == 0) {
        wait = rd8(button_repeat_next);
    } else {
        wait--;
        if (wait == 0) {
            set16(pad_repeating, held);
            wait = rd8(button_repeat_next);
        }
    }
    wr8(button_repeat_wait, wait);
}

/*
 * @routine C2:8545 MenuTranslateButtons
 * WHAT IT DOES: Turns buttons into the actions the player has given them, for new, held and repeating ones.
 * HOW: The same work on the words at $F0, $F2 and $F4, with the results at $F6, $F8 and $FA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTranslateButtons(void)
{
    u8 word = MenuTranslateWord(0, 0);

    word = MenuTranslateWord(word, 0);
    (void)MenuTranslateWord(word, 0);
}

/* The button settings in the order their actions are shifted in; the last ends up in the top bit. */
static const u32 settings_in_order[8] = {
    button_settings + 5, button_settings + 3, button_settings + 4, button_settings + 1, button_settings + 6,
        button_settings + 7, button_settings + 2, button_settings
};

/*
 * @routine C2:8555 MenuTranslateWord
 * WHAT IT DOES: Turns the buttons of one word into the game's eight actions.
 * HOW: For each action the buttons are compared with the ones set for it, and the answer is rotated into the
 * result. The directions are copied as they are.
 * WAITS: no.
 * Entry: word is the offset of the buttons, 0, 2 or 4; settings the offset of the set of buttons, 0.
 * Exit: the offset of the next word.
 */
u8 MenuTranslateWord(u8 word, u8 settings)
{
    int i;

    wr8(DP(action_pressed, word), 0);
    for (i = 0; i < 8; i++) {
        u32 setting = settings_in_order[i] + settings;
        u8 pressed = rd8(DP(pad_pressed, word));
        bool all;

        pressed &= rd8(setting);
        all = pressed >= rd8(setting);
        wr8(DP(action_pressed, word), (u8)(rd8(DP(action_pressed, word)) >> 1 | all << 7));
    }
    wr8(DP(action_pressed + 1, word), rd8(DP(pad_pressed + 1, word)));
    return (u8)(word + 2);
}

/*
 * @routine C2:85AE MenuCountClock
 * WHAT IT DOES: Counts the time played by one frame.
 * HOW: Six counters from $0400, each with its limit from a table, from frames up to the hours. One that
 * reaches its limit goes back to 0 and the next goes up. When the last one has run over $0406 is set. While
 * $0407 is not 0 the clock stands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCountClock(void)
{
    enum { COUNTERS = 6 };
    u8 i;

    if (rd8(play_time_stopped) != 0) {
        return;
    }
    for (i = 0; i < COUNTERS; i++) {
        u8 count;

        inc8(play_time + i);
        count = rd8(play_time + i);
        if (count < rd8(play_time_limits + i)) {
            return;
        }
        wr8(play_time + i, 0);
    }
    wr8(play_time + 6, 1);
}

/*
 * @routine C2:85D6 MenuSendFrame
 * WHAT IT DOES: Sends everything the menus have got ready for the picture.
 * HOW: The scroll of layers 1 to 3 is read from $0D04 through the work RAM port, six registers of two bytes.
 * Sixteen registers from W12SEL on are copied from $9680, and the sprites sent by channel 7. If the top bit
 * of $0D13 asks for it, the line table a screen has made is moved to its place: the small block move in work
 * RAM is written first, and its addresses and length are at $9694. Then the colours, the shading table in use
 * for channel 0, and at last the queue.
 * WAITS: no.
 * Entry: nothing. Exit: the bank the queue's first transfer sent from, or what the moves left in Y.
 */
u8 MenuSendFrame(void)
{
    enum { MOVE_WANTED = 0x80, SPRITE_BYTES = 0x0220, MASK_REGISTERS = 0x10 };
    u16 reg, shading;
    u8 y = LO(W12SEL + MASK_REGISTERS);
    u8 marks;

    wr16(WMADDL, 0x0D04);
    wr8(WMADDH, 0);
    for (reg = BG1HOFS; reg < BG4HOFS; reg++) {
        wr8(reg, rd8(WMDATA));
        wr8(reg, rd8(WMDATA));
    }
    move_up(W12SEL, window_registers, MASK_REGISTERS);
    wr16(OAMADDL, 0);
    wr16(DMAP7, 0x0400);        /* one register, OAMDATA */
    wr16(A1T7L, 0x0700);
    wr16(DAS7L, SPRITE_BYTES);
    wr8(A1B7, 0x7E);
    wr8(MDMAEN, 0x80);

    marks = rd8(line_table_marks);
    wr8(line_table_marks, (u8)(marks & ~MOVE_WANTED));
    if (marks & MOVE_WANTED) {
        u16 from, to, count;

        wr16(block_move_code, 0x7E54);         /* MVN $7E,$7E and RTL */
        wr16(block_move_code + 2, 0x6B7E);
        from = rd16(line_table_source);
        to = rd16(line_table_target);
        count = rd16(line_table_bytes);
        y = LO(MenuBlockMove((u16)(count - 1), from, to).y);
    }
    MenuSendColours();
    shading = 0x9E19;
    if (rd8(shading_table_shown + 1) != 0) {
        shading = 0x9F19;
    }
    wr16(A1T0L, shading);
    return MenuSendQueue(y);
}
