/* rift_map.c: the paths of an age. Each step has a few nodes on six lanes; every one of them leads to two or more of the
   next step, of different kinds where that can be, so that there is something to choose all the way to the boss. */
#include <string.h>

#include "rift/rift_parts.h"

enum { LAST_STEP = BOSS_ROW - 1, HARD_FROM = 2, FEWEST = 3, MOST = 5 };

/* The nodes of a step, from above. */
typedef struct Step { u8 lanes[RIFT_COLUMNS]; unsigned count; } Step;

bool rift_can_reach(const RiftMap *map, unsigned row, unsigned from, unsigned to)
{
    return (map->ways[row][from] & (1u << to)) != 0;
}

static unsigned ways_from(const RiftMap *map, unsigned row, unsigned column)
{
    unsigned count = 0;

    for (unsigned to = 0; to < RIFT_COLUMNS; to++) {
        count += rift_can_reach(map, row, column, to);
    }
    return count;
}

/* ---- where the nodes are ---- */

static Step draw_step(unsigned count, u32 *chance)
{
    Step step = { .count = 0 };
    unsigned left = count;

    for (u8 lane = 0; lane < RIFT_COLUMNS; lane++) {
        if (arena_chance(chance, RIFT_COLUMNS - lane) < left) {
            step.lanes[step.count++] = lane;
            left--;
        }
    }
    return step;
}

static void lead(RiftMap *map, unsigned row, unsigned from, unsigned to)
{
    map->ways[row][from] |= (u8)(1u << to);
}

static unsigned apart(unsigned one, unsigned other)
{
    return one > other ? one - other : other - one;
}

/* From the upper end of both steps to the lower: so everyone is reached and leads on, and none of these ways cross. The
   nearer of the two next pairs is the likelier one. */
static void join(RiftMap *map, unsigned row, const Step *here, const Step *next, u32 *chance)
{
    unsigned i = 0, j = 0;

    lead(map, row, here->lanes[0], next->lanes[0]);
    while (i + 1 < here->count || j + 1 < next->count) {
        if (i + 1 == here->count) {
            j++;
        } else if (j + 1 == next->count) {
            i++;
        } else {
            unsigned by_i = apart(here->lanes[i + 1], next->lanes[j]), by_j = apart(here->lanes[i], next->lanes[j + 1]);

            if (arena_chance(chance, 4) == 0) {
                i++;
                j++;
            } else if (by_i < by_j || (by_i == by_j && arena_chance(chance, 2) == 0)) {
                i++;
            } else {
                j++;
            }
        }
        lead(map, row, here->lanes[i], next->lanes[j]);
    }
}

/* Whoever would lead to one node only leads to the nearest other one too, across another way if it must be. */
static void add_choices(RiftMap *map, unsigned row, const Step *here, const Step *next)
{
    for (unsigned i = 0; i < here->count; i++) {
        unsigned from = here->lanes[i], best = RIFT_COLUMNS;

        if (ways_from(map, row, from) > 1) {
            continue;
        }
        for (unsigned j = 0; j < next->count; j++) {
            unsigned to = next->lanes[j];

            if (!rift_can_reach(map, row, from, to) && (best == RIFT_COLUMNS || apart(from, to) < apart(from, best))) {
                best = to;
            }
        }
        if (best != RIFT_COLUMNS) {
            lead(map, row, from, best);
        }
    }
}

/* ---- what they are ---- */

/* The nodes that lead here, a bit for each. */
static unsigned before(const RiftMap *map, unsigned row, unsigned column)
{
    unsigned bits = 0;

    for (unsigned from = 0; row > 0 && from < RIFT_COLUMNS; from++) {
        bits |= rift_can_reach(map, row - 1, from, column) ? 1u << from : 0;
    }
    return bits;
}

static bool comes_after(const RiftMap *map, unsigned row, unsigned column, u8 kind)
{
    unsigned bits = before(map, row, column);

    for (unsigned from = 0; from < RIFT_COLUMNS; from++) {
        if ((bits & (1u << from)) && map->kinds[row - 1][from] == kind) {
            return true;
        }
    }
    return false;
}

/* Whether one of this kind stands beside it for the same choice. */
static bool beside_its_like(const RiftMap *map, unsigned row, unsigned column, u8 kind)
{
    unsigned bits = before(map, row, column);

    for (unsigned other = 0; other < RIFT_COLUMNS; other++) {
        if (other != column && map->kinds[row][other] == kind && (row == 0 || (before(map, row, other) & bits) != 0)) {
            return true;
        }
    }
    return false;
}

static bool may_be(const RiftMap *map, unsigned row, unsigned column, u8 kind)
{
    if (row < HARD_FROM && kind != NODE_BATTLE && kind != NODE_EVENT && kind != NODE_SHRINE) {
        return false;
    }
    if (row + 1 == LAST_STEP && kind == NODE_CAMP) {
        return false;
    }
    return kind == NODE_BATTLE || !comes_after(map, row, column, kind);
}

