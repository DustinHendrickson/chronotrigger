/* The button for talking and searching: who stands before the leader, and what lies in the treasure chest
   there. */
#include "ct.h"

enum {
    PRESSED_CONFIRM = 0x80,
    TEXT_WAITS = 0xFFFF,      /* the text goes on when the button is pressed */
    NOBODY = 0x80,
    TYPE_NO_SPRITE = 7,       /* the routines for movement and sprites pass over these objects */
    REACH = 0x01C0,           /* 28 pixels ahead, in sixteenths */
    REACH_ASIDE = 0x00C0,     /* 12 pixels to either side */
    NO_TREASURE = 0x80,
    TEXT_FOUND_ITEM = 0,      /* texts of the field's own list */
    TEXT_FOUND_MONEY = 1,
    TEXT_EMPTY = 2
};

/*
 * @routine C0:1AAC FieldCheckTalkButton
 * WHAT IT DOES: Looks at the button for talking: lets a waiting text go on, or starts the talk function
 * of the one the leader faces, or opens the treasure chest before him.
 * HOW: Without control nothing but the text reacts. An object already noted for a talk is taken without a
 * new search. The chest is looked for in any case.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldCheckTalkButton(void)
{
    bool talks = true;

    if (!(rd8(action_pressed) & PRESSED_CONFIRM)) {
        return;
    }
    if (rd16(dialogue_wait) == TEXT_WAITS) {
        wr16(dialogue_wait, 0);
        return;
    }
    if (rd8(player_control) == 0) {
        return;
    }
    if (rd8(talk_object) & NOBODY) {
        u16 leader = rd16(leader_object);
        talks = FieldFindTalkPartner((u8)(rd8(object_facing + leader) << 1));
    }
    if (talks) {
        EventTalkToObject();
    }
    FieldSearchChest();
}

/*
 * @routine C0:1CFC FieldFindTalkPartner
 * WHAT IT DOES: Finds the object the leader faces and is close enough to talk to.
 * HOW: Keeps the leader's position and asks one of four tests, one for each direction, about every object
 * that is shown, from the last to the second. The first that passes is taken, not the nearest.
 * WAITS: no.
 * Entry: a: twice the leader's facing (up, down, left, right). Exit: true with the object in work RAM, or
 * false with $80 there.
 */
bool FieldFindTalkPartner(u8 a)
{
    u16 leader;
    u8 object;

    wr16(field_scratch_count, a & 6);
    wr16(talk_object, NOBODY);
    leader = rd16(leader_object);
    wr16(field_scratch_c3, rd16(object_map_x + leader));
    wr16(field_scratch_c5, rd16(object_map_y + leader));
    object = (u8)(rd8(script_object_count) << 1);
    do {
        if (rd8(object_on_screen + object) != 0) {
            u8 type = rd8(object_type + object);
            bool candidate = !(type & 0x80);
            bool carry = true;
            bool near;

            if (candidate && type != TYPE_NO_SPRITE) {
                u8 first = rd8(leader_object);
                candidate = object != first;
                carry = object >= first;
            }
            if (candidate) {
                wr8(talk_object, object);
                near = FieldTalkTest(rd8(field_scratch_count), carry);
                object = rd8(talk_object);
                if (near) {
                    return true;
                }
            }
        }
        object = (u8)(object - 2);
    } while (object != 0);
    wr8(talk_object, NOBODY);
    return false;
}

/* How far an object is from the kept position along one axis. Without the carry it is one too small. */
static u16 distance(u32 position, u32 kept, bool carry)
{
    u16 value = rd16(position);

    return sub16(value, rd16(kept), &carry);
}

/* Across the facing the object may be a little to either side. The carry is always clear here. */
static bool close_aside(u32 position, u32 kept)
{
    u16 away = distance(position, kept, false);

    if (away & 0x8000) {
        away = (u16)~away;
    }
    return away < REACH_ASIDE;
}

/*
 * @routine C0:1D5E FieldTalkUp
 * WHAT IT DOES: Tells whether an object stands close above the leader.
 * HOW: Up to 28 pixels away and up to 12 to either side. The first difference is one less when the carry
 * was clear.
 * WAITS: no.
 * Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
 */
bool FieldTalkUp(bool c)
{
    u8 object = rd8(talk_object);
    u16 away = distance(object_map_y + object, field_scratch_c5, c);

    if (!(away & 0x8000) || (u16)~away >= REACH || !close_aside(object_map_x + object, field_scratch_c3)) {
        return FieldTalkTooFar();
    }
    return true;
}

