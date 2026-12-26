/* A party member's turn: the order given in the menu is taken, carried out, and forgotten again. */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, FIGHTERS = 11, MENU_ENTRY = 7, NOBODY = 0x0F };

/* The kinds of action the display knows ($AE92). */
enum { SHOW_ATTACK = 1, SHOW_TECH = 2, SHOW_ITEM = 3 };

/* Bits of an order's second byte. */
enum { ORDER_ATTACK = 0x80, ORDER_ITEM = 0x40, ORDER_TECH = 0x20, ORDER_WITHDRAWN = 0x10 };

enum { FIRST_USABLE_ITEM = 0xBC };

/* Where a member's order lies. */
static u16 order_of(u8 who)
{
    return rd16(member_order_places + (u8)(who << 1));
}

/*
 * Finds the next member whose menu entry has an order, from the one after the last on. Goes round until there
 * is one.
 */
static void next_member(void)
{
    enum { ORDER_GIVEN = 0x40 };
    static const u32 entries[3] = { member_menu_entries, member_menu_entries + 7, member_menu_entries + 14 };
    u8 who = rd8(turn_actor);

    if (who > 2) {
        who = 2;
    }
    while (!(rd8(entries[who]) & ORDER_GIVEN)) {
        who = who == 2 ? 0 : (u8)(who + 1);
    }
    wr8(turn_actor, who);
    clear8(entries[who], ORDER_GIVEN);
}

/* Marks the member and the partners his menu entry names. */
static void mark_who_takes_part(void)
{
    u8 who, entry, partner;

    wr8(members_to_withdraw, 0);
    wr8(members_to_withdraw + 1, 0);
    wr8(members_to_withdraw + 2, 0);
    who = rd8(turn_actor);
    wr8(last_member_to_act, who);
    inc8(members_to_withdraw + who);
    entry = (u8)(rd8(turn_actor) << 3);
    entry = (u8)(entry - rd8(turn_actor));
    partner = rd8(member_menu_entries + 5 + entry);
    wr8(area_shape_or_attack, partner);
    partner &= 0x0F;
    if (partner != NOBODY) {
        wr8(members_to_withdraw + partner, 1);
    }
    partner = rd8(area_shape_or_attack) >> 4;
    if (partner != NOBODY) {
        wr8(members_to_withdraw + partner, 1);
    }
}

/* Whether anybody of those marked cannot act. */
static bool somebody_cannot_act(void)
{
    static const u32 marks[3] = { members_to_withdraw, members_to_withdraw + 1, members_to_withdraw + 2 };
    u16 a = 0;
    u8 who;

    for (who = 0; who < 3; who++) {
        a = W(HI(a), rd8(marks[who]));
        if (LO(a) != 0) {
            a = BattleCanTakePart(W(HI(a), who));
            a = W(HI(a), rd8(fighter_cannot_act));
            if (LO(a) != 0) {
                return true;
            }
        }
    }
    return false;
}

/* The order was taken back meanwhile: a leftover of clearing up, which does nothing now. */
static void drop_if_withdrawn(void)
{
    u16 order = rd16(battle_work_item);

    if (rd8(figure_page_byte + order) & ORDER_WITHDRAWN) {
        BattleWeaponChangeSkipped();
    }
}

/* Copies the targets found into the display's list and makes the bits of them. */
static void order_targets(void)
{
    struct r_a16_c r;
    u16 i = 0;
    u8 who;

    wr8(chosen_count, 0);
    for (;;) {
        who = rd8(turn_targets + i);
        if (who == NONE) {
            break;
        }
        wr8(chosen_targets + i, who);
        i++;
        inc8(chosen_count);
        who = rd8(chosen_count);
        if (who == rd8(targets_left)) {
            break;
        }
    }
    r = BattleOrderMainTarget(true);
    BattleOrderOtherTargets(r.c);
}

/* If the first target is an enemy, its answer to being struck is due. */
static void let_enemy_answer(void)
{
    if (rd8(chosen_targets) >= FIRST_ENEMY) {
        wr8(answers_due, 1);
    }
}

