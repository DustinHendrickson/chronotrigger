/* What the scripts and the player ask of the field, done between two frames: leaving the place, menus,
   doors and treasure chests, moved pieces of the map, and battles. */
#include "ct.h"

enum {
    /* wanted, one bit each */
    ASK_BATTLE = 0x01,
    ASK_CHEST = 0x02,
    ASK_DOOR = 0x10,
    ASK_MAP_CHANGE = 0x20,
    ASK_MENU = 0x40,
    ASK_LEAVE = 0x80,
    /* done or going on, one bit each */
    DONE_BATTLE = 0x01,
    FADE_BRIGHTNESS = 0x02,
    FADE_COLOUR = 0x08,
    DONE_MENU = 0x40,
    /* map tiles */
    MAP_ROW = 0x0100,
    DOOR_NARROW = 0xE6,
    DOOR_RIGHT = 0xEC,     /* two wide and two high, asked for by its left foot */
    DOOR_LEFT = 0xEE,      /* the same, by its right foot */
    DOOR_HIGH_RIGHT = 0xFA,
    DOOR_HIGH_LEFT = 0xFC,
    CHEST = 0xFE,
    CHEST_2 = 0xE0,
    SEND_CHEST = 0x02,     /* for the vertical blank: tiles to send */
    SEND_DOOR = 0x10,
    DOORS_KEPT = 16
};

/*
 * @routine C0:1B36 MapFindCell
 * WHAT IT DOES: Says where a small tile lies in a layer's tile map, which is 64 tiles wide and 32 high.
 * HOW: The tile map is two screens of 32 by 32 beside each other; the right one starts 1024 entries on.
 * WAITS: no.
 * Entry: a: the row; y: the column, 0 to 63. Exit: a: the entry's number.
 */
u16 MapFindCell(u16 a, u16 y)
{
    u16 column = y;

    wr16(field_scratch_word, (u16)(a << 5));
    if (column < 32) {
        return (u16)(column + rd16(field_scratch_word));
    }
    return (u16)((u16)(column - 32) + rd16(field_scratch_word) + 0x0400);
}

/* The column in the first layer's tile map where a map tile's left half is. */
static u16 tile_column(u16 tile)
{
    u16 column = (u16)(tile * 2 - rd16(field_scratch_count));

    return (u16)(column + rd16(layer1_map_column)) & 0x3F;
}

/* The row where a map tile's upper half is. */
static u16 tile_row(u16 tile)
{
    u16 row = (u16)(tile * 2 - rd16(field_scratch_row));

    return (u16)(row + rd16(layer1_map_row)) & 0x1F;
}

/* Video addresses are listed for the vertical blank, two bytes each. */
static void list_cell(u32 to, u16 column, u16 row)
{
    u16 cell = MapFindCell(row, column);

    wr16(to, (u16)(cell + rd16(background_map_places)));
}

/* The four small tiles of a map tile. */
static void list_map_tile(u32 to, u16 column, u16 row)
{
    u16 right = (u16)(column + 1) & 0x3F;
    u16 lower = (u16)(row + 1) & 0x1F;

    list_cell(to, column, row);
    list_cell(to + 2, right, row);
    list_cell(to + 4, column, lower);
    list_cell(to + 6, right, lower);
}

static void keep_view_corner(void)
{
    wr16(field_scratch_count, rd16(view_left));
    wr16(field_scratch_row, rd16(view_top));
}

/* The tiles of a door, column after column and each from the foot up. */
static void list_door(u16 left, u16 width, u16 height)
{
    u32 to = tall_change_places;

    keep_view_corner();
    for (u16 across = 0; across < width; across++) {
        for (u16 up = 0; up < height; up++) {
            u16 column = tile_column((u16)(rd16(door_x) + left + across));
            u16 row = tile_row((u16)(rd16(door_y) - up));
            list_map_tile(to, column, row);
            to += 8;
        }
    }
    set8(tile_changes_wanted, SEND_DOOR);
}

/* The map tiles of a wide door each become the next number, which is the open one. It goes to and fro
   from the foot the door was asked for by. */
static void open_wide_door(u16 at, u8 tile, u16 across, u16 height)
{
    wr8(layer1_map + at, (u8)(tile + 1));
    at = (u16)(at + across);
    inc8(layer1_map + at);
    for (u16 up = 1; up < height; up++) {
        across = (u16)-across;
        at = (u16)(at - MAP_ROW);
        inc8(layer1_map + at);
        at = (u16)(at + across);
        inc8(layer1_map + at);
    }
}

