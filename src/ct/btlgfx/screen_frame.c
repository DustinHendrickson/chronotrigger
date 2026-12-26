/* The battle's frame routine: what is done in each vertical blank for the screen, and the line tables'
   set-up. */
#include "ct.h"

/*
 * @routine CD:0340 BattleGfxRepeatButtons
 * WHAT IT DOES: Makes held buttons repeat, and collects the presses for the battle menu.
 * HOW: A button counts when it is newly held. When any button stays held a countdown runs, 15 frames at
 * first, and from its end on all held buttons count again every frame. After a frame in which the button of
 * bit 7 counted the countdown is 24. The presses are added to those not yet dealt with.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRepeatButtons(void)
{
    enum { FIRST_PAUSE = 0x0F, NEXT_PAUSE = 1, LONG_PAUSE = 0x18 };
    u16 held, before, presses;

    wr16(presses_now, rd16(buttons_held_now));
    held = rd16(battle_buttons);
    wr16(buttons_held_now, held);
    if ((held | rd16(presses_now)) == 0) {
        wr16(presses_now, 0);
        wr16(repeat_countdown, FIRST_PAUSE);
    } else {
        before = rd16(presses_now);
        if ((before & rd16(buttons_held_now)) != 0 && dec16(repeat_countdown) == 0) {
            wr16(repeat_countdown, NEXT_PAUSE);
            wr16(presses_now, rd16(buttons_held_now));
        } else {
            before = rd16(presses_now);
            wr16(presses_now, (u16)~before & rd16(buttons_held_now));
        }
    }
    presses = rd16(presses_now);
    presses |= rd16(battle_presses);
    wr16(battle_presses, presses);
    if (rd8(presses_now) & 0x80) {
        wr8(repeat_countdown, LONG_PAUSE);
    }
}

/*
 * @routine CD:0607 BattleGfxSendEffectMap
 * WHAT IT DOES: Sends a screen effect's next tile map to video RAM, and half of the message band.
 * HOW: The map goes to one of four places, by a number; the same map to the same place is not sent twice. The
 * band has two halves of 512 bytes, one a frame. If no message is shown the half is filled with a single 0
 * instead.
 * WAITS: no. It writes video RAM, so it belongs in the vertical blank.
 * Entry: a, of which only the high byte goes into the table's index, and y. Exit: y as the last transfer
 * leaves it.
 */
u8 BattleGfxSendEffectMap(u16 a, u8 y)
{
    enum { BAND_SHOWN = 0x10, HALF = 0x0200, UPPER_HALF = 0x5800, LOWER_HALF = 0x5980 };
    u16 map;
    u8 place;
    bool send;

    if (rd8(effect_map_ready) != 0) {
        wr8(effect_map_ready, 0);
        place = (u8)(rd8(effect_map_place) << 1);
        wr8(effect_map_place, 0);
        wr16(screen_scratch, rd16(effect_map_places + W(HI(a), place)));
        if (place != rd8(sent_map_place)) {
            wr8(sent_map_place, place);
            wr16(sent_map_source, rd16(effect_map_source));
            send = true;
        } else {
            map = rd16(effect_map_source);
            send = map != rd16(sent_map_source);
            if (send) {
                wr16(sent_map_source, map);
            }
        }
        if (send) {
            map = rd16(effect_map_source);
            y = BattleGfxSendMapHalf(BANK(effect_maps), map);
            inc8(effect_maps_sent);
        }
    }

    wr16(screen_scratch, HALF);
    inc8(message_half);
    if (rd8(message_band_open) != BAND_SHOWN) {
        if (rd8(message_half) & 1) {
            wr16(VMADDL, UPPER_HALF);
        } else {
            wr16(VMADDL, LOWER_HALF);
        }
        wr8(DMAP7, 0x09);
        wr8(BBAD7, 0x18);
        wr16(A1T7L, PTR(empty_word));
        wr8(A1B7, BANK(empty_word));
        wr16(DAS7L, HALF);
        wr8(MDMAEN, 0x80);
        return y;
    }
    if (rd8(message_half) & 1) {
        BattleGfxSendToVideoMemory(BANK(message_tiles_upper), PTR(message_tiles_upper), UPPER_HALF);
        return LO(UPPER_HALF);
    }
    BattleGfxSendToVideoMemory(BANK(message_tiles_upper), PTR(message_tiles_lower), LOWER_HALF);
    return LO(LOWER_HALF);
}

