/* Setting up a place: the field's state at the start, what the place's record says to load, the first
   picture of its map, and the fade in. */
#include "ct.h"

enum {
    NOTHING = 0xFF,      /* in a place's record: this part is not there */
    NOBODY = 0x80,       /* no object */
    RECORD_BYTES = 14,
    FULL_BRIGHTNESS = 15
};

/*
 * @routine C0:00F4 FieldLoadPlace
 * WHAT IT DOES: Loads everything a place needs: its record, music, graphics, palettes, map and scripts.
 * HOW: One call for each part, with the screen dark.
 * WAITS: no.
 * Entry: the place's number, in work RAM. Exit: nothing.
 */
void FieldLoadPlace(void)
{
    FieldFindRecord();
    FieldStartMusic();
    FieldLoadTileGraphics();
    MapLoadLayer3Tiles();
    MapLoadColours();
    MapClearLayerState();
    MapLayersLoad();
    FieldLoadTileSet();
    FieldLoadTileSet3();
    EventLoadScript();
    FieldLoadTileAnimationsEntry();
    FieldLoadPaletteAnimationsEntry();
}

/*
 * @routine C0:092B FieldFindRecord
 * WHAT IT DOES: Works out where the record of the place lies in the table of places.
 * HOW: 14 bytes a place, multiplied by the machine from the low 8 bits of the number; bit 8 adds 256
 * records.
 * WAITS: no.
 * Entry: the place's number, in work RAM. Exit: the record's offset, in work RAM.
 */
void FieldFindRecord(void)
{
    bool upper = (rd8(place_number + 1) & 1) != 0;
    u16 offset;

    wr8(WRMPYA, rd8(place_number));
    wr8(WRMPYB, RECORD_BYTES);
    offset = rd16(RDMPYL);
    if (upper) {
        offset = (u16)(offset + 256 * RECORD_BYTES);
    }
    wr16(place_record_offset, offset);
}

/* Unpacks the next of the set's graphics and sends it to video memory. */
static void load_next_graphics(u16 vram)
{
    inc8(field_list_pointer);
    wr16(video_copy_place, vram);
    MapLoadTiles();
}

/*
 * @routine C0:0960 FieldLoadTileGraphics
 * WHAT IT DOES: Loads the graphics the map's first two layers are drawn with.
 * HOW: The place's record names a set of 8 bytes, one for each piece of graphics. Six pieces go one after
 * the other to video memory from word $2000 on, $1000 bytes each and the last $0F80; the rest is another
 * routine's work. A set of $FF is none.
 * WAITS: no.
 * Entry: the record's offset, in work RAM. Exit: nothing.
 */
void FieldLoadTileGraphics(void)
{
    u16 record = rd16(place_record_offset);
    u8 set = rd8(place_tile_set_number + record);

    if (set == NOTHING) {
        return;
    }
    wr8(WRMPYA, set);
    wr8(WRMPYB, 8);
    wr16(field_list_pointer, (u16)(rd16(RDMPYL) + 0x1C00));
    wr8(field_list_pointer_bank, 0xF6);
    wr16(video_copy_place, 0x2000);
    wr16(video_copy_from, 0x3000);
    wr8(video_copy_bank, 0x7E);
    wr8(video_copy_mode, 1);
    wr16(video_copy_size, 0x1000);
    MapLoadTiles();
    wr16(video_copy_place, 0x2800);
    inc8(field_list_pointer);
    MapLoadTiles();
    load_next_graphics(0x3000);
    load_next_graphics(0x3800);
    load_next_graphics(0x4000);
    inc8(field_list_pointer);
    wr16(video_copy_place, 0x4800);
    wr16(video_copy_size, 0x0F80);
    MapLoadTiles();
    inc8(field_list_pointer);
    MapLoadMovingTiles();
}

