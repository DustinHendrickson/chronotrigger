/*
 * The sprite list of a battle: all figures from front to back, each with what belongs to it.
 *
 * A sprite drawn earlier covers a later one, so the figures are sorted by how low they stand, the lowest
 * first. Around each figure come, in this order, the effects in front of it (or its state's mark, or its
 * damage number), the figure, the effects behind it, its shadow and its trail.
 *
 * In the lists here a figure's number begins at 12: 12 to 14 are the party, 15 to 22 the enemies. The sorted
 * list holds such numbers, with bit 6 set in a figure's ordinary place; without it the entry is one that is
 * to stand in front of everything.
 */
#include "ct.h"

enum {
    FIRST = 12,
    AFTER_LAST = 23,
    FIGURES = 11,
    ORDINARY = 0x40,
    LIST_END = 0xFF,
    FRONT_LINE = 0xFE,          /* lower than any place a figure can stand in */
    SPRITE_LIST = 0x0700,
    BELOW_SCREEN = 0xF0
};

/* The figure in work, counted from 0. A keeps its high byte. */
static u16 figure_from_zero(u16 a)
{
    return (u16)((a & 0xFF00) | (u8)(rd8(list_figure) - FIRST));
}

/* Sets a sprite's ninth bit across, in the group of four sprites that it belongs to. */
static void set_ninth_bit(u16 sprite, u16 group)
{
    u8 bits = rd8(sprite_high_table + group);

    wr8(sprite_high_table + group, bits | rd8(sprite_high_x_bits + sprite));
}

/* Puts all figures that are there in the list with the height they stand at. A figure that is to be in front
   gets a second entry, lower than all others. Leaves the number of the last entry. */
static void list_figures(void)
{
    u16 entry = 0;
    u16 figure;
    u8 in_front;

    for (figure = FIRST; figure != AFTER_LAST; figure++) {
        if (rd8(enemy_facing_before + figure) == 0) {
            continue;
        }
        wr8(DP(sorted_heights, entry), rd8(fighter_y_from_12 + figure));
        wr8(DP(sorted_figures, entry), (u8)(figure | ORDINARY));
        entry++;
        in_front = rd8(battler_in_front_from_12 + figure);
        wr8(list_in_front_from_12 + figure, in_front);
        if (in_front != 0) {
            wr8(list_in_front_from_12 + figure, 1);
            wr8(DP(sorted_heights, entry), FRONT_LINE);
            wr8(DP(sorted_figures, entry), (u8)figure);
            entry++;
        }
    }
    wr16(list_figure_y, (u16)(entry - 1));
}

/* Sorts the list, the lowest standing first, and closes it. */
static void sort_figures(void)
{
    u16 place = 0;
    u16 other;
    u8 height;
    u8 lower;
    u8 number;

    if (rd8(list_figure_y) != 0) {
        do {
            other = place;
            do {
                height = rd8(sorted_heights + place);
                lower = rd8(DP(sorted_heights + 1, other));
                if (height < lower) {
                    wr8(sorted_heights + place, rd8(DP(sorted_heights + 1, other)));
                    wr8(DP(sorted_heights + 1, other), height);
                    number = rd8(sorted_figures + place);
                    wr8(sorted_figures + place, rd8(DP(sorted_figures + 1, other)));
                    wr8(DP(sorted_figures + 1, other), number);
                }
                other++;
            } while (other != rd16(list_figure_y));
            place++;
        } while (place != rd16(list_figure_y));
    }
    wr8(sorted_figures + 1 + place, LIST_END);
}

/* Copies the numbers of the figure's tiles to the next free sprites. */
static void copy_figure_tiles(void)
{
    u16 target = (u16)(rd16(list_next_sprite) + SPRITE_LIST);
    u16 entry = (u16)(rd16(list_figure) << 1);
    u16 source = rd16(figure_tile_places + entry);

    wr16(list_groups, (u16)(rd16(list_figure_bytes) + 1) >> 4);
    BattleGfxCopyTileWords(source, target);
}

