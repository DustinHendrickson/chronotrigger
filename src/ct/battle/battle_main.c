/* The battle itself: the start, the loop that runs a frame at a time, the ways a battle ends, and what
   follows. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, ENEMIES = 8, FIGHTERS = 11, RECORD_SIZE = 0x80 };

/* Timers: 13 to a battle. Eleven count the fighters' states and gauges, each with a place for every
   fighter. */
enum { TIMERS = 13, COUNTDOWNS = 0x8F, FIRST_TIMER_BIT = 0x1000, RAN_OUT = 0x80 };

/* The battle's switches. */
enum { DEMONSTRATION = 0x20 };

/* The battle display's services. */
enum { DISPLAY_START = 0, DISPLAY_FRAME = 3, DISPLAY_FALL = 6, DISPLAY_WON = 8, DISPLAY_LOST = 9 };

/* How the loop came to its end. */
enum ending { WON, LOST_OR_GONE, WON_AT_ONCE };

/*
 * @routine C1:8000 BattleEnter
 * WHAT IT DOES: The door through which the rest of the game starts a battle.
 * HOW: A jump to the battle's main routine.
 * WAITS: until the battle is over.
 * Entry: the enemies' formation and the party are set up. Exit: the battle's result is in work RAM.
 */
void BattleEnter(void)
{
    BattleMain();
}

/*
 * @routine C1:8003 BattleGiveOutside
 * WHAT IT DOES: The door through which the rest of the game gives the party things or takes them.
 * HOW: A jump to the routine that does it.
 * WAITS: no.
 * Entry: A what to do, y with what. Exit: A as that routine left it.
 */
u8 BattleGiveOutside(u8 a, u16 y)
{
    return BattleItemMoneyService(a, y);
}

/* Draws the order in which the timers go through the fighters. */
static void draw_order_of_fighters(void)
{
    u16 i, entries = 0, place;
    u8 v;

    for (i = 0; i < FIGHTERS; i++) {
        wr8(fighter_order_drawn + i, NONE);
        wr8(script_places + i, NONE);
    }
    wr16(battle_work_first, 0);
    do {
        v = rd8(who_stands + rd16(battle_work_first));
        if (!(v & 0x80)) {
            wr8(script_places + entries, (u8)(rd8(member_place_of + v) + 1));
            entries++;
        }
        inc8(battle_work_first);
    } while (rd8(battle_work_first) < MEMBERS);
    v = (u8)(rd8(enemies_counted) + MEMBERS);
    do {
        wr8(script_places + entries, v);
        entries++;
        v--;
    } while (v != MEMBERS);
    i = 0;
    do {
        do {
            place = BattleRandomBetween(rd8(fighters_counted), 0).a;
            v = rd8(script_places + place);
        } while (v == NONE);
        wr8(fighter_order_drawn + i, (u8)(v - 1));
        wr8(script_places + place, NONE);
        i++;
    } while (LO(i) < rd8(fighters_counted));
}

/* Whether an enemy still waits to be drawn for the order of the enemies. */
static bool enemy_left_to_draw(void)
{
    u16 i = 0;

    do {
        if (rd8(script_places + i) != NONE) {
            return true;
        }
        i++;
    } while (LO(i) < rd8(enemies_counted));
    return false;
}

/* Draws the order in which script conditions look at the enemies. */
static void draw_order_of_enemies(void)
{
    u16 i, place;

    for (i = 0; i < ENEMIES; i++) {
        wr8(enemy_search_order + i, NONE);
        wr8(script_places + i, rd8(who_takes_part + 3 + i));
    }
    i = 0;
    do {
        do {
            place = BattleRandomBetween(ENEMIES, 0).a;
        } while (rd8(script_places + place) == NONE);
        wr8(script_places + place, NONE);
        wr8(enemy_search_order + i, LO(place));
        i++;
    } while (enemy_left_to_draw());
}

/* In the demonstration battle the party has the first turn and no enemy ever gets one. */
static void set_demonstration_gauges(void)
{
    u16 i;

    for (i = 0; i < MEMBERS; i++) {
        wr8(turn_waits + i, 1);
    }
    for (i = 0; i < ENEMIES; i++) {
        wr8(turn_waits + 3 + i, NONE);
    }
}

