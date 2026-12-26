/*
 * How the enemies move about the field while nobody acts: standing, coming closer, circling somebody,
 * pacing around a spot. An angle is a byte: 0 right, $40 down, $80 left, $C0 up.
 */
#include "ct.h"

enum {
    ENEMIES = 8,
    FIRST_ENEMY = 3,            /* the enemies' places begin after the party's three */
    SPOT = 11,                  /* the place after the last fighter's: a spot on the field to walk to */
    STEP = 8,                   /* how far an enemy goes at a time */
    MOVE_CLOSER_LAST = 3,
    MOVE_ALONG_Y = 0x08,
    MOVE_PACE_SMALL = 0x0A,
    MOVE_PACE_FLYING = 0x0C,
    MOVE_ORBIT_STANDING = 0x0D,
    MOVE_ORBIT_WIDE = 0x0E,
    MOVE_ORBIT_FLYING = 0x0F,
    MOVE_BEHIND_FAR = 0x10,
    MOVE_UP = 0x11, MOVE_DOWN, MOVE_RIGHT, MOVE_LEFT, MOVE_DOWN_RIGHT, MOVE_DOWN_LEFT, MOVE_UP_LEFT
};

static bool minus(u8 v)
{
    return (v & 0x80) != 0;
}

/* The fighter an enemy has its eye on. */
static u16 watched(u16 high, u16 enemy)
{
    return W(HI(high), rd8(enemy_walk_targets + enemy));
}

/* The next step begins where the enemy stands. */
static void start_here(u16 enemy)
{
    wr8(enemy_walk_start_x + enemy, rd8(fighter_x + 3 + enemy));
    wr8(enemy_walk_start_y + enemy, rd8(fighter_y + 3 + enemy));
}

/* Sets how far a step goes down and across at the angle in use, and hands back A. */
static u16 measure_step(u16 high)
{
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle))).a;
    wr8(gfx_work_10, LO(high));
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle) + 0x40)).a;
    wr8(gfx_work_11, LO(high));
    return high;
}

/* Turns the enemy along the angle in use and measures its step. */
static u16 turn_along(u16 high)
{
    u16 enemy = rd16(wandering_enemy);
    u8 facing;

    wr8(enemy_heading + enemy, rd8(way_angle));
    high = measure_step(high);
    facing = rd8(facing_of_angle + W(HI(high), rd8(way_angle)));
    wr8(fighter_facing + 3 + rd16(wandering_enemy), facing);
    return high;
}

/* Works out the ground the enemy would cover one step on. */
static u16 look_ahead(u16 high, u16 enemy)
{
    u8 at = rd8(fighter_y + 3 + enemy);

    wr8(box_middle_y + 3 + enemy, at + rd8(gfx_work_10));
    at = rd8(fighter_x + 3 + enemy);
    wr8(box_middle_x + 3 + enemy, at + rd8(gfx_work_11));
    wr16(gfx_work_1, (u16)(enemy + FIRST_ENEMY));
    high = BattleGfxFindBox(high, (u16)(enemy + FIRST_ENEMY)).a;
    wr8(ground_free_mark, 0);
    return high;
}

/* Is there a wall, or another fighter, one step on? The movement `through` minds only walls. */
static bool way_closed(u16 *high, u8 through)
{
    struct r_a16_n wall = BattleGfxTouchesObstacle(*high);
    struct r_a16_x16_n fighter;

    *high = wall.a;
    if (wall.n) {
        return true;
    }
    if (rd8(enemy_move_kind) == through) {
        return false;
    }
    fighter = BattleGfxTouchesFighter();
    *high = fighter.a;
    return fighter.n;
}

/* The enemy stops, and remembers where the one it watches stood. */
static void stand_and_watch(u16 high, u16 enemy)
{
    u16 other;

    inc8(enemy_stands_watching + enemy);
    wr8(enemy_kept_moves + enemy, rd8(enemy_wanted_moves + enemy));
    other = watched(high, enemy);
    wr8(watched_place_x + enemy, rd8(fighter_x + other));
    wr8(watched_place_y + enemy, rd8(fighter_y + other));
    wr8(enemy_walks + enemy, 0);
}