/*
 * @routine C0:1D84 FieldTalkDown
 * WHAT IT DOES: Tells whether an object stands close below the leader.
 * HOW: As the test upwards, with the other sign.
 * WAITS: no.
 * Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
 */
bool FieldTalkDown(bool c)
{
    u8 object = rd8(talk_object);
    u16 away = distance(object_map_y + object, field_scratch_c5, c);

    if (away & 0x8000 || away >= REACH || !close_aside(object_map_x + object, field_scratch_c3)) {
        return FieldTalkTooFar();
    }
    return true;
}

/*
 * @routine C0:1DA7 FieldTalkTooFar
 * WHAT IT DOES: The answer no of the four tests.
 * HOW: Clears the carry.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool FieldTalkTooFar(void)
{
    return false;
}

/*
 * @routine C0:1DAB FieldTalkLeft
 * WHAT IT DOES: Tells whether an object stands close to the left of the leader.
 * HOW: As the test upwards, with the axes exchanged.
 * WAITS: no.
 * Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
 */
bool FieldTalkLeft(bool c)
{
    u8 object = rd8(talk_object);
    u16 away = distance(object_map_x + object, field_scratch_c3, c);

    if (!(away & 0x8000) || (u16)~away >= REACH || !close_aside(object_map_y + object, field_scratch_c5)) {
        return FieldTalkTooFar();
    }
    return true;
}

/*
 * @routine C0:1DD1 FieldTalkRight
 * WHAT IT DOES: Tells whether an object stands close to the right of the leader.
 * HOW: As the test downwards, with the axes exchanged.
 * WAITS: no.
 * Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
 */
bool FieldTalkRight(bool c)
{
    u8 object = rd8(talk_object);
    u16 away = distance(object_map_x + object, field_scratch_c3, c);

    if (away & 0x8000 || away >= REACH || !close_aside(object_map_y + object, field_scratch_c5)) {
        return FieldTalkTooFar();
    }
    return true;
}

/*
 * @routine C0:1DF4 FieldSearchChest
 * WHAT IT DOES: Opens the treasure chest before the leader: gives the party what is in it, asks for the
 * open chest's picture and shows the text that says what was found, or that it is empty.
 * HOW: The map's treasure marks give a number, the number an entry of the place's list: the tile, checked
 * once more, and the contents. The entry's place in the list of the whole game is the number of the bit
 * that tells it was opened. Contents with the top bit are money, half the amount; else an item, unless
 * bit 14 is set: then the chest opens and nothing is given or said. While a window is open nothing
 * happens.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSearchChest(void)
{
    struct r_a8_c found;
    u16 entry, tile, number, group, contents;
    u8 facing, bit, opened;

    if (rd8(dialogue_step) != 0) {
        return;
    }
    facing = rd8(object_facing + rd16(leader_object));
    found = FieldSearchTile((u16)(facing << 1) & 6);
    if (!found.c) {
        return;
    }
    entry = (u16)((found.a & 0x7F) * 4 + rd16(place_chests_begin));
    tile = rd16(chest_positions + entry);
    if (tile != rd16(field_scratch_count)) {
        return;
    }
    wr16(field_scratch_row, entry);
    number = (u16)(entry - rd16(chest_records_begin)) >> 2;
    wr16(field_scratch_word, number);
    group = (number >> 3) & 0x3F;
    bit = rd8(bit_masks + (rd8(field_scratch_word) & 7));
    wr8(field_scratch_word, bit);
    opened = rd8(chests_opened + group);
    if (opened & rd8(field_scratch_word)) {
        FieldShowOwnText(TEXT_EMPTY);
        return;
    }
    wr8(chests_opened + group, opened | rd8(field_scratch_word));
    set8(field_requests, 0x02);
    wr16(chest_x, rd16(field_scratch_count));
    contents = rd16(chest_contents + rd16(field_scratch_row));
    if (contents & 0x8000) {
        u16 money = (u16)(contents << 1);
        wr16(text_money, money);
        BattleGiveOutside(4, money);
        FieldShowOwnText(TEXT_FOUND_MONEY);
        return;
    }
    if (contents & 0x4000) {
        return;
    }
    contents &= 0x01FF;
    wr16(event_script_variables, contents);
    BattleGiveOutside(1, contents);
    FieldShowOwnText(TEXT_FOUND_ITEM);
}

/* Notes the tile looked at and reads its treasure mark. */
static u8 look_at_tile(u8 row, u8 column)
{
    u16 tile = W(row, column);

    wr16(field_scratch_count, tile);
    return rd8(map_chest_numbers + tile);
}

