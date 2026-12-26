/* The whirl scene: a pattern that turns and swells behind four figures, seen through round windows. Here are
   its start, its small effects and its scripts' helpers. */
#include "ct.h"

enum {
    SCRIPT_OF_THE_PATTERN = VER(0x7157, 0x70E7),
    SCRIPT_OF_THE_WINDOWS = VER(0x71A5, 0x7135),
    LINE_CHANNELS = VER(0x7354, 0x72E4),        /* the scene's transfers that go on line by line */
    FREE_MOSAIC = 0xFF                          /* the blocks' size jumps about by itself */
};

/* Runs fresh a round window's line table when its size has changed. */
static void window_of_size(u32 wanted, u32 shown, u16 table)
{
    u16 size = rd16(wanted);

    if (size == rd16(shown)) {
        return;
    }
    wr16(shown, size);
    wr16(window_shape_work_54, size);
    wr16(round_window_table, table);
    SystemCircleWindow(0);
}

static void write_two_zeros(u32 reg)
{
    wr8(reg, 0);
    wr8(reg, 0);
}

/*
 * @routine 7E:7092 SceneWhirlStart
 * WHAT IT DOES: Sets up the whirl scene, scene number 5: the turning pattern, the four figures and the round
 * windows.
 * HOW: Two copies of the pattern's tile map are made in low work RAM, one to turn and one that is also sent
 * to video memory. The two objects get their scripts and the main loop the routine that turns the pattern.
 * Then the picture registers are set.
 * WAITS: for the start of the vertical blank, before the map is sent.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlStart(void)
{
    struct r_a8_y16_c left;

    wr8(window_shape_work_50, 0x80);
    wr8(window_shape_work_52, 0x70);
    wr8(round_window_bank, 0x7E);
    move_up(scene_buffer_one, whirl_pattern_map, 0x0800);
    move_up(scene_buffer_two, whirl_pattern_map, 0x0800);
    wr16(scene_fade_frames, 0x0202);
    wr16(object_b_script, SCRIPT_OF_THE_WINDOWS);
    wr16(object_a_script, SCRIPT_OF_THE_PATTERN);
    left = SceneObjectA(PTR(scene_buffer_two) + 0x0800);
    SceneObjectB(left.y);
    wr16(main_loop_routine, at_SceneWhirlTurnMap);
    SceneSetLineTransfers(LINE_CHANNELS);
    wr8(screen_brightness, 0x0F);
    SceneFigureStartAll();
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, PTR(scene_buffer_one));
    wr16(VMADDL, 0x6800);
    wr8(VMAIN, 0x80);
    wr8(A1B7, 0);
    wr16(DAS7L, 0x0800);
    SceneWaitForBlank();
    wr8(MDMAEN, 0x80);
    wr8(BG3SC, 0x70);
    wr8(BG1SC, 0x60);
    wr16(CGWSEL, 0x4202);
    wr16(W12SEL, 0x0C8B);
    wr8(WOBJSEL, 0);
    write_two_zeros(BG1HOFS);
    write_two_zeros(BG1VOFS);
    write_two_zeros(BG2HOFS);
    write_two_zeros(BG2VOFS);
    wr8(BGMODE, 1);
    wr8(whirl_window_1_shown, 1);
    wr8(whirl_window_2_shown, 1);
    wr8(line_table_channels, 0x0F);
    wr16(TM, 0x0116);
    wr16(TMW, 0x0117);
}

/*
 * @routine 7E:7193 SceneWhirlStepMosaic
 * WHAT IT DOES: Lets the blocks of the picture grow step by step, and start again from the smallest after the
 * eighth.
 * HOW: Counts frames; the number of frames a step takes comes from the script.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlStepMosaic(void)
{
    if (dec8(scene_work_4a) != 0) {
        return;
    }
    wr8(scene_work_4a, rd8(mosaic_step_frames));
    wr8(scene_work_4c, (u8)(rd8(scene_work_4c) + 1) & 7);
}

/*
 * @routine 7E:7286 SceneWhirlPickScript
 * WHAT IT DOES: Sends the pattern's object to one of four scripts, picked at random, once the scene allows
 * it.
 * HOW: Two random bits pick a word from a table, which goes into the object's place in its script.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlPickScript(void)
{
    if ((rd16(whirl_scripts_allowed) & 0xFF) == 0) {
        return;
    }
    wr16(object_a_script, rd16(whirl_scripts + (SceneRandomByte() & 6)));
}

/*
 * @routine 7E:72FF SceneWhirlDrawIn
 * WHAT IT DOES: Draws all four figures in to the middle of the screen, a step a frame.
 * HOW: The fourth is done by going on into the routine for one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlDrawIn(void)
{
    SceneWhirlDrawInOne(0x00);
    SceneWhirlDrawInOne(0x16);
    SceneWhirlDrawInOne(0x2C);
    SceneWhirlDrawInOne(0x42);
}

/*
 * @routine 7E:7316 SceneWhirlDrawInOne
 * WHAT IT DOES: Brings one figure a step nearer to the middle.
 * HOW: The distance has a sign: a positive one falls and a negative one rises. $80 is left as it is, and a
 * figure that has come to the middle goes to and fro between 0 and -1.
 * WAITS: no.
 * Entry: figure the offset of the record. Exit: nothing.
 */
