/* The battle's screen at its start: the interrupts' handlers, every variable of the screen's effects, and the
   tables that the picture lines read. */
#include "ct.h"

enum { LINE_BYTES = 4, RECORD = 12, RECORD_BYTES = 0x60 };

/*
 * @routine D1:E8D9 BattleGfxSendMapHalf
 * WHAT IT DOES: Sends half a tile map, sixteen tiles wide and sixteen rows high, to video RAM.
 * HOW: Sixteen copies of 32 bytes on channel 7, each a row of 32 tiles further on in video RAM. The source
 * runs on by itself.
 * WAITS: no. It must run while video RAM can be written.
 * Entry: a and x, the source's bank and place; the video RAM address in scratch. Exit: y, the bytes of a row.
 */
u8 BattleGfxSendMapHalf(u8 a, u16 x)
{
    enum { ROWS = 16, ROW_BYTES = 0x20, MAP_ROW = 0x0020 };
    u16 place;

    wr16(A1T7L, x);
    wr8(A1B7, a);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(DAS7H, 0);
    wr16(screen_scratch + 2, ROWS);
    place = rd16(screen_scratch);
    do {
        wr16(VMADDL, place);
        wr8(DAS7L, ROW_BYTES);
        wr8(MDMAEN, 0x80);
        place += MAP_ROW;
    } while (dec16(screen_scratch + 2) != 0);
    return ROW_BYTES;
}

/* Has both interrupts jump to the battle's handlers. */
static void set_interrupts(void)
{
    enum { BLANK_HANDLER = 0xE77C, LINE_HANDLER = 0xFE97, HANDLER_BANK = 0xD1, LONG_JUMP = 0x5C };

    wr8(nmi_routine + 2, HANDLER_BANK);
    wr8(irq_routine + 2, HANDLER_BANK);
    wr16(nmi_routine, BLANK_HANDLER);
    wr16(irq_routine, LINE_HANDLER);
    wr8(blank_interrupt_jump, LONG_JUMP);
    wr8(line_interrupt_jump, LONG_JUMP);
}

/* No effect, no message, no script: the variables of the screen as the battle begins. */
static void clear_screen_variables(void)
{
    enum { LAST_VISIBLE_LINE = 0xD3, NONE = 0xFF, FULL_LIFE = 8 };

    wr8(effect_map_place, 0);
    wr8(effect_map_ready, 0);
    wr8(battle_interrupt_busy, 0);
    wr8(layout_button_held, 0);
    wr8(effect_sound_wait, 0);
    wr8(shake_x_on, 0);
    wr8(effect_holds_sprites, 0);
    wr8(effect_keeps_sprites, 0);
    wr8(shake_y_on, 0);
    wr8(shake_layers, 0);
    wr16(shake_bg1_x, 0);
    wr16(shake_bg1_y, 0);
    wr16(shake_bg2_x, 0);
    wr16(shake_bg2_y, 0);
    wr16(shake_bg3_x, 0);
    wr16(shake_bg3_y, 0);
    wr8(effect_no_line_wait, 0);
    wr8(colour_order, 0);
    wr8(layers_to_restore, 0);
    wr8(message_countdown, 0);
    wr16(message_band_open, 0);
    wr16(battle_paused, 0);
    wr8(help_printing, 0);
    wr8(keep_effect_screen, 0);
    wr16(special_enemy_kind, 0);
    wr16(cleared_word_at_start, 0);
    wr16(scene_drift_x, 0);
    wr16(scene_drift_y, 0);
    wr8(background_tiles_used, 0);
    wr8(transfer_busy, 0);
    wr16(speech_shown, 0);
    wr8(battle_frame_kind, 0);
    wr8(first_tiles_wait, 0);
    wr8(scroll_builder, 0);
    wr16(battle_frame_count, 0);
    wr16(extra_tiles_wanted, 0);
    wr16(scene_wave_step, 0);
    wr8(effect_colour_count, 0);
    wr8(extra_tiles_loading, 0);
    wr16(scene_colours_moving, 0);
    wr16(scene_colours_shown, 0);
    wr16(slow_motion_count, 0);
    wr8(scene_colours_order, 0);
    wr8(long_transfer, 0);
    wr8(script_signal, 0);
    wr8(cleared_byte_at_start, 0);
    wr8(palette_animations_held, 0);
    wr8(scene_colours_shown, FULL_LIFE);
    wr8(kept_battle_setup_flags, rd8(battle_setup_flags));
    wr8(help_subject, NONE);
    wr8(pause_locked, NONE);
    wr8(speech_line, NONE);
    wr8(screen_layout, 0x08);
    wr8(hold_colour_cycles, 0);
    wr8(VTIMEL, LAST_VISIBLE_LINE);
    wr8(VTIMEH, 0x00);
    wr8(line_channels_on, 0xFF);
    wr8(layers_allowed, 0xFF);
    wr8(window_move, 0);
    wr8(frame_wait_mark, 0);
    wr8(transfer_part_waits, 0);
    wr8(effect_running, 0);
    wr8(script_running, 0);
    wr8(load_line_tables, 1);
    wr16(menu_maps, 0x7878);
    wr16(menu_maps + 2, 0x7878);
    wr8(window_choice_sprites, 0);
    wr8(window_logic_layers, 0);
    wr8(window_logic_sprites, 0);
}