/*
 * @routine C0:1E9A FieldSearchUp
 * WHAT IT DOES: Looks for a treasure on the map tile above the leader, and if there is none on the one
 * above that.
 * HOW: The mark of a tile without a treasure has the top bit set.
 * WAITS: no.
 * Entry: nothing. Exit: a: the mark last read; the carry set if it is a treasure's, whose tile is in work
 * RAM.
 */
struct r_a8_c FieldSearchUp(void)
{
    u16 leader = rd16(leader_object);
    u8 row = (u8)(rd8(object_map_row + leader) - 1);
    u8 mark = look_at_tile(row, rd8(object_map_column + leader));

    if (!(mark & NO_TREASURE)) {
        return (struct r_a8_c){ mark, true };
    }
    leader = rd16(leader_object);
    row = (u8)(rd8(object_map_row + leader) - 2);
    mark = look_at_tile(row, rd8(object_map_column + leader));
    if (mark & NO_TREASURE) {
        return (struct r_a8_c){ mark, FieldSearchNothing() };
    }
    return (struct r_a8_c){ mark, true };
}

/*
 * @routine C0:1EC7 FieldSearchDown
 * WHAT IT DOES: Looks for a treasure on the map tile below the leader.
 * HOW: As upwards, one tile only.
 * WAITS: no.
 * Entry: nothing. Exit: a: the tile's mark; the carry set if it is a treasure's, whose tile is in work
 * RAM.
 */
struct r_a8_c FieldSearchDown(void)
{
    u16 leader = rd16(leader_object);
    u8 row = (u8)(rd8(object_map_row + leader) + 1);
    u8 mark = look_at_tile(row, rd8(object_map_column + leader));

    if (mark & NO_TREASURE) {
        return (struct r_a8_c){ mark, FieldSearchNothing() };
    }
    return (struct r_a8_c){ mark, true };
}

/*
 * @routine C0:1EDE FieldSearchNothing
 * WHAT IT DOES: The answer no of the four searches.
 * HOW: Clears the carry.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool FieldSearchNothing(void)
{
    return false;
}

/*
 * @routine C0:1EE0 FieldSearchLeft
 * WHAT IT DOES: Looks for a treasure on the map tile left of the leader.
 * HOW: As upwards, one tile only.
 * WAITS: no.
 * Entry: nothing. Exit: a: the tile's mark; the carry set if it is a treasure's, whose tile is in work
 * RAM.
 */
struct r_a8_c FieldSearchLeft(void)
{
    u16 leader = rd16(leader_object);
    u8 row = rd8(object_map_row + leader);
    u8 mark = look_at_tile(row, (u8)(rd8(object_map_column + leader) - 1));

    if (mark & NO_TREASURE) {
        return (struct r_a8_c){ mark, FieldSearchNothing() };
    }
    return (struct r_a8_c){ mark, true };
}

/*
 * @routine C0:1EF7 FieldSearchRight
 * WHAT IT DOES: Looks for a treasure on the map tile right of the leader.
 * HOW: As upwards, one tile only.
 * WAITS: no.
 * Entry: nothing. Exit: a: the tile's mark; the carry set if it is a treasure's, whose tile is in work
 * RAM.
 */
struct r_a8_c FieldSearchRight(void)
{
    u16 leader = rd16(leader_object);
    u8 row = rd8(object_map_row + leader);
    u8 mark = look_at_tile(row, (u8)(rd8(object_map_column + leader) + 1));

    if (mark & NO_TREASURE) {
        return (struct r_a8_c){ mark, FieldSearchNothing() };
    }
    return (struct r_a8_c){ mark, true };
}

/*
 * @routine C0:1F0E FieldShowOwnText
 * WHAT IT DOES: Opens a text window with one of the field's own texts, those about treasure.
 * HOW: Sets the window going at its first step, with the leader as the speaker, and says that the text is
 * from the field's own list instead of the place's.
 * WAITS: no.
 * Entry: a: the text's number. Exit: nothing.
 */
void FieldShowOwnText(u8 a)
{
    wr8(dialogue_text_number, a);
    wr8(speaker_object, rd8(leader_object));
    wr8(dialogue_text_mark, 0);
    wr8(dialogue_step, 1);
    wr8(dialogue_place_wanted, 0);
    set8(field_state_switches, 0x20);
    wr8(text_number_form, 0);
}