/* The plain attack. */
static void do_attack(void)
{
    u16 order;

    drop_if_withdrawn();
    order = rd16(battle_work_item);
    wr8(turn_targets, rd8(battle_work_fighter + 1 + order));
    BattleEndMemberTurn(BattleMemberAttack());
}

/* The use of an item: `order` is where the order lies. */
static void do_item(void)
{
    u16 i, order, a;
    u8 v;
    bool c;

    for (i = 0; i < FIGHTERS; i++) {
        wr8(turn_targets + i, NONE);
    }
    wr16(battle_work_fourth, 0);
    clear8(attack_marks, 0x02);
    wr8(targets_left, 1);
    order = rd16(battle_work_item);
    wr8(turn_targets, rd8(battle_work_fighter + 1 + order));
    v = rd8(battle_work_item + order);
    c = v >= FIRST_USABLE_ITEM;
    v = (u8)(v - FIRST_USABLE_ITEM);
    wr8(turn_action, v);
    wr8(action_number, v);
    order = rd16(battle_work_item);
    wr8(chosen_target, rd8(battle_work_fighter + 1 + order));
    BattleChooseActionTargets(c);
    if (rd8(action_failed) == 0) {
        wr8(action_order_start, 0);
        wr8(action_attack_look, 0);
        v = rd8(tech_characters);
        wr8(action_actor, rd8(member_place_of + v));
        wr8(action_kind, SHOW_ITEM);
        order = rd16(battle_work_item);
        v = rd8(battle_work_item + order);
        wr8(battle_work_first, v);
        wr8(action_number, v);
        order_targets();
        a = BattleItemEffect();
        wr8(action_actor, rd8(turn_actor));
        wr8(action_kind, SHOW_ITEM);
        wr8(action_number, (u8)(rd8(turn_action) + FIRST_USABLE_ITEM));
        wr8(action_attack_look, 0);
        BattleShowActionAndSettle(a);
        BattleClearShownResults();
    }
    let_enemy_answer();
    drop_if_withdrawn();
    BattleEndMemberTurn(0);
}

/* Takes the MP of a tech from everybody who takes part, and shows it. `r` is A and carry as they are. */
static struct r_a16_c pay_and_show(struct r_a16_c r)
{
    u16 cost;

    cost = BattleTechCostFirst(rd8(turn_action), r.c);
    r = BattlePayMp(W(HI(cost), rd8(tech_characters)), (u8)cost);
    cost = BattleTechCostSecond(W(HI(r.a), rd8(turn_action)), r.c);
    r = BattlePayMp(W(HI(cost), rd8(tech_characters + 1)), (u8)cost);
    cost = BattleTechCostThird(W(HI(r.a), rd8(turn_action)), r.c);
    r = BattlePayMp(W(HI(cost), rd8(tech_characters + 2)), (u8)cost);
    return BattleShowActionAndSettle(r.a);
}

/* The use of a tech, alone or shared. */
static void do_tech(void)
{
    enum { ON_ENEMY = 1, ON_MEMBER = 3 };
    u16 order;
    struct r_a16_c r;
    u8 v;

    drop_if_withdrawn();
    order = rd16(battle_work_item);
    v = rd8(battle_work_fighter + order);
    if (v != ON_ENEMY && v != ON_MEMBER) {
        BattleEndMemberTurn(0);
        return;
    }
    clear8(attack_marks, 0x02);
    wr8(targets_left, 1);
    wr8(turn_targets, rd8(battle_work_fighter + 1 + order));
    wr8(turn_action, rd8(battle_work_item + order));
    order = rd16(battle_work_item);
    wr8(chosen_target, rd8(battle_work_fighter + 1 + order));
    BattleChooseActionTargets(true);
    if (rd8(action_failed) == 0) {
        wr8(action_order_start, 0);
        wr8(action_attack_look, 0);
        v = rd8(tech_characters);
        wr8(action_actor, rd8(member_place_of + v));
        wr8(action_kind, SHOW_TECH);
        order = rd16(battle_work_item);
        wr8(action_number, rd8(battle_work_item + order));
        order_targets();
        r = BattleTechEffect();
        if (rd8(action_failed) == 0 && rd8(tech_cannot_be_used) == 0) {
            order = W(HI(r.a), rd8(tech_characters));
            wr8(action_actor, rd8(member_place_of + order));
            wr8(action_kind, SHOW_TECH);
            wr8(action_number, rd8(turn_action));
            r = pay_and_show(r);
            v = rd8(theft_outcome);
            if (v == NONE) {
                BattleGfxMessageEntry(W(HI(r.a), 0x0D));
            } else if (v != 0 && !(v & 0x80)) {
                wr8(message_value, rd8(battle_work_item));
                BattleGfxMessageEntry(W(HI(r.a), 0x03));
                v = rd8(turn_actor);
                wr8(stolen_item_shown + v, 1);
            }
            let_enemy_answer();
            BattleClearShownResults();
        }
    }
    BattleRestartGaugesAfterTech();
    BattleForgetOrder();
}

