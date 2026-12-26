/* Opening and closing the battle's windows, and the end of the battle on the screen. */
#include "ct.h"

enum {
    LINES = 45,                 /* bytes of one line table */
    LINE_TABLES = 9,
    WINDOWS_CLOSED = 0x02,
    LAYOUT_LEAVING = 0x08,
    LAYOUT_CLOSING = 0x0C,
    LAYOUT_CLOSED = 0x0E,
    MOVE_FRAMES = 0x17
};

/*
 * @routine CD:0399 BattleGfxScreenLive
 * WHAT IT DOES: Lets the frame routine do the battle's whole work from the next frame on.
 * HOW: Sets the number that picks what the frame routine does to 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLive(void)
{
    wr8(battle_frame_kind, 1);
}

/*
 * @routine CD:039E BattleGfxFadeMusic
 * WHAT IT DOES: Fades the battle music out.
 * HOW: Orders sound command $81, a fade over $10 steps to silence, and lets 15 frames pass.
 * WAITS: 15 frames.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxFadeMusic(u16 a)
{
    enum { COMMAND_FADE = 0x81 };

    wr8(sound_command, COMMAND_FADE);
    wr8(sound_value_1, 0x10);
    wr8(sound_value_2, 0);
    SoundDoorRequest();
    return BattleGfxWaitFrames(W(HI(a), 15), false).a;
}

/*
 * @routine CD:03B4 BattleGfxEndBattle
 * WHAT IT DOES: Ends the battle on the screen: the tiles of the last effect are given back, the music fades
 * unless it is to play on, the windows close, one of the two special endings plays if the battle asks for it,
 * and the colours fade while the scene loader's part takes over.
 * HOW: Marks from the field say whether the music stays (bit 6 of one) and which ending may play (bits 0 and
 * 4 of the other); both also hang on a place of the story. For the last fade the frame routine is replaced by
 * a shorter one, and it goes on until the sound program has nothing left to do.
 * WAITS: for the windows, the ending and the sound program.
 * Entry: a, of which only the high byte counts. Exit: nothing.
 */
void BattleGfxEndBattle(u16 a)
{
    enum { LEAVING_FRAME_ROUTINE = 0xF4C0, LEAVING_FRAME_BANK = 0xD1, MUSIC_STAYS = 0x40 };
    struct r_a16_c r = { a, false };
    u8 marks;

    if (rd8(battle_scene_marks) & 0x80) {
        clear8(battle_options, MUSIC_STAYS);
    }
    if (rd8(background_tiles_used) != 0) {
        r = BattleGfxRestoreLayers(r.a);
    }
    wr8(effect_sound_wait, 0);
    if (!(rd8(battle_options) & MUSIC_STAYS)) {
        r.a = BattleGfxFadeMusic(r.a);
    }
    r.a = BattleGfxCloseWindows(r.a);
    do {
        r = BattleGfxEffectWaitFrame(r.a, r.c);
    } while (!BattleGfxWindowsStandStill());
    wr8(screen_layout, LAYOUT_CLOSED);
    inc8(load_line_tables);
    r = BattleGfxEffectWaitFrame(r.a, r.c);

    marks = rd8(battle_scene_marks) & 0x11;
    if (marks & 0x01) {
        if (rd8(story_battle_ending) == 0) {
            BattleGfxEndingWithEnemy(r.a);
        } else {
            BattleGfxEndingWithoutEnemy(r.a);
        }
    } else if (marks != 0) {
        if (rd8(story_battle_ending) != 0) {
            BattleGfxEndingWithoutEnemy(r.a);
        }
    }

    wr8(screen_layout, LAYOUT_LEAVING);
    inc8(load_line_tables);
    BattleGfxEffectWaitFrame(r.a, r.c);
    wr8(nmi_routine + 2, LEAVING_FRAME_BANK);
    wr16(nmi_routine, LEAVING_FRAME_ROUTINE);
    wr8(screen_scratch, rd8(battle_brightness));
    do {
        BattleGfxWaitLeavingFrame();
        if (rd8(battle_options) & MUSIC_STAYS) {
            break;
        }
    } while (rd8(APUIO1) != 0);
    wr8(battle_scene_marks, 0);
    FieldEnterMusicBack();
    BattleGfxWaitLeavingFrame();
}

