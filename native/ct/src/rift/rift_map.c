/* rift_map.c: the paths of an age. Each step has two to four nodes, and each node leads on to those nearest to it in the
   next step. Ways part and meet but never cross, so that they can be followed with the eye all the way to the boss. And
   whichever way is taken, there is something to fight for on it. */
#include <string.h>

#include "rift/rift_parts.h"

enum { LAST_STEP = BOSS_ROW - 1, HARD_FROM = 2, FEWEST = 2, MOST = 4 };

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

unsigned rift_step_count(const RiftMap *map, unsigned row)
{
    unsigned count = 0;

    while (count < RIFT_COLUMNS && (map->ways[row][count] != 0 || map->kinds[row][count] != NODE_NONE)) {
        count++;
    }
    return count;
}

/* How many there are at the next step: one more or fewer than now, or as many. */
static unsigned draw_count(unsigned now, u32 *chance)
{
    unsigned count = now + arena_chance(chance, 3) - 1;

    return count < FEWEST ? FEWEST + 1 : count > MOST ? MOST - 1 : count;
}

static void lead(RiftMap *map, unsigned row, unsigned from, unsigned to)
{
    map->ways[row][from] |= (u8)(1u << to);
}

/* How far above or below each other two nodes stand, in halves of the space between two; each step is in the middle. */
static unsigned apart(unsigned i, unsigned count, unsigned j, unsigned next_count)
{
    int by = 2 * (int)i - (int)count - 2 * (int)j + (int)next_count;

    return (unsigned)(by < 0 ? -by : by);
}

/* From the upper end of both steps to the lower, one on at a time on either side: so everyone is reached and leads on,
   and no two ways cross. */
