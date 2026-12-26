/*
 * Whom a tech, attack or item strikes: from the target chosen to the full list, by the action's kind of
 * reach.
 */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, FIGHTERS = 11, DOWN = 0x80 };

/* What the list still needs once it is made ($3A). */
enum {
    FROM_CHOSEN = 0, WHOLE_SIDE = 1, FROM_CHOSEN_BY_PLACE = 2,
    BY_PLACE = 3, AND_CHOSEN = 4, KEEP_ALL = 5
};

/* A fighter's number as the offset of the record; A's high byte makes the low bits. */
static u16 record_of(u16 a)
{
    return W(LO(a), HI(a)) >> 1;
}

/* Whether a state keeps a fighter from acting, being down aside. */
static bool held_by_state(u16 record)
{
    u8 v;

    if (rd8(fighter_ailments + record) & 0x86) {
        return true;
    }
    if (rd8(fighter_third_states + record) & 0x18) {
        return true;
    }
    v = rd8(fighter_barrier_states + record);
    v |= rd8(fighter_gear_barriers + record);
    return (v & 0x80) != 0;
}

static bool cannot_act(u16 record)
{
    if (rd8(fighter_down_state + record) & DOWN) {
        return true;
    }
    return held_by_state(record);
}

/* Whether the one who begins the action can act. An enemy who is marked for its fall may still do it. */
static bool actor_cannot_act(u16 record)
{
    u8 who = rd8(turn_actor);

    if (who >= FIRST_ENEMY && rd8(enemy_falls_by_fighter + who) != 0) {
        return held_by_state(record);
    }
    return cannot_act(record);
}

/* The action failed. `a` gives the high byte that is handed back. */
static u16 failed(u16 a)
{
    wr8(action_failed, 1);
    return W(HI(a), 1);
}

/* The limits of the enemies' part of the list of fighters. */
static void set_enemy_limits(void)
{
    wr16(battle_work_record, FIRST_ENEMY);
    wr16(battle_work_fifth, FIGHTERS);
}

/*
 * Reads the area list and the kind of reach of a member's action. True for a tech or attack, which may have
 * partners.
 */
static bool read_member_reach(u16 action)
{
    u16 order;
    u8 kind;

    set_enemy_limits();
    wr8(battle_work_third, 0);
    order = rd16(battle_work_item);
    if (rd8(figure_page_byte + order) & 0x40) {
        kind = rd8(item_reach + (LO(action) >> 1)) & 0x7F;
        wr8(battle_work_first, kind);
        return false;
    }
    wr8(battle_work_fourth, rd8(tech_reach + 1 + action));
    kind = rd8(tech_reach + action) & 0x7F;
    wr8(battle_work_first, kind);
    return true;
}

/*
 * Reads the action's kind of reach and sees whether the partners can act. False if one cannot. For an enemy
 * the second partner is not looked up: the first is tested twice.
 */
static bool read_reach_and_partners(void)
{
    u16 action = (u16)(rd8(turn_action) << 1);
    u8 partner;

    if (rd8(turn_actor) < FIRST_ENEMY) {
        if (!read_member_reach(action)) {
            return true;
        }
        partner = rd8(tech_characters + 1);
        if (partner == NONE) {
            return true;
        }
        partner = rd8(member_place_of + partner);
    } else {
        set_enemy_limits();
        wr8(battle_work_third, 1);
        wr8(battle_work_fourth, rd8(enemy_tech_reach + 1 + action));
        wr8(battle_work_first, rd8(enemy_tech_reach + action));
        partner = rd8(action_partners);
    }
    if (partner == NONE) {
        return true;
    }
    if (cannot_act(record_of(partner))) {
        return false;
    }
    if (rd8(turn_actor) >= FIRST_ENEMY) {
        partner = rd8(action_partners);
    } else {
        partner = rd8(tech_characters + 2);
        if (partner == NONE) {
            return true;
        }
        partner = rd8(member_place_of + partner);
    }
    if (partner == NONE) {
        return true;
    }
    return !cannot_act(record_of(partner));
}

