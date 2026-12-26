/* The objects of the era map's screen: the one that turns and sizes the picture, and the marks on it. */
#include "ct.h"

enum { ENGINE_BANK = 0xC2, STATE_WALK = 7, BUTTON_BACK = 0x0008 };

/* Object scripts of this screen. */
enum {
    SCRIPT_MARKS = VER(0x6A0A, 0x695E),     /* starts the marks */
    SCRIPT_LEAVE = VER(0x69FF, 0x6953)      /* takes the marks away and fades out */
};

/* The pictures of the marks. */
enum { PICTURE_PARTY = VER(0x6A18, 0x696C), PICTURE_CRAFT = VER(0x6A20, 0x6974), PICTURE_BY_NAME = 0x47 };

static u16 negative(u16 v)
{
    return (u16)(~v + 1);
}

/*
 * @routine C2:666C WorldEraTurnObject
 * WHAT IT DOES: The object that makes the era's map turn in and out, once a frame.
 * HOW: Its state picks one of four routines: start, turn in, wait, turn out.
 * WAITS: no.
 * Entry: X, the object. Exit: carry set when the object ends.
 */
bool WorldEraTurnObject(u16 object)
{
    return WorldEraMapState((u8)(rd8(world_object_state + object) << 1));
}

/*
 * @routine C2:667D WorldEraTurnStart
 * WHAT IT DOES: Sets the point the map turns about: where the leader stands.
 * HOW: The leader's place on the world is shrunk to a dot of the picture, a 16th across and an
 * 8th down, plus the picture's margin. The scroll follows from it. The angle and the step begin at 0.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the next routine leaves it.
 */
bool WorldEraTurnStart(void)
{
    u16 object = rd16(world_current_object);
    u16 centre;

    inc8(world_object_state + object);
    centre = (u16)((rd16(world_walker_places) >> 4) + 0x10);
    wr16(world_middle_x_or_object_goal, centre);
    wr16(world_object_y_speed, negative(centre));
    wr16(world_middle_y, (u16)((rd16(world_walker_places + 2) >> 3) + 0x30));
    wr16(world_object_foot_or_limit, 0);
    wr16(world_object_tiles_above + object, 0);
    wr16(world_object_way + object, 0);
    return WorldEraTurnIn();
}

/* This frame's width and height of the picture, from two tables of 32 steps. */
static void take_size(u16 object)
{
    u16 step = rd16(world_object_way + object);

    wr16(world_object_member_or_tiles + object, rd16(era_map_sizes_across + step));
    wr16(world_object_foot_or_limit + object, rd16(era_map_sizes_down + step));
}

/*
 * @routine C2:66AB WorldEraTurnIn
 * WHAT IT DOES: Lets the map grow to its size; at the end it starts the marks on it.
 * HOW: 32 steps. In the last one the angle for the mode 7 matrix is read from the object that was
 * just started, because X still holds it. It began as a copy of this one, so the angle is the same.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEraTurnIn(void)
{
    u16 object = rd16(world_current_object);

    take_size(object);
    inc16(world_object_way + object);
    inc16(world_object_way + object);
    if (rd16(world_object_way + object) >= 0x40) {
        wr16(world_object_way + object, 0x3E);
        inc8(world_object_state + object);
        object = WorldStartScript(ENGINE_BANK, SCRIPT_MARKS).x;
    }
    WorldSetTurnMatrix(object);
    return false;
}

/*
 * @routine C2:66E9 WorldEraTurnWait
 * WHAT IT DOES: Shows the map until the player presses the button that goes back.
 * HOW: Then a script takes the marks away and fades out, and the object's state moves on.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEraTurnWait(void)
{
    if (rd16(world_pad_new) & BUTTON_BACK) {
        inc8(world_object_state + rd16(world_current_object));
        WorldStartScript(ENGINE_BANK, SCRIPT_LEAVE);
    }
    return false;
}

/*
 * @routine C2:6704 WorldEraTurnOut
 * WHAT IT DOES: Lets the map shrink again; when it is done the screen closes.
 * HOW: The same tables, read backwards. At step 0 the engine's state is set to walking, which
 * ends the screen's loop.
 * WAITS: no.
 * Entry: nothing. Exit: carry set at the end, the object is over.
 */