/* The offset of an entry in a table of 24-bit pointers. */
static u16 pointer_offset(u8 number)
{
    u16 offset;

    wr16(field_scratch_word, number);
    offset = (u16)(number + rd16(field_scratch_word));
    return (u16)(offset + rd16(field_scratch_word));
}

/*
 * @routine C0:09DD FieldLoadTileSet
 * WHAT IT DOES: Unpacks the set of map tiles of the first two layers: which four small tiles make each
 * big one.
 * HOW: The record's set number picks a pointer; the packed data goes to $7E:B000. A set of $FF is none.
 * WAITS: no.
 * Entry: the record's offset, in work RAM. Exit: nothing.
 */
void FieldLoadTileSet(void)
{
    u16 record = rd16(place_record_offset);
    u8 set = rd8(place_tile_set_number + record);
    u16 at;

    if (set == NOTHING) {
        return;
    }
    at = pointer_offset(set);
    wr16(unpack_source, rd16(tile_set_addresses + at));
    wr16(unpack_target, 0xB000);
    wr8(unpack_source_bank, rd8(tile_set_banks + at));
    wr8(unpack_target_bank, 0x7E);
    SystemUnpackDataEntry();
}

/*
 * @routine C0:0A14 FieldLoadTileSet3
 * WHAT IT DOES: Unpacks the set of map tiles of the third layer.
 * HOW: The record's number for that layer picks a pointer; the packed data goes to $7E:C000. Nothing is
 * done for $FF, or when the place has given its third layer up.
 * WAITS: no.
 * Entry: the record's offset, in work RAM. Exit: nothing.
 */
void FieldLoadTileSet3(void)
{
    u16 record, at;
    u8 set;

    if (rd8(layer_3_given_up) != 0) {
        return;
    }
    record = rd16(place_record_offset);
    set = rd8(place_layer_3_set_number + record);
    if (set == NOTHING) {
        return;
    }
    at = pointer_offset(set);
    wr16(unpack_source, rd16(layer_3_set_addresses + at));
    wr16(unpack_target, 0xC000);
    wr8(unpack_source_bank, rd8(layer_3_set_banks + at));
    wr8(unpack_target_bank, 0x7E);
    SystemUnpackDataEntry();
}

/*
 * @routine C0:0A50 FieldDrawMap
 * WHAT IT DOES: Draws the whole visible map for the first time: all its layers go to video memory, with
 * the scroll positions that belong to them.
 * HOW: Marks the treasures of the place on the map, sets the screen registers and the view, then builds
 * each layer's tile map in work RAM and sends it off. A layer that is a still picture is twice as large.
 * The third layer is left out where the map has none or it was given up.
 * WAITS: no; the screen has to be dark.
 * Entry: nothing. Exit: nothing.
 */
void FieldDrawMap(void)
{
    enum { PICTURE_2 = 0x02, PICTURE_3 = 0x04 };
    u8 size;

    MapTreasuresPlane();
    FieldSetScreenRegisters();
    MapScreenSettings();
    MapPlacePicture();
    MapNothing();
    wr16(background_map_places, 0x6000);
    wr16(background_map_places + 2, 0x6800);
    wr16(background_map_places + 4, 0x7000);
    wr16(background_map_places + 6, 0x7800);
    wr8(bg1_map_size, 1);
    wr8(bg2_map_size, 1);
    wr8(bg3_map_size, 1);

    MapDrawLayer1();
    wr16(video_copy_place, rd16(background_map_places));
    MapSendPage();

    MapDrawLayer2();
    wr16(video_copy_place, rd16(background_map_places + 2));
    if (rd8(layers_drawn_whole) & PICTURE_2) {
        MapSendTwoPages();
    } else {
        MapSendPage();
    }

    if (rd8(place_layer_settings) & 1 && rd8(layer_3_given_up) == 0) {
        MapDrawLayer3();
        wr16(video_copy_place, rd16(background_map_places + 4));
        if (rd8(layers_drawn_whole) & PICTURE_3) {
            MapSendTwoPages();
        } else {
            MapSendPage();
        }
    }
    MapDrawRightColumns();
    size = rd8(map_layer_sizes);
    if (size != 0) {
        wr8(bg3_map_size, size);
    }
}

