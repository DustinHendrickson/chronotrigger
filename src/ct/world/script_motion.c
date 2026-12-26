/* World script commands about the object itself: its place, speed, picture and look, moving,
   waiting, and scrolling the map. */
#include "ct.h"

/* An object's fields: its slot's address in low work RAM is added. The engine uses the
   same places at the very start of work RAM as scratch. */
enum {
    OBJECT_FRAMES = world_object_frames,
    OBJECT_RETURN = world_try_x,
    OBJECT_WAIT = world_look_y_or_script_wait,             /* frames left for the command that runs */
    OBJECT_PICTURES = world_object_animation,         /* 24 bits, its picture script */
    OBJECT_PICTURE_BANK = world_object_animation_bank,
    OBJECT_PICTURE_FRAMES = world_other_y_or_animation_wait,
    OBJECT_LOOK = world_object_look,
    OBJECT_TILE = world_object_tiles,
    OBJECT_X_FRACTION = world_object_x_fraction, OBJECT_X = world_object_x,
    OBJECT_Y_FRACTION = world_object_y_fraction, OBJECT_Y = world_object_y,
    OBJECT_X_SPEED_FRACTION = world_object_x_speed_fraction, OBJECT_X_SPEED = world_object_x_speed,
    OBJECT_Y_SPEED_FRACTION = world_object_y_speed_fraction, OBJECT_Y_SPEED = world_object_y_speed,
    OBJECT_COMMAND_STATE = world_matrix_d_or_command_state,
    OBJECT_GOAL = world_middle_x_or_object_goal
};

/* The rest of a slot, whose use depends on the object. */
static const u32 own_fields[] = {
    world_object_tiles_above, world_object_member_or_tiles, world_object_foot_or_limit, world_object_way,
        world_object_target_x, world_object_target_y, world_object_x_distance_or_tiles,
            world_object_y_distance,
    world_matrix_d_or_command_state, world_middle_x_or_object_goal, world_middle_y, world_window_layers_1_2,
        world_window_sprites_colour, world_window_1_right, world_window_2_right
};

/* The map in pixels; it goes on at the other side. */
enum { MAP_WIDTH = 0x600, MAP_HEIGHT = 0x400 };

/* The picture scripts of the world map lie in this bank. */
enum { PICTURE_SCRIPT_BANK = 0xC3 };

/* The bytes that follow the command. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(world_script) + at);
}

static u16 script_word(u16 at)
{
    return rd16(rd24(world_script) + at);
}

/* What a command hands back when it is not done: the script stops here for this frame. */
static struct r_a16_x16_c_z not_done(u16 x)
{
    return (struct r_a16_x16_c_z){ 0, x, false, true };
}

/* Counts down the frames given at `at`: they go into the slot the first time. True when over. */
static bool time_is_over(u16 object, u16 at)
{
    if (rd8(OBJECT_WAIT + object) == 0) {
        wr8(OBJECT_WAIT + object, script_byte(at));
        return false;
    }
    return dec8(OBJECT_WAIT + object) == 0;
}

