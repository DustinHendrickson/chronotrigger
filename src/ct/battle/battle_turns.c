/* The timer of the turns: whose turn it is, his action, and how the enemies who were hit answer it. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, ENEMIES = 8, FIGHTERS = 11, NOBODY_READY = 0x80 };

enum { DEMONSTRATION = 0x20 };

/* The enemies' scripts: the end mark of a list, the end of a script, and what a tested part answers. */
enum { END_OF_LIST = 0xFE, END_OF_SCRIPT = 0xFF };
enum { HOLDS = 0, NOTHING_TO_DO = 2 };

/* What is left to do when a fighter's turn was looked at. */
enum turn { CHECK_MENUS, MENUS_CHECKED, NO_TURN };

/* Which party members have chosen an action: bit 7 of the result is set if any has. */
static u8 members_ready(void)
{
    u8 ready = rd8(member_ready);

    ready |= rd8(member_ready + 1);
    ready |= rd8(member_ready + 2);
    return ready;
}

/* An enemy may act when nothing keeps him busy: a walk of these kinds goes on by itself. */
static bool enemy_is_free(u16 who)
{
    u8 walk = rd8(fighter_wanted_moves + who);

    if (walk == 0 || walk == 4 || walk == 6 || (walk >= 0x0A && walk < 0x11)) {
        return true;
    }
    return rd8(fighter_stands_watching + who) != 0;
}

/* Gives an enemy his turn if his gauge is full and he is able to; false if he cannot act now. */
static bool take_enemy_turn(void)
{
    u16 who = rd16(attacker_to_answer);

    if (rd8(who_stands + who) == NONE) {
        return false;
    }
    if (rd8(turn_waits + who) != 0) {
        return false;
    }
    if (!enemy_is_free(who)) {
        return false;
    }
    wr8(fighter_stands_watching + who, 0);
    if (rd8(enemy_script_marks + 5 + who) != 0) {
        return false;
    }
    who = rd16(attacker_to_answer);
    if (rd8(who_stands + who) == NONE) {
        return false;
    }
    wr8(acting_enemy, (u8)(rd8(attacker_to_answer) - MEMBERS));
    BattleScriptRunAction();
    who = rd16(attacker_to_answer);
    wr8(turn_waits + who, rd8(usual_turn_waits + who));
    BattleSpeedStatesOnWait(who);
    wr8(turn_clock_marks + who, 1);
    return true;
}

/* What becomes of a member whose gauge is full. */
enum ready_member { HAS_MENU, ORDERS_GIVEN, ACTS_BY_HIMSELF };

/* Gives a member whose gauge is full his menu, unless a state makes him act by himself or the demonstration
   gives the orders. A's high byte goes on from the menu's service. */
static enum ready_member open_member_menu(u16 *a)
{
    u16 who = rd8(attacker_to_answer), window;
    u8 number;

    BattleActOnItsOwn(0, (u16)(who << 7), who);
    if (rd8(action_failed) != 0) {
        number = rd8(attacker_to_answer);
        wr8(last_member_to_act, number);
        wr8(partner_in_hand, number);
        wr8(saved_experience_high, 0);
        BattleEndMemberTurn(BattleDropOrdersWithoutPartner());
        return ACTS_BY_HIMSELF;
    }
    wr16(partner_in_hand, rd16(attacker_to_answer));
    number = rd8(partner_in_hand);
    window = (u8)((u8)(number << 3) - rd8(partner_in_hand));      /* 7 bytes each */
    if (rd8(member_menu_entries + window) == 0) {
        if (rd8(battle_setup_flags) & DEMONSTRATION) {
            BattleGiveAllMenus();
            return ORDERS_GIVEN;
        }
        wr8(member_menu_entries + window, 1);
        wr8(menu_member, rd8(partner_in_hand));
        *a = BattleGfxServiceEntry(1).a;
    }
    return HAS_MENU;
}

/* Copies the finished choices of the three command windows. */
static void note_finished_choices(void)
{
    u8 v = rd8(member_menu_entries);

    if (v & 0x80) {
        wr8(member_ready, v);
    }
    v = rd8(member_menu_entries + 7);
    if (v & 0x80) {
        wr8(member_ready + 1, v);
    }
    v = rd8(member_menu_entries + 14);
    if (v & 0x80) {
        wr8(member_ready + 2, v);
    }
}

