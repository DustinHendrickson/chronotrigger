/* Where the backgrounds stand: the line tables with their scroll positions, waves in them, and the shaking of
   the picture. */
#include "ct.h"

enum {
    LINE_ENTRY = 4,             /* across and down, a word each */
    TABLE_SIZE = 0x80
};

/* The first two backgrounds' positions: the scene's, the shaking and the scene's own movement. */
static void sum_scene_scroll(void)
{
    u16 v;

    v = rd16(field_scroll_places);
    v = (u16)(v + rd16(shake_bg1_x));
    v = (u16)(v + rd16(scene_drift_x));
    wr16(screen_scratch, v);
    v = rd16(field_scroll_places + 2);
    v = (u16)(v + rd16(shake_bg1_y));
    v = (u16)(v + rd16(scene_drift_y));
    wr16(screen_scratch + 2, v);
    v = rd16(field_scroll_places + 4);
    v = (u16)(v + rd16(shake_bg2_x));
    wr16(screen_scratch + 4, v);
    v = rd16(field_scroll_places + 6);
    v = (u16)(v + rd16(shake_bg2_y));
    wr16(screen_scratch + 6, v);
}

/* The third background's position as the screen effect's two scripts give it. */
static void sum_effect_scroll(void)
{
    u16 v;

    v = rd16(script_layer_x);
    v = (u16)(v + rd16(script_moved_x));
    v = (u16)(v + rd16(shake_bg3_x));
    wr16(screen_scratch + 8, v);
    v = rd16(script_layer_y);
    v = (u16)(v + rd16(script_moved_y));
    v = (u16)(v + rd16(shake_bg3_y));
    wr16(screen_scratch + 10, v);
}

/*
 * @routine CD:06B4 BattleGfxBuildScrollTables
 * WHAT IT DOES: Builds the frame's scroll tables in the way the running screen effect needs.
 * HOW: A number picks the builder: 0 plain, 1 with the third background moved by the effect, 2 waves on all
 * three, 3 waves on the third over the whole height.
 * WAITS: no.
 * Entry: a, of which only the high byte goes into the index. Exit: A's high byte.
 */
u16 BattleGfxBuildScrollTables(u16 a)
{
    return BattleGfxScrollBuilder(W(HI(a), rd8(scroll_builder) << 1));
}

/*
 * @routine CD:06C4 BattleGfxScrollPlain
 * WHAT IT DOES: Scroll tables with all three backgrounds where the scene has them.
 * HOW: Adds the scene's positions and the shaking, and fills the tables.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScrollPlain(void)
{
    u16 v;

    sum_scene_scroll();
    v = rd16(field_scroll_places + 8);
    wr16(screen_scratch + 8, (u16)(v + rd16(shake_bg3_x)));
    v = rd16(field_scroll_places + 10);
    wr16(screen_scratch + 10, (u16)(v + rd16(shake_bg3_y)));
    return BattleGfxFillScrollTables();
}

/* Four entries of one half, two bytes apart from the other half's. */
static void fill_four(u32 table, u16 v)
{
    u16 i;

    for (i = 0; i < 4 * LINE_ENTRY; i += LINE_ENTRY) {
        wr16(table + i, v);
    }
}

/*
 * @routine CD:0706 BattleGfxFillScrollTables
 * WHAT IT DOES: Fills the three backgrounds' scroll tables with one position each.
 * HOW: 32 entries a table, four at a time.
 * WAITS: no.
 * Entry: the six sums in scratch places. Exit: 0.
 */
u16 BattleGfxFillScrollTables(void)
{
    u16 at;

    for (at = 0; at != TABLE_SIZE; at += 4 * LINE_ENTRY) {
        fill_four(line_bg1_scroll + at, rd16(screen_scratch));
        fill_four(line_bg1_scroll + 2 + at, rd16(screen_scratch + 2));
        fill_four(line_bg2_scroll + at, rd16(screen_scratch + 4));
        fill_four(line_bg2_scroll + 2 + at, rd16(screen_scratch + 6));
        fill_four(line_bg3_scroll + at, rd16(screen_scratch + 8));
        fill_four(line_bg3_scroll + 2 + at, rd16(screen_scratch + 10));
    }
    return 0;
}

/*
 * @routine CD:076C BattleGfxScrollWithEffect
 * WHAT IT DOES: Scroll tables with the third background moved by the screen effect.
 * HOW: The effect's two scripts have a position each; both and the shaking are added.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScrollWithEffect(void)
{
    sum_scene_scroll();
    sum_effect_scroll();
    return BattleGfxFillScrollTables();
}

/* A position on one line: with the wave's offset for that line, if the background waves. */
static u16 waved(u32 wave_on, u32 position, u8 line)
{
    u16 v;

    if (rd16(wave_on) == 0) {
        return rd16(position);
    }
    v = rd16(wave_offsets + line);
    return (u16)(v + rd16(position));
}

