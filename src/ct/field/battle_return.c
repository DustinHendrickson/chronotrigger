/* Back from a battle to the map: the ways a lost or broken off battle ends, the fighters' places on the
   map, and the followers coming together again. */
#include "ct.h"

enum {
    NOBODY = 0x80,
    TILE_BYTES = 16,
    LOST = 1,              /* how the battle ended */
    BROKEN_OFF = 2,
    LOSING_IS_ALLOWED = 0x20, /* in the battle's second byte of flags */
    STAY_APART = 0x80,
    ENEMY_SLOTS = 8,
    ENEMY_BYTES = 12,
    PARTY_BYTES = 5,
    ALL_GATHERED = 3
};

/* Darkens the picture one step a frame down to black while nobody moves. Hands back y as the last call
   that sets it leaves it. */
static u16 fade_to_black(u16 y)
{
    for (;;) {
        u8 brightness = rd8(field_brightness);
        if (brightness == 0 || brightness & 0x80) {
            return y;
        }
        dec8(field_brightness);
        MapWalkAndScroll();
        y = FieldMoveColoursEntry().y;
        FieldWaitForBlank();
    }
}

/* The game is over: waits for any button, fades out and starts the game again. */
static void game_over(u16 y)
{
    for (;;) {
        if (rd8(action_pressed) != 0) {
            break;
        }
        if (rd8(pad_pressed) != 0) {
            break;
        }
        y = FieldStandStillFrame();
    }
    y = fade_to_black(y);
    FieldDarkenScreen();
    FieldStartGame(y);
}

/* Fades out and enters the place again where it was entered the last time. */
static void enter_place_again(void)
{
    fade_to_black(0);
    FieldDarkenScreen();
    wr8(arrival_column, rd8(last_entry_x));
    wr8(arrival_row, rd8(last_entry_y));
    wr8(entry_facing, rd8(last_entry_facing));
    wr16(place_number, rd16(last_entry_place));
    FieldRunPlace();
}

/*
 * @routine C0:0283 FieldReturnFromBattle
 * WHAT IT DOES: Goes on with the field after a battle. A lost battle is the end of the game unless the
 * script allows it; a battle broken off sends the party back to where it entered the place; otherwise all
 * go on where they fought.
 * HOW: Takes the field's work RAM back and looks at the battle's result. In the usual case the fighters
 * are put on the map where the battle left them, tiles and scripts are unpacked again, the place's script
 * and the treasure marks are redone, the window graphics are sent, and the followers gather. A bug: for a
 * battle broken off the flags are tested against a byte of work RAM where a constant was surely meant.
 * WAITS: a button after a lost battle, and the vertical blank while frames pass. After a lost or broken
 * off battle it does not come back.
 * Entry: nothing. Exit: nothing.
 */
void FieldReturnFromBattle(void)
{
    u16 y;
    u8 result, flags;

    SpriteFirstFourHide();
    y = FieldTakeBackMemory();
    result = rd8(battle_result);
    if (result == LOST) {
        if (!(rd8(battle_options) & LOSING_IS_ALLOWED)) {
            game_over(y);
            return;
        }
    } else if (result == BROKEN_OFF) {
        flags = rd8(battle_options);
        if (!(flags & rd8(stray_battle_flag_mask))) {
            enter_place_again();
            return;
        }
    }
    wr16(sprite_group_end_second, 0x0900);
    wr16(sprite_group_end_third, 0x0770);
    wr16(sprite_group_ends, 0x08A0);
    FieldPlaceFighters();
    MapLayersLoad();
    FieldStandStillFrame();
    FieldMakeWindowFrame();
    set8(window_uploads_wanted, 0x09);
    FieldLoadTileSet();
    FieldStandStillFrame();
    FieldLoadTileSet3();
    EventLoadScript();
    EventRunPlaceScript(0x86);
    MapTreasuresPlane();
    FieldStandStillFrame();
    FieldMakeLetterMap();
    set8(window_uploads_wanted, 0x02);
    FieldGatherParty();
}

/*
 * @routine C0:034B FieldGatherParty
 * WHAT IT DOES: Lets the followers come back to the leader after a battle.
 * HOW: Each follower's object is given the game's own script for it, and the state says how many are on
 * their way. With no follower the player has control at once. The battle's flags can say that the party
 * stays as it stands. The followers' places on the leader's trail start from his own.
 * WAITS: the vertical blank of one frame.
 * Entry: nothing. Exit: nothing.
 */
void FieldGatherParty(void)
{
    u8 follower, trail;

    if (rd8(battle_options) & STAY_APART) {
        wr8(party_gathering, ALL_GATHERED);
        FieldStandStillFrame();
        return;
    }
    follower = rd8(second_member_object);
    if (follower & 0x80) {
        wr8(player_control, 1);
        wr8(party_gathering, ALL_GATHERED);
        FieldStandStillFrame();
        return;
    }
    wr8(talk_object, follower);
    EventStartGathering();
    follower = rd8(third_member_object);
    if (follower & 0x80) {
        wr8(party_gathering, 2);
    } else {
        wr8(talk_object, follower);
        EventStartGathering();
        wr8(party_gathering, 1);
    }
    trail = rd8(trail_leader_place);
    wr8(trail_second_place, trail);
    wr8(trail_third_place, trail);
    FieldStandStillFrame();
}

/* A party member's picture is held at the frame it has. */
static void hold_frame(u32 slot)
{
    u8 object = rd8(slot);

    if (object & 0x80) {
        return;
    }
    wr8(object_animation_kind + object, 3);
    wr8(object_fixed_pose + object, rd8(object_pose + object));
}

