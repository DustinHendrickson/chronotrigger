/* What the map says about a spot the leader steps on: objects near it, treasure, the shape of its walls, its
   height, the exits and doors, and the push of moving ground. */
#include "ct.h"

enum {
    NEAR = 0x00E0,              /* 14 pixels: closer than this, an object touches the leader */
    NO_OBJECT = 0x80,
    SOLID = 0x01,
    ANY_HEIGHT = 3,             /* a height that goes with every other */

    /* The tile's shape, the upper six bits of its first property byte. */
    SHAPE_WHOLE = 0,            /* all of the tile is its first ground */
    SHAPE_SECOND = 1,           /* all of it is its second ground */
    SHAPE_SLOPES = 2,           /* 22 slanting lines between the two */
    SLOPES = 0x16,
    SHAPE_LEFT_HALF = 0x16,     /* the second ground is only in the part named; less 2, as they are kept */
    SHAPE_UPPER_HALF = 0x17,
    SHAPE_LOWER_LEFT = 0x18,
    SHAPE_LOWER_RIGHT = 0x19,
    SHAPE_UPPER_RIGHT = 0x1A,
    SHAPE_UPPER_LEFT = 0x1B,
    SHAPE_LADDER = 0x1C,
    ON_LADDER = 0x04,

    EXIT_FOUND = 0x80,          /* in the field's marks of what is to happen */
    DOOR_FOUND = 0x10,
    EXIT_BYTES = 7,             /* column, row, size, then where it leads */
    PUSHED = 0x08               /* in the leader's ground marks */
};

/*
 * @routine C0:9923 MapObjectBlocksStep
 * WHAT IT DOES: Looks for an object that the leader would run into at the spot stepped to.
 * HOW: Goes through the map's objects from the one after the last down to the second. Left out are those not
 * shown, those of no kind and the three of the party. Closer than 14 pixels both across and down, the object
 * is remembered as the one touched, and the search is over: a solid one stops the step, another lets the
 * leader through. Every object looked at leaves its number in the place of the one touched on the way; the
 * place holds $80 again if none is near.
 *   The two subtractions use the carry as they find it: the row's difference is one too small for an object
 * that comes before the third of the party, and the column's always.
 * WAITS: no.
 * Entry: the spot is stored. Exit: true if a solid object is in the way.
 */
bool MapObjectBlocksStep(void)
{
    u8 object;

    wr16(talk_object, NO_OBJECT);
    object = (u8)(rd8(script_object_count) << 1);
    do {
        if (rd8(object_on_screen + object) != 0 && !(rd8(object_type + object) & 0x80)
            && object != rd8(leader_object) && object != rd8(second_member_object)) {
            u8 third = rd8(third_member_object);

            if (object != third) {
                bool carry = object >= third;
                bool solid = (rd8(object_solidity + object) & SOLID) != 0;
                u16 away;

                wr8(talk_object, object);
                away = rd16(object_map_y + object);
                away = sub16(away, rd16(spot_y), &carry);
                if (away & 0x8000) {
                    away = (u16)(-away);
                }
                if (away < NEAR) {
                    carry = false;
                    away = rd16(object_map_x + object);
                    away = sub16(away, rd16(spot_x), &carry);
                    if (away & 0x8000) {
                        away = (u16)(-away);
                    }
                    if (away < NEAR) {
                        return solid;
                    }
                }
            }
        }
        object = (u8)(object - 2);
    } while (object != 0);
    wr8(talk_object, NO_OBJECT);
    return false;
}

/*
 * @routine C0:9AA1 MapTreasureOrGround
 * WHAT IT DOES: Tells whether a tile holds a treasure, which nobody walks over, and if not, takes out what
 * the map says about its ground.
 * HOW: The tile number is held inside the map, then looked up in the plane that has the number of the
 * treasure on each tile, or $80.
 * WAITS: no.
 * Entry: a = the tile, row and column. Exit: true if there is a treasure; else the ground is stored.
 */
bool MapTreasureOrGround(u16 a)
{
    u16 tile = a & rd16(layer1_column_mask);

    if (rd8(map_chest_numbers + tile) & 0x80) {
        return MapTakeGround(tile);
    }
    return true;
}

/*
 * @routine C0:9AB2 MapTakeGround
 * WHAT IT DOES: Takes out what the map says about a tile's ground.
 * HOW: Copies its three property bytes: the shape; the push and the mark of a door; the heights.
 * WAITS: no.
 * Entry: x = the tile. Exit: false, for the one who asked about a treasure.
 */