/* The way is closed: next time the enemy tries the next of the four straight ways. */
static void try_next_way(u16 enemy)
{
    u8 angle = rd8(way_angle);

    wr8(way_angle, (u8)(angle + 0x40) & 0xC0);
    wr8(enemy_heading + enemy, rd8(way_angle));
    inc8(enemy_turned_aside + enemy);
    wr8(enemy_walks + enemy, 0);
}

static void finish(u16 enemy)
{
    wr16(gfx_work_1, (u16)(enemy + FIRST_ENEMY));
}

/*
 * @routine C1:3714 BattleGfxEnemiesWander
 * WHAT IT DOES: Lets the enemies move of their own accord while nobody acts.
 * HOW: For each of the eight enemies that has a way of moving, a countdown; when it runs out it is set
 * again and the enemy takes its next step. Nothing moves while the menus hold time still.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEnemiesWander(void)
{
    u16 high = 0;

    if (rd8(battle_waits) != 0) {
        return;
    }
    wr16(wandering_enemy, 0);
    do {
        u16 enemy = rd16(wandering_enemy);

        if (rd8(enemy_walk_kinds + enemy) != 0 && dec8(enemy_walk_countdowns + enemy) == 0) {
            wr8(enemy_walk_countdowns + enemy, rd8(enemy_walk_pauses + enemy));
            high = BattleGfxEnemyStep(high);
        }
        inc8(wandering_enemy);
    } while (rd8(wandering_enemy) != ENEMIES);
}

/*
 * @routine C1:373B BattleGfxEnemyStep
 * WHAT IT DOES: One enemy's next step, by the way it moves.
 * HOW: Takes over whom the battle's program wants it to watch, then looks up which of nine routines
 * goes with its way of moving. Ways with the top bit set do nothing.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyStep(u16 a)
{
    u16 enemy = rd16(wandering_enemy);
    u8 value;

    if (rd8(enemies_present + enemy) == 0) {
        return a;
    }
    value = rd8(enemy_wanted_targets + enemy);
    if (value != rd8(enemy_walk_targets + enemy)) {
        wr8(enemy_walk_targets + enemy, value);
    }
    value = rd8(enemy_walk_kinds + enemy);
    if (minus(value)) {
        return a;
    }
    wr8(enemy_move_kind, value);
    value = (u8)(rd8(enemy_move_routines + W(HI(a), value)) << 1);
    return BattleGfxEnemyMove(W(HI(a), value), W(HI(a), value));
}

/*
 * @routine C1:3772 BattleGfxEnemyStand
 * WHAT IT DOES: An enemy that stands still. If it had stopped by the fighter it watches and that one
 * has moved since, it goes back to its old way of moving.
 * HOW: Compares the fighter's place with the one remembered when the enemy stopped.
 * WAITS: no.
 * Entry: A's high byte. Exit: nothing.
 */
void BattleGfxEnemyStand(u16 a)
{
    u16 enemy = rd16(wandering_enemy);
    u16 other;
    u8 at;

    if (rd8(enemy_stands_watching + enemy) == 0) {
        return;
    }
    wr8(pace_middle_kept + enemy, 0);
    other = watched(a, enemy);
    at = rd8(fighter_x + other);
    if (at == rd8(watched_place_x + enemy)) {
        at = rd8(fighter_y + other);
        if (at == rd8(watched_place_y + enemy)) {
            return;
        }
    }
    wr8(enemy_wanted_moves + enemy, rd8(enemy_kept_moves + enemy));
    wr8(enemy_stands_watching + enemy, 0);
}

/* Finds the angle from the enemy to the fighter it watches. */
static u16 aim_at_watched(u16 high, u16 enemy)
{
    u16 other;
    u8 at = rd8(fighter_x + 3 + enemy);

    wr8(way_start_x, at);
    wr8(enemy_walk_start_x + enemy, at);
    at = rd8(fighter_y + 3 + enemy);
    wr8(way_start_y, at);
    wr8(enemy_walk_start_y + enemy, at);
    other = watched(high, enemy);
    wr8(way_end_x, rd8(fighter_x + other));
    wr8(way_end_y, rd8(fighter_y + other));
    return high;
}

