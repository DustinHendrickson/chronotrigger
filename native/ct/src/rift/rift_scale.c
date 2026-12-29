/* rift_scale.c: what keeps a run's figures in step with how far it has come: how strong techniques are, and what battles
   bring. */
#include "data/battle_attacks_tables.h"
#include "data/battle_party_tables.h"
#include "data/items_tables.h"
#include "menu/menu.h"
#include "rift/rift_parts.h"

/* Of what is beyond the bound a fifth counts, so that a stronger technique is always the better one. */
static unsigned held_back(unsigned strength, unsigned bound)
{
    enum { OF_THE_REST = 5 };

    return strength <= bound ? strength : bound + (strength - bound) / OF_THE_REST;
}

/* The power of all blows of a technique together; a plain attack has 8. */
static unsigned whole_power(const TechniqueRecord *technique)
{
    enum { FOR_LOST_LIFE = 40 };        /* these have a small figure, which the lost hit points multiply */
    unsigned power = 0;

    for (unsigned part = 0; part < STEPS; part++) {
        const AttackStep *step;

        if (technique->steps[part] == STEP_NONE) {
            continue;
        }
        step = &attack_steps[technique->steps[part]];
        if (step->kind == STEP_STRIKE || step->kind == STEP_STRIKE_AGAIN) {
            power += step->strength_kind == STRENGTH_FROM_LOST_LIFE ? FOR_LOST_LIFE
                   : step->kind == STEP_STRIKE_AGAIN ? step->power * step->times : step->power;
        }
    }
    return power;
}

/* Techniques are the story's, and its last ones are made for its end. Here anybody may find one early: it grows with the
   steps. What strikes one enemy may be stronger than what strikes many; two or three together are as strong as each alone. */
unsigned rift_skill_percent(u8 number)
{
    const TechniqueRecord *technique = &technique_records[number];
    unsigned power, bound, doers = 0;

    if (number == 0 || number >= PLAIN_TECHNIQUES) {
        return 100;
    }
    while (doers < STEPS && technique->characters[doers] != CHARACTER_NONE) {
        doers++;
    }
    power = whole_power(technique);
    bound = technique->reach == REACH_ONE_ENEMY ? 14 + arena.wave * 8u / 10 : 7 + arena.wave * 4u / 10;
    return power == 0 ? 100 : held_back(power, bound * (doers == 0 ? 1 : doers)) * 100 / power;
}

u8 rift_healing(u8 strength)
{
    return strength == HEALS_ALL ? strength : (u8)held_back(strength, 3 + arena.wave * 35u / 100);
}

/* For the player: how much of a technique is there now, be it one that strikes or one that heals. */
unsigned rift_skill_now(u8 number)
{
    const AttackStep *step = &attack_steps[technique_records[number].steps[0]];

    if ((step->kind == STEP_HEAL || step->kind == STEP_CURE) && !step->lifts_fallen && step->strength != 0
        && step->strength != HEALS_ALL) {
        return rift_healing(step->strength) * 100u / step->strength;
    }
    return rift_skill_percent(number);
}

/* The level that somebody should have at a step: three for every four steps. */
static unsigned level_meant(void)
{
    return 1 + arena.wave * 3u / 4;
}

/* A battle brings about one level: more to those who are behind, and little to those who are ahead. */
u32 rift_experience(void)
{
    enum { USUAL = 120, A_LEVEL = 45, LEAST = 25, MOST = 350, HARD = 150, STUDY = 150 };
    unsigned level = 1;
    int percent;

    for (unsigned place = 0; place < rift_members(); place++) {
        level = member_of(place)->level > level ? member_of(place)->level : level;
    }
    percent = USUAL + A_LEVEL * ((int)level_meant() - (int)level);
    percent = percent < LEAST ? LEAST : percent > MOST ? MOST : percent;
    percent = rift.node == NODE_BATTLE ? percent : percent * HARD / 100;
    percent = rift_has(POWER_STUDY) ? percent * STUDY / 100 : percent;
    return (u32)experience_for_level[level < MOST_LEVEL ? level : MOST_LEVEL - 1] * (unsigned)percent / 100;
}

/* Few meet fewer enemies and have fewer to equip. What the arena brings grows faster than the shops' prices do, and there is
   a shop only now and then: so ever less of it is paid. */
u32 rift_money(u32 arena_brings)
{
    static const u8 by_members[1 + PARTY] = { 100, 58, 73, 88 };
    unsigned percent = (by_members[rift_members()] - arena.wave / 2u) * (rift.node == NODE_BATTLE ? 100u : 150u) / 100;

    return arena_brings * percent / 100 * (rift_has(POWER_GOLD) ? 150 : 100) / 100;
}