/*
 * @routine CF:E83A BattleGfxBuildSpriteList
 * WHAT IT DOES: Makes the whole sprite list of a frame anew.
 * HOW: Lists and sorts the figures, then goes through the list: what lies in front of the figure, its tiles,
 * its sprites, what lies behind it, its shadow, and its trail while an action is shown. A figure that is to
 * stand in front of everything is drawn at the first of its two entries and gets only its shadow at the
 * second. A figure with no sprites gets its shadow alone. The first four sprites are left for the pointer.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxBuildSpriteList(u16 a)
{
    u16 entry;
    u16 figure;
    u8 number;
    u8 length;
    bool drawn;

    list_figures();
    sort_figures();
    wr16(list_figure, 0);
    wr16(list_figure_bytes, 0);
    wr16(sorted_place, 0);
    wr16(list_next_sprite, 0x0010);

    for (;;) {
        entry = rd16(sorted_place);
        number = rd8(DP(sorted_figures, entry));
        if (number & 0x80) {
            return;
        }
        number &= 0x1F;
        wr8(list_figure, number);
        figure = (u16)((a & 0xFF00) | number);
        drawn = false;
        if (!(rd8(DP(list_in_front_from_12, figure)) & 0x80)) {
            figure = rd16(list_figure);
            length = rd8(DP(figure_tile_bytes_from_12, figure));
            if (length != 0) {
                wr8(list_figure_bytes, length);
                BattleGfxDrawBefore(a);
                copy_figure_tiles();
                a = BattleGfxDrawFigure();
                a = BattleGfxDrawBehind(a);
                figure = rd16(list_figure);
                if (rd8(DP(list_in_front_from_12, figure)) != 0) {
                    wr8(DP(list_in_front_from_12, figure), 0x80);
                    drawn = true;
                }
            }
        }
        if (!drawn) {
            a = BattleGfxDrawShadow(a, figure);
        }
        if (rd8(action_playing) != 0) {
            entry = rd16(sorted_place);
            number = rd8(DP(sorted_figures, entry));
            if (number & ORDINARY) {
                figure = (u16)((a & 0xFF00) | (number & 0x1F));
                if (rd8(after_image_from_12 + figure) != 0) {
                    a = BattleGfxDrawTrail(a, figure);
                }
            }
        }
        inc8(sorted_place);
    }
}

/* Draws one copy of a trail at a place given by four tables: across, down, and the high byte of each. */
static u16 draw_copy(u32 across, u32 down, u32 across_high, u32 down_high)
{
    u16 figure = rd16(trail_figure);

    wr8(list_sprite_x, rd8(across + figure));
    wr8(list_sprite_x + 1, rd8(down + figure));
    wr8(list_sprites_left, rd8(across_high + figure));
    wr8(list_sprites_left + 1, rd8(down_high + figure));
    return BattleGfxDrawTrailCopy();
}

/*
 * @routine CF:E92C BattleGfxDrawTrail
 * WHAT IT DOES: Draws the four copies that a fast figure leaves behind it, at the four places it was last.
 * HOW: Only every so many frames, by a countdown of the figure's own, so that the copies flicker.
 * WAITS: no.
 * Entry: a, high byte used; x, the figure (from 12). Exit: a, high byte 0 after drawing, else as it came.
 */
u16 BattleGfxDrawTrail(u16 a, u16 x)
{
    wr16(trail_figure, x);
    if (dec8(after_image_countdown_from_12 + x) != 0) {
        return a;
    }
    wr8(after_image_countdown_from_12 + x, rd8(after_image_delay_from_12 + x));
    wr8(list_sprite_x, rd8(after_image_1_x_from_12 + x));
    wr8(list_sprite_x + 1, rd8(after_image_1_y_from_12 + x));
    wr8(list_sprites_left, rd8(after_image_1_x_high_from_12 + x));
    wr8(list_sprites_left + 1, rd8(after_image_1_y_high_from_12 + x));
    BattleGfxDrawTrailCopy();
    draw_copy(after_image_2_x_from_12, after_image_2_y_from_12, after_image_2_x_high_from_12,
        after_image_2_y_high_from_12);
    draw_copy(after_image_3_x_from_12, after_image_3_y_from_12, after_image_3_x_high_from_12,
        after_image_3_y_high_from_12);
    return draw_copy(after_image_4_x_from_12, after_image_4_y_from_12, after_image_4_x_high_from_12,
        after_image_4_y_high_from_12);
}