/*
 * @routine C1:379A BattleGfxEnemyComeCloser
 * WHAT IT DOES: An enemy that walks up to the fighter it watches and stops within reach.
 * HOW: Turns towards the fighter, or keeps the way it had been turned aside to. Three ways of moving
 * differ in how near is near enough; a fourth that is sent here stops at once. If a wall or another
 * fighter is in front it turns to one of the four straight ways and goes on from there next time. The
 * last of the three goes through what only walkers are stopped by.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyComeCloser(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);
    u16 self, other;
    u8 left;
    bool arrived = false;

    wr8(pace_middle_kept + enemy, 0);
    if (rd8(enemy_turned_aside + enemy) != 0) {
        wr8(way_angle, rd8(enemy_heading + enemy));
    } else {
        high = aim_at_watched(high, enemy);
        high = BattleGfxAngleBetween();
    }
    wr8(byte_factor_2, STEP);
    high = turn_along(high);

    enemy = rd16(wandering_enemy);
    other = watched(high, enemy);
    wr8(box_middle_x + other, rd8(fighter_x + other));
    wr8(box_middle_y + other, rd8(fighter_y + other));
    self = W(HI(high), enemy + FIRST_ENEMY);
    wr8(box_middle_x + self, rd8(fighter_x + self));
    wr8(box_middle_y + self, rd8(fighter_y + self));
    left = rd8(enemy_move_kind);
    if (left == 1) {
        high = BattleGfxIsWithin32(self, other);
    } else if (left == 2) {
        high = BattleGfxIsWithin64(self, other);
    } else if (left == MOVE_CLOSER_LAST) {
        high = BattleGfxIsWithin4(self, other);
    } else {
        arrived = true;
    }
    if (arrived || !minus(rd8(too_far_mark))) {
        enemy = rd16(wandering_enemy);
        stand_and_watch(high, enemy);
        finish(enemy);
        return high;
    }

    high = look_ahead(high, rd16(wandering_enemy));
    if (rd8(enemy_move_kind) == MOVE_CLOSER_LAST) {
        wr8(ground_free_mark, 1);
    }
    if (way_closed(&high, MOVE_CLOSER_LAST)) {
        enemy = rd16(wandering_enemy);
        try_next_way(enemy);
    } else {
        enemy = rd16(wandering_enemy);
        wr8(enemy_turned_aside + enemy, 0);
        wr8(enemy_walks + enemy, 1);
    }
    finish(enemy);
    return high;
}

/*
 * @routine C1:38BF BattleGfxEnemyCharge
 * WHAT IT DOES: An enemy that walks straight at the fighter it watches until something is in the way,
 * and stops there.
 * HOW: Turns towards the fighter each time and takes a step if the ground in front is free. After a
 * step the working place is left three too high, because the look for other fighters has already
 * added the party's three to the number that is counted on from.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyCharge(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);
    struct r_a16_n wall;
    struct r_a16_x16_n fighter;

    wr8(pace_middle_kept + enemy, 0);
    high = aim_at_watched(high, enemy);
    wr8(byte_factor_2, STEP);
    high = BattleGfxAngleBetween();
    high = turn_along(high);
    enemy = rd16(wandering_enemy);
    wr8(enemy_walks + enemy, 1);
    high = look_ahead(high, enemy);
    wall = BattleGfxTouchesObstacle(high);
    high = wall.a;
    if (!wall.n) {
        fighter = BattleGfxTouchesFighter();
        high = fighter.a;
        if (!fighter.n) {
            finish(fighter.x);
            return high;
        }
    }
    enemy = rd16(wandering_enemy);
    stand_and_watch(high, enemy);
    finish(enemy);
    return high;
}

/*
 * @routine C1:3959 BattleGfxEnemyComeAbreast
 * WHAT IT DOES: An enemy that walks only up and down, or only left and right, until it is level with
 * the fighter it watches.
 * HOW: One of the two ways of moving compares heights, the other sides. The enemy stops when both are
 * in the same strip of 32 dots, or when something is in the way.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyComeAbreast(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);
    u16 other;
    u8 angle, at;
    struct r_a16_n wall;
    struct r_a16_x16_n fighter;
    bool stop = true;

    wr8(pace_middle_kept + enemy, 0);
    start_here(enemy);
    other = watched(high, enemy);
    if (rd8(enemy_move_kind) == MOVE_ALONG_Y) {
        at = rd8(fighter_y + other);
        angle = at < rd8(fighter_y + 3 + enemy) ? 0xC0 : 0x40;
    } else {
        at = rd8(fighter_x + other);
        if (at < rd8(fighter_x + 3 + enemy)) {
            angle = 0x80;
        } else {
            angle = 0;
            high = 0;
        }
    }
    wr8(way_angle, angle);
    wr8(byte_factor_2, STEP);
    high = turn_along(high);
    enemy = rd16(wandering_enemy);
    wr8(enemy_walks + enemy, 1);
    high = look_ahead(high, enemy);
    wall = BattleGfxTouchesObstacle(high);
    high = wall.a;
    if (!wall.n) {
        fighter = BattleGfxTouchesFighter();
        high = fighter.a;
        if (!fighter.n) {
            enemy = rd16(wandering_enemy);
            other = watched(high, enemy);
            if (rd8(enemy_move_kind) == MOVE_ALONG_Y) {
                wr8(gfx_work_1, BattleGfxOver32(rd8(fighter_y + other)).a);
                at = BattleGfxOver32(rd8(fighter_y + 3 + enemy)).a;
            } else {
                wr8(gfx_work_1, BattleGfxOver32(rd8(fighter_x + other)).a);
                at = BattleGfxOver32(rd8(fighter_x + 3 + enemy)).a;
            }
            stop = at == rd8(gfx_work_1);
        }
    }
    if (stop) {
        enemy = rd16(wandering_enemy);
        stand_and_watch(high, enemy);
    }
    finish(enemy);
    return high;
}

/* Sets the two places the angle is measured between: from the watched fighter to the enemy. */
static u16 aim_from_watched(u16 high, u16 enemy)
{
    u16 other = watched(high, enemy);
    u8 at;

    wr8(way_start_x, rd8(fighter_x + other));
    wr8(way_start_y, rd8(fighter_y + other));
    at = rd8(fighter_x + 3 + enemy);
    wr8(way_end_x, at);
    wr8(enemy_walk_start_x + enemy, at);
    at = rd8(fighter_y + 3 + enemy);
    wr8(way_end_y, at);
    wr8(enemy_walk_start_y + enemy, at);
    return other;
}

