/*
 * What an action needs to be seen: which script, pictures, colours and frames belong to it, and the
 * start of its script's sixteen parts.
 */
#include "ct.h"

enum {
    PARTY = 3,
    PARTS = 16,
    KINDS = 4,
    FIRST_ITEM = 0xBC,          /* the number of the first item that is used up */
    TECH_OWN_LAYER = 0x37,      /* the one act whose layer effect is loaded in either set of scripts */
    NONE = 0xFF
};

/*
 * @routine C1:4310 BattleGfxStartAction
 * WHAT IT DOES: Begins the animation of the action that is to be shown.
 * HOW: Clears the record of what the action uses and goes on by its kind: nothing, a plain attack, a
 * tech, an item. A kind that does not exist counts as nothing.
 * WAITS: for the loading, as the routines it calls do.
 * Entry: A's high byte. Exit: nothing.
 */
void BattleGfxStartAction(u16 a)
{
    u16 high = a;
    u8 kind;

    for (int i = 15; i >= 0; i--) {
        wr8(look_script + i, 0);
    }
    wr8(look_layer_effect, NONE);
    kind = rd8(number_records + 246);
    if (kind >= KINDS) {
        kind = 0;
        high = 0;
    }
    high = W(HI(high), kind << 1);
    BattleGfxActionStart(high, high);
}

/* Turns the numbers of the action's sprite layouts, colour changes, frames and script into pointers. */
static u16 find_parts(u32 layouts, u32 colours, u32 frames, u32 scripts)
{
    u16 at = (u16)(rd16(look_layouts) << 1);
    u16 script;

    wr16(look_layouts_pointer, rd16(layouts + at));
    at = (u16)(rd16(look_colours) << 1);
    wr16(action_colour_list, rd16(colours + at));
    at = (u16)(rd16(look_frames) << 1);
    wr16(look_frames_pointer, rd16(frames + at));
    at = (u16)(rd16(look_script) << 1);
    script = rd16(scripts + at);
    wr16(look_script_pointer, script);
    return script;
}

/*
 * Starts the parts of a script. It begins with two words, high byte first, that say which of the
 * sixteen parts there are, and then has a pointer for each. The second word is for the second set of
 * scripts; if that is wanted, the pointers of the first are only passed over.
 */
static void start_parts(u32 bank, u16 script)
{
    u16 at = (u16)(script + 4);

    wr8(gfx_work_1 + 1, rd8(bank + script));
    wr8(gfx_work_1, rd8(bank + 1 + script));
    wr8(gfx_work_2 + 1, rd8(bank + 2 + script));
    wr8(gfx_work_2, rd8(bank + 3 + script));
    for (;;) {
        for (u16 part = 0; part < PARTS; part++) {
            u16 there = rd16(gfx_work_1);

            wr16(gfx_work_1, (u16)(there << 1));
            if (!(there & 0x8000)) {
                continue;
            }
            if (rd16(second_script_mark) == 0) {
                wr16(script_part_active + part, 1);
                wr16(script_part_pointers + 4 * part, rd16(bank + at));
                wr16(script_part_pointers + 2 + 4 * part, BANK(bank));
            }
            at = (u16)(at + 2);
        }
        if (rd8(second_script_mark) == 0) {
            break;
        }
        wr8(second_script_mark, 0);
        wr16(gfx_work_1, rd16(gfx_work_2));
    }
    BattleGfxLoadAction(0);
}

/* The five numbers of a weapon's look, and the script the character has for this kind of blow. */
static void take_weapon_look(u32 look, u32 scripts)
{
    u8 character;

    wr8(look_pictures, rd8(look));
    wr8(look_pictures_2, rd8(look + 1));
    wr8(look_layouts, rd8(look + 2));
    wr8(look_colours, rd8(look + 3));
    wr8(look_frames, rd8(look + 4));
    character = rd8(party_members + rd8(number_records + 245));
    wr8(look_script, rd8(scripts + character));
}