/* Opens the door whose foot is at the place asked for, if there is a closed one. */
static void open_door(void)
{
    enum { LEFTWARD = 0xFFFF, RIGHTWARD = 1 };
    u16 at;
    u8 tile;

    clear8(field_requests, ASK_DOOR);
    FieldRememberDoor();
    at = rd16(door_x);
    tile = rd8(layer1_map + at);
    switch (tile) {
    case DOOR_NARROW:
        wr8(layer1_map + at, DOOR_NARROW + 1);
        inc16(layer1_map + (u16)(at - MAP_ROW));
        wr8(tall_change_width, 0);
        FieldPlayDoorSound();
        list_door(0, 1, 2);
        break;
    case DOOR_RIGHT:
        open_wide_door(at, tile, RIGHTWARD, 2);
        wr8(tall_change_width, 1);
        FieldPlayDoorSound();
        list_door(0, 2, 2);
        break;
    case DOOR_LEFT:
        open_wide_door(at, tile, LEFTWARD, 2);
        FieldPlayDoorSound();
        wr8(tall_change_width, 1);
        list_door(LEFTWARD, 2, 2);
        break;
    case DOOR_HIGH_RIGHT:
        open_wide_door(at, tile, RIGHTWARD, 3);
        FieldPlayDoorSound();
        wr8(tall_change_width, 2);
        list_door(0, 2, 3);
        break;
    case DOOR_HIGH_LEFT:
        open_wide_door(at, tile, LEFTWARD, 3);
        FieldPlayDoorSound();
        wr8(tall_change_width, 2);
        list_door(LEFTWARD, 2, 3);
        break;
    default:
        break;
    }
}

/* Opens the chest at the place asked for: sound, and the open one's picture if the map has a chest there. */
static void open_chest(void)
{
    u16 at, column, row;
    u8 tile;

    wr8(single_change_kind, 0);
    clear8(field_requests, ASK_CHEST);
    FieldPlayChestSound();
    at = rd16(chest_x);
    tile = rd8(layer1_map + at);
    if (tile != CHEST) {
        inc8(single_change_kind);
        if (tile != CHEST_2) {
            return;
        }
    }
    wr8(layer1_map + at, (u8)(tile + 1));
    keep_view_corner();
    column = tile_column(at);
    row = tile_row(rd16(chest_y));
    list_map_tile(single_change_places, column, row);
    set8(tile_changes_wanted, SEND_CHEST);
}

/* Fades out and goes to the place asked for. Where the party left this one is kept, facing the other way. */
static void leave_place(void)
{
    u8 brightness = rd8(field_brightness);
    u16 leader;

    if (brightness != 0 && !(brightness & 0x80)) {
        dec8(field_brightness);
        return;
    }
    FieldDarkenScreen();
    wr16(left_place_number, rd16(place_number));
    leader = rd16(leader_object);
    wr8(left_x, rd8(object_map_column + leader));
    wr8(left_y, rd8(object_map_row + leader));
    wr8(left_facing, rd8(object_facing + leader) ^ 1);
    wr16(place_number, rd16(exit_place_number));
    wr16(arrival_column, rd16(exit_position));
    wr8(entry_facing, rd8(exit_facing));
    FieldEnter();
}

/* Fades out and opens the menu a script has asked for. */
static void open_menu(void)
{
    enum { CHOOSE_FILE = 0, EXCHANGE = 5, SAVE = 6 };
    struct r_x16_c kept;
    u16 argument;
    u8 brightness, asked, menu, control;

    for (;;) {
        brightness = rd8(field_brightness);
        if (brightness == 0 || brightness & 0x80) {
            break;
        }
        dec8(field_brightness);
        control = rd8(player_control);
        wr8(player_control, 0);
        MapWalkAndScroll();
        wr8(player_control, control);
        FieldMoveColoursEntry();
        FieldWaitForBlank();
    }
    FieldDarkenScreen();
    kept = FieldLeaveForMenu();
    argument = kept.x;
    asked = rd8(script_menu_wanted);
    if (asked == 0) {
        FieldOpenExchange();
        return;
    }
    if (asked & 0x80) {
        argument = asked & 0x3F;
        menu = rd8(script_menu_wanted) >> 6;
    } else {
        menu = asked & 1 ? CHOOSE_FILE : SAVE;
    }
    if (MenuOpenEntry(menu, argument)) {
        return;
    }
    FieldDarkenScreen();
    FieldHookBlank();
    FieldHookLine();
    FieldComeBackFromMenu();
    ObjectSpritesClear();
    clear8(field_requests, ASK_MENU);
    set8(field_requests_done, DONE_MENU);
    FieldShowAgain();
}