/* The chosen target, or the one who stands for it if it is gone, becomes the first of the list. */
static u8 take_chosen(void)
{
    u8 who = BattleStandInForTarget(rd8(chosen_target));

    wr8(turn_targets, who);
    return who;
}

/* Lists all who stand from `who` up to the limit kept at `end`. False if nobody does. */
static bool take_side(u16 who, u32 end)
{
    u16 count = 0;

    do {
        if (rd8(who_stands + who) != NONE) {
            wr8(turn_targets + count, (u8)who);
            count++;
        }
        who++;
    } while (who < rd16(end));
    if (count == 0) {
        return false;
    }
    wr8(targets_left, (u8)count);
    wr8(target_spread_or_accuracy, WHOLE_SIDE);
    return true;
}

/* The mark whether the action is meant for members: 1 if a member acts, 0 if an enemy does. */
static bool note_members_side(void)
{
    wr8(battle_work_third, 1);
    if (rd8(turn_actor) >= FIRST_ENEMY) {
        wr8(battle_work_third, 0);
        return false;
    }
    return true;
}

/* Everybody on the actor's side, and everybody on the other. */
static bool take_own_side(void)
{
    if (note_members_side()) {
        return take_side(0, battle_work_record);
    }
    return take_side(FIRST_ENEMY, battle_work_fifth);
}

static bool take_other_side(void)
{
    if (note_members_side()) {
        return take_side(FIRST_ENEMY, battle_work_fifth);
    }
    return take_side(0, battle_work_record);
}

/* One friend who is down. False if the one chosen stands, or is an enemy whose place is not to be filled. */
static bool take_fallen_friend(void)
{
    u8 who = take_chosen();

    if (!(rd8(fighter_down_state + record_of(who)) & DOWN)) {
        return false;
    }
    wr8(targets_left, 1);
    who = rd8(turn_targets);
    if (who < FIRST_ENEMY) {
        wr8(battle_work_third, 1);
    } else {
        if (rd8(enemy_place_flags + who) & 0x80) {
            return false;
        }
        wr8(battle_work_third, 0);
    }
    wr8(target_spread_or_accuracy, KEEP_ALL);
    return true;
}

/* What the kind of reach asks for by chance, and the numbers it leaves for the areas. */
static void note_drawn(u32 limit, u8 all, u8 kind)
{
    wr8(battle_work_record, rd8(limit));
    wr8(battle_work_item, all);
    wr8(battle_work_second, kind);
}

/* How the choice of targets goes on after the kind of reach was looked at. */
enum outcome { GO_ON, FAILED, DONE };

/* Reach 9: one of four things by chance. `a` is A as it goes along. */
static enum outcome take_by_chance(u16 *a)
{
    u8 v;

    wr8(target_spread_or_accuracy, WHOLE_SIDE);
    *a = BattleRandomBetween(100, 0).a;
    v = rd8(battle_product_or_quotient);
    if (v < 8) {
        note_drawn(drawn_side_first, NONE, 1);
        *a = BattleReplaceFallenTarget();
        return DONE;
    }
    v = rd8(battle_product_or_quotient);
    if (v < 12) {
        note_drawn(drawn_side_first, 0, 2);
        *a = 0;
        return take_own_side() ? GO_ON : FAILED;
    }
    v = rd8(battle_product_or_quotient);
    if (v < 18) {
        note_drawn(drawn_side_second, NONE, 3);
        *a = BattleReplaceFallenTarget();
        return DONE;
    }
    v = rd8(battle_product_or_quotient);
    if (v < 20) {
        note_drawn(drawn_side_second, 0, 4);
        *a = 0;
        return take_other_side() ? GO_ON : FAILED;
    }
    return FAILED;
}

/* Makes the first list by the kind of reach. */
static enum outcome take_by_reach(u16 *a)
{
    u16 i;
    u8 who;

