/* How a fighter's state shows: the pose it puts him in, the way he looks, and the mark at his side or
   the run of colours that goes with it. */
#include "ct.h"

enum { MEMBERS = 3, FIGHTERS = 11, DOWN = 0x80 };

/*
 * @routine C1:2F22 BattleGfxFaceEnemy
 * WHAT IT DOES: Turns a member of the party towards the nearest enemy.
 * HOW: One member at a time: a flag byte holds whose turn it was last. If this one is not it, he
 * is put down for the next time and that is all. Else, if he stands and a certain state does not
 * hold him, the nearest enemy is asked for, and the angle to it gives one of the ways to look from a
 * table. If it is new, that is noted for the caller.
 * WAITS: no.
 * Entry: the high byte of A; the member has a place of its own. Exit: the high byte of A.
 */
u16 BattleGfxFaceEnemy(u16 a)
{
    enum { NEAREST_ENEMY = 2, QUESTION = 5, HELD = 0x02 };
    u16 record, member, enemy, angle;
    u8 turn, who, facing;

    wr8(gfx_work_1, 0);
    wr8(gfx_work_1 + 1, rd8(turning_member) & 0x7F);
    who = rd8(gfx_work_9);
    if (who != rd8(gfx_work_1 + 1)) {
        if (!(rd8(turning_member) & 0x80)) {
            wr8(turning_member, rd8(gfx_work_9) | 0x80);
        }
        return a;
    }
    turn = rd8(gfx_work_1 + 1);
    wr8(turning_member, turn);
    record = rd16(battle_record_offset);
    if ((rd8(fighter_down_state + record) & DOWN) || (rd8(fighter_ailments + record) & HELD)) {
        return a;
    }
    wr8(search_kind, NEAREST_ENEMY);
    wr8(search_fighter, rd8(gfx_work_9));
    a = BattleGfxService(W(HI(a), QUESTION)).a;

    member = rd16(gfx_work_9);
    wr8(way_start_x, rd8(fighter_x + member));
    wr8(way_start_y, rd8(fighter_y + member));
    who = rd8(found_fighter);
    wr8(nearest_enemies + member, who);
    enemy = W(HI(a), who);
    wr8(way_end_x, rd8(fighter_x + enemy));
    wr8(way_end_y, rd8(fighter_y + enemy));
    wr8(gfx_work_1, 0);
    angle = BattleGfxAngleBetween();
    facing = rd8(facing_of_angle + angle);
    member = rd16(gfx_work_9);
    if (facing != rd8(fighter_facing + member)) {
        wr8(fighter_facing + member, facing);
        inc8(gfx_work_1);
    }
    return angle;
}

/* Goes through the states that show, the most important first. True if he is in one of them; it has
   then put down his pose and the number of the way it shows. */
static bool find_shown_state(void)
{
    enum { ENTRY = 4, NO_POSE = 0xFF, WAITING = 3 };
    u16 i = 0;
    u16 member;
    u8 byte, state, pose, look;

    for (;; i += ENTRY) {
        byte = rd8(state_looks + i);                 /* which byte of his states */
        if (byte & 0x80) {
            return false;
        }
        state = rd8(fighter_down_state + (u16)(byte + rd16(battle_record_offset)));
        if ((state & rd8(state_looks + 1 + i)) == 0) {
            if (LO(i) != 0) {
                continue;
            }
            if (rd8(member_falls + rd16(gfx_work_9)) == 0) {
                continue;
            }
        }
        pose = rd8(state_looks + 3 + i);
        if (pose == NO_POSE) {
            if (rd8(no_escape) != 0) {
                continue;
            }
            pose = WAITING;
        }
        wr8(gfx_work_3, pose);
        member = rd16(gfx_work_9);
        look = rd8(state_looks + 2 + i);
        if (!(look & 0x80)) {
            wr8(wanted_state_looks + member, look);
            if (look != rd8(shown_state_looks + member)) {
                wr8(member_pose_steps + member, 0xFF);
            }
        }
        return true;
    }
}

/* Does a fighter who is in none of the states show that he is weak? His flag for it goes up when he
   has no more than an eighth of his HP. */
static bool show_weakness(void)
{
    enum { WEAK_POSE = 0x12, NO_LOOK = 0x80 };
    u16 member;

    if ((rd8(fighter_marks + rd16(battle_record_offset)) & 1) == 0) {
        return false;
    }
    member = rd16(gfx_work_9);
    if (rd8(fighter_sits_out + member) != 0) {
        return false;
    }
    wr8(wanted_state_looks + member, NO_LOOK);
    if (rd8(shown_state_looks + member) != WEAK_POSE && member < MEMBERS) {
        wr8(member_pose_steps + member, 0xFF);
    }
    wr8(pose_found, WEAK_POSE);
    return true;
}

