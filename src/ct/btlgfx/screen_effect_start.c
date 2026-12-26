/* Screen effects: loading one, starting its scripts, waiting for it, and giving its tiles back when it is
   over. */
#include "ct.h"

enum {
    SCRIPT_SLOT = 0x10,
    SCRIPT_SLOTS = 2,
    DARKENED_SCENE = 0x01       /* of the battle's marks */
};

/*
 * @routine CD:0453 BattleGfxRestoreLayers
 * WHAT IT DOES: Brings the battle's own picture back after a screen effect that used the background's tiles.
 * HOW: Sends the kept tiles back to video RAM. Unless the battle goes over to something special, the colours
 * that were darkened for the effect come back with a fade, the screen's registers get the battle's values,
 * and 15 frames pass. Then the effect's number is cleared and the kept colours return.
 * WAITS: for the transfer, the fade and a frame.
 * Entry: a, of which only the high byte counts. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxRestoreLayers(u16 a)
{
    struct r_a16_c r;
    u8 layers;

    wr16(shake_setting, 0x0F80);
    r = BattleGfxSendInParts(W(HI(a), BANK(kept_background_tiles)), PTR(kept_background_tiles), 0x5000);
    wr8(background_tiles_used, 0);
    wr8(scroll_builder, 0);
    if (!(rd8(special_enemy_kind) & 0x80) && rd8(keep_effect_screen) == 0) {
        r = BattleGfxEffectUsesLayers(r.a);
        if (r.c) {
            if (rd8(battle_scene_marks) & DARKENED_SCENE) {
                r.a = BattleGfxFadeSceneBack();
            } else {
                layers = rd8(field_screen_layers);
                layers |= rd8(field_screen_layers + 1);
                if (layers & 0x04) {
                    r.a = BattleGfxFadeSceneBack();
                }
            }
        }
        r = BattleGfxWaitFrameWithMenus(r.a, r.c);
        BattleGfxSetLayerDefaults();
        BattleGfxWaitFrames(W(HI(r.a), 15), r.c);
    }
    wr16(effect_number, 0);
    wr8(layers_to_restore, 0);
    r = BattleGfxRestoreEffectColours();
    return BattleGfxWaitFrameWithMenus(r.a, r.c);
}

/*
 * @routine CD:04A6 BattleGfxHoldForFullScreen
 * WHAT IT DOES: Holds the battle while a full screen effect has the machine to itself.
 * HOW: Calls the routine that waits for it.
 * WAITS: until such an effect is over.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxHoldForFullScreen(void)
{
    BattleGfxHoldWhilePaused();
}

/*
 * @routine CD:04AA BattleGfxScreenWork
 * WHAT IT DOES: The screen's work of each frame that need not be done in the vertical blank: orders a sound,
 * brings the battle's picture back after an effect, loads tiles an effect has asked for, and prints
 * explanations.
 * HOW: Each part has its mark. While a transfer in several parts is under way only the text goes on.
 * WAITS: while a full screen effect runs; also for the transfers it starts.
 * Entry: a, of which only the high byte counts, and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxScreenWork(u16 a, bool c)
{
    struct r_a16_c r = { a, c };

    if (rd8(battle_paused) == 0) {
        BattleGfxPlayAskedSound();
    }
    BattleGfxHoldWhilePaused();
    if (rd8(transfer_busy) == 0) {
        if (rd8(layers_to_restore) != 0 && rd8(action_playing) == 0) {
            r = BattleGfxRestoreLayers(r.a);
        }
        if (rd8(extra_tiles_wanted) != 0 && rd8(extra_tiles_loading) == 0) {
            r = BattleGfxLoadScene(W(HI(r.a), rd8(extra_tiles_number)));
            wr8(extra_tiles_wanted, 0);
        }
    }
    return BattleGfxPrintHelpLetter(r.a, r.c);
}

/*
 * @routine CD:0D28 BattleGfxStartScreenEffect
 * WHAT IT DOES: Loads a screen effect and starts it, without waiting for its end.
 * HOW: Loads its tiles, tile maps and colours, then starts its scripts.
 * WAITS: for the loading's transfers.
 * Entry: a the effect. Exit: A's high byte.
 */
