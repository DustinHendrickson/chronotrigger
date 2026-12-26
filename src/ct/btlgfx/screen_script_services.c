/*
 * Full-screen effects of battle, script opcodes: requests to other parts of the battle's picture,
 * such as sounds, loading, colour changes and switches of the frame's work, and opcodes whose work is
 * done by a routine elsewhere.
 *
 * `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
 * part of the indexes made from operands.
 */
#include "ct.h"

enum { FIGHTERS = 11, OTHER_PALETTES = 0x08 };

/* An operand of the running opcode, alone or below the accumulator's high byte. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}


/*
 * @routine CD:17DF BattleGfxScreenColorStage
 * WHAT IT DOES: Screen script opcode: chooses the stage of the background colours that change in
 * stages during a battle.
 * HOW: With the top bit set the lower bits are the stage; without it the frame's work goes by a pair
 * of numbers in the battle's records again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenColorStage(void)
{
    wr8(scene_colours_order, operand(0));
}

/*
 * @routine CD:1805 BattleGfxScreenSwayingBeam
 * WHAT IT DOES: Screen script opcode: draws a beam that sways from side to side.
 * HOW: The work is done by a routine elsewhere.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
 */
u16 BattleGfxScreenSwayingBeam(u16 kept)
{
    return BattleGfxScreenSwingBeam(kept);
}

/*
 * @routine CD:180A BattleGfxScreenLoadGraphics
 * WHAT IT DOES: Screen script opcode: asks for a set of graphics to be loaded.
 * HOW: The operand is the set. The loading runs outside the frame's work; another opcode waits for
 * the end of it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLoadGraphics(void)
{
    wr8(extra_tiles_number, operand(0));
    inc8(extra_tiles_wanted);
}

/*
 * @routine CD:1834 BattleGfxScreenColorsCount
 * WHAT IT DOES: Screen script opcode: counts up a byte, and ends the last four colour changes when it
 * comes round to 0.
 * HOW: The effect's start sets the byte to 0, so this comes at the 256th time only. No operand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenColorsCount(void)
{
    if (inc8(effect_colour_count) == 0) {
        wr8(colour_change_entries + 36, 0);
        wr8(colour_change_entries + 24, 0);
        wr8(colour_change_entries + 12, 0);
        wr8(colour_change_entries, 0);
    }
    dec16(screen_script_pointer);
}

/*
 * @routine CD:184B BattleGfxScreenSwirlRunning
 * WHAT IT DOES: Screen script opcode: distorts the layer's lines in a swirl whose waves run by a count
 * of their own.
 * HOW: The work is done by a routine elsewhere.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
 */
u16 BattleGfxScreenSwirlRunning(u16 kept)
{
    return BattleGfxWaveOwnClock(kept);
}

/*
 * @routine CD:1850 BattleGfxScreenCurtain
 * WHAT IT DOES: Screen script opcode: opens a window from the first point of the action, first across
 * and then down.
 * HOW: The work is done by a routine elsewhere, which the operand tells the direction.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenCurtain(void)
{
    return BattleGfxScreenCrossBar();
}

/*
 * @routine CD:1855 BattleGfxScreenDriftWave
 * WHAT IT DOES: Screen script opcode: lets the layer's lines sway while each also drifts by itself.
 * HOW: The work is done by a routine elsewhere; a special effect moves the lines.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
 */
u16 BattleGfxScreenDriftWave(u16 kept)
{
    return BattleGfxWaveOverLines(kept);
}

/*
 * @routine CD:185A BattleGfxScreenStretch
 * WHAT IT DOES: Screen script opcode: draws the layer out over the upper lines of the screen, further
 * at each call.
 * HOW: The work is done by a routine elsewhere, which counts the calls.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
 */
u16 BattleGfxScreenStretch(u16 kept)
{
    return BattleGfxSmearLines(kept);
}

/*
 * @routine CD:185F BattleGfxScreenSwirl
 * WHAT IT DOES: Screen script opcode: distorts the layer's lines in a swirl whose waves run with the
 * frames.
 * HOW: The work is done by a routine elsewhere.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
 */
u16 BattleGfxScreenSwirl(u16 kept)
{
    return BattleGfxWaveByFrame(kept);
}

/*
 * @routine CD:1874 BattleGfxScreenBandHeight
 * WHAT IT DOES: Screen script opcode: draws a window as a band of lines round the middle of the screen
 * and changes how high it is.
 * HOW: The work is done by a routine elsewhere; the operand is added to the height.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
 */