/*
 * Chooses a spot at the given distance from the watched fighter, on the line through both, and turns
 * the angle round where it would lead away from the spot. In the last quarter of the circle the test
 * up and down is the wrong way about, as in the original.
 */
static void choose_spot(void)
{
    u16 enemy, high;
    u8 at, side, quarter;
    bool enough = true;
    bool turn;

    high = BattleGfxAngleBetween();
    at = LO(BattleGfxSineTimes(high).a);
    at = (u8)(at + rd8(way_start_y));
    enemy = rd16(wandering_enemy);
    wr8(gfx_work_2, at);
    wr8(enemy_spot_y + enemy, at);
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle) + 0x40)).a;
    at = (u8)(LO(high) + rd8(way_start_x));
    enemy = rd16(wandering_enemy);
    wr8(gfx_work_1, at);
    wr8(enemy_spot_x + enemy, at);

    enemy = rd16(wandering_enemy);
    at = rd8(fighter_x + 3 + enemy);
    (void)sub8(at, rd8(gfx_work_1), &enough);
    wr8(gfx_work_1 + 1, enough ? 0 : 0xFF);
    at = rd8(fighter_y + 3 + enemy);
    (void)sub8(at, rd8(gfx_work_2), &enough);
    wr8(gfx_work_2 + 1, enough ? 0 : 0xFF);

    quarter = BattleGfxOver64(rd8(way_angle)).a;
    wr8(gfx_work_3, quarter);
    if (!(quarter & 2)) {
        quarter = rd8(gfx_work_3);
        side = rd8(gfx_work_1 + 1);
        turn = quarter == 0 ? side == 0 : minus(side);
        turn = turn || rd8(gfx_work_2 + 1) == 0;
    } else {
        quarter = rd8(gfx_work_3) & 1;
        side = rd8(gfx_work_1 + 1);
        turn = quarter == 0 ? minus(side) : side == 0;
        if (!turn) {
            side = rd8(gfx_work_2 + 1);
            turn = quarter == 0 ? minus(side) : side != 0;
        }
    }
    if (turn) {
        wr8(way_angle, rd8(way_angle) + 0x80);
    }
}

/* Puts the chosen spot and the enemy where the distance is measured. Hands back the enemy's number. */
static u16 set_spot(u16 high, u16 enemy)
{
    wr8(box_middle_y + SPOT, rd8(enemy_spot_y + enemy));
    wr8(box_middle_x + SPOT, rd8(enemy_spot_x + enemy));
    return W(HI(high), enemy + FIRST_ENEMY);
}

