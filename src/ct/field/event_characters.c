/* Event commands that make an object into somebody: one of the party's characters, a person, or an enemy.
   They fetch what the object looks like from the character tables. */
#include "ct.h"

/* What an object is. The first three are the party's places; with the top bit set it is out of play. */
enum {
    TYPE_LEADER,
    TYPE_SECOND,
    TYPE_THIRD,
    TYPE_NOT_WITH_US,           /* a character of the party's seven who is not in it now */
    TYPE_PERSON,
    TYPE_ENEMY,
    TYPE_ENEMY_APART,           /* an enemy whose place byte has the top bit set */
    OUT_OF_PLAY = 0x80
};

enum { CHARACTERS = 7, NOBODY = 0x80 };

enum { CHARACTER_RECORD = 5, PERSON_RECORD = 5, ENEMY_RECORD = 10 };

/* The fields of a record. */
enum { LOOK_GRAPHICS, LOOK_TILES, LOOK_PALETTE, LOOK_ANIMATION, LOOK_FLAGS };

enum {
    PALETTE_BYTES = 24,
    GRAPHICS_IN_RAM = 0x7F,     /* the bank unpacked graphics lie in */
    GRAPHICS_LIMIT = 0x8000,    /* they start in the bank's upper half; the end wraps past 0 */
    ERROR_TOO_MUCH_GRAPHICS = 0x7C1F,
    FIRST_BIG_ENEMY = 0xF8,     /* enemies from this number on are drawn from the ROM */
    IN_FRONT = 0x2020           /* the priority of the sprite's two halves */
};

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

static struct r_x16_y8_c result(u16 at, u8 last_y, bool more)
{
    return (struct r_x16_y8_c){ at, last_y, more };
}

/* The offset of a three-byte entry in a table. */
static u16 entry_of_three(u8 number)
{
    u16 offset;

    wr16(field_scratch_word, number);
    offset = (u16)(number + rd16(field_scratch_word));
    return (u16)(offset + rd16(field_scratch_word));
}

/*
 * Fills in all of an object's looks but its graphics. The record's offset is waiting in the multiplier. The
 * number of animation frames comes from the distance of two pointers, which are four bytes each apart.
 * Hands back what is left in Y.
 */
static u16 load_looks(u32 records)
{
    u16 record = rd16(RDMPYL);
    u16 object, entry, end, begin;
    u8 value;

    wr16(looks_record_at, record);
    entry = entry_of_three(rd8(records + LOOK_TILES + record));
    begin = rd16(rd24(figure_layouts_list_at) + entry);
    object = rd16(current_object);
    wr16(object_poses_address + object, begin);
    entry = (u16)(entry + 2);
    wr8(object_poses_bank + object, rd8(rd24(figure_layouts_list_at) + entry));

    record = rd16(looks_record_at);
    wr8(WRMPYA, rd8(records + LOOK_PALETTE + record));
    wr8(WRMPYB, PALETTE_BYTES);
    begin = rd16(RDMPYL);
    object = rd16(current_object);
    wr16(object_colours_address + object, begin);

    record = rd16(looks_record_at);
    entry = rd8(records + LOOK_ANIMATION + record);
    entry = (u16)(entry * 2 + 2);
    end = rd16(rd24(figure_movements_list_at) + entry);
    entry = (u16)(entry - 2);
    begin = rd16(rd24(figure_movements_list_at) + entry);
    object = rd16(current_object);
    wr16(object_facing_list_size + object, (u16)(end - begin) >> 2);
    wr16(object_pose_lists + object, rd16(rd24(figure_movements_list_at) + entry));
    wr16(object_pose_times + object, rd16(rd24(figure_durations_list_at) + entry));

    record = rd16(looks_record_at);
    value = rd8(records + LOOK_FLAGS + record);
    object = rd16(current_object);
    wr8(object_size + object, value);
    return entry;
}

/* Kept beside the party's list: the object that has each of the seven characters. */
static struct r_x16_y8_c note_character(u32 place, u8 character, u16 command)
{
    wr8(place, rd8(current_object));
    return EventLoadCharacterNumber(character, command);
}

