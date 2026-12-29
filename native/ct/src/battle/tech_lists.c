/* tech_lists.c: the lists of techniques in the battle's menu: a member's own, those with one partner, that with two;
   who takes part, and what it costs. */
#include "battle/battle_party.h"
#include "rift/rift.h"

/* The place in the party of the character who does a step of a technique; FIGHTER_NONE when he is not in it. */
static u8 member_for(const TechniqueRecord *record, unsigned part)
{
    u8 character = record->characters[part];
    u8 member = character == CHARACTER_NONE ? FIGHTER_NONE : member_place_of[character];

    return member < MEMBERS ? member : FIGHTER_NONE;
}

u8 technique_doer(u8 technique, unsigned part, u8 member)
{
    return rift_on() && technique < PLAIN_TECHNIQUES ? rift_doer(technique, part, member)
                                                    : member_for(&technique_records[technique], part);
}

/* The one who has a part, or the one with the first part when that is the member himself. */
static u8 partner_for(u8 technique, unsigned part, u8 member)
{
    u8 partner = technique_doer(technique, part, member);

    return partner == member ? technique_doer(technique, 0, member) : partner;
}

/*
 * @routine C1:CBC3 BattleEnterSingleCost
 * @routine C1:CC0B BattleEnterDoubleCost
 * @routine C1:CC3E BattleEnterTripleCost
 * @routine C1:CB48 BattleTechCostFirst
 * @routine C1:CB61 BattleTechCostSecond
 * @routine C1:CB7A BattleTechCostThird
 * WHAT IT DOES: Makes the entry of a technique, with what each member pays for it, lowered by what he wears.
 */
static TechniqueEntry entry_of(u8 number, u8 of)
{
    const TechniqueRecord *record = &technique_records[number];
    TechniqueEntry entry = {
        .number = number,
        .reach = record->reach,
        .costs = { COST_NONE, COST_NONE, COST_NONE },
        .partners = { FIGHTER_NONE, FIGHTER_NONE },
    };
    unsigned part;

    for (part = 0; part < STEPS; part++) {
        u8 member = technique_doer(number, part, of);

        if (member < MEMBERS) {
            entry.costs[member] = BattleSaveMp(fighters[member].accessory,
                                                rift_trait_cost(fighters[member].number, number, part));
        }
    }
    return entry;
}

/* The rift's lists of those for two and for three: all that the party knows the parts of. */
static void list_combos(u8 member, unsigned first_group, unsigned end_group, unsigned entry, unsigned most)
{
    for (unsigned group = first_group, listed = 0; group < end_group; group++) {
        for (unsigned n = 0; n < technique_groups[group].count && listed < most; n++) {
            u8 number = (u8)(technique_groups[group].first + n), doers[STEPS];

            if (rift_combo(number, member, doers)) {
                TechniqueEntry *made = &technique_menu[member][entry + listed++];

                *made = entry_of(number, member);
                made->partners[0] = partner_for(number, 1, member);
                made->partners[1] = doers[2] == FIGHTER_NONE ? FIGHTER_NONE : partner_for(number, 2, member);
            }
        }
    }
}

/*
 * @routine C1:C96A BattleListSingleTechs
 * WHAT IT DOES: Makes the menu's list of the techniques a member can use alone. Those that he does not know leave
 * their place empty.
 */
void BattleListSingleTechs(u8 member)
{
    u8 character = who_stands[member];
    unsigned own;

    if (character == WHO_NONE) {
        return;
    }
    for (own = 0; own < OWN_TECHNIQUES; own++) {
        if (rift_on()) {
            u8 skill = rift_skill(character, own);

            if (skill != 0) {
                technique_menu[member][own] = entry_of(skill, member);
            }
        } else if (game.techniques[character] & (0x80 >> own)) {
            technique_menu[member][own] = entry_of((u8)(1 + OWN_TECHNIQUES * character + own), member);
        }
    }
}

/*
 * @routine C1:CA1A BattleListDoubleTechs
 * WHAT IT DOES: Makes the menu's list of the techniques for two that a member can use with those who are there: six at
 * most.
 */
void BattleListDoubleTechs(u8 member)
{
    unsigned pair, technique, listed = 0;

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    if (rift_on()) {
        list_combos(member, 0, TECHNIQUE_PAIRS, FIRST_PAIR_ENTRY, PAIR_ENTRIES);
        return;
    }
    for (pair = 0; pair < TECHNIQUE_PAIRS; pair++) {
        const TechniqueGroup *group = &technique_groups[pair];

        for (technique = 0; technique < group->count; technique++) {
            u8 number = (u8)(group->first + technique);
            const TechniqueRecord *record = &technique_records[number];
            u8 first = member_for(record, 0), second = member_for(record, 1);
            TechniqueEntry *entry;

            if (!(game.techniques[CHARACTERS + pair] & (0x80 >> technique)) || first == FIGHTER_NONE
                || second == FIGHTER_NONE || (first != member && second != member)) {
                continue;
            }
            entry = &technique_menu[member][FIRST_PAIR_ENTRY + listed];
            *entry = entry_of(number, member);
            entry->partners[0] = partner_for(number, 1, member);
            if (++listed == PAIR_ENTRIES) {
                return;
            }
        }
    }
}

/*
 * @routine C1:CCCB BattleListTripleTechs
 * WHAT IT DOES: Finds the one technique for three that the party can use, and puts it into the member's list.
 */
void BattleListTripleTechs(u8 member)
{
    unsigned group;

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    if (rift_on()) {
        list_combos(member, TECHNIQUE_PAIRS, GROUPS_THAT_LEARN, TRIPLE_ENTRY, TRIPLE_ENTRIES);
        return;
    }
    for (group = TECHNIQUE_PAIRS; group < TECHNIQUE_GROUPS; group++) {
        u8 number = technique_groups[group].first;
        const TechniqueRecord *record = &technique_records[number];

        if ((game.techniques[CHARACTERS + group] & 0x80) && member_for(record, 0) != FIGHTER_NONE
            && member_for(record, 1) != FIGHTER_NONE && member_for(record, 2) != FIGHTER_NONE) {
            TechniqueEntry *entry = &technique_menu[member][TRIPLE_ENTRY];

            *entry = entry_of(number, member);
            entry->partners[0] = partner_for(number, 1, member);
            entry->partners[1] = partner_for(number, 2, member);
            return;
        }
    }
}

/*
 * @routine C1:CBF6 BattleSaveMp
 * WHAT IT DOES: Lowers what a technique costs for one who wears something that saves magic points: to a half or a
 * quarter, each halving rounded up.
 */
u8 BattleSaveMp(u8 accessory, u8 cost)
{
    if (accessory == ACCESSORY_HALF_COST || accessory == ACCESSORY_QUARTER_COST) {
        cost = (u8)((cost + 1) / 2);
    }
    if (accessory == ACCESSORY_QUARTER_COST) {
        cost = (u8)((cost + 1) / 2);
    }
    return cost;
}

/*
 * @routine C1:CC71 BattlePayMp
 * WHAT IT DOES: Takes the magic points for a technique from one of those who do it.
 */
void BattlePayMp(u8 member, u8 cost)
{
    Fighter *fighter = &fighters[member];

    fighter->mp -= BattleSaveMp(fighter->accessory, cost);
}
