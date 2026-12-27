/* From the map into a battle: who takes part, where everybody stands on the screen, and what else the
   battle program is told. Battles are fought where the enemies are met, on the map's own picture. */
#include "ct.h"

enum {
    NOBODY = 0x80,
    TYPE_ENEMY = 5,
    TYPE_ENEMY_2 = 6,        /* an enemy of the other kind: it carries a flag into the battle */
    SCREEN_COLUMNS = 15,     /* first column too far right, in map tiles */
    SCREEN_ROWS = 14,
    CANDIDATES = 12,
    CHOSEN = 6,
    ENEMY_SLOTS = 8,
    ENEMY_BYTES = 12,
    VIEW_ROWS = 16,
    VIEW_COLUMNS = 16
};

/* One place's byte less another's. */
static u8 difference(u32 place, u32 taken)
{
    u8 value = rd8(place);

    return (u8)(value - rd8(taken));
}

/*
 * @routine C0:024C FieldPrepareBattle
 * WHAT IT DOES: Gets the field ready for the battle a script has asked for, or finds that there is nobody
 * to fight.
 * HOW: Looks for the enemies on the screen. With none the battle is skipped and the followers are
 * gathered again. Otherwise an open window is closed, the battle is told the positions and the map, the
 * field's work RAM is put aside, and the leader's tile and facing are kept.
 * WAITS: only where there is no enemy: for the vertical blank of one frame.
 * Entry: nothing. Exit: true when there is no battle.
 */
bool FieldPrepareBattle(void)
{
    u16 leader;

    FieldFindEnemies();
    if (rd8(enemies_near) & 0x80) {
        FieldGatherParty();
        return true;
    }
    if (rd8(dialogue_step) != 0) {
        wr8(dialogue_step, 0);
        wr8(dialogue_window_place, 0);
        wr8(dialogue_window_open_lines, 0);
    }
    FieldTellBattle();
    FieldKeepMemory();
    leader = rd16(leader_object);
    wr8(arrival_column, rd8(object_map_column + leader));
    wr8(arrival_row, rd8(object_map_row + leader));
    wr8(entry_facing, rd8(object_facing + leader));
    return false;
}

/*
 * @routine C0:038F FieldTellBattle
 * WHAT IT DOES: Writes down everything the battle program has to know about the map and those on it.
 * HOW: Four parts: the ground, the party, the enemies, the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTellBattle(void)
{
    FieldTellBattleGround();
    FieldTellBattleParty();
    FieldTellBattleEnemies();
    FieldTellBattlePicture();
}

/* Sixteen rows of sixteen tiles out of a map plane 256 tiles wide. */
static void copy_ground(u16 from, u16 to)
{
    wr16(field_scratch_word, VIEW_ROWS - 1);
    for (;;) {
        move_up(AT(0x7E, to), AT(0x7E, from), VIEW_COLUMNS);
        to = (u16)(to + VIEW_COLUMNS);
        if (rd16(field_scratch_word) == 0) {
            break;
        }
        dec16(field_scratch_word);
        from = (u16)(from + 0x0100);
    }
}

/*
 * @routine C0:039B FieldTellBattleGround
 * WHAT IT DOES: Gives the battle the ground of the part of the map on the screen, and keeps the palettes.
 * HOW: From the view's corner, in map tiles, 16 rows of 16 are copied out of each of two planes of the
 * map's properties. The palette copy, 512 bytes, is copied behind itself.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTellBattleGround(void)
{
    u8 column, row;

    column = (u8)(rd8(view_left) >> 1);
    wr8(field_scratch_count, column & rd8(layer1_column_mask));
    row = (u8)(rd8(view_top) >> 1);
    row &= rd8(layer1_row_mask);
    wr8(field_scratch_row, row);
    column = rd8(field_scratch_count);
    copy_ground((u16)(W(row, column) + PTR(map_properties)), PTR(battle_square_walls));

    row = rd8(field_scratch_row);
    column = rd8(field_scratch_count);
    copy_ground((u16)(W(row, column) + PTR(map_properties_second)), PTR(battle_square_walls + 256));

    move_up(shown_palettes, screen_palettes, 0x0200);
}

/* One of the party: where he stands on the screen, and his picture's frame. */
static void tell_party_member(u32 slot, u32 record)
{
    u8 object = rd8(slot);
    u8 flags;

    if (object & 0x80) {
        return;
    }
    wr8(record, difference(object_map_column + object, field_scratch_count));
    wr8(record + 2, rd8(object_screen_x + object) & 0x0F);
    wr8(record + 1, difference(object_map_row + object, field_scratch_row));
    wr8(record + 3, rd8(object_screen_y + object) & 0x0F);
    wr8(record + 4, rd8(object_pose + object));
    flags = (u8)((rd8(battle_setup_flags) & 0x10) | 0x20);
    wr8(object_upper_depth + object, flags);
    wr8(object_lower_depth + object, flags);
}