/*
 * @routine C0:41E4 EventLoadCharacter0
 * WHAT IT DOES: Event command $57: the object is the first of the party's seven characters, if that one
 * is in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter0(u16 y)
{
    return note_character(character_objects, 0, y);
}

/*
 * @routine C0:41EC EventLoadCharacter1
 * WHAT IT DOES: Event command $5C: the object is the second of the party's seven characters, if that one
 * is in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter1(u16 y)
{
    return note_character(character_objects + 1, 1, y);
}

/*
 * @routine C0:41F4 EventLoadCharacter2
 * WHAT IT DOES: Event command $62: the object is the third of the party's seven characters, if that one
 * is in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter2(u16 y)
{
    return note_character(character_objects + 2, 2, y);
}

/*
 * @routine C0:41FC EventLoadCharacter4
 * WHAT IT DOES: Event command $68: the object is the fifth of the party's seven characters, if that one
 * is in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter4(u16 y)
{
    return note_character(character_objects + 4, 4, y);
}

/*
 * @routine C0:4204 EventLoadCharacter3
 * WHAT IT DOES: Event command $6A: the object is the fourth of the party's seven characters, if that one
 * is in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter3(u16 y)
{
    return note_character(character_objects + 3, 3, y);
}

/*
 * @routine C0:420C EventLoadCharacter5
 * WHAT IT DOES: Event command $6C: the object is the sixth of the party's seven characters, if that one
 * is in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter5(u16 y)
{
    return note_character(character_objects + 5, 5, y);
}

/*
 * @routine C0:4214 EventLoadCharacter6
 * WHAT IT DOES: Event command $6D: the object is the last of the party's seven characters, if that one is
 * in the party.
 * HOW: Notes the object with the character and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter6(u16 y)
{
    return note_character(character_objects + 6, 6, y);
}

/*
 * @routine C0:421A EventLoadCharacterNumber
 * WHAT IT DOES: The common part of the seven commands that each name one character.
 * HOW: Keeps the number where the next part looks for it.
 * WAITS: no.
 * Entry: a = the character, y = the command's last byte. Exit: x = the next command, y = its low byte,
 * carry set.
 */
struct r_x16_y8_c EventLoadCharacterNumber(u8 a, u16 y)
{
    wr8(field_scratch_word, a);
    return EventPlaceCharacter(y);
}

/*
 * @routine C0:421E EventLoadCharacter
 * WHAT IT DOES: Event command $80: the object is the character whose number is in the command, if that
 * one is in the party.
 * HOW: Notes the object with the character, if it is one of the seven, and goes on to the common part.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacter(u16 y)
{
    u8 character = operand(y, 1);

    wr8(field_scratch_word, character);
    if (character < CHARACTERS) {
        wr8(character_objects + character, rd8(current_object));
    }
    return EventPlaceCharacter((u16)(y + 1));
}

/* The object takes a place in the party. Hands back where the script goes on. */
static u16 take_party_place(u8 type, u32 place, u16 last_byte)
{
    u16 object = rd16(current_object);
    u8 character;

    wr8(object_type + object, type);
    wr8(object_move_switches + object, 0);
    wr8(object_drawing_state + object, 1);
    wr8(object_solidity + object, 1);
    character = rd8(field_scratch_word);
    wr8(object_kind + object, character);
    wr16(place, object);
    return EventLoadCharacterLooks(character, last_byte).y;
}

/* The tile where the party came in. */
static void set_entrance_tile(u16 object)
{
    wr8(object_map_column + object, rd8(arrival_column));
    wr8(object_map_row + object, rd8(arrival_row));
}

/* The way it faces there, and where in the tile it stands: two bits move it by half a tile. */
static void set_entrance_facing(u16 object)
{
    wr8(object_facing + object, rd8(entry_facing) & 0x03);
    wr8(object_map_y + object, (rd8(entry_facing) & 0x08) ? 0x7F : 0xFF);
    wr8(object_map_x + object, (rd8(entry_facing) & 0x04) ? 0x00 : 0x80);
}

/* What the object has in video memory and in the list of sprites, and that it is ready to go. */
static void set_sprite_room(u16 object, u16 sprites, u16 tiles)
{
    u8 state;

    wr16(object_first_tile + object, sprites);
    wr16(object_sprite_list + object, tiles);
    state = rd8(object_script_delay + object) & 0x80;
    wr8(object_script_delay + object, state | 0x01);
}