bool WorldEraTurnOut(void)
{
    u16 object = rd16(world_current_object);

    take_size(object);
    dec16(world_object_way + object);
    dec16(world_object_way + object);
    if (rd16(world_object_way + object) == 0) {
        WorldSetTurnMatrix(object);
        wr8(world_main_state, STATE_WALK);
        return true;
    }
    WorldSetTurnMatrix(object);
    return false;
}

/*
 * @routine C2:6736 WorldSetTurnMatrix
 * WHAT IT DOES: Works out the mode 7 matrix for an angle, a width and a height.
 * HOW: The sine and the cosine, eight times as large and without their signs, are divided by
 * the two sizes. Two marks at $0010 and $0011 keep the signs, which are put back at the end.
 * WAITS: no.
 * Entry: X, the object the angle is taken from; the sizes always come from the one whose turn it is.
 * Exit: nothing.
 */
void WorldSetTurnMatrix(u16 object)
{
    u16 v;

    wr16(world_object_tiles, 0);
    v = WorldSineFine(rd16(world_object_tiles_above + object)).a;
    if (v & 0x8000) {
        v = negative(v);
        inc16(world_object_tiles);
    }
    wr16(world_look_y_or_script_wait, (u16)(v << 3));
    v = WorldCosineFine(rd16(world_object_tiles_above + rd16(world_current_object)));
    if (v & 0x8000) {
        v = negative(v);
        inc16(world_object_tiles_high);
    }
    wr16(world_look_x, (u16)(v << 3));
    object = rd16(world_current_object);
    wr16(world_other_x, rd16(world_object_member_or_tiles + object));
    wr16(world_other_y_or_animation_wait, rd16(world_object_foot_or_limit + object));
    WorldDivideMatrix();
    if (rd8(world_object_tiles) != 0) {
        wr16(world_object_state, negative(rd16(world_object_state)));
        wr16(world_sprite_x_or_work_word, negative(rd16(world_sprite_x_or_work_word)));
    }
    if (rd8(world_object_tiles_high) != 0) {
        wr16(world_argument_1, negative(rd16(world_argument_1)));
        wr16(world_try_y, negative(rd16(world_try_y)));
    }
    wr16(world_object_target_y, rd16(world_argument_1));
    wr16(world_object_x_distance_or_tiles, rd16(world_object_state));
    wr16(world_object_y_distance, rd16(world_sprite_x_or_work_word));
    wr16(world_matrix_d_or_command_state, rd16(world_try_y));
}

/*
 * @routine C2:67B3 WorldDivideMatrix
 * WHAT IT DOES: Four divisions for the mode 7 matrix: the cosine and the sine by the width and by the height.
 * HOW: While the processor's divider works, the next number is already written, and the
 * finished answer is read just before the next divisor starts it again. The third answer is made negative.
 * WAITS: no; the instructions between are as long as a division takes.
 * Entry: the numbers and the sizes are noted. Exit: nothing.
 */
void WorldDivideMatrix(void)
{
    u16 number, answer;
    u8 size;

    wr16(WRDIVL, rd16(world_look_x));
    wr8(WRDIVB, rd8(world_other_x));
    number = rd16(world_look_y_or_script_wait);
    wr16(WRDIVL, number);
    size = rd8(world_other_x);
    answer = rd16(RDDIVL);
    wr16(world_argument_1, answer);
    wr8(WRDIVB, size);
    wr16(WRDIVL, number);
    size = rd8(world_other_y_or_animation_wait);
    answer = rd16(RDDIVL);
    wr16(world_object_state, answer);
    wr8(WRDIVB, size);
    wr16(WRDIVL, rd16(world_look_x));
    size = rd8(world_other_y_or_animation_wait);
    answer = rd16(RDDIVL);
    wr8(WRDIVB, size);
    wr16(world_sprite_x_or_work_word, negative(answer));
    wr16(world_try_y, rd16(RDDIVL));
}