/*
 * @routine C1:B967 BattleMemberTurn
 * WHAT IT DOES: Carries out the next order a party member was given: attack, item or tech.
 * HOW: The members are asked in turn, beginning with the one after the last who acted; if nobody has an order
 * the search never ends, but the caller comes here only when somebody has. If the member or a partner cannot
 * act, the orders of all of them are taken back. Else bit 7 of the order means attack, bit 6 item, bit 5
 * tech; an order with none of them, or one taken back, ends the turn at once.
 * WAITS: until the action has been shown.
 * Entry: the menu entries and orders. Exit: nothing.
 */
void BattleMemberTurn(void)
{
    u16 order;
    u8 kind;

    wr8(member_turn_runs, 1);
    next_member();
    mark_who_takes_part();
    if (somebody_cannot_act()) {
        BattlePartnersActed();
        BattleMemberTurnOver();
        return;
    }
    wr16(battle_work_first, 0);
    wr8(turn_cleared_byte, 0);
    order = order_of(rd8(turn_actor));
    wr16(battle_work_item, order);
    kind = rd8(figure_page_byte + order);
    wr8(member_order_kind, kind);
    if (kind & ORDER_ATTACK) {
        do_attack();
    } else if (kind & ORDER_ITEM) {
        do_item();
    } else if (kind & ORDER_TECH) {
        do_tech();
    } else if (kind & ORDER_WITHDRAWN) {
        BattleWeaponChangeSkipped();
    } else {
        BattleEndMemberTurn(0);
    }
}

/*
 * @routine C1:BC60 BattleWeaponChangeSkipped
 * WHAT IT DOES: Nothing now: it goes past a routine that let a member change weapons in battle.
 * HOW: A jump to that routine's end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleWeaponChangeSkipped(void)
{
    BattleWeaponChangeEnd();
}

/*
 * @routine C1:BC62 BattleWeaponChange
 * WHAT IT DOES: Puts another weapon into a member's hand in battle and works his figures out anew. Nothing is
 * known to reach it.
 * HOW: The weapon comes from the battle's short list, 5 bytes for each member. If it is a new one, the last
 * of that kind leaves the bag, the equipment's effect is worked out, and the weapon's five bytes are copied
 * to the record.
 * WAITS: no.
 * Entry: the member; A's high byte goes into the index. Exit: nothing.
 */
