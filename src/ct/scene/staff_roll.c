/* The staff roll: scenes 12 and 13, where it runs over drifting stars, and the same roll at the end of the
   ending flight. The text lies in the program; line by line it goes into the map of the letters' layer. */
#include "ct.h"

enum {
    LETTERS_MAP = 0x4800,                   /* where the map lies in video memory */
    LETTERS_PRIORITY = VER(0x9E7A, 0x9E0A), /* a byte of the program with the letters' tile bits in it */
    LINE_CHANNELS = VER(0x9023, 0x8FB3),
    TEXT_SHORT = VER(0xAB1A, 0xAAAA),
    TEXT_FULL = VER(0xB099, 0xB029),
    SCRIPT_OF_THE_ROLL = VER(0x93E3, 0x9373),
    SCRIPT_AFTER_THE_ROLL = VER(0x9415, 0x93A5),
    TASK_LINE_UPLOAD = VER(0x9EFC, 0x9E8C),
    TASK_DRIFT = VER(0x98AC, 0x983C),
    LINE_BEFORE_FIRST = 0xFFE0,
    LINE_BYTES = 0x20,
    LAYER_TWO_DOWN = 0x10,                  /* which scroll register the layer's height goes to */
    LAYER_THREE_DOWN = 0x12,
    SKIP_WHEN_SET = 0xB0,                   /* the two forms of the branch that slows the roll down */
    SKIP_WHEN_CLEAR = 0x90
};

/* Empties the map of the letters' layer and gives all its places the letters' tile bits. */
static u16 clear_letters_map(void)
{
    wr16(VMADDL, LETTERS_MAP);
    wr8(VMAIN, 0);
    SceneClearVideoLowBytes(0x0400);
    wr16(VMADDL, LETTERS_MAP);
    wr16(DAS7L, 0x0400);
    wr16(DMAP7, 0x1908);
    wr16(A1T7L, LETTERS_PRIORITY);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0x80);
    return SceneSetLineTransfers(LINE_CHANNELS);
}

/* One direction of the stars' drift: when its time is up it gets a new speed and a new time. */
static struct r_a16_x16_c drift(u32 frames, u32 speed, struct r_a16_x16_c random)
{
    if (dec16(frames) == 0) {
        random = SceneRollRandomDrift(random.a, random.x, random.c);
        wr16(speed, random.x);
        wr16(frames, random.a);
    }
    return random;
}

/*
 * @routine 7E:8D56 SceneRollStartInFlight
 * WHAT IT DOES: Starts the full staff roll at the end of the ending flight.
 * HOW: Sends the letters' tiles that have waited in work RAM, empties the letters' map, sets the start of the
 * text and the picture registers: mode 4, the letters as the second layer. The task then ends itself.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneRollStartInFlight(u16 task)
{
    wr16(VMADDL, 0x4000);
    wr8(VMAIN, 0x80);
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, 0x0200);
    wr8(A1B7, 0x7F);
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, 0x80);
    clear_letters_map();
    wr8(line_table_channels, 0x01);
    wr16(scene_work_4a, TEXT_FULL);
    wr16(player_screen_y_or_roll_line, LINE_BEFORE_FIRST);
    wr8(BG2HOFS, 0);
    wr8(BG2HOFS, 0);
    wr8(BG12NBA, 0x46);
    wr8(BG34NBA, 0x00);
    wr8(BG1SC, 0x44);
    wr8(BG2SC, 0x48);
    wr8(BG3SC, 0x60);
    wr8(BGMODE, 4);
    wr8(CGADSUB, 0x82);
    wr16(TM, 0x0013);
    wr16(TMW, 0x0000);
    SceneEndBlankTask(task);
    return true;
}

/*
 * @routine 7E:8E95 SceneRollStartSlow
 * WHAT IT DOES: Begins scene 12, the staff roll over stars that drift slowly.
 * HOW: Turns the branch in the text's routine round, so that the roll moves in the other half of the fields.
 * Goes on into the part both staff rolls share.
 * WAITS: no.
 * Entry: carry goes into the first random number. Exit: nothing.
 */