u16 BattleGfxStartScreenEffect(u16 a)
{
    wr8(effect_running, 0);
    BattleGfxLoadScreenEffect(a);
    return BattleGfxStartEffectScripts();
}

/*
 * @routine CD:0D33 BattleGfxStartEffectScripts
 * WHAT IT DOES: Starts the one or two scripts of the loaded screen effect.
 * HOW: Clears both script slots and what belongs to them, then starts each script whose number is not $FF.
 * WAITS: no.
 * Entry: the effect's record is loaded. Exit: A's high byte.
 */
u16 BattleGfxStartEffectScripts(void)
{
    enum { NO_SCRIPT = 0xFF };
    u16 slot, i, h = 0;
    u8 script;

    for (i = 0; i != 0x20; i += 2) {
        wr16(script_running + i, 0);
        wr16(script_swing_way + i, 0);
        wr16(script_loop_start + i, 0);
    }
    i = 0;
    slot = 0;
    do {
        script = rd8(effect_script_numbers + i);
        if (script != NO_SCRIPT) {
            h = BattleGfxStartScreenScript(W(HI(h), script), slot);
        }
        i++;
        slot = W(HI(h), slot + SCRIPT_SLOT);
    } while (slot != SCRIPT_SLOTS * SCRIPT_SLOT);
    return h;
}

/*
 * @routine CD:0DFA BattleGfxWaitEffectEnd
 * WHAT IT DOES: Waits until the running screen effect is over.
 * HOW: Lets frames pass while the effect's mark is set.
 * WAITS: for the effect's script to clear its mark.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxWaitEffectEnd(u16 a)
{
    struct r_a16_c r = { a, false };

    while (rd8(effect_running) != 0) {
        r = BattleGfxWaitFrameWithMenus(r.a, r.c);
    }
    return r.a;
}

/*
 * @routine CD:0E05 BattleGfxPlayScreenEffect
 * WHAT IT DOES: Plays a screen effect from beginning to end.
 * HOW: Waits for one that still runs, loads and starts the new one, and does the screen's work until its
 * script clears the mark.
 * WAITS: for the effect.
 * Entry: a the effect. Exit: A's high byte.
 */
u16 BattleGfxPlayScreenEffect(u16 a)
{
    struct r_a16_c r = { 0, false };
    u16 h;

    h = BattleGfxWaitEffectEnd(a);
    BattleGfxLoadScreenEffect(W(HI(h), LO(a)));
    r.a = BattleGfxStartEffectScripts();
    inc8(effect_running);
    while (rd8(effect_running) != 0) {
        r = BattleGfxWaitFrameWithMenus(r.a, r.c);
        r = BattleGfxScreenWork(r.a, r.c);
    }
    return r.a;
}

/*
 * @routine CD:0E23 BattleGfxRestoreEffectColours
 * WHAT IT DOES: Puts back the eight colours that a screen effect borrows.
 * HOW: Copies 16 bytes into the colours as they should be and as they are shown.
 * WAITS: no.
 * Entry: nothing. Exit: a the last byte, high byte 0; c set.
 */
struct r_a16_c BattleGfxRestoreEffectColours(void)
{
    u16 i;
    u8 v = 0;

    for (i = 0; i != 0x10; i++) {
        v = rd8(kept_effect_colours + i);
        wr8(effect_colours + i, v);
        wr8(effect_colours_shown + i, v);
    }
    return (struct r_a16_c){ v, true };
}

/*
 * @routine CD:0E35 BattleGfxFindSceneFade
 * WHAT IT DOES: Finds which fade of the scenery's colours a screen effect needs.
 * HOW: Bit 6 of the battle's colour mixing picks a kind of its own, for which no fade is made; a scratch
 * place says so. Otherwise the table entry begins at 0, or 32 further on in a battle with the darkened scene.
 * WAITS: no.
 * Entry: nothing. Exit: a 0, x the offset in the fade tables, y 0.
 */