/* A member carries out what was chosen, unless his window and his mark disagree about it. */
static bool member_acts(u8 member, u32 window, u32 ready)
{
    u8 v = rd8(window);

    v ^= rd8(ready);
    if (!(v & 0x80)) {
        return false;
    }
    wr8(turn_actor, member);
    BattleMemberTurn();
    wr8(ready, 0);
    wr8(window, 0);
    return true;
}

/* The first member in the queue of those who have chosen acts. */
static enum turn take_member_turn(u16 a)
{
    u8 switches = rd8(battle_setup_flags);

    if (switches & DEMONSTRATION) {
        BattleSetUpFixedOrders(W(HI(a), switches));
    }
    if (rd8(command_queue) & NOBODY_READY) {
        return CHECK_MENUS;
    }
    wr8(turn_actor, rd8(command_queue));
    wr8(command_queue, rd8(command_queue + 1));
    wr8(command_queue + 1, rd8(command_queue + 2));
    wr8(command_queue + 2, NONE);
    dec8(command_queue_length);
    switch (rd8(turn_actor)) {
    case 0:
        member_acts(0, member_menu_entries, member_ready);
        return MENUS_CHECKED;
    case 1:
        member_acts(1, member_menu_entries + 7, member_ready + 1);
        return MENUS_CHECKED;
    case 2:
        return member_acts(2, member_menu_entries + 14, member_ready + 2) ? CHECK_MENUS : MENUS_CHECKED;
    default:
        return CHECK_MENUS;
    }
}

/* Looks at the fighter the timer has found and lets him, or a member who has chosen, act. */
static enum turn take_turn(void)
{
    u8 next = rd8(timer_next_fighter + 12), who;
    u16 a = 0;

    if (next == 0) {
        next = rd8(fighters_counted);
    }
    who = rd8(fighter_order_drawn + (u8)(next - 1));
    wr16(attacker_to_answer, who);
    if (who >= MEMBERS) {
        if (take_enemy_turn()) {
            return CHECK_MENUS;
        }
        if (!(members_ready() & 0x80)) {
            return NO_TURN;
        }
        dec8(next_menu_member);
        if (rd8(next_menu_member) & 0x80) {
            wr8(next_menu_member, MEMBERS - 1);
        }
        wr16(partner_in_hand, rd8(next_menu_member));
    } else {
        if (!(rd8(turn_clock_marks + rd16(attacker_to_answer)) & 0x80)) {
            return CHECK_MENUS;
        }
        switch (open_member_menu(&a)) {
        case ACTS_BY_HIMSELF:
            return CHECK_MENUS;
        case ORDERS_GIVEN:
            return take_member_turn(a);
        case HAS_MENU:
            break;
        }
    }
    note_finished_choices();
    return take_member_turn(a);
}

/* The start of an enemy's script for being hit. False if he was struck down and has nothing to say to it. */
static bool find_answer(u16 who)
{
    enum { STRUCK_DOWN = 0x20 };
    bool gone = rd8(who_stands + who) == NONE;
    u16 at;
    u8 enemy = (u8)(who - MEMBERS);

    wr8(script_enemy, enemy);
    wr8(acting_enemy, enemy);
    BattleScriptStartOfTurnPart(rd8((gone ? who_takes_part : who_stands) + who));
    at = rd16(script_place);
    wr16(script_action_found, at);
    wr16(script_part_start, at);
    if (gone) {
        if (rd8(battle_data_bank + at) != STRUCK_DOWN) {
            return false;
        }
        enemy = rd8(acting_enemy);
        wr8(who_stands + 3 + enemy, rd8(who_takes_part + 3 + enemy));
    }
    return true;
}

