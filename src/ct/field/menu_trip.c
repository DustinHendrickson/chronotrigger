/* The player's way out of the map for a while: the pause, the menu and the exchange of party members, and
   what the field puts aside before a menu and takes back after it. */
#include "ct.h"

enum {
    PRESSED_START = 0x01,     /* in the pad's own buttons */
    PRESSED_EXCHANGE = 0x01,  /* in the buttons by what they are set to do */
    PRESSED_MENU = 0x40,
    CLOCK_STOPS = 0xFF,
    MENU_MAIN = 1,
    MENU_EXCHANGE = 5,
    EXCHANGE_FROM = 0x49,     /* how far the story has to be before members can be exchanged */
    NOBODY = 0x80,
    PARTY = 3,
    SCRIPT_MENU = 0x40        /* a menu a script has asked for: wanted in one byte, done in the next */
};

/*
 * @routine C0:0905 FieldTakeBackMemory
 * WHAT IT DOES: Takes the field's objects and settings back after another program has used their memory.
 * HOW: Copies $14E0 bytes from bank $7F to $0920 on.
 * WAITS: no.
 * Entry: nothing. Exit: y: the address behind the last byte written.
 */
u16 FieldTakeBackMemory(void)
{
    move_up(enemy_tiles_numbers, script_object_count, 0x14E0);
    return 0x0920 + 0x14E0;
}

/*
 * @routine C0:0918 FieldKeepMemory
 * WHAT IT DOES: Puts the field's objects and settings aside before another program uses their memory.
 * HOW: Copies $14E0 bytes from $0920 on to bank $7F, over the place's scripts, which are unpacked again
 * later.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldKeepMemory(void)
{
    move_up(script_object_count, enemy_tiles_numbers, 0x14E0);
}

/*
 * @routine C0:011B FieldLeaveForMenu
 * WHAT IT DOES: Puts everything aside that a menu would spoil.
 * HOW: An open window is closed and will be opened again from its first step. The field's memory is
 * copied away, the leader's tile and facing are kept for a saved game, and the party's positions, sprite
 * attributes and places on the leader's trail go to a second store, for the case that the party is
 * another one afterwards. So do the places the followers' own scripts walk to, which lie among the
 * scripts.
 * WAITS: no.
 * Entry: nothing. Exit: x is 6 and the carry set, as the loop over the party leaves them.
 */
struct r_x16_c FieldLeaveForMenu(void)
{
    u16 leader, i;

    if (rd8(dialogue_step) != 0) {
        wr8(dialogue_step, 1);
        wr8(dialogue_window_place, 0);
        wr8(dialogue_window_open_lines, 0);
    }
    FieldKeepMemory();
    leader = rd16(leader_object);
    wr8(arrival_column, rd8(object_map_column + leader));
    wr8(arrival_row, rd8(object_map_row + leader));
    wr8(entry_facing, rd8(object_facing + leader));
    for (i = 0; i != 2 * PARTY; i += 2) {
        u8 object = rd8(DP(leader_object, i));
        if (!(object & 0x80)) {
            wr16(party_kept_x + i, rd16(object_map_x + object));
            wr16(party_kept_y + i, rd16(object_map_y + object));
            wr16(party_kept_depth + i, rd16(object_upper_depth + object));
        }
    }
    wr8(trail_places_kept, rd8(trail_leader_place));
    wr8(trail_places_kept + 1, rd8(trail_second_place));
    wr8(trail_places_kept + 2, rd8(trail_third_place));
    wr16(follower_words_kept, rd16(leader_walk_goal));
    wr16(follower_words_kept + 2, rd16(second_walk_goal));
    wr16(follower_words_kept + 4, rd16(third_walk_goal));
    wr16(follower_words_kept + 6, rd16(follower_word_four));
    wr8(waves_kept, rd8(bg3_waves));
    return (struct r_x16_c){ i, true };
}

