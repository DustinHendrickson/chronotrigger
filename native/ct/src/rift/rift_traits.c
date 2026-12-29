/* rift_traits.c: what each character is like by himself in the rift, whatever techniques he finds. It counts in battle
   alone. */
#include "battle/battle_attacks.h"
#include "battle/battle_party.h"
#include "rift/rift_parts.h"

const TraitText trait_texts[CHARACTERS] = {
    { "Storm Blade", "Lightning hits 30% harder. A critical hit brings the next turn sooner.", "Lightning +30%, quick after criticals" },
    { "Kind Heart", "Healing is 30% stronger, and a third of it also reaches everyone else.", "Healing +30%, a third to all others" },
    { "Inventor", "Fire hits 30% harder. Items work twice as well in Lucca's hands.", "Fire +30%, items work twice as well" },
    { "Guardian", "Takes hits for friends close to falling, and takes 20% less damage.", "Guards weak friends, takes 20% less" },
    { "Knight's Oath", "Hits up to 50% harder the lower the HP, and often strikes back.", "Strong at low HP, often strikes back" },
    { "Wild Instinct", "More critical hits and half the MP for physical skills, but weak magic.", "Criticals, half MP blows, weak magic" },
    { "Dark Pact", "Shadow hits 30% harder and each kill gives MP, but healing is halved.", "Shadow +30%, MP per kill, half heals" }
};

enum { HARDER = 130, WEAK = 50 };       /* in 100 */
enum { LIGHTNING = 0x80, SHADOW = 0x40, FIRE = 0x10 };

static bool is_him(u8 fighter, u8 character)
{
    return rift_on() && is_member(fighter) && fighters[fighter].number == character;
}

/* ---- blows ---- */

static bool strikes(const AttackStep *step)
{
    return step->kind == STEP_STRIKE || step->kind == STEP_STRIKE_AGAIN;
}

static unsigned harder_by(u8 character, u8 elements, const AttackStep *step)
{
    static const u8 own[CHARACTERS] = { [CRONO] = LIGHTNING, [LUCCA] = FIRE, [MAGUS] = SHADOW };

    if (character == AYLA) {
        return step->strength_kind == STRENGTH_FROM_MAGIC ? WEAK : 100;
    }
    return elements & own[character] ? HARDER : 100;
}

unsigned rift_trait_blow(const Attack *attack)
{
    enum { MOST_MORE = 50 };
    const Fighter *who = &fighters[attack->actor];
    unsigned percent;

    if (!rift_on() || !is_member(attack->actor)) {
        return 100;
    }
    percent = harder_by(who->number, turn_kind == ACTION_TECHNIQUE ? attack->note.elements : 0, &attack->step);
    if (who->number == FROG && who->hp < who->hp_most) {
        percent += MOST_MORE * (unsigned)(who->hp_most - who->hp) / who->hp_most;
    }
    return percent;
}

unsigned rift_trait_guard(u8 target)
{
    return is_him(target, ROBO) ? 80 : 100;
}

static bool is_weak(const Fighter *who)
{
    return who->hp * 3u <= who->hp_most;
}

/* Robo steps in for a friend, but not when he is as weak himself. */
u8 rift_guarded(u8 target)
{
    u8 robo = rift_on() ? member_place_of[ROBO] : FIGHTER_NONE;

    if (robo >= MEMBERS || !is_member(target) || target == robo || turn_targets.count > 1 || !is_weak(&fighters[target])
        || who_stands[robo] == WHO_NONE || is_weak(&fighters[robo])
        || (fighters[robo].states[ROW_AILMENTS] & AILMENTS_CANNOT_ACT)) {
        return target;
    }
    return robo;
}

/* ---- healing ---- */

u32 rift_trait_healing(const Attack *attack, u32 points)
{
    if (turn_kind == ACTION_ITEM) {
        points *= is_him(attack->actor, LUCCA) ? 2 : 1;
    } else if (is_him(attack->actor, MARLE) && !attack->step.lifts_fallen) {
        points = points * HARDER / 100;
    }
    return points;
}

u32 rift_trait_healed(u8 target, u32 points)
{
    return is_him(target, MAGUS) ? (points + 1) / 2 : points;
}

/* What Marle gives one reaches those whom it was not for. */
void rift_trait_share(const Attack *attack, u32 points)
{
    u8 member;

    if (turn_kind == ACTION_ITEM || !is_him(attack->actor, MARLE) || attack->step.lifts_fallen) {
        return;
    }
    for (member = 0; member < MEMBERS; member++) {
        u32 share = rift_trait_healed(member, points / 3);
        bool meant = false;
        unsigned n;

        for (n = 0; n < turn_targets.count; n++) {
            meant |= turn_targets.fighters[n] == member;
        }
        if (!meant && who_stands[member] != WHO_NONE && share != 0) {
            BattleEnterResult(attack->part, member, -(s32)share, false);
            BattleShowPoints(attack->page, member, share, POINTS_HP_GAIN);
        }
    }
}

