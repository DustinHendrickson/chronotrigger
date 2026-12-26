/* The end of a defeated enemy: its picture dissolves, a few points of each tile at a time. */
#include "ct.h"

enum { SOUND_DISSOLVE = 0x95 };

/* The plain dissolve, with its sound at the battler's place on the screen. */
static u16 dissolve_with_sound(u8 high)
{
    u16 battler, place;

    battler = W(high, rd8(dissolving_battler));
    place = W(high, rd8(fighter_x + battler));
    BattleGfxPlaySound(SOUND_DISSOLVE, LO(place));
    return BattleGfxDissolve(place);
}

/*
 * @routine CD:0043 BattleGfxDissolveBattler
 * WHAT IT DOES: Makes a defeated battler vanish. An ordinary one dissolves with a sound; one that is marked
 * for it first dissolves and then a screen effect follows; others vanish in a screen effect alone.
 * HOW: It first lets the frames pass until the running screen effect has given back its tiles. In a battle
 * with a special enemy a marked battler gets the dissolve and effect $40, unless bit 4 of a battle setting
 * says to dissolve only. Otherwise bit 0 of the battler's own mark picks effect $38 instead of the plain
 * dissolve.
 * WAITS: for the running effect's tiles, then for the dissolve or the effect.
 * Entry: a the battler; its high byte goes into the table indexes. Exit: A's high byte.
 */
u16 BattleGfxDissolveBattler(u16 a)
{
    enum { EFFECT_VANISH = 0x38, EFFECT_BOSS_END = 0x40 };
    struct r_a16_c r = { a, false };
    u16 battler, place;
    u8 high, kind;

    wr8(dissolving_battler, LO(a));
    do {
        r = BattleGfxWaitFrameWithMenus(r.a, r.c);
        r = BattleGfxScreenWork(r.a, r.c);
    } while (rd8(layers_to_restore) != 0);
    high = HI(r.a);

    kind = rd8(special_enemy_kind);
    if (kind != 0 && kind != 2) {
        if (rd8(battle_scene_marks) & 0x10) {
            return dissolve_with_sound(high);
        }
        battler = W(high, rd8(dissolving_battler));
        if (rd8(special_enemy_parts + battler) != 0) {
            place = W(high, rd8(fighter_x + battler));
            place = BattleGfxDissolve(place);
            place = BattleGfxPlayScreenEffect(W(HI(place), EFFECT_BOSS_END));
            wr8(story_layers_left, rd8(screen_layers) & 0xFE);
            return place;
        }
    }
    battler = W(high, rd8(dissolving_battler));
    if (rd8(battler_vanish_marks_base + battler) & 0x01) {
        return BattleGfxPlayScreenEffect(W(high, EFFECT_VANISH));
    }
    return dissolve_with_sound(high);
}