/*
 * @routine C2:1037 WorldScriptResetObject
 * WHAT IT DOES: World script command 0: clears the object's slot, which starts as a copy of its
 * maker's: place, speed, picture, look and everything of its own.
 * HOW: All from the return place on, but not the script's own address and wait count.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: a, 1 byte on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptResetObject(void)
{
    static const u32 common_fields[] = {
        OBJECT_RETURN, OBJECT_PICTURES, OBJECT_PICTURE_BANK, OBJECT_PICTURE_FRAMES, OBJECT_TILE,
        OBJECT_X_FRACTION, OBJECT_X, OBJECT_Y_FRACTION, OBJECT_Y,
        OBJECT_X_SPEED_FRACTION, OBJECT_X_SPEED, OBJECT_Y_SPEED_FRACTION, OBJECT_Y_SPEED
    };
    u16 object = rd16(world_current_object);
    u32 i;

    for (i = 0; i < sizeof common_fields / sizeof common_fields[0]; i++) {
        wr16(common_fields[i] + object, 0);
    }
    for (i = 0; i < sizeof own_fields / sizeof own_fields[0]; i++) {
        wr16(own_fields[i] + object, 0);
    }
    return (struct r_a16_x16_z){ 1, object, false };
}

/*
 * @routine C2:1091 WorldScriptSetColours
 * WHAT IT DOES: World script command 1: picks the object's colours.
 * HOW: The command's byte replaces bits 1 to 3 of the look flags, the hardware's palette number.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 2 bytes on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetColours(void)
{
    u16 object = rd16(world_current_object);
    u8 look = rd8(OBJECT_LOOK + object) & 0xF1;

    wr8(OBJECT_LOOK + object, look | script_byte(1));
    return (struct r_a16_x16_z){ 2, object, false };
}

/*
 * @routine C2:10A8 WorldScriptSetLayer
 * WHAT IT DOES: World script command 2: says in front of which layers the object is, and
 * whether its place is one on the map or one in the picture.
 * HOW: The command's byte replaces bits 4, 5 and 7 of the look flags; bit 7 is for the map.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 2 bytes on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetLayer(void)
{
    u16 object = rd16(world_current_object);
    u8 look = rd8(OBJECT_LOOK + object) & 0x4F;

    wr8(OBJECT_LOOK + object, look | script_byte(1));
    return (struct r_a16_x16_z){ 2, object, false };
}

/*
 * @routine C2:15C3 WorldScriptSetPlace
 * WHAT IT DOES: World script command 44: puts the object at a place.
 * HOW: The command holds x and y in pixels; the parts of a pixel become 0.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 5 bytes on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetPlace(void)
{
    u16 object = rd16(world_current_object);

    wr16(OBJECT_X + object, script_word(1));
    wr16(OBJECT_X_FRACTION + object, 0);
    wr16(OBJECT_Y + object, script_word(3));
    wr16(OBJECT_Y_FRACTION + object, 0);
    return (struct r_a16_x16_z){ 5, object, false };
}

/*
 * @routine C2:15DF WorldScriptSkipByte
 * WHAT IT DOES: World script command 45: nothing; it steps over the byte after it.
 * HOW: Hands back its length.
 * WAITS: no.
 * Entry: nothing. Exit: a, 2 bytes on; zero clear.
 */
struct r_a16_z WorldScriptSkipByte(void)
{
    return (struct r_a16_z){ 2, false };
}

/*
 * @routine C2:15E3 WorldScriptSetSpeedAcross
 * WHAT IT DOES: World script command 46: sets the object's sideways speed.
 * HOW: The command holds 32 bits: the parts of a pixel, then the pixels a frame.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 5 bytes on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetSpeedAcross(void)
{
    u16 object = rd16(world_current_object);

    wr16(OBJECT_X_SPEED_FRACTION + object, script_word(1));
    wr16(OBJECT_X_SPEED + object, script_word(3));
    return (struct r_a16_x16_z){ 5, object, false };
}

/*
 * @routine C2:15F9 WorldScriptSetSpeedDown
 * WHAT IT DOES: World script command 47: sets the object's speed up or down.
 * HOW: The command holds 32 bits: the parts of a pixel, then the pixels a frame.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 5 bytes on; x, the slot; zero clear.
 */
struct r_a16_x16_z WorldScriptSetSpeedDown(void)
{
    u16 object = rd16(world_current_object);

    wr16(OBJECT_Y_SPEED_FRACTION + object, script_word(1));
    wr16(OBJECT_Y_SPEED + object, script_word(3));
    return (struct r_a16_x16_z){ 5, object, false };
}

/*
 * @routine C2:160F WorldScriptSetPicture
 * WHAT IT DOES: World script command 48: gives the object another picture script.
 * HOW: The command's byte is its number.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 2 bytes on; x, the slot; carry clear.
 */