/*
 * @routine C0:0B28 FieldStartPicture
 * WHAT IT DOES: Turns the picture's machinery on after a map was set up: line tables, vertical blank and
 * line interrupts.
 * HOW: Fills the tables, builds one frame of them, then waits for a blank before it enables the
 * interrupts. The line interrupt is asked for at line $D3.
 * WAITS: the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FieldStartPicture(void)
{
    FieldSetLineValues();
    FieldBuildLineTables();
    FieldSetLineChannels();
    while (!(rd8(RDNMI) & 0x80)) {
    }
    wr8(NMITIMEN, 0x81);
    wr16(VTIMEL, 0x00D3);
}

/* 0 into one byte after another. */
static void clear_all(const u32 *places, u16 count)
{
    for (u16 i = 0; i < count; i++) {
        wr8(places[i], 0);
    }
}

/*
 * @routine C0:0B86 FieldResetState
 * WHAT IT DOES: Puts the field's own state back to its starting values before a place is loaded.
 * HOW: First keeps the place's number, coordinates and facing, to which the end of a battle can send the
 * party back. Then one write after another: screen dark, colour neutral, no window, no screen effect, no
 * request, nobody in the party's slots or the characters' slots, control and scrolling allowed, the usual
 * sounds for doors, chests and battles, and the pointers to the shared sprite tables.
 * WAITS: no.
 * Entry: the place's number, coordinates and facing, in work RAM. Exit: nothing.
 */
void FieldResetState(void)
{
    static const u32 first[] = { menu_forbidden, pause_forbidden, field_requests, field_requests_done,
        view_align_step, line_interrupt_off };
    static const u32 second[] = { line_table_state, dialogue_window_place, dialogue_step, speaker_object_high,
        dialogue_list_bank, dialogue_place_wanted, map_copy_layers,
                                  layers_to_redraw, map_uploads_wanted, tile_changes_wanted,
                                      party_placed_flag, layer_3_given_up, choice_state };
    static const u32 table_banks[] = { figure_tiles_list_bank, figure_layouts_list_bank,
        figure_movements_list_bank, figure_durations_list_bank };
    static const u32 nobody[] = { leader_object, second_member_object, third_member_object, character_objects,
        character_objects + 1, character_objects + 2, character_objects + 4,
                                  character_objects + 3, character_objects + 5, character_objects + 6 };

    wr16(last_entry_place, rd16(place_number));
    wr16(last_entry_x, rd16(arrival_column));
    wr8(last_entry_facing, rd8(entry_facing));
    clear_all(first, 6);
    wr8(field_fixed_colour, 0xE0);
    wr8(field_brightness, 0);
    wr8(map_shaking, 0);
    wr8(colour_mixing_window, 0x02);
    wr16(sprite_group_end_second, 0x0900);
    wr16(sprite_group_end_third, 0x0770);
    wr16(sprite_group_ends, 0x08A0);
    for (u16 i = 0; i < 4; i++) {
        wr8(table_banks[i], 0xE4);
    }
    wr8(player_control, 1);
    wr8(map_scrolling_on, 1);
    wr8(script_commands_a_turn, 5);
    wr8(line_effect_channels, 0x5F);
    clear_all(second, 13);
    wr8(choice_line, 0x80);
    wr8(screen_effect, 0);
    wr8(field_state_switches, 0);
    wr16(dialogue_list, 0);
    wr16(figure_tiles_list_at, rd16(figure_tiles_list));
    wr16(figure_layouts_list_at, rd16(figure_layouts_list));
    wr16(figure_movements_list_at, rd16(figure_movements_list));
    wr16(figure_durations_list_at, rd16(figure_durations_list));
    wr16(script_action_pressed, 0);
    wr16(screen_palettes, 0);
    wr16(still_frame_count, 0);
    for (u16 i = 0; i < 10; i++) {
        wr8(nobody[i], NOBODY);
    }
    wr8(known_party, rd8(party_members));
    wr8(known_party + 1, rd8(party_members + 1));
    wr8(known_party + 2, rd8(party_members + 2));
    wr8(talk_object, NOBODY);
    wr8(large_picture_object, NOBODY);
    wr8(leader_height, 1);
    wr8(door_sound, 0x53);
    wr8(chest_sound, 0x65);
    wr8(battle_song, 0x45);
    wr8(battle_setup_flags, 0);
    wr8(window_setting_bg12, 0);
    wr8(window_setting_bg34, 0);
    wr8(window_setting_sprites, 0);
    wr8(map_layer_sizes, 0);
    wr8(field_random_index, rd8(play_time_frames));
}