/* Unless the battle's settings keep them, the palette animations whose second byte has its top bit set are
   emptied. */
static void drop_marked_animations(void)
{
    u16 at;

    if ((rd8(battle_scene_marks) & 0x02) != 0) {
        return;
    }
    for (at = 0; at != RECORD_BYTES; at += RECORD) {
        if ((rd8(palette_animations + 1 + at) & 0x80) != 0) {
            wr8(palette_animations + at, 0);
        }
    }
}

/* Scroll places and window edges for the parts of the screen that never move. */
static void set_fixed_lines(void)
{
    enum { WHOLE_LINE = 0xFF00 };

    wr16(menu_scroll_bg1, 0);
    wr16(menu_scroll_bg1 + 4, 0);
    wr16(menu_scroll_bg2, 0);
    wr16(menu_text_lines_upper, 0);
    wr16(fixed_scroll_places, 0);
    wr16(fixed_scroll_places + 4, 0);
    wr16(fixed_scroll_places + 8, 0);
    wr16(fixed_scroll_places + 12, 0);
    wr16(fixed_scroll_places + 16, 0);
    wr16(whole_window_edges_one, WHOLE_LINE);
    wr16(whole_window_edges_two, WHOLE_LINE);
    wr16(window_edges_one_wanted, WHOLE_LINE);
    wr16(window_edges_two_wanted, WHOLE_LINE);
    wr16(menu_edges_spare_one, WHOLE_LINE);
    wr16(menu_edges_spare_two, WHOLE_LINE);
    wr16(line_table_one_lead, WHOLE_LINE);
    wr16(line_table_one_lead + 2, WHOLE_LINE);
    wr8(window_choice_bg12, 0);
    wr8(window_choice_bg34, 0);
    if ((rd8(battle_scene_marks) & 0x01) != 0) {
        wr8(layers_allowed, 0xFD);
    }
    wr8(menu_picture_mode, 0x09);
    wr8(menu_picture_mode + 1, 0);
    wr8(menu_picture_mode, 0x09);
    wr16(menu_scroll_bg1 + 2, 0x0077);
    wr16(menu_scroll_bg2 + 2, 0x0077);
    wr16(menu_scroll_bg1 + 6, 0xFFDF);
    wr16(fixed_scroll_places + 2, 0xFF27);
    wr16(fixed_scroll_places + 6, 0x00D7);
    wr16(fixed_scroll_places + 10, 0x00D7);
    wr16(fixed_scroll_places + 14, 0x000D);
    wr16(fixed_scroll_places + 18, 0x00BD);
    wr16(menu_layers, 0x0505);
    wr16(menu_layers + 2, 0x0505);
}

/* Scroll places, line by line, that stretch the window's text: after 19 lines, then after every 12, four
   lines of the text's layer are left out. Two tables, the second for a window 152 lines further down. */
static void make_text_lines(void)
{
    enum { TABLE_BYTES = 0x00C0, FIRST_ROW = 0x13, ROW = 0x0C, LEFT_OUT = 4 };
    u16 at = 0;
    u16 place;

    wr16(shake_setting, FIRST_ROW);
    wr16(screen_scratch_offset, 0xFFFC);
    for (;;) {
        do {
            wr16(menu_text_lines_upper + at, 0);
            wr16(menu_text_lines_lower + at, 0);
            place = rd16(screen_scratch_offset);
            wr16(menu_text_lines_upper + 2 + at, place);
            wr16(menu_text_lines_lower + 2 + at, (u16)(place - 0x0098));
            at += LINE_BYTES;
            if (at == TABLE_BYTES) {
                return;
            }
        } while (dec16(shake_setting) != 0);
        wr16(screen_scratch_offset, (u16)(rd16(screen_scratch_offset) + LEFT_OUT));
        wr16(shake_setting, ROW);
    }
}