struct r_a16_x16_c_z WorldScriptSetPicture(void)
{
    struct r_x16_c set = WorldSetPicture(LO(script_word(1)));

    return (struct r_a16_x16_c_z){ 2, set.x, set.c, false };
}

/*
 * @routine C2:161D WorldScriptMoveFrames
 * WHAT IT DOES: World script command 49: the object moves at its speed for a number of
 * frames, with its picture running.
 * HOW: The number goes into the slot and counts down there; the frame it reaches 0 the
 * script goes on without moving. The place wraps around the map.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
 * Exit: a, 2 when the time is over, otherwise 0 with zero set; x, the slot.
 */
struct r_a16_x16_c_z WorldScriptMoveFrames(bool c)
{
    u16 object = rd16(world_current_object);

    if (time_is_over(object, 1)) {
        return (struct r_a16_x16_c_z){ 2, object, c, false };
    }
    (void)WorldMoveObject();
    (void)WorldWrapPlace();
    return not_done(WorldPictureScript());
}

/* The start of a scroll: the slot's place serves as the sum of the speed not yet scrolled. */
static bool scroll_is_over(u16 object, u16 at)
{
    if (rd8(OBJECT_WAIT + object) == 0) {
        wr8(OBJECT_WAIT + object, script_byte(at));
        wr16(OBJECT_X_FRACTION + object, 0);
        wr16(OBJECT_X + object, 0);
        wr16(OBJECT_Y_FRACTION + object, 0);
        wr16(OBJECT_Y + object, 0);
        return false;
    }
    return dec8(OBJECT_WAIT + object) == 0;
}

/* Layer 3 goes along with the others, unless one of three of the world's event flags is set. */
static void scroll_third_layer(u32 scroll)
{
    u8 distance;
    u16 change;

    if (rd8(world_event_flags) & 0x10) {
        return;
    }
    if (rd8(world_event_flags + 3) & 0x20) {
        return;
    }
    if (rd8(world_event_flags + 8) & 0x02) {
        return;
    }
    distance = rd8(world_argument_2);
    change = distance & 0x80 ? distance | 0xFF00 : distance;
    wr16(scroll, (u16)(change + rd16(scroll)));
}

/*
 * @routine C2:164B WorldScriptScrollMap
 * WHAT IT DOES: World script command 50: scrolls the whole picture at the object's speed for a
 * number of frames.
 * HOW: The object's place collects the speed; what makes whole pixels is scrolled and only the
 * rest is kept. Layers 1 and 2 scroll as the map does, layer 3 just moves with them,
 * unless an event flag forbids it.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
 * Exit: a, 2 when the time is over, otherwise 0 with zero set; x as the scrolling leaves it.
 */
struct r_a16_x16_c_z WorldScriptScrollMap(bool c)
{
    u16 object = rd16(world_current_object);
    u16 x;

    if (scroll_is_over(object, 1)) {
        return (struct r_a16_x16_c_z){ 2, object, c, false };
    }
    WorldScrollKeepFractions(object);
    object = WorldMoveObject();
    if (WorldScrollPixelsAcross(object)) {
        wr8(world_argument_1, 1);
        WorldScrollAcross();
        wr8(world_argument_1, 2);
        WorldScrollAcross();
        scroll_third_layer(world_object_member_or_tiles);
    }
    x = rd16(world_current_object);
    if (WorldScrollPixelsDown(x)) {
        wr8(world_argument_1, 1);
        (void)WorldScrollUpOrDown();
        wr8(world_argument_1, 2);
        x = WorldScrollUpOrDown();
        scroll_third_layer(world_object_target_x);
    }
    return not_done(x);
}

/*
 * @routine C2:16FA WorldScriptScrollLayer
 * WHAT IT DOES: World script command 81: scrolls one layer at the object's speed for a number
 * of frames.
 * HOW: As for the whole picture. The command holds the layer and the frames.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
 * Exit: a, 3 when the time is over, otherwise 0 with zero set; x as the scrolling leaves it.
 */
