/*
 * Full-screen effects of battle, script opcodes: which layers show, how they mix, windows, mosaic
 * and single colours. The opcodes write copies in work RAM, which the frame's work sends to the
 * registers.
 *
 * Several operands go through a mask first, so that a script can take layers out for the effects it
 * runs on. An operand that is a bit field is in the order of the register it stands for.
 */
#include "ct.h"

enum {
    INTENSITY = 0x1F, PLANES = 0xE0,        /* the parts of the fixed colour's byte */
    WINDOW_INSIDE_OUT = 0x00FF,             /* left edge 255, right edge 0: an empty window */
    WINDOW_WHOLE_LINE = 0xFF00              /* left edge 0, right edge 255 */
};

/* An operand of the running opcode. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

/* The operand, without the layers that are masked out. */
static u8 allowed_layers(u16 n)
{
    u8 layers = operand(n);

    return layers & rd8(layers_allowed);
}

/*
 * @routine CD:17BE BattleGfxScreenCopyColor
 * WHAT IT DOES: Screen script opcode: gives one colour the value of another.
 * HOW: Operands: the colour to take, the colour to set. Done in both copies of the palette.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenCopyColor(u16 kept)
{
    u16 from = (u16)(W(HI(kept), operand(0)) << 1);
    u16 to = (u16)(W(HI(kept), operand(1)) << 1);

    wr16(screen_palettes + to, rd16(screen_palettes + from));
    wr16(shown_palettes + to, rd16(shown_palettes + from));
    inc16(screen_script_pointer);
    return 0;
}

/*
 * @routine CD:1864 BattleGfxScreenBackdropColor
 * WHAT IT DOES: Screen script opcode: sets colour 0, which shows where no layer has a dot.
 * HOW: The operand is a word. Done in both copies of the palette.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenBackdropColor(void)
{
    u16 color = rd16(rd24(screen_script_pointer));

    wr16(screen_palettes, color);
    wr16(shown_palettes, color);
    inc16(screen_script_pointer);
    return 0;
}

/*
 * @routine CD:17FF BattleGfxScreenLayerMask
 * WHAT IT DOES: Screen script opcode: sets the mask that later opcodes put over their layers.
 * HOW: One operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLayerMask(void)
{
    wr8(layers_allowed, operand(0));
}

/*
 * @routine CD:20ED BattleGfxScreenMode
 * WHAT IT DOES: Screen script opcode: sets the background mode for the part of the screen where the
 * effect shows.
 * HOW: One operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenMode(void)
{
    wr8(screen_mode, operand(0));
}

/*
 * @routine CD:2EF7 BattleGfxScreenMosaicStep
 * WHAT IT DOES: Screen script opcode: makes the mosaic blocks larger or smaller.
 * HOW: The upper half of the operand names the backgrounds, the lower half is the change. The top
 * bit, which also is the fourth background's, means smaller. The size stays from 0 to 15.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 where the size stopped at 0.
 */
u16 BattleGfxScreenMosaicStep(u16 kept)
{
    u8 change, size;

    wr8(screen_scratch, operand(0) >> 4);
    change = operand(0);
    wr8(screen_scratch + 2, change & 0x0F);
    size = rd8(screen_mode + 1) >> 4;
    if (!(change & 0x80)) {
        size += rd8(screen_scratch + 2);
        wr8(screen_scratch + 4, size);
        size = (size & 0xF0) ? 0x0F : rd8(screen_scratch + 4);
    } else {
        size -= rd8(screen_scratch + 2);
        wr8(screen_scratch + 4, size);
        if (size & 0xF0) {
            size = 0;
            kept = 0;
        } else {
            size = rd8(screen_scratch + 4);
        }
    }
    wr8(screen_mode + 1, (u8)(size << 4) | rd8(screen_scratch));
    return kept;
}