static void prepare_battle(void)
{
    u8 v;
    u16 i;

    BattleClearMemory();
    v = rd8(draw_place_between_battles);
    wr8(draw_place, v);
    wr8(second_draw_place, v);
    BattleSetUp();
    wr8(demonstration_kept, 0);
    wr8(demonstration_kept, rd8(battle_setup_flags) & DEMONSTRATION);
    clear8(battle_setup_flags, DEMONSTRATION);
    BattleGfxServiceEntry(DISPLAY_START);
    wr16(timers_run_out, 0);
    draw_order_of_fighters();
    draw_order_of_enemies();
    for (i = 0; i < ENEMIES; i++) {
        wr8(enemy_script_marks + i, NONE);
    }
    wr8(script_enemy, 0);
    BattleScriptPrepareAll();
    v = rd8(battle_setup_flags);
    wr8(battle_setup_flags, v | rd8(demonstration_kept));
    if (rd8(battle_setup_flags) & DEMONSTRATION) {
        set_demonstration_gauges();
    }
}

/* The party is beaten: the pictures of it. Hands back the carry. */
static bool show_defeat(bool carry)
{
    struct r_a16_c shown;

    BattleEndPartyStates(carry);
    BattleClearEnemyMarks();
    wr8(battle_result, 1);
    BattleCloseAllMenus();
    wr8(defeat_shown, 1);
    wr16(battle_work_first, 0);
    shown.a = 0;
    do {
        shown = BattleGfxServiceEntry(W(HI(shown.a), DISPLAY_FRAME));
        inc8(battle_work_first);
    } while (rd8(battle_work_first) < 8);
    wr8(defeat_shown, 0);
    return BattleGfxServiceEntry(W(HI(shown.a), DISPLAY_LOST)).c;
}

/* Whether any enemy still has to be beaten; one with bit 6 of the marks does not count. */
static bool enemies_left(void)
{
    u16 i;

    for (i = 0; i < ENEMIES; i++) {
        if (rd8(who_stands + 3 + i) != NONE && !(rd8(enemy_place_flags + i) & 0x40)) {
            return true;
        }
    }
    return false;
}

/* All enemies are beaten: the pictures of it. Hands back the carry. */
static bool show_victory(void)
{
    struct r_a16_c r = BattleClearEnemyMarks();

    wr8(battle_result, 0);
    wr8(victory_mark, NONE);
    r = BattleEndPartyStates(r.c);
    return BattleGfxServiceEntry(W(HI(r.a), DISPLAY_WON)).c;
}

/* The party ran: the pictures and the message of it. Hands back the carry. */
static bool show_flight(void)
{
    struct r_a16_c r;
    u16 a;
    bool carry;

    wr8(battle_result, 0);
    a = BattleFellAllEnemies();
    r = BattleGfxMessageEntry(W(HI(a), 8));
    BattleEndPartyStates(r.c);
    a = BattleCloseAllMenus();
    carry = BattleShowMessage(W(HI(a), 0x79));
    BattleLiftTheFallen(carry);
    BattleKeepPartyRecords();
    BattleKeepItems();
    return BattleClearEnemyMarks().c;
}

/* Brings every fighter's marks up to date with his states. */
static void update_fighters(void)
{
    u16 who, record;

    for (who = 0; who < MEMBERS; who++) {
        BattleMarkNearDeath((u16)(who * RECORD_SIZE));
        BattleMarkStates((u16)(who * RECORD_SIZE), who);
    }
    who = MEMBERS - 1;
    record = (MEMBERS - 1) * RECORD_SIZE;
    do {
        record += RECORD_SIZE;
        who++;
        BattleMarkStates(record, who);
    } while (who < FIGHTERS - 1);
}

/* While the gauges stand still, only the menus of members who cannot act are closed. */
static void close_menus_only(void)
{
    u8 who = 0, kind;

    wr8(loot_marks_or_member_checked, 0);
    do {
        kind = rd8(who_takes_part + who);
        if (kind != NONE) {
            BattleTakeMenuFromMember(kind, who);
        }
        inc8(loot_marks_or_member_checked);
        who = rd8(loot_marks_or_member_checked);
    } while (who < MEMBERS);
}