struct r_a16_x16_c_z WorldScriptScrollLayer(bool c)
{
    u16 object = rd16(world_current_object);
    u16 x;

    if (scroll_is_over(object, 2)) {
        return (struct r_a16_x16_c_z){ 3, object, c, false };
    }
    WorldScrollKeepFractions(object);
    object = WorldMoveObject();
    if (WorldScrollPixelsAcross(object)) {
        wr8(world_argument_1, script_byte(1));
        WorldScrollAcross();
    }
    x = rd16(world_current_object);
    if (WorldScrollPixelsDown(x)) {
        wr8(world_argument_1, script_byte(1));
        x = WorldScrollUpOrDown();
    }
    return not_done(x);
}

/* Takes the whole pixels off a 32-bit distance: 0 is left of them, or -1 if it is negative. */
static void keep_fraction(u32 fraction, u32 whole)
{
    if (rd16(whole) & 0x8000) {
        if (rd16(fraction) != 0) {
            wr16(whole, 0xFFFF);
            return;
        }
    }
    wr16(whole, 0);
}

/*
 * @routine C2:1759 WorldScrollKeepFractions
 * WHAT IT DOES: Leaves only the parts of a pixel in the distances a scrolling object collects,
 * as the whole pixels were scrolled the frame before.
 * HOW: x and then y; a negative distance with parts left becomes -1 and those parts.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: nothing.
 */
void WorldScrollKeepFractions(u16 x)
{
    keep_fraction(OBJECT_X_FRACTION + x, OBJECT_X + x);
    keep_fraction(OBJECT_Y_FRACTION + x, OBJECT_Y + x);
}

/* The whole pixels of a 32-bit distance, rounded toward 0, go to $01. True if there are any. */
static bool whole_pixels(u32 fraction, u32 whole)
{
    u16 pixels = rd16(whole);

    if (pixels & 0x8000) {
        bool carry = rd16(fraction) == 0;

        pixels = add16(rd16(whole) ^ 0xFFFF, 0, &carry);
    }
    if (pixels == 0) {
        return false;
    }
    wr8(world_argument_2, rd8(whole));
    return true;
}

/*
 * @routine C2:1784 WorldScrollPixelsAcross
 * WHAT IT DOES: Says whether a scrolling object has collected at least a whole pixel sideways.
 * HOW: A negative distance is made positive to look. The number given for scrolling is the
 * high word itself, so to the left it is one pixel more than whole when parts are left.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set if so, with the pixels at $01.
 */
bool WorldScrollPixelsAcross(u16 x)
{
    return whole_pixels(OBJECT_X_FRACTION + x, OBJECT_X + x);
}

/*
 * @routine C2:17AB WorldScrollPixelsDown
 * WHAT IT DOES: Says whether a scrolling object has collected at least a whole pixel up or down.
 * HOW: As sideways, with the object's y.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set if so, with the pixels at $01.
 */
bool WorldScrollPixelsDown(u16 x)
{
    return whole_pixels(OBJECT_Y_FRACTION + x, OBJECT_Y + x);
}

/*
 * @routine C2:186B WorldScriptWait
 * WHAT IT DOES: World script command 56: waits a number of frames and shows nothing.
 * HOW: The number goes into the slot and counts down there.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
 * Exit: a, 2 when the time is over, otherwise 0 with zero set; x, the slot.
 */
struct r_a16_x16_c_z WorldScriptWait(bool c)
{
    u16 object = rd16(world_current_object);

    if (time_is_over(object, 1)) {
        return (struct r_a16_x16_c_z){ 2, object, c, false };
    }
    return not_done(object);
}

/*
 * @routine C2:188E WorldScriptShowFrames
 * WHAT IT DOES: World script command 57: waits a number of frames with the object's picture
 * running.
 * HOW: The number goes into the slot and counts down there.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
 * Exit: a, 2 when the time is over, otherwise 0 with zero set; x, the slot.
 */
