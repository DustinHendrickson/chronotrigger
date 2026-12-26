/*
 * Changes to whole palettes during a battle, and stopping the palettes' animations. There are two copies of
 * the 256 colours: the one shown and the one kept back to return to. Eight animation records of twelve bytes
 * work on them.
 */
#include "ct.h"

enum {
    WHITE = 0x7FFF,
    THREE_PALETTES = 0x60,      /* bytes of colours */
    RECORD = 12,
    RECORDS = 8,
    RECORD_BYTES = 0x60
};

static void swap_words(u32 one, u32 other)
{
    u16 first = rd16(one);

    wr16(one, rd16(other));
    wr16(other, first);
}

/*
 * @routine D1:E70A BattleGfxSwapSpritePalettes
 * WHAT IT DOES: Exchanges the sprites' palettes 1 to 3 with 5 to 7, in both copies of the colours, and ends
 * the time in which they stood exchanged.
 * HOW: One of the battle's settings also turns over a bit in the animation record that works on those
 * colours. The script's pointer goes back by one, because the command has no operand.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxSwapSpritePalettes(void)
{
    u16 at;

    wr8(other_palettes_count, 0);
    if ((rd8(battle_scene_marks) & 0x02) != 0) {
        wr8(palette_animation_8_colour, rd8(palette_animation_8_colour) ^ 0x40);
    }
    for (at = 0; at != 0x20; at += 2) {
        swap_words(shown_sprite_palettes + 32 + at, shown_sprite_palettes + 160 + at);
        swap_words(shown_sprite_palettes + 64 + at, shown_sprite_palettes + 192 + at);
        swap_words(shown_sprite_palettes + 96 + at, shown_sprite_palettes + 224 + at);
        swap_words(sprite_palettes + 32 + at, sprite_palettes + 160 + at);
        swap_words(sprite_palettes + 64 + at, sprite_palettes + 192 + at);
        swap_words(sprite_palettes + 96 + at, sprite_palettes + 224 + at);
    }
    dec16(screen_script_pointer);
    return 0;
}

/*
 * @routine D1:E899 BattleGfxWhiteScene
 * WHAT IT DOES: Makes the scene white: the background's palettes 2 to 7 and the sprites' 1 to 3.
 * HOW: In both copies of the colours, so nothing returns to what it was by itself.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxWhiteScene(void)
{
    u16 at;

    for (at = 0; at != 2 * THREE_PALETTES; at += 2) {
        wr16(screen_palettes + 64 + at, WHITE);
        wr16(shown_palettes + 64 + at, WHITE);
    }
    for (at = 0; at != THREE_PALETTES; at += 2) {
        wr16(sprite_palettes + 32 + at, WHITE);
        wr16(shown_sprite_palettes + 32 + at, WHITE);
    }
    return 0;
}

/*
 * @routine D1:E8C1 BattleGfxWhiteUpperSprites
 * WHAT IT DOES: Makes the sprites' palettes 5 to 7 white.
 * HOW: In both copies of the colours.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxWhiteUpperSprites(void)
{
    u16 at;

    for (at = 0; at != THREE_PALETTES; at += 2) {
        wr16(sprite_palettes + 160 + at, WHITE);
        wr16(shown_sprite_palettes + 160 + at, WHITE);
    }
    return 0;
}

/* Changes the first colour that an animation record works on. */
static void move_record(u32 first_colour, u8 by)
{
    wr8(first_colour, (u8)(rd8(first_colour) + by));
}