/*
 * @routine CD:2F6E BattleGfxScreenLayersAndMath
 * WHAT IT DOES: Screen script opcode: sets the layers mixed in and the two colour math registers.
 * HOW: Operands: the layers of the second screen, the colour math control, the layers math works on.
 * The last goes through the mask.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLayersAndMath(void)
{
    wr8(screen_layers + 1, operand(0));
    wr8(colour_math, operand(1));
    wr8(colour_math + 1, allowed_layers(2));
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + 2));
}

/*
 * @routine CD:2F8B BattleGfxScreenWindowsBg12
 * WHAT IT DOES: Screen script opcode: sets how the windows act on backgrounds 1 and 2.
 * HOW: Bit 3 turns the second window of background 1 on; then the lines the effect leaves alone get
 * empty windows, otherwise windows over the whole line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenWindowsBg12(void)
{
    u16 rest = (operand(0) & 0x08) ? WINDOW_INSIDE_OUT : WINDOW_WHOLE_LINE;

    wr16(window_edges_one_wanted, rest);
    wr16(window_edges_two_wanted, rest);
    wr8(window_choice_bg12, operand(0));
}

/*
 * @routine CD:2FAB BattleGfxScreenWindowsBg34
 * WHAT IT DOES: Screen script opcode: sets how the windows act on backgrounds 3 and 4.
 * HOW: One operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenWindowsBg34(void)
{
    wr8(window_choice_bg34, operand(0));
}

/*
 * @routine CD:2FB1 BattleGfxScreenWindowsSprites
 * WHAT IT DOES: Screen script opcode: sets how the windows act on sprites and on the colour math.
 * HOW: One operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenWindowsSprites(void)
{
    wr8(window_choice_sprites, operand(0));
}

/*
 * @routine CD:3092 BattleGfxScreenWindowLogic
 * WHAT IT DOES: Screen script opcode: sets how the two windows are joined on the backgrounds.
 * HOW: Bits 0 to 5 are the register's; bit 7 is the script's own. The windows of the lines the effect
 * leaves alone are set to suit: the first is empty if background 3 has both upper bits, and over the
 * whole line otherwise. Bit 7 makes the second one a single dot at the right edge.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenWindowLogic(void)
{
    u8 logic = operand(0);

    if (!(logic & 0x80) && (logic & 0x30) == 0x30) {
        wr16(window_edges_one_wanted, WINDOW_INSIDE_OUT);
    } else {
        if (logic & 0x80) {
            wr16(window_edges_two_wanted, 0xFFFF);
        }
        wr16(window_edges_one_wanted, WINDOW_WHOLE_LINE);
    }
    wr8(window_logic_layers, operand(0) & 0x3F);
}

/*
 * @routine CD:30B8 BattleGfxScreenWindowLogicSprites
 * WHAT IT DOES: Screen script opcode: sets how the two windows are joined on sprites and colour math.
 * HOW: One operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenWindowLogicSprites(void)
{
    wr8(window_logic_sprites, operand(0));
}

/*
 * @routine CD:3017 BattleGfxScreenSubWindowLayers
 * WHAT IT DOES: Screen script opcode: sets on which layers of the second screen windows act.
 * HOW: The operand goes through the mask.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenSubWindowLayers(void)
{
    wr8(window_layers + 1, allowed_layers(0));
}

/*
 * @routine CD:3020 BattleGfxScreenMainWindowLayers
 * WHAT IT DOES: Screen script opcode: sets on which layers of the main screen windows act.
 * HOW: The operand goes through the mask.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenMainWindowLayers(void)
{
    wr8(window_layers, allowed_layers(0));
}

/*
 * @routine CD:3029 BattleGfxScreenSubLayers
 * WHAT IT DOES: Screen script opcode: sets the layers of the second screen, which are mixed in.
 * HOW: The operand goes through the mask.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenSubLayers(void)
{
    wr8(screen_layers + 1, allowed_layers(0));
}

/*
 * @routine CD:3032 BattleGfxScreenMainLayers
 * WHAT IT DOES: Screen script opcode: sets the layers of the main screen.
 * HOW: The operand goes through the mask.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenMainLayers(void)
{
    wr8(screen_layers, allowed_layers(0));
}

/*
 * @routine CD:303B BattleGfxScreenFixedColor
 * WHAT IT DOES: Screen script opcode: sets the fixed colour that is mixed in, or makes it stronger or
 * weaker.
 * HOW: Operands: the colour's byte, a change of the intensity. With a change of 0 the byte is set;
 * otherwise the byte is not used, the planes stay, and the intensity stops at 0 or 31.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenFixedColor(void)
{
    u8 change = operand(1);
    u8 color;

    if (change == 0) {
        color = operand(0);
    } else {
        u8 intensity = rd8(fixed_colour_wanted) & INTENSITY;

        intensity += operand(1);
        wr8(screen_scratch, intensity);
        if (intensity & PLANES) {
            wr8(screen_scratch, (change & 0x80) ? 0 : INTENSITY);
        }
        color = rd8(fixed_colour_wanted) & PLANES;
        color |= rd8(screen_scratch);
    }
    wr8(fixed_colour_wanted, color);
    inc16(screen_script_pointer);
}

/*
 * @routine CD:3083 BattleGfxScreenMathLayers
 * WHAT IT DOES: Screen script opcode: sets the layers colour math works on, and whether it adds,
 * subtracts or halves.
 * HOW: The operand goes through the mask.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenMathLayers(void)
{
    wr8(colour_math + 1, allowed_layers(0));
}

/*
 * @routine CD:308C BattleGfxScreenMathControl
 * WHAT IT DOES: Screen script opcode: sets the colour math control: where it works and what it mixes.
 * HOW: One operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenMathControl(void)
{
    wr8(colour_math, operand(0));
}