void SceneRollStartSlow(bool carry)
{
    wr16(object_b_work_00, 0xFFFE);
    wr8(SETINI, 0x01);
    wr8(VER(roll_field_branch, roll_field_branch_jp), SKIP_WHEN_SET);
    SceneRollStart(SKIP_WHEN_SET, carry);
}

/*
 * @routine 7E:8EA8 SceneRollStartFast
 * WHAT IT DOES: Begins scene 13, the staff roll that runs eight dots a frame over fast stars.
 * HOW: Sends the sound program a command first (246 with a 1), sets the mark for the fast roll and goes on
 * into the part both staff rolls share.
 * WAITS: for the sound program to take the command.
 * Entry: nothing. Exit: nothing.
 */
void SceneRollStartFast(void)
{
    struct r_a8_c left;

    wr8(sound_command, 0xF6);
    wr8(sound_value_1, 0x01);
    left = SceneSoundDirect();
    inc8(figure_turn_or_roll_fast);
    wr16(object_b_work_00, 0xFFF9);
    SceneRollStart(left.a, left.c);
}

/*
 * @routine 7E:8EBE SceneRollStart
 * WHAT IT DOES: Sets up the staff roll over the stars: stars, letters, colors, script, registers and music.
 * HOW: The stars are scattered at random. The letters are the third layer here, so the text's upload task is
 * told, in its own instructions, to scroll that one.
 * WAITS: no.
 * Entry: a, carry what the first random number is mixed with. Exit: nothing.
 */
void SceneRollStart(u8 a, bool carry)
{
    u16 y;

    SceneStarsScatter(a, carry);
    FieldClearPaletteSlotsEntry();
    wr16(unpack_target_high, 0x0000);
    wr16(scene_scratch, 0x0020);
    SceneCopyPiece(VER(0x00A8, 0x00AE), PTR(screen_palettes + 32), 0x0000);
    SceneUnpackToHighRam();
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x6000);
    SceneUnpack(0x00D5);
    SceneSendUnpacked();
    wr16(VMADDL, 0x4600);
    SceneUnpack(0x0033);
    SceneSendUnpacked();
    wr16(VMADDL, 0x4000);
    SceneUnpack(VER(0x00AE, 0x00B4));
    wr16(unpacked_size, 0x0200);
    SceneSendUnpacked();
    wr16(VMADDL, 0x5000);
    SceneUnpack(VER(0x008D, 0x0093));
    SceneSendUnpacked();
    wr16(unpack_target_high, 0x0000);
    wr16(scene_scratch, 0x0020);
    SceneCopyPiece(0x0039, PTR(screen_palettes + 288), 0x0000);
    SceneSetTextColors();
    SceneCopyColours();
    y = clear_letters_map();
    wr8(line_table_channels, 0x01);
    ScenePictureNextScript();
    wr16(object_a_script, SCRIPT_OF_THE_ROLL);
    SceneObjectA(y);
    wr8(VER(roll_scroll_register_1, roll_scroll_register_1_jp), LAYER_THREE_DOWN);
    wr8(VER(roll_scroll_register_2, roll_scroll_register_2_jp), LAYER_THREE_DOWN);
    wr8(BG1HOFS, 0x90);
    wr8(BG1HOFS, 0);
    wr8(BG1VOFS, 0x48);
    wr8(BG1VOFS, 0);
    wr8(BG12NBA, 0x05);
    wr8(BG34NBA, 0x04);
    wr8(BG1SC, 0x60);
    wr8(BG3SC, 0x48);
    wr8(BGMODE, 1);
    wr8(CGADSUB, 0x84);
    wr16(TM, 0x0014);
    wr16(TMW, 0x0000);
    wr16(scene_work_4a, TEXT_SHORT);
    wr16(player_screen_y_or_roll_line, LINE_BEFORE_FIRST);
    SceneStartMusic(0x1B);
}

/*
 * @routine 7E:9897 SceneRollStartDrift
 * WHAT IT DOES: Gives the drift of the stars its first times, one for each direction, and hands over to the
 * task that keeps it going.
 * HOW: Takes the task's own place in the list with the next one.
 * WAITS: no.
 * Entry: a, x registers and carry the random numbers are mixed with, y a register that is handed on, task the
 * offset in the list the loop had saved. Exit: y as the rest of the loop left it; drop true: the loop's
 * return address is dropped.
 */