u16 BattleGfxScreenBandHeight(u16 kept)
{
    return BattleGfxScreenMiddleBand(kept);
}

/*
 * @routine CD:1879 BattleGfxScreenBandWidth
 * WHAT IT DOES: Screen script opcode: changes how far the band of lines leaves the sides free.
 * HOW: A routine elsewhere adds the operand to the number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenBandWidth(void)
{
    BattleGfxScreenNarrowBand();
}

/*
 * @routine CD:18C2 BattleGfxScreenHoldColorCycles
 * WHAT IT DOES: Screen script opcode: stops the cycling colours of the battle's background, or lets
 * them go on.
 * HOW: Any operand but 0 stops them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenHoldColorCycles(void)
{
    wr8(hold_colour_cycles, operand(0));
}

/*
 * @routine CD:18CF BattleGfxScreenSoundAtPoint
 * WHAT IT DOES: Screen script opcode: asks for a sound that comes from where the first point of the
 * action is.
 * HOW: The operand is the sound; the point's place across the screen is its place between the
 * speakers. It is played outside the frame's work.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenSoundAtPoint(u16 kept)
{
    wr8(effect_sound, operand(0));
    wr16(effect_sound_place, W(HI(kept), rd8(action_points)));
    inc8(effect_sound_wait);
}

/*
 * @routine CD:1907 BattleGfxScreenNoLineWait
 * WHAT IT DOES: Screen script opcode: turns off the wait for raster line 64 before the effect's work,
 * or turns it on again.
 * HOW: Any operand but 0 turns it off.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenNoLineWait(void)
{
    wr8(effect_no_line_wait, operand(0));
}

/*
 * @routine CD:190D BattleGfxScreenKeepSprites
 * WHAT IT DOES: Screen script opcode: turns off the hiding of all sprites at the start of a frame, or
 * turns it on again.
 * HOW: Any operand but 0 turns it off, so sprites stay as they were drawn last.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenKeepSprites(void)
{
    wr8(effect_keeps_sprites, operand(0));
}

/*
 * @routine CD:1913 BattleGfxScreenPinAtRandom
 * WHAT IT DOES: Screen script opcode: pins the layer to a place chosen at random within limits.
 * HOW: The work is done by a routine elsewhere, which reads three operands.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, and the carry, which goes into the random numbers.
 * Exit: 0.
 */
u16 BattleGfxScreenPinAtRandom(u16 kept, bool carry)
{
    return BattleGfxScreenJitter(kept, carry);
}