/*
 * @routine C0:0715 FieldPlaceFighters
 * WHAT IT DOES: Puts everybody who took part in a battle on the map where the battle left them.
 * HOW: Enemies first, then the party, then a new sprite list. After a lost battle that is allowed the
 * party's pictures are held at the frames the battle left them.
 * WAITS: no.
 * Entry: the battle's lists of places, in work RAM. Exit: nothing.
 */
void FieldPlaceFighters(void)
{
    wr8(way_from_column, (u8)(rd8(view_left) >> 1));
    wr8(way_from_row, (u8)(rd8(view_top) >> 1));
    FieldPlaceEnemies();
    FieldPlaceParty();
    SpriteListBuild();
    if (rd8(battle_result) != LOST) {
        return;
    }
    hold_frame(leader_object);
    hold_frame(second_member_object);
    hold_frame(third_member_object);
}

/* Takes an object out of the list its row is drawn from, before it moves. */
static void leave_row(u8 object)
{
    wr8(current_object, object);
    ObjectRowLeave(object);
}

/*
 * @routine C0:076B FieldPlaceEnemies
 * WHAT IT DOES: Puts the battle's enemies back on the map.
 * HOW: The list of objects made before the battle has one entry for each of its eight slots; the empty
 * ones are passed over.
 * WAITS: no.
 * Entry: the view's corner in map tiles, in work RAM. Exit: nothing.
 */
void FieldPlaceEnemies(void)
{
    for (u16 slot = 0; slot < ENEMY_SLOTS; slot++) {
        u8 object = rd8(battle_slot_objects + slot);
        if (!(object & 0x80)) {
            leave_row(object);
            FieldPlaceEnemy(rd8(battle_slot_objects + slot), (u8)(slot * ENEMY_BYTES));
        }
    }
}

/* Puts an object where the battle's record has it. The record: tile column and row from the view's
   corner, the pixels inside the tile across and down, and the frame. */
static void stand_at(u8 object, u32 record)
{
    u8 tile, pixels;

    tile = rd8(record);
    wr8(object_map_column + object, (u8)(tile + rd8(way_from_column)));
    tile = rd8(record + 1);
    wr8(object_map_row + object, (u8)(tile + rd8(way_from_row)));
    wr8(object_map_x + object, (u8)(rd8(record + 2) * TILE_BYTES));
    wr8(object_map_y + object, (u8)(rd8(record + 3) * TILE_BYTES));
    wr8(object_pose + object, rd8(record + 4));
    wr8(field_scratch_word, (u8)(rd8(record) * TILE_BYTES));
    pixels = rd8(record + 2);
    wr8(object_screen_x + object, pixels | rd8(field_scratch_word));
    wr8(field_scratch_word, (u8)(rd8(record + 1) * TILE_BYTES));
    pixels = rd8(record + 3);
    wr8(object_screen_y + object, pixels | rd8(field_scratch_word));
    wr8(object_pose_ticks + object, 0);
    wr8(current_object, object);
    ObjectRowEnter();
    ObjectPoseRestore();
}

/*
 * @routine C0:07EC FieldPlaceEnemy
 * WHAT IT DOES: Puts one enemy back on the map after a battle, or takes it off when it was beaten.
 * HOW: A record without flags is a beaten enemy: its script is switched off, its palette is given back
 * and it no longer counts for battles. For the others the position on the map is worked out from that on
 * the screen, and the object enters the list of its row again.
 * WAITS: no.
 * Entry: a: the object; x: the offset of its record in the battle's list. Exit: nothing.
 */
void FieldPlaceEnemy(u8 a, u8 x)
{
    u8 object = a;

    if (rd8(battle_enemy_records + 7 + x) != 0) {
        stand_at(object, battle_enemy_records + x);
        return;
    }
    wr8(object_script_delay + object, rd8(object_script_delay + object) | NOBODY);
    if (rd8(object_drawing_state + object) & 0x80) {
        ObjectReleasePalette();
    }
    wr8(object_drawing_state + object, 0);
}

/*
 * @routine C0:0871 FieldPlaceParty
 * WHAT IT DOES: Puts the party back on the map where the battle left it.
 * HOW: The leader is always there; an empty slot of a follower is passed over.
 * WAITS: no.
 * Entry: the view's corner in map tiles, in work RAM. Exit: nothing.
 */
void FieldPlaceParty(void)
{
    u8 object;

    leave_row(rd8(leader_object));
    FieldPlacePartyMember(rd8(leader_object), 0);
    object = rd8(second_member_object);
    if (!(object & 0x80)) {
        leave_row(object);
        FieldPlacePartyMember(rd8(second_member_object), PARTY_BYTES);
    }
    object = rd8(third_member_object);
    if (!(object & 0x80)) {
        leave_row(object);
        FieldPlacePartyMember(rd8(third_member_object), 2 * PARTY_BYTES);
    }
}

/*
 * @routine C0:08A0 FieldPlacePartyMember
 * WHAT IT DOES: Puts one of the party on the map where the battle left him.
 * HOW: The position on the map is worked out from that on the screen, and the object enters the list of
 * its row again.
 * WAITS: no.
 * Entry: a: the object; x: the offset of the record in the battle's list. Exit: nothing.
 */
void FieldPlacePartyMember(u8 a, u8 x)
{
    stand_at(a, battle_party_places + x);
}