/*
 * @routine D1:E91A BattleGfxMoveScenePalettes
 * WHAT IT DOES: Moves the background's palettes 2 to 4 up to 5 to 7, with their animations, and leaves black
 * behind. This makes room for the next picture of the last battle.
 * HOW: The colours kept back go to both copies. The three animation records from the second set come back to
 * the first, working 48 colours higher. The noted states of the animations are changed to fit: the first
 * three are on, the next three off.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxMoveScenePalettes(void)
{
    enum { ON = 0x30, COLOURS_UP = 0x30 };
    u16 at;
    u16 colour;

    for (at = 0; at != THREE_PALETTES; at += 2) {
        colour = rd16(screen_palettes + 64 + at);
        wr16(screen_palettes + 160 + at, colour);
        wr16(shown_palettes + 160 + at, colour);
        wr16(screen_palettes + 64 + at, 0);
        wr16(shown_palettes + 64 + at, 0);
    }
    for (at = 0; at != 3 * RECORD; at++) {
        wr8(palette_animations + at, rd8(palette_animation_4 + at));
    }
    move_record(palette_animations + 1, COLOURS_UP);
    move_record(palette_animation_2 + 1, COLOURS_UP);
    move_record(palette_animation_3 + 1, COLOURS_UP);
    wr8(palette_animations, ON);
    wr8(palette_animation_2, ON);
    wr8(palette_animation_3, ON);
    wr8(kept_animation_kinds, ON);
    wr8(kept_animation_kinds + 1, ON);
    wr8(kept_animation_kinds + 2, ON);
    wr8(kept_animation_kinds + 3, 0);
    wr8(kept_animation_kinds + 4, 0);
    wr8(kept_animation_kinds + 5, 0);
    wr8(scene_waves_off, 0);
    inc8(palette_animations_held);
    return 0;
}

/*
 * @routine D1:E984 BattleGfxLoadScenePalettes
 * WHAT IT DOES: Gives the background's palettes 2 to 4 the colours of the last battle's other picture, and
 * has their animations work there.
 * HOW: Colours from a table to both copies. The first three animation records are copied to the next three,
 * working 48 colours lower, with a new step count, and those are noted as on. The picture's waves are turned
 * off.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxLoadScenePalettes(void)
{
    enum { ON = 0x30, COLOURS_DOWN = 0x100 - 0x30 };
    u16 at;
    u16 colour;

    inc8(scene_waves_off);
    inc8(long_transfer);
    for (at = 0; at != THREE_PALETTES; at += 2) {
        colour = rd16(scene_other_palettes + at);
        wr16(screen_palettes + 64 + at, colour);
        wr16(shown_palettes + 64 + at, colour);
    }
    for (at = 0; at != 3 * RECORD; at++) {
        wr8(palette_animation_4 + at, rd8(palette_animations + at));
    }
    move_record(palette_animation_4 + 1, COLOURS_DOWN);
    move_record(colour_change_first, COLOURS_DOWN);
    move_record(palette_animation_6 + 1, COLOURS_DOWN);
    wr16(palette_animation_4 + 4, 0x0100);
    wr16(colour_change_countdown, 0x0100);
    wr16(palette_animation_6 + 4, 0x0100);
    wr8(palette_animation_4, ON);
    wr8(colour_change_kind, ON);
    wr8(palette_animation_6, ON);
    wr8(kept_animation_kinds + 3, ON);
    wr8(kept_animation_kinds + 4, ON);
    wr8(kept_animation_kinds + 5, ON);
    inc8(palette_animations_held);
    return 0;
}

/*
 * @routine D1:F411 BattleGfxNotePaletteStates
 * WHAT IT DOES: Notes the state of the eight palette animations, to go back to it.
 * HOW: The first byte of each record.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxNotePaletteStates(void)
{
    u16 record;

    for (record = 0; record != RECORDS; record++) {
        wr8(kept_animation_kinds + record, rd8(palette_animations + record * RECORD));
    }
}

/*
 * @routine D1:F426 BattleGfxHoldPaletteAnimations
 * WHAT IT DOES: Stops the palettes' animations while an effect asks for it, and lets them go on afterwards.
 * HOW: Runs each frame and acts when the wish changes. Only records whose state has the top bit set or whose
 * kind is 1 are emptied; the noted states bring them back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxHoldPaletteAnimations(void)
{
    u16 at;
    u16 record;
    u8 state;

    if (rd8(hold_colour_cycles) != 0) {
        if (rd8(palette_animations_held) != 0) {
            return;
        }
        inc8(palette_animations_held);
        BattleGfxNotePaletteStates();
        for (at = 0; at != RECORD_BYTES; at += RECORD) {
            state = rd8(palette_animations + at);
            if ((state & 0x80) != 0 || (state & 0xF0) == 0x10) {
                wr8(palette_animations + at, 0);
            }
        }
        return;
    }
    if (rd8(palette_animations_held) == 0) {
        return;
    }
    wr8(palette_animations_held, 0);
    for (record = 0; record != RECORDS; record++) {
        wr8(palette_animations + record * RECORD, rd8(kept_animation_kinds + record));
    }
}