/*
 * @routine C0:01A5 FieldComeBackFromMenu
 * WHAT IT DOES: Loads the place again after a menu and takes back what was put aside.
 * HOW: The field's memory comes back first, then the place's graphics, palettes, map and scripts are
 * loaded as at the start, without its record and music. The followers' own scripts get their walking
 * targets again, the place's own script runs, and one more object with a picture of its own is drawn
 * again. If the followers were still on their way to the leader, they are put where he stands and count
 * as arrived.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldComeBackFromMenu(void)
{
    enum { ALL_GATHERED = 3 };
    u8 object, gathering;
    u16 leader, position;

    FieldTakeBackMemory();
    FieldBuildLineTables();
    FieldSetLineChannels();
    wr16(sprite_group_end_second, 0x0900);
    wr16(sprite_group_end_third, 0x0770);
    wr16(sprite_group_ends, 0x08A0);
    FieldLoadTileGraphics();
    MapLoadLayer3Tiles();
    MapLoadColours();
    MapClearLayerState();
    MapLayersLoad();
    FieldLoadTileSet();
    FieldLoadTileSet3();
    EventLoadScript();
    wr16(leader_walk_goal, rd16(follower_words_kept));
    wr16(second_walk_goal, rd16(follower_words_kept + 2));
    wr16(third_walk_goal, rd16(follower_words_kept + 4));
    wr16(follower_word_four, rd16(follower_words_kept + 6));
    wr8(bg3_waves, rd8(waves_kept));
    EventRunPlaceScript(0x86);
    object = rd8(large_picture_object);
    if (!(object & 0x80)) {
        wr16(current_object, object);
        ObjectPoseMake24_x16(object);
    }
    gathering = rd8(party_gathering);
    if (gathering == 0 || gathering >= ALL_GATHERED) {
        return;
    }
    leader = rd16(leader_object);
    position = rd16(object_map_x + leader);
    wr16(object_map_x + rd16(second_member_object), position);
    wr16(object_map_x + rd16(third_member_object), position);
    leader = rd16(leader_object);
    position = rd16(object_map_y + leader);
    wr16(object_map_y + rd16(second_member_object), position);
    wr16(object_map_y + rd16(third_member_object), position);
    wr8(player_control, 1);
    wr8(party_gathering, ALL_GATHERED);
}

/* The picture at half its brightness, the clock stopped, until START is pressed again. */
static void pause(void)
{
    u8 brightness = rd8(field_brightness);

    wr8(brightness_kept, brightness);
    wr8(field_brightness, (u8)(brightness >> 1));
    wr8(play_time_stopped, CLOCK_STOPS);
    for (;;) {
        FieldWaitForBlank();
        if (rd8(pad_pressed) & PRESSED_START) {
            break;
        }
        wr8(field_brightness, (u8)(rd8(brightness_kept) >> 1));
        FieldBuildLineTables();
        wr8(line_table_state, 0);
    }
    wr8(field_brightness, rd8(brightness_kept));
    wr8(play_time_stopped, 0);
}

/* Darkens the picture one step a frame with the clock stopped. */
static void fade_out_for_menu(void)
{
    for (;;) {
        u8 brightness;

        wr8(play_time_stopped, CLOCK_STOPS);
        brightness = rd8(field_brightness);
        if (brightness == 0 || brightness & 0x80) {
            return;
        }
        dec8(field_brightness);
        FieldBuildLineTables();
        FieldWaitForBlank();
    }
}

/* The field takes the machine over again and loads its place. */
static void take_over_again(void)
{
    FieldDarkenScreen();
    FieldHookBlank();
    FieldHookLine();
    FieldComeBackFromMenu();
}

/*
 * @routine C0:18D9 FieldCheckMenuButtons
 * WHAT IT DOES: Looks at the buttons that lead away from the map: START pauses, one button goes to the
 * exchange of party members, one to the menu. While a window asks for a choice the pad moves its cursor
 * instead.
 * HOW: Pause and menu need the player to have control. The menu button does nothing during a choice or
 * when menus are forbidden. The picture fades out, the main menu runs, and then the place is loaded and
 * shown again.
 * WAITS: in the pause, until START is pressed; for the menu, the vertical blank while the picture fades
 * and all the time the menu is open.
 * Entry: nothing. Exit: nothing.
 */
void FieldCheckMenuButtons(void)
{
    struct r_x16_c kept;
    u8 pressed, choice;

    if (rd8(pad_pressed) & PRESSED_START && rd8(pause_forbidden) == 0 && rd8(player_control) != 0) {
        pause();
    }
    pressed = rd8(action_pressed);
    if (pressed & PRESSED_EXCHANGE) {
        FieldAskExchange();
        pressed = rd8(action_pressed);
    }
    if (!(pressed & PRESSED_MENU)) {
        choice = rd8(choice_state);
        if (choice != 0) {
            FieldMoveChoice(choice);
        }
        return;
    }
    if (rd8(player_control) == 0 || rd8(choice_state) != 0 || rd8(menu_forbidden) != 0) {
        return;
    }
    fade_out_for_menu();
    FieldDarkenScreen();
    kept = FieldLeaveForMenu();
    if (MenuOpenEntry(MENU_MAIN, kept.x)) {
        return;
    }
    take_over_again();
    FieldTakeNewParty();
    ObjectSpritesClear();
    FieldShowAgain();
    wr8(play_time_stopped, 0);
}

