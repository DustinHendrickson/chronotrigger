/* rift_map.c: the paths of an age: four that begin at the foot, part and meet, and end at the boss. */
#include <string.h>

#include "rift/rift_parts.h"

enum { CHEST_ROW = 4, CAMP_ROW = BOSS_ROW - 1, HARD_FROM = 2, WALKERS = 4 };

bool rift_can_reach(const RiftMap *map, unsigned row, unsigned from, unsigned to)
{
    if (row + 1 == BOSS_ROW) {
        return map->kinds[row][from] != NODE_NONE && to == BOSS_COLUMN;
    }
    return (to + 1 == from && (map->ways[row][from] & WAY_LEFT)) || (to == from && (map->ways[row][from] & WAY_UP))
        || (to == from + 1 && (map->ways[row][from] & WAY_RIGHT));
}

/* One step up. Two paths do not cross: the one who would goes straight on. */
static unsigned step_up(RiftMap *map, unsigned row, unsigned column, u32 *chance)
{
    unsigned way = arena_chance(chance, 3);

    if (way == 0 && column > 0 && !(map->ways[row][column - 1] & WAY_RIGHT)) {
        map->ways[row][column] |= WAY_LEFT;
        return column - 1;
    }
    if (way == 2 && column + 1 < RIFT_COLUMNS && !(map->ways[row][column + 1] & WAY_LEFT)) {
        map->ways[row][column] |= WAY_RIGHT;
        return column + 1;
    }
    map->ways[row][column] |= WAY_UP;
    return column;
}

static void walk(RiftMap *map, unsigned column, u32 *chance)
{
    for (unsigned row = 0; row < BOSS_ROW; row++) {
        map->kinds[row][column] = NODE_BATTLE;
        if (row < CAMP_ROW) {
            column = step_up(map, row, column, chance);
        }
    }
}

static bool comes_after(const RiftMap *map, unsigned row, unsigned column, u8 kind)
{
    for (unsigned from = 0; row > 0 && from < RIFT_COLUMNS; from++) {
        if (map->kinds[row - 1][from] == kind && rift_can_reach(map, row - 1, from, column)) {
            return true;
        }
    }
    return false;
}

/* What a node is, by chance; not the same good thing twice in a row, and nothing hard at the very start. */
static u8 draw_node(const RiftMap *map, unsigned row, unsigned column, u32 *chance)
{
    static const struct { u8 kind, share; } shares[] = {
        { NODE_BATTLE, 36 }, { NODE_EVENT, 22 }, { NODE_SHRINE, 14 }, { NODE_SHOP, 11 }, { NODE_ELITE, 11 }, { NODE_CAMP, 6 }
    };

    for (unsigned tries = 0; tries < 8; tries++) {
        unsigned drawn = arena_chance(chance, 100), n = 0;
        u8 kind;

        while (drawn >= shares[n].share) {
            drawn -= shares[n++].share;
        }
        kind = shares[n].kind;
        if (kind == NODE_BATTLE
            || (!comes_after(map, row, column, kind)
                && !(row < HARD_FROM && (kind == NODE_ELITE || kind == NODE_CAMP || kind == NODE_SHOP))
                && !(row + 1 == CAMP_ROW && kind == NODE_CAMP))) {
            return kind;
        }
    }
    return NODE_BATTLE;
}

/* An age without a kind has it in the place of one of the battles, if there is one behind the first rows. */
static void make_sure_of(RiftMap *map, u8 kind, u32 *chance)
{
    unsigned found = 0, chosen;

    for (unsigned at = 0; at < CAMP_ROW * RIFT_COLUMNS; at++) {
        if (map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS] == kind) {
            return;
        }
        found += at >= HARD_FROM * RIFT_COLUMNS && map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS] == NODE_BATTLE;
    }
    if (found == 0) {
        return;
    }
    chosen = arena_chance(chance, found);
    for (unsigned at = HARD_FROM * RIFT_COLUMNS; at < CAMP_ROW * RIFT_COLUMNS; at++) {
        if (map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS] == NODE_BATTLE && chosen-- == 0) {
            map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS] = kind;
            return;
        }
    }
}

void rift_make_map(RiftMap *map, u32 seed)
{
    u32 chance = seed;
    unsigned first = arena_chance(&chance, RIFT_COLUMNS);

    memset(map, 0, sizeof *map);
    for (unsigned walker = 0; walker < WALKERS; walker++) {
        walk(map, (first + walker * 2) % RIFT_COLUMNS, &chance);
    }
    for (unsigned row = 1; row < BOSS_ROW; row++) {
        for (unsigned column = 0; column < RIFT_COLUMNS; column++) {
            if (map->kinds[row][column] != NODE_NONE) {
                map->kinds[row][column] = row == CHEST_ROW ? NODE_CHEST : row == CAMP_ROW ? NODE_CAMP
                                                                                       : draw_node(map, row, column, &chance);
            }
        }
    }
    make_sure_of(map, NODE_SHOP, &chance);
    make_sure_of(map, NODE_SHRINE, &chance);
    make_sure_of(map, NODE_ELITE, &chance);
    map->kinds[BOSS_ROW][BOSS_COLUMN] = NODE_BOSS;
}