/* A state that an item gives lasts twice as long when Lucca used it. */
void rift_trait_item_state(u8 target, u8 row, u8 bits)
{
    static const struct { u8 row, state, timer; } lasting[] = {
        { ROW_HELP, STATE_HASTE, TIMER_HASTE }, { ROW_HELP, STATE_NIMBLE, TIMER_NIMBLE },
        { ROW_BARRIERS, STATE_SHIELD, TIMER_SHIELD }, { ROW_BARRIERS, STATE_BARRIER, TIMER_BARRIER }
    };
    unsigned n;

    for (n = 0; is_him(turn_actor, LUCCA) && n < COUNT(lasting); n++) {
        if (lasting[n].row == row && (lasting[n].state & bits)) {
            clocks[lasting[n].timer][target].rounds = 2 * CLOCK_ROUNDS;
        }
    }
}

/* ---- turns, costs and kills ---- */

static bool struck_critical;            /* Crono, since his last turn ended */

void rift_trait_begins(Fighter *fighter)
{
    enum { ANSWERS = 40, SHARPER = 25 };

    struck_critical = false;
    if (fighter->number == FROG && fighter->gear.answer_chance < ANSWERS) {
        fighter->gear.answer_chance = ANSWERS;
    } else if (fighter->number == AYLA) {
        fighter->gear.critical_chance += SHARPER;
    }
}

void rift_trait_critical(u8 actor)
{
    struck_critical |= is_him(actor, CRONO);
}

u8 rift_trait_wait(u8 member, u8 wait)
{
    if (!is_him(member, CRONO) || !struck_critical) {
        return wait;
    }
    struck_critical = false;
    return (u8)((wait + 1) / 2);
}

u8 rift_trait_cost(u8 character, u8 technique, unsigned part)
{
    const TechniqueRecord *record = &technique_records[technique];
    u8 cost = record->costs[part];

    if (rift_on() && character == AYLA && record->steps[part] != STEP_NONE) {
        const AttackStep *step = &attack_steps[record->steps[part]];

        if (strikes(step) && step->strength_kind != STRENGTH_FROM_MAGIC) {
            cost = (u8)((cost + 1) / 2);
        }
    }
    return cost;
}

/* What the member's action is about to bring down gives Magus magic points, if he took part in it. */
void rift_trait_kills(void)
{
    enum { FOR_EACH = 4 };
    u8 magus = rift_on() ? member_place_of[MAGUS] : FIGHTER_NONE, fighter;
    unsigned kills = 0, part;

    if (magus >= MEMBERS || who_stands[magus] == WHO_NONE
        || (turn_actor != magus && battle_action.partners[0] != magus && battle_action.partners[1] != magus)) {
        return;
    }
    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        s32 loss = 0;
        bool missed = false;

        for (part = 0; part < STEPS; part++) {
            loss += point_changes[part][fighter].of_magic ? 0 : point_changes[part][fighter].loss;
            missed |= point_changes[part][fighter].without_effect;
        }
        kills += who_stands[fighter] != WHO_NONE && !missed && loss >= (s32)fighters[fighter].hp;
    }
    /* never the first part: that one would leave his hit points alone */
    for (part = STEPS - 1; kills != 0 && part > 0; part--) {
        if (point_changes[part][magus].loss == 0) {
            BattleEnterResult((u8)part, magus, -(s32)(FOR_EACH * kills), true);
            if (shown_points[0][magus].kind == POINTS_NONE) {
                BattleShowPoints(0, magus, FOR_EACH * kills, POINTS_MP_GAIN);
            }
            return;
        }
    }
}

/* ---- for the pages ---- */

/* In 100: what he makes of a technique's strength, beside what the step of the run leaves of it. */
unsigned rift_trait_skill(u8 character, u8 technique)
{
    const TechniqueRecord *record = &technique_records[technique];
    const AttackStep *step = &attack_steps[record->steps[0]];

    if (strikes(step)) {
        return harder_by(character, record->elements, step);
    }
    return character == MARLE && !step->lifts_fallen && (step->heals & HEALS_HP)
        && (step->kind == STEP_HEAL || (step->kind == STEP_CURE && step->cures_and_heals)) ? HARDER : 100;
}