/*
 * @routine C1:3A3D BattleGfxEnemyKeepDistance
 * WHAT IT DOES: An enemy that walks to a spot at a set distance from the fighter it watches. One way of
 * moving stops there; the other has the spot twice as far off and never stops for having reached it.
 * HOW: The spot lies on the line between the two. The rest is as in coming closer: a step at a time, and
 * a turn to one of the four straight ways where something is in front.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyKeepDistance(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);

    wr8(pace_middle_kept + enemy, 0);
    if (rd8(enemy_turned_aside + enemy) != 0) {
        wr8(way_angle, rd8(enemy_heading + enemy));
    } else {
        (void)aim_from_watched(high, enemy);
        wr8(byte_factor_2, 0x40);
        if (rd8(enemy_move_kind) == MOVE_BEHIND_FAR) {
            wr8(byte_factor_2, 0x80);
        }
        choose_spot();
        high = 0;
    }
    wr8(byte_factor_2, STEP);
    high = turn_along(high);
    if (rd8(enemy_move_kind) != MOVE_BEHIND_FAR) {
        high = BattleGfxIsWithin4Again(set_spot(high, rd16(wandering_enemy)), SPOT);
        if (!minus(rd8(too_far_mark))) {
            enemy = rd16(wandering_enemy);
            stand_and_watch(high, enemy);
            finish(enemy);
            return high;
        }
    }

    high = look_ahead(high, rd16(wandering_enemy));
    if (way_closed(&high, MOVE_CLOSER_LAST)) {
        enemy = rd16(wandering_enemy);
        try_next_way(enemy);
    } else {
        enemy = rd16(wandering_enemy);
        wr8(enemy_turned_aside + enemy, 0);
        wr8(enemy_walks + enemy, 1);
    }
    finish(enemy);
    return high;
}

/* On the circle: aims at a point of it a little further round. */
static u16 go_round(u16 high)
{
    u16 enemy = rd16(wandering_enemy);
    u16 other;
    u8 before, turn, at;

    wr8(enemy_turned_aside + enemy, 0);
    other = aim_from_watched(high, enemy);
    high = BattleGfxAngleBetween();
    before = LO(high);
    enemy = rd16(wandering_enemy);
    turn = rd8(orbit_turns_back + enemy) == 0 ? 0x10 : 0xF0;
    wr8(way_angle, turn + rd8(way_angle));
    wr8(byte_factor_2, rd8(orbit_radius));
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle))).a;
    wr8(way_end_y, LO(high) + rd8(fighter_y + other));
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle) + 0x40)).a;
    enemy = rd16(wandering_enemy);
    wr8(way_end_x, LO(high) + rd8(fighter_x + other));
    wr8(way_start_x, rd8(fighter_x + 3 + enemy));
    wr8(way_start_y, rd8(fighter_y + 3 + enemy));
    high = BattleGfxAngleBetween();
    at = (u8)(before + 0x80);
    if (at == rd8(way_angle)) {
        inc8(way_angle);
        if (rd8(orbit_radius) == 0x20) {
            inc8(way_angle);
        }
    }
    return high;
}