/* A place that followers take: beside the leader if there is one already, else where the party came in. */
static struct r_x16_y8_c load_follower(u8 type, u32 place, u32 owner, u16 sprites, u16 tiles, u16 last_byte)
{
    u16 next = take_party_place(type, place, last_byte);
    u16 object = rd16(current_object);
    u8 leader, facing;
    u16 position;

    if (rd8(party_placed_flag) != 0) {
        wr8(party_placed_flag, 2);
        wr8(object_pose_ticks + object, 0);
    }
    wr16(owner, object);
    set_sprite_room(object, sprites, tiles);
    wr8(trail_leader_place, 0);
    wr8(trail_second_place, 0);
    wr8(trail_third_place, 0);
    leader = rd8(leader_object);
    if (leader & NOBODY) {
        set_entrance_tile(object);
        set_entrance_facing(object);
        return result(next, LO(next), true);
    }
    position = rd16(object_map_x + leader);
    wr16(object_map_x + rd16(place), position);
    position = rd16(object_map_y + rd16(leader_object));
    object = rd16(place);
    wr16(object_map_y + object, position);
    wr16(object_step_x + object, 0);
    facing = rd8(object_facing + rd16(leader_object));
    wr8(object_facing + rd16(place), facing);
    return result(next, LO(next), true);
}

/*
 * @routine C0:426A EventPlaceCharacter
 * WHAT IT DOES: Makes the object the leader or a follower, if its character is in the party, and else
 * takes it out of play.
 * HOW: The character's place in the party's list decides. The leader is put on the tile where the party
 * came in, with its half tile and facing. A follower gets the leader's position and facing, and the
 * followers' trail begins anew. If the followers were to be set up anew since somebody joined, that
 * request goes one step on.
 * WAITS: no.
 * Entry: the character's number in the scratch byte, y = the command's last byte. Exit: x = the next
 * command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventPlaceCharacter(u16 y)
{
    u8 character = rd8(field_scratch_word);
    u16 object, next;

    if (character == rd8(party_members)) {
        next = take_party_place(TYPE_LEADER, leader_object, y);
        object = rd16(current_object);
        set_entrance_tile(object);
        wr16(sprite_slot_neighbour, object);
        set_sprite_room(object, 0x0008, 0x0000);
        set_entrance_facing(object);
        return result(next, LO(next), true);
    }
    if (character == rd8(party_members + 1)) {
        return load_follower(TYPE_SECOND, second_member_object, sprite_slot_owners + 2, 0x0020, 0x0020, y);
    }
    if (character == rd8(party_members + 2)) {
        return load_follower(TYPE_THIRD, third_member_object, sprite_slot_owners + 3, 0x0028, 0x0040, y);
    }
    object = rd16(current_object);
    wr8(object_type + object, OUT_OF_PLAY);
    wr8(object_kind + object, rd8(field_scratch_word));
    return result((u16)(y + 1), LO(y), true);
}

/*
 * @routine C0:4476 EventLoadCharacterApart
 * WHAT IT DOES: Event command $81: the object is one of the party's seven characters, whether in the
 * party or not, but acts apart from it.
 * HOW: Sets the type for that and fetches the looks.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
 */
struct r_x16_y8_c EventLoadCharacterApart(u16 y)
{
    u16 object = rd16(current_object);
    struct r_x16_y16_c next;
    u8 character;

    wr8(object_type + object, TYPE_NOT_WITH_US);
    wr8(object_solidity + object, 1);
    character = operand(y, 1);
    object = rd16(current_object);
    wr8(object_kind + object, character);
    next = EventLoadCharacterLooks(character, (u16)(y + 1));
    return result(next.x, LO(next.y), next.c);
}

/*
 * @routine C0:448D EventLoadCharacterLooks
 * WHAT IT DOES: Fetches what one of the party's characters looks like: graphics, palette, tiles and
 * animations.
 * HOW: The character's record has five numbers, each for a table of its own. The graphics stay in the
 * ROM. The object starts with its first animation, facing down, in front of the same layers with both
 * halves.
 * WAITS: no.
 * Entry: a = the character, y = the command's last byte. Exit: x and y = the next command, carry set.
 */
struct r_x16_y16_c EventLoadCharacterLooks(u8 a, u16 y)
{
    u16 record, object, entry, graphics;

    wr8(WRMPYA, a);
    wr8(WRMPYB, CHARACTER_RECORD);
    wr16(script_position_kept, (u16)(y + 1));
    (void)load_looks(character_looks);

