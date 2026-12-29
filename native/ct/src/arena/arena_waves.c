/* arena_waves.c: which enemies come in a wave, how strong they are, and what they bring. */
#include <string.h>

#include "arena/arena_parts.h"
#include "data/battle_enemies_tables.h"
#include "data/battle_party_tables.h"
#include "rift/rift.h"

/* The enemies that can come, by their levels: those that fight as they should away from the places they belong to, and that
   any team can beat. */
static const u8 usual[] = {
    12, 94, 141, 13, 16, 19, 21, 28, 30, 72, 80, 75, 25, 46, 49, 62,
    63, 124, 17, 34, 39, 84, 134, 91, 106, 140, 18, 85, 137, 105, 163, 175,
    138, 3, 26, 35, 45, 71, 99, 115, 8, 29, 51, 113, 116, 1, 22, 42,
    76, 136, 77, 78, 79, 23, 38, 70, 93, 107, 108, 121, 123, 135, 5, 74,
    81, 87, 52, 117, 97, 98, 118, 122, 92, 131, 61, 2, 14, 101, 238, 40,
    27, 82, 125, 73, 213, 214, 244, 88, 89, 59, 86, 112, 171, 172, 208, 245,
    41, 47, 129, 139, 32, 44, 48, 7, 9, 64, 67, 132, 142, 133, 83, 150,
    164
};

/* The bosses, one after the other; when all were there they come again, stronger. None is among them whom only magic or
   lightning hurts: not every team has it. */
typedef struct Boss { u8 kinds[2], life; } Boss;       /* the second: 0 none; hit points in tenths, 0: his own */
static const Boss bosses[] = {
    { { 144 }, 0 }, { { 151, 152 }, 0 }, { { 153 }, 0 },        /* Yakra, Masa and Mune, the two as one */
    { { 159 }, 0 }, { { 158 }, 0 }, { { 188 }, 0 },             /* Flea, Slash, Black Tyrano */
    { { 149 }, 0 }, { { 186, 187 }, 0 }, { { 250 }, 0 },        /* Golem, Super Slash and Flea Plus, Magus */
    { { 199 }, 0 }, { { 192 }, 24 }, { { 189 }, 0 }             /* Yakra XIII, Atropos, Rust Tyrano */
};

static const Boss *boss_of(unsigned wave)
{
    return &bosses[(wave / BOSS_EVERY - 1) % COUNT(bosses)];
}

/* ---- chance ---- */

/* The same for the same wave of a run, however often it is made. */
static u32 stirred(u32 number)
{
    number ^= number >> 16;
    number *= 0x45D9F3Bu;
    number ^= number >> 16;
    number *= 0x45D9F3Bu;
    return number ^ number >> 16;
}

unsigned arena_chance(u32 *chance, unsigned below)
{
    *chance = stirred(*chance + 0x9E3779B9u);
    return *chance % below;
}

/* ---- the enemies ---- */

unsigned arena_wave_level(void)
{
    return rift_on() ? rift_level() : arena.wave + 2u;
}

/* Beyond the strongest enemies there are, the strongest come. */
static unsigned level_looked_for(unsigned level)
{
    enum { HIGHEST = 48 };

    return level < HIGHEST ? level : HIGHEST;
}

static bool fits(u8 kind, unsigned for_level)
{
    enum { LOWER = 5, HIGHER = 1 };
    unsigned level = enemy_records[kind].level, meant = level_looked_for(for_level);

    return level <= meant + HIGHER && level + LOWER >= meant;
}

u8 arena_draw_kind(u32 *chance, unsigned level)
{
    unsigned fitting = 0, chosen;

    for (unsigned n = 0; n < COUNT(usual); n++) {
        fitting += fits(usual[n], level);
    }
    if (fitting == 0) {
        return usual[arena_chance(chance, COUNT(usual))];
    }
    chosen = arena_chance(chance, fitting);
    for (unsigned n = 0; n < COUNT(usual); n++) {
        if (fits(usual[n], level) && chosen-- == 0) {
            return usual[n];
        }
    }
    return usual[0];
}

/* All the hit points of a wave together: its enemies are more, or larger. */
unsigned arena_points_meant(unsigned for_level)
{
    unsigned level = level_looked_for(for_level);

    return 60 + 14 * level + 4 * level * level;
}