/*
 * @routine CD:07B9 BattleGfxScrollTallWaves
 * WHAT IT DOES: Scroll tables with waves, the third background's twice as long as the others'.
 * HOW: Builds the tables with waves and goes on for the third background's second half.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScrollTallWaves(void)
{
    u8 line = BattleGfxScrollWaves().x;

    do {
        wr16(line_bg3_scroll + line, waved(bg3_waves_now, screen_scratch + 8, line));
        wr16(line_bg3_scroll + 2 + line, rd16(screen_scratch + 10));
        line = (u8)(line + LINE_ENTRY);
    } while (line != 0);
    return 0;
}

/*
 * @routine CD:07E2 BattleGfxScrollWaves
 * WHAT IT DOES: Scroll tables in which any of the three backgrounds can wave from side to side.
 * HOW: A word for each background says whether it waves; the wave itself is a table with an offset for each
 * line, added to the position across.
 * WAITS: no.
 * Entry: nothing. Exit: a 0, x the offset behind the last entry, $80.
 */
struct r_a16_x8 BattleGfxScrollWaves(void)
{
    u8 line;

    sum_scene_scroll();
    sum_effect_scroll();
    wr16(bg1_waves_now, rd16(battle_bg1_waves));
    wr16(bg2_waves_now, rd16(battle_bg2_waves));
    wr16(bg3_waves_now, rd16(battle_bg3_waves));
    for (line = 0; line != TABLE_SIZE; line += LINE_ENTRY) {
        wr16(line_bg1_scroll + line, waved(bg1_waves_now, screen_scratch, line));
        wr16(line_bg2_scroll + line, waved(bg2_waves_now, screen_scratch + 4, line));
        wr16(line_bg3_scroll + line, waved(bg3_waves_now, screen_scratch + 8, line));
        wr16(line_bg1_scroll + 2 + line, rd16(screen_scratch + 2));
        wr16(line_bg2_scroll + 2 + line, rd16(screen_scratch + 6));
        wr16(line_bg3_scroll + 2 + line, rd16(screen_scratch + 10));
    }
    return (struct r_a16_x8){ 0, line };
}

/*
 * @routine CD:0B16 BattleGfxScatteredByte
 * WHAT IT DOES: A number that looks random and changes every frame.
 * HOW: A table of 256 scattered bytes, read at a place plus the frame counter plus carry.
 * WAITS: no.
 * Entry: a the place, its high byte part of the index; c added. Exit: a the number; c the sum's carry.
 */
struct r_a8_c BattleGfxScatteredByte(u16 a, bool c)
{
    u8 at = add8(LO(a), rd8(battle_frame_count), &c);

    return (struct r_a8_c){ rd8(random_numbers + W(HI(a), at)), c };
}

/* The strength goes one step towards what is wanted; a shaking that comes down to 0 is over. */
static void step_strength(u32 strength, u32 wanted, u32 on)
{
    u8 now = rd8(strength), goal = rd8(wanted);

    if (now == goal) {
        return;
    }
    if (now < goal) {
        inc8(strength);
    } else if (dec8(strength) == 0) {
        wr8(on, 0);
    }
}

/*
 * @routine CD:0B51 BattleGfxShakeScreen
 * WHAT IT DOES: Shakes the picture: every few frames a new scattered distance across and one down, multiplied
 * by a strength that swells or fades. It also hands ordered colour changes to the field's colour routine.
 * HOW: Across and down each have 8 bytes: on, distance, two counters with their limits, strength and the
 * strength wanted. The high byte of the product goes to those backgrounds whose bits are set in a mask. When
 * a direction is off its three offsets are cleared. An order for the colour routine is one entry of 12 bytes
 * (bit 7) or two.
 * WAITS: no.
 * Entry: a, of which only the high byte goes into the table's index and the cleared offsets. Exit: A's high
 * byte.
 */