struct r_a16_x16_c_z WorldScriptShowFrames(bool c)
{
    u16 object = rd16(world_current_object);

    if (time_is_over(object, 1)) {
        return (struct r_a16_x16_c_z){ 2, object, c, false };
    }
    return not_done(WorldPictureScript());
}

/*
 * @routine C2:18B4 WorldScriptStopIfOlder
 * WHAT IT DOES: World script command 58: goes on only while the object is no older than a number
 * of frames.
 * HOW: Compares the number, a word, with the slot's frame counter. Once that is larger the
 * script stays here, so this is not a wait for a time; it may be the wrong way round.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 3 with carry set, or 0 with zero set;
 * x, the slot.
 */
struct r_a16_x16_c_z WorldScriptStopIfOlder(void)
{
    u16 object = rd16(world_current_object);
    u16 frames = script_word(1);

    if (frames < rd16(OBJECT_FRAMES + object)) {
        return not_done(object);
    }
    return (struct r_a16_x16_c_z){ 3, object, true, false };
}

/* Is the speed's high word negative? */
static bool goes_back(u32 speed)
{
    return rd16(speed) & 0x8000;
}

/*
 * @routine C2:1959 WorldScriptGoToAcross
 * WHAT IT DOES: World script command 63: the object goes sideways until its x is a given one.
 * HOW: The first time the speed is turned the right way, and one of two pictures is taken: the
 * command holds the goal, the picture for going left and the one for going right. Only the
 * sideways place moves. It stops when the pixels are equal, so the speed has to meet the goal.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 5 with carry set when it is there,
 * otherwise 0 with zero set; x, the slot.
 */
struct r_a16_x16_c_z WorldScriptGoToAcross(void)
{
    u16 object = rd16(world_current_object);
    u16 value;
    bool carry;

    if (rd8(OBJECT_COMMAND_STATE + object) == 0) {
        u16 goal;

        inc8(OBJECT_COMMAND_STATE + object);
        goal = script_word(1);
        wr16(OBJECT_GOAL + object, goal);
        if (goal < rd16(OBJECT_X + object)) {
            if (!goes_back(OBJECT_X_SPEED + object)) {
                WorldTurnSpeedAcross(object);
            }
            object = WorldSetPicture(LO(script_word(3))).x;
        } else {
            if (goes_back(OBJECT_X_SPEED + object)) {
                WorldTurnSpeedAcross(object);
            }
            object = WorldSetPicture(LO(script_word(4))).x;
        }
    }
    value = rd16(OBJECT_X + object);
    if (value == rd16(OBJECT_GOAL + object)) {
        return (struct r_a16_x16_c_z){ 5, object, true, false };
    }
    carry = false;
    value = rd16(OBJECT_X_FRACTION + object);
    wr16(OBJECT_X_FRACTION + object, add16(value, rd16(OBJECT_X_SPEED_FRACTION + object), &carry));
    value = rd16(OBJECT_X + object);
    wr16(OBJECT_X + object, add16(value, rd16(OBJECT_X_SPEED + object), &carry));
    (void)WorldWrapPlace();
    return not_done(WorldPictureScript());
}

/*
 * @routine C2:19C2 WorldScriptGoToDown
 * WHAT IT DOES: World script command 64: the object goes up or down until its y is a given one.
 * HOW: As sideways: the command holds the goal, the picture for going up and the one for down.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 5 with carry set when it is there,
 * otherwise 0 with zero set; x, the slot.
 */
struct r_a16_x16_c_z WorldScriptGoToDown(void)
{
    u16 object = rd16(world_current_object);
    u16 value;
    bool carry;