void SceneWhirlDrawInOne(u16 figure)
{
    u8 distance = rd8(DP(player_height_or_figure_distance, figure));

    if (distance < 0x80) {
        distance--;
    } else if (distance > 0x80) {
        distance++;
    }
    wr8(DP(player_height_or_figure_distance, figure), distance);
}

/*
 * @routine 7E:7325 SceneWhirlSizeWindows
 * WHAT IT DOES: Makes the line tables of the two round windows when the script has changed their sizes.
 * HOW: Compares each size with the one shown; the circle routine does the rest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlSizeWindows(void)
{
    window_of_size(object_b_work_0c, whirl_window_1_shown, 0xF000);
    window_of_size(object_b_work_00, whirl_window_2_shown, 0xF280);
}

/*
 * @routine 7E:737E SceneWhirlShowMosaic
 * WHAT IT DOES: Shows the first layer in blocks: of the size the script asks for, or of sizes that jump
 * about.
 * HOW: In the second case a new size is drawn every fourth frame, one of four, and drawn again while it is
 * the one that is there.
 * WAITS: no.
 * Entry: x a register the random numbers are mixed with. Exit: nothing.
 */
void SceneWhirlShowMosaic(u8 x)
{
    u8 size = rd8(scene_work_4c);
    struct r_a8_c random;
    bool carry = true;

    if (size != FREE_MOSAIC) {
        wr8(MOSAIC, (u8)(size << 4) | 1);
        return;
    }
    size = rd8(frame_count) & 3;
    if (size != 0) {
        return;
    }
    do {
        random = SceneRandom(size, x, carry, 0x00);
        size = (u8)((random.a & 0x30) + 0x20 + random.c);
        carry = true;
    } while (size == rd8(scene_work_4c + 1));
    wr8(scene_work_4c + 1, size);
    wr8(MOSAIC, size | 1);
}

/*
 * @routine 7E:73AA SceneWhirlWave
 * WHAT IT DOES: Lets a wave run up the picture: the scroll of every line takes that of the line below.
 * HOW: The table of the lines' scroll values moves up a word and a new value, a quarter of a sine, comes in
 * at its end. The windows' object gives the speed of the wave.
 * WAITS: no.
 * Entry: carry goes into the first sum. Exit: the Y register as the move left it, behind the table.
 */
u16 SceneWhirlWave(bool carry)
{
    u16 angle;
    struct r_a16_c_n wave;

    move_up(wave_scrolls, wave_scrolls + 2, 0x01BF);
    angle = rd16(object_b_speed);
    angle = add16(angle, rd16(whirl_wave_angle), &carry);
    wr16(whirl_wave_angle, angle);
    wave = SceneSine(angle);
    wr16(wave_scrolls + 446, wave.a >> 2);
    return PTR(wave_scrolls) + 0x01BF;
}

/*
 * @routine 7E:78A8 SceneWhirlEndVblankTask
 * WHAT IT DOES: Ends a task of the vertical blank. Nothing is known to reach it.
 * HOW: Goes on in the loop over the tasks.
 * WAITS: no.
 * Entry: task the offset in the list the loop had saved. Exit: nothing.
 */
void SceneWhirlEndVblankTask(u16 task)
{
    SceneEndBlankTask(task);
}

/*
 * @routine 7E:78AB SceneWhirlCycleColors
 * WHAT IT DOES: Lets three colors of the picture run round, a step every eighth frame.
 * HOW: Sends the three, then moves each one place on in work RAM.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlCycleColors(void)
{
    u16 first;

    if (rd8(frame_count) & 7) {
        return;
    }
    wr8(CGADD, 0x15);
    for (u16 i = 0; i < 6; i++) {
        wr8(CGDATA, rd8(shown_palettes + 42 + i));
    }
    first = rd16(shown_palettes + 42);
    wr16(shown_palettes + 42, rd16(shown_palettes + 44));
    wr16(shown_palettes + 44, rd16(shown_palettes + 46));
    wr16(shown_palettes + 46, first);
}