/*
 * @routine CD:044A BattleGfxWaitLeavingFrame
 * WHAT IT DOES: Waits for one frame while the battle is being left.
 * HOW: Sets a mark that the short frame routine clears.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWaitLeavingFrame(void)
{
    wr8(screen_scratch + 2, 1);
    while (rd8(screen_scratch + 2) != 0) {
    }
}

/*
 * @routine CD:04FD BattleGfxOpenWindows
 * WHAT IT DOES: Starts opening the battle windows from the edges of the picture, with its sound.
 * HOW: Sound 8 in the middle; the number of frames and the mark $FF, which the frame routine takes as the
 * order to load the layout and open.
 * WAITS: two frames.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxOpenWindows(u16 a)
{
    enum { SOUND_OPEN = 0x08, IN_THE_MIDDLE = 0x80, OPEN = 0xFF };
    struct r_a16_c r;

    BattleGfxPlaySound(SOUND_OPEN, IN_THE_MIDDLE);
    r = BattleGfxEffectWaitFrame(a, false);
    wr8(window_move_steps, MOVE_FRAMES);
    wr8(window_move, OPEN);
    return BattleGfxEffectWaitFrame(r.a, r.c).a;
}

/*
 * @routine CD:0516 BattleGfxCloseWindows
 * WHAT IT DOES: Starts closing the battle windows.
 * HOW: Marks the closing, loads the layout for it, then sets the number of frames and the direction.
 * WAITS: two frames.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxCloseWindows(u16 a)
{
    enum { CLOSE = 0x80 };
    struct r_a16_c r;

    wr8(pause_locked, 1);
    r = BattleGfxEffectWaitFrame(a, false);
    wr8(screen_layout, LAYOUT_CLOSING);
    inc8(load_line_tables);
    r = BattleGfxEffectWaitFrame(r.a, r.c);
    wr8(window_move_steps, MOVE_FRAMES);
    wr8(window_move, CLOSE);
    return r.a;
}

/*
 * @routine CD:0534 BattleGfxWindowsStandStill
 * WHAT IT DOES: Tells whether the windows have finished opening or closing.
 * HOW: Looks whether frames are left.
 * WAITS: no.
 * Entry: nothing. Exit: true when no frames are left.
 */
bool BattleGfxWindowsStandStill(void)
{
    return rd8(window_move_steps) == 0;
}

/*
 * @routine CD:053C BattleGfxOpenWindowsStep
 * WHAT IT DOES: Opens the battle windows by one more line above and below.
 * HOW: In each of the nine line tables the upper and lower band become a line smaller and the middle two
 * larger; two scroll positions go 4 back so that the windows' picture slides in.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxOpenWindowsStep(void)
{
    u16 at;

    for (at = 0; at != LINE_TABLES * LINES; at += LINES) {
        dec8(line_table_maps + 3 + at);
        wr8(line_table_maps + 6 + at, (u8)(rd8(line_table_maps + 6 + at) + 2));
        dec8(line_table_maps + 9 + at);
    }
    wr16(line_table_math + 7, (u16)(rd16(line_table_math + 7) - 4));
    wr16(line_table_bg3 + 7, (u16)(rd16(line_table_bg3 + 7) - 4));
    return 0;
}

/*
 * @routine CD:0577 BattleGfxCloseWindowsStep
 * WHAT IT DOES: Closes the battle windows by one more line above and below.
 * HOW: The opening's step the other way round.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxCloseWindowsStep(void)
{
    u16 at;

    for (at = 0; at != LINE_TABLES * LINES; at += LINES) {
        inc8(line_table_maps + 3 + at);
        wr8(line_table_maps + 6 + at, (u8)(rd8(line_table_maps + 6 + at) - 2));
        inc8(line_table_maps + 9 + at);
    }
    wr16(line_table_bg3 + 7, (u16)(rd16(line_table_bg3 + 7) + 4));
    wr16(line_table_math + 7, (u16)(rd16(line_table_math + 7) + 4));
    return 0;
}

/* The movement is over: the closing's mark goes too, unless a new order was given. */
static void end_window_move(void)
{
    if (!(rd8(window_move) & 0x80)) {
        wr8(pause_locked, 0);
    }
    wr8(window_move, 0);
}

/*
 * @routine CD:05B2 BattleGfxMoveWindows
 * WHAT IT DOES: The frame routine's part in opening and closing the battle windows; it is called twice a
 * frame.
 * HOW: Order $FF loads the layout's line tables and turns into 1, opening. While opening or closing one step
 * is done each time; when no frames are left the next layout is asked for, and a time later the order ends.
 * WAITS: no.
 * Entry: a, of which only the high byte counts, and y. Exit: both as the loading of the tables leaves them.
 */
struct r_a16_y8 BattleGfxMoveWindows(u16 a, u8 y)
{
    enum { OPEN = 0xFF, OPENING = 0x01 };
    struct r_a16_y8 r = { a, y };
    u8 order = rd8(window_move);

    if (order == 0) {
        return r;
    }
    if (order == OPEN) {
        wr8(screen_layout, 0);
        r = BattleGfxLoadLineTables(W(HI(a), rd8(window_layout_shown)));
        wr8(window_move, OPENING);
        return r;
    }
    if (order & 0x80) {
        r.a = BattleGfxCloseWindowsStep();
        if (dec8(window_move_steps) != 0) {
            return r;
        }
        wr8(screen_layout, 0);
        inc8(load_line_tables);
        end_window_move();
        return r;
    }
    if (rd8(window_move_steps) == 0) {
        end_window_move();
        return r;
    }
    r.a = BattleGfxOpenWindowsStep();
    if (dec8(window_move_steps) == 0) {
        wr8(screen_layout, WINDOWS_CLOSED);
        inc8(load_line_tables);
    }
    return r;
}

