/* Objects that walk in a direction of 256 to a full turn: the direction from one tile to another, and the
   step it makes with the object's speed. 0 is right, $40 down, $80 left and $C0 up. */
#include "ct.h"

enum {
    QUARTER = 0x40,
    HALF_TURN = 0x80,
    PICTURE_WISH = 0x80,        /* the object's sprite priority comes from the ground, not from an event */
    KEEPS_OFF = 0x01,           /* the object may not go where the ground is closed to it */
    CLOSED_TO_OBJECTS = 0x80
};

/* The direction inside a quarter, from the table for distances up to 31, and the quarter added. One distance
   is in place for the index, the other is still in store. */
static void look_up_direction(u16 row)
{
    u16 index = row | rd16(direction_index_or_shape_frames);
    u8 angle = rd8(quarter_directions + index);

    wr8(direction_or_pose_wanted, (u8)(angle + rd8(direction_or_pose_wanted)));
}

/*
 * @routine C0:ABA2 ObjectDirectionTo
 * WHAT IT DOES: Works out the direction from one tile to another.
 * HOW: The signs of the two distances give the quarter; in the second and fourth the distances change places.
 * Distances of 64 and more are divided by 4 and those of 32 and more by 2, both together, and the two of five
 * bits each find the direction in a table.
 * WAITS: no.
 * Entry: the two tiles are stored. Exit: nothing; the direction is stored.
 */
void ObjectDirectionTo(void)
{
    u8 from, to, across, down;
    bool up, left;

    wr8(direction_or_pose_wanted_high, 0);
    to = rd8(way_to_row);
    from = rd8(way_from_row);
    up = to < from;
    down = (u8)(to - from);
    if (up) {
        down = (u8)(-down);
    }
    wr8(direction_distance_2, down);
    to = rd8(way_to_column);
    from = rd8(way_from_column);
    left = to < from;
    across = (u8)(to - from);
    if (left) {
        across = (u8)(-across);
    }
    if (up == left) {
        wr8(direction_distance_1_or_shape_place, across);
        wr8(direction_or_pose_wanted, up ? HALF_TURN : 0);
    } else {
        wr8(direction_distance_1_or_shape_place, rd8(direction_distance_2));
        wr8(direction_distance_2, across);
        wr8(direction_or_pose_wanted, up ? HALF_TURN + QUARTER : QUARTER);
    }

    if ((rd8(direction_distance_1_or_shape_place) & 0x40) || (rd8(direction_distance_2) & 0x40)) {
        wr16(direction_index_or_shape_frames, (rd8(direction_distance_1_or_shape_place) & 0x7F) >> 2);
        look_up_direction((u16)((rd16(direction_distance_2) & 0x7C) << 3));
    } else if ((rd8(direction_distance_1_or_shape_place) & 0x20) || (rd8(direction_distance_2) & 0x20)) {
        wr16(direction_index_or_shape_frames, (rd8(direction_distance_1_or_shape_place) & 0x3F) >> 1);
        look_up_direction((u16)((rd16(direction_distance_2) & 0x3E) << 4));
    } else {
        wr16(direction_index_or_shape_frames, rd8(direction_distance_1_or_shape_place) & 0x1F);
        look_up_direction((u16)((rd16(direction_distance_2) & 0x1F) << 5));
    }
}

/* The sine of the direction times the speed, whose register is written already. In the second half of the
   turn the sine is below 0: the hardware multiplies its size, and the sign is put back. */
static u8 sine_times_speed(u8 direction)
{
    u8 sine = rd8(sine_table + direction);

    if (direction & HALF_TURN) {
        wr8(WRMPYB, (u8)(-sine));
        return (u8)(-rd8(RDMPYH));
    }
    wr8(WRMPYB, sine);
    return rd8(RDMPYH);
}

/* The upper byte that gives a step its sign as a word. */
static u8 sign_of(u8 step)
{
    return (step & 0x80) ? 0xFF : 0;
}

/*
 * @routine C0:AC69 ObjectStepByDirection
 * WHAT IT DOES: Makes an object's step from its direction and speed.
 * HOW: Speed times sine for down and, a quarter further, for across, with the multiplier. Both steps are
 * stored as words.
 * WAITS: no; the multiplier is given its time.
 * Entry: x = the object, which is also the one handled; the direction is stored. Exit: the object.
 */
u16 ObjectStepByDirection(u8 x)
{
    u8 step;

    wr8(object_step_x + x, 0);
    wr8(object_step_y + x, 0);
    wr8(WRMPYA, rd8(object_speed + x));
    step = sine_times_speed(rd8(direction_or_pose_wanted));
    x = rd8(current_object);
    wr8(field_scratch_count, step);
    wr8(object_step_y + x, step);
    wr8(object_step_y_high + x, sign_of(rd8(object_step_y + x)));

    step = sine_times_speed((u8)(rd8(direction_or_pose_wanted) + QUARTER));
    x = rd8(current_object);
    wr8(object_step_x + x, step);
    wr8(object_step_x_high + x, sign_of(rd8(object_step_x + x)));
    return x;
}

/* The two halves of a step of the stored direction with the speed of an object, kept as bytes. */
static void work_out_step(u8 object)
{
    wr8(WRMPYA, rd8(object_speed + object));
    wr8(field_scratch_count, sine_times_speed(rd8(direction_or_pose_wanted)));
    wr8(field_scratch_row, sine_times_speed((u8)(rd8(direction_or_pose_wanted) + QUARTER)));
}

/* The steps' signs. False if the object does not move at all. The second try leaves the high byte of a step
   across of nothing as the first try has set it. */
