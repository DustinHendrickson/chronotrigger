/* Effects that cut a shape out of the picture: the circles that open and close, the flattened spot, the
   four-cornered shape, and the two that take the map over for a time. A script gives the effect's number,
   and it runs one step a frame until it takes itself off. */
#include "ct.h"

enum {
    CHANNEL_SHAPE = 0x20,     /* the HDMA channel that hands the window's edges to the picture */
    CHANNEL_FADE = 0x80,
    ALL_BUT_LAYER_4 = 0x17,   /* layers 1 to 3 and the sprites */
    WHOLE_CIRCLE = 0,
    FLAT_BELOW = 1,           /* the lower half at half its height */
    LEAVE_OUTSIDE = 0x80
};

/* Which layers the shape cuts, on the main and on the sub screen. */
static void cut_layers(u8 main_screen, u8 sub_screen)
{
    wr8(lines_map_layers + 2, main_screen);
    wr8(lines_map_layers + 3, sub_screen);
}

/* How the windows act on layers 1 and 2, on layer 3, and on sprites and colour. */
static void window_masks(u8 layers_1_2, u8 layer_3, u8 sprites_colour)
{
    wr8(window_setting_bg12, layers_1_2);
    wr8(window_setting_bg34, layer_3);
    wr8(window_setting_sprites, sprites_colour);
}

/* The shape goes into the line table that is not being shown. */
static void aim_at_hidden_table(u32 address, u32 bank)
{
    wr16(address, rd8(line_table_state) != 0 ? 0x17C8 : 0x1AC8);
    wr8(bank, 0x7F);
}

/* The effect's circle as the scripts and the steps left it. */
static void draw_effect_circle(u8 kind)
{
    wr8(window_shape_work_50, rd8(effect_circle_x));
    wr8(window_shape_work_52, rd8(effect_circle_y));
    wr8(window_shape_work_54, rd8(window_shape_step));
    set8(line_effect_channels, CHANNEL_SHAPE);
    aim_at_hidden_table(round_window_table, round_window_bank);
    SystemCircleWindowEntry(kind);
}

/* A growing circle comes to its end with the step it is on: that size is drawn once more. */
static void stop_growing(void)
{
    u8 radius = rd8(window_shape_step);

    if (radius >= rd8(effect_circle_last_radius)) {
        wr8(screen_effect, 0);
        dec8(window_shape_step);
    }
}

/*
 * @routine C0:21E1 FieldStepEffect
 * WHAT IT DOES: Goes one step on in the screen effect a script has started.
 * HOW: The effect's number less 1 picks a routine; 0 is no effect.
 * WAITS: only in the two effects that take the map over.
 * Entry: nothing. Exit: nothing.
 */
void FieldStepEffect(void)
{
    u8 effect = rd8(screen_effect);
    u16 index;

    if (effect != 0) {
        index = (u8)((effect - 1) << 1);
        FieldScreenEffect(index, LO(index));
    }
}

/*
 * @routine C0:220E FieldCircleOpens
 * WHAT IT DOES: Effect 1: a round hole in layers 1 and 2 grows.
 * HOW: The radius goes up by one each frame. At the wanted size the effect takes itself off after a last
 * drawing.
 * WAITS: no.
 * Entry: centre, radius and last radius in work RAM. Exit: nothing.
 */
void FieldCircleOpens(void)
{
    stop_growing();
    cut_layers(ALL_BUT_LAYER_4, ALL_BUT_LAYER_4);
    window_masks(0x22, 0, 0);
    draw_effect_circle(WHOLE_CIRCLE);
    inc8(window_shape_step);
}

/*
 * @routine C0:2269 FieldCircleCloses
 * WHAT IT DOES: Effect 2: the round hole shrinks to nothing.
 * HOW: The radius goes down by one each frame. At 0 the windows are turned off and the effect takes
 * itself off.
 * WAITS: no.
 * Entry: centre and radius in work RAM. Exit: nothing.
 */
void FieldCircleCloses(void)
{
    if (rd8(window_shape_step) == 0) {
        wr8(screen_effect, 0);
        cut_layers(0, 0);
        window_masks(0, 0, 0);
        clear8(line_effect_channels, CHANNEL_SHAPE);
        return;
    }
    dec8(window_shape_step);
    cut_layers(ALL_BUT_LAYER_4, ALL_BUT_LAYER_4);
    window_masks(0x22, 0, 0);
    draw_effect_circle(WHOLE_CIRCLE);
}