    wr8(target_spread_or_accuracy, FROM_CHOSEN);
    switch (rd8(battle_work_first)) {
    case 0x00:
    case 0x05:
    case 0x06:
        note_members_side();
        who = take_chosen();
        if (rd8(fighter_down_state + record_of(who)) & DOWN) {
            return FAILED;
        }
        wr8(targets_left, 1);
        wr8(target_spread_or_accuracy, FROM_CHOSEN);
        break;
    case 0x01:
        return take_own_side() ? GO_ON : FAILED;
    case 0x03:
        return take_fallen_friend() ? GO_ON : FAILED;
    case 0x04:
        for (i = 0; i < FIRST_ENEMY; i++) {
            wr8(turn_targets + i, (u8)i);
        }
        wr8(targets_left, FIRST_ENEMY);
        wr8(target_spread_or_accuracy, KEEP_ALL);
        break;
    case 0x07:
        *a = BattleReplaceFallenTarget();
        if (rd8(action_failed) != 0) {
            return FAILED;
        }
        wr8(target_spread_or_accuracy, FROM_CHOSEN);
        break;
    case 0x08:
        return take_other_side() ? GO_ON : FAILED;
    case 0x09:
        return take_by_chance(a);
    case 0x0A:
        wr8(target_spread_or_accuracy, WHOLE_SIDE);
        break;
    case 0x0B:
    case 0x0C:
    case 0x0D:
    case 0x0E:
    case 0x0F:
    case 0x12:
    case 0x1A:
        *a = BattleReplaceFallenTarget();
        if (rd8(action_failed) != 0) {
            return FAILED;
        }
        wr8(target_spread_or_accuracy, FROM_CHOSEN_BY_PLACE);
        break;
    case 0x10:
    case 0x11:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x1B:
        wr8(target_spread_or_accuracy, BY_PLACE);
        break;
    case 0x32:
        take_chosen();
        wr8(targets_left, 1);
        wr8(target_spread_or_accuracy, AND_CHOSEN);
        wr8(battle_work_third, 1);
        break;
    default:
        break;
    }
    return GO_ON;
}

/* Copies the fighters an area holds into both lists; enemies whose flags have bit 7 set are left out. */
static void take_from_area(void)
{
    u16 at, count = 0;
    u8 who;
    bool c = BattleSearchArea(rd8(record_magic_defence));

    wr16(battle_factor_or_dividend, rd8(battle_work_sixth));
    wr16(battle_factor_or_divisor, FIGHTERS);
    BattleMultiply(c);
    at = rd16(battle_product_or_quotient);
    do {
        who = rd8(area_fighters_found + at);
        if (who < FIRST_ENEMY || !(rd8(fighter_place_flags + who) & 0x80)) {
            at = rd16(battle_product_or_quotient);
            who = rd8(area_fighters_found + at);
            wr8(turn_targets + at, who);
            wr8(chosen_targets + at, who);
            if (who != NONE) {
                count++;
            }
        }
        inc8(battle_product_or_quotient);
        at = rd16(battle_product_or_quotient);
    } while (at < FIGHTERS);
    wr8(chosen_count, (u8)count);
    wr8(targets_left, (u8)count);
}

/*
 * Goes through the action's areas: each entry has the shape, how its figures are set, and a size. `areas` is
 * the number of the list of areas.
 */
static void search_areas(u8 areas)
{
    enum { ENTRY_BYTES = 3 };
    u16 at;
    u8 v;

    at = rd16(area_lists + (u16)(areas << 1));
    wr16(area_entry_or_evasion, at);
    v = rd8(battle_data_bank + at);
    wr8(partner_in_hand, v);
    BattleNoteAreaFighters(v);
    wr8(battle_work_fifth, 1);
    wr8(battle_work_sixth, 0);
    if (rd8(partner_in_hand) == 0) {
        return;
    }
    do {
        at = rd8(battle_work_fifth);
        at = (u16)(at + rd16(area_entry_or_evasion));
        wr8(area_shape_or_attack, rd8(battle_data_bank + at));
        wr8(battle_work_record, rd8(item_entry_1 + at));
        wr8(battle_work_second, rd8(item_entry_2 + at) & 0x7F);
        wr8(battle_work_table, rd8(item_entry_2 + at) >> 7);
        wr8(record_magic_defence, 0);
        if (rd8(battle_work_record) & 0x80) {
            wr8(record_magic_defence, 1);
        }
        BattleSetAreaFigures((u8)(rd8(battle_work_record) << 1));
        if (rd8(record_magic_defence) == 1) {
            BattleSearchByDistance(1);
        } else {
            take_from_area();
        }
        wr8(battle_work_fifth, (u8)(rd8(battle_work_fifth) + ENTRY_BYTES));
        inc8(battle_work_sixth);
        dec8(partner_in_hand);
    } while (rd8(partner_in_hand) != 0);
}