/* Starts on a figure's sprites: its number, and where its four words of offsets begin. False when it is
   hidden. */
static bool begin_figure(u16 *figure)
{
    u8 number = rd8(list_figure);

    *figure = number;
    wr16(list_offsets_place, (u8)((u8)(number - FIRST) << 4));
    return rd8(fighter_hidden_from_12 + *figure) == 0;
}

/* Must the sprite just placed have its ninth bit set? It must when it lies off to the side, and also when it
   lies above or below the screen but its low byte alone would bring it back into view: then the ninth bit
takes it away. */ static bool goes_aside(void)
{
    if (rd8(list_in_front_from_12) != 0) {
        return rd8(list_sprite_y) < BELOW_SCREEN;
    }
    return rd8(list_sprite_x + 1) != 0;
}

/* Adds the figure's own place and its offset, then places all its sprites and gives them its colours and
   priority. */
static void place_figure_sprites(u16 figure)
{
    u16 sum;
    u16 kind;
    u16 part;
    u16 sprite;
    u8 value;

    sum = rd16(list_figure_x);
    sum = (u16)(sum + rd16(list_offset_x));
    wr16(list_figure_x, sum);
    sum = rd16(list_figure_y);
    sum = (u16)(sum + rd16(list_offset_y));
    wr16(list_figure_y, sum);

    value = rd8(attack_reach + figure);
    wr8(list_attributes + 1, value | rd8(battler_priorities_from_12 + figure));
    wr8(list_attributes, 0);
    kind = (u8)(rd8(figure_size_from_12 + figure) << 1);
    wr16(list_sprites_left, rd8(figure_sprite_counts + kind));

    do {
        part = rd16(list_offsets_place);
        sprite = rd16(list_next_sprite);
        sum = rd16(figure_sprite_offsets + part);
        wr16(list_sprite_x, (u16)(sum + rd16(list_figure_x)));
        sum = rd16(figure_sprite_offsets + 2 + part);
        wr16(list_sprite_y, (u16)(sum + rd16(list_figure_y)));
        sum = rd16(sprite_table + 2 + sprite) & 0xC1FF;
        wr16(sprite_table + 2 + sprite, sum | rd16(list_attributes));
        wr8(sprite_table + sprite, rd8(list_sprite_x));
        wr8(sprite_table + 1 + sprite, rd8(list_sprite_y));
        if (goes_aside()) {
            part = rd8(sprite_high_offsets + sprite);
            set_ninth_bit(rd16(list_next_sprite), part);
        }
        wr16(list_next_sprite, (u16)(rd16(list_next_sprite) + 4));
        wr16(list_offsets_place, (u16)(rd16(list_offsets_place) + 4));
    } while (dec8(list_sprites_left) != 0);
}

/*
 * @routine CF:E99C BattleGfxDrawTrailCopy
 * WHAT IT DOES: Draws the figure in work once more, at a place from its trail.
 * HOW: Copies the numbers of its tiles again, then places the sprites the same way as for the figure itself.
 * The place is made from a byte and a sign: a place with its high byte's top bit set lies 256 to the left or
 * above. A hidden figure gets no sprites, though its tiles are copied.
 * WAITS: no.
 * Entry: the place in scratch: across, down, and the high byte of each. Exit: a, high byte 0.
 */
u16 BattleGfxDrawTrailCopy(void)
{
    u16 figure;

    copy_figure_tiles();
    if (!begin_figure(&figure)) {
        return 0;
    }
    wr8(list_figure_x, rd8(list_sprite_x));
    wr8(list_figure_x + 1, 0);
    wr8(list_offset_x, 0);
    wr8(list_offset_x + 1, (rd8(list_sprites_left) & 0x80) ? 0xFF : 0x00);
    wr8(list_figure_y, rd8(list_sprite_x + 1));
    wr8(list_figure_y + 1, 0);
    wr8(list_offset_y, 0);
    wr8(list_offset_y + 1, (rd8(list_sprites_left + 1) & 0x80) ? 0xFF : 0x00);
    place_figure_sprites(figure);
    return 0;
}