/*
 * @routine C0:041A FieldTellBattleParty
 * WHAT IT DOES: Gives the battle the places of the party's one to three members on the screen.
 * HOW: Five bytes each: tile column and row from the view's corner, the pixels inside the tile, and the
 * frame. The sprite attributes of each are set to those of a battle, with one bit out of the battle's
 * flags.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTellBattleParty(void)
{
    wr8(field_scratch_count, (u8)(rd8(view_left) >> 1));
    wr8(field_scratch_row, (u8)(rd8(view_top) >> 1));
    tell_party_member(leader_object, battle_party_places);
    tell_party_member(second_member_object, battle_party_places + 5);
    tell_party_member(third_member_object, battle_party_places + 10);
}

/*
 * @routine C0:04ED FieldTellBattleEnemies
 * WHAT IT DOES: Gives the battle the enemies found on the screen, six at most.
 * HOW: First the eight enemy slots of the battle and the list of their objects are made empty, then each
 * object found is entered.
 * WAITS: no.
 * Entry: the list of objects found, in work RAM. Exit: nothing.
 */
void FieldTellBattleEnemies(void)
{
    wr8(way_from_column, (u8)(rd8(view_left) >> 1));
    wr8(way_from_row, (u8)(rd8(view_top) >> 1));
    for (u16 slot = 0; slot < ENEMY_SLOTS; slot++) {
        wr16(battle_enemy_records + 5 + slot * ENEMY_BYTES, 0xFFFF);
    }
    wr16(battle_slot_objects, 0xFFFF);
    wr16(battle_slot_objects + 2, 0xFFFF);
    wr16(battle_slot_objects + 4, 0xFFFF);
    wr16(battle_slot_objects + 6, 0xFFFF);
    for (u16 i = 0; i < CHOSEN; i++) {
        u8 object = rd8(enemies_near + i);
        if (object & 0x80) {
            break;
        }
        FieldTellBattleEnemy(object);
    }
}

/*
 * @routine C0:0557 FieldTellBattleEnemy
 * WHAT IT DOES: Enters one enemy into the battle's list: place, kind, picture and palette.
 * HOW: The object's place in sprite memory says which of the battle's slots is its own, 12 bytes each; an
 * object past the last of those places is left out. The object is noted under its slot, so that it can be
 * found after the battle. For an object with the top bit of its battle flags set, a palette is found
 * first.
 * WAITS: no.
 * Entry: a: the object. Exit: nothing.
 */
void FieldTellBattleEnemy(u8 a)
{
    enum { FIRST_BEYOND = 0xC0, FLAG_2 = 0x40 };
    u8 object = a;
    u8 vram = rd8(object_first_tile + object);
    u8 slot, column, record, layers, flags;
    bool second_kind;

    if (vram >= FIRST_BEYOND) {
        return;
    }
    vram = (u8)(vram >> 3);
    wr8(field_scratch_word, (u8)((vram >> 1) - 4));
    slot = (u8)((vram & 1) + rd8(field_scratch_word));
    wr8(WRMPYA, slot);
    wr8(DP(battle_slot_objects, slot), object);
    wr8(WRMPYB, ENEMY_BYTES);
    column = difference(object_map_column + object, way_from_column);
    record = rd8(RDMPYL);
    wr8(battle_enemy_records + record, column);
    wr8(battle_enemy_records + 2 + record, rd8(object_screen_x + object) & 0x0F);
    wr8(battle_enemy_records + 1 + record, difference(object_map_row + object, way_from_row));
    wr8(battle_enemy_records + 3 + record, rd8(object_screen_y + object) & 0x0F);
    wr8(battle_enemy_records + 5 + record, rd8(object_kind + object));
    wr8(battle_enemy_records + 6 + record, 0);
    second_kind = rd8(object_type + object) == TYPE_ENEMY_2;
    layers = rd8(object_size + object) & 3;
    wr8(field_scratch_word, layers);
    wr8(direction_or_pose_wanted, second_kind ? layers | FLAG_2 : layers);
    flags = rd8(object_drawing_state + object) & 0x80;
    flags |= rd8(direction_or_pose_wanted);
    wr8(battle_enemy_records + 7 + record, flags);
    if ((rd8(field_scratch_word) & 7) < 3) {
        wr8(battle_enemy_records + 4 + record, rd8(object_pose + object));
    } else {
        wr8(battle_enemy_records + 4 + record, 0);
    }
    if (rd8(object_drawing_state + object) & 0x80) {
        wr8(current_object, object);
        (void)ObjectFindEnemyPalette(0);
    }
    wr8(battle_enemy_records + 8 + record, (u8)(rd8(object_palette + object) >> 1));
    wr8(battle_enemy_records + 11 + record, rd8(object_tiles_bank + object));
    wr8(battle_enemy_records + 10 + record, rd8(object_tiles_address + 1 + object));
    wr8(battle_enemy_records + 9 + record, rd8(object_tiles_address + object));
}

