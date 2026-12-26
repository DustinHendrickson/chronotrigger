/* Getting a place's event script ready: unpacking it, giving every object its first values, and
   running the start-up part of each object's script. */
#include "ct.h"

enum {
    SCRIPT_LIMIT = 0x1700,      /* unpacked scripts end here; the game's own little ones follow */
    ERROR_NO_SCRIPT = 0x01F0,
    ERROR_SCRIPT_TOO_LONG = 0x000F,
    ERROR_ENEMY_GRAPHICS = 0x4010,
    ENEMY_GRAPHICS_SLOTS = 16
};

/*
 * @routine C0:56A6 EventStartPlace
 * WHAT IT DOES: Sets every object of a place going when the player comes in: clears what the last
 * place left, runs the start-up scripts, and starts the place's music.
 * HOW: Sets the scan lines up to which scripts ($48) and sprites ($78) may take their time in a
 * frame, empties the lists the parts of the field keep, runs the start-up scripts and then the first
 * object's script on from there, and last calls the menu bank's service number 11.
 * WAITS: no.
 * Entry: the script is unpacked. Exit: nothing.
 */
void EventStartPlace(void)
{
    struct r_x8_y8 last;
    u8 y;

    wr16(script_line_limit, 0x0048);
    wr16(pose_line_limit, 0x0078);
    wr8(object_upload_waiting, 0);
    SpriteSlotsFree();
    ObjectPalettesFree();
    ObjectTileRoomClear();
    EventForgetEnemyGraphics();
    ObjectListsClear();
    ObjectStatesClear();
    y = EventStartObjects();
    last = EventRunPlaceScript(y);
    MenuFieldHelperEntry(0x000B, last.x, last.y);
}

/*
 * @routine C0:56D4 EventLoadScript
 * WHAT IT DOES: Unpacks the event script of the place the player is going to.
 * HOW: The place's record gives the number of the script, and a table of 3-byte pointers gives where it
 * lies packed. It is unpacked to the start of the script buffer, its length is checked, and the game's own
 * little scripts are put behind it.
 * WAITS: no.
 * Entry: the place's record is chosen. Exit: nothing.
 */
void EventLoadScript(void)
{
    u16 place = rd16(place_record_offset);
    u16 number = rd16(place_script_number + place);
    u16 entry;
    bool carry = false;

    wr16(field_scratch_word, number);
    entry = add16(number, rd16(field_scratch_word), &carry);
    entry = add16(entry, rd16(field_scratch_word), &carry);
    wr16(unpack_source, rd16(scripts_address + entry));
    wr16(unpack_target, 0x2000);
    wr8(unpack_source_bank, rd8(scripts_bank + entry));
    wr8(unpack_target_bank, 0x7F);
    SystemUnpackDataEntry();
    EventCheckScript();
    EventAddOwnScripts();
}

/* Points the work RAM port at a place in the first 64 KB. */
static void point_port(u16 place)
{
    wr16(WMADDL, place);
}

/* Writes the same pair of bytes `count` times through the port, 256 times for a count of 0. */
static void fill_pairs(u8 count, u8 low, u8 high)
{
    do {
        wr8(WMDATA, low);
        wr8(WMDATA, high);
        count--;
    } while (count != 0);
}

/* One command of an object's script. The table is indexed by twice the command's number. */
static struct r_x16_y8_c run_command(u8 command, u16 at)
{
    u16 index = (u16)(command * 2);

    return EventCommand(index, index, index, at, false);
}

/*
 * @routine C0:5709 EventStartObjects
 * WHAT IT DOES: Gives every object of a place its first values and runs the start-up part of its script,
 * which says who or what the object is, where it stands and how it looks.
 * HOW: Each object has a word in some twenty tables that lie $80 apart. All of them are filled through the
 * work RAM port: the script's position (the first of the object's 16 function pointers), script level 7
 * (nothing running), a turn every 4 frames, no place in the queues, type 7, no tile yet, and so on. Then
 * every object's start-up function is run in one go, up to its first 0 command, without heeding the
 * commands that ask to wait. An object is left out if the high byte of its type has its top bit set, which
 * cannot happen here. A place of no objects would fill 256 of each.
 * WAITS: no.
 * Entry: the script is unpacked. Exit: the low byte of the script position register, as the last routine
 * left it.
 */