/*
 * @routine D1:F1B0 BattleGfxStartScreen
 * WHAT IT DOES: Sets the battle's screen up: the interrupts' handlers, all variables of the screen's effects,
 * the tables of scroll places and window edges, the layout, and the colours to go back to.
 * HOW: The window edges of both frames' tables, 224 lines of two windows, begin closed. The backdrop's row of
 * colours is put aside. Last come the first layout, the shaded colour lines, the messages, and the sound.
 * WAITS: only in the routines it calls.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartScreen(void)
{
    enum { NO_EDGE = 0x00FF, FIRST_LAYOUT = 8 };
    u16 at;
    u8 buffer;

    set_interrupts();
    BattleGfxFieldColours();
    BattleGfxSetScreenDefaultsFar();
    buffer = rd8(window_layout_wanted) & 0x01;
    wr8(window_layout_at_start, buffer);
    wr8(window_layout, buffer);
    wr8(window_layout_shown, buffer);
    clear_screen_variables();
    BattleGfxFindSceneStep();
    wr8(scene_colours_pace, 0x07);
    drop_marked_animations();
    set_fixed_lines();
    BattleGfxNotePaletteStates();
    make_text_lines();

    for (at = 0; at != 0x0380; at += 2) {
        wr16(line_table_one + at, NO_EDGE);
        wr16(line_table_two + at, NO_EDGE);
    }
    for (at = 0; at != 0x0180; at += 2) {
        wr16(cleared_line_block + at, 0);
    }
    for (at = 0; at != 0x0010; at += 2) {
        wr16(kept_effect_colours + at, rd16(effect_colours + at));
    }
    BattleGfxLoadLineTables(FIRST_LAYOUT);
    BattleGfxMakeShading();
    BattleGfxClearMessageFar();
    FieldEnterBattleMusic();
    inc8(first_tiles_wait);
}

/* The levels that a shaded table's two halves begin with, in 256ths. The two bytes above are colour
   registers' values: the level with the marks for all three colours. */
static void set_levels(u8 upper, u8 lower)
{
    enum { BRIGHTEST = 0xE8, NONE = 0xE0 };

    wr8(shake_setting + 1, BRIGHTEST);
    wr8(screen_scratch_offset + 1, NONE);
    wr8(shake_setting, upper);
    wr8(screen_scratch_offset, lower);
}

/* One shaded table: an upper half that adds white, less from line to line, and a lower half that takes it
   away, more from line to line. */
static void shade_lines(u32 upper, u32 lower, u16 bytes, u16 step)
{
    enum { ADD = 0x01, TAKE_AWAY = 0x81 };
    u16 at;

    for (at = 0; at != bytes; at += LINE_BYTES) {
        wr8(upper + 1 + at, rd8(shake_setting + 1));
        wr8(lower + 1 + at, rd8(screen_scratch_offset + 1));
        wr8(lower + at, TAKE_AWAY);
        wr8(upper + at, ADD);
        wr16(shake_setting, (u16)(rd16(shake_setting) - step));
        wr16(screen_scratch_offset, (u16)(rd16(screen_scratch_offset) + step));
    }
}

/*
 * @routine D1:F83D BattleGfxMakeShading
 * WHAT IT DOES: Makes the two tables that shade the windows from light above to dark below, one for a high
 * window and one for a low one.
 * HOW: Each entry holds the four colour registers of a line: whether the fixed colour is added or taken away,
 * and its level. The high window has 24 entries for each half and the low one 12, with steps twice as big.
 * Each table ends with an entry that does nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxMakeShading(void)
{
    enum { TABLES_BYTES = 0x0120, NO_LEVEL = 0xE0 };
    u16 at;

    set_levels(0xAB, 0x55);
    for (at = 0; at != TABLES_BYTES; at++) {
        wr8(menu_shading + at, 0);
    }
    shade_lines(menu_shading + 1, menu_shading + 97, 0x0060, 0x0055);
    set_levels(0x56, 0xAA);
    shade_lines(menu_shading + 193, menu_shading + 241, 0x0030, 0x00AA);
    wr8(menu_shading + 190, NO_LEVEL);
    wr8(menu_shading + 286, NO_LEVEL);
    wr8(menu_shading + 188, 0);
    wr8(menu_shading + 189, 0);
    wr8(menu_shading + 191, 0);
    wr8(menu_shading + 284, 0);
    wr8(menu_shading + 285, 0);
    wr8(menu_shading + 287, 0);
}
