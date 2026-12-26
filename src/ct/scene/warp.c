/* The warp between places in time: the whirling ground with its waving columns, the round window that opens
   and shuts, and the flashes of its colours. */
#include "ct.h"

enum {
    CHANNEL_7 = 0x80,
    SHORT_FORM = 0x40,          /* scene flag: another pair of scripts and a slower change of colours */
    COLUMNS_HALF = 0x20,        /* 16 columns to each side of the middle, a word each */
    WAVE_TABLE_END = 0x01C0,
    KIND_1 = 0x50,              /* the two kinds of colour effect used here */
    KIND_2 = 0x40,
    TASK_COLOURS_BACK = VER(0x6A74, 0x6A04),
    TASK_COLOURS_LAST = VER(0x6A97, 0x6A27)
};

/* A scroll register takes its two bytes one after the other. */
static void write_twice(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/* Both of the warp's colour effects get the same speed, and begin in the next frame. */
static void start_effects(u8 speed)
{
    wr8(colour_effect_speed, speed);
    wr8(colour_effect_2_speed, speed);
    wr8(colour_effect_wait, 1);
    wr8(colour_effect_2_wait, 1);
}

/*
 * @routine 7E:66DD SceneWarpSendColumns
 * WHAT IT DOES: Sends the heights of the warp's columns to the picture memory, and sets two layers' scrolls.
 * HOW: 128 bytes go to the map the screen mode takes its column heights from.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneWarpSendColumns(void)
{
    wr16(VMADDL, 0x7000);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr16(A1T7L, 0x0043);
    wr8(A1B7, 0x00);
    wr16(DAS7L, 0x0080);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, CHANNEL_7);
    write_twice(BG3HOFS, whirl_window_1_shown);
    write_twice(BG1VOFS, object_b_work_02);
}

/*
 * @routine 7E:671F SceneWarpSetUp
 * WHAT IT DOES: Sets up the warp: takes over the picture memory's map as it stands, starts the scripts of the
 * two objects, the window, the layers and the colour effects.
 * HOW: The first part of the map buffer is filled with one word by reading the picture chip's multiplier
 * again and again; the rest is read back out of the picture memory. The short form has its own scripts, one
 * more line table, a window on both layers, and slower colours.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWarpSetUp(void)
{
    enum {
        SCRIPT_A = VER(0x6902, 0x6892), SCRIPT_B = VER(0x693A, 0x68CA),
        SCRIPT_A_SHORT = VER(0x6898, 0x6828), SCRIPT_B_SHORT = VER(0x68A1, 0x6831),
        LINE_TABLES = VER(0x685E, 0x67EE)
    };
    u16 script_a = SCRIPT_A, script_b = SCRIPT_B;
    u8 tables;

    wr8(M7A, 0x00);
    wr8(M7A, 0x01);
    wr8(M7B, 0x01);
    wr8(A1B7, 0x00);
    wr8(BBAD7, 0x34);
    wr16(A1T7L, 0x1400);
    wr16(DAS7L, 0x0280);
    wr8(DMAP7, 0x81);
    wr8(MDMAEN, CHANNEL_7);
    wr16(VMADDL, 0x6140);
    (void)rd8(RDVRAMH);
    wr16(DMAP7, 0x3981);
    wr16(A1T7L, 0x1680);
    wr8(A1B7, 0x00);
    wr16(DAS7L, 0x0580);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, CHANNEL_7);
    wr8(BG12NBA, 0x11);

    if (rd16(scene_number) & SHORT_FORM) {
        script_a = SCRIPT_A_SHORT;
        script_b = SCRIPT_B_SHORT;
    }
    wr16(object_a_script, script_a);
    wr16(object_b_script, script_b);
    SceneObjectA(script_b);
    wr16(whirl_map_target, 0x0000);
    inc8(scene_work_3b);
    SceneWhirlUploadMap();
    wr8(whirl_map_rows, 0x1C);
    SceneSetLineTransfers(LINE_TABLES);
    wr8(W12SEL, 0x33);
    tables = 0x0E;
    if (rd8(scene_number) & SHORT_FORM) {
        wr8(W12SEL, 0xFF);
        wr8(warp_effect_speed_1, 6);
        wr8(warp_effect_speed_2, 8);
        wr8(warp_effect_speed_3, 8);
        tables = 0x0F;
    }
    wr8(line_table_channels, tables);
    wr8(BGMODE, 0x02);
    wr8(BG1SC, 0x00);
    wr8(BG3SC, 0x70);
    wr16(TM, 0x1213);
    wr16(CGWSEL, 0x0102);
    wr8(TMW, 0x1F);
    wr16(WH0, 0xF808);
    wr8(WH3, 0xFF);
    FieldClearPaletteSlotsEntry();

    SceneWarpColourEffects(KIND_1);
    wr8(colour_effect_from, 0);
    wr8(colour_effect_2_from, 0);
    wr8(colour_effect_to, 0);
    wr8(colour_effect_2_to, 0);
    wr8(colour_effect_wait, 1);
    wr8(colour_effect_2_wait, 1);
    wr8(colour_effect_speed, 1);
    wr8(colour_effect_2_speed, 1);
    FieldMoveColoursEntry();
    wr8(window_shape_work_54, 0x7E);
    wr16(window_shape_work_52, 0xF1C4);
    wr8(window_shape_work_51, 0);
    wr8(window_wipe_kind_operand, 1);
}

/*
 * @routine 7E:6844 SceneWarpWindow
 * WHAT IT DOES: A frame task: draws the next step of the warp's window and shows the table just finished.
 * HOW: The window has two line tables that take turns; the step's lowest bit says which one is ready.
 * WAITS: no.
 * Entry: x is handed to the window's routine. Exit: nothing.
 */
void SceneWarpWindow(u8 x)
{
    SystemWindowWipe(x);
    if (rd8(window_shape_work_51) & 1) {
        wr16(A1T0L, VER(0x688A, 0x681A));
    } else {
        wr16(A1T0L, VER(0x6891, 0x6821));
    }
}

/* One column's height, by the wave's running sum. */
static void set_column(u32 column, u16 height)
{
    wr16(scene_scratch, height);
    wr16(warp_column_heights + column, (height & 0x03FF) | 0x2000);
}

/*
 * @routine 7E:69AF SceneWarpColumns
 * WHAT IT DOES: A frame task: bends the warp's ground by moving its columns up and down like a tent, scrolls
 * it, and makes the coarse dots of the start finer.
 * HOW: The second object's script gives the slope; its lowest three bits are used. The heights rise by the
 * slope over 16 columns and fall by it over the other 16. The mosaic goes down a step every 20 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWarpColumns(void)
{
    enum { MOSAIC_FRAMES = 20, LAYER_1 = 0x01 };
    u16 slope, height;
    u32 column;
    u8 dots;

    slope = rd16(object_b_work_00) & 0x0007;
    wr16(object_b_work_00, slope);
    wr16(scene_scratch, (u16)-(slope << 3));
    for (column = 0; column < COLUMNS_HALF; column += 2) {
        height = rd16(scene_scratch);
        set_column(column, (u16)(height + rd16(object_b_work_00)));
    }
    for (; column < 2 * COLUMNS_HALF; column += 2) {
        height = rd16(scene_scratch);
        set_column(column, (u16)(height - rd16(object_b_work_00)));
    }
    height = rd16(whirl_window_1_shown);
    wr16(whirl_window_1_shown, (u16)(height + rd16(object_b_work_00)));
    wr16(whirl_window_2_shown, rd16(object_b_work_04) >> 2);
    dec16(object_b_work_04);

    if (dec8(warp_mosaic_frames) != 0) {
        return;
    }
    dots = rd8(warp_mosaic_size);
    if (dots == 0) {
        return;
    }
    dots--;
    wr8(warp_mosaic_size, dots);
    wr8(MOSAIC, (u8)(dots << 4) | LAYER_1);
    wr8(warp_mosaic_frames, MOSAIC_FRAMES);
}

/*
 * @routine 7E:6A23 SceneWarpShear
 * WHAT IT DOES: A frame task: fills the line table that shifts the warp's picture, every second line by the
 * slope and the lines between by nothing.
 * HOW: Which lines are shifted changes from frame to frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWarpShear(void)
{
    bool even_first = rd16(frame_count) & 1;
    u16 shift = rd16(object_b_work_00);
    u32 line;

    for (line = 0; line < WAVE_TABLE_END; line += 4) {
        wr16(warp_shift_table + line, even_first ? shift : 0);
        wr16(warp_shift_table + line + 2, even_first ? 0 : shift);
    }
}

/*
 * @routine 7E:6A51 SceneWarpColoursOut
 * WHAT IT DOES: A frame task, the first of three in turn: once the first colour effect is over, it starts the
 * same kind again and becomes the next task.
 * HOW: Two effects run side by side, on the ground's and on the sprites' colours. Their speed is the number
 * inside the instruction.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
 */
struct r_y16_drop SceneWarpColoursOut(u16 y, u16 s1)
{
    if (rd8(colour_effect_kind) != 0) {
        return (struct r_y16_drop){ y, false };
    }
    SceneWarpColourEffects(KIND_1);
    start_effects(rd8(warp_effect_speed_1));
    return (struct r_y16_drop){ SceneReplaceFrameTask(TASK_COLOURS_BACK, y, s1), true };
}

/*
 * @routine 7E:6A74 SceneWarpColoursBack
 * WHAT IT DOES: A frame task, the second of three in turn: once the effect before is over, it starts the
 * other kind and becomes the last task.
 * HOW: As SceneWarpColoursOut.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
 */
struct r_y16_drop SceneWarpColoursBack(u16 y, u16 s1)
{
    if (rd8(colour_effect_kind) != 0) {
        return (struct r_y16_drop){ y, false };
    }
    SceneWarpColourEffects(KIND_2);
    start_effects(rd8(warp_effect_speed_2));
    return (struct r_y16_drop){ SceneReplaceFrameTask(TASK_COLOURS_LAST, y, s1), true };
}

/*
 * @routine 7E:6A97 SceneWarpColoursLast
 * WHAT IT DOES: A frame task, the last of three in turn: once the effect before is over, it takes the sprites
 * off the second screen, runs the effect the other way round, and ends itself.
 * HOW: As SceneWarpColoursOut, with the two shades changed about.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
 */
struct r_y16_drop SceneWarpColoursLast(u16 y, u16 s1)
{
    if (rd8(colour_effect_kind) != 0) {
        return (struct r_y16_drop){ y, false };
    }
    wr16(TM, 0x0013);
    SceneWarpColourEffects(KIND_2);
    start_effects(rd8(warp_effect_speed_3));
    wr8(colour_effect_from, 0xFF);
    wr8(colour_effect_2_from, 0xFF);
    wr8(colour_effect_to, 0x00);
    wr8(colour_effect_2_to, 0x00);
    return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
}

/*
 * @routine 7E:6ACD SceneWarpColourEffects
 * WHAT IT DOES: Prepares the warp's two colour effects, on 32 colours each.
 * HOW: Fills the first two of the game's colour effects: from colour 32 and from colour 80 on.
 * WAITS: no.
 * Entry: kind which effect. Exit: nothing.
 */
void SceneWarpColourEffects(u8 kind)
{
    wr8(colour_effect_kind, kind);
    wr8(colour_effect_2_kind, kind);
    wr8(colour_effect_first, 32);
    wr8(colour_effect_2_first, 80);
    wr8(colour_effect_count, 32);
    wr8(colour_effect_2_count, 32);
    wr8(colour_effect_state, 0);
    wr8(colour_effect_2_state, 0);
    wr8(colour_effect_step, 0);
    wr8(colour_effect_2_step, 0);
    wr8(colour_effect_from, 0x00);
    wr8(colour_effect_2_from, 0x00);
    wr8(colour_effect_to, 0xFF);
    wr8(colour_effect_2_to, 0xFF);
}
