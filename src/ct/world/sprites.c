/* The world map's sprites: the list of pictures to show in a frame, sorted, and laid out for the hardware. */
#include "ct.h"

/* The records and the lists of them lie in this bank. */
enum { SPRITE_BANK_START = 0xB000, SPRITES = 64, SPRITE_SIZE = 16 };

/* Both lists are rings through their heads: the previous record's address, then the next one's. */
enum { SHOWN_LIST = 0xB500, FREE_LIST = 0xB504 };

/* The links of 64 free records, ready to be copied into them each frame. */
enum { FRESH_LINKS = 0xB400 };

/* A record's fields: its address in the bank is added. The same places at the very start of
   work RAM are the engine's scratch, and the fields of its objects. */
enum {
    SPRITE_PREVIOUS = world_argument_1,
    SPRITE_NEXT = world_object_state,
    SPRITE_X = world_sprite_x_or_work_word,
    SPRITE_Y = world_try_y,
    SPRITE_LOOK = world_look_x,         /* the object's look flags */
    SPRITE_TILE = world_object_script_bank,         /* 16 bits */
    SPRITE_KIND = world_look_y_or_script_wait,         /* the high byte of the tile word: LARGE, UNSORTED */
    SPRITE_PICTURE = world_object_animation       /* 24 bits */
};

/* An object's fields that a picture takes over. */
enum { OBJECT_LOOK = world_object_look, OBJECT_TILE = world_object_tiles, OBJECT_X = world_object_x,
    OBJECT_Y = world_object_y };

/* The look flags: LOOK_IN_FRONT, the colours and layer in bits 1 to 5, and LOOK_ON_MAP. */
enum { LOOK_IN_FRONT = 0x01, LOOK_ON_MAP = 0x80 };
enum { KIND_LARGE = 0x40, KIND_UNSORTED = 0x80 };

/* The first record on from `sprite` that a new one has to come before: skips those in front,
   and, if asked, those whose feet are lower than or level with `y`. */
static u16 find_place(bool by_height, u16 new_sprite)
{
    u16 at = SHOWN_LIST;

    for (;;) {
        at = rd16(SPRITE_NEXT + at);
        if (at == SHOWN_LIST) {
            return at;
        }
        if (rd16(SPRITE_LOOK + at) & LOOK_IN_FRONT) {
            continue;
        }
        if (by_height) {
            u16 y = rd16(SPRITE_Y + new_sprite);

            if (y <= rd16(SPRITE_Y + at)) {
                continue;
            }
        }
        return at;
    }
}

/*
 * @routine C2:0B53 WorldShowPicture
 * WHAT IT DOES: Adds the current object's picture to those shown in this frame, at its
 * place in the order from front to back.
 * HOW: Takes the first record from the free list and fills it from the object. What stands
 * lower on the map comes first, so it covers what stands behind it. An object with the
 * "in front" flag goes before all those without it, one with the "unsorted" bit in its tile
 * word goes to the very end. If more than 64 are asked for, the free list's own head is
 * taken for a record.
 * WAITS: no.
 * Entry: the object's slot at $4E, the picture's address at $55 (24 bits). Exit: nothing.
 */
void WorldShowPicture(void)
{
    u16 sprite = rd16(SPRITE_NEXT + FREE_LIST);
    u16 before = rd16(SPRITE_PREVIOUS + sprite);
    u16 after = rd16(SPRITE_NEXT + sprite);
    u16 object, place;

    wr16(SPRITE_NEXT + before, after);
    wr16(SPRITE_PREVIOUS + after, rd16(SPRITE_PREVIOUS + sprite));

    object = rd16(world_current_object);
    wr16(SPRITE_X + sprite, rd16(OBJECT_X + object));
    wr16(SPRITE_Y + sprite, rd16(OBJECT_Y + object));
    wr16(SPRITE_PICTURE + sprite, rd16(world_picture));
    wr16(SPRITE_TILE + sprite, rd16(OBJECT_TILE + object));
    wr8(SPRITE_PICTURE + 2 + sprite, rd8(world_picture + 2));
    wr8(SPRITE_LOOK + sprite, rd8(OBJECT_LOOK + object));

    if (rd8(SPRITE_LOOK + sprite) & LOOK_IN_FRONT) {
        place = find_place(false, sprite);
    } else if (rd8(SPRITE_KIND + sprite) & KIND_UNSORTED) {
        place = SHOWN_LIST;
    } else {
        place = find_place(true, sprite);
    }

    before = rd16(SPRITE_PREVIOUS + place);
    wr16(SPRITE_NEXT + sprite, rd16(SPRITE_NEXT + before));
    wr16(SPRITE_NEXT + before, sprite);
    after = rd16(SPRITE_NEXT + sprite);
    wr16(SPRITE_PREVIOUS + sprite, rd16(SPRITE_PREVIOUS + after));
    wr16(SPRITE_PREVIOUS + after, sprite);
}