/*
 * @routine CF:EA8A BattleGfxDrawShadow
 * WHAT IT DOES: Draws the shadow under a figure that has one.
 * HOW: One sprite, a little left of the figure and above its foot, tile 2. The list goes on by four sprites
 * all the same. A hidden figure has no shadow.
 * WAITS: no.
 * Entry: a, high byte used; x, the figure (from 12). Exit: a, high byte 0 after drawing, else as it came.
 */
u16 BattleGfxDrawShadow(u16 a, u16 x)
{
    u16 sprite;
    u8 value;

    if (rd8(battler_has_shadow_from_12 + x) == 0 || rd8(fighter_hidden_from_12 + x) != 0) {
        return a;
    }
    sprite = rd16(list_next_sprite);
    wr8(sprite_table + sprite, (u8)(rd8(battle_field_places + x) - 8));
    wr8(sprite_table + 1 + sprite, (u8)(rd8(fighter_y_from_12 + x) - 4));
    wr8(sprite_table + 2 + sprite, 0x02);
    value = rd8(sprite_priority_bits);
    wr8(sprite_table + 3 + sprite, value | rd8(cursor_sprite_marks));
    wr16(list_next_sprite, (u16)(sprite + 0x10));
    return 0;
}

/*
 * @routine CF:EAC5 BattleGfxDrawFigure
 * WHAT IT DOES: Places the sprites of the figure in work.
 * HOW: Its place plus the offset that jumps and shakes give it, and for each sprite the offset from its
 * picture. The kind of picture says how many sprites it has. A sprite off the screen gets its ninth bit set.
 * WAITS: no.
 * Entry: the figure's number and the next free sprite in scratch. Exit: a, high byte 0.
 */
u16 BattleGfxDrawFigure(void)
{
    u16 figure;
    u8 offset;

    if (!begin_figure(&figure)) {
        return 0;
    }
    wr8(list_figure_x, rd8(DP(battle_field_places, figure)));
    wr8(list_figure_x + 1, 0);
    offset = rd8(fighter_shift_x_from_12 + figure);
    wr8(list_offset_x, offset);
    wr8(list_offset_x + 1, (offset & 0x80) ? 0xFF : 0x00);
    wr8(list_figure_y, rd8(DP(fighter_y_from_12, figure)));
    wr8(list_figure_y + 1, 0);
    offset = rd8(fighter_shift_y_from_12 + figure);
    wr8(list_offset_y, offset);
    wr8(list_offset_y + 1, (offset & 0x80) ? 0xFF : 0x00);
    place_figure_sprites(figure);
    return 0;
}

/*
 * @routine CF:EB94 BattleGfxCopyTileWords
 * WHAT IT DOES: Copies the tile numbers and attributes of up to 32 sprites, four at a time, and leaves their
 * places alone.
 * HOW: The original writes the eight groups out one after another. It stops after the eighth whatever the
 * count.
 * WAITS: no.
 * Entry: x, the sprites to copy from; y, those to copy to; the number of groups of four in scratch. Exit:
 * nothing.
 */
void BattleGfxCopyTileWords(u16 x, u16 y)
{
    enum { GROUPS = 8, GROUP_BYTES = 16, SPRITE_BYTES = 4 };
    u32 word = wave_sine;
    int group;
    int sprite;

    for (group = 0; group < GROUPS; group++) {
        for (sprite = 0; sprite < GROUP_BYTES / SPRITE_BYTES; sprite++) {
            wr16(word + y, rd16(word + x));
            word += SPRITE_BYTES;
        }
        if (group != GROUPS - 1 && dec16(list_groups) == 0) {
            return;
        }
    }
}