    record = rd16(looks_record_at);
    entry = entry_of_three(rd8(character_looks + LOOK_GRAPHICS + record));
    graphics = rd16(rd24(figure_tiles_list_at) + entry);
    object = rd16(current_object);
    wr16(object_tiles_address + object, graphics);
    entry = (u16)(entry + 2);
    wr8(object_tiles_bank + object, rd8(rd24(figure_tiles_list_at) + entry));
    wr16(object_upper_depth + object, IN_FRONT);
    wr8(object_animation + object, 0);
    wr8(object_animation_step + object, 0);
    wr8(object_facing + object, 1);
    y = rd16(script_position_kept);
    return (struct r_x16_y16_c){ y, y, true };
}

/*
 * @routine C0:4557 EventBeginLoading
 * WHAT IT DOES: The beginning that the commands for people and for enemies share.
 * HOW: Sets the object's type and number, gives the number to the multiplier for the record to come, and
 * sets the graphics to where the next unpacked ones will lie. The object starts with its first animation,
 * facing down.
 * WAITS: no.
 * Entry: a = the type, y = the command. Exit: the place after the command's number.
 */
u16 EventBeginLoading(u8 a, u16 y)
{
    u16 object = rd16(current_object);
    u8 number;

    wr8(object_type + object, a);
    number = operand(y, 1);
    object = rd16(current_object);
    wr8(object_kind + object, number);
    wr8(WRMPYA, number);
    wr16(object_tiles_address + object, rd16(enemy_tiles_free_place));
    wr16(object_upper_depth + object, IN_FRONT);
    wr8(object_tiles_bank + object, GRAPHICS_IN_RAM);
    wr8(object_facing + object, 1);
    wr8(object_animation + object, 0);
    wr8(object_animation_step + object, 0);
    return (u16)(y + 2);
}

/* The second factor for the record, the place to go on, and that the object can be walked into. */
static void choose_record(u8 record_size, u16 next)
{
    u16 object;

    wr8(WRMPYB, record_size);
    wr16(script_position_kept, next);
    object = rd16(current_object);
    wr8(object_solidity + object, 1);
}

/* The object uses the graphics another one had unpacked already. */
static void share_graphics(u8 other)
{
    u16 graphics = rd16(object_tiles_address + other);

    wr16(object_tiles_address + rd16(current_object), graphics);
}

/* The graphics of the first two people are noted in records of their own, those of all others in a third
   one. */
static void note_graphics(void)
{
    u8 count = rd8(enemy_tiles_loaded);
    u16 graphics;

    if ((u8)(count - 1) & 0x80) {
        graphics = rd16(enemy_tiles_free_place);
        wr16(battle_enemy_records + 9, graphics);
    } else if (count == 1) {
        graphics = rd16(enemy_tiles_free_place);
        wr16(battle_enemy_records + 21, graphics);
    } else {
        graphics = rd16(enemy_tiles_free_place);
        wr16(battle_enemy_records + 33, graphics);
    }
}

/* Tells the unpacker the packed graphics' address and where they go. Hands back the entry's offset. */
static u16 point_unpacker(void)
{
    u16 entry = entry_of_three(rd8(field_scratch_place_2));

    wr16(unpack_source, rd16(rd24(figure_tiles_list_at) + entry));
    wr16(unpack_target, rd16(enemy_tiles_free_place));
    return entry;
}

/* Unpacks them and moves the end on. False if they went past the end of the bank. Hands on what is left in
   Y. */
static bool unpack_graphics(u16 entry, u8 *last_y)
{
    u16 end;

    entry = (u16)(entry + 2);
    wr8(unpack_source_bank, rd8(rd24(figure_tiles_list_at) + entry));
    wr8(unpack_target_bank, GRAPHICS_IN_RAM);
    SystemUnpackDataEntry();
    end = rd16(unpacked_size);
    end = (u16)(end + rd16(enemy_tiles_free_place));
    wr16(enemy_tiles_free_place, end);
    *last_y = LO(entry);
    return end >= GRAPHICS_LIMIT;
}

/*
 * @routine C0:4590 EventLoadPerson
 * WHAT IT DOES: Event command $82: the object is a person or a thing out of the table of those who are
 * not enemies.
 * HOW: Fetches the looks by the record. If an object of this place uses the same graphics they are
 * shared, else they are unpacked behind those of the others. Too much graphics for a place brings up the
 * error screen.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it, carry set.
 */