/*
 * @routine CD:0D62 BattleGfxStartEnding
 * WHAT IT DOES: Starts the screen effect that ends a special battle, with music of its own.
 * HOW: Sound command $80 with full strength at once, a frame, then command $10 with song $3A, and the effect.
 * WAITS: one frame.
 * Entry: x the effect. Exit: A's high byte.
 */
u16 BattleGfxStartEnding(u16 x)
{
    enum { COMMAND_VOLUME = 0x80, COMMAND_SONG = 0x10, SONG = 0x3A };
    u16 h;

    wr8(sound_command, COMMAND_VOLUME);
    wr8(sound_value_1, 0);
    wr8(sound_value_2, 0xFF);
    SoundDoorRequest();
    BattleGfxEffectWaitFrame(0x00FF, false);
    wr8(sound_command, COMMAND_SONG);
    wr8(sound_value_1, SONG);
    SoundDoorRequest();
    BattleGfxLoadScreenEffect(x);
    wr8(effect_running, 0);
    h = BattleGfxStartEffectScripts();
    inc8(effect_running);
    return h;
}

/* Frames pass until the sound program has nothing left to do. */
static struct r_a16_c wait_for_silence(u16 h)
{
    struct r_a16_c r = { h, false };

    do {
        r = BattleGfxEffectWaitFrame(r.a, r.c);
    } while (rd8(APUIO1) != 0);
    return r;
}

/*
 * @routine CD:0D93 BattleGfxEndingWithoutEnemy
 * WHAT IT DOES: The first special ending of a battle: the music fades and effect $87 plays to its end.
 * HOW: The special enemy's mark is cleared first; the effect clears its own mark when it is over.
 * WAITS: for the sound program, then for the effect.
 * Entry: a, of which only the high byte counts. Exit: nothing.
 */
void BattleGfxEndingWithoutEnemy(u16 a)
{
    enum { EFFECT_ENDING = 0x87 };
    struct r_a16_c r;

    wr8(special_enemy_kind, 0);
    r = wait_for_silence(BattleGfxFadeMusic(a));
    r.a = BattleGfxStartEnding(EFFECT_ENDING);
    do {
        r = BattleGfxEffectWaitFrame(r.a, r.c);
    } while (rd8(effect_running) != 0);
}

/*
 * @routine CD:0DB1 BattleGfxEndingWithEnemy
 * WHAT IT DOES: The second special ending: the music fades, the special enemy's scenery comes to rest, 128
 * frames later effect $84 plays.
 * HOW: Leaves marks for the scenery's own routine and waits for it before and after the effect.
 * WAITS: for the sound program, the scenery, 128 frames and the effect.
 * Entry: a, of which only the high byte counts. Exit: nothing.
 */
void BattleGfxEndingWithEnemy(u16 a)
{
    enum { EFFECT_ENDING = 0x84 };
    struct r_a16_c r;
    u8 frames;

    r = wait_for_silence(BattleGfxFadeMusic(a));
    wr8(scene_colours_pace, 3);
    wr8(scene_colours_order, 0x80);
    BattleGfxWaitForScenery(r.a);
    for (frames = 0x80; frames != 0; frames--) {
        r = BattleGfxEffectWaitFrame(W(HI(r.a), frames), r.c);
    }
    r.a = BattleGfxStartEnding(EFFECT_ENDING);
    BattleGfxWaitForScenery(r.a);
}

/*
 * @routine CD:0DD8 BattleGfxWaitForScenery
 * WHAT IT DOES: Waits until the special enemy's scenery, the effect's tiles and the effect itself have come
 * to rest.
 * HOW: Each round takes two frames and does the screen's work between them.
 * WAITS: for all of them.
 * Entry: a, of which only the high byte counts. Exit: nothing.
 */
void BattleGfxWaitForScenery(u16 a)
{
    struct r_a16_c r = { a, false };
    u8 busy;

    for (;;) {
        r = BattleGfxEffectWaitFrame(r.a, r.c);
        r = BattleGfxEffectWaitFrame(r.a, r.c);
        r = BattleGfxScreenWork(r.a, r.c);
        r.c = rd8(scene_colours_step) >= 2;
        if (r.c) {
            continue;
        }
        busy = rd8(scene_colours_moving);
        busy |= rd8(layers_to_restore);
        busy |= rd8(action_playing);
        busy |= rd8(effect_running);
        if (busy == 0) {
            return;
        }
    }
}