struct r_a16_x16_y16 BattleGfxFindSceneFade(void)
{
    struct r_a16_c r = BattleGfxRestoreEffectColours();
    u8 mixing, offset;
    u16 kind;

    wr8(screen_scratch_offset, 0);
    mixing = rd8(field_colour_math + 1) & 0x40;
    if (mixing != 0) {
        mixing = 1;
        wr8(screen_scratch_offset, mixing);
    }
    kind = W(HI(r.a), mixing);
    wr8(shake_setting, rd8(scene_fade_kinds + kind));
    offset = (u8)(mixing << 4);
    if (rd8(battle_scene_marks) & DARKENED_SCENE) {
        offset = (u8)(offset + 0x20);
    }
    return (struct r_a16_x16_y16){ 0, W(HI(r.a), offset), 0 };
}

/* Hands a fade of 8 bytes to the field's colour routine. */
static u16 start_fade(u32 fades)
{
    struct r_a16_x16_y16 at = BattleGfxFindSceneFade();
    u16 i;

    if (rd8(screen_scratch_offset) != 0) {
        return at.a;
    }
    for (i = at.y; i != 8; i++) {
        wr8(ordered_fade + 2 + i, rd8(fades + at.x));
        at.x++;
    }
    BattleGfxOrderFade();
    return at.a;
}

/*
 * @routine CD:0E61 BattleGfxFadeSceneBack
 * WHAT IT DOES: Starts the fade that brings the scenery's colours back after a screen effect.
 * HOW: Copies the second fade of the pair and orders it; nothing happens where the colours mix in their own
 * way.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte 0.
 */
u16 BattleGfxFadeSceneBack(void)
{
    return start_fade(scene_fades_back);
}

/*
 * @routine CD:0E79 BattleGfxFadeSceneOut
 * WHAT IT DOES: Starts the fade that darkens the scenery for a screen effect.
 * HOW: Copies the first fade of the pair and orders it; nothing happens where the colours mix in their own
 * way.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte 0.
 */
u16 BattleGfxFadeSceneOut(void)
{
    return start_fade(scene_fades_out);
}

/*
 * @routine CD:0E8F BattleGfxOrderFade
 * WHAT IT DOES: Orders the prepared fade: the frame routine hands it to the field's colour routine.
 * HOW: Writes the fade's kind and sets bit 7 of the order.
 * WAITS: no.
 * Entry: the kind in a scratch place. Exit: nothing.
 */
void BattleGfxOrderFade(void)
{
    wr8(ordered_fade + 1, rd8(shake_setting));
    set8(colour_order, 0x80);
}

/*
 * @routine CD:0E9D BattleGfxEffectUsesLayers
 * WHAT IT DOES: Tells whether a screen effect draws on the backgrounds; six of them do not.
 * HOW: Compares the effect's number with $86 and $7B to $7F.
 * WAITS: no.
 * Entry: a, of which only the high byte counts. Exit: c set if it does, a the number then, else 0.
 */
struct r_a16_c BattleGfxEffectUsesLayers(u16 a)
{
    u8 effect = rd8(effect_number);

    if (effect == 0x86 || (effect >= 0x7B && effect <= 0x7F)) {
        return (struct r_a16_c){ 0, false };
    }
    return (struct r_a16_c){ W(HI(a), effect), true };
}

/* One of the effects comes in three forms, by where a special target is among the targets. */
static u16 choose_form(u16 effect)
{
    enum { THREE_FORMS = 0x88, SPECIAL_TARGET = 7 };

    if (effect != THREE_FORMS) {
        return effect;
    }
    if (rd8(action_targets) == SPECIAL_TARGET) {
        return THREE_FORMS;
    }
    if (rd8(first_two_targets) == SPECIAL_TARGET) {
        return THREE_FORMS + 1;
    }
    return THREE_FORMS + 2;
}