/*
 * @routine C0:22D8 FieldLineFade
 * WHAT IT DOES: Effect 3: the picture goes or comes line by line, by window edges that another program
 * moves.
 * HOW: While that program is at work, its step is run and the window is kept over everything, with full
 * brightness. Afterwards the windows are turned off for the kinds below 2; the others leave the picture
 * covered. The effect stays on until the script takes it off.
 * WAITS: no.
 * Entry: x: only handed on. Exit: nothing.
 */
void FieldLineFade(u8 x)
{
    if (rd8(window_shape_work_50) != 0) {
        cut_layers(ALL_BUT_LAYER_4, ALL_BUT_LAYER_4);
        window_masks(0x88, 0x88, 0x88);
        wr8(second_window_left, 0);
        wr8(second_window_right, 0xFF);
        SystemWindowWipeEntry(x);
        set8(line_effect_channels, CHANNEL_FADE);
        wr8(field_brightness, 15);
        return;
    }
    if (rd8(window_shape_step) < 2) {
        cut_layers(0, 0);
        window_masks(0, 0, 0);
        wr8(second_window_right, 0);
        clear8(line_effect_channels, CHANNEL_FADE);
    }
    FieldEffectRests();
}

/*
 * @routine C0:2329 FieldEffectRests
 * WHAT IT DOES: Effect 13: nothing happens, but the number shows the script that an effect is there.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldEffectRests(void)
{
}

/* The settings of a spot of colour: only the colour window has the shape. */
static void prepare_spot(void)
{
    cut_layers(ALL_BUT_LAYER_4, ALL_BUT_LAYER_4);
    window_masks(0, 0, 0x20);
    wr8(colour_mixing_window, 0x12);
}

/*
 * @routine C0:232A FieldSpotGrows
 * WHAT IT DOES: Effect 4: a spot in which the colours are blended with the fixed colour grows.
 * HOW: As the growing circle, but the shape is flattened below and only colour goes by it.
 * WAITS: no.
 * Entry: centre, radius and last radius in work RAM. Exit: nothing.
 */
void FieldSpotGrows(void)
{
    stop_growing();
    prepare_spot();
    draw_effect_circle(FLAT_BELOW);
    inc8(window_shape_step);
}

/*
 * @routine C0:238A FieldSpotShrinks
 * WHAT IT DOES: Effect 5: the spot shrinks to nothing.
 * HOW: The radius goes down by one each frame; at 0 everything is put back.
 * WAITS: no.
 * Entry: centre and radius in work RAM. Exit: nothing.
 */
void FieldSpotShrinks(void)
{
    if (rd8(window_shape_step) == 0) {
        FieldEffectEnds();
        return;
    }
    dec8(window_shape_step);
    prepare_spot();
    draw_effect_circle(FLAT_BELOW);
}

/*
 * @routine C0:23E2 FieldEffectEnds
 * WHAT IT DOES: Effect 14, and the end of the spot: takes any shape off the picture.
 * HOW: No effect, no windows, usual colour blending, a neutral fixed colour, and the channel off.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldEffectEnds(void)
{
    enum { NO_COLOUR = 0xE0 };

    wr8(screen_effect, 0);
    cut_layers(0, 0);
    window_masks(0, 0, 0);
    wr8(colour_mixing_window, 0x02);
    wr8(field_fixed_colour, NO_COLOUR);
    wr8(fixed_colour_target, NO_COLOUR);
    clear8(line_effect_channels, CHANNEL_SHAPE);
}

/*
 * @routine C0:2409 FieldFourCornersMove
 * WHAT IT DOES: Effect 6: a four-cornered shape in the colour window, whose corners move.
 * HOW: Counts the frames that are left; at the end the effect takes itself off and the first, third,
 * fifth and seventh of the eight speeds become 0. The whole pixels of the corners go to the routine that
 * fills the shape's lines, then the corners move on.
 * WAITS: no.
 * Entry: frames, corners and speeds in bank $7F. Exit: nothing.
 */
