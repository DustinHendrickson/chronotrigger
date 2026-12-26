/*
 * Who moves along a path this frame, and by which kind of path; and the enemies' own walking between actions.
 *
 * Paths come in pairs of tables with nineteen places: the eleven figures first, then the eight effect
 * sprites.
 */
#include "ct.h"

enum { FIGURES = 11, EFFECTS = 8, ENEMIES = 8 };

/* Works out where a mover's words and pairs of words lie. */
static void find_records(void)
{
    u16 number = rd16(mover_now);

    wr16(mover_word_offset, (u16)(number << 1));
    wr16(mover_long_offset, (u16)(number << 2));
}

/*
 * @routine CF:EFAF BattleGfxStepPaths
 * WHAT IT DOES: Moves every figure and every effect sprite that is on a path. Between actions it lets the
 * enemies walk instead, unless they are held.
 * HOW: Each mover has a countdown, for slow paths, and a kind of path that picks the routine. Figures first,
 * then effects, each from the last to the first.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0 once anything moved, else as it came.
 */
u16 BattleGfxStepPaths(u16 a)
{
    u16 mover;
    u16 kind;

    if (rd8(action_playing) == 0) {
        if (rd8(enemy_walks_held) != 0) {
            return a;
        }
        return BattleGfxWalkEnemies(a);
    }

    wr16(mover_now, FIGURES - 1);
    do {
        mover = rd16(mover_now);
        if (rd8(fighter_moving + mover) != 0 && dec8(fighter_step_countdown + mover) == 0) {
            wr8(fighter_step_countdown + mover, rd8(fighter_step_delay + mover));
            find_records();
            kind = (u8)(rd8(fighter_motion + mover) << 1);
            a = BattleGfxFigurePath(kind, kind);
        }
    } while (!(dec8(mover_now) & 0x80));

    wr16(mover_now, EFFECTS - 1);
    do {
        mover = rd16(mover_now);
        if (rd8(sprite_moving + mover) != 0 && dec8(sprite_step_countdown + mover) == 0) {
            wr8(sprite_step_countdown + mover, rd8(sprite_step_delay + mover));
            find_records();
            kind = (u8)(rd8(sprite_motion + mover) << 1);
            a = BattleGfxEffectPath(kind, kind);
        }
    } while (!(dec8(mover_now) & 0x80));
    return a;
}

/*
 * @routine CF:F978 BattleGfxWalkEnemies
 * WHAT IT DOES: Lets the enemies that are walking between actions take their next step.
 * HOW: A walk is eight points long, along an angle from where it began. Each enemy's countdown says how often
 * it steps and another number how far. After the eighth point the walk is over.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0 once anything moved, else as it came.
 */
u16 BattleGfxWalkEnemies(u16 a)
{
    enum { WALK_LENGTH = 8, QUARTER_TURN = 0x40 };
    u16 enemy;
    u8 way;

    wr16(mover_now, ENEMIES - 1);
    do {
        enemy = rd16(mover_now);
        if (rd8(enemy_walks + enemy) != 0 && dec8(enemy_step_countdowns + enemy) == 0) {
            wr8(enemy_step_countdowns + enemy, rd8(enemy_usual_delay + enemy));
            way = rd8(enemy_step_distance + enemy);
            way = (u8)(way + rd8(enemy_usual_speed + enemy));
            wr8(enemy_step_distance + enemy, way);
            wr8(gfx_scratch_00, way);
            if (way == WALK_LENGTH) {
                wr8(enemy_walks + enemy, 0);
                wr8(enemy_step_distance + enemy, 0);
            }
            a = BattleGfxPathSine((u16)((a & 0xFF00) | rd8(enemy_heading + enemy))).a;
            wr8(mover_word_offset, LO(a));
            enemy = rd16(mover_now);
            way = (u8)(rd8(enemy_heading + enemy) + QUARTER_TURN);
            a = BattleGfxPathSine((u16)((a & 0xFF00) | way)).a;
            wr8(mover_word_offset + 1, LO(a));
            enemy = rd16(mover_now);
            way = rd8(enemy_walk_start_y + enemy);
            wr8(fighter_y + 3 + enemy, (u8)(way + rd8(mover_word_offset)));
            way = rd8(enemy_walk_start_x + enemy);
            wr8(fighter_x + 3 + enemy, (u8)(way + rd8(mover_word_offset + 1)));
        }
    } while (!(dec8(mover_now) & 0x80));
    return a;
}