/*
 * @routine CD:1918 BattleGfxScreenHoldFighters
 * WHAT IT DOES: Screen script opcode: stops the fighters' animation and the drawing of them, or lets
 * them go on.
 * HOW: Any operand but 0 stops them. The frame's work copies the byte to where it is looked at, after
 * the scripts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenHoldFighters(void)
{
    wr8(effect_holds_sprites, operand(0));
}

/*
 * @routine CD:191E BattleGfxScreenTriangleOnTargetsFar
 * WHAT IT DOES: Screen script opcode: puts a triangle's corners on the first three points of the
 * action.
 * HOW: The same as another opcode, done by a routine elsewhere.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenTriangleOnTargetsFar(u16 kept)
{
    BattleGfxScreenKeepPoints(kept);
}

/*
 * @routine CD:1923 BattleGfxScreenSound
 * WHAT IT DOES: Screen script opcode: asks for a sound from the middle.
 * HOW: The operand is the sound. It is played outside the frame's work.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenSound(void)
{
    wr8(effect_sound, operand(0));
    wr16(effect_sound_place, 0x0080);
    inc8(effect_sound_wait);
}

/*
 * @routine CD:1932 BattleGfxScreenEchoWindow
 * WHAT IT DOES: Screen script opcode: gives the second window the shape the first one had a frame ago.
 * HOW: A routine elsewhere copies it from one of the two window tables to the other.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenEchoWindow(void)
{
    return BattleGfxEchoWindow();
}

/*
 * @routine CD:1AB2 BattleGfxScreenColorsFromVariable
 * WHAT IT DOES: Screen script opcode: loads the effect's colours, the set chosen by one of the shared
 * variables.
 * HOW: The variable is the number for both of the effect's palettes.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenColorsFromVariable(void)
{
    u8 colors = rd8(script_variables + 10);

    wr8(effect_colour_sets, colors);
    wr8(effect_colour_sets + 1, colors);
    return BattleGfxLoadEffectColours();
}

/*
 * @routine CD:1AE1 BattleGfxScreenEchoWindowOpposite
 * WHAT IT DOES: Screen script opcode: gives a window the shape another had a frame ago, turned to the
 * other side of the screen.
 * HOW: A routine elsewhere copies it between the two window tables with the edges mirrored.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenEchoWindowOpposite(void)
{
    return BattleGfxScreenMirrorWindow();
}

/*
 * @routine CD:1AE6 BattleGfxScreenSwingStep
 * WHAT IT DOES: Screen script opcode: takes the layer one step on in its bobbing up and down.
 * HOW: The work is done by a routine elsewhere; another opcode has got the numbers ready.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenSwingStep(void)
{
    return BattleGfxScreenSwayDown();
}

/*
 * @routine CD:1B78 BattleGfxScreenFightersOtherPalettes
 * WHAT IT DOES: Screen script opcode: gives all fighters the sprite palettes four places on, or gives
 * them back their own.
 * HOW: Turns one bit over in the sprite attributes of the 11 fighters, and in
 * those of the cursor. A count is kept of it. No operand.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenFightersOtherPalettes(void)
{
    inc8(other_palettes_count);
    for (u16 fighter = 0; fighter < FIGHTERS; fighter++) {
        wr8(battler_palettes + fighter, rd8(battler_palettes + fighter) ^ OTHER_PALETTES);
    }
    wr8(cursor_sprite_marks, rd8(cursor_sprite_marks) ^ OTHER_PALETTES);
    dec16(screen_script_pointer);
    return 0;
}

/*
 * @routine CD:1B9A BattleGfxScreenSwapSpritePalettes
 * WHAT IT DOES: Screen script opcode: lets the fighters' sprite palettes and the ones four places on
 * change places.
 * HOW: The work is done by a routine elsewhere.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenSwapSpritePalettes(void)
{
    return BattleGfxSwapSpritePalettes();
}

/*
 * @routine CD:1D93 BattleGfxScreenWaitLine
 * WHAT IT DOES: Screen script opcode: waits until the picture is drawn down to a line.
 * HOW: The operand is the line, so what follows changes only the part of the picture below it.
 * WAITS: for the raster line.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenWaitLine(void)
{
    BattleGfxWaitRasterLine(operand(0));
}

/*
 * @routine CD:1F3C BattleGfxScreenColors
 * WHAT IT DOES: Screen script opcode: loads the effect's colours.
 * HOW: The operand is the number for both of the effect's palettes.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenColors(void)
{
    u8 colors = operand(0);

    wr8(effect_colour_sets, colors);
    wr8(effect_colour_sets + 1, colors);
    return BattleGfxLoadEffectColours();
}

/*
 * @routine CD:20D3 BattleGfxScreenKeepWindow
 * WHAT IT DOES: Screen script opcode: copies a window's shape of the last frame to this frame's table,
 * so that it stays without being drawn again.
 * HOW: The operand is the window. A routine elsewhere copies all lines.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenKeepWindow(void)
{
    return BattleGfxRepeatWindow();
}

/*
 * @routine CD:2687 BattleGfxScreenLayout
 * WHAT IT DOES: Screen script opcode: asks for another layout of the screen, which decides what
 * registers change on which lines.
 * HOW: The operand is the layout; the frame's work changes it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLayout(void)
{
    wr8(screen_layout, operand(0));
    inc8(load_line_tables);
}

/* The word of the two lines' positions goes from one place of the script's record to another. */
static u16 copy_positions(u32 to, u32 from)
{
    wr16(to, rd16(from));
    return 0;
}