/* Draws the effects that lie before a figure, or those behind it. Eight rows of eleven bytes say, for each
   effect and each figure, whether the effect goes with the figure: bit 7 before it, bit 6 behind it, low bits
the effect. */ static u16 draw_effects(u16 a, bool before)
{
    u16 at = figure_from_zero(a);
    u16 effect;
    u8 link;

    do {
        link = rd8(sprite_order_marks + at);
        if (link != 0 && ((link & 0x80) != 0) == before) {
            effect = (u16)((a & 0xFF00) | (link & (before ? 0x7F : 0xBF)));
            if (rd8(sprite_shown + effect) != 0) {
                a = BattleGfxDrawEffect(a, at);
            }
        }
        at = (u16)((a & 0xFF00) | (u8)(at + FIGURES));
    } while (at < 8 * FIGURES);
    return a;
}

/*
 * @routine CF:EDB8 BattleGfxDrawBefore
 * WHAT IT DOES: Draws what lies in front of a figure: its damage number while those are shown, else the
 * effects of the action before it, else the mark of its state.
 * HOW: Picks one of the three.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxDrawBefore(u16 a)
{
    if (rd8(numbers_shown) != 0) {
        BattleGfxDrawDamageNumber(a);
        return;
    }
    if (rd8(action_playing) == 0 && rd8(battle_over_mark) == 0) {
        BattleGfxDrawStateMark(a);
        return;
    }
    draw_effects(a, true);
}

/*
 * @routine CF:EDF7 BattleGfxDrawBehind
 * WHAT IT DOES: Draws the effects of the action that lie behind a figure.
 * HOW: Only while an action is shown and no damage numbers are.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0 after drawing, else as it came.
 */
u16 BattleGfxDrawBehind(u16 a)
{
    if (rd8(action_playing) == 0 || rd8(numbers_shown) != 0) {
        return a;
    }
    return draw_effects(a, false);
}

/*
 * @routine CF:EE2C BattleGfxDrawStateMark
 * WHAT IT DOES: Draws the small moving mark at a figure whose state has one.
 * HOW: One sprite with four pictures, each shown for the number of frames the state gives; a table has the
 * offset, tile and attributes of each.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxDrawStateMark(u16 a)
{
    enum { PICTURES = 4 };
    u16 high = a & 0xFF00;
    u16 figure = figure_from_zero(a);
    u16 picture;
    u16 sprite;
    u8 value;

    if (rd8(state_mark_on + figure) == 0) {
        return;
    }
    wr8(mover_place, rd8(fighter_x + figure));
    wr8(mover_place + 1, rd8(fighter_y + figure));
    if (dec8(state_mark_countdown + figure) == 0) {
        wr8(state_mark_countdown + figure, rd8(state_mark_delay + figure));
        inc8(state_mark_picture + figure);
        if (rd8(state_mark_picture + figure) == PICTURES) {
            high = 0;
            wr8(state_mark_picture + figure, 0);
        }
    }
    value = (u8)(rd8(state_mark_picture + figure) << 2);
    picture = (u16)(high | (u8)(value + rd8(state_mark_kind + figure)));
    sprite = rd16(list_next_sprite);
    value = rd8(state_mark_sprites + picture);
    wr8(sprite_table + sprite, (u8)(value + rd8(mover_place)));
    value = rd8(state_mark_sprites + 1 + picture);
    wr8(sprite_table + 1 + sprite, (u8)(value + rd8(mover_place + 1)));
    wr8(sprite_table + 2 + sprite, rd8(state_mark_sprites + 2 + picture));
    value = rd8(state_mark_sprites + 3 + picture);
    wr8(sprite_table + 3 + sprite, value | rd8(sprite_priority_bits));
    wr16(list_next_sprite, (u16)(sprite + 4));
}

/*
 * @routine CF:EE9F BattleGfxDrawDamageNumber
 * WHAT IT DOES: Draws the damage number over a figure that has one.
 * HOW: Four finished sprites and a byte with their ninth bits, kept for each figure.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxDrawDamageNumber(u16 a)
{
    u16 high = a & 0xFF00;
    u16 figure = figure_from_zero(a);
    u16 group;
    u16 digit;
    u16 sprite;

    if (rd8(number_sprite_marks + figure) == 0) {
        return;
    }
    sprite = rd16(list_next_sprite);
    group = (u16)(high | rd8(sprite_high_offsets + sprite));
    wr8(sprite_high_table + group, rd8(number_ninth_bits + figure));
    digit = (u16)(high | (u8)(figure << 4));
    wr8(mover_word_offset, 4);
    sprite = rd16(list_next_sprite);
    do {
        wr8(sprite_table + sprite, rd8(number_sprites + digit));
        wr8(sprite_table + 1 + sprite, rd8(number_sprites + 1 + digit));
        wr8(sprite_table + 2 + sprite, rd8(number_sprites + 2 + digit));
        wr8(sprite_table + 3 + sprite, rd8(number_sprites + 3 + digit));
        sprite += 4;
        digit += 4;
    } while (dec8(mover_word_offset) != 0);
    wr16(list_next_sprite, sprite);
}

/*
 * @routine CF:EEEB BattleGfxDrawEffect
 * WHAT IT DOES: Draws one effect sprite of the action: a weapon, a flash, a flying thing.
 * HOW: The effect's place plus an offset; its present picture gives the number of pieces and where their
 * offsets, tiles and attributes lie. The effect's own priority replaces that of the pieces. A piece off the
 * screen gets its ninth bit set.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); x, the link between effect and figure. Exit: a, high byte 0.
 */