/* The six numbers of an enemy's attack or of a tech: the script, then its look. */
static void take_look(u32 look)
{
    wr8(look_script, rd8(look));
    wr8(look_pictures, rd8(look + 1));
    wr8(look_pictures_2, rd8(look + 2));
    wr8(look_layouts, rd8(look + 3));
    wr8(look_colours, rd8(look + 4));
    wr8(look_frames, rd8(look + 5));
}

/*
 * @routine C1:432C BattleGfxStartAttack
 * WHAT IT DOES: Begins the animation of a plain attack.
 * HOW: For a member of the party the weapon in hand gives the look, and the character the script. Each
 * has three of them: for a critical hit, for a blow at somebody he can walk to, and for one from where
 * he stands. An enemy's attack is looked up by the enemy's kind, in one of two tables.
 * WAITS: for the loading.
 * Entry: A's high byte. Exit: nothing.
 */
void BattleGfxStartAttack(u16 a)
{
    u16 high, at;
    u8 who = rd8(number_records + 245);

    if (who < PARTY) {
        high = BattleGfxMarkTakenSquares();
        high = BattleGfxAimAttacker(high);
        at = W(HI(high), rd8(name_letter_offsets + W(HI(high), rd8(number_records + 245))));
        high = W(HI(high), rd8(party_equipment + at));
        wr8(attack_weapon, LO(high));
        wr16(gfx_work_1, high);
        at = (u16)((high << 4) - rd16(gfx_work_1));
        if (rd8(action_critical) & 0x80) {
            take_weapon_look(weapon_looks + 10 + at, critical_scripts);
        } else if (rd8(attack_reach) == 0) {
            take_weapon_look(weapon_looks + at, attack_scripts_near);
        } else {
            take_weapon_look(weapon_looks + 5 + at, attack_scripts_far);
        }
        start_parts(party_animation_bank, find_parts(weapon_layout_pointers, weapon_colour_list_pointers,
            weapon_frame_pointers, attack_script_pointers));
        return;
    }
    at = W(HI(a), (u8)(rd8(number_records + 245) - PARTY) << 1);
    at = (u16)(rd16(enemy_kinds + at) << 1);
    wr16(gfx_work_1, at);
    at = (u16)((at << 1) + rd16(gfx_work_1));
    take_look((rd8(shown_action_number) == 0 ? enemy_attack_looks : enemy_second_attack_looks) + at);
    start_parts(enemy_animation_bank, find_parts(effect_layout_pointers, enemy_colour_list_pointers,
        enemy_frame_pointers, enemy_attack_script_pointers));
}

/* Where in a table of seven bytes for each act the given one is. */
static u16 look_place(u16 number)
{
    wr16(gfx_work_1, number);
    return (u16)((number << 3) - rd16(gfx_work_1));
}

/*
 * @routine C1:45A0 BattleGfxStartTech
 * WHAT IT DOES: Begins the animation of a tech, the party's or an enemy's.
 * HOW: The tech's number picks seven bytes: script, pictures, layouts, colours, frames and the effect
 * on the layers behind. The two sides have tables of their own.
 * WAITS: for the loading.
 * Entry: A's high byte. Exit: nothing.
 */
void BattleGfxStartTech(u16 a)
{
    u16 at;

    if (rd8(number_records + 245) < PARTY) {
        at = look_place(W(HI(a), rd8(shown_action_number)));
        take_look(party_tech_looks + at);
        wr8(look_layer_effect, rd8(party_tech_looks + 6 + at));
        start_parts(party_animation_bank, find_parts(effect_layout_pointers, party_tech_colour_list_pointers,
            party_tech_frame_pointers, party_tech_script_pointers));
    } else {
        at = look_place(W(HI(a), rd8(shown_action_number)));
        take_look(enemy_tech_looks + at);
        wr8(look_layer_effect, rd8(enemy_tech_looks + 6 + at));
        start_parts(enemy_animation_bank, find_parts(effect_layout_pointers, enemy_colour_list_pointers,
            enemy_frame_pointers, enemy_tech_script_pointers));
    }
}