/*
 * @routine C0:1985 FieldAskExchange
 * WHAT IT DOES: The button that opens the exchange of party members. While a window is open it moves the
 * window from the top of the screen to the bottom or back instead.
 * HOW: The exchange needs the story to have come far enough, the player to have control, no choice in a
 * window and menus not forbidden. The picture fades out and the field's memory is put aside.
 * WAITS: the vertical blank while the picture fades, and then as the exchange does.
 * Entry: nothing. Exit: nothing.
 */
void FieldAskExchange(void)
{
    u8 window = rd8(dialogue_window_place);

    if (window != 0) {
        wr8(dialogue_window_place, window ^ 3);
        return;
    }
    if (rd8(story_progress) < EXCHANGE_FROM) {
        return;
    }
    if (rd8(player_control) == 0 || rd8(choice_state) != 0 || rd8(menu_forbidden) != 0) {
        return;
    }
    fade_out_for_menu();
    FieldDarkenScreen();
    FieldLeaveForMenu();
    FieldOpenExchange();
}

/*
 * @routine C0:19C7 FieldOpenExchange
 * WHAT IT DOES: Opens the screen where party members are exchanged, then loads the place again and shows
 * it with the party as it is now.
 * HOW: If a script had asked for the screen, its request is marked as done.
 * WAITS: all the time the screen is open, and for the fade in.
 * Entry: the screen dark, the field's memory put aside. Exit: nothing.
 */
void FieldOpenExchange(void)
{
    if (MenuOpenEntry(MENU_EXCHANGE, 0)) {
        return;
    }
    take_over_again();
    FieldTakeNewParty();
    if (rd8(field_requests) & SCRIPT_MENU) {
        clear8(field_requests, SCRIPT_MENU);
        set8(field_requests_done, SCRIPT_MENU);
    }
    ObjectSpritesClear();
    FieldShowAgain();
    wr8(play_time_stopped, 0);
}

static bool same(u32 place, u32 other)
{
    u8 value = rd8(place);

    return value == rd8(other);
}

/*
 * @routine C0:1A03 FieldTakeNewParty
 * WHAT IT DOES: If the menu has changed who is in the party, starts the characters' objects anew and puts
 * the new members where the old ones stood.
 * HOW: Compares the three members with the ones the field knows. The start-up script of every character's
 * object in the place runs again and decides who is in the party. Then each slot gets the position and
 * sprite attributes that were put aside for it, and the three their places on the leader's trail.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTakeNewParty(void)
{
    static const u32 characters[] = { character_objects, character_objects + 1, character_objects + 2,
        character_objects + 4, character_objects + 3, character_objects + 5, character_objects + 6 };

    if (same(party_members, known_party) && same(party_members + 1, known_party + 1)
        && same(party_members + 2, known_party + 2)) {
        return;
    }
    wr8(current_object + 1, 0);
    for (u16 i = 0; i < 7; i++) {
        u8 object = rd8(characters[i]);
        if (!(object & 0x80)) {
            wr8(current_object, object);
            EventRestartObject();
        }
    }
    wr8(known_party, rd8(party_members));
    wr8(known_party + 1, rd8(party_members + 1));
    wr8(known_party + 2, rd8(party_members + 2));
    for (u16 i = 0; i != 2 * PARTY; i += 2) {
        u8 object = rd8(DP(leader_object, i));
        if (!(object & 0x80)) {
            wr16(object_map_x + object, rd16(party_kept_x + i));
            wr16(object_map_y + object, rd16(party_kept_y + i));
            wr16(object_upper_depth + object, rd16(party_kept_depth + i));
        }
    }
    wr8(trail_leader_place, rd8(trail_places_kept));
    wr8(trail_second_place, rd8(trail_places_kept + 1));
    wr8(trail_third_place, rd8(trail_places_kept + 2));
}