/* The two tile maps the first layer goes to and fro between. */
static void swap_first_layer(void)
{
    u16 shown = rd16(background_map_places);

    wr16(background_map_places, rd16(background_map_places + 6));
    wr16(background_map_places + 6, shown);
}

/* The vertical blank sends the tile map just built; then the edges the map scrolls on with are made anew. */
static void send_changed_layer(u8 which)
{
    FieldBuildLines();
    wr8(map_uploads_wanted, which);
    wr8(layers_to_redraw, 0);
    FieldWaitForBlank();
    FieldBuildLines();
    MapDrawRightColumns();
    FieldWaitForBlank();
}

/* Copies a piece of the map to another place on it, and shows the layers it changed again. */
static void change_map(void)
{
    u8 layers;

    clear8(field_requests, ASK_MAP_CHANGE);
    wr8(view_align_step, 1);
    for (;;) {
        MapAlignViewToTile();
        FieldRunObjects();
        if (rd8(view_align_step) == 0) {
            break;
        }
        FieldWaitForBlank();
    }
    MapCopyBlock(0xFE);
    FieldMoveColoursEntry();
    FieldWaitForBlank();
    layers = rd8(layers_to_redraw);
    switch (layers) {
    case 1:
        MapDrawLayer1();
        MapRestartLayer1();
        send_changed_layer(1);
        break;
    case 2:
        MapDrawLayer2();
        MapRestartLayer2();
        send_changed_layer(2);
        break;
    case 3:
        MapDrawLayer1();
        FieldBuildLines();
        wr8(map_uploads_wanted, 3);
        wr8(layers_to_redraw, 0);
        FieldWaitForBlank();
        MapDrawLayer2();
        swap_first_layer();
        MapRestartLayer1();
        MapRestartLayer2();
        FieldBuildLines();
        wr8(map_uploads_wanted, 2);
        FieldWaitForBlank();
        MapDrawLayer1();
        swap_first_layer();
        MapRestartLayer1();
        FieldBuildLines();
        wr8(map_uploads_wanted, 1);
        FieldWaitForBlank();
        FieldBuildLines();
        MapDrawRightColumns();
        FieldWaitForBlank();
        break;
    case 4:
        MapDrawLayer3();
        MapRestartLayer3();
        send_changed_layer(4);
        break;
    default:
        break;
    }
}

/* Runs a battle from the first sprite to the return on the map. */
static void fight(void)
{
    bool nobody = FieldPrepareBattle();

    if (nobody) {
        clear8(field_requests, ASK_BATTLE);
        set8(field_requests_done, DONE_BATTLE);
        FieldStandStillFrame();
        return;
    }
    FieldDriftLayers();
    set8(line_table_state, 0x80);
    FieldBuildLines();
    clear8(line_table_state, 0x80);
    FieldWaitForBlank();
    BattleGfxStartEntry();
    FieldHookBlank();
    FieldHookLine();
    clear8(field_requests, ASK_BATTLE);
    set8(field_requests_done, DONE_BATTLE);
    FieldReturnFromBattle();
    FieldReopenDoors();
    ObjectTileRoomClear();
    FieldStandStillFrame();
}

/*
 * @routine C0:0C76 FieldDoRequests
 * WHAT IT DOES: Goes on with fades and does what scripts and the player have asked for: go to another
 * place, open a menu, open a door, open a chest, move a piece of the map, start a battle.
 * HOW: Each wish is a bit in one byte, and most are noted as done in the next one, where the scripts look
 * for it. Leaving and menus come first and nothing else is done in that turn. An open door or chest is
 * the map tile's number plus 1; the vertical blank draws it from the list of video addresses written
 * here. A door can be one tile wide or two, and two tiles high or three. Before a piece of the map
 * changes, the view is moved to a whole tile. If layers 1 and 2 change together, the first is built in a
 * spare tile map and shown from there until both are done.
 * WAITS: the vertical blank in some of them: once for each step of a fade, for a changed map three times
 * and more; and as long as a menu or a battle goes on.
 * Entry: nothing. Exit: nothing. Leaving a place does not come back.
 */
void FieldDoRequests(void)
{
    u8 going_on = rd8(field_requests_done);
    u8 asked;

    if (going_on != 0) {
        if (going_on & FADE_BRIGHTNESS) {
            FieldFadeBrightness();
            going_on = rd8(field_requests_done);
        }
        if (going_on & FADE_COLOUR) {
            FieldFadeColour();
        }
    }
    asked = rd8(field_requests);
    if (asked == 0) {
        return;
    }
    if (asked & ASK_LEAVE) {
        leave_place();
        return;
    }
    if (asked & ASK_MENU) {
        open_menu();
        return;
    }
    if (asked & ASK_DOOR) {
        open_door();
    }
    if (rd8(field_requests) & ASK_CHEST) {
        open_chest();
    }
    asked = rd8(field_requests);
    if (asked & ASK_MAP_CHANGE) {
        change_map();
        return;
    }
    if (asked & ASK_BATTLE) {
        fight();
    }
}

