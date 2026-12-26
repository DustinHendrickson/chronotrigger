/*
 * What the battle's screen needs besides the pictures: the tables that change the picture unit's registers
 * from line to line, the waves of the last battle's scene, and the sprites that are not used.
 */
#include "ct.h"

/*
 * @routine CE:E18E BattleGfxSceneWaves
 * WHAT IT DOES: Gives the second background of the last battle's scene its waves for this frame, or none.
 * HOW: The waves are offsets of up to 2 dots, across and down, for 32 lines. A table in the ROM holds them
 * twice, so that a counter can choose where to start; the start moves by one line every fourth frame. While a
 * mark says that the scene stands still, all offsets are 0 and the counter rests.
 * WAITS: no.
 * Entry: a, of which only the high byte goes into the index. Exit: 0.
 */
u16 BattleGfxSceneWaves(u16 a)
{
    enum { WAVES = 0xE08E, WAVES_SIZE = 0x80, LINE_STEP = 4 };
    u16 at;
    u8 step;

    if (rd8(scene_waves_off) != 0) {
        for (at = 0; at != WAVES_SIZE; at += 2) {
            wr16(scene_waves + at, 0);
        }
        return 0;
    }
    step = rd8(scene_wave_step);
    inc8(scene_wave_step);
    at = (u16)(W(HI(a), (step >> 2) & 0x1F) * LINE_STEP + WAVES);
    move_up(scene_waves, AT(0xCE, at), WAVES_SIZE);
    return 0;
}

/*
 * @routine CE:EE6E BattleGfxLoadLineTables
 * WHAT IT DOES: Loads the nine line tables of a layout of the battle's screen: map places, positions of three
 * backgrounds, layers, colour mixing, picture mode, and the window edges of two frames.
 * HOW: The layout's number picks a record of nine places in this bank, and from each 30 bytes go to work RAM.
 * In the last battle the second background takes another table, a tenth word of the record, which adds the
 * scene's waves.
 * WAITS: no.
 * Entry: a, the layout's number; the high byte goes into the index. Exit: 0; the low byte of the place behind
 * the last table.
 */
struct r_a16_y8 BattleGfxLoadLineTables(u16 a)
{
    enum { TABLES = 9, TABLE_SPACE = 45, LOADED = 30, SECOND_BACKGROUND = 2 };
    struct r_a16_y8 r;
    u16 from[TABLES];
    u16 record = rd16(layout_record_places + W(HI(a), LO(a) << 1));
    u16 i;

    for (i = TABLES; i-- != 0;) {
        if (i == SECOND_BACKGROUND && (rd16(battle_scene_marks) & 0x0001)) {
            from[i] = rd16(layout_scene_table + record);
        } else {
            from[i] = rd16(layout_records + i * 2 + record);
        }
    }
    for (i = 0; i < TABLES; i++) {
        move_up(line_table_maps + i * TABLE_SPACE, AT(0xCE, from[i]), LOADED);
    }
    r.a = 0;
    r.y = LO(PTR(line_table_windows_b) + LOADED);
    return r;
}

/*
 * @routine CE:F066 BattleGfxClearSprites
 * WHAT IT DOES: Takes all sprites but the first four off the screen, before the frame's sprites are put in
 * the list.
 * HOW: Their line becomes 240, below the picture, in 31 blocks of four sprites side by side. The bits for
 * size and the ninth bit across become "large, not beyond the border" for the same 124 sprites.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearSprites(void)
{
    enum { BLOCKS = 31, BLOCK_SIZE = 16, SPRITE = 4, BELOW_PICTURE = 0xF0, ALL_LARGE = 0xAAAA };
    u16 at, block;

    for (at = BLOCK_SIZE; at != 0; at -= SPRITE) {
        for (block = 0; block < BLOCKS; block++) {
            wr8(sprite_table + 13 + block * BLOCK_SIZE + at, BELOW_PICTURE);
        }
    }
    for (at = 0x1E; at != 0; at -= 2) {
        wr16(sprite_high_table + at, ALL_LARGE);
    }
    wr16(sprite_high_table + 1, ALL_LARGE);
    return 0;
}