/*
 * @routine CD:00A0 BattleGfxDissolve
 * WHAT IT DOES: Dissolves a battler's picture in 32 steps and sends it to video RAM after each.
 * HOW: In an ordinary battle a colour change is started for the field's colour routine as well. It waits 10
 * frames. Each step clears two of the 64 points of every tile twice, then sends the picture; its size, its
 * place in work RAM and in video RAM come from tables by size class and battler.
 * WAITS: 10 frames, then as long as each transfer takes.
 * Entry: the battler is noted; a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxDissolve(u16 a)
{
    enum { STEPS = 0x20, FIRST_WAIT = 10 };
    struct r_a16_c r;
    u16 h, x, y, from;
    int i;

    wr8(dissolve_pattern, 7);
    if (rd8(special_enemy_kind) == 0) {
        for (i = 9; i != 0; i--) {
            wr8(ordered_fade + (u32)i, rd8(dissolve_colour_change + (u32)i));
        }
        set8(colour_order, 0x80);
    }
    r = BattleGfxWaitFrames(W(HI(a), FIRST_WAIT), false);
    wr8(dissolve_step, 0);
    wr8(dissolve_point, 0);
    do {
        h = BattleGfxDissolveStep(r.a);
        h = BattleGfxDissolveStep(h);
        x = W(HI(h), rd8(dissolving_battler));
        x = W(HI(h), rd8(battler_sizes + x));
        wr16(shake_setting, rd16(dissolve_picture_sizes + (u16)(x << 1)));
        x = (u16)((rd16(dissolving_battler) & 0x00FF) << 1);
        y = rd16(dissolve_picture_vram + x);
        from = rd16(dissolve_picture_places + x);
        r = BattleGfxSendInParts(BANK(gfx_scratch_00), from, y);
        r = BattleGfxScreenWork(r.a, r.c);
    } while (inc8(dissolve_step), rd8(dissolve_step) != STEPS);
    return r.a;
}

/*
 * @routine CD:010A BattleGfxDissolveStep
 * WHAT IT DOES: Clears one more point in every tile of the battler's picture.
 * HOW: The point's number goes on by a number from a table of eight, so the points vanish scattered. Its low
 * three bits are the column, which gives the mask, the next three the row. A picture can lie in two pieces;
 * the piece table goes by size class, and the first big enemy has an entry of its own.
 * WAITS: no.
 * Entry: a, of which only the high byte counts. Exit: A's high byte 0.
 */
u16 BattleGfxDissolveStep(u16 a)
{
    enum { TWO_HIGH = 2, FIRST_BIG_ENEMY = 6, FIRST_BIG_SIZE = 5 };
    u8 high = HI(a);
    u16 battler, step, point;
    u8 size, number;

    battler = W(high, rd8(dissolving_battler));
    wr16(tile_unpack_pointer_bank, battler);
    size = rd8(battler_sizes + battler);
    if (size == TWO_HIGH && battler == FIRST_BIG_ENEMY) {
        size = FIRST_BIG_SIZE;
    }
    wr16(shake_setting, W(high, size));
    step = W(high, rd8(dissolve_pattern) & 7);
    number = rd8(dissolve_point);
    number = (u8)(number + rd8(dissolve_steps + step));
    wr8(dissolve_point, number);
    point = W(high, number);
    wr16(first_tile_set, rd16(dissolve_masks + (u32)((point & 7) << 1)));
    wr16(tile_palette_bit, (point & 0x38) >> 2);
    BattleGfxClearPointInTiles(0);
    return BattleGfxClearPointInTiles(4);
}

/*
 * @routine CD:0154 BattleGfxClearPointInTiles
 * WHAT IT DOES: Clears one point in all tiles of one piece of a battler's picture.
 * HOW: The piece's offset and number of tiles come from a table by size class. In each tile of 32 bytes the
 * two words of the point's row are masked.
 * WAITS: no.
 * Entry: x the piece's offset in its table entry: 0 or 4. Exit: 0.
 */
u16 BattleGfxClearPointInTiles(u16 x)
{
    enum { TILE = 0x20 };
    u16 entry, tile, v;

    wr16(screen_scratch_offset, x);
    entry = (u8)(rd8(shake_setting) << 3);
    entry = (u16)(entry + rd16(screen_scratch_offset));
    wr16(screen_scratch_offset, rd16(dissolve_picture_pieces + entry));
    wr16(tile_unpack_pointer, rd16(dissolve_picture_pieces + 2 + entry));
    v = (u16)(rd16(tile_unpack_pointer_bank) << 1);
    tile = rd16(dissolve_picture_places + v);
    tile = (u16)(tile + rd16(screen_scratch_offset));
    tile = (u16)(tile + rd16(tile_palette_bit));
    do {
        v = rd16(gfx_scratch_00 + tile);
        wr16(gfx_scratch_00 + tile, v & rd16(first_tile_set));
        v = rd16(window_last_line + tile);
        wr16(window_last_line + tile, v & rd16(first_tile_set));
        tile = (u16)(tile + TILE);
    } while (dec16(tile_unpack_pointer) != 0);
    return 0;
}