static void join(RiftMap *map, unsigned row, unsigned here, unsigned next, u32 *chance)
{
    enum { NEAR = 2 };
    unsigned i = 0, j = 0;

    lead(map, row, 0, 0);
    while (i + 1 < here || j + 1 < next) {
        bool may_i = i + 1 < here && (j + 1 == next || apart(i + 1, here, j, next) <= NEAR);
        bool may_j = j + 1 < next && (i + 1 == here || apart(i, here, j + 1, next) <= NEAR);

        if (may_i && (!may_j || arena_chance(chance, 2) == 0)) {
            i++;
        } else {
            j++;
        }
        lead(map, row, i, j);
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
        { NODE_BATTLE, 26 }, { NODE_EVENT, 24 }, { NODE_ELITE, 10 }, { NODE_SHRINE, 14 }, { NODE_SHOP, 10 },
        { NODE_CHEST, 10 }, { NODE_CAMP, 6 }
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
static void fill_last_step(RiftMap *map, unsigned count, u32 *chance)
{
    static const u8 others[] = { NODE_SHOP, NODE_SHRINE, NODE_ELITE };
    unsigned turn = count % 2 != 0 ? 0 : arena_chance(chance, 2), other = arena_chance(chance, COUNT(others));

    for (unsigned n = 0; n < count; n++) {
        map->kinds[LAST_STEP][n] = (n + turn) % 2 == 0 ? NODE_CAMP : others[other++ % COUNT(others)];
    }
}

/* ---- battles on every way ---- */

static bool is_fight(u8 kind)
{
    return kind == NODE_BATTLE || kind == NODE_ELITE;
}

static void make_fight(RiftMap *map, unsigned row, unsigned column, u32 *chance)
{
    enum { ONE_IN = 6 };
    bool elite = row >= HARD_FROM && !comes_after(map, row, column, NODE_ELITE) && arena_chance(chance, ONE_IN) == 0;

    map->kinds[row][column] = elite ? NODE_ELITE : NODE_BATTLE;
}

/* Never more than three steps without one, and two at most before the last step, which has a camp. */
static void break_quiet(RiftMap *map, u32 *chance)
{
    enum { MOST_QUIET = 3 };
    u8 quiet[BOSS_ROW][RIFT_COLUMNS] = { { 0 } };

    for (unsigned row = 0; row < LAST_STEP; row++) {
        for (unsigned column = 0; column < RIFT_COLUMNS && map->kinds[row][column] != NODE_NONE; column++) {
            unsigned bits = before(map, row, column), longest = 0;

            for (unsigned from = 0; row > 0 && from < RIFT_COLUMNS; from++) {
                longest = (bits & (1u << from)) && quiet[row - 1][from] > longest ? quiet[row - 1][from] : longest;
            }
            if (longest + 1 > (row + 1 == LAST_STEP ? MOST_QUIET - 1u : MOST_QUIET)) {
                make_fight(map, row, column, chance);
            }
            quiet[row][column] = is_fight(map->kinds[row][column]) ? 0 : (u8)(longest + 1);
        }
    }
}

/* The way with the fewest gets one more, until it has enough. */
static void fill_ways(RiftMap *map, u32 *chance)
{
    enum { LEAST = 2 };

    for (;;) {
        u8 fewest[BOSS_ROW][RIFT_COLUMNS] = { { 0 } }, from_where[BOSS_ROW][RIFT_COLUMNS] = { { 0 } };
        unsigned worst = 0, rows[LAST_STEP], columns[LAST_STEP], calm = 0, chosen;

        for (unsigned row = 0; row < BOSS_ROW; row++) {
            for (unsigned column = 0; column < RIFT_COLUMNS && map->kinds[row][column] != NODE_NONE; column++) {
                unsigned bits = before(map, row, column), least = row == 0 ? 0 : BOSS_ROW;

                for (unsigned from = 0; row > 0 && from < RIFT_COLUMNS; from++) {
                    if ((bits & (1u << from)) && fewest[row - 1][from] < least) {
                        least = fewest[row - 1][from];
                        from_where[row][column] = (u8)from;
                    }
                }
                fewest[row][column] = (u8)(least + is_fight(map->kinds[row][column]));
                if (row == LAST_STEP && fewest[row][column] < fewest[row][worst]) {
                    worst = column;
                }
            }
        }
        if (fewest[LAST_STEP][worst] >= LEAST) {
            return;
        }
        for (unsigned row = LAST_STEP, column = worst; row-- > 0;) {
            column = from_where[row + 1][column];
            if (!is_fight(map->kinds[row][column])) {
                rows[calm] = row;
                columns[calm++] = column;
            }
        }
        chosen = arena_chance(chance, calm);
        make_fight(map, rows[chosen], columns[chosen], chance);
    }
}

/* Battles have taken the place of others: whether there is still one of each. */
static bool has_all_kinds(const RiftMap *map)
{
    unsigned kinds = 0;

    for (unsigned at = 0; at < LAST_STEP * RIFT_COLUMNS; at++) {
        kinds |= 1u << map->kinds[at / RIFT_COLUMNS][at % RIFT_COLUMNS];
    }
    for (unsigned kind = NODE_BATTLE; kind < NODE_KINDS; kind++) {
        if (kind != NODE_BOSS && kind != NODE_CAMP && (kinds & (1u << kind)) == 0) {
            return false;
        }
    }
    return true;
}

static void draw_map(RiftMap *map, u32 chance)
{
    unsigned counts[BOSS_ROW];

    memset(map, 0, sizeof *map);
    counts[0] = FEWEST + arena_chance(&chance, 2);
    for (unsigned row = 1; row < BOSS_ROW; row++) {
        counts[row] = draw_count(counts[row - 1], &chance);
        join(map, row - 1, counts[row - 1], counts[row], &chance);
    }
    for (unsigned n = 0; n < counts[LAST_STEP]; n++) {
        lead(map, LAST_STEP, n, BOSS_COLUMN);
    }
    for (unsigned row = 0; row < LAST_STEP; row++) {
        for (unsigned n = 0; n < counts[row]; n++) {
            map->kinds[row][n] = draw_node(map, row, n, &chance);
        }
    }
    fill_last_step(map, counts[LAST_STEP], &chance);
    make_sure_of(map, NODE_SHOP, &chance);
    make_sure_of(map, NODE_CHEST, &chance);
    make_sure_of(map, NODE_SHRINE, &chance);
    make_sure_of(map, NODE_ELITE, &chance);
    make_sure_of(map, NODE_CAMP, &chance);
    break_quiet(map, &chance);
    fill_ways(map, &chance);
    map->kinds[BOSS_ROW][BOSS_COLUMN] = NODE_BOSS;
}

/* Whether there is enough to choose: never two nodes one after the other with one way on only, and each choice one between
   different kinds. */
static bool choices_are_good(const RiftMap *map)
{
    for (unsigned row = 0; row < LAST_STEP; row++) {
        for (unsigned from = 0; from < RIFT_COLUMNS; from++) {
            unsigned kinds = 0, ways = ways_from(map, row, from);

            for (unsigned to = 0; to < RIFT_COLUMNS; to++) {
                if (rift_can_reach(map, row, from, to)) {
                    kinds |= 1u << map->kinds[row + 1][to];
                    if (ways == 1 && row + 1 < LAST_STEP && ways_from(map, row + 1, to) == 1) {
                        return false;
                    }
                }
            }
            if (ways > 1 && (kinds & (kinds - 1)) == 0) {
                return false;
            }
        }
    }
    return true;
}

/* A run that was saved before maps were made as they are now has a path that may not be there. It ends at the node nearest to
   where the party stood, on a way that leads to it. */
void rift_fit_path(const RiftMap *map, u8 *path, unsigned rows_done)
{
    unsigned row = rows_done, count;

    for (unsigned at = 0; at < rows_done; at++) {
        if (path[at] >= RIFT_COLUMNS || map->kinds[at][path[at]] == NODE_NONE
            || (at > 0 && !rift_can_reach(map, at - 1, path[at - 1], path[at]))) {
            row = at;
            break;
        }
    }
    if (row == rows_done) {
        return;
    }
    count = rift_step_count(map, rows_done - 1);
    path[rows_done - 1] = path[rows_done - 1] < count ? path[rows_done - 1] : (u8)(count - 1);
    for (unsigned at = rows_done - 1; at > 0; at--) {
        unsigned from = 0;

        while (from + 1 < RIFT_COLUMNS && !rift_can_reach(map, at - 1, from, path[at])) {
            from++;
        }
        path[at - 1] = (u8)from;
    }
}

void rift_make_map(RiftMap *map, u32 seed)
{
    enum { TRIES = 4000 };
    u32 chance = seed;

    for (unsigned tries = 0; tries < TRIES; tries++) {
        (void)arena_chance(&chance, TRIES);
        draw_map(map, chance);
        if (has_all_kinds(map) && choices_are_good(map)) {
            return;
        }
    }
}