/*
 * @routine C1:2F97 BattleGfxFindPose
 * WHAT IT DOES: Finds the pose and the way of showing that a fighter's state asks for.
 * HOW: One who has fallen is marked as out, and his animation begins anew. Then a table is gone
 * through: a byte of his states, the bits to look for, the way it shows, and the pose; the first
 * that fits counts. If none fits, his flag for being weak gives pose $12. Otherwise he waits, or
 * takes pose 0 if he is barred. When the way it shows is new the animation begins anew.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: 0.
 */
u16 BattleGfxFindPose(u16 a)
{
    u16 fighter = rd16(gfx_work_9);
    u16 record;

    wr8(gfx_work_3, rd8(fighter_sits_out + fighter) != 0 ? 0 : 3);
    wr8(wanted_state_looks + fighter, 0xFF);
    record = rd16(battler_record_places + W(HI(a), rd8(gfx_work_9) << 1));
    wr16(battle_record_offset, record);
    wr16(gfx_work_1, 0);
    fighter = rd16(gfx_work_9);
    if (rd8(member_falls + fighter) != 0 || (rd8(fighter_down_state + record) & DOWN)) {
        wr8(fighter_is_out + fighter, 1);
        wr8(member_pose_steps + fighter, 0xFF);
    }
    if (find_shown_state() || !show_weakness()) {
        wr8(pose_found, rd8(gfx_work_3));
    }
    return 0;
}

/*
 * @routine C1:305C BattleGfxCheckStates
 * WHAT IT DOES: Looks after how the fighters' states show, outside the party's own animation.
 * HOW: Each call finds the state of one fighter, the next one each time; after the last it goes
 * on with the first enemy and counts the round. Then for all eleven the way
 * their state shows is changed if it is new.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte of A, and the carry, always true.
 */
struct r_a16_c BattleGfxCheckStates(u16 a)
{
    u16 fighter = W(HI(a), rd8(busy_battler));