static bool widen_step(bool second_try)
{
    u8 step = rd8(field_scratch_row);

    if (step != 0 || !second_try) {
        wr8(field_scratch_row + 1, sign_of(step));
    }
    if (step == 0 && rd8(field_scratch_count) == 0) {
        return false;
    }
    wr8(field_scratch_high, sign_of(rd8(field_scratch_count)));
    return true;
}

/* The tile an object comes to with its step, held inside the map. */
static u16 tile_ahead(u8 object)
{
    u16 place = rd16(object_map_x + object);

    wr16(field_scratch_df, (u16)(place + rd16(field_scratch_row)));
    place = rd16(object_map_y + object);
    place = (u16)(place + rd16(field_scratch_count));
    place = W(HI(place), rd8(field_scratch_df + 1));
    return place & rd16(layer1_column_mask);
}

/* The bit of a property byte that says a layer of the map hides the object, as a sprite priority. */
static u8 priority_of(u8 properties)
{
    return ((properties & 0x40) >> 2) | 0x20;
}

/* Sets the object's sprite priorities from the ground kept, or from what an event has wished for. Gives the
   object's number as the step is stored with. */
static u16 set_priorities(u8 wish)
{
    u16 object;

    if (wish & PICTURE_WISH) {
        u8 v = priority_of(rd8(field_scratch_e5));

        object = rd8(current_object);
        wr8(object_lower_depth + object, v);
        wr8(object_upper_depth + object, priority_of(rd8(field_scratch_e1)));
        return rd8(current_object);
    }
    wr8(field_scratch_word, wish);
    object = rd16(current_object);
    wr8(object_lower_depth + object, wish & 0x30);
    wr8(object_upper_depth + object, (u8)(rd8(field_scratch_word) << 4) & 0x30);
    return rd16(current_object);
}

static void store_step(u16 object)
{
    wr8(object_step_x + object, rd8(field_scratch_row));
    wr8(object_step_y + object, rd8(field_scratch_count));
}

/*
 * @routine C0:ACFD ObjectStepOnGround
 * WHAT IT DOES: Makes an object's step from its direction and speed, and lets it walk only where the ground
 * is open to it.
 * HOW: The step is worked out as bytes, and the tile it leads to is looked up. If that is closed to objects
 * and this one is told to keep off, a random direction is drawn and tried once by the routine that follows.
 * Else the sprite priorities are set, from the ground or from what an event has chosen, and the step is
 * stored. Without a step nothing is looked up.
 * WAITS: no; the multiplier is given its time.
 * Entry: x = the object, which is also the one handled; y = the caller's. Exit: the object, or y if there is
 * no step.
 */
u8 ObjectStepOnGround(u8 x, u8 y)
{
    u16 object, tile;

    wr8(object_step_x + x, 0);
    wr8(object_step_y + x, 0);
    work_out_step(x);
    if (!widen_step(false)) {
        store_step(rd8(current_object));
        return y;
    }
    tile = tile_ahead(rd8(current_object));
    object = rd16(current_object);
    y = LO(object);
    if (rd8(object_move_switches + object) & KEEPS_OFF) {
        u8 heights;

        wr8(field_scratch_e1, rd8(map_properties + tile));
        heights = rd8(map_properties_second + tile);
        wr8(field_scratch_e5, heights);
        if (heights & CLOSED_TO_OBJECTS) {
            inc8(field_random_index);
            wr8(direction_or_pose_wanted, rd8(random_numbers + rd8(field_random_index)));
            work_out_step(rd8(current_object));
            ObjectStepSecondTry(y);
            return y;
        }
    } else {
        wr8(field_scratch_e1, rd8(map_properties + tile));
        wr8(field_scratch_e5, rd8(map_properties_second + tile));
    }
    store_step(set_priorities(rd8(object_depth_rule + object)));
    return y;
}

/*
 * @routine C0:AE97 ObjectStepSecondTry
 * WHAT IT DOES: Lets an object make the step that is worked out if the ground there is open, else it stands
 * this frame.
 * HOW: As the first try, but a closed tile makes the step 0, whether the object is told to keep off or not.
 * WAITS: no.
 * Entry: the step is stored; y = the object. Exit: nothing.
 */
void ObjectStepSecondTry(u8 y)
{
    u16 tile;
    u8 heights;

    if (!widen_step(true)) {
        store_step(rd8(current_object));
        return;
    }
    tile = tile_ahead(rd8(current_object));
    wr8(field_scratch_e1, rd8(map_properties + tile));
    heights = rd8(map_properties_second + tile);
    wr8(field_scratch_e5, heights);
    if (heights & CLOSED_TO_OBJECTS) {
        wr8(field_scratch_count, 0);
        wr8(field_scratch_row, 0);
        store_step(rd8(current_object));
        return;
    }
    store_step(set_priorities(rd8(object_depth_rule + y)));
}

/*
 * @routine C0:AF30 ObjectStepAlongOneAxis
 * WHAT IT DOES: Leaves only the shorter half of a step, then goes on as the second try. Nothing calls it.
 * HOW: The sizes of the two halves are compared; the larger one becomes 0, and the one down if they are
 * equal.
 * WAITS: no.
 * Entry: the step is stored; y = the object. Exit: nothing.
 */
void ObjectStepAlongOneAxis(u8 y)
{
    u8 across = rd8(field_scratch_row);
    u8 down;

    if (across & 0x80) {
        across = (u8)(-across);
    }
    wr8(field_scratch_word, across);
    down = rd8(field_scratch_count);
    if (down & 0x80) {
        down = (u8)(-down);
    }
    if (down >= rd8(field_scratch_word)) {
        wr8(field_scratch_count, 0);
    } else {
        wr8(field_scratch_row, 0);
    }
    ObjectStepSecondTry(y);
}
