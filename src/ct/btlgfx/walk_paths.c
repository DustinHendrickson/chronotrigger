/*
 * Walking round what is in the way: the search for a path over the field's squares, and the commands
 * of an action's script that send a fighter along it. The field is sixteen by sixteen squares; a
 * square is a byte, its row in the high half.
 */
#include "ct.h"

enum {
    FREE = 0x00,
    GOAL = 0xFF,
    ON_PATH = 0xE0,             /* set in every square of the path, with its number of steps below */
    MOST_STEPS = 0x1F,
    UP = 0xF0, DOWN = 0x10, LEFT = 0xFF, RIGHT = 0x01,
    ALL_TARGETS = 4,            /* the part of a script that moves everybody who is hit */
    FIRST_SPRITE = 8            /* the parts from here on move sprites, not fighters */
};

/*
 * @routine C1:49FF BattleGfxAimAttacker
 * WHAT IT DOES: Turns the attacker to the target and finds out whether he can walk up to it, which
 * decides how the attack is shown.
 * HOW: He is near enough if the target is within 40 dots. The characters who strike with what they
 * hold look for a path in any case; the two who shoot do so only when near. If there is no path, or
 * the target is far, the attack is shown from where he stands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxAimAttacker(u16 a)
{
    u16 high, who, target;
    u8 value;

    wr8(attack_reach, 1);
    value = rd8(number_records + 245);
    wr8(search_fighter, value);
    who = W(HI(a), value);
    value = rd8(first_two_targets);
    wr8(search_other, value);
    target = W(HI(a), value);
    wr8(way_start_x, rd8(fighter_x + who));
    wr8(way_start_y, rd8(fighter_y + who));
    wr8(way_end_x, rd8(fighter_x + target));
    wr8(way_end_y, rd8(fighter_y + target));
    high = BattleGfxIsWithin40(who, target);
    if (rd8(too_far_mark) & 0x80) {
        wr8(attack_reach, 0);
    }
    who = W(HI(high), rd8(number_records + 245));
    high = BattleGfxAngleBetween();
    wr8(fighter_facing + who, rd8(facing_of_angle + high));
    value = rd8(party_members + who);
    if (rd8(character_strikes_near + W(HI(high), value)) != 0 || rd8(attack_reach) != 0) {
        wr8(gfx_work_1, rd8(way_start_x));
        wr8(gfx_work_1 + 1, rd8(way_start_y));
        wr8(gfx_work_2, rd8(way_end_x));
        wr8(gfx_work_2 + 1, rd8(way_end_y));
        high = BattleGfxFindPath();
        wr8(attack_reach, rd8(gfx_work_8) & 0x80 ? 0 : 1);
    }
    return high;
}

/* Looks at one square next to the path's end: a free one gets the step's number and is gone on from. */
static void look_at(u8 square)
{
    u8 there = rd8(taken_squares + square);

    if (there == FREE) {
        wr8(taken_squares + square, rd8(gfx_work_9));
        wr8(path_squares_next + rd8(gfx_work_3), square);
        inc8(gfx_work_3);
    } else if (there == GOAL) {
        inc8(gfx_work_8);
    }
}

/* The square of a place on the field. */
static u8 square_of(u32 across, u32 down)
{
    u8 column;

    wr8(gfx_work_8, rd8(down) & 0xF0);
    column = BattleGfxOver16(rd8(across)).a;
    return column | rd8(gfx_work_8);
}

/*
 * @routine C1:4A71 BattleGfxFindPath
 * WHAT IT DOES: Finds the shortest way over free squares from one place on the field to another.
 * HOW: Spreads out from the start: every free square next to those reached gets the number of steps
 * to it, until the goal is touched or thirty steps are not enough. Then it goes back from the goal,
 * each time to a square whose number is one less, and marks these as the path. If start and goal are
 * the same square the one above is the goal. Two lists of squares take turns, ended with 0, so the
 * corner square never leads on.
 * WAITS: no.
 * Entry: the two places in the working bytes. Exit: A's high byte zero; a working byte is $80 if there
 * is no way.
 */
