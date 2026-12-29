/* arena_script.c: the places that the waves are fought in, and the script that they have in the arena: the seven characters,
   of whom those in the party are there, and the wave's enemies. Nothing of the place's own script runs. */
#include "arena/arena_parts.h"
#include "rift/rift.h"

enum { OBJECTS = 1 + CHARACTERS + ARENA_ENEMIES, FUNCTIONS = 16, WORDS = 2 * FUNCTIONS, MOST_CODE = 12 };
static u8 script[1 + OBJECTS * (WORDS + MOST_CODE)];
static u32 script_bytes;

/* With room for everybody around the leader: nobody stands behind a wall or a tree, or beyond the map. */
static const ArenaPlace places[] = {
    { 0x013, 38, 38 }, { 0x117, 13, 14 }, { 0x11E, 24, 19 }, { 0x100, 10, 20 },
    { 0x111, 12, 9 }, { 0x0B4, 40, 15 }, { 0x137, 8, 39 }, { 0x16F, 8, 8 },
    { 0x188, 19, 23 }, { 0x064, 8, 12 }, { 0x199, 8, 14 }, { 0x19F, 8, 19 },
    { 0x0F6, 42, 18 }, { 0x170, 15, 13 }, { 0x142, 16, 24 }, { 0x139, 15, 40 }     /* the rift's alone */
};

enum { ARENA_PLACES = 12 };

/* Another one after each boss. */
ArenaPlace arena_place(void)
{
    unsigned wave = arena.wave != 0 ? arena.wave - 1u : 0;

    return places[rift_on() ? rift_place() : wave / BOSS_EVERY % ARENA_PLACES];
}

/* The code of an object, and where its functions begin: the first with the code, which runs as the place is entered up to
   the first 0 in it and goes on behind that afterwards; the others with the 0 at the end, which does nothing. */
static void add_object(unsigned object, const u8 *code, unsigned bytes)
{
    u8 *starts = &script[1 + object * WORDS];
    unsigned at = script_bytes - 1, end = at + bytes - 1;

    for (unsigned function = 0; function < FUNCTIONS; function++) {
        unsigned start = function == 0 ? at : end;

        starts[2 * function] = (u8)start;
        starts[2 * function + 1] = (u8)(start >> 8);
    }
    for (unsigned n = 0; n < bytes; n++) {
        script[script_bytes++] = code[n];
    }
}

/* Where they stand, from the middle of the picture: before the party and to both sides; one alone is large. */
static const s8 spots[ARENA_ENEMIES][2] = { { 0, -3 }, { -4, -2 }, { 4, -2 }, { -5, 1 }, { 5, 1 }, { 0, 5 } };
static const s8 two_spots[2][2] = { { -3, -2 }, { 3, -2 } };
static const s8 one_spot[2] = { 0, -1 };

void arena_make_script(void)
{
    enum { END = 0x00, LOAD_CHARACTER = 0x80, LOAD_ENEMY = 0x83, PLACE = 0x8B, CONTROL = 0xB0, STAY = 0xB2 };
    static const u8 nothing[] = { END, STAY, END };
    static const s8 member_spots[PARTY][2] = { { 0, 2 }, { -2, 3 }, { 2, 3 } };
    ArenaPlace at = arena_place();
    unsigned enemies;

    if (arena.page == ARENA_FIGHT) {
        arena_make_wave();
    }
    enemies = arena.page == ARENA_FIGHT ? arena.enemies.count : 0;
    script[0] = (u8)(1 + CHARACTERS + enemies);
    script_bytes = 1 + script[0] * WORDS;
    add_object(0, nothing, sizeof nothing);
    for (u8 number = 0; number < CHARACTERS; number++) {
        const s8 *spot = member_spots[0];
        u8 code[] = { LOAD_CHARACTER, number, PLACE, 0, 0, END, CONTROL, END };

        for (unsigned place = 1; place < PARTY; place++) {
            spot = game.march[place] == number ? member_spots[place] : spot;
        }
        code[3] = (u8)(at.x + spot[0]);
        code[4] = (u8)(at.y + spot[1]);
        add_object(1u + number, code, sizeof code);
    }
    for (unsigned n = 0; n < enemies; n++) {
        const s8 *spot = enemies == 1 ? one_spot : enemies == 2 ? two_spots[n] : spots[n];
        unsigned part_place, part_up, place = n;
        int up = 0;

        if (rift_on() && rift_boss_in_parts(&part_place, &part_up)) {
            spot = one_spot;
            place = n == 0 ? 0 : part_place;
            up = (n == 0 ? 0 : (int)part_up) - (part_up != 0);     /* a high one stands a tile nearer, or its head is not seen */
        }
        const u8 code[] = {
            LOAD_ENEMY, arena.enemies.kinds[n], (u8)(PARTY + place), PLACE, (u8)(at.x + spot[0]), (u8)(at.y + spot[1] - up),
            END, STAY, END
        };

        add_object(1u + CHARACTERS + n, code, sizeof code);
    }
}

Bytes arena_script(void)
{
    return (Bytes){ script, script_bytes };
}

u8 arena_song(void)
{
    enum { SONG_OF_THE_ARENA = 62 };

    return SONG_OF_THE_ARENA;
}