bool MapTakeGround(u16 x)
{
    wr8(strip_column_or_ground_shape, rd8(layer_map_extra_bits + x));
    wr8(strip_row_or_ground_properties, rd8(map_properties + x));
    wr8(strip_tiles_or_ground_heights, rd8(map_properties_second + x));
    return false;
}

/*
 * @routine C0:9AC8 MapGroundAt
 * WHAT IT DOES: Takes out what the map says about a tile's ground, whether a treasure is on it or not.
 * HOW: The tile number is held inside the map first.
 * WAITS: no.
 * Entry: a = the tile, row and column. Exit: nothing.
 */
void MapGroundAt(u16 a)
{
    (void)MapTakeGround(a & rd16(layer1_column_mask));
}

/* The tile's second ground is meant: bits 3 to 5 of its heights. */
static void take_second_ground(void)
{
    wr8(strip_third_or_spot_height, (rd8(strip_tiles_or_ground_heights) & 0x18) >> 3);
    wr8(strip_first_or_spot_apart, rd8(strip_tiles_or_ground_heights) & 0x20);
}

/* The tile's first ground: bits 0 to 2. */
static void take_first_ground(void)
{
    wr8(strip_third_or_spot_height, rd8(strip_tiles_or_ground_heights) & 0x03);
    wr8(strip_first_or_spot_apart, rd8(strip_tiles_or_ground_heights) & 0x04);
}

/* The spot against a slanting line, for shapes 2 to 23: true if it is on the side of the second ground. The
   line is as flat as the column's number is shifted, and falls instead of rising with the table's top bit
   set. */
static bool beyond_slope(u16 slope, u8 high, u16 *shifts)
{
    u8 line = rd8(slope_shifts + slope);
    bool falling = (line & 0x80) != 0;
    u16 count = W(high, line & 0x7F);
    u8 across = rd8(spot_x);
    u8 height, side;

    do {
        across >>= 1;
        count = (u16)(count - 1);
    } while (count != 0);
    *shifts = count;
    if (falling) {
        across = (u8)~across;
    }
    wr8(layer_scratch_row, across);
    height = rd8(slope_beginnings + slope);
    height = (u8)(height + rd8(layer_scratch_row));
    height = (u8)(height - rd8(layer_scratch_end));
    wr8(layer_scratch_row, height);
    side = rd8(slope_sides + slope);
    return ((side ^ rd8(layer_scratch_row)) & 0x80) != 0;
}

/* The spot in a tile that is split in halves or quarters: true if it is on the second ground. */
static bool in_second_part(u8 shape)
{
    switch (shape) {
    case SHAPE_LEFT_HALF:
        return !(rd8(spot_x) & 0x80);
    case SHAPE_UPPER_HALF:
        return !(rd8(spot_y) & 0x80);
    case SHAPE_LOWER_LEFT:
        return !(rd8(spot_x) & 0x80) && (rd8(spot_y) & 0x80);
    case SHAPE_LOWER_RIGHT:
        return (rd8(spot_x) & 0x80) && (rd8(spot_y) & 0x80);
    case SHAPE_UPPER_RIGHT:
        return (rd8(spot_x) & 0x80) && !(rd8(spot_y) & 0x80);
    case SHAPE_UPPER_LEFT:
        return !(rd8(spot_x) & 0x80) && !(rd8(spot_y) & 0x80);
    case SHAPE_LADDER: {
        u8 step;

        wr8(strip_rest_or_ground_marks, ON_LADDER);
        step = rd8(frame_step_y);
        if (step != 0) {
            wr8(frame_step_y, (step & 0x80) ? 0xF0 : 0x10);
        }
        return false;
    }
    default:
        return false;
    }
}

/* Both widths of the routine below. `high` is the high byte an index gets with it: 0 when the registers are 8
   bits wide. Gives what is left in the counting register, or `kept` if it was not used. */