u16 BattleGfxFindPath(void)
{
    u8 square, at;

    wr16(gfx_work_9, 1);
    square = square_of(gfx_work_1, gfx_work_1 + 1);
    wr8(taken_squares + square, 0x20);
    wr8(path_squares_reached, square);
    wr8(path_squares_reached + 1, 0);
    wr8(gfx_work_11, square);
    wr8(path_start_square, square);
    square = square_of(gfx_work_2, gfx_work_2 + 1);
    if (square == rd8(path_start_square)) {
        square = (u8)(square - 0x10);
    }
    wr8(taken_squares + square, GOAL);
    wr8(gfx_work_7, square);
    wr8(path_goal_square, square);
    wr8(gfx_work_8, 0);

    for (;;) {
        wr8(gfx_work_3, 0);
        wr8(gfx_work_1, 0);
        while ((square = rd8(path_squares_reached + rd8(gfx_work_1))) != 0) {
            wr8(gfx_work_2, square);
            look_at((u8)(square + UP));
            look_at((u8)(rd8(gfx_work_2) + DOWN));
            look_at((u8)(rd8(gfx_work_2) + LEFT));
            look_at((u8)(rd8(gfx_work_2) + RIGHT));
            inc8(gfx_work_1);
        }
        if (rd8(gfx_work_8) != 0) {
            break;
        }
        wr8(path_squares_next + rd8(gfx_work_3), 0);
        at = 0;
        while ((square = rd8(path_squares_next + at)) != 0) {
            wr8(path_squares_reached + at, square);
            at++;
        }
        wr8(path_squares_reached + at, 0);
        inc8(gfx_work_9);
        if (rd8(gfx_work_9) == MOST_STEPS) {
            wr8(gfx_work_8, 0x80);
            return 0;
        }
    }

    wr8(taken_squares + rd8(gfx_work_11), 0);
    dec8(gfx_work_9);
    do {
        static const u8 ways[4] = { UP, DOWN, LEFT, RIGHT };
        u8 there = 0;

        for (int i = 0; i < 4; i++) {
            square = (u8)(rd8(gfx_work_7) + ways[i]);
            there = rd8(taken_squares + square);
            if (i < 3 && there == rd8(gfx_work_9)) {
                break;
            }
        }
        wr8(taken_squares + square, there | ON_PATH);
        wr8(gfx_work_7, square);
    } while (!(dec8(gfx_work_9) & 0x80));
    return 0;
}

/*
 * @routine C1:5409 BattleGfxScriptWalkRoundTo
 * WHAT IT DOES: The script's command that sends a fighter to a given place, round what is in the way.
 * HOW: The place is the command's two operands. Runs on into the common part; the command is three
 * bytes long.
 * WAITS: no.
 * Entry: A's high byte, the offset of the command's first byte. Exit: A's high byte.
 */
u16 BattleGfxScriptWalkRoundTo(u16 a, u16 y)
{
    y++;
    wr8(script_point_x, rd8(rd24(anim_script_pointer) + y));
    y++;
    wr8(script_point_y, rd8(rd24(anim_script_pointer) + y));
    wr8(gfx_work_11, 3);
    return BattleGfxScriptWalkRound(a);
}

/*
 * @routine C1:541B BattleGfxScriptWalkRoundToMark
 * WHAT IT DOES: The same, to the place the script has set aside.
 * HOW: Takes the place kept for the script; the command is one byte long.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptWalkRoundToMark(u16 a)
{
    wr8(script_point_x, rd8(script_memory_x));
    wr8(script_point_y, rd8(script_memory_y));
    wr8(gfx_work_11, 1);
    return BattleGfxScriptWalkRound(a);
}

/*
 * @routine C1:542D BattleGfxScriptWalkRoundToPoint
 * WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
 * HOW: The operand picks one of the ways to find a place. The command is two bytes long.
 * WAITS: no.
 * Entry: A's high byte, the offset of the command's first byte. Exit: A's high byte.
 */
u16 BattleGfxScriptWalkRoundToPoint(u16 a, u16 y)
{
    u16 high;

    y++;
    high = BattleGfxScriptPoint(W(HI(a), rd8(rd24(anim_script_pointer) + y)));
    wr8(gfx_work_11, 2);
    return BattleGfxScriptWalkRound(high);
}

/* The working copy's square at a distance from where the fighter is. */
static u16 square_at(u8 distance)
{
    return (u8)(rd8(gfx_work_2) + distance);
}

static bool on_path(u8 there)
{
    return (there & ON_PATH) == ON_PATH;
}

/* Finds which of the four ways the path goes on: not back the way he came, as it is remembered. */
static u8 next_way(u16 who)
{
    static const u8 ways[3] = { UP, DOWN, LEFT };

    for (u8 way = 0; way < 3; way++) {
        if (rd8(path_way_back + who) != way) {
            u16 square = square_at(ways[way]);

            wr16(gfx_work_3, square);
            if (on_path(rd8(path_map + square))) {
                return way;
            }
        }
    }
    wr16(gfx_work_3, square_at(RIGHT));
    return 3;
}

static void add_to_turn(int times)
{
    while (times--) {
        inc8(gfx_work_3 + 1);
    }
}

/*
 * Looks two squares on, to see whether he goes straight or can cut a corner. The turn's number tells
 * the later steps which it is. False when the goal is next.
 */