    if (rd8(OBJECT_COMMAND_STATE + object) == 0) {
        u16 goal;

        inc8(OBJECT_COMMAND_STATE + object);
        goal = script_word(1);
        wr16(OBJECT_GOAL + object, goal);
        if (goal < rd16(OBJECT_Y + object)) {
            if (!goes_back(OBJECT_Y_SPEED + object)) {
                WorldTurnSpeedDown(object);
            }
            object = WorldSetPicture(LO(script_word(3))).x;
        } else {
            if (goes_back(OBJECT_Y_SPEED + object)) {
                WorldTurnSpeedDown(object);
            }
            object = WorldSetPicture(LO(script_word(4))).x;
        }
    }
    value = rd16(OBJECT_Y + object);
    if (value == rd16(OBJECT_GOAL + object)) {
        return (struct r_a16_x16_c_z){ 5, object, true, false };
    }
    carry = false;
    value = rd16(OBJECT_Y_FRACTION + object);
    wr16(OBJECT_Y_FRACTION + object, add16(value, rd16(OBJECT_Y_SPEED_FRACTION + object), &carry));
    value = rd16(OBJECT_Y + object);
    wr16(OBJECT_Y + object, add16(value, rd16(OBJECT_Y_SPEED + object), &carry));
    (void)WorldWrapPlace();
    return not_done(WorldPictureScript());
}

/* Turns a 32-bit speed around. */
static void turn_speed(u32 fraction, u32 whole)
{
    bool carry = false;
    u16 value;

    value = rd16(fraction) ^ 0xFFFF;
    wr16(fraction, add16(value, 1, &carry));
    value = rd16(whole) ^ 0xFFFF;
    wr16(whole, add16(value, 0, &carry));
}

/*
 * @routine C2:1C84 WorldTurnSpeedAcross
 * WHAT IT DOES: Makes an object that goes left go right, and the other way round.
 * HOW: Negates the 32-bit speed.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: nothing.
 */
void WorldTurnSpeedAcross(u16 x)
{
    turn_speed(OBJECT_X_SPEED_FRACTION + x, OBJECT_X_SPEED + x);
}

/*
 * @routine C2:1C9E WorldTurnSpeedDown
 * WHAT IT DOES: Makes an object that goes up go down, and the other way round.
 * HOW: Negates the 32-bit speed.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: nothing.
 */
void WorldTurnSpeedDown(u16 x)
{
    turn_speed(OBJECT_Y_SPEED_FRACTION + x, OBJECT_Y_SPEED + x);
}

/*
 * @routine C2:1CB8 WorldWrapPlace
 * WHAT IT DOES: Keeps the current object on the map: past an edge it comes in at the other.
 * HOW: The map is 1536 pixels wide, so x is brought back by a sum; it is 1024 high, so for y
 * the bits above are cut off.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: x, the slot; the carry of what was done to x: set if it was
 * past the right edge.
 */
struct r_x16_c WorldWrapPlace(void)
{
    u16 object = rd16(world_current_object);
    u16 place = rd16(OBJECT_X + object);
    bool carry = false;

    if (place & 0x8000) {
        place = add16(place, MAP_WIDTH, &carry);
    } else if (place >= MAP_WIDTH) {
        place -= MAP_WIDTH;
        carry = true;
    }
    wr16(OBJECT_X + object, place);
    wr16(OBJECT_Y + object, rd16(OBJECT_Y + object) & (MAP_HEIGHT - 1));
    return (struct r_x16_c){ object, carry };
}

/*
 * @routine C2:1CDA WorldSetPicture
 * WHAT IT DOES: Gives the current object a picture script by its number, from the start.
 * HOW: A table of addresses, all in one bank.
 * WAITS: no.
 * Entry: a, the script's number; the slot at $4E. Exit: x, the slot; carry clear.
 */
struct r_x16_c WorldSetPicture(u8 a)
{
    u16 script = rd16(world_picture_scripts + a * 2u);
    u16 object = rd16(world_current_object);

    wr16(OBJECT_PICTURES + object, script);
    wr8(OBJECT_PICTURE_BANK + object, PICTURE_SCRIPT_BANK);
    wr8(OBJECT_PICTURE_FRAMES + object, 0);
    return (struct r_x16_c){ object, false };
}