static u16 choose_ground(u8 high, u16 kept)
{
    u8 shape;
    bool second;

    wr8(strip_rest_or_ground_marks, 0);
    wr8(ground_shape_number, 0);
    wr8(strip_third_or_spot_height, 0);
    wr8(strip_first_or_spot_apart, 0);
    wr8(strip_second_or_spot_upper_depth, 0);
    wr8(layer_scratch_end, rd8(spot_y) >> 2);
    shape = rd8(strip_column_or_ground_shape) >> 2;
    if (shape == SHAPE_WHOLE) {
        second = false;
    } else if (shape == SHAPE_SECOND) {
        second = true;
    } else {
        shape = (u8)(shape - SHAPE_SLOPES);
        wr8(ground_shape_number, shape);
        second = shape < SLOPES ? beyond_slope(W(high, shape), high, &kept) : in_second_part(shape);
    }
    if (second) {
        take_second_ground();
    } else {
        take_first_ground();
    }
    /* Which of the two map layers hides an object here, as the sprite priorities of its two parts. */
    wr8(strip_second_or_spot_upper_depth, ((rd8(strip_row_or_ground_properties) >> 2) & 0x10) | 0x20);
    wr8(spot_lower_depth, ((rd8(strip_tiles_or_ground_heights) >> 2) & 0x10) | 0x20);
    return kept;
}

/*
 * @routine C0:9AD3 MapGroundAtSpot
 * WHAT IT DOES: Works out what the ground is at one exact spot of a tile: its height, whether it lies apart
 * from the height that goes with all, and how a sprite standing there is hidden by the map.
 * HOW: A tile has two grounds and a shape that says where each is: all of one, a slanting line between them
 * (22 kinds, from three tables: how far the column is shifted, where the line begins, which side is which), a
 * half or a quarter. The last shape is a ladder: it is marked, and a step up or down there is one pixel,
 * never two. The place down is used in quarters of its fine part, so a tile is 64 high here.
 *   With 16-bit index registers the numbers looked up get the high byte of A with them; it is 0 then.
 * WAITS: no.
 * Entry: the tile's property bytes and the spot are stored; y = the caller's, handed back unless a slanting
 * line was tested. Exit: y, or 0 after a slanting line.
 */
u8 MapGroundAtSpot(u8 y)
{
    return (u8)choose_ground(0, y);
}

void MapGroundAtSpot_x16(u16 a)
{
    (void)choose_ground(HI(a), 0);
}

/*
 * @routine C0:9C37 MapHeightCloses
 * WHAT IT DOES: Tells whether the height of the ground at a spot keeps the leader from it.
 * HOW: Height 0 is closed to all. Height 3 is open to all, the others only to a leader who is on the same
 * height or on 3. Ground marked as apart is open to a leader on any height but 3.
 * WAITS: no.
 * Entry: the ground is worked out. Exit: true if it is closed.
 */
bool MapHeightCloses(void)
{
    u8 height;

    if (rd8(strip_first_or_spot_apart) != 0) {
        return rd8(leader_height) == ANY_HEIGHT;
    }
    height = rd8(strip_third_or_spot_height);
    if (height == 0) {
        return true;
    }
    if (height == ANY_HEIGHT) {
        return false;
    }
    if (height == rd8(leader_height)) {
        return false;
    }
    return rd8(leader_height) != ANY_HEIGHT;
}

/* The exit whose number is on the leader's tile: checks that the leader really is in it, and stores where it
   leads. */
static void take_exit(u8 number)
{
    u16 record;
    u8 v;

    wr8(WRMPYA, number);
    wr8(WRMPYB, EXIT_BYTES);
    record = rd16(RDMPYL);
    record = (u16)(record + rd16(place_exits_first));

    v = rd8(map_exit_records + record);
    if (v == rd8(spot_column)) {
        v = rd8(exit_record_row + record);
        v = (u8)(v - rd8(spot_row));
        if (v & 0x80) {
            v = (u8)(-v);
        }
        if (v >= 0x3F) {
            return;
        }
    } else {
        v = rd8(exit_record_row + record);
        if (v != rd8(spot_row)) {
            return;
        }
    }

    v = rd8(exit_record_facing + record);
    wr8(layer_scratch_column, v);
    wr8(exit_facing, (v >> 1) & 0x0F);
    v = rd8(layer_scratch_column) & 0x80;
    set8(exit_facing, v);
    wr8(exit_place_number + 1, rd8(layer_scratch_column) & 0x01);
    wr8(exit_place_number, rd8(exit_record_place + record));
    wr8(exit_position, rd8(exit_record_to_column + record));
    wr8(exit_position + 1, rd8(exit_record_to_row + record));
    set8(field_requests, EXIT_FOUND);
}

/* A place on the map held inside its size: the row in the high byte. */
static u16 tile_of(u32 row_at, u32 column_at)
{
    u8 row = rd8(row_at);
    u8 column;

    row &= rd8(layer1_row_mask);
    column = rd8(column_at);
    column &= rd8(layer1_column_mask);
    return W(row, column);
}