/* One kind or two, by turns, as long as their points are not too many. */
static void draw_enemies(ArenaWave *wave, u32 *chance)
{
    enum { FEWEST = 2, KINDS = 2 };
    unsigned most = FEWEST + 1 + arena_chance(chance, 2) + (arena.wave > 12), points = 0;
    u8 kinds[KINDS];

    kinds[0] = arena_draw_kind(chance, arena_wave_level());
    kinds[1] = arena_draw_kind(chance, arena_wave_level());
    most = most < ARENA_ENEMIES ? most : ARENA_ENEMIES;
    while (wave->count < most) {
        u8 kind = kinds[wave->count % KINDS];

        points += enemy_records[kind].hp;
        if (wave->count >= FEWEST && points > arena_points_meant(arena_wave_level())) {
            return;
        }
        wave->kinds[wave->count++] = kind;
    }
}

void arena_make_wave(void)
{
    u32 chance = arena.seed ^ stirred(arena.wave);
    ArenaWave *wave = &arena.enemies;

    memset(wave, 0, sizeof *wave);
    if (rift_on()) {
        rift_make_wave(wave);
        return;
    }
    wave->boss = arena.wave % BOSS_EVERY == 0;
    if (wave->boss) {
        const Boss *boss = boss_of(arena.wave);

        wave->kinds[0] = boss->kinds[0];
        wave->kinds[1] = boss->kinds[1];
        wave->count = boss->kinds[1] != 0 ? 2 : 1;
    } else {
        draw_enemies(wave, &chance);
    }
}

/* ---- how strong they are ---- */

/* How far the wave is above what the enemy is by itself. */
static unsigned levels_above(u8 kind)
{
    enum { NOT_COUNTED = 5 };
    unsigned level = enemy_records[kind].level + NOT_COUNTED, meant = arena_wave_level();

    return meant > level ? meant - level : 0;
}

u16 arena_strengthened(u8 kind, u16 points)
{
    enum { MOST = 60000, A_LEVEL = 6, A_LEVEL_OF_A_BOSS = 3 };
    u32 more = points * (100u + levels_above(kind) * (arena.enemies.boss ? A_LEVEL_OF_A_BOSS : A_LEVEL)) / 100;

    if (rift_on()) {
        more = more * rift_life_percent() / 100;
    } else if (arena.enemies.boss && boss_of(arena.wave)->life != 0) {
        more = more * boss_of(arena.wave)->life / 10;
    }
    return (u16)(more < MOST ? more : MOST);
}

/* The enemies' blows grow with the waves once their kinds do not. */
unsigned arena_damage_percent(bool by_member)
{
    enum { A_LEVEL = 3 };

    unsigned percent = by_member || arena.enemies.count == 0 ? 100
                                                             : 100 + levels_above(arena.enemies.kinds[0]) * A_LEVEL;

    return rift_on() ? percent * rift_damage_percent(by_member) / 100 : percent;
}

/* ---- what they bring ---- */

/* A level a wave for as long as the kinds of enemies grow, whatever they were; a boss is worth two. */
/* What the enemies of a wave leave, and what the arena pays on top; a boss is worth twice as much. */
static u32 money_left(unsigned wave)
{
    return 120 + 60 * wave + 5 * wave * wave;
}

static u32 prize_paid(unsigned wave)
{
    return 80 + 40 * wave + 3 * wave * wave;
}

u32 arena_income(unsigned wave)
{
    return money_left(wave) + prize_paid(wave);
}

void arena_rewards(u32 *experience, u32 *money, u32 *technique_points)
{
    enum { FIRST_LEVEL = 5 };
    unsigned level = FIRST_LEVEL + arena.wave - 1u, times = arena.enemies.boss ? 2 : 1;

    *experience = experience_for_level[level < MOST_LEVEL ? level : MOST_LEVEL - 1] * times;
    *money = money_left(arena.wave) * times;
    *technique_points = (5 + 3 * arena.wave) * times;
    if (rift_on()) {
        rift_rewards(experience, money, technique_points);
    }
}

u32 arena_prize(void)
{
    return prize_paid(arena.wave) * (arena.enemies.boss ? 2 : 1);
}

u32 arena_rest_price(void)
{
    return 20 + 10 * arena.wave + arena.wave * arena.wave;
}
