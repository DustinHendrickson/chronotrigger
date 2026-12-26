/* Objects moving on the map: a step of the frame added to the place, for those of the map, for the party and
   for falling or jumping ones, and the place on the screen that comes of it. Places are in 256ths of a tile.
   */
#include "ct.h"

/* A half of an object's step, across or down, added to its place: the low byte, then the tile with its carry.
   */
static void add_step(u8 object, u32 step, u32 place, u32 tile)
{
    u8 v = rd8(step + object);
    u8 at;

    if (v & 0x80) {
        wr8(field_scratch_word, (u8)(-v));
        at = rd8(place + object);
        v = rd8(field_scratch_word);
        wr8(place + object, (u8)(at - v));
        if (at < v) {
            dec8(tile + object);
        }
    } else {
        at = rd8(place + object);
        v = (u8)(v + at);
        wr8(place + object, v);
        if (v < at) {
            inc8(tile + object);
        }
    }
}

/* The same for an object that must stay in its tile: a step out of it is not made, and the walk is over. */
static void add_step_in_tile(u8 object, u32 step, u32 place)
{
    u8 v = rd8(step + object);
    u8 at;

    if (v & 0x80) {
        wr8(field_scratch_word, (u8)(-v));
        at = rd8(place + object);
        v = rd8(field_scratch_word);
        if (at < v) {
            wr8(object_steps_left + object, 0);
        } else {
            wr8(place + object, (u8)(at - v));
        }
    } else {
        at = rd8(place + object);
        v = (u8)(v + at);
        if (v < at) {
            wr8(object_steps_left + object, 0);
        } else {
            wr8(place + object, v);
        }
    }
}

/*
 * @routine C0:AA07 ObjectMove
 * WHAT IT DOES: Moves an object of the map by its step, as long as its walk lasts.
 * HOW: An object that falls or jumps has its own routine. Without frames left nothing happens. The step is a
 * byte with a sign for each direction. A mark says whether the object may leave its tile; if it is 0 a step
 * over the tile's edge is left out and ends the walk. A mark of 1 to 127 allows one step and becomes 0; one
 * of 128 or more stays.
 * WAITS: no.
 * Entry: the object handled; the high byte of a is only handed through. Exit: a.
 */
u16 ObjectMove(u16 a)
{
    u8 object = rd8(current_object);
    u8 v;

    if (rd8(object_jumps + object) != 0) {
        return ObjectMoveInArc(a, object);
    }
    v = rd8(object_steps_left + object);
    if (v == 0) {
        return a;
    }
    wr8(object_steps_left + object, (u8)(v - 1));
    v = rd8(object_walk_state + object);
    if (v == 0) {
        add_step_in_tile(object, object_step_x, object_map_x);
        add_step_in_tile(object, object_step_y, object_map_y);
        return a;
    }
    if (!(v & 0x80)) {
        wr8(object_walk_state + object, 0);
    }
    add_step(object, object_step_x, object_map_x, object_map_column);
    add_step(object, object_step_y, object_map_y, object_map_row);
    return a;
}

/*
 * @routine C0:AAC7 ObjectMoveInArc
 * WHAT IT DOES: Moves an object that falls or jumps: its step down grows every frame.
 * HOW: The steps are words here. The one across is added to the place; the one down first gets the object's
 * fall added, a byte without a sign, and is added then.
 * WAITS: no.
 * Entry: x = the object; the high byte of a is only handed through. Exit: a, or the place down if it moved.
 */
u16 ObjectMoveInArc(u16 a, u8 x)
{
    u8 frames = rd8(object_steps_left + x);
    u16 place;
    u8 step, sum;

    if (frames == 0) {
        return a;
    }
    wr8(object_steps_left + x, (u8)(frames - 1));
    place = rd16(object_step_x + x);
    place = (u16)(place + rd16(object_map_x + x));
    wr16(object_map_x + x, place);
    step = rd8(object_step_y + x);
    sum = (u8)(step + rd8(object_fall + x));
    if (sum < step) {
        inc8(object_step_y_high + x);
    }
    wr8(object_step_y + x, sum);
    place = rd16(object_step_y + x);
    place = (u16)(place + rd16(object_map_y + x));
    wr16(object_map_y + x, place);
    return place;
}

/* A step of a byte with a sign, as a word. */
static u16 signed_step(u8 step)
{
    return (step & 0x80) ? step | 0xFF00 : step;
}

/*
 * @routine C0:AAFD ObjectMoveMember
 * WHAT IT DOES: Moves one of the party's three by its step, as long as its walk lasts.
 * HOW: As for the map's objects, but the step goes into the place as a word and no tile holds the member.
 * WAITS: no.
 * Entry: the object handled; the high byte of a is only handed through. Exit: a, or the place down if it
 * moved.
 */
u16 ObjectMoveMember(u16 a)
{
    u8 object = rd8(current_object);
    u8 frames;
    u16 place;

    if (rd8(object_jumps + object) != 0) {
        return ObjectMoveInArc(a, object);
    }
    frames = rd8(object_steps_left + object);
    if (frames == 0) {
        return a;
    }
    wr8(object_steps_left + object, (u8)(frames - 1));
    place = signed_step(rd8(object_step_x + object));
    place = (u16)(place + rd16(object_map_x + object));
    wr16(object_map_x + object, place);
    place = signed_step(rd8(object_step_y + object));
    place = (u16)(place + rd16(object_map_y + object));
    wr16(object_map_y + object, place);
    return place;
}

/* A place on the map, in pixels, less the view's edge: nine bits, as the sprites have them. */
static u16 on_screen(u32 place, u32 edge)
{
    u16 pixels = rd16(place) >> 4;
    u16 from = rd16(edge);

    /* A difference below 0 gets its ninth bit set; it has it already unless the place is far away. */
    if (pixels < from) {
        return ((u16)(pixels - from) | 0x0100) & 0x01FF;
    }
    return (u16)(pixels - from) & 0x01FF;
}

/*
 * @routine C0:AB45 ObjectScreenPlace
 * WHAT IT DOES: Works out where on the screen an object stands.
 * HOW: The view's left and upper edge in pixels come from its half tiles and the pixel in them. They are
 * taken from the object's place in pixels.
 * WAITS: no.
 * Entry: the object handled. Exit: its place down the screen.
 */
u16 ObjectScreenPlace(void)
{
    u8 object = rd8(current_object);
    u16 edge, place;

    wr16(field_scratch_word, rd16(bg1_scroll_across) & 0x0007);
    wr16(field_scratch_count, rd16(bg1_scroll_down) & 0x0007);
    edge = (u16)((rd16(view_left) & 0x00FF) << 3);
    edge = (u16)(edge + rd16(field_scratch_word));
    wr16(field_scratch_row, edge);
    edge = (u16)((rd16(view_top) & 0x00FF) << 3);
    edge = (u16)(edge + rd16(field_scratch_count));
    wr16(field_scratch_df, edge);

    wr16(object_screen_x + object, on_screen(object_map_x + object, field_scratch_row));
    place = on_screen(object_map_y + object, field_scratch_df);
    wr16(object_screen_y + object, place);
    return place;
}