u8 EventStartObjects(void)
{
    u16 pointer, limit, object;
    u8 y = 0xFF;

    wr16(video_copy_size, 0x0200);
    wr16(video_copy_from, 0x0200);
    wr8(video_copy_bank, 0x7F);
    FieldClearMemory();

    limit = (u16)(rd8(script_object_count) * 32);
    wr16(field_scratch_word, limit);
    wr16(WMADDL, PTR(object_script_position));
    wr8(WMADDH, 0);
    pointer = 0;
    do {
        wr8(WMDATA, rd8(script_data + pointer));
        wr8(WMDATA, rd8(script_data_high + pointer));
        pointer = (u16)(pointer + 32);
    } while ((s16)(pointer - rd16(field_scratch_word)) < 0);

    point_port(PTR(object_script_level));
    fill_pairs(rd8(script_object_count), 0x07, 0x00);
    point_port(PTR(object_script_delay));
    fill_pairs(rd8(script_object_count), 0x04, 0x00);
    point_port(PTR(object_script_next));
    fill_pairs(rd8(script_object_count), 0x80, 0x80);
    point_port(PTR(object_type));
    fill_pairs(0x3F, 0x80, 0x00);
    point_port(PTR(object_type));
    fill_pairs(rd8(script_object_count), 0x07, 0x00);
    point_port(PTR(object_map_x));
    fill_pairs(rd8(script_object_count), 0x00, 0xFF);
    point_port(PTR(object_map_y));
    fill_pairs(rd8(script_object_count), 0x00, 0xFF);
    point_port(PTR(object_speed));
    fill_pairs(rd8(script_object_count), 0x10, 0x00);
    point_port(PTR(object_command_under_way));
    fill_pairs(rd8(script_object_count), 0x00, 0x01);
    point_port(PTR(object_animation_kind));
    fill_pairs(rd8(script_object_count), 0x00, 0x00);
    point_port(PTR(object_move_switches));
    fill_pairs(rd8(script_object_count), 0x03, 0x00);
    point_port(PTR(object_depth_rule));
    fill_pairs(rd8(script_object_count), 0x80, 0x00);
    point_port(PTR(object_walk_state));
    wr8(WMADDH, 1);
    fill_pairs(rd8(script_object_count), 0x00, 0x00);
    point_port(PTR(object_colour_effect));
    fill_pairs(rd8(script_object_count), 0xFF, 0xFF);

    wr16(video_copy_size, 0x0100);
    wr16(video_copy_from, 0x1900);
    wr8(video_copy_bank, 0x00);
    FieldClearMemory();
    wr16(video_copy_size, 0x15C0);
    wr16(video_copy_from, 0x0580);
    wr8(video_copy_bank, 0x7F);
    FieldClearMemory();

    wr8(script_queue_first, 0x80);
    wr8(script_queue_last, 0x80);
    wr8(pose_queue_first, 0x80);
    wr8(pose_queue_last, 0x80);
    wr16(enemy_tiles_free_place, 0x8000);
    wr8(enemy_tiles_loaded, 0);
    wr16(object_loop_end, (u16)(rd8(script_object_count) * 2));

    object = 0;
    do {
        wr16(object_solidity + object, 0);
        wr16(object_jumps + object, 0);
        if (!(rd16(object_type + object) & 0x8000)) {
            u16 at = rd16(object_script_position + object);
            u8 command;

            wr16(current_object, object);
            while ((command = rd8(script_data + at)) != 0) {
                struct r_x16_y8_c next = run_command(command, at);
                at = next.x;
                y = next.y;
            }
            object = rd16(current_object);
            wr16(object_script_position + object, (u16)(at + 1));
        }
        object = (u16)(object + 2);
    } while (object != rd16(object_loop_end));
    return PartyTrailStart(y);
}