/*
 * @routine C0:9C5C MapStepTaken
 * WHAT IT DOES: The step is made: looks at the ground the leader comes to, for exits, doors, height and
 * push.
 * HOW: The ground at the spot itself is worked out, and the step is given up after all if it is closed.
 * While no exit is waiting, the tile's exit number leads to a record of seven bytes; if the leader is on
 * its column, near enough to its row, or on its row, the map it leads to, the place there and the way to
 * face are stored and the exit is marked. The tile one below that spot, or above it when the leader goes
 * up, is marked as a door to open if its properties say so. Then the height is kept, unless the ground lies
 * apart, and the sprite priorities, and the push of the ground is set: 1, 2 or half a pixel, up, down, left
 * or right.
 *   When an exit is waiting already, the door's tile is looked up with an 8-bit index: only its column
 * counts, and only the low byte of its number is stored. An oversight; the exit leaves the map anyway.
 * WAITS: no.
 * Entry: the leader's place and the step. Exit: nothing.
 */
void MapStepTaken(void)
{
    u16 place, tile;
    u8 v, push;
    bool wide = false;

    place = rd16(strip_column_or_leader_test_x);
    place = (u16)(place + rd16(frame_step_x));
    wr16(spot_x, place);
    wr16(door_spot_x, place);
    place = rd16(strip_row_or_leader_test_y);
    place = (u16)(place + rd16(frame_step_y));
    wr16(spot_y, place);
    if (rd16(frame_step_y) & 0x0080) {
        wr16(door_spot_y, (u16)(rd16(spot_y) - 0x0100));
    } else {
        wr16(door_spot_y, (u16)(rd16(spot_y) + 0x0100));
    }

    place = rd16(spot_y);
    MapGroundAt(W(HI(place), rd8(spot_column)));
    (void)MapGroundAtSpot(0);
    if (MapHeightCloses()) {
        wr16(frame_step_x, 0);
        wr16(frame_step_y, 0);
        return;
    }

    if (!(rd8(field_requests) & EXIT_FOUND)) {
        wide = true;
        v = rd8(map_exit_numbers + tile_of(spot_row, spot_column));
        if (!(v & 0x80)) {
            take_exit(v);
            (void)tile_of(spot_row, spot_column);      /* worked out again, for nothing */
        }
    } else {
        (void)tile_of(spot_row, spot_column);          /* here too */
    }

    tile = tile_of(door_spot_row, door_spot_column);
    if (!wide) {
        tile = LO(tile);
    }
    if (rd8(map_properties + tile) & DOOR_FOUND) {
        if (wide) {
            wr16(door_x, tile);
        } else {
            wr8(door_x, LO(tile));
        }
        set8(field_requests, DOOR_FOUND);
    }

    if (rd8(strip_first_or_spot_apart) == 0) {
        u8 leader;

        wr8(leader_height, rd8(strip_third_or_spot_height));
        leader = rd8(leader_object);
        wr8(object_upper_depth + leader, rd8(strip_second_or_spot_upper_depth));
        wr8(object_lower_depth + leader, rd8(spot_lower_depth));
    }
    wr8(leader_ground_marks, rd8(strip_rest_or_ground_marks));

    v = rd8(strip_row_or_ground_properties) & 0x0C;
    if (v == 0) {
        wr8(ground_push_x, 0);
        wr8(ground_push_y, 0);
        return;
    }
    wr8(layer_scratch_column, v == 0x04 ? 0x08 : v == 0x08 ? 0x10 : 0x20);
    set8(leader_ground_marks, PUSHED);
    switch (rd8(strip_row_or_ground_properties) & 0x03) {
    case 0:                             /* up */
        push = rd8(layer_scratch_column);
        wr8(ground_push_y, (u8)(-push));
        wr8(ground_push_x, 0);
        break;
    case 1:                             /* down */
        push = rd8(layer_scratch_column);
        wr8(ground_push_y, push);
        wr8(ground_push_x, 0);
        break;
    case 2:                             /* left */
        push = rd8(layer_scratch_column);
        wr8(ground_push_x, (u8)(-push));
        wr8(ground_push_y, 0);
        break;
    default:                            /* right */
        push = rd8(layer_scratch_column);
        wr8(ground_push_x, push);
        wr8(ground_push_y, 0);
        break;
    }
}