u16 BattleGfxDrawEffect(u16 a, u16 x)
{
    u16 effect = (u16)((a & 0xFF00) | (rd8(sprite_order_marks + x) & 0x07));
    u16 word = (u16)((a & 0xFF00) | (u8)(effect << 1));
    u16 picture;
    u16 bytes;
    u16 piece;
    u16 sprite;
    u16 place;
    u8 value;
    bool aside;

    wr8(menu_member_or_priority, rd8(sprite_priorities + effect));
    place = rd16(sprite_x + word);
    wr16(mover_place, (u16)(place + rd16(sprite_shift_x + word)));
    place = rd16(sprite_y + word);
    wr16(mover_goal, (u16)(place + rd16(sprite_shift_y + word)));
    if (rd8(sprite_picture_time + effect) == 0) {
        return 0;
    }

    picture = rd8(sprite_pictures + effect) & 0x3F;
    wr16(mover_word_offset, (u8)(rd8(layout_sprite_counts + picture) << 2));
    piece = rd16(layout_offsets + (u16)(picture << 1));
    wr16(mover_now, piece);
    sprite = rd16(list_next_sprite);
    bytes = rd16(mover_word_offset);
    wr16(mover_word_offset, bytes >> 2);
    do {
        place = rd8(effect_layouts + piece);
        place = (u16)(place + rd16(mover_place));
        wr16(mover_long_offset, place);
        wr8(sprite_table + sprite, LO(place));
        place = rd8(effect_layouts + 1 + piece);
        place = (u16)(place + rd16(mover_goal));
        wr16(mover_near_goal, place);
        wr8(sprite_table + 1 + sprite, LO(place));
        wr8(sprite_table + 2 + sprite, rd8(effect_layouts + 2 + piece));
        value = rd8(effect_layouts + 3 + piece) & 0xCF;
        wr8(sprite_table + 3 + sprite, value | rd8(menu_member_or_priority));
        if (rd8(mover_near_limit) != 0) {
            aside = rd8(mover_near_goal) < BELOW_SCREEN;
        } else {
            aside = rd8(mover_long_offset + 1) != 0;
        }
        if (aside) {
            place = rd8(sprite_high_offsets + sprite);
            set_ninth_bit(sprite, place);
        }
        piece = (u16)(rd16(mover_now) + 4);
        wr16(mover_now, piece);
        sprite += 4;
    } while (dec8(mover_word_offset) != 0);
    wr16(list_next_sprite, (u16)(bytes + rd16(list_next_sprite)));
    return 0;
}