/* Tests the one or two conditions of the part the script is at. */
static void test_part(void)
{
    u16 at = rd16(script_place), index, a;
    u8 condition = rd8(battle_data_bank + at);

    wr8(script_condition_code, condition);
    wr8(script_result, HOLDS);
    if (rd8(item_entry_4 + at) != END_OF_LIST) {
        wr8(second_condition_mark, 1);
    }
    index = (u8)(rd8(struck_place) << 1);
    wr16(action_place_kept, rd16(script_next_actions + index));
    index = (u8)(rd8(script_condition_code) << 1);
    a = BattleScriptCondition(index, index);
    if (rd8(second_condition_mark) != 0) {
        at = (u16)(rd16(script_part_start) + 4);
        wr16(script_place, at);
        condition = rd8(battle_data_bank + at);
        wr8(script_condition_code, condition);
        index = W(HI(a), condition << 1);
        BattleScriptCondition(index, index);
    }
}

/* The enemy acts on the part that holds; the place he had in his own script is put back afterwards. */
static void run_answer(void)
{
    u16 i;
    u8 enemy = rd8(script_enemy), result;

    wr8(script_places + enemy, rd8(turn_attacker));
    enemy = rd8(acting_enemy);
    BattleScriptRunAction();
    wr8(acting_enemy, enemy);
    BattleUpdateWhoStands();
    i = (u8)(rd8(struck_place) << 1);
    wr16(script_next_actions + i, rd16(action_place_kept));
    i = rd8(struck_place);
    result = rd8(script_result);
    wr8(enemy_script_results + i, result);
    if (result == NOTHING_TO_DO) {
        wr8(enemy_script_ready + i, 0);
    }
}

static u16 past_list(u16 at)
{
    do {
        at++;
    } while (rd8(battle_data_bank + at) != END_OF_LIST);
    return at;
}

/* Goes on to the next part of the script; false if that was the last. */
static bool next_part(void)
{
    u16 at, i;

    if (rd8(script_result) != NOTHING_TO_DO) {
        wr8(second_condition_mark, 0);
        wr16(script_place, past_list(rd16(script_place)));
    }
    at = (u16)(past_list(rd16(script_place)) + 1);
    wr16(script_place, at);
    if (rd8(battle_data_bank + at) == END_OF_SCRIPT) {
        return false;
    }
    wr16(script_part_start, at);
    i = rd8(struck_place);
    inc8(script_part_numbers + i);
    i = rd8(script_enemy);
    wr8(script_places + i, rd8(script_place_kept));
    return true;
}

/* One of those who were hit answers, if he is an enemy who is able to. */
static void answer_hit(void)
{
    enum { UNABLE = 0x8F };
    u16 who = rd8(fighters_struck + rd8(struck_place)), i;

    if (who < MEMBERS || who == NONE) {
        return;
    }
    if (!find_answer(who)) {
        return;
    }
    i = rd8(acting_enemy);
    wr8(walk_kept_for_answer, rd8(fighter_wanted_moves + 3 + i));
    i = (u16)((rd8(acting_enemy) << 7) + 0x0180);
    if (rd8(fighter_ailments + i) & UNABLE) {
        return;
    }
    for (;;) {
        wr8(second_condition_mark, 0);
        wr8(script_result, HOLDS);
        i = rd8(script_enemy);
        wr8(script_place_kept, rd8(script_places + i));
        wr8(script_places + i, rd8(turn_attacker));
        test_part();
        if (rd8(script_result) == HOLDS) {
            run_answer();
        }
        if (rd8(script_result) == HOLDS || !next_part()) {
            break;
        }
    }
    i = rd8(acting_enemy);
    wr8(fighter_wanted_moves + 3 + i, rd8(walk_kept_for_answer));
}

/* Whether the attacker is a confused enemy: nobody answers him. */
static bool attacker_is_confused_enemy(void)
{
    enum { CONFUSED = 0x04 };
    u16 who = rd8(turn_attacker);

    if (who < MEMBERS) {
        return false;
    }
    return (rd8(fighter_ailments + (u16)(who << 7)) & CONFUSED) != 0;
}

/* Everybody who was hit gets the chance to answer. */
static void answer_attack(void)
{
    if (rd8(answers_due) == 0) {
        BattleAnswerAttack();
        return;
    }
    if (attacker_is_confused_enemy()) {
        return;
    }
    wr8(script_enemy, 0);
    wr8(struck_place, 0);
    wr8(second_condition_mark, 0);
    wr8(script_result, HOLDS);
    for (;;) {
        answer_hit();
        BattleDropOrdersWithoutPartner();
        inc8(struck_place);
        if (rd8(struck_place) >= ENEMIES) {
            break;
        }
        BattleForgetWhoStruck();
    }
}