/*
 * An area held nobody: a member's action is still shown, with a picture for one, two or three who take part.
 */
static u16 show_miss(void)
{
    u8 who = rd8(turn_actor);

    if (who >= FIRST_ENEMY) {
        return who;
    }
    wr8(action_actor, who);
    wr8(action_kind, 2);
    wr8(action_attack_look, 0);
    wr8(action_main_target, 0);
    wr8(action_main_target + 1, 0x10);
    if (!(rd8(tech_characters + 2) & 0x80)) {
        wr8(action_number, 0x7D);
    } else if (rd8(tech_characters + 1) != NONE) {
        wr8(action_number, 0x7C);
    } else {
        wr8(action_number, 0x7B);
    }
    return BattleShowActionAndSettle(0).a;
}

/* Puts the chosen target itself after the others. */
static void add_chosen(void)
{
    u16 i;

    for (i = 0; i < FIGHTERS; i++) {
        if (rd8(turn_targets + i) == NONE) {
            wr8(turn_targets + i, rd8(chosen_target));
            inc8(targets_left);
            return;
        }
    }
}

/*
 * Takes those who no longer stand out of the list by moving the rest up. At an empty place the one after it
 * is lost, not the empty place.
 */
static void drop_fallen(void)
{
    u16 at = 0, i;
    u8 who;

    for (;;) {
        who = rd8(turn_targets + at);
        if (who == NONE) {
            at++;
        } else if (rd8(who_stands + who) != NONE) {
            at++;
            if (at >= FIGHTERS) {
                return;
            }
            continue;
        }
        if (at >= FIGHTERS - 1) {
            return;
        }
        for (i = at; i < FIGHTERS - 1; i++) {
            wr8(turn_targets + i, rd8(turn_targets + 1 + i));
        }
    }
}