/* Darkens the scenery and takes the backgrounds off the screen before their tiles are written over. */
static void clear_the_stage(struct r_a16_c r)
{
    u8 layers;

    if (rd8(battle_scene_marks) & DARKENED_SCENE) {
        r.a = BattleGfxFadeSceneOut();
        r = BattleGfxWaitFrames(W(HI(r.a), 31), r.c);
        clear8(screen_layers, 0x02);
    } else {
        layers = rd8(field_screen_layers);
        layers |= rd8(field_screen_layers + 1);
        if (layers & 0x04) {
            r.a = BattleGfxFadeSceneOut();
            r = BattleGfxWaitFrames(W(HI(r.a), 15), r.c);
        }
        wr8(screen_layers, 0x13);
    }
    wr16(window_layers, 0);
    r = BattleGfxWaitFrameWithMenus(r.a, r.c);
    wr16(fixed_colour_now, 0);
    wr16(colour_math, 0);
    BattleGfxWaitFrameWithMenus(r.a, r.c);
}

/*
 * @routine CD:0EBD BattleGfxLoadScreenEffect
 * WHAT IT DOES: Loads a screen effect: its record, tiles, tile maps and colours.
 * HOW: The scripts' and colours' numbers come from a table of 4 bytes an effect, the rest from its record.
 * Effects that do not use the backgrounds stop there. For the others the scenery is darkened, four sets of 32
 * tiles are built and sent to video RAM one after the other, the three stretches of tile map room are filled
 * with empty tiles, and the effect's tile maps and colours are unpacked. Two tiles of the fourth set are made
 * empty.
 * WAITS: for the fade and the transfers.
 * Entry: x the effect. Exit: nothing.
 */
void BattleGfxLoadScreenEffect(u16 x)
{
    enum { TILE_SETS = 4, SET_WITH_BLANK = 3 };
    u16 effect, h, i, at, set, first_set;
    struct r_a16_c r;

    effect = choose_form(x);
    wr16(effect_number, effect);
    wr8(spiral_count, 0);
    wr8(effect_colour_count, 0);
    wr16(battle_bg1_waves, 0);
    wr16(battle_bg2_waves, 0);
    wr16(battle_bg3_waves, 0);
    wr16(window_fill_count, 0);
    wr16(window_wave_count, 0);
    r = BattleGfxEffectUsesLayers(0);
    if (r.c) {
        clear_the_stage(r);
    }

    wr16(effect_number, effect);
    at = (u16)(effect << 2);
    for (i = 0; i != 4; i += 2) {
        wr16(effect_script_numbers + i, rd16(effect_table + at + i));
    }
    wr16(sent_map_place, 0xFFFF);
    wr16(sent_map_source + 1, 0xFFFF);
    BattleGfxLoadEffectRecord(effect);
    wr16(effect_map_base_kept, rd16(effect_map_base));
    wr8(shake_setting, rd8(effect_tile_set));
    wr8(shake_setting + 1, (rd8(effect_map_count) >> 6) & 1);
    wr8(colour_band_dimming, 0x1F);
    r = BattleGfxEffectUsesLayers(0x001F);
    if (!r.c) {
        return;
    }

    wr8(line_bg3_map, 0x7C);
    wr8(screen_mode, 0x49);
    wr16(window_layers, 0x1717);
    wr8(tile_set_count, 0);
    first_set = rd16(shake_setting);
    set = first_set;
    do {
        h = BattleGfxBuildTileSet(set);
        at = W(HI(h), rd8(tile_set_count) << 1);
        if (at == SET_WITH_BLANK * 2) {
            for (i = 0; i != 0x20; i += 2) {
                wr16(effect_first_tiles + 224 + i, 0);
                wr16(effect_first_tiles + 480 + i, 0);
            }
        }
        at = rd16(effect_tile_places + at);
        wr16(shake_setting, 0x0400);
        BattleGfxSendInParts(BANK(effect_tile_buffer), PTR(effect_tile_buffer), at);
        inc8(background_tiles_used);
        set += 2;
        inc8(tile_set_count);
    } while (rd8(tile_set_count) != TILE_SETS);
    h = BattleGfxClearEffectMaps();
    wr16(shake_setting, 0x0800);
    BattleGfxSendInParts(W(HI(h), BANK(effect_maps)), PTR(effect_maps), 0x7C00);
    BattleGfxUnpackEffectMaps(first_set);
    BattleGfxLoadEffectColours();
}