/*
 * @routine C2:0BF6 WorldPrepareSpriteLinks
 * WHAT IT DOES: Writes the table of links that makes 64 sprite records one free ring.
 * HOW: Four bytes a record: the one before it and the one after it, the ends being the
 * free list's head. It is done once; every frame copies the table into the records.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPrepareSpriteLinks(void)
{
    u32 links = world_argument_1 + FRESH_LINKS;
    int left;

    wr16(links, FREE_LIST);
    links += 4;
    wr16(world_look_x, SPRITE_BANK_START);
    for (left = SPRITES - 1; left != 0; left--) {
        wr16(links, rd16(world_look_x));
        links += 4;
        wr16(world_look_x, (u16)(rd16(world_look_x) + SPRITE_SIZE));
    }
    links = world_argument_1 + FRESH_LINKS + 2;
    wr16(world_look_x, SPRITE_BANK_START + SPRITE_SIZE);
    for (left = SPRITES - 1; left != 0; left--) {
        wr16(links, rd16(world_look_x));
        links += 4;
        wr16(world_look_x, (u16)(rd16(world_look_x) + SPRITE_SIZE));
    }
    wr16(links, FREE_LIST);
}

/*
 * @routine C2:0C4D WorldFreeSprites
 * WHAT IT DOES: Empties the list of pictures to show, at the start of a frame.
 * HOW: The list's head points to itself, and all 64 records get their fresh links and with
 * them are one free ring again. The original does eight records a turn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldFreeSprites(void)
{
    u32 links = world_argument_1 + FRESH_LINKS;
    u16 sprite = SPRITE_BANK_START;
    int i;

    wr16(SPRITE_PREVIOUS + SHOWN_LIST, SHOWN_LIST);
    wr16(SPRITE_NEXT + SHOWN_LIST, SHOWN_LIST);
    wr16(SPRITE_PREVIOUS + FREE_LIST, SPRITE_BANK_START + (SPRITES - 1) * SPRITE_SIZE);
    wr16(SPRITE_NEXT + FREE_LIST, SPRITE_BANK_START);
    wr16(world_look_x, SPRITES / 8);
    do {
        for (i = 0; i < 8; i++) {
            wr16(SPRITE_PREVIOUS + sprite, rd16(links));
            wr16(SPRITE_NEXT + sprite, rd16(links + 2));
            links += 4;
            sprite += SPRITE_SIZE;
        }
    } while (dec16(world_look_x) != 0);
}

/*
 * @routine C2:0CEA WorldLayOutSprites
 * WHAT IT DOES: Turns the frame's sorted pictures into the list the sprite hardware reads.
 * HOW: Goes along the ring of pictures, front first; the record worked on is kept at $10.
 * WAITS: no.
 * Entry: the next free hardware sprite at $4D. Exit: nothing.
 */
void WorldLayOutSprites(void)
{
    u16 sprite = rd16(SPRITE_NEXT + SHOWN_LIST);

    while (sprite != SHOWN_LIST) {
        wr16(world_object_tiles, sprite);
        WorldLayOutPicture(sprite);
        sprite = rd16(world_object_tiles);
        sprite = rd16(SPRITE_NEXT + sprite);
    }
}

/* The way from the picture's edge to a place on the map, the short way round: below `behind`
   (a negative number) or from `ahead` on, the other way round the map is shorter. */
static u16 around_the_map(u16 place, u16 edge, u16 size, u16 behind, u16 ahead)
{
    u16 distance = (u16)(place - edge);

    if (distance & 0x8000) {
        if (distance < behind) {
            distance += size;
        }
    } else if (distance >= ahead) {
        distance -= size;
    }
    return distance;
}