struct r_x16_y8_c EventLoadPerson(u16 y)
{
    struct r_a8_c shared;
    u16 record;
    u8 last_y;

    y = EventBeginLoading(TYPE_PERSON, y);
    choose_record(PERSON_RECORD, y);
    last_y = LO(load_looks(person_looks));
    record = rd16(looks_record_at);
    wr8(field_scratch_place_2, rd8(person_looks + LOOK_GRAPHICS + record));
    shared = EventFindEnemyGraphics();
    if (shared.c) {
        share_graphics(shared.a);
        note_graphics();
    } else {
        u16 entry = point_unpacker();

        note_graphics();
        if (!unpack_graphics(entry, &last_y)) {
            FieldErrorScreen(ERROR_TOO_MUCH_GRAPHICS);
            return result(y, last_y, true);
        }
    }
    inc8(enemy_tiles_loaded);
    return result(rd16(script_position_kept), last_y, true);
}

/*
 * @routine C0:46DF EventLoadEnemy
 * WHAT IT DOES: Event command $83: the object is an enemy, with a place of its own among the sprites.
 * HOW: Fetches the looks like the command for people, from records of ten bytes; enemies from $F8 on take
 * their graphics straight from the ROM. The command's third byte is the enemy's place in battle: it
 * decides which tiles in video memory and which entries in the list of sprites are the object's. With its
 * top bit set the enemy gets a type of its own. An enemy whose record has both low flag bits set needs
 * one more step to be set up.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it, carry set.
 */
struct r_x16_y8_c EventLoadEnemy(u16 y)
{
    u16 record, object, entry, sprites;
    u8 last_y, number, place, small_object, tiles;
    bool very_large;

    y = EventBeginLoading(TYPE_ENEMY, y);
    choose_record(ENEMY_RECORD, y);
    last_y = LO(load_looks(enemy_kind_records));
    record = rd16(looks_record_at);
    wr8(field_scratch_place_2, rd8(enemy_kind_records + LOOK_GRAPHICS + record));
    object = rd16(current_object);
    number = rd8(object_kind + object);
    if (number >= FIRST_BIG_ENEMY) {
        u16 graphics;

        entry = entry_of_three(rd8(field_scratch_place_2));
        graphics = rd16(rd24(figure_tiles_list_at) + entry);
        object = rd16(current_object);
        wr16(object_tiles_address + object, graphics);
        entry = (u16)(entry + 2);
        wr8(object_tiles_bank + object, rd8(rd24(figure_tiles_list_at) + entry));
        last_y = LO(entry);
    } else {
        struct r_a8_c shared = EventFindEnemyGraphics();

        if (shared.c) {
            share_graphics(shared.a);
        } else if (!unpack_graphics(point_unpacker(), &last_y)) {
            FieldErrorScreen(ERROR_TOO_MUCH_GRAPHICS);
            return result(y, last_y, true);
        }
    }

    record = rd16(script_position_kept);
    place = operand(record, 0);
    wr8(field_scratch_e1, place);
    place = (u8)((place & 0x7F) + 1);
    wr8(sprite_slot_owners + place, rd8(current_object));
    wr16(field_scratch_word, (u16)((place & 0xFE) << 4));
    sprites = (u16)((place & 0x01) << 3);
    sprites = (u16)(sprites + rd16(field_scratch_word));
    wr8(field_scratch_word, place);
    small_object = rd8(current_object);
    wr16(object_first_tile + small_object, sprites);
    tiles = rd8(field_scratch_word);
    wr16(object_sprite_list + small_object, (u16)(tiles << 5));
    very_large = (rd8(object_size + small_object) & 0x03) == 0x03;
    if (very_large) {
        small_object = rd8(current_object);
        wr8(large_picture_object, small_object);
        last_y = ObjectPoseMake24(small_object);
    }
    if (rd8(field_scratch_e1) & 0x80) {
        /* After the step for the very large ones the index is 16 bits wide again. */
        object = very_large ? rd16(current_object) : rd8(current_object);
        wr8(object_type + object, TYPE_ENEMY_APART);
    }
    return result((u16)(rd16(script_position_kept) + 1), last_y, true);
}
