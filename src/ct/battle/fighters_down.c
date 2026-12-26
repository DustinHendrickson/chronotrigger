/* Who still stands in a battle, who has just fallen, and what the display hears of it. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, ENEMIES = 8, FIGHTERS = 11, DOWN = 0x80, COLUMNS_A_FIGHTER = 12 };

enum { SERVICE_FALL = 6 };

/*
 * @routine C1:B223 BattleUpdateWhoStands
 * WHAT IT DOES: Goes through all fighters, takes those out of the battle who are down, and sees whether the
 * whole party is.
 * HOW: An enemy whose follower number points at one who is gone has its running script and its delay broken
 * off. If no party member is left, the mark for a lost battle is set.
 * WAITS: only if a member comes back by himself, for the display.
 * Entry: nothing. Exit: the carry of the last compare: false if the second or third member is the first who
 * stands.
 */
bool BattleUpdateWhoStands(void)
{
    u16 who, other;

    wr8(fighter_checked_or_character_bits, 0);
    do {
        who = rd8(fighter_checked_or_character_bits);
        BattleUpdateFighterStands((u16)(who << 7), who);
        who = rd8(fighter_checked_or_character_bits);
        if (rd8(who_stands + who) == NONE && who >= MEMBERS) {
            other = rd8(enemy_leader_by_fighter + who);
            if (rd8(who_stands + other) == NONE) {
                wr8(enemy_script_break_by_fighter + who, NONE);
                wr8(member_tech_news + who, 0);
            }
        }
        inc8(fighter_checked_or_character_bits);
    } while (rd8(fighter_checked_or_character_bits) < FIGHTERS);
    for (who = 0; who < MEMBERS; who++) {
        if (!(rd8(who_stands + who) & 0x80)) {
            return who == 0;
        }
    }
    wr8(party_all_down, 1);
    return true;
}

/* A member with the state that brings him back once: shows it and gives five times his magic power as HP. */
static void come_back(u16 record, u16 who)
{
    struct r_a16_c r;
    u16 at;

    wr8(battle_factor_or_dividend, rd8(fighter_magic_power + record));
    wr8(record_weapon, 0);
    wr8(battle_factor_or_divisor, 5);
    wr8(record_experience_wanted, 0);
    BattleMultiply(false);
    wr8(points_in_hand, rd8(battle_product_or_quotient));
    wr8(points_in_hand + 1, rd8(battle_product_or_quotient + 1));
    wr8(struck_fighter, (u8)who);
    r = BattleTargetSlot();
    record = rd16(points_in_hand);
    at = rd16(battle_work_table);
    wr16(shown_points + at, record);
    at = rd16(battle_work_table);
    wr8(shown_points + 2 + at, 1);
    wr8(attack_step_number, 0);
    wr8(points_kind, 0x80);
    BattleEnterResult((u8)who, r.c);
    wr8(action_actor, 0);
    wr8(action_kind, 2);
    wr8(action_number, 0x7A);
    wr8(action_attack_look, 0);
    wr8(chosen_targets, rd8(struck_fighter));
    r = BattleOrderMainTarget(false);
    BattleShowActionAndSettle(r.a);
    who = rd8(struck_fighter);
    wr8(message_number, rd8(who_takes_part + who));
    BattleGfxMessageEntry(9);
    BattleClearShownResults();
    wr8(party_all_down, 0);
}

/*
 * @routine C1:B279 BattleUpdateFighterStands
 * WHAT IT DOES: Settles whether one fighter stands, and clears away one who has no HP left.
 * HOW: One who falls loses all states and the near death mark, leaves the list, and the gauge stops. A
 * member's waiting order is given up; with bit 7 of the first equipment state he comes back at once, for that
 * once, else the wait starts anew. An enemy is marked for its fall to be shown, unless that was done or its
 * place is empty.
 * WAITS: when a member comes back, until the display has shown it.
 * Entry: x the fighter's number times 128, y the number. Exit: nothing.
 */
void BattleUpdateFighterStands(u16 x, u16 y)
{
    u16 order;
    u8 v;

    if (rd8(who_takes_part + y) == NONE) {
        return;
    }
    wr8(fighter_down_state + x, rd8(fighter_down_state + x) & 0x7F);
    wr8(who_stands + y, rd8(who_takes_part + y));
    wr8(party_all_down, 0);
    set8(turn_clock_marks + y, 0x01);
    if (y < MEMBERS || !(rd8(fighter_place_flags + y) & 0x80)) {
        if (rd16(fighter_hp + x) != 0) {
            return;
        }
        wr8(fighter_down_state + x, DOWN);
    }
    wr8(turn_clock_marks + y, 0);
    wr8(who_stands + y, NONE);
    wr8(fighter_ailments + x, 0);
    wr8(fighter_third_states + x, 0);
    wr8(fighter_help_states + x, 0);
    wr8(fighter_barrier_states + x, 0);
    clear8(fighter_marks + x, 0x01);
    if (y >= MEMBERS) {
        if (rd8(enemy_gone_by_fighter + y) != 0) {
            return;
        }
        if (rd8(fighter_place_flags + y) & 0x80) {
            return;
        }
        wr8(enemy_falls_by_fighter + y, 1);
        wr8(any_enemy_falls, 1);
        return;
    }
    order = rd16(member_order_places + (u8)(y << 1));
    wr16(battle_work_item, order);
    order = rd16(battle_work_item);
    if (rd8(figure_page_byte + order) & 0x10) {
        wr8(turn_actor, (u8)y);
        BattleWeaponChangeSkipped();
        order = rd16(battle_work_item);
        clear8(figure_page_byte + order, 0x10);
    }
    v = rd8(fighter_guards_fallen + x);
    if (v & 0x80) {
        wr8(fighter_guards_fallen + x, v & 0x7F);
        come_back(x, y);
        return;
    }
    v = rd8(usual_turn_waits + y);
    wr8(gauge_length_shown + y, v);
    wr8(gauge_wait_shown + y, v);
    wr8(turn_waits + y, v);
}