struct r_y16_drop SceneRollStartDrift(u16 a, u16 x, u16 y, bool carry, u16 task)
{
    struct r_a16_x16_c random;

    random = SceneRollRandomDrift(a, x, carry);
    wr16(figure_tile_or_drift_x_frames, random.a);
    random = SceneRollRandomDrift(random.a, random.x, random.c);
    wr16(figure_shown_or_drift_y_frames, random.a);
    random = SceneRollRandomDrift(random.a, random.x, random.c);
    wr16(drift_depth_frames, random.a);
    y = SceneReplaceFrameTask(TASK_DRIFT, y, task);
    return (struct r_y16_drop){ y, true };
}

/*
 * @routine 7E:98AC SceneRollDrift
 * WHAT IT DOES: Lets the stars behind the staff roll change their course now and then.
 * HOW: Across, down and towards the viewer each have a countdown; when one runs out a new speed and a new
 * time are thrown. If all three speeds are zero the stars get one towards the viewer, so that they never
 * stand still.
 * WAITS: no.
 * Entry: a, x registers and carry the random numbers are mixed with. Exit: nothing.
 */
void SceneRollDrift(u16 a, u16 x, bool carry)
{
    struct r_a16_x16_c random = { a, x, carry };

    random = drift(figure_tile_or_drift_x_frames, object_b_work_02, random);
    random = drift(figure_shown_or_drift_y_frames, object_b_work_04, random);
    drift(drift_depth_frames, object_b_work_00, random);
    if (rd16(object_b_work_02) != 0) {
        return;
    }
    if (rd16(object_b_work_04) != 0) {
        return;
    }
    if (rd16(object_b_work_00) == 0) {
        inc16(object_b_work_00);
    }
}

/*
 * @routine 7E:98E3 SceneRollRandomDrift
 * WHAT IT DOES: Throws a speed from -4 to 3 and a time from 1 to 1024 frames.
 * HOW: Two random numbers of 16 bits, cut to size. The first goes into the second.
 * WAITS: no.
 * Entry: a, x registers and carry the random numbers are mixed with. Exit: a the time, x the speed, and the
 * second random number's carry.
 */
struct r_a16_x16_c SceneRollRandomDrift(u16 a, u16 x, bool carry)
{
    struct r_a16_c random = SceneRandom_a16(a, x, carry, 0x00);
    u16 number = random.a & 7;

    x = (u16)(number - 4);
    random = SceneRandom_a16(x, x, number >= 4, 0x00);
    number = random.a & 0x03FF;
    return (struct r_a16_x16_c){ (u16)(number + 1), x, random.c };
}

/*
 * @routine 7E:996F SceneRollWaitForEnd
 * WHAT IT DOES: Sends the object to the script for what comes after the staff roll, once the text is at its
 * end.
 * HOW: Looks at the mark the text's routine makes and changes the object's place in its script.
 * WAITS: no; the script calls it every frame.
 * Entry: page the direct page of the object whose script asks. Exit: nothing.
 */
void SceneRollWaitForEnd(u16 page)
{
    if ((rd16(roll_over) & 0xFF) != 0) {
        wr16(AT(0x00, page + 0x20), SCRIPT_AFTER_THE_ROLL);
    }
}

/*
 * @routine 7E:999C SceneFlightMoveStars
 * WHAT IT DOES: Moves the stars of the ending flight and draws them behind the sprites that are there
 * already.
 * HOW: The stars take the sprites from the 65th on. If fewer are in use the open byte of the list's last part
 * is finished first. Goes on into the routine for the stars.
 * WAITS: no.
 * Entry: x a register the random numbers are mixed with. Exit: the Y register as the stars' routine left it.
 */
u16 SceneFlightMoveStars(u8 x)
{
    bool carry = true;

    if ((u16)(rd16(sprite_list_next) - 0x0100) & 0x8000) {
        struct r_x8_c left = SceneFinishHighTable();

        x = left.x;
        carry = left.c;
        wr16(sprite_list_next, 0x0100);
        wr16(sprite_bits_next, 0x0910);
    }
    return SceneStarsMove(x, carry);
}