/* Takes one off every countdown that runs, and marks those that reach 0. */
static void count_down(void)
{
    u16 place, at;
    u8 mark, left;

    wr16(countdown_or_order_fighter, 0);
    wr16(countdown_or_order_place, 0);
    do {
        at = rd16(countdown_or_order_place);
        mark = rd8(state_timer_marks + at);
        if (mark != 0 && !(mark & RAN_OUT)) {
            place = rd8(countdown_or_order_fighter);
            if (rd8(state_timer_marks + place) != 0) {
                at = place;
                left = (u8)(rd8(state_countdowns + at) - 1);
                wr8(state_countdowns + at, left);
            } else {
                at = rd16(countdown_or_order_place);
                left = rd8(state_countdowns + at);
                if (left != 0) {
                    left--;
                    wr8(state_countdowns + at, left);
                }
            }
            if (left == 0) {
                set8(state_timer_marks + at, RAN_OUT);
            }
        }
        inc8(countdown_or_order_fighter);
        if (rd8(countdown_or_order_fighter) >= FIGHTERS) {
            wr8(countdown_or_order_fighter, 0);
        }
        at = (u16)(rd16(countdown_or_order_place) + 1);
        wr16(countdown_or_order_place, at);
    } while (at < COUNTDOWNS);
}

/* Lets each timer look on from where it stopped for a fighter whose countdown ran out, one fighter a round.
   */
static void find_timers_that_ran_out(void)
{
    u16 timer, place, bits;
    u8 next;

    wr16(battle_work_first, 0);
    wr16(timer_bit, FIRST_TIMER_BIT);
    do {
        for (;;) {
            timer = rd16(battle_work_first);
            next = rd8(timer_next_fighter + timer);
            wr16(battle_work_fighter, rd8(fighter_order_drawn + next));
            timer = rd16(battle_work_first);
            place = rd16(timer_mark_places + (u16)(timer << 1));
            place += rd16(battle_work_fighter);
            if (rd8(battle_work_first + place) & RAN_OUT) {
                bits = rd16(timers_run_out);
                bits |= rd16(timer_bit);
                wr16(timers_run_out, bits);
                timer = rd16(battle_work_first);
                inc8(timer_next_fighter + timer);
                break;
            }
            timer = rd16(battle_work_first);
            if (inc8(timer_next_fighter + timer) >= FIGHTERS) {
                wr8(timer_next_fighter + timer, 0);
                break;
            }
        }
        inc8(battle_work_first);
        wr16(timer_bit, rd16(timer_bit) >> 1);
    } while (rd8(battle_work_first) < TIMERS);
}

/* Does what is due for each timer that found somebody. */
static void serve_timers(void)
{
    u16 timer, bit;

    wr16(timer_bit, FIRST_TIMER_BIT);
    for (timer = 0; timer < TIMERS; timer++) {
        bit = rd16(timer_bit);
        if (bit & rd16(timers_run_out)) {
            BattleTimerDue((u16)(timer << 1));
        }
        wr16(timer_bit, rd16(timer_bit) >> 1);
    }
}

/* The timers' share of a frame. The search and the service come every other frame. */
static void run_timers(void)
{
    enum { ODD_FRAME = 1 };
    u16 i;

    count_down();
    for (i = 0; i < MEMBERS; i++) {
        wr8(gauge_wait_shown + i, rd8(turn_waits + i));
    }
    if (rd8(battle_frame_counter) & ODD_FRAME) {
        find_timers_that_ran_out();
    }
    if (rd8(battle_frame_counter) & ODD_FRAME) {
        serve_timers();
    }
}

/* The test switch: a button of the second controller beats all enemies at once. */
static bool test_button_held(void)
{
    enum { BUTTON = 0x20 };

    if (rd8(test_button_switch) == 0) {
        return false;
    }
    return (rd8(JOY2H) & BUTTON) != 0;
}

static void beat_all_enemies(void)
{
    u16 i;
    struct r_a16_c r;

    wr8(battle_result, 0);
    for (i = 0; i < ENEMIES * RECORD_SIZE; i += RECORD_SIZE) {
        wr8(enemy_states_fallen + i, 0x80);
        wr16(enemy_hit_points + i, 0);
    }
    for (i = 0; i < ENEMIES; i++) {
        if (rd8(who_stands + 3 + i) != NONE) {
            wr8(enemy_falls + i, 1);
            wr8(who_stands + 3 + i, NONE);
        }
    }
    wr8(turn_actor, 0);
    BattleWeaponChangeSkipped();
    inc8(turn_actor);
    BattleWeaponChangeSkipped();
    inc8(turn_actor);
    BattleWeaponChangeSkipped();
    r = BattleClearEnemyMarks();
    BattleGfxServiceEntry(W(HI(r.a), DISPLAY_FALL));
}

/* Runs frames until the battle ends, and says how; the carry is what the end's last step left. */
static enum ending run_battle(bool *carry)
{
    bool settled;