/* The battle picture's choice of the two layouts goes over to the other one. */
static void other_layout(void)
{
    u8 v = (rd8(window_layout) + 1) & 1;

    wr8(window_layout, v);
    wr8(window_layout_wanted, v);
}

/* The player can put the battle windows elsewhere with a button; what the menu says goes first. */
static void choose_layout(void)
{
    u8 wanted;

    if (rd8(battle_frame_count) & 1) {
        return;
    }
    if (rd8(window_move) != 0) {
        return;
    }
    wanted = rd8(window_layout_wanted);
    if (wanted != rd8(window_layout)) {
        other_layout();
    }
    if ((rd8(kept_battle_setup_flags) & 0x20) || !(rd8(battle_buttons) & 0x01)) {
        wr8(layout_button_held, 0);
        return;
    }
    if (rd8(layout_button_held) == 0) {
        other_layout();
        wr8(layout_button_held, 1);
    }
}

/*
 * @routine CD:088D BattleGfxScreenFrame
 * WHAT IT DOES: The battle's work in each vertical blank: colours, tiles, sprites and tile maps go to the
 * picture unit, the windows move, the line tables start, and then the battle's picture is prepared for the
 * next frame: scroll tables, shaking, sprites, and the scripts of the screen effect.
 * HOW: When only a large transfer is wanted the sprites and tile maps wait. While a full screen effect has
 * the machine, only half the brightness is set (a byte in the ROM says so) and only sound and buttons are
 * looked after. A mark can make it wait for line 64 of the picture. The battle with the darkened scene has
 * its own wave table and colour cycles.
 * WAITS: for a line of the picture, if asked to.
 * Entry: a and y, of which nothing counts but y for a transfer that does not take place. Exit: nothing.
 */
void BattleGfxScreenFrame(u16 a, u8 y)
{
    enum { DARKENED_SCENE = 0x01, SPLIT_LINE = 0x40 };
    struct r_a16_y8 r;
    u16 h;
    u8 v;

    if (rd8(long_transfer) != 0) {
        BattleGfxSendColours(0x00);
        y = BattleGfxSendAskedPart(y);
    } else {
        if (rd8(window_move) == 0) {
            y = BattleGfxSendEffectMap(a, y);
        }
        y = BattleGfxSendAskedPart(y);
        if (rd8(battle_paused) == 0) {
            BattleGfxFrameTransferEntry();
        }
    }
    wr8(W12SEL, rd8(window_choice_bg12));
    wr8(W34SEL, rd8(window_choice_bg34));
    wr8(WOBJSEL, rd8(window_choice_sprites));
    wr8(WBGLOG, rd8(window_logic_layers));
    wr8(WOBJLOG, rd8(window_logic_sprites));
    wr8(fixed_colour_now, rd8(fixed_colour_wanted));
    wr16(whole_window_edges_one, rd16(window_edges_one_wanted));
    wr16(whole_window_edges_two, rd16(window_edges_two_wanted));
    BattleGfxSetWindowChannel();
    r = BattleGfxMoveWindows(0, y);
    r = BattleGfxMoveWindows(r.a, r.y);
    wr8(HDMAEN, rd8(line_channels_on));

    if (rd8(battle_paused) != 0) {
        if (rd8(full_brightness_in_effects) != 0) {
            v = rd8(battle_brightness);
        } else {
            v = rd8(battle_brightness) >> 1;
        }
        wr8(INIDISP, v);
        MenuReadPadEntry(r.y);
        BattleGfxRepeatButtons();
        return;
    }

    wr8(INIDISP, rd8(battle_brightness));
    h = BattleGfxBuildScrollTables(r.a);
    h = BattleGfxShakeScreen(h);
    choose_layout();
    if (rd8(battle_scene_marks) & DARKENED_SCENE) {
        h = BattleGfxSceneWaves(h);
        v = rd8(battle_frame_count);
        if ((v & rd8(scene_colours_pace)) == 0) {
            h = BattleGfxRunSceneColours(h);
        }
    }
    if (rd8(effect_keeps_sprites) == 0 && rd8(sprites_held) == 0) {
        h = BattleGfxClearSprites();
    }
    BattleGfxFrameSpritesEntry(h);
    if (rd8(effect_no_line_wait) == 0 && rd8(action_playing) != 0 && rd8(sprites_held) == 0) {
        BattleGfxWaitRasterLine(SPLIT_LINE);
    }
    BattleGfxRunScreenScripts();
    wr8(sprites_held, rd8(effect_holds_sprites));
    BattleGfxLimitColourChanges();
    BattleGfxHoldPaletteAnimations();
    y = LO(FieldMoveColoursEntry().y);
    BattleGfxStepSceneCount();
    MenuReadPadEntry(y);
    BattleGfxRepeatButtons();
}