/* A mark's picture, and that it has not begun yet. */
static void set_picture(u16 object, u16 picture)
{
    wr16(world_object_animation + object, picture);
    wr8(world_object_animation_bank + object, ENGINE_BANK);
    wr8(world_other_y_or_animation_wait + object, 0);
}

/* Moves a mark's picture on until the screen is being closed, which ends the object. */
static bool animate_mark(void)
{
    if (rd8(world_era_map_closing) != 0) {
        return true;
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:67FA WorldEraMarkParty
 * WHAT IT DOES: The mark that shows where the party is on the era's map.
 * HOW: The first time it takes the leader's place, shrunk to the picture's scale; after that
 * it only runs its picture.
 * WAITS: no.
 * Entry: nothing. Exit: carry set when the object ends.
 */
bool WorldEraMarkParty(void)
{
    u16 object = rd16(world_current_object);

    if (rd8(world_object_state + object) == 0) {
        inc8(world_object_state + object);
        wr8(world_object_look + object, 0x30);
        wr16(world_object_tiles + object, 0);
        wr16(world_object_x + object, rd16(world_walker_places));
        wr16(world_object_y + object, rd16(world_walker_places + 2));
        WorldEraScalePlace(object);
        set_picture(object, PICTURE_PARTY);
    }
    return animate_mark();
}

/*
 * @routine C2:683B WorldEraMarkCraft
 * WHAT IT DOES: The mark that shows where the Epoch stands on the era's map.
 * HOW: Ends at once if it is in another world. Otherwise as the party's mark, from the
 * Epoch's place.
 * WAITS: no.
 * Entry: nothing. Exit: carry set when the object ends.
 */
bool WorldEraMarkCraft(void)
{
    u16 object = rd16(world_current_object);
    u16 world;

    if (rd8(world_object_state + object) == 0) {
        world = rd16(place_number) & 0x1FF;
        if (world != rd16(world_of_epoch)) {
            return true;
        }
        inc16(world_object_state + object);
        wr16(world_object_look + object, 0x30);
        wr16(world_object_tiles + object, 0);
        wr16(world_object_x + object, rd16(world_epoch_x));
        wr16(world_object_y + object, rd16(world_epoch_y));
        WorldEraScalePlace(object);
        set_picture(object, PICTURE_CRAFT);
    }
    return animate_mark();
}

/* An eighth, to the nearest: the last bit shifted out is added. */
static u16 eighth(u16 v)
{
    return (u16)((v >> 3) + (v >> 2 & 1));
}

/*
 * @routine C2:688A WorldEraScalePlace
 * WHAT IT DOES: Turns a place on the world into one on the era's map.
 * HOW: An eighth of it, rounded, plus the picture's margin: 32 across and 48 down.
 * WAITS: no.
 * Entry: X, the object. Exit: nothing.
 */
void WorldEraScalePlace(u16 object)
{
    wr16(world_object_x + object, (u16)(eighth(rd16(world_object_x + object)) + 0x20));
    wr16(world_object_y + object, (u16)(eighth(rd16(world_object_y + object)) + 0x30));
}

/*
 * @routine C2:68A3 WorldEraNameSprite
 * WHAT IT DOES: The sprite that stands with the era's name near the bottom of the screen.
 * HOW: A table has its place across for each world, as the names differ in length. Then it runs
 * picture 71 until the screen is closed.
 * WAITS: no.
 * Entry: X, the object. Exit: carry set when the object ends.
 */
bool WorldEraNameSprite(u16 object)
{
    u16 world;

    if (rd8(world_object_state + object) == 0) {
        inc8(world_object_state + object);
        wr8(world_object_look + object, 0x30);
        world = (u16)((rd16(place_number) & 0x1FF) - 0x1F0);
        wr16(world_object_x + object, rd16(era_map_name_places + (u16)(world << 1)));
        wr16(world_object_y + object, 0xC0);
        wr16(world_object_tiles + object, 0);
        WorldSetPicture(PICTURE_BY_NAME);
    }
    return animate_mark();
}