/*
 * @routine C1:475A BattleGfxStartNothing
 * WHAT IT DOES: Stands for an action without an animation.
 * HOW: Does nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartNothing(void)
{
}

/*
 * @routine C1:475B BattleGfxStartItem
 * WHAT IT DOES: Begins the animation of using an item.
 * HOW: As a tech, by the item's number counted from the first item that can be used up.
 * WAITS: for the loading.
 * Entry: A's high byte. Exit: nothing.
 */
void BattleGfxStartItem(u16 a)
{
    u16 at = look_place(W(HI(a), rd8(shown_action_number) - FIRST_ITEM));

    take_look(item_looks + at);
    wr8(look_layer_effect, rd8(item_looks + 6 + at));
    start_parts(party_animation_bank, find_parts(effect_layout_pointers, item_colour_list_pointers,
        party_tech_frame_pointers, item_script_pointers));
}

/*
 * @routine C1:4833 BattleGfxLoadAction
 * WHAT IT DOES: Loads what the animation shows: the pictures of its sprites, its effect on the layers
 * behind, the frames, and how each picture is put together from sprites.
 * HOW: A piece at a time, with a frame's display work between, so that the battle goes on moving. The
 * layouts are packed; they are unpacked to the working buffer, ended with two zeros, and turned into
 * sprites by eight calls, which make room for 32 of them. Sixteen more, of a single sprite each, are
 * the same for every action and follow behind. The effect on the layers is left out for the second set
 * of scripts, except for one act.
 * WAITS: at least twelve frames.
 * Entry: A's high byte. Exit: nothing.
 */
void BattleGfxLoadAction(u16 a)
{
    u16 high, end, from;
    u8 effect;

    high = BattleGfxFourSpriteSetsEntry(W(HI(a), rd8(look_pictures)));
    high = BattleGfxTwoSpriteSetsEntry(W(HI(high), rd8(look_pictures_2)));
    BattleGfxWaitFrame();
    if (rd8(shown_action_number) == TECH_OWN_LAYER || rd8(action_script_flags) == 0) {
        effect = rd8(look_layer_effect);
        if (effect != NONE) {
            high = BattleGfxScreenEffectEntry(W(HI(high), effect));
        }
    }
    BattleGfxWaitFrame();
    (void)BattleGfxMenuAndEffectStep(high);
    high = BattleGfxFindFrameLists();
    BattleGfxWaitFrame();
    high = BattleGfxMenuAndEffectStep(high);

    wr16(unpack_source, rd16(look_layouts_pointer));
    wr8(unpack_source_bank, BANK(weapon_layout_pointers));
    wr16(unpack_target, PTR(effect_tile_buffer));
    wr8(unpack_target_bank, BANK(effect_tile_buffer));
    SystemUnpackDataEntry();
    end = rd16(unpacked_size);
    wr8(effect_tile_buffer + end, 0);
    wr8(effect_tile_buffer + 1 + end, 0);
    BattleGfxWaitFrame();
    (void)BattleGfxMenuAndEffectStep(high);

    wr16(layout_number, 0);
    wr16(layout_from, 0);
    high = 0;
    for (int i = 0; i < 8; i++) {
        high = BattleGfxBuildLayouts(high);
    }

    from = 0;
    wr16(gfx_work_1, 0);
    do {
        u16 to = BattleGfxTimes8(rd8(gfx_work_1));

        wr8(single_sprite_layouts + to, 0);
        wr8(single_sprite_layouts + 1 + to, 0);
        wr8(single_sprite_layouts + 2 + to, rd8(single_sprite_records + from));
        effect = rd8(single_sprite_records + 1 + from);
        wr8(single_sprite_layouts + 3 + to, effect | rd8(sprite_priority_bits));
        wr8(layout_sprite_counts + 32 + rd16(gfx_work_1), 1);
        from = (u16)(from + 6);
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != 16);
}

/*
 * @routine C1:48EC BattleGfxFindFrameLists
 * WHAT IT DOES: Finds the sixteen lists of frames that an animation's sprites can play.
 * HOW: The lists follow one another, four bytes a step. The top three bits of a step are marks: one
 * ends the list, one ends it and lets it start over, and one stands in the middle of a list. Kept are
 * where each list begins and the number of the step with the middle mark, or 0.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte zero.
 */