/*
 * @routine CD:2958 BattleGfxScreenSavePositions
 * WHAT IT DOES: Screen script opcode: remembers where the two turning lines of the script stand.
 * HOW: The operand is one of four places, and the index of the routine that copies to it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSavePositions(u16 kept)
{
    u16 record = rd16(screen_script_record);

    return BattleGfxSavePositions(W(HI(kept), operand(0) << 1), record);
}

/*
 * @routine CD:2969 BattleGfxSavePositions0
 * WHAT IT DOES: Remembers the two lines' positions in the first place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxSavePositions0(u16 record)
{
    return copy_positions(script_variables_kept + record, script_line_positions + record);
}

/*
 * @routine CD:2975 BattleGfxSavePositions1
 * WHAT IT DOES: Remembers the two lines' positions in the second place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxSavePositions1(u16 record)
{
    return copy_positions(script_variables_kept + 2 + record, script_line_positions + record);
}

/*
 * @routine CD:2981 BattleGfxSavePositions2
 * WHAT IT DOES: Remembers the two lines' positions in the third place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxSavePositions2(u16 record)
{
    return copy_positions(script_variables_kept + 4 + record, script_line_positions + record);
}

/*
 * @routine CD:298D BattleGfxSavePositions3
 * WHAT IT DOES: Remembers the two lines' positions in the fourth place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxSavePositions3(u16 record)
{
    return copy_positions(script_variables_kept + 6 + record, script_line_positions + record);
}

/*
 * @routine CD:2999 BattleGfxScreenLoadPositions
 * WHAT IT DOES: Screen script opcode: puts the two turning lines of the script back where they were
 * remembered.
 * HOW: The operand is one of four places, and the index of the routine that copies from it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenLoadPositions(u16 kept)
{
    u16 record = rd16(screen_script_record);

    return BattleGfxLoadPositions(W(HI(kept), operand(0) << 1), record);
}

/*
 * @routine CD:29AA BattleGfxLoadPositions0
 * WHAT IT DOES: Takes the two lines' positions from the first place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxLoadPositions0(u16 record)
{
    return copy_positions(script_line_positions + record, script_variables_kept + record);
}

/*
 * @routine CD:29B6 BattleGfxLoadPositions1
 * WHAT IT DOES: Takes the two lines' positions from the second place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxLoadPositions1(u16 record)
{
    return copy_positions(script_line_positions + record, script_variables_kept + 2 + record);
}

/*
 * @routine CD:29C2 BattleGfxLoadPositions2
 * WHAT IT DOES: Takes the two lines' positions from the third place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxLoadPositions2(u16 record)
{
    return copy_positions(script_line_positions + record, script_variables_kept + 4 + record);
}

/*
 * @routine CD:29CE BattleGfxLoadPositions3
 * WHAT IT DOES: Takes the two lines' positions from the fourth place.
 * HOW: One word.
 * WAITS: no.
 * Entry: the script's record. Exit: 0.
 */
u16 BattleGfxLoadPositions3(u16 record)
{
    return copy_positions(script_line_positions + record, script_variables_kept + 6 + record);
}

/*
 * @routine CD:29DA BattleGfxScreenClearWindow
 * WHAT IT DOES: Screen script opcode: clears a window of this frame's table in one of four ways.
 * HOW: The operand is the way, handed on as an index.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the accumulator, of which only the high byte
 * counts.
 */
u16 BattleGfxScreenClearWindow(u16 kept)
{
    return BattleGfxFillWindows(W(HI(kept), operand(0) << 1));
}

/*
 * @routine CD:29E3 BattleGfxScreenColorChange
 * WHAT IT DOES: Screen script opcode: starts a change of a run of colours, such as a fade, that goes
 * on by itself.
 * HOW: Fills one of the last eight of the game's records for colour changes. Operands: the kind and
 * the step in one byte, the first colour, how many colours, the colour to go to as two bytes, a byte
 * with the strength in the upper 5 bits and the record in the lower 3, and one with the time to the
 * first step above and the time between steps below. A table turns the record's number into its
 * place; they count from the last one down.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenColorChange(u16 kept)
{
    u8 which = operand(5);
    u16 record;

    wr8(screen_scratch + 2, which);
    record = W(HI(kept), rd8(colour_change_offsets + W(HI(kept), which & 0x07)));
    wr8(screen_scratch, operand(0));
    wr8(colour_change_kind + record, rd8(screen_scratch) & 0xF0);
    wr8(colour_change_step + record, rd8(screen_scratch) & 0x0F);
    wr8(colour_change_first + record, operand(1));
    wr8(colour_change_count + record, operand(2));
    wr8(colour_change_goal_low + record, operand(3));
    wr8(colour_change_goal_high + record, operand(4));
    wr8(colour_change_strength + record, operand(5) & 0xF8);
    wr8(colour_change_period + record, operand(6) & 0x0F);
    wr8(colour_change_countdown + record, operand(6) >> 4);
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + 6));
    return 0;
}