    wr16(gfx_work_9, fighter);
    if (rd8(fighter_present + fighter) != 0) {
        BattleGfxFindPose(a);
    }
    inc8(busy_battler);
    if (rd8(busy_battler) == FIGHTERS) {
        inc8(poses_round_done);
        wr8(busy_battler, MEMBERS);
    }
    a = 0;
    wr16(gfx_work_9, 0);
    do {
        a = BattleGfxShowState(a);
        inc8(gfx_work_9);
    } while (rd8(gfx_work_9) != FIGHTERS);
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C1:308C BattleGfxShowState
 * WHAT IT DOES: Begins the way of showing that a fighter's state asks for, if it is a new one.
 * HOW: Its number is kept to compare with. What runs now is stopped, and one of 15 routines is
 * called; with the top bit set, the first, which shows nothing.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: the high byte of A.
 */
u16 BattleGfxShowState(u16 a)
{
    u16 fighter = rd16(gfx_work_9);
    u16 look;
    u8 number;

    if (rd8(fighter_present + fighter) == 0) {
        return a;
    }
    number = rd8(wanted_state_looks + fighter);
    if (number == rd8(shown_state_looks + fighter)) {
        return a;
    }
    wr8(shown_state_looks + fighter, number);
    wr8(state_mark_on + fighter, 0);
    wr8(member_glow_place + fighter, 0);
    wr8(fighter_is_out + fighter, 0);
    wr8(member_glow + fighter, 0);
    number = rd8(wanted_state_looks + fighter);
    if (number & 0x80) {
        number = 0;
        a = 0;
    }
    look = W(HI(a), number << 1);
    BattleGfxStateLook(look, look);
    return a;
}

/* Where a member's colours begin. */
static u16 member_colours(u16 a, u16 member)
{
    return W(HI(a), BattleGfxTimes16(rd8(battler_palettes + member)));
}

/*
 * @routine C1:30B6 BattleGfxStateShowsNot
 * WHAT IT DOES: Way 0: a fighter shows no state.
 * HOW: The mark and the run of colours are stopped. A member of the party gets his own colours
 * back, 13 of them, from those kept.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateShowsNot(u16 a)
{
    u16 fighter = rd16(gfx_work_9);
    u16 at, i;

    wr8(state_look_cleared_too + fighter, 0);
    wr8(state_mark_on + fighter, 0);
    wr8(state_look_cleared + fighter, 0);
    wr8(member_glow + fighter, 0);
    wr8(state_own_colours + fighter, 0);
    if (fighter >= MEMBERS) {
        return;
    }
    at = member_colours(a, fighter);
    for (i = 0; i != 0x1A; i++) {
        wr8(shown_sprite_palettes + at + i, rd8(sprite_palettes + at + i));
    }
}

/* Puts a mark at a fighter: where its four pictures begin in their table, and how long each stays. */
static void begin_mark(u8 pictures, u32 delay)
{
    u16 fighter = rd16(gfx_work_9);

    inc8(state_mark_on + fighter);
    wr8(member_glow_place + fighter, 0);
    wr8(state_mark_picture + fighter, 0xFF);
    wr8(state_mark_kind + fighter, pictures);
    wr8(state_mark_countdown + fighter, 1);
    wr8(state_mark_delay + fighter, rd8(delay));
}

/*
 * @routine C1:30E1 BattleGfxStateMark2
 * WHAT IT DOES: Way 3: a fighter gets the third mark; one of the party also has two colours of
 * his figure changed.
 * HOW: Stops what was shown before. The two colours come from a table and take the places after
 * the first three.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark2(u16 a)
{
    u16 fighter, at, i;

    BattleGfxStateShowsNot(a);
    begin_mark(0x20, state_mark_delays + 1);
    fighter = rd16(gfx_work_9);
    inc8(state_own_colours + fighter);
    if (fighter >= MEMBERS) {
        return;
    }
    at = member_colours(a, fighter);
    wr16(gfx_work_1, at);
    for (i = 0; i != 0x18; i++) {
        wr8(shown_sprite_palettes + 2 + at + i, rd8(sprite_palettes + 2 + at + i));
    }
    at = rd16(gfx_work_1);
    for (i = 0; i != 4; i++) {
        wr8(shown_sprite_palettes + 6 + at + i, rd8(state_figure_colours + i));
    }
}

/*
 * @routine C1:3141 BattleGfxStateMark7
 * WHAT IT DOES: Way 14: a fighter gets the eighth mark.
 * HOW: Stops what was shown before.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark7(u16 a)
{
    BattleGfxStateShowsNot(a);
    begin_mark(0x70, state_mark_delays + 6);
}

/*
 * @routine C1:3163 BattleGfxStateMark6
 * WHAT IT DOES: Way 9: a fighter gets the seventh mark.
 * HOW: Stops what was shown before.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark6(u16 a)
{
    BattleGfxStateShowsNot(a);
    begin_mark(0x60, state_mark_delays + 5);
}

/*
 * @routine C1:3185 BattleGfxStateColours
 * WHAT IT DOES: Ways 6, 7, 11, 12 and 13: a fighter's colours begin to run through a list.
 * HOW: Stops what was shown before, raises the flag for the colours and begins at the front of
 * the list. Which list it is goes by the number of the way.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateColours(u16 a)
{
    u16 fighter;

    BattleGfxStateShowsNot(a);
    fighter = rd16(gfx_work_9);
    inc8(member_glow + fighter);
    wr8(member_glow_place + fighter, 0);
}

/*
 * @routine C1:3191 BattleGfxStateMark1
 * WHAT IT DOES: Ways 1, 2 and 10: a fighter gets the second mark.
 * HOW: Unlike the others it does not stop what was shown before.
 * WAITS: no.
 * Entry: the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark1(void)
{
    begin_mark(0x10, state_mark_delays);
}

/*
 * @routine C1:31B0 BattleGfxStateMark3
 * WHAT IT DOES: Way 4: a fighter gets the fourth mark.
 * HOW: Stops what was shown before.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark3(u16 a)
{
    BattleGfxStateShowsNot(a);
    begin_mark(0x30, state_mark_delays + 2);
}

/*
 * @routine C1:31D2 BattleGfxStateMark4
 * WHAT IT DOES: Way 5: a fighter gets the fifth mark.
 * HOW: Stops what was shown before.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark4(u16 a)
{
    BattleGfxStateShowsNot(a);
    begin_mark(0x40, state_mark_delays + 3);
}

/*
 * @routine C1:31F4 BattleGfxStateMark5
 * WHAT IT DOES: Way 8: a fighter gets the sixth mark.
 * HOW: Stops what was shown before.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
 */
void BattleGfxStateMark5(u16 a)
{
    BattleGfxStateShowsNot(a);
    begin_mark(0x50, state_mark_delays + 4);
}