/*
 * @routine C1:B3BB BattleClearEnemyMarks
 * WHAT IT DOES: Takes all marks but one off the eight enemies' display entries at the battle's end.
 * HOW: Keeps bit 6 of the first of each entry's 12 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte 0, carry set.
 */
struct r_a16_c BattleClearEnemyMarks(void)
{
    struct r_a16_c r;
    u16 i, entry = 0;

    for (i = 0; i < ENEMIES; i++) {
        wr8(battle_formation + 2 + entry, rd8(battle_formation + 2 + entry) & 0x40);
        entry = (u8)(entry + COLUMNS_A_FIGHTER);
    }
    r.a = entry;
    r.c = true;
    return r;
}

/*
 * @routine C1:B3D2 BattleMarkEnemiesMet
 * WHAT IT DOES: Sets the mark of every enemy place that was filled in this battle.
 * HOW: Bit 6 of the first of each entry's 12 bytes, and nothing else; places with bit 7 of their flags are
 * left.
 * WAITS: no.
 * Entry: nothing. Exit: the carry set.
 */
bool BattleMarkEnemiesMet(void)
{
    u16 i, entry = 0;

    for (i = 0; i < ENEMIES; i++) {
        if (rd8(who_takes_part + 3 + i) != NONE && !(rd8(enemy_place_flags + i) & 0x80)) {
            wr8(battle_formation + 2 + entry, (rd8(battle_formation + 2 + entry) & 0x40) | 0x40);
        }
        entry = (u8)(entry + COLUMNS_A_FIGHTER);
    }
    return true;
}

/*
 * @routine C1:B762 BattleClearFallenEnemies
 * WHAT IT DOES: Shows those enemies fall who were struck down, except the kinds whose script has its own way
 * to go.
 * HOW: The marks for falls are put aside. Of the fighters struck, an enemy who is gone but whose fall was not
 * shown is marked, unless its script for being struck starts with action 20. When all are looked at the
 * display's service shows them, and the marks put aside come back.
 * WAITS: as long as the display's service does.
 * Entry: the list of fighters struck. Exit: nothing.
 */
void BattleClearFallenEnemies(void)
{
    enum { ACTION_OWN_END = 0x20 };
    u16 i, who, a = 0;
    u8 v;

    for (i = 0; i < ENEMIES; i++) {
        wr8(kept_enemy_fall_marks + i, rd8(enemy_falls + i));
        wr8(enemy_falls + i, 0);
    }
    wr8(any_enemy_falls, 0);
    wr8(struck_place, 0);
    do {
        i = W(HI(a), rd8(struck_place));
        v = rd8(fighters_struck + i);
        if (v >= MEMBERS && v != NONE) {
            who = W(HI(a), v);
            wr16(battle_work_fifth, who);
            if (rd8(enemy_gone_by_fighter + who) == 0 && rd8(who_stands + who) == NONE
                && !(rd8(fighter_place_flags + who) & 0x80)) {
                a = BattleScriptStartOfTurnPart(W(HI(a), rd8(who_takes_part + who)));
                i = rd16(script_place);
                if (rd8(battle_data_bank + i) != ACTION_OWN_END) {
                    who = rd16(battle_work_fifth);
                    wr8(enemy_falls_by_fighter + who, 1);
                    wr8(enemy_gone_by_fighter + who, 1);
                    wr8(any_enemy_falls, 1);
                    wr8(kept_fall_mark_by_fighter + who, 0);
                }
            }
        }
        inc8(struck_place);
    } while (rd8(struck_place) < ENEMIES);
    if (rd8(any_enemy_falls) != 0 && !(rd8(battle_setup_flags) & 0x20)) {
        BattleGfxServiceEntry(W(HI(a), SERVICE_FALL));
    }
    wr8(any_enemy_falls, 0);
    for (i = 0; i < ENEMIES; i++) {
        v = rd8(kept_enemy_fall_marks + i);
        wr8(enemy_falls + i, v);
        v |= rd8(any_enemy_falls);
        wr8(any_enemy_falls, v);
    }
}