void BattleWeaponChange(u16 a)
{
    enum { WEAPON_IN_RECORD = 0x29, WEAPON_DATA = 0x43, WEAPON_BYTES = 5, STEP = 4, BAG = 0x100 };
    u16 who = W(HI(a), rd8(turn_actor)), record, at;
    u8 weapon;

    wr16(battle_work_second, rd16(fighter_record_places + (u16)(who << 1)));
    wr16(battle_factor_or_dividend, rd8(turn_actor));
    wr16(battle_factor_or_divisor, 5);
    a = BattleMultiply((who & 0x8000) != 0).a;
    at = rd16(battle_product_or_quotient);
    weapon = rd8(party_equipment + at);
    record = rd16(battle_work_second);
    if (weapon == rd8(record_weapon + record)) {
        BattleWeaponChangeEnd();
        return;
    }
    wr8(record_weapon + record, weapon);
    for (at = 0; at < BAG; at++) {
        if (weapon == rd8(bag_items + at)) {
            if (rd8(bag_counts + at) < 2) {
                wr8(bag_counts + at, 0);
                wr8(bag_items + at, 0);
            }
            break;
        }
    }
    wr16(battle_work_fighter, W(HI(a), rd8(turn_actor)));
    BattleSetUpMemberFigures();
    wr16(battle_kept_number, rd16(battle_work_item));
    wr16(battle_work_item, 0);
    wr16(battle_work_second, 0);
    wr16(battle_work_third, 0);
    wr16(battle_work_fourth, 0);
    wr8(battle_work_item, WEAPON_IN_RECORD);
    wr8(battle_work_second, WEAPON_DATA);
    wr8(battle_work_third, WEAPON_BYTES);
    wr8(battle_work_fourth, STEP);
    BattleCopyPieceData();
    BattleListWeapons();
    wr16(battle_work_item, rd16(battle_kept_number));
    BattleWeaponChangeEnd();
}

/*
 * @routine C1:BCE0 BattleWeaponChangeEnd
 * WHAT IT DOES: Nothing: the end of the weapon change.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleWeaponChangeEnd(void)
{
}

/*
 * @routine C1:BCE1 BattleEndMemberTurn
 * WHAT IT DOES: Ends a member's turn: his gauge starts again and his order is forgotten.
 * HOW: The wait is his usual one, changed by the states of speed. If his gauge was not standing still it runs
 * again.
 * WAITS: no.
 * Entry: the member; A's high byte goes into the index. Exit: nothing.
 */
void BattleEndMemberTurn(u16 a)
{
    u16 who = W(HI(a), rd8(turn_actor));

    wr8(turn_waits + who, rd8(usual_turn_waits + who));
    BattleSpeedStatesOnWait(who);
    if (rd8(turn_clock_marks + who) != 0) {
        wr8(turn_clock_marks + who, 1);
    }
    BattleForgetOrder();
}

/*
 * @routine C1:BCF8 BattleForgetOrder
 * WHAT IT DOES: Clears the order that was carried out, and those of the partners bound to it.
 * HOW: The partners stand in the halves of one byte of the order; their orders lose their kind and their own
 * partners.
 * WAITS: no.
 * Entry: the member whose turn it was. Exit: nothing.
 */
void BattleForgetOrder(void)
{
    u8 who = rd8(last_member_to_act), partners;
    u16 order;

    wr8(turn_actor, who);
    order = order_of(who);
    wr8(figure_page_byte + order, 0);
    wr8(battle_work_fighter + order, 0);
    wr8(battle_work_fighter + 1 + order, 0);
    wr8(battle_work_item + order, 0);
    partners = rd8(saved_most_hit_points + order);
    if (partners != NONE) {
        wr8(battle_factor_or_dividend, partners);
        order = order_of(partners & 0x0F);
        wr8(figure_page_byte + order, 0);
        wr8(saved_most_hit_points + order, NONE);
        partners = rd8(battle_factor_or_dividend) >> 4;
        if (partners != NOBODY) {
            order = order_of(partners);
            wr8(figure_page_byte + order, 0);
            wr8(saved_most_hit_points + order, NONE);
        }
    }
    order = order_of(rd8(turn_actor));
    wr8(saved_most_hit_points + order, NONE);
    BattleMemberTurnOver();
}

/*
 * @routine C1:BD6B BattleMemberTurnOver
 * WHAT IT DOES: Says that no member's turn is running any more.
 * HOW: Clears the mark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMemberTurnOver(void)
{
    wr8(member_turn_runs, 0);
}

/*
 * @routine C1:BF46 BattleItemEffect
 * WHAT IT DOES: Works out what a used item does.
 * HOW: The first of the item's 4 bytes tells: bit 7 heals, bit 2 heals and takes states away, bit 6 gives a
 * state.
 * WAITS: no.
 * Entry: the item, counted from the first usable one. Exit: A's high byte 0.
 */