void FieldFourCornersMove(void)
{
    enum { CORNERS = 4 };
    u8 frames = rd8(corners_frames_left);

    if (frames != 0) {
        wr8(corners_frames_left, (u8)(frames - 1));
    } else {
        wr8(screen_effect, 0);
        wr16(corner_speeds, 0);
        wr16(corner_speeds + 4, 0);
        wr16(corner_speeds + 8, 0);
        wr16(corner_speeds + 12, 0);
    }
    prepare_spot();
    for (u16 i = 0; i < CORNERS; i++) {
        wr8(shape_corners + 2 * i, rd8(corner_places + 1 + 4 * i));
    }
    for (u16 i = 0; i < CORNERS; i++) {
        wr8(shape_corners + 1 + 2 * i, rd8(corner_places + 3 + 4 * i));
    }
    set8(line_effect_channels, CHANNEL_SHAPE);
    aim_at_hidden_table(window_shape_work_50, window_shape_work_52);
    SystemFourCornerWindowEntry();
    FieldFourCornersStep();
}

/*
 * @routine C0:24A7 FieldFourCornersStep
 * WHAT IT DOES: Moves the corners of the four-cornered shape on by their speeds.
 * HOW: Eight words, column and row of each corner in 256ths of a pixel, each with its speed added.
 * WAITS: no.
 * Entry: corners and speeds in bank $7F. Exit: nothing.
 */
void FieldFourCornersStep(void)
{
    for (u16 i = 0; i < 16; i += 2) {
        u16 place = rd16(corner_places + i);
        wr16(corner_places + i, (u16)(place + rd16(corner_speeds + i)));
    }
}

/* A circle near the top of the picture, in the middle. */
static void place_fixed_circle(u8 radius)
{
    wr8(window_shape_work_50, 0x7C);
    wr8(window_shape_work_52, 0x06);
    wr8(window_shape_work_54, radius);
    set8(line_effect_channels, CHANNEL_SHAPE);
}

/* These effects come in two numbers: the first draws into one of the two tables and goes on as the
   second, which draws into the other table and is the last. */
static void draw_in_both_tables(u8 first)
{
    aim_at_hidden_table(round_window_table, round_window_bank);
    SystemCircleWindowEntry(WHOLE_CIRCLE);
    if (rd8(screen_effect) == first) {
        inc8(screen_effect);
    } else {
        wr8(screen_effect, 0);
    }
}

/*
 * @routine C0:2514 FieldLayer3InCircle
 * WHAT IT DOES: Effects 7 and 8: a circle of radius 41 at the top of the picture inside which layer 3 is
 * seen.
 * HOW: Layer 3 has the window, the colour math goes by it, and the scroll positions of layers 2 and 3 are
 * set to fixed places. Drawn twice, once for each table; it stays afterwards.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayer3InCircle(void)
{
    cut_layers(ALL_BUT_LAYER_4, 0);
    wr8(window_setting_bg12, 0);
    wr8(window_setting_sprites, 0);
    wr8(window_setting_bg34, 0x03);
    wr8(colour_mixing_window, 0x22);
    place_fixed_circle(0x29);
    wr16(bg2_scroll_down, 0x0100);
    wr16(bg3_scroll_across, 0xF01D);
    wr16(bg3_scroll_down, 0x01C0);
    draw_in_both_tables(7);
}

/*
 * @routine C0:2589 FieldLayer3CutByCircle
 * WHAT IT DOES: Effects 9 and 10: the same kind of circle, of radius 39, inside which layer 3 is left out.
 * HOW: Layer 3 goes to the main screen, the other layers and the sprites to the sub screen, layer 2
 * moves to a fixed place, and layer 3 is the one blended. Layer 2 has the window too, but nothing on the
 * sub screen is cut. Drawn twice, once for each table; it stays afterwards.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayer3CutByCircle(void)
{
    cut_layers(ALL_BUT_LAYER_4, 0);
    wr8(window_setting_bg12, 0x20);
    wr8(window_setting_sprites, 0);
    wr8(window_setting_bg34, 0x02);
    wr8(colour_mixing_window, 0x22);
    wr8(place_colour_mixing, 0x04);
    wr8(field_colour_mixing, 0x04);
    wr8(map_main_layers, 0x04);
    wr8(lines_map_layers, 0x04);
    wr8(map_sub_layers, 0x13);
    wr8(lines_map_layers + 1, 0x13);
    wr16(bg2_scroll_down, 0x0100);
    place_fixed_circle(0x27);
    draw_in_both_tables(9);
}

/*
 * @routine C0:260E FieldEffectToScene
 * WHAT IT DOES: Effect 11: leaves the map for one of the scenes the scene loader runs, number $85.
 * HOW: Layer 1's tile map is built anew at its first place and sent, the battle's lists are written as if
 * a battle began, one more frame is shown, and the line interrupt's work is switched off before the
 * loader takes over.
 * WAITS: the vertical blank, twice; it does not come back.
 * Entry: nothing. Exit: none.
 */