/*
 * @routine 7E:9E7B SceneRollStep
 * WHAT IT DOES: Moves the staff roll up and, every sixteenth frame, gets the next line of its text ready.
 * HOW: A line is 32 bytes, cleared first; the text starts at the ninth. In the text 0 is followed by two
 * bytes that are skipped, a slash ends the line and a backslash the whole text. A letter's tile is its code
 * less 64, and a blank is tile 0. Normally the layer moves up a dot in every second field; which of the two
 * is up to the branch the start of the scene has written into the routine. The fast roll moves eight dots and
 * takes a line every frame. At the end of the text the mark for the script is made, the upload task is taken
 * out of its list and this one ends itself.
 * WAITS: no.
 * Entry: y a register that is handed on, task the offset in the list the loop had saved. Exit: y, or what the
 * clearing or the rest of the loop left in it; drop true at the end of the text: the loop's return address is
 * dropped.
 */
struct r_y16_drop SceneRollStep(u16 y, u16 task)
{
    u16 text, line;
    bool field, skip;

    if (rd16(figure_turn_or_roll_fast) != 0 || (rd16(frame_count) & 0x000F) == 0) {
        move_up(roll_line, object_tiles_bank_1, LINE_BYTES);
        y = PTR(roll_line) + LINE_BYTES;
        wr8(WMADDH, 0);
        wr16(WMADDL, PTR(roll_line) + 8);
        text = rd16(scene_work_4a);
        for (;;) {
            u8 letter = rd8(scene_over_or_bank_start + text);

            text++;
            if (letter == '/') {
                break;
            }
            if (letter == '\\') {
                inc8(roll_over);
                SceneRemoveBlankTask(TASK_LINE_UPLOAD);
                y = SceneEndFrameTask(y, task);
                return (struct r_y16_drop){ y, true };
            }
            if (letter == 0) {
                text = (u16)(text + 2);
                continue;
            }
            if (letter == ' ') {
                letter = '@';
            }
            wr8(WMDATA, (u8)(letter - '@'));
        }
        wr16(scene_work_4a, text);
        line = (u16)(rd16(player_screen_y_or_roll_line) + LINE_BYTES);
        wr16(player_screen_y_or_roll_line, (u16)((line & 0x03E0) + LETTERS_MAP));
    }
    if ((rd16(figure_turn_or_roll_fast) & 0xFF) != 0) {
        wr16(scene_work_46, (u16)(rd16(scene_work_46) + 8));
        return (struct r_y16_drop){ y, false };
    }
    field = (rd16(STAT77) & 0x8000) != 0;
    skip = rd8(VER(roll_field_branch, roll_field_branch_jp)) == SKIP_WHEN_CLEAR ? !field : field;
    if (!skip) {
        inc16(scene_work_46);
    }
    return (struct r_y16_drop){ y, false };
}

/*
 * @routine 7E:9EFC SceneRollUploadLine
 * WHAT IT DOES: Sends the line of the staff roll that is ready to the letters' map and scrolls the layer.
 * HOW: 32 bytes into the low halves of the map's words. Which layer is scrolled stands in the two
 * instructions: the second in the ending flight, the third over the stars.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneRollUploadLine(void)
{
    u8 scroll;

    wr16(VMADDL, rd16(player_screen_y_or_roll_line));
    wr16(DAS7L, LINE_BYTES);
    wr16(DMAP7, 0x1800);
    wr16(A1T7L, PTR(roll_line));
    wr8(A1B7, 0);
    wr8(VMAIN, 0);
    wr8(MDMAEN, 0x80);
    scroll = rd8(scene_work_46);
    wr8(BG2VOFS - LAYER_TWO_DOWN + rd8(VER(roll_scroll_register_1, roll_scroll_register_1_jp)), scroll);
    scroll = rd8(scene_work_46 + 1);
    wr8(BG2VOFS - LAYER_TWO_DOWN + rd8(VER(roll_scroll_register_2, roll_scroll_register_2_jp)), scroll);
}