/*
 * @routine C0:5929 EventForgetEnemyGraphics
 * WHAT IT DOES: Empties the list of the enemy graphics this place has loaded.
 * HOW: 16 bytes of $FF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventForgetEnemyGraphics(void)
{
    for (u16 slot = 0; slot < ENEMY_GRAPHICS_SLOTS; slot++) {
        wr8(enemy_tiles_numbers + slot, 0xFF);
    }
}

/*
 * @routine C0:5C90 EventFindEnemyGraphics
 * WHAT IT DOES: Tells whether an enemy's graphics are already loaded for another object, so that they can
 * be shared; if not, notes that this object is the one that loads them.
 * HOW: Looks through a list of 16 graphics numbers, each with the object that loaded it. A list with no
 * empty entry stops the game with the error screen.
 * WAITS: no.
 * Entry: the graphics number and the object at work, in work RAM. Exit: c = already loaded, and then a =
 * the object that has them; otherwise a = this object.
 */
struct r_a8_c EventFindEnemyGraphics(void)
{
    u8 wanted = rd8(field_scratch_place_2);
    u8 object;
    u16 slot;

    for (slot = 0; slot < ENEMY_GRAPHICS_SLOTS; slot++) {
        if (rd8(enemy_tiles_numbers + slot) == wanted) {
            return (struct r_a8_c){ rd8(enemy_tiles_owners + slot), true };
        }
    }
    for (slot = 0; rd8(enemy_tiles_numbers + slot) != 0xFF; ) {
        slot++;
        if (slot == ENEMY_GRAPHICS_SLOTS) {
            FieldErrorScreen(ERROR_ENEMY_GRAPHICS);
            return (struct r_a8_c){ 0xFF, true };    /* not reached: the error screen stays */
        }
    }
    wr8(enemy_tiles_numbers + slot, rd8(field_scratch_place_2));
    object = rd8(current_object);
    wr8(enemy_tiles_owners + slot, object);
    return (struct r_a8_c){ object, false };
}

/*
 * @routine C0:5CC7 EventCheckScript
 * WHAT IT DOES: Makes sure that what was unpacked can be an event script; if not, the error screen comes
 * up.
 * HOW: A buffer that starts with the two bytes that end a line of text (13, 10) is an empty file, not a
 * script. A script must not be longer than $1700 bytes either, because the game's own little scripts lie
 * behind it.
 * WAITS: no.
 * Entry: the script and its length are in work RAM. Exit: nothing.
 */
void EventCheckScript(void)
{
    if (rd8(script_object_count) == 0x0D && rd8(script_data) == 0x0A) {
        FieldErrorScreen(ERROR_NO_SCRIPT);
        return;
    }
    if ((s16)(SCRIPT_LIMIT - rd16(unpacked_size)) < 0) {
        FieldErrorScreen(ERROR_SCRIPT_TOO_LONG);
    }
}

/*
 * @routine C0:5CEC EventAddOwnScripts
 * WHAT IT DOES: Puts the game's own little scripts behind the place's script: what the party's members do
 * when the game itself moves them.
 * HOW: Five block copies: one script in which a follower goes to the leader, then three times the same one,
 * for the three members, in which one walks to a tile (which is filled in later) and turns, and a last
 * short one. Each of the first four copies takes 32 bytes, more than its script is long.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventAddOwnScripts(void)
{
    move_up(own_script_gather, own_script_gather_original, 32);
    move_up(own_script_first, own_script_walk_original, 32);
    move_up(own_script_second, own_script_walk_original, 32);
    move_up(own_script_third, own_script_walk_original, 32);
    move_up(own_script_short, own_script_short_original, 6);
}