static u8 draw_node(const RiftMap *map, unsigned row, unsigned column, u32 *chance)
{
    enum { TRIES = 16, STRICT = 12, ALL_SHARES = 100 };
    static const struct { u8 kind, share; } shares[] = {
        { NODE_BATTLE, 34 }, { NODE_EVENT, 20 }, { NODE_ELITE, 13 }, { NODE_SHRINE, 12 }, { NODE_SHOP, 8 },
        { NODE_CHEST, 7 }, { NODE_CAMP, 6 }
    };

    for (unsigned tries = 0; tries < TRIES; tries++) {
        unsigned drawn = arena_chance(chance, ALL_SHARES), n = 0;

        while (drawn >= shares[n].share) {
            drawn -= shares[n++].share;
        }
        if (may_be(map, row, column, shares[n].kind)
            && (tries >= STRICT || !beside_its_like(map, row, column, shares[n].kind))) {
            return shares[n].kind;
        }
    }
    return NODE_BATTLE;
}

/* An age without a kind has it in the place of a battle, or of something that happens, behind the first steps. */
static void make_sure_of(RiftMap *map, u8 kind, u32 *chance)
{
    enum { ANY = 2 };
    unsigned found = 0;

    for (unsigned at = 0; at < LAST_STEP * RIFT_COLUMNS; at++) {
        if (map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS] == kind) {
            return;
        }
    }
    for (unsigned take = 0; take < ANY; take++) {
        for (unsigned at = HARD_FROM * RIFT_COLUMNS; at < LAST_STEP * RIFT_COLUMNS; at++) {
            u8 *node = &map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS];
            bool fits = (*node == NODE_BATTLE || *node == NODE_EVENT) && may_be(map, at / RIFT_COLUMNS, at % RIFT_COLUMNS, kind);

            if (fits && take == 0) {
                found++;
            } else if (fits && found-- == 1) {
                *node = kind;
                return;
            }
        }
        found = found != 0 ? 1 + arena_chance(chance, found) : 0;
    }
}

/* Before the boss there is a camp and something else by turns: whoever has two ways can rest. */
static void fill_last_step(RiftMap *map, const Step *step, u32 *chance)
{
    static const u8 others[] = { NODE_SHOP, NODE_SHRINE, NODE_ELITE };
    unsigned turn = step->count % 2 != 0 ? 0 : arena_chance(chance, 2), other = arena_chance(chance, COUNT(others));

    for (unsigned n = 0; n < step->count; n++) {
        map->kinds[LAST_STEP][step->lanes[n]] = (n + turn) % 2 == 0 ? NODE_CAMP : others[other++ % COUNT(others)];
    }
}

static void draw_map(RiftMap *map, u32 chance)
{
    Step steps[BOSS_ROW];

    memset(map, 0, sizeof *map);
    for (unsigned row = 0; row < BOSS_ROW; row++) {
        steps[row] = draw_step(row == 0 || row == LAST_STEP ? FEWEST + arena_chance(&chance, 2)
                                                            : FEWEST + 1 + arena_chance(&chance, MOST - FEWEST), &chance);
    }
    for (unsigned row = 0; row < LAST_STEP; row++) {
        join(map, row, &steps[row], &steps[row + 1], &chance);
        add_choices(map, row, &steps[row], &steps[row + 1]);
    }
    for (unsigned n = 0; n < steps[LAST_STEP].count; n++) {
        lead(map, LAST_STEP, steps[LAST_STEP].lanes[n], BOSS_COLUMN);
    }
    for (unsigned row = 0; row < LAST_STEP; row++) {
        for (unsigned n = 0; n < steps[row].count; n++) {
            map->kinds[row][steps[row].lanes[n]] = draw_node(map, row, steps[row].lanes[n], &chance);
        }
    }
    fill_last_step(map, &steps[LAST_STEP], &chance);
    make_sure_of(map, NODE_SHOP, &chance);
    make_sure_of(map, NODE_CHEST, &chance);
    make_sure_of(map, NODE_SHRINE, &chance);
    make_sure_of(map, NODE_ELITE, &chance);
    make_sure_of(map, NODE_CAMP, &chance);
    map->kinds[BOSS_ROW][BOSS_COLUMN] = NODE_BOSS;
}

/* Whether each choice on the way is one between different kinds. */
static bool all_choices_differ(const RiftMap *map)
{
    for (unsigned at = 0; at < LAST_STEP * RIFT_COLUMNS; at++) {
        unsigned kinds = 0;

        for (unsigned to = 0; to < RIFT_COLUMNS; to++) {
            if (rift_can_reach(map, at / RIFT_COLUMNS, at % RIFT_COLUMNS, to)) {
                kinds |= 1u << map->kinds[at / RIFT_COLUMNS + 1][to];
            }
        }
        if (kinds != 0 && (kinds & (kinds - 1)) == 0) {
            return false;
        }
    }
    return true;
}

void rift_make_map(RiftMap *map, u32 seed)
{
    enum { TRIES = 60 };
    u32 chance = seed;

    for (unsigned tries = 0; tries < TRIES; tries++) {
        (void)arena_chance(&chance, TRIES);
        draw_map(map, chance);
        if (all_choices_differ(map)) {
            return;
        }
    }
}