/* One step brighter; the map scrolls as if the player had no control. */
static void brighten_a_step(void)
{
    u8 control;

    inc8(field_brightness);
    control = rd8(player_control);
    wr8(player_control, 0);
    MapWalkAndScroll();
    wr8(player_control, control);
}

/* The compare of the fades: the top bit of the difference. */
static bool not_full_yet(void)
{
    return ((u8)(rd8(field_brightness) - FULL_BRIGHTNESS) & 0x80) != 0;
}

/*
 * @routine C0:2824 FieldShowAgain
 * WHAT IT DOES: Shows the map again after a menu: builds the picture and fades it in while the objects
 * stand still.
 * HOW: Raises the brightness by one each frame up to 15. The fade is left out when a flag forbids it; the
 * flag is cleared here, and the game's clock runs again.
 * WAITS: the vertical blank, once for each step.
 * Entry: nothing. Exit: nothing.
 */
void FieldShowAgain(void)
{
    if (FieldBuildPicture()) {
        do {
            brighten_a_step();
            FieldBuildLines();
            FieldWaitForBlank();
        } while (not_full_yet());
    }
    wr8(no_fade_in, 0);
    wr8(play_time_stopped, 0);
}

/*
 * @routine C0:2848 FieldShowPlace
 * WHAT IT DOES: Shows a place that was just entered: builds the picture and fades it in while the objects
 * already act.
 * HOW: As the fade after a menu, but with a full frame of the objects in each step.
 * WAITS: the vertical blank, once for each step.
 * Entry: nothing. Exit: nothing.
 */
void FieldShowPlace(void)
{
    if (FieldBuildPicture()) {
        do {
            brighten_a_step();
            FieldRunObjects();
            FieldWaitForBlank();
        } while (not_full_yet());
    }
    wr8(no_fade_in, 0);
    wr8(play_time_stopped, 0);
}

/*
 * @routine C0:286C FieldBuildPicture
 * WHAT IT DOES: Builds the complete picture of the field with the screen still dark: opened doors, map,
 * objects' graphics and sprites, window graphics, and the interrupts.
 * HOW: One call after another, and then the first frame.
 * WAITS: the vertical blank.
 * Entry: nothing. Exit: true when the picture is to be faded in, false when a flag forbids it.
 */
bool FieldBuildPicture(void)
{
    FieldReopenDoors();
    FieldDrawMap();
    SpriteSlotsFree();
    ObjectPalettesFree();
    ObjectTileRoomClear();
    ObjectListsClear();
    ObjectStatesClear();
    ObjectsShowAtStart();
    WindowLoadFrameTiles();
    MapLoadWindowColours();
    FieldMakeWindowFrame();
    WindowSendTiles();
    FieldMakeLetterMap();
    WindowSendOtherTiles();
    FieldLoadSmallSprites();
    SpriteFirstFourHide();
    WindowLoadPointerTiles();
    FieldStartPicture();
    FieldWaitForBlank();
    return rd8(no_fade_in) == 0;
}
