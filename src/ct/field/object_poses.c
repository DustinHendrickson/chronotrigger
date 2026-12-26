/*
 * object_poses.c: making an object's picture. A pose is a list of 8 by 8
 * tiles and the distances of its sprites; the tiles are put together in a
 * buffer in work RAM, sent to video RAM later, and the sprites are listed.
 * There is a routine for each size of object: 4, 8, 12 and 24 sprites of 16
 * by 16 dots. The large ones are made in parts, one part a call, so that the
 * work fits in a frame.
 */
#include "ct.h"

enum {
    SPRITE_BYTES = 8,
    TILE_BYTES = 0x20,
    TILE_FLIPPED = 0x4000,
    NO_JUMP = 0xFF,
    /* what a pose takes: tile words, then two bytes for each sprite */
    POSE_4 = 0x28,
    POSE_8 = 0x50,
    POSE_12 = 0x78,
    /* where the distances stand in it */
    DISTANCES_4 = 0x20,
    DISTANCES_8 = 0x40,
    DISTANCES_12 = 0x60,
    DISTANCES_24 = 0xC0,
    FIXED_POSE = 3,             /* the animation kind of an object that holds one pose */
    HEAD_DISTANCE = 0xE8,       /* 24 lines above the object */
    SPLIT_TILE = 0x68,          /* 12 sprites from this tile on reach the row's end after 4 */
    LIST_READY = 0x80
};

/* Where the object's tiles are packed, in work RAM or in the ROM. */
static void set_graphics(u8 object)
{
    wr8(field_source_pointer_bank, rd8(object_tiles_bank + object));
    wr8(field_target_pointer_bank, 0x7F);
    wr16(field_source_pointer, rd16(object_tiles_address + object));
}

/* The bank of the lists that give an animation's poses. */
static void set_pose_list_bank(void)
{
    wr8(field_list_pointer_bank, BANK(pose_data));
}

/* Points at the object's pose: its number times the size of one. */
static void find_pose(u8 object, u8 size)
{
    u16 at;

    wr8(WRMPYA, rd8(object_pose + object));
    wr8(WRMPYB, size);
    wr8(pose_pointer + 2, rd8(object_poses_bank + object));
    at = rd16(RDMPYL);
    wr16(pose_pointer, (u16)(at + rd16(object_poses_address + object)));
}

/* A new pose needs a new place in the tile buffer. False when it is the pose
   the object has, or when there is no place. */
static bool take_pose(u8 object, u8 pose, struct r_x8_c (*take_room)(void))
{
    struct r_x8_c room;

    if (pose == rd8(object_pose + object)) {
        return false;
    }
    wr8(direction_or_pose_wanted, pose);
    room = take_room();
    if (!room.c) {
        return false;
    }
    wr8(object_pose + room.x, rd8(direction_or_pose_wanted));
    return true;
}

/* Copies tiles of the pose, one after the other, to the buffer. */
static void copy_tiles(u16 count, u16 from)
{
    u16 at = from;

    wr16(field_scratch_counter, count);
    for (;;) {
        u16 tile = rd16(rd24(pose_pointer) + at);

        if ((tile & TILE_FLIPPED) == 0) {
            at = ObjectTileCopy(tile, at);
        } else {
            at = ObjectTileCopyFlipped(tile, at);
        }
        at = (u16)(at + 2);
        if (dec16(field_scratch_counter) == 0) {
            return;
        }
        wr16(field_target_pointer, (u16)(rd16(field_target_pointer) + TILE_BYTES));
    }
}

static void open_buffer(void)
{
    wr8(WMADDH, 0x01);
    wr16(WMADDL, rd16(field_target_pointer));
}

/* Finds the pose and copies its tiles from `from` on to `room` bytes into the
   object's place in the buffer. */
static void copy_part(u8 object, u8 size, u16 room, u16 count, u16 from)
{
    wr16(field_target_pointer, (u16)(rd16(object_buffer_place + object) + room));
    find_pose(object, size);
    open_buffer();
    copy_tiles(count, from);
}