/*
 * @routine C1:8461 BattleTimerTurn
 * WHAT IT DOES: Timer 12, the last: gives the next fighter his turn and lets those he hit answer it.
 * HOW: Every other frame a fighter is looked at. An enemy with a full gauge who is not busy runs his
 * script. A member with a full gauge gets his menu, or acts by himself when a state makes him. Members who
 * have chosen act in the order of their choices. The timer's bit is taken back when no member is ready any
 * more. Then the targets are kept, and every enemy among the first eight of them, or an enemy just struck
 * down, has the parts of his script for being hit tested; the first that holds is carried out. If no enemy
 * was hit, the party's answers follow. In the demonstration battle the members' orders are given by the
 * game and nobody answers. A slip of the original: what is kept of the script during an answer is indexed
 * with the place among those hit instead of the enemy's number.
 * WAITS: as long as the actions are shown.
 * Entry: the timers' order. Exit: nothing.
 */
void BattleTimerTurn(void)
{
    enum { ODD_FRAME = 1, TURN_BIT = 0x0001 };
    enum turn turn = MENUS_CHECKED;
    u16 i;

    wr8(answers_due, 0);
    wr8(party_may_answer, 0);
    if (rd8(battle_frame_counter) & ODD_FRAME) {
        for (i = 0; i <= ENEMIES; i++) {
            wr8(any_enemy_falls + i, 0);
        }
        turn = take_turn();
        if (turn == CHECK_MENUS) {
            BattleCloseMenusOfUnable();
        }
        if (turn != NO_TURN && members_ready() == 0) {
            wr16(timers_run_out, rd16(timers_run_out) & (u16)~TURN_BIT);
        }
    }
    if (turn != NO_TURN) {
        BattleUpdateWhoStands();
        for (i = 0; i < FIGHTERS; i++) {
            wr8(fighters_struck + i, rd8(turn_targets + i));
        }
        wr8(turn_attacker, rd8(turn_actor));
        BattleClearFallenEnemies();
        if (!(rd8(battle_setup_flags) & DEMONSTRATION)) {
            answer_attack();
        }
    }
    BattleShowEnemiesFall();
    wr8(answers_due, 0);
    if (rd8(party_all_down) == 0) {
        BattleScriptPrepareAll();
    }
    wr8(turn_actor, rd8(turn_attacker));
    BattleForgetWhoStruck();
    BattleTargetClearLists();
    BattleClearShownResults();
    wr8(answers_due, 0);
}

/*
 * @routine C1:883D BattleCloseMenusOfUnable
 * WHAT IT DOES: Goes through the party members after a turn and closes the menu of each who can no longer
 * act.
 * HOW: For each member in the battle, orders for shared techniques that lost a partner are dropped, then
 * his state is looked at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleCloseMenusOfUnable(void)
{
    u16 who = 0;

    wr8(loot_marks_or_member_checked, 0);
    do {
        if (rd8(who_takes_part + who) != NONE) {
            wr16(partner_in_hand, who);
            BattleDropOrdersWithoutPartner();
            who = rd8(loot_marks_or_member_checked);
            BattleTakeMenuFromMember(who, who);
        }
        inc8(loot_marks_or_member_checked);
        who = rd8(loot_marks_or_member_checked);
    } while (who < MEMBERS);
}

/*
 * @routine C1:8862 BattleForgetWhoStruck
 * WHAT IT DOES: Wipes the note of who last struck the fighter now acting, and with what.
 * HOW: Four bytes for each fighter are set to 0.
 * WAITS: no.
 * Entry: the acting fighter. Exit: A 0.
 */
u16 BattleForgetWhoStruck(void)
{
    enum { NOTE_SIZE = 4 };
    u16 at = (u8)(rd8(turn_actor) << 2), i;

    for (i = 0; i < NOTE_SIZE; i++) {
        wr8(last_attack_notes + at + i, 0);
    }
    return 0;
}