/*
 * @routine C0:0617 FieldFindEnemies
 * WHAT IT DOES: Finds the enemies near enough to fight: those standing on the screen.
 * HOW: Goes through the place's objects from the last down to the second; the first is the place itself.
 * An object counts if it is shown or marked for battle, is of one of the two enemy types, and stands in
 * columns 1 to 14 and rows 1 to 13 of the view. The list ends with $80; 12 fit, and then the end mark
 * falls on the byte behind.
 * WAITS: no.
 * Entry: nothing. Exit: the list, in work RAM.
 */
void FieldFindEnemies(void)
{
    u8 found = 0;
    u8 object;

    wr8(field_scratch_count, (u8)(rd8(view_left) >> 1));
    wr8(field_scratch_row, (u8)(rd8(view_top) >> 1));
    object = (u8)(rd8(script_object_count) << 1);
    do {
        if (rd8(object_drawing_state + object) & 0x80 || rd8(object_on_screen + object) != 0) {
            u8 type = rd8(object_type + object);
            if (type == TYPE_ENEMY || type == TYPE_ENEMY_2) {
                u8 away = difference(object_map_column + object, field_scratch_count);
                if (away != 0 && away < SCREEN_COLUMNS) {
                    away = difference(object_map_row + object, field_scratch_row);
                    if (away != 0 && away < SCREEN_ROWS) {
                        wr8(enemies_near + found, object);
                        found++;
                        if (found == CANDIDATES) {
                            break;
                        }
                    }
                }
            }
        }
        object = (u8)(object - 2);
    } while (object != 0);
    wr8(enemies_near + found, NOBODY);
}

/* The number of a layer's tile map as the registers want it, from its address and its size. */
static void tell_tile_map(u32 to, u32 address, u32 size)
{
    u8 value = rd8(address);

    wr8(to, value | rd8(size));
}

/*
 * @routine C0:066D FieldTellBattlePicture
 * WHAT IT DOES: Gives the battle the picture's settings, so that the map looks the same behind it.
 * HOW: Writes the bytes the battle puts into the registers: where the three layers' tile maps lie, which
 * layers are shown and how they are blended, the fixed colour, the background mode, and the six scroll
 * positions, those twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTellBattlePicture(void)
{
    tell_tile_map(battle_map_addresses, bg1_map_page, bg1_map_size);
    tell_tile_map(battle_map_addresses + 1, bg2_map_page, bg2_map_size);
    tell_tile_map(battle_map_addresses + 2, bg3_map_page, bg3_map_size);
    wr8(battle_map_addresses + 3, 0);
    wr8(battle_main_layers, rd8(map_main_layers));
    wr8(battle_sub_layers, rd8(map_sub_layers));
    wr8(battle_main_cut, 0);
    wr8(battle_sub_cut, 0);
    wr8(battle_mixing_window, 0x02);
    wr8(battle_mixing_layers, rd8(place_colour_mixing));
    wr8(battle_fixed_colour, rd8(field_fixed_colour));
    wr8(battle_mosaic_start, 0);
    wr8(battle_background_mode, 0x09);
    wr8(battle_picture_spare, 0);
    for (u16 i = 0; i < 12; i += 2) {
        u16 scroll = rd16(bg1_scroll_across + i);
        wr16(battle_scroll_start + i, scroll);
        wr16(battle_scroll_home + i, scroll);
    }
}

/*
 * @routine C0:0AFF FieldBattleLineTables
 * WHAT IT DOES: Builds the field's line tables for the battle program, which goes on with the field's
 * picture.
 * HOW: Both of the two buffers are built, with a flag up that tells the tables' routines of the battle.
 * Then the channels are set to them.
 * WAITS: no.
 * Entry: nothing. Exit: the HDMA channels to turn on.
 */
u8 FieldBattleLineTables(void)
{
    set8(line_table_state, 0x80);
    FieldBuildLineTables();
    FieldBuildLineTables();
    clear8(line_table_state, 0x80);
    FieldSetLineChannels();
    return rd8(line_effect_channels);
}