u16 BattleGfxShakeScreen(u16 a)
{
    u16 across, down;
    u8 high = HI(a), v, layers, order;

    if (rd8(shake_x_on) == 0) {
        wr16(shake_bg1_x, W(high, 0));
        wr16(shake_bg2_x, W(high, 0));
        wr16(shake_bg3_x, W(high, 0));
        wr8(screen_scratch, 0);
    } else {
        inc8(shake_x_count);
        v = rd8(shake_x_count);
        if (v >= rd8(shake_x_period)) {
            wr8(shake_x_count, 0);
            wr8(shake_x_distance, BattleGfxScatteredByte(W(high, v), true).a);
        }
        wr8(WRMPYA, rd8(shake_x_distance));
        inc8(shake_x_fade_count);
        v = rd8(shake_x_fade_count);
        if (v >= rd8(shake_x_fade_period)) {
            wr8(shake_x_fade_count, 0);
            step_strength(shake_x_strength, shake_x_goal, shake_x_on);
        }
        wr8(WRMPYB, rd8(shake_x_strength));
        wr8(screen_scratch, rd8(RDMPYH));
    }

    if (rd8(shake_y_on) == 0) {
        wr16(shake_bg1_y, W(high, 0));
        wr16(shake_bg2_y, W(high, 0));
        wr16(shake_bg3_y, W(high, 0));
        wr8(screen_scratch + 2, 0);
    } else {
        inc8(shake_y_count);
        v = rd8(shake_y_count);
        if (v >= rd8(shake_y_period)) {
            wr8(shake_y_count, 0);
            wr8(shake_y_distance, BattleGfxScatteredByte(W(high, 0x40), true).a);
        }
        wr8(WRMPYA, rd8(shake_y_distance));
        inc8(shake_y_fade_count);
        v = rd8(shake_y_fade_count);
        if (v >= rd8(shake_y_fade_period)) {
            wr8(shake_y_fade_count, 0);
            step_strength(shake_y_strength, shake_y_goal, shake_y_on);
        }
        wr8(WRMPYB, rd8(shake_y_strength));
        wr8(screen_scratch + 2, rd8(RDMPYH));
    }

    across = W(high, rd8(screen_scratch));
    down = W(high, rd8(screen_scratch + 2));
    layers = rd8(shake_layers);
    if (layers & 0x80) {
        wr16(shake_bg1_x, across);
    }
    if (layers & 0x40) {
        wr16(shake_bg1_y, down);
    }
    if (layers & 0x20) {
        wr16(shake_bg2_x, across);
    }
    if (layers & 0x10) {
        wr16(shake_bg2_y, down);
    }
    if (layers & 0x08) {
        wr16(shake_bg3_x, across);
    }
    if (layers & 0x04) {
        wr16(shake_bg3_y, down);
    }

    order = rd8(colour_order);
    if (order == 0) {
        return W(high, 0);
    }
    if (order & 0x80) {
        move_up(colour_change_entries + 24, ordered_fade + 1, 12);
        clear8(colour_order, 0x80);
    } else {
        move_up(colour_change_entries, ordered_colour_changes, 24);
        clear8(colour_order, 0x01);
    }
    return 0;
}

/*
 * @routine CD:0CA1 BattleGfxSetScreenDefaults
 * WHAT IT DOES: Gives the battle's screen the layout the field left: map places, scroll tables and registers.
 * HOW: Copies the field's values. With the darkened scene the second background's map loses its size bit.
 * Then the scroll tables are filled, and the routine runs into the one for the registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetScreenDefaults(void)
{
    u16 at;

    wr8(line_bg1_map, rd8(field_map_places));
    wr8(line_bg2_map, rd8(field_map_places + 1));
    wr8(line_bg4_map, rd8(field_map_places + 3));
    if (rd8(battle_scene_marks) & 0x01) {
        wr8(line_bg2_map, rd8(line_bg2_map) & 0xFE);
    }
    for (at = 0; at != TABLE_SIZE; at += LINE_ENTRY) {
        wr16(line_bg1_scroll + at, rd16(field_scroll_places));
        wr16(line_bg1_scroll + 2 + at, rd16(field_scroll_places + 2));
        wr16(line_bg2_scroll + at, rd16(field_scroll_places + 4));
        wr16(line_bg2_scroll + 2 + at, rd16(field_scroll_places + 6));
        wr16(line_bg3_scroll + at, rd16(field_scroll_places + 8));
        wr16(line_bg3_scroll + 2 + at, rd16(field_scroll_places + 10));
    }
    BattleGfxSetLayerDefaults();
}

/*
 * @routine CD:0CF6 BattleGfxSetLayerDefaults
 * WHAT IT DOES: Gives the layers, their windows and the colour mixing the values the scene had, at full
 * brightness.
 * HOW: Copies the field's values into the places the frame routine and the line tables read; the fixed colour
 * is set to none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetLayerDefaults(void)
{
    enum { NO_FIXED_COLOUR = 0xE0, FULL_BRIGHTNESS = 0x0F };

    wr8(line_bg3_map, rd8(field_map_places + 2));
    wr16(screen_layers, rd16(field_screen_layers));
    wr16(window_layers, rd16(field_window_layers));
    wr16(colour_math, rd16(field_colour_math));
    wr16(screen_mode, rd16(field_screen_mode));
    wr16(fixed_colour_now, rd16(field_fixed_colours));
    wr8(fixed_colour_now, NO_FIXED_COLOUR);
    wr8(fixed_colour_wanted, NO_FIXED_COLOUR);
    wr8(battle_brightness, FULL_BRIGHTNESS);
}