/*
 * @routine CD:09CE BattleGfxSendColours
 * WHAT IT DOES: Sends all 256 colours to the picture unit.
 * HOW: One transfer of 512 bytes from the colours as effects have changed them.
 * WAITS: no. It belongs in the vertical blank.
 * Entry: the caller's data bank. The registers are reached through it: only with bank 0 does anything happen.
 * Exit: nothing.
 */
void BattleGfxSendColours(u8 bank)
{
    wr8(AT(bank, DASB7), 0);
    wr8(AT(bank, CGADD), 0);
    wr16(AT(bank, DMAP7), 0x2202);        /* the kind of copy, and the colour port */
    wr16(AT(bank, A1T7L), PTR(shown_palettes));
    wr8(AT(bank, A1B7), BANK(shown_palettes));
    wr16(AT(bank, DAS7L), 0x0200);
    wr8(AT(bank, MDMAEN), 0x80);
}

/* A channel that writes registers at the start of picture lines, from a table in work RAM. */
static void set_line_channel(u32 kind, u32 port, u32 table, u32 table_bank, u32 data_bank, u16 how, u32 lines)
{
    wr8(kind, HI(how));
    wr8(port, LO(how));
    wr16(table, PTR(lines));
    wr8(table_bank, BANK(lines));
    wr8(data_bank, BANK(lines));
}