/* The next stretch of the same pose, elsewhere in the buffer. */
static void copy_next_part(u16 room, u16 count, u16 from)
{
    u16 object = rd16(current_object);
    u16 at = (u16)(rd16(object_buffer_place + object) + room);

    wr16(field_target_pointer, at);
    wr16(WMADDL, at);
    copy_tiles(count, from);
}

/* Lists the finished tiles for the next vertical blank: two blocks. */
static void queue_upload(u16 second_place, u16 second_from, u16 first_size, u16 second_size)
{
    u8 object = rd8(current_object);
    u16 place = (u16)((rd16(object_first_tile + object) & 0x01FF) << 4);
    u8 slot = rd8(object_upload_slot);
    u16 from;

    wr16(object_upload_place + slot, place);
    wr16(object_upload_place_second + slot, (u16)(place + second_place));
    object = rd8(current_object);
    from = rd16(object_buffer_place + object);
    slot = rd8(object_upload_slot);
    wr16(object_upload_from + slot, from);
    wr16(object_upload_from_second + slot, (u16)(from + second_from));
    wr16(object_upload_size + slot, first_size);
    wr16(object_upload_size_second + slot, second_size);
    inc16(object_upload_waiting + slot);
    slot = (u8)(slot + 2);
    wr16(object_upload_waiting + slot, 0);
    wr8(object_upload_slot, slot);
}

/* The sprites' distances from the object: x with its sign, then y. */
static void list_distances(u32 list, u16 from, int count)
{
    u16 at = from;
    int i;

    for (i = 0; i < count; i++) {
        u8 across = rd8(rd24(pose_pointer) + at);

        wr8(list, across);
        wr8(list + 1, (across & 0x80) != 0 ? 0xFF : 0x00);
        at++;
        wr8(list + 2, rd8(rd24(pose_pointer) + at));
        at++;
        list += SPRITE_BYTES;
    }
}

/* The sprites' tiles in video RAM: two columns further each time, and a row
   further before the sprite `jump`. */
static void list_tiles(u32 list, u16 object, int count, int jump)
{
    u8 tile = rd8(object_first_tile + object);
    int i;

    for (i = 0; i < count; i++) {
        if (i == jump) {
            tile = (u8)(tile + 0x10);
        }
        wr8(list, tile);
        tile = (u8)(tile + 2);
        list += SPRITE_BYTES;
    }
}

/* Palette and high tile bit, which all of an object's sprites share. */
static u8 common_look(u16 object)
{
    u8 look = rd8(object_palette + object);

    look |= rd8(object_first_tile_high + object);
    wr8(field_scratch_word, look);
    return look;
}

/* The looks, by rows of four: the first row has the depth of the object's
   upper part, the others that of its lower part. */
static void list_looks(u32 list, u16 object, int rows)
{
    u8 look = common_look(object);
    int row, i;

    for (row = 0; row < rows; row++) {
        if (row == 0) {
            look |= rd8(object_upper_depth + object);
        } else {
            look = rd8(field_scratch_word);
            look |= rd8(object_lower_depth + object);
        }
        for (i = 0; i < 4; i++) {
            wr8(list, look);
            list += SPRITE_BYTES;
        }
    }
}

/* The looks of a small object, sprite by sprite: those 1 to 24 lines above the
   object's own line belong to its lower part. */
static void list_looks_by_height(u32 distances, u32 list, u16 object)
{
    int i;

    (void)common_look(object);
    for (i = 0; i < 4; i++) {
        u8 up = rd8(distances);
        u8 look = rd8(field_scratch_word);

        look |= rd8((up >= HEAD_DISTANCE ? object_lower_depth : object_upper_depth) + object);
        wr8(list, look);
        distances += SPRITE_BYTES;
        list += SPRITE_BYTES;
    }
}

/* The sprite list of a pose of 4, 8 or 12 sprites, made ready beside the shown one. */
static void list_next_pose(u16 from, int count, int jump)
{
    u32 first = rd16(object_sprite_list + rd8(current_object));
    u16 object;

    list_distances(next_sprite_list + 2 + first, from, count);
    object = rd16(current_object);
    list_tiles(next_sprite_list + 6 + first, object, count, jump);
    if (count == 4) {
        list_looks_by_height(next_sprite_list + 4 + first, next_sprite_list + 7 + first, object);
    } else {
        list_looks(next_sprite_list + 7 + first, object, count / 4);
    }
}