u16 BattleItemEffect(void)
{
    enum { HEALS = 0x80, CURES = 0x04, GIVES_STATE = 0x40, EFFECT_TABLE = 0x05CC };
    u16 at = (u8)(rd8(turn_action) << 2);
    u8 kind;

    wr16(battle_work_first, (u16)(at + EFFECT_TABLE));
    at = rd16(battle_work_first);
    kind = rd8(battle_data_bank + at);
    if (kind & HEALS) {
        return BattleItemHeal(false).a;
    }
    if (kind & CURES) {
        return BattleItemCure(false).a;
    }
    if (kind & GIVES_STATE) {
        return BattleItemState(false).a;
    }
    return kind;
}

/*
 * @routine C1:BF79 BattleTechEffect
 * WHAT IT DOES: Works out what a member's tech or attack does.
 * HOW: Clears the failure mark and goes through the tech's steps.
 * WAITS: no.
 * Entry: the tech and its targets. Exit: A's high byte and carry as the steps left them.
 */
struct r_a16_c BattleTechEffect(void)
{
    wr8(action_failed, 0);
    return BattleMemberTechnique();
}

/*
 * @routine C1:BF81 BattleLoadStep17
 * WHAT IT DOES: Loads the figures of an action's step, 17 bytes. Nothing is known to reach it: the steps in
 * use have 12 bytes, so this seems left over from another layout of the table.
 * HOW: The number times 17 is the place in the table.
 * WAITS: no.
 * Entry: the step's number. Exit: nothing.
 */
void BattleLoadStep17(void)
{
    enum { STEP_BYTES = 17 };
    u16 from = rd8(turn_action), i;

    wr16(battle_work_table, from);
    from = (u16)((from << 4) + rd16(battle_work_table));
    for (i = 0; i < STEP_BYTES; i++) {
        wr8(attack_step + i, rd8(attack_step_records + from));
        from++;
    }
}

/*
 * @routine C1:BFA4 BattleShowAction
 * WHAT IT DOES: Plays the action that stands in the order for the display.
 * HOW: The display's service 4.
 * WAITS: until the picture of the action is over.
 * Entry: the order; A's high byte goes on. Exit: nothing.
 */
void BattleShowAction(u16 a)
{
    enum { SERVICE_SHOW_ACTION = 4 };

    BattleGfxServiceEntry(W(HI(a), SERVICE_SHOW_ACTION));
}

/*
 * @routine C1:BFAA BattleMemberAttack
 * WHAT IT DOES: A member's plain attack: orders the picture, works out the damage and shows it.
 * HOW: The attack counts as a tech whose number depends on the character. A member who no longer stands does
 * nothing. If an enemy was struck its answer is due.
 * WAITS: until the attack has been shown.
 * Entry: the member and the target. Exit: A's high byte as the last call left it.
 */
u16 BattleMemberAttack(void)
{
    struct r_a16_c r;
    u16 a, who;
    u8 v;

    set8(attack_marks, 0x02);
    wr8(action_number, 0);
    wr8(action_attack_look, 0);
    wr8(action_main_target, 0);
    wr8(action_main_target + 1, 0);
    wr8(action_all_targets, 0);
    wr8(action_all_targets + 1, 0);
    wr8(action_look_mark, 0);
    wr8(action_partners, NONE);
    wr8(action_partners + 1, NONE);
    wr8(action_order_start, 0);
    wr8(action_actor, rd8(turn_actor));
    wr8(action_kind, SHOW_ATTACK);
    wr8(chosen_targets, rd8(turn_targets));
    wr8(targets_left, 1);
    wr8(chosen_count, 1);
    a = BattleOrderMainTarget(false).a;
    wr8(action_attack_look, LO(a));
    who = W(HI(a), rd8(turn_actor));
    v = rd8(who_stands + who);
    if (v != NONE) {
        wr8(turn_action, rd8(plain_attack_tech + W(HI(a), v)));
        r = BattleTechEffect();
        a = r.a;
        if (rd8(action_failed) == 0) {
            r = BattleShowActionAndSettle(W(HI(a), 0));
            let_enemy_answer();
            a = BattleClearShownResults();
        }
    }
    v = rd8(attack_marks) & 0xFD;
    wr8(attack_marks, v);
    return W(HI(a), v);
}