void FieldEffectToScene(void)
{
    MapDrawLayer1();
    MapRestartLayer1();
    FieldBuildLines();
    wr8(map_uploads_wanted, 1);
    FieldWaitForBlank();
    FieldPrepareBattle();
    FieldBuildLines();
    FieldWaitForBlank();
    wr8(NMITIMEN, 0x81);
    wr8(HDMAEN, 0);
    wr8(line_interrupt_off, 0x80);
    SystemSceneStartEntry(0x85);
}

/* One frame with nothing but the line tables. */
static void show_frame(void)
{
    FieldBuildLines();
    FieldWaitForBlank();
}

/*
 * @routine C0:264F FieldCircleShowsLayer
 * WHAT IT DOES: Effect 12: everything stops while a circle opens over the map, stays for a while and
 * closes again.
 * HOW: The first layer's tile map is built in the place of the second's, so that the circle can show the
 * bare map. After 32 frames the circle grows by 2 a frame for 20 frames, keeps its size for 32, and
 * shrinks for 20. Then the windows go and layer 2 has its own tile map again. The effect ends as number
 * 13, which rests. The byte for the layers cut on the sub screen gets the tile map's address, surely a
 * slip.
 * WAITS: the vertical blank, 106 times.
 * Entry: nothing. Exit: nothing.
 */
void FieldCircleShowsLayer(void)
{
    enum { STEPS = 20, STILL = 32 };
    u8 address;

    MapDrawLayer1();
    MapRestartLayer2();
    MapRestartLayer3();
    FieldBuildLines();
    wr8(map_uploads_wanted, 2);
    wr8(lines_map_layers, 0x13);
    wr8(lines_map_layers + 2, 0x11);
    wr8(bg2_waves, 0x11);
    address = rd8(bg2_map_page);
    wr8(lines_map_addresses + 1, address);
    wr8(lines_map_layers + 3, address);
    wr8(circle_scene_count, STILL);
    FieldWaitForBlank();
    do {
        show_frame();
    } while (dec8(circle_scene_count) != 0);

    window_masks(0x22, 0, 0);
    wr8(window_shape_work_50, 0x78);
    wr8(window_shape_work_52, 0x20);
    wr8(window_shape_step, 1);
    set8(line_effect_channels, CHANNEL_SHAPE);
    wr8(circle_scene_count, STEPS);
    do {
        FieldDrawStandingCircle();
        inc8(window_shape_step);
        inc8(window_shape_step);
        show_frame();
    } while (dec8(circle_scene_count) != 0);

    wr8(circle_scene_count, STILL);
    do {
        FieldDrawStandingCircle();
        show_frame();
    } while (dec8(circle_scene_count) != 0);

    wr8(circle_scene_count, STEPS);
    do {
        FieldDrawStandingCircle();
        dec8(window_shape_step);
        dec8(window_shape_step);
        show_frame();
    } while (dec8(circle_scene_count) != 0);

    wr8(screen_effect, 13);
    wr8(bg2_waves, 0);
    cut_layers(0, 0);
    window_masks(0, 0, 0);
    clear8(line_effect_channels, CHANNEL_SHAPE);
    address = rd8(bg2_map_page);
    wr8(lines_map_addresses + 1, address | rd8(bg2_map_size));
    show_frame();
}

/*
 * @routine C0:2725 FieldDrawStandingCircle
 * WHAT IT DOES: Draws the circle of effect 12 for one frame.
 * HOW: Only the radius changes; the lines above and below the circle are left as they are.
 * WAITS: no.
 * Entry: the radius in work RAM. Exit: nothing.
 */
void FieldDrawStandingCircle(void)
{
    wr8(window_shape_work_54, rd8(window_shape_step));
    aim_at_hidden_table(round_window_table, round_window_bank);
    SystemCircleWindowEntry(LEAVE_OUTSIDE | WHOLE_CIRCLE);
}