/* The same, straight into the shown list, which is then marked as ready. */
static void list_shown_pose(u8 object8, u16 from, int count, int jump)
{
    u32 first = rd16(object_sprite_list + object8);
    u16 object;

    list_distances(shown_sprite_list + 2 + first, from, count);
    object = rd16(current_object);
    list_tiles(shown_sprite_list + 6 + first, object, count, jump);
    if (count == 4) {
        list_looks_by_height(shown_sprite_list + 4 + first, shown_sprite_list + 7 + first, object);
    } else {
        list_looks(shown_sprite_list + 7 + first, object, count / 4);
    }
    wr8(object_sprite_state + rd16(current_object), LIST_READY);
}

/*
 * @routine C0:CBDC ObjectPoseMake4
 * WHAT IT DOES: Makes the next picture of a small object, four sprites, in one go.
 * HOW: The pose comes from the animation, or is a fixed one. If it is new and there is
 * room in the tile buffer, its 16 tiles are copied, two blocks of 8 are listed for the
 * next vertical blank, and the sprites are listed beside the shown ones. Each sprite is
 * given the depth of the object's upper or lower part by its height. When there is no
 * room the picture is simply not made, and the object leaves the queue.
 * WAITS: no.
 * Entry: X the object. Exit: carry clear: done.
 */
bool ObjectPoseMake4(u8 object)
{
    u8 pose;

    set_graphics(object);
    set_pose_list_bank();
    if (rd8(object_animation_kind + object) == FIXED_POSE) {
        pose = rd8(object_fixed_pose + object);
    } else {
        struct r_a8_c next = ObjectPoseLookUp(object);

        if (!next.c) {
            return false;
        }
        pose = next.a;
    }
    if (!take_pose(object, pose, ObjectTileRoomTake1)) {
        return false;
    }

    copy_part(rd8(current_object), POSE_4, 0, 16, 0);
    queue_upload(0x0100, 0x0100, 0x0100, 0x0100);
    list_next_pose(DISTANCES_4, 4, NO_JUMP);
    inc8(object_sprite_state + rd16(current_object));
    return false;
}

/*
 * @routine C0:CDC8 ObjectPoseRestore4
 * WHAT IT DOES: Lists the four sprites of a small object again from the pose it has.
 * HOW: Distances, tiles and looks go straight to the shown list, which is marked as ready.
 * No tile is copied.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectPoseRestore4(void)
{
    u8 object = rd8(current_object);

    find_pose(object, POSE_4);
    list_shown_pose(object, DISTANCES_4, 4, NO_JUMP);
}

/*
 * @routine C0:CEF5 ObjectPoseMake8
 * WHAT IT DOES: Makes the next picture of a middle sized object, eight sprites.
 * HOW: An animated one is made in two parts; the parts done so far say which is next. A
 * fixed pose is made at once: 32 tiles, sent as two blocks of 16, then the sprite list,
 * and both parts are counted.
 * WAITS: no.
 * Entry: X the object. Exit: carry set: call again for the second part.
 */
bool ObjectPoseMake8(u8 object)
{
    u16 current;

    set_graphics(object);
    set_pose_list_bank();
    if (rd8(object_animation_kind + object) != FIXED_POSE) {
        if ((rd8(object_sprite_state + object) & 0x7F) != 0) {
            return ObjectPoseMake8Second(object);
        }
        return ObjectPoseMake8First(object);
    }
    if (!take_pose(object, rd8(object_fixed_pose + object), ObjectTileRoomTake2)) {
        return false;
    }

    copy_part(rd8(current_object), POSE_8, 0, 32, 0);
    queue_upload(0x0100, 0x0200, 0x0200, 0x0200);
    list_next_pose(DISTANCES_8, 8, NO_JUMP);
    current = rd16(current_object);
    inc8(object_sprite_state + current);
    inc8(object_sprite_state + current);
    return false;
}