/* Counts the list up to its first empty place. False if there is none. */
static bool count_targets(void)
{
    u16 i;

    wr8(targets_left, 0);
    for (i = 0; i < FIGHTERS; i++) {
        if (rd8(turn_targets + i) == NONE) {
            wr8(targets_left, (u8)i);
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:C1DD BattleChooseActionTargets
 * WHAT IT DOES: Makes the list of all whom an action strikes, and says so if it cannot be done.
 * HOW: It fails if the actor or a partner is down or held by a state. The action's kind of reach makes the
 * first list: the one chosen, one side, a fallen friend, one by chance. If the action has a list of areas,
 * each is looked up on the ground and gives the fighters in it. Then those who no longer stand go out and the
 * rest are counted. The high byte of the place of the area list is used for a mark as well, so in a list of
 * more than one area all but the first are read from a wrong place. Some kinds of reach add the chosen target
 * at the end. A list with all 11 places filled counts as a failure.
 * WAITS: only when a member's action hits nobody, until its picture is over.
 * Entry: the actor, the action and the chosen target; the carry goes into a product's leftover. Exit: the
 * list and the failure mark; A's high byte is 0 or as the last call left it.
 */
u16 BattleChooseActionTargets(bool c)
{
    enum outcome outcome;
    u16 a, who;
    u8 areas, rest;

    wr8(action_failed, 0);
    a = BattleTechCharacters(rd8(turn_action), c).a;
    who = W(HI(a), rd8(turn_actor));
    if (actor_cannot_act(record_of(who))) {
        return failed(0);
    }
    if (!read_reach_and_partners()) {
        return failed(0);
    }
    a = 0;
    outcome = take_by_reach(&a);
    if (outcome == FAILED) {
        return failed(a);
    }
    if (outcome == DONE) {
        return a;
    }
    rest = rd8(target_spread_or_accuracy);
    if (rest == FROM_CHOSEN || rest == FROM_CHOSEN_BY_PLACE) {
        take_chosen();
    }
    wr8(battle_work_sixth, 0);
    wr8(action_failed, 0);
    areas = rd8(battle_work_fourth);
    if (areas == 0) {
        return 0;
    }
    search_areas(areas);
    if (rd8(target_spread_or_accuracy) != AND_CHOSEN && rd16(area_fighters_found) == 0xFFFF) {
        return failed(show_miss());
    }
    if (rd8(target_spread_or_accuracy) == AND_CHOSEN) {
        add_chosen();
    }
    if (rd8(target_spread_or_accuracy) != KEEP_ALL) {
        drop_fallen();
    }
    if (!count_targets()) {
        return failed(0);
    }
    return 0;
}

/* The drawn target takes the chosen one's place. */
static void take_drawn(u8 who, u8 members)
{
    wr8(chosen_target, who);
    wr8(turn_targets, who);
    wr8(targets_left, 1);
    wr8(battle_work_third, members);
}

/*
 * @routine C1:C82D BattleReplaceFallenTarget
 * WHAT IT DOES: If the chosen target no longer stands, draws another on the same side.
 * HOW: A member's action takes an enemy, an enemy's a member. While bit 5 of the battle's switches is set a
 * member's action takes the first enemy who stands instead of drawing. If nobody stands there the failure
 * mark is set.
 * WAITS: no.
 * Entry: the actor and the chosen target. Exit: the target; A's high byte 0 or as the draw left it.
 */
u16 BattleReplaceFallenTarget(void)
{
    u16 a = 0, who;

    wr8(action_failed, 0);
    if (rd8(turn_actor) < FIRST_ENEMY) {
        for (who = FIRST_ENEMY; rd8(who_stands + who) == NONE;) {
            who++;
            if (who >= FIGHTERS) {
                return failed(0);
            }
        }
        who = rd8(chosen_target);
        while (rd8(who_stands + who) == NONE) {
            if (rd8(battle_setup_flags) & 0x20) {
                wr8(targets_left, 0);
                a = 0;
                for (who = FIRST_ENEMY; who < FIGHTERS; who++) {
                    if (rd8(who_stands + who) != NONE) {
                        take_drawn((u8)who, 0);
                        break;
                    }
                }
                break;
            }
            a = BattleRandomBetween(FIGHTERS, FIRST_ENEMY).a;
            who = a;
            if (rd8(who_stands + who) != NONE) {
                take_drawn(LO(who), 0);
                break;
            }
        }
    } else {
        if (rd8(who_stands) == NONE && rd8(who_stands + 1) == NONE && rd8(who_stands + 2) == NONE) {
            return failed(0);
        }
        who = rd8(chosen_target);
        if (rd8(who_stands + who) == NONE) {
            do {
                a = BattleRandomBetween(FIRST_ENEMY, 0).a;
                who = a;
            } while (rd8(who_stands + who) == NONE);
            take_drawn(LO(who), 1);
        }
    }
    wr8(action_failed, 0);
    return W(HI(a), 0);
}

/*
 * @routine C1:C8F7 BattleStandInForTarget
 * WHAT IT DOES: Gives the fighter who takes the place of a target that no longer stands.
 * HOW: A table keeps one for each fighter; a target who stands, or none, comes back as it is.
 * WAITS: no.
 * Entry: A the target. Exit: the target or the one who stands in.
 */
u8 BattleStandInForTarget(u16 a)
{
    if (LO(a) == NONE) {
        return NONE;
    }
    if (rd8(who_stands + a) != NONE) {
        return LO(a);
    }
    return rd8(fighter_stand_in + a);
}