/* A signed byte of the picture's data, read as a word like the original does. */
static u16 signed_byte(u16 at)
{
    u16 value = rd16(rd24(world_picture) + at) & 0xFF;

    return value & 0x80 ? value | 0xFF00 : value;
}

/* Fills the next hardware sprite: place at $08, tile and look in `look`. */
static void add_hardware_sprite(u16 look)
{
    u16 slot = (u16)((rd16(world_sprites_used) & 0x7F) * 4);
    u8 number, bits;

    wr16(sprite_table + slot, rd16(world_look_x));
    wr16(sprite_table + 2 + slot, look);

    /* Two bits for each sprite in the table behind: its size and the ninth bit of x. */
    wr8(world_object_y_fraction, rd8(world_tile_kinds_pointer));
    number = rd8(world_sprites_used) & 3;
    bits = rd8(world_object_y_fraction);
    wr8(world_object_y_fraction, bits >> 1);
    number = (u8)(number << 1 | (bits & 1));
    bits = rd8(world_try_x);
    wr8(world_try_x, bits >> 1);
    number = (u8)(number << 1 | (bits & 1));
    slot = rd8(world_sprites_used) >> 2;
    bits = rd8(world_sprite_high_bits + number);
    wr8(sprite_high_table + slot, bits | rd8(sprite_high_table + slot));
    inc16(world_sprites_used);
}

/*
 * @routine C2:0D08 WorldLayOutPicture
 * WHAT IT DOES: Writes the hardware sprites of one picture: all its parts that can be seen.
 * HOW: A picture is a count and, for each part, four bytes: x and y from the object's place
 * (signed), and the tile word. The object's own tile word is added to that and its colours
 * and layer set. If the object stands on the map, the scroll is taken off its place first,
 * the short way round the map. Parts more than a sprite's width outside the picture are left
 * out. The y word is written over the high byte of x, so the two bytes the hardware wants
 * stand side by side; the ninth bit of x is kept apart at $05. There is no check for more
 * than 128 sprites: the numbers start again at 0, but the size bits then go on past the
 * table's end.
 * WAITS: no.
 * Entry: x, the picture's record; the next free hardware sprite at $4D. Exit: nothing.
 */
void WorldLayOutPicture(u16 x)
{
    u16 sprite = x;
    u16 look, place, edge;
    u8 parts;

    wr16(world_picture, rd16(SPRITE_PICTURE + sprite));
    wr8(world_picture + 2, rd8(SPRITE_PICTURE + 2 + sprite));
    parts = rd8(rd24(world_picture));
    wr8(world_argument_1, parts);
    wr8(world_argument_2, 0);
    wr16(world_tile_kinds_pointer, rd8(SPRITE_KIND + sprite) & KIND_LARGE ? 1 : 0);
    inc16(world_picture);
    look = rd16(SPRITE_LOOK + sprite);
    wr16(world_object_state, (u16)(LO(look) << 8) & 0x3E00);
    wr16(world_try_y, rd16(SPRITE_TILE + sprite) & 0x3FFF);
    wr16(world_other_x, rd16(SPRITE_X + sprite));
    wr16(world_other_y_or_animation_wait, rd16(SPRITE_Y + sprite));
    if (rd16(SPRITE_LOOK + sprite) & LOOK_ON_MAP) {
        place = rd16(world_other_x);
        edge = rd16(world_object_tiles_above);
        wr16(world_other_x, around_the_map(place, edge, 0x600, 0xFD00, 0x300));
        place = rd16(world_other_y_or_animation_wait);
        edge = rd16(world_object_way);
        wr16(world_other_y_or_animation_wait, around_the_map(place, edge, 0x400, 0xFE00, 0x200));
    }
    do {
        place = signed_byte(0);
        place += rd16(world_other_x);
        wr16(world_look_x, place);
        wr16(world_sprite_x_or_work_word, place);
        if ((u16)(place + 15) < 256 + 15) {
            place = signed_byte(1);
            place += rd16(world_other_y_or_animation_wait);
            wr16(world_object_script_bank, place);
            if ((u16)(place + 15) < 224 + 15) {
                look = rd16(rd24(world_picture) + 2);
                look += rd16(world_try_y);
                look |= rd16(world_object_state);
                add_hardware_sprite(look);
            }
        }
        wr16(world_picture, (u16)(rd16(world_picture) + 4));
    } while (dec16(world_argument_1) != 0);
}