/*
 * @routine C0:D124 ObjectPoseRestore8
 * WHAT IT DOES: Lists the eight sprites of a middle sized object again from the pose it has.
 * HOW: As ObjectPoseRestore4; the first four sprites have the depth of the upper part.
 * WAITS: no.
 * Entry: X the object. Exit: nothing.
 */
void ObjectPoseRestore8(u8 object)
{
    find_pose(object, POSE_8);
    list_shown_pose(object, DISTANCES_8, 8, NO_JUMP);
}

/*
 * @routine C0:D28A ObjectPoseMake8First
 * WHAT IT DOES: The first part of a middle sized object's next picture: the upper 16 tiles.
 * HOW: Looks up the pose and takes room for all of it; if it is not new, or there is no
 * room, nothing is done. Then one part is counted.
 * WAITS: no.
 * Entry: X the object. Exit: carry set: call again for the second part.
 */
bool ObjectPoseMake8First(u8 object)
{
    struct r_a8_c next = ObjectPoseLookUp(object);

    if (!next.c) {
        return false;
    }
    if (!take_pose(object, next.a, ObjectTileRoomTake2)) {
        return false;
    }
    copy_part(rd8(current_object), POSE_8, 0, 16, 0);
    inc8(object_sprite_state + rd8(current_object));
    return true;
}

/*
 * @routine C0:D30D ObjectPoseMake8Second
 * WHAT IT DOES: The second part of a middle sized object's next picture: the lower 16
 * tiles and the sprite list.
 * HOW: All 32 tiles are then listed for the next vertical blank as two blocks, and the
 * second part is counted, which lets the picture be shown.
 * WAITS: no.
 * Entry: X the object. Exit: carry clear: done.
 */
bool ObjectPoseMake8Second(u8 object)
{
    copy_part(object, POSE_8, 0x0200, 16, 0x20);
    queue_upload(0x0100, 0x0200, 0x0200, 0x0200);
    list_next_pose(DISTANCES_8, 8, NO_JUMP);
    inc8(object_sprite_state + rd16(current_object));
    return false;
}

/* The first part of twelve sprites: the pose, room for it and 16 tiles. */
static bool make_12_first(u8 object, bool split)
{
    struct r_a8_c next = ObjectPoseLookUp(object);

    if (!next.c) {
        return false;
    }
    if (!take_pose(object, next.a, ObjectTileRoomTake3)) {
        return false;
    }
    if (split) {
        copy_part(rd8(current_object), POSE_12, 0, 16, 0);
    } else {
        copy_part(rd8(current_object), POSE_12, 0, 8, 0);
        copy_next_part(0x0200, 8, 0x10);
    }
    inc8(object_sprite_state + rd8(current_object));
    return true;
}

/*
 * @routine C0:D4F7 ObjectPoseMake12
 * WHAT IT DOES: Makes the next picture of a large object, twelve sprites, in three parts.
 * HOW: Each part copies 16 of the 48 tiles; the last one also lists two blocks for the
 * next vertical blank and the sprites. The buffer is laid out so that two blocks are
 * enough: in video RAM the object's tiles go on in the next pair of tile rows after eight
 * sprites, or, from tile $68 on, after four, and the parts put their tiles where that
 * asks for. An object that holds a fixed pose gets no picture here.
 * WAITS: no.
 * Entry: X the object. Exit: carry set: call again. With a fixed pose it is always set, so
 * the queue never gets past such an object.
 */