u16 BattleGfxFindFrameLists(void)
{
    u16 at = rd16(look_frames_pointer);

    wr16(frame_lists, at);
    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    for (;;) {
        u8 mark = rd8(party_animation_bank + at) & 0xE0;

        if (mark != 0) {
            if (!(mark & 0x80)) {
                if (mark & 0x40) {
                    at = (u16)(at + 4);
                    inc8(gfx_work_1);
                    mark = rd8(gfx_work_2);
                    wr8(frame_list_marks + mark, rd8(gfx_work_1));
                    wr8(gfx_work_1, 0);
                    continue;
                }
                wr8(frame_list_marks + rd8(gfx_work_2), 0);
            }
            at = (u16)(at + 4);
            inc8(gfx_work_2);
            mark = rd8(gfx_work_2);
            if (mark == 16) {
                return 0;
            }
            wr16(frame_lists + (u8)(mark << 1), at);
            wr8(gfx_work_1, 0);
        }
        at = (u16)(at + 4);
        inc8(gfx_work_1);
    }
}

/*
 * @routine C1:4943 BattleGfxBuildLayouts
 * WHAT IT DOES: Turns up to four of the unpacked layouts into lists of sprites.
 * HOW: A layout begins with a byte whose low half is the number of rows; then comes a byte for each
 * row whose eight bits say where in the row a sprite is, then a word for each sprite, its tile and
 * attributes. Every sprite becomes four bytes: across, down, tile, attributes with the battle's
 * priority bits. A first byte of 0 ends the layouts.
 * WAITS: one frame.
 * Entry: A's high byte. Exit: A's high byte zero.
 */
u16 BattleGfxBuildLayouts(u16 a)
{
    BattleGfxWaitFrame();
    (void)BattleGfxMenuAndEffectStep(a);
    wr8(gfx_work_10, 0);
    do {
        u16 from, to;
        u8 value;

        from = (u16)(rd16(layout_number) << 1);
        wr16(gfx_work_3, rd16(layout_offsets + from));
        wr8(layout_sprite_counts + rd16(layout_number), 0);
        from = rd16(layout_from);
        value = rd8(effect_tile_buffer + from);
        if (value == 0) {
            return 0;
        }
        wr8(gfx_work_1 + 1, value & 0x0F);
        wr8(gfx_work_2, value & 0x0F);
        wr8(gfx_work_1, rd8(effect_tile_buffer + from) >> 4);
        from++;
        to = 0;
        do {
            wr8(layout_rows + to, rd8(effect_tile_buffer + from));
            from++;
            to++;
        } while (dec8(gfx_work_2) != 0);
        wr16(layout_from, from);

        wr16(gfx_work_2, 0);
        do {
            wr16(gfx_work_4, 0);
            do {
                u16 row = rd16(gfx_work_2);

                value = rd8(layout_rows + row);
                wr8(layout_rows + row, (u8)(value << 1));
                if (value & 0x80) {
                    from = rd16(layout_from);
                    to = rd16(gfx_work_3);
                    wr8(effect_layouts + 2 + to, rd8(effect_tile_buffer + from));
                    value = rd8(effect_tile_buffer + 1 + from);
                    wr8(effect_layouts + 3 + to, value | rd8(sprite_priority_bits));
                    wr8(effect_layouts + 1 + to, rd8(layout_cells + rd16(gfx_work_2)));
                    wr8(effect_layouts + to, rd8(layout_cells + rd16(gfx_work_4)));
                    wr16(layout_from, (u16)(rd16(layout_from) + 2));
                    wr16(gfx_work_3, (u16)(to + 4));
                    inc8(layout_sprite_counts + rd16(layout_number));
                }
                inc8(gfx_work_4);
            } while (rd8(gfx_work_4) != 8);
            inc8(gfx_work_2);
        } while (dec8(gfx_work_1 + 1) != 0);
        wr16(layout_from, (u16)(rd16(layout_from) + 2));
        inc8(layout_number);
        inc8(gfx_work_10);
    } while (rd8(gfx_work_10) != 4);
    return 0;
}