static bool choose_turn(u16 who)
{
    u16 square, corner;
    u8 there, turn;

    wr8(gfx_work_2, rd8(path_square + who));
    turn = (u8)(next_way(who) << 3);
    square = rd8(gfx_work_3);
    wr8(gfx_work_3 + 1, turn);
    if (rd8(path_map + square) == GOAL) {
        return false;
    }
    there = rd8(path_map + square_at(rd8(turn_squares + turn)));
    if (there == GOAL) {
        return false;
    }
    if (on_path(there)) {
        return true;
    }
    square = square_at(rd8(turn_squares + 1 + turn));
    there = rd8(path_map + square);
    if (there == GOAL) {
        return false;
    }
    if (on_path(there)) {
        wr16(gfx_work_4, square);
        corner = square_at(rd8(needle_cut_corners + 1 + turn));
        add_to_turn(rd8(path_map + corner) & ON_PATH ? 3 : 1);
    } else {
        square = square_at(rd8(turn_squares + 2 + turn));
        if (rd8(path_map + square) == GOAL) {
            return false;
        }
        wr16(gfx_work_4, square);
        corner = square_at(rd8(needle_cut_corners + 2 + turn));
        add_to_turn(rd8(path_map + corner) & ON_PATH ? 4 : 2);
    }
    wr8(gfx_work_3, LO(rd16(gfx_work_4)));
    return true;
}

static u16 go_on(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

/* The walk is over, or cannot be made: on to the next command. */
static u16 leave_walk(u16 high)
{
    return go_on(high, rd8(script_part_walk_length + rd16(anim_script_slot)));
}

/*
 * @routine C1:5437 BattleGfxScriptWalkRound
 * WHAT IT DOES: The common part of the commands that send a fighter to a place round what is in the
 * way. The script stays at the command until he is there.
 * HOW: The first time it finds the path and keeps the marked field for this fighter. After that, each
 * time he has finished a step, it takes the next square of the path, and from the squares after it
 * chooses among going straight and four ways of cutting the corner, which give the next step's
 * movement and the way he looks. The walk ends at the last square before the goal. For the part that
 * moves all targets, and for sprites, the command does nothing; it then goes on by the length kept
 * from an earlier walk.
 * WAITS: no.
 * Entry: A's high byte; the goal and the command's length in the working places. Exit: A's high byte.
 */
u16 BattleGfxScriptWalkRound(u16 a)
{
    u16 high = a;
    u16 who, at;
    u8 value;

    value = rd8(anim_script_slot);
    if (value >= FIRST_SPRITE || value == ALL_TARGETS) {
        return leave_walk(high);
    }
    who = W(HI(high), rd8(action_fighters + W(HI(high), value)));
    wr16(gfx_work_1, who);

    if (rd8(fighter_on_path + who) == 0) {
        value = rd8(fighter_x + who);
        wr8(gfx_work_1, value);
        wr8(path_step_x + who, value);
        value = rd8(fighter_y + who);
        wr8(path_step_y + who, value);
        wr8(gfx_work_1 + 1, value);
        wr8(gfx_work_2, rd8(script_point_x));
        wr8(gfx_work_2 + 1, rd8(script_point_y));
        inc8(fighter_walks_begun + who);
        at = rd16(anim_script_slot);
        wr8(script_part_walk_length + at, rd8(gfx_work_11));
        high = BattleGfxFindPath();
        who = W(HI(high), rd8(action_fighters + W(HI(high), rd8(anim_script_slot))));
        wr16(gfx_work_1, who);
        wr8(path_square + who, rd8(path_start_square));
        at = rd16(path_map_offsets + W(HI(high), rd8(gfx_work_1) << 1));
        for (u16 i = 0; i < 0x100; i++) {
            wr8(path_maps_or_message_map + at, rd8(taken_squares + i));
            at++;
        }
        who = rd16(gfx_work_1);
        wr8(path_turn + who, 0);
        wr8(path_step_count + who, 0);
        wr8(path_way_back + who, 0xFF);
        wr8(path_step_countdown + who, 0xFF);
        wr8(fighter_on_path + who, 1);
        return go_on(0, 0);
    }

    who = rd16(gfx_work_1);
    if (!(rd8(path_step_countdown + who) & 0x80)) {
        return go_on(high, 0);
    }
    wr8(path_step_countdown + who, 7);
    at = rd16(path_map_offsets + W(HI(high), rd8(gfx_work_1) << 1));
    move_up(path_map, AT(0x7E, at + PTR(path_maps_or_message_map)), 0x100);
    if (!choose_turn(rd16(gfx_work_1))) {
        wr8(fighter_on_path + rd16(gfx_work_1), 0);
        return leave_walk(0);
    }
    at = rd8(gfx_work_3 + 1);
    who = rd16(gfx_work_1);
    wr8(path_turn + who, rd8(gfx_work_3 + 1));
    wr8(path_way_back + who, rd8(turn_way + at));
    wr8(fighter_facing + who, rd8(turn_facing + at));
    wr8(path_square + who, rd8(gfx_work_3));
    return go_on(0, 0);
}