bool ObjectPoseMake12(u8 object)
{
    u8 part;
    bool split;

    set_graphics(object);
    set_pose_list_bank();
    if (rd8(object_animation_kind + object) == FIXED_POSE) {
        return true;
    }

    part = rd8(object_sprite_state + object) & 0x7F;
    split = rd8(object_first_tile + object) == SPLIT_TILE;
    if (part == 0) {
        return make_12_first(object, split);
    }
    if (part == 1) {
        object = rd8(current_object);
        if (split) {
            copy_part(object, POSE_12, 0x0200, 8, 0x20);
            copy_next_part(0x0400, 8, 0x30);
        } else {
            copy_part(object, POSE_12, 0x0100, 8, 0x20);
            copy_next_part(0x0300, 8, 0x30);
        }
        inc8(object_sprite_state + rd8(current_object));
        return true;
    }

    if (split) {
        copy_part(object, POSE_12, 0x0300, 8, 0x40);
        copy_next_part(0x0500, 8, 0x50);
        queue_upload(0x0100, 0x0100, 0x0100, 0x0500);
        list_next_pose(DISTANCES_12, 12, 4);
    } else {
        copy_part(object, POSE_12, 0x0400, 16, 0x40);
        queue_upload(0x0300, 0x0500, 0x0500, 0x0100);
        list_next_pose(DISTANCES_12, 12, 8);
    }
    inc8(object_sprite_state + rd16(current_object));
    return false;
}

/*
 * @routine C0:DD28 ObjectPoseRestore12
 * WHAT IT DOES: Lists the twelve sprites of a large object again from the pose it has.
 * HOW: As ObjectPoseRestore4. The tiles go on in the next pair of tile rows after eight
 * sprites, or after four when the object's first tile is $68.
 * WAITS: no.
 * Entry: X the object. Exit: nothing.
 */
void ObjectPoseRestore12(u8 object)
{
    int jump = rd8(object_first_tile + object) == SPLIT_TILE ? 4 : 8;

    find_pose(object, POSE_12);
    list_shown_pose(object, DISTANCES_12, 12, jump);
}

/* The only pose of a very large object; index is the current object's. */
static void make_24(u16 index)
{
    enum { SPRITES = 24, BUFFER = 0x3800, FIRST_TILE = 0x40, LOOK = 0x22 };
    u32 first;
    int i;

    wr16(object_buffer_place + index, BUFFER);
    wr16(field_target_pointer, BUFFER);
    wr8(object_pose + index, 0);
    wr8(pose_pointer + 2, rd8(object_poses_bank + index));
    wr16(pose_pointer, rd16(object_poses_address + index));
    open_buffer();
    copy_tiles(4 * SPRITES, 0);

    wr8(VMAIN, 0x80);
    wr8(BBAD7, LO(VMDATAL));
    wr8(DMAP7, 0x01);
    wr8(A1B7, 0x7F);
    wr16(VMADDL, FIRST_TILE * 0x10);
    wr16(A1T7L, BUFFER);
    wr16(DAS7L, 4 * SPRITES * TILE_BYTES);
    wr8(MDMAEN, 0x80);

    first = rd16(object_sprite_list + rd16(current_object));
    list_distances(shown_sprite_list + 2 + first, DISTANCES_24, SPRITES);
    for (i = 0; i < SPRITES; i++) {
        u8 tile = (u8)(FIRST_TILE + (i / 8) * 0x20 + (i % 8) * 2);

        wr8(shown_sprite_list + 6 + first + (u32)i * SPRITE_BYTES, tile);
    }
    for (i = 0; i < SPRITES; i++) {
        wr8(shown_sprite_list + 7 + first + (u32)i * SPRITE_BYTES, LOOK);
    }
}

/*
 * @routine C0:E12A ObjectPoseMake24
 * WHAT IT DOES: Makes the one picture of a very large object, twenty-four sprites, when
 * it is put on the map or the map comes back.
 * HOW: Its 96 tiles are put together in the buffer from the start and sent to video RAM
 * at once, so the screen must be off. The sprites take tiles $40 to $8F in three double
 * rows of eight, all with the same look, and go straight into the shown list. Entered
 * with 16-bit index registers it takes the current object's number as a word.
 * WAITS: no.
 * Entry: X the object. Exit: Y the low byte of the place of the last distance in the pose.
 */
u8 ObjectPoseMake24(u8 object)
{
    set_graphics(object);
    make_24(rd8(current_object));
    return DISTANCES_24 + 2 * 24 - 1;
}

void ObjectPoseMake24_x16(u16 object)
{
    wr8(field_source_pointer_bank, rd8(object_tiles_bank + object));
    wr8(field_target_pointer_bank, 0x7F);
    wr16(field_source_pointer, rd16(object_tiles_address + object));
    make_24(rd16(current_object));
}