/*
 * @routine C1:3BC2 BattleGfxEnemyOrbit
 * WHAT IT DOES: An enemy that goes to a circle round the fighter it watches and then walks round him.
 * HOW: Off the circle it makes for the nearest spot of it, a step at a time. On it, it aims each time
 * at a point a sixteenth of a turn further on, and goes the other way round when something is in front.
 * One of the three ways of moving has a circle twice as wide; one does not walk up to the circle but
 * stands until the fighter comes that near; one goes through others and over what stops walkers.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyOrbit(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);

    wr8(pace_middle_kept + enemy, 0);
    if (rd8(enemy_turned_aside + enemy) != 0) {
        wr8(way_angle, rd8(enemy_heading + enemy));
    } else {
        (void)aim_from_watched(high, enemy);
        wr8(orbit_radius, 0x20);
        if (rd8(enemy_move_kind) == MOVE_ORBIT_WIDE) {
            u8 wide = rd8(orbit_radius);

            wr8(orbit_radius, (u8)(wide << 1));
        }
        wr8(byte_factor_2, rd8(orbit_radius));
        choose_spot();
        high = 0;
    }
    wr8(byte_factor_2, STEP);
    high = turn_along(high);
    high = BattleGfxIsWithin16(set_spot(high, rd16(wandering_enemy)), SPOT);

    if (!minus(rd8(too_far_mark))) {
        high = go_round(high);
        wr8(byte_factor_2, STEP);
        high = turn_along(high);
        high = look_ahead(high, rd16(wandering_enemy));
        if (rd8(enemy_move_kind) == MOVE_ORBIT_FLYING) {
            wr8(ground_free_mark, 1);
        }
        if (way_closed(&high, MOVE_ORBIT_FLYING)) {
            enemy = rd16(wandering_enemy);
            wr8(orbit_turns_back + enemy, rd8(orbit_turns_back + enemy) ^ 1);
        } else {
            enemy = rd16(wandering_enemy);
            wr8(enemy_walks + enemy, 1);
        }
        finish(enemy);
        return high;
    }

    enemy = rd16(wandering_enemy);
    if (rd8(enemy_move_kind) == MOVE_ORBIT_STANDING) {
        wr8(enemy_walks + enemy, 0);
        finish(enemy);
        return high;
    }
    high = look_ahead(high, enemy);
    if (rd8(enemy_move_kind) == MOVE_ORBIT_FLYING) {
        wr8(ground_free_mark, 1);
    }
    if (way_closed(&high, MOVE_ORBIT_FLYING)) {
        enemy = rd16(wandering_enemy);
        try_next_way(enemy);
    } else {
        enemy = rd16(wandering_enemy);
        wr8(enemy_turned_aside + enemy, 0);
        wr8(enemy_walks + enemy, 1);
    }
    finish(enemy);
    return high;
}

/*
 * @routine C1:3E33 BattleGfxEnemyPaceRound
 * WHAT IT DOES: An enemy that walks round and round the place where it began, whoever is near.
 * HOW: The first time it keeps a middle point sixteen dots below itself and starts at the top. Then it
 * aims each time at the point of an oval, wider than high, a sixteenth of a turn further on. When
 * something is in front it turns back and skips a good part of the oval. One of the three ways of
 * moving has a small oval; one goes through others and over what stops walkers.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyPaceRound(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);
    u8 value;

    start_here(enemy);
    if (rd8(pace_middle_kept + enemy) == 0) {
        inc8(pace_middle_kept + enemy);
        wr8(pace_middle_y + enemy, rd8(fighter_y + 3 + enemy) + 0x10);
        wr8(pace_middle_x + enemy, rd8(fighter_x + 3 + enemy));
        wr8(pace_angle + enemy, 0xC0);
        wr8(pace_turns_back + enemy, 0);
    }
    value = rd8(pace_turns_back + enemy) == 0 ? 0x10 : 0xF0;
    value = (u8)(value + rd8(pace_angle + enemy));
    wr8(pace_angle + enemy, value);
    wr8(way_angle, value);
    wr8(pace_radius, 0x20);
    if (rd8(enemy_move_kind) == MOVE_PACE_SMALL) {
        value = rd8(pace_radius);
        wr8(pace_radius, value >> 1);
    }
    wr8(byte_factor_2, rd8(pace_radius));
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle))).a;
    enemy = rd16(wandering_enemy);
    wr8(way_end_y, LO(high) + rd8(pace_middle_y + enemy));
    wr8(byte_factor_2, rd8(pace_radius) + 0x20);
    high = BattleGfxSineTimes(W(HI(high), rd8(way_angle) + 0x40)).a;
    enemy = rd16(wandering_enemy);
    wr8(way_end_x, LO(high) + rd8(pace_middle_x + enemy));
    wr8(way_start_x, rd8(fighter_x + 3 + enemy));
    wr8(way_start_y, rd8(fighter_y + 3 + enemy));
    wr8(byte_factor_2, STEP);
    high = BattleGfxAngleBetween();
    high = turn_along(high);
    high = look_ahead(high, rd16(wandering_enemy));
    if (rd8(enemy_move_kind) == MOVE_PACE_FLYING) {
        wr8(ground_free_mark, 1);
    }

    if (way_closed(&high, MOVE_PACE_FLYING)) {
        wr8(gfx_work_2, 0x58);
        if (rd8(enemy_move_kind) == MOVE_PACE_SMALL) {
            wr8(gfx_work_2, 0x30);
        }
        enemy = rd16(wandering_enemy);
        if (rd8(pace_turns_back + enemy) == 0) {
            value = rd8(pace_angle + enemy);
            value = (u8)(value - rd8(gfx_work_2));
        } else {
            value = rd8(pace_angle + enemy);
            value = (u8)(value + rd8(gfx_work_2));
        }
        wr8(pace_angle + enemy, value);
        wr8(pace_turns_back + enemy, rd8(pace_turns_back + enemy) ^ 1);
    } else {
        wr8(enemy_walks + rd16(wandering_enemy), 1);
    }
    finish(rd16(wandering_enemy));
    return high;
}

/*
 * @routine C1:3F5A BattleGfxEnemyGoStraight
 * WHAT IT DOES: An enemy that walks one fixed way, one of eight, and stops when something is in front.
 * HOW: The way of moving gives the angle; for the four slanting ones it also says which way the enemy
 * is to look.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxEnemyGoStraight(u16 a)
{
    u16 high = a;
    u16 enemy = rd16(wandering_enemy);
    u8 angle, facing;
    struct r_a16_n wall;
    bool closed;

    start_here(enemy);
    wr8(gfx_work_1, 0xFF);
    switch (rd8(enemy_move_kind)) {
    case MOVE_UP:
        angle = 0xC0;
        break;
    case MOVE_DOWN:
        angle = 0x40;
        break;
    case MOVE_RIGHT:
        angle = 0;
        high = 0;
        break;
    case MOVE_LEFT:
        angle = 0x80;
        break;
    case MOVE_DOWN_RIGHT:
        wr8(gfx_work_1, 3);
        angle = 0x20;
        break;
    case MOVE_DOWN_LEFT:
        wr8(gfx_work_1, 1);
        angle = 0x60;
        break;
    case MOVE_UP_LEFT:
        wr8(gfx_work_1, 2);
        angle = 0xA0;
        break;
    default:
        wr8(gfx_work_1, 0);
        angle = 0xE0;
        break;
    }
    wr8(enemy_heading + enemy, angle);
    wr8(way_angle, angle);
    facing = rd8(facing_of_angle + W(HI(high), angle));
    enemy = rd16(wandering_enemy);
    wr8(fighter_facing + 3 + enemy, facing);
    facing = rd8(gfx_work_1);
    if (!minus(facing)) {
        wr8(fighter_facing + 3 + enemy, facing);
    }
    wr8(byte_factor_2, STEP);
    high = measure_step(high);
    enemy = rd16(wandering_enemy);
    wr8(enemy_walks + enemy, 1);
    high = look_ahead(high, enemy);
    wall = BattleGfxTouchesObstacle(high);
    high = wall.a;
    closed = wall.n;
    if (!closed) {
        struct r_a16_x16_n fighter = BattleGfxTouchesFighter();

        high = fighter.a;
        closed = fighter.n;
    }
    if (closed) {
        enemy = rd16(wandering_enemy);
        wr8(enemy_walks + enemy, 0);
        inc8(enemy_stands_watching + enemy);
    }
    finish(rd16(wandering_enemy));
    return high;
}

/*
 * @routine C1:4021 BattleGfxEnemyGoToMiddle
 * WHAT IT DOES: An enemy that walks towards the middle of the field, whatever is in the way.
 * HOW: The middle is the fixed point 128 across, 112 down. Nothing is looked at in front.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte.
 */
u16 BattleGfxEnemyGoToMiddle(void)
{
    u16 enemy = rd16(wandering_enemy);
    u16 high;
    u8 at, facing;

    at = rd8(fighter_x + 3 + enemy);
    wr8(enemy_walk_start_x + enemy, at);
    wr8(way_start_x, at);
    at = rd8(fighter_y + 3 + enemy);
    wr8(enemy_walk_start_y + enemy, at);
    wr8(way_start_y, at);
    wr8(way_end_x, 0x80);
    wr8(way_end_y, 0x70);
    high = BattleGfxAngleBetween();
    wr8(enemy_heading + rd16(wandering_enemy), LO(high));
    facing = rd8(facing_of_angle + high);
    enemy = rd16(wandering_enemy);
    wr8(fighter_facing + 3 + enemy, facing);
    wr8(enemy_walks + enemy, 1);
    finish(enemy);
    return high;
}