/*
 * @routine CD:09F1 BattleGfxFirstFrame
 * WHAT IT DOES: The frame routine of the battle's first frames: sets up all line channels and lets the
 * battle's first tiles be sent.
 * HOW: Seven channels: the map places, the three backgrounds' scroll positions, the layers, the colour
 * mixing, and the picture mode; the eighth has two tables that take turns. Then the plain scroll tables are
 * built.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFirstFrame(void)
{
    BattleGfxSendColours(0x00);
    set_line_channel(DMAP0, BBAD0, A1T0L, A1B0, DASB0, 0x4407, line_table_maps);
    set_line_channel(DMAP1, BBAD1, A1T1L, A1B1, DASB1, 0x430D, line_table_bg1);
    set_line_channel(DMAP2, BBAD2, A1T2L, A1B2, DASB2, 0x430F, line_table_bg2);
    set_line_channel(DMAP3, BBAD3, A1T3L, A1B3, DASB3, 0x4311, line_table_bg3);
    set_line_channel(DMAP4, BBAD4, A1T4L, A1B4, DASB4, 0x442C, line_table_layers);
    set_line_channel(DMAP5, BBAD5, A1T5L, A1B5, DASB5, 0x4430, line_table_math);
    set_line_channel(DMAP6, BBAD6, A1T6L, A1B6, DASB6, 0x4105, line_table_mode);
    if (rd8(first_tiles_wait) != 0) {
        BattleGfxStartStepEntry();
    }
    BattleGfxSetWindowChannel();
    wr8(HDMAEN, 0xFF);
    wr8(INIDISP, rd8(battle_brightness));
    BattleGfxScrollPlain();
    BattleGfxLimitColourChanges();
    BattleGfxHoldPaletteAnimations();
    FieldMoveColoursEntry();
    BattleGfxStepSceneCount();
}

/*
 * @routine CD:0ADE BattleGfxStepSceneCount
 * WHAT IT DOES: Counts from 13 down to 0 and round again, a step a frame.
 * HOW: Stands still while the field's colour routine is told to rest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStepSceneCount(void)
{
    if (rd8(field_colours_rest) == 0 && (dec8(scene_colour_count) & 0x80)) {
        wr8(scene_colour_count, 13);
    }
}

/*
 * @routine CD:0AEE BattleGfxSetWindowChannel
 * WHAT IT DOES: Points the line channel for the windows' edges to this frame's table.
 * HOW: Two tables take turns, so that one can be made while the other is shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetWindowChannel(void)
{
    wr8(DMAP7, 0x44);
    wr8(BBAD7, 0x26);
    wr8(DASB7, BANK(line_table_windows_a));
    wr8(A1B7, BANK(line_table_windows_a));
    if (rd8(battle_frame_count) & 1) {
        wr16(A1T7L, PTR(line_table_windows_b));
    } else {
        wr16(A1T7L, PTR(line_table_windows_a));
    }
}

/*
 * @routine CD:0B1E BattleGfxLimitColourChanges
 * WHAT IT DOES: In a battle with a special enemy, keeps the field's running colour changes below a certain
 * colour.
 * HOW: Four entries of 12 bytes: on, first colour, number of colours. An entry that would reach past the
 * limit gets fewer colours; one with bit 7 set is left alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLimitColourChanges(void)
{
    enum { ENTRY = 0x0C, ENTRIES = 4 };
    u8 kind = rd8(special_enemy_kind), at, first, end;

    if ((kind & 0x80) || kind == 0) {
        return;
    }
    for (at = 0; at != ENTRIES * ENTRY; at += ENTRY) {
        if (rd8(colour_change_entries + at) == 0) {
            continue;
        }
        first = rd8(colour_change_entries + 1 + at);
        if (first & 0x80) {
            continue;
        }
        end = (u8)(first + rd8(colour_change_entries + 2 + at));
        if (end > rd8(special_enemy_colours)) {
            first = rd8(special_enemy_colours);
            wr8(colour_change_entries + 2 + at, (u8)(first - rd8(colour_change_entries + 1 + at)));
        }
    }
}

/*
 * @routine CD:0C89 BattleGfxFieldColours
 * WHAT IT DOES: Lets the field's own colour changes go on during the battle.
 * HOW: Calls the field's routine and keeps the registers from it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFieldColours(void)
{
    FieldEnterBattlePicture();
}

/*
 * @routine CD:0C95 BattleGfxFrameByKind
 * WHAT IT DOES: Does the frame's work of the battle as far as it is wanted now.
 * HOW: A number picks the routine: the set-up at first, then the whole work.
 * WAITS: as that routine does.
 * Entry: a, of which only the high byte counts, and y. Exit: nothing.
 */
void BattleGfxFrameByKind(u16 a, u8 y)
{
    u16 index = W(HI(a), rd8(battle_frame_kind) << 1);

    BattleGfxFrameKind(index, index, y);
}

/*
 * @routine CD:0C9D BattleGfxSetScreenDefaultsFar
 * WHAT IT DOES: Gives the battle's screen the layout the field left, for callers in other banks.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetScreenDefaultsFar(void)
{
    BattleGfxSetScreenDefaults();
}