    do {
        inc8(battle_frame_counter);
        wr8(attack_step_number, 0);
        BattleGfxServiceEntry(DISPLAY_FRAME);
        BattleClearResults();
        settled = BattleUpdateWhoStands();
        if (rd8(party_all_down) != 0) {
            *carry = show_defeat(settled);
            return LOST_OR_GONE;
        }
        if (!enemies_left()) {
            *carry = show_victory();
            return WON;
        }
        update_fighters();
        if (rd8(battle_waits) != 0) {
            close_menus_only();
        } else {
            if (!(rd8(battle_setup_flags) & DEMONSTRATION) && rd8(escape_effort) != 0) {
                *carry = show_flight();
                return LOST_OR_GONE;
            }
            if (rd16(timers_held) != 0) {
                BattleTimerTurn();
            } else {
                run_timers();
            }
        }
        if (test_button_held()) {
            beat_all_enemies();
            return WON_AT_ONCE;
        }
    } while (!(rd8(battle_setup_flags) & DEMONSTRATION));
    *carry = BattleMarkEnemiesMet();
    return WON;
}

/* Each member's most HP go back to what they were before the battle. */
static void restore_most_points(void)
{
    wr16(fighter_max_hp, rd16(usual_most_hit_points));
    wr16(second_member_most_hit_points, rd16(usual_most_hit_points + 2));
    wr16(third_member_most_hit_points, rd16(usual_most_hit_points + 4));
}

/* What is won: money, experience, the messages about it, and up to six items. */
static void give_rewards(void)
{
    enum { ITEMS = 6, GOT_ITEM = 0x20, GOT_MONEY = 0x40 };
    u16 a = rd8(battle_without_spoils);
    u8 item;

    if (LO(a) == 0) {
        BattleExperienceToMoney();
        BattleAddMoney(rd16(spoils_money));
        set8(spoils_to_tell, GOT_MONEY);
        a = BattleShareRewards();
    }
    BattleLiftTheFallen(BattleTellSpoils(a));
    BattleKeepPartyRecords();
    BattleKeepItems();
    wr16(battle_work_fifth, 0);
    do {
        item = rd8(spoils_items + rd16(battle_work_fifth));
        if (item != 0) {
            BattleAddItem(item);
            set8(spoils_to_tell, GOT_ITEM);
        }
        inc8(battle_work_fifth);
    } while (rd8(battle_work_fifth) < ITEMS);
}

/*
 * @routine C1:8006 BattleMain
 * WHAT IT DOES: Runs a whole battle, from the setting up to the return to the field.
 * HOW: The fighters' records and the display are set up, and the order in which the timers go through the
 * fighters and the order of the enemies are drawn at random. Then, a frame at a time: the display's work,
 * who still stands, the fighters' marks, and the timers. A countdown that reaches 0 is marked, and every
 * other frame each of the 13 timers looks for a marked fighter and does what is due; the last timer is the
 * one for the turns. The battle ends when the whole party is out, no enemy is left, or the party got away.
 * A won battle gives money, experience and items, unless a byte the battle was started with says no. In the
 * demonstration battle, bit 5 of the battle's switches, the loop goes round once only. A byte at the end of
 * the ROM bank, 0 in the game as sold, would let a button of the second controller win at once. While the
 * first timer of a fighter runs, each of his other countdowns takes its step off that first one instead of
 * its own.
 * WAITS: a frame each time round, through the display.
 * Entry: the enemies' formation and the party are set up. Exit: the result in work RAM, 1 for a lost
 * battle, and the party's records, money and items as the battle left them.
 */
void BattleMain(void)
{
    bool carry = false;
    enum ending ending;

    prepare_battle();
    ending = run_battle(&carry);
    if (ending == WON) {
        restore_most_points();
        if (!(rd8(battle_setup_flags) & DEMONSTRATION)) {
            give_rewards();
            ending = WON_AT_ONCE;
        }
    }
    if (ending != WON_AT_ONCE) {
        restore_most_points();
        carry = BattleEndPartyStates(carry).c;
        BattleLiftTheFallen(carry);
        BattleKeepPartyRecords();
    }
    wr8(draw_place_between_battles, rd8(draw_place));
    wr8(fighter_weapon, rd8(party_equipment));
    wr8(second_member_weapon, rd8(party_equipment + 5));
    wr8(third_member_weapon, rd8(party_equipment + 10));
    BattleGfxLeaveEntry(BattleNoteEnemyMarks());
}