/*
 * @routine C0:28AA FieldForgetDoors
 * WHAT IT DOES: Empties the list of doors opened in this place.
 * HOW: 16 words, one for each door, are set to $8080.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldForgetDoors(void)
{
    for (u16 i = 0; i < 2 * DOORS_KEPT; i += 2) {
        wr16(doors_opened + i, 0x8080);
    }
}

/*
 * @routine C0:28C0 FieldRememberDoor
 * WHAT IT DOES: Notes a door as opened, so that it is open again when the map is loaded after a menu or a
 * battle.
 * HOW: Goes through the list to the first empty entry, or stops where the door already stands. With 16
 * doors in the list nothing is noted.
 * WAITS: no.
 * Entry: the door's place, in work RAM. Exit: nothing.
 */
void FieldRememberDoor(void)
{
    for (u16 i = 0; i < 2 * DOORS_KEPT; i += 2) {
        u16 door = rd16(doors_opened + i);
        if (door & 0x8000) {
            wr16(doors_opened + i, rd16(door_x));
            return;
        }
        if (door == rd16(door_x)) {
            return;
        }
    }
}

/*
 * @routine C0:28E1 FieldReopenDoors
 * WHAT IT DOES: Opens all noted doors again on a map that was just loaded.
 * HOW: One call for each entry, up to the first empty one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldReopenDoors(void)
{
    for (u16 i = 0; i < 2 * DOORS_KEPT; i += 2) {
        u16 door = rd16(doors_opened + i);
        if (door & 0x8000) {
            return;
        }
        FieldReopenDoor(door);
    }
}

/*
 * @routine C0:28F9 FieldReopenDoor
 * WHAT IT DOES: Puts the open door's tiles on the map where the closed ones are, without sound or
 * drawing.
 * HOW: The tile at the door's foot says which kind it is; all its tiles have fixed numbers. Any other
 * tile there is left alone.
 * WAITS: no.
 * Entry: a: the door's place, column in the low byte and row in the high. Exit: nothing.
 */
void FieldReopenDoor(u16 a)
{
    u16 foot = a;
    u16 beside, above;
    u8 tile = rd8(layer1_map + foot);

    switch (tile) {
    case DOOR_NARROW:
        wr8(layer1_map + foot, DOOR_NARROW + 1);
        wr8(layer1_map + (u16)(foot - MAP_ROW), 0xE7);
        break;
    case DOOR_RIGHT:
        beside = (u16)(foot + 1);
        above = (u16)(beside - MAP_ROW);
        wr8(layer1_map + foot, DOOR_RIGHT + 1);
        wr8(layer1_map + beside, 0xEF);
        wr8(layer1_map + above, 0xEB);
        wr8(layer1_map + (u16)(above - 1), 0xE9);
        break;
    case DOOR_LEFT:
        beside = (u16)(foot - 1);
        above = (u16)(beside - MAP_ROW);
        wr8(layer1_map + foot, DOOR_LEFT + 1);
        wr8(layer1_map + beside, 0xED);
        wr8(layer1_map + above, 0xE9);
        wr8(layer1_map + (u16)(above + 1), 0xEB);
        break;
    case DOOR_HIGH_RIGHT:
        beside = (u16)(foot + 1);
        above = (u16)(beside - MAP_ROW);
        wr8(layer1_map + foot, DOOR_HIGH_RIGHT + 1);
        wr8(layer1_map + beside, 0xFD);
        wr8(layer1_map + above, 0xF9);
        wr8(layer1_map + (u16)(above - 1), 0xF7);
        above = (u16)(above - 1 - MAP_ROW);
        wr8(layer1_map + above, 0xF3);
        wr8(layer1_map + (u16)(above + 1), 0xF5);
        break;
    case DOOR_HIGH_LEFT:
        beside = (u16)(foot - 1);
        above = (u16)(beside - MAP_ROW);
        wr8(layer1_map + foot, DOOR_HIGH_LEFT + 1);
        wr8(layer1_map + beside, 0xFB);
        wr8(layer1_map + above, 0xF7);
        wr8(layer1_map + (u16)(above + 1), 0xF9);
        above = (u16)(above + 1 - MAP_ROW);
        wr8(layer1_map + above, 0xF5);
        wr8(layer1_map + (u16)(above - 1), 0xF3);
        break;
    default:
        break;
    }
}
