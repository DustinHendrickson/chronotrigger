/* rift_combos.c: who does which part of a technique for two or three. In the story the parts belong to characters; here
   anybody may have learned what a part takes, and does it then. */
#include <string.h>

#include "battle/battle_party.h"
#include "rift/rift_parts.h"

typedef struct Combo {
    u8 parts;
    u8 characters[STEPS], needs[STEPS]; /* by part: whose it is in the story, and the technique that it takes */
} Combo;

/* False for a technique of one, and for those that take a stone, which the rift does not have. */
static bool find_combo(u8 technique, Combo *combo)
{
    const TechniqueRecord *record = &technique_records[technique];
    const TechniqueGroup *group = technique_groups;

    while (group < &technique_groups[GROUPS_THAT_LEARN]
           && (technique < group->first || technique >= group->first + group->count)) {
        group++;
    }
    if (group == &technique_groups[GROUPS_THAT_LEARN]) {
        return false;
    }
    *combo = (Combo){ 0 };
    while (combo->parts < STEPS && record->characters[combo->parts] != CHARACTER_NONE) {
        u8 character = record->characters[combo->parts];

        for (unsigned n = 0; n < COUNT(group->characters); n++) {
            if (group->characters[n] == character) {
                combo->needs[combo->parts] = (u8)(OWN_SKILLS * character + group->needs[technique - group->first][n]);
            }
        }
        combo->characters[combo->parts++] = character;
    }
    return combo->parts > 1;
}

static u8 character_at(u8 member)
{
    for (u8 character = 0; character < CHARACTERS; character++) {
        if (member_place_of[character] == member) {
            return character;
        }
    }
    return CHARACTER_NONE;
}

static bool can_do(const Combo *combo, unsigned part, u8 member)
{
    u8 character = character_at(member);

    return character != CHARACTER_NONE && rift_knows(character, combo->needs[part]);
}

/*
 * The members who do it when `member` begins it, who is one of them: each part by one who knows what it takes, and as many
 * parts as can be by those whose they are in the story. It is the same through the whole battle, whoever falls. False if
 * they cannot do it.
 */
bool rift_combo(u8 technique, u8 member, u8 doers[STEPS])
{
    enum { WAYS = MEMBERS * MEMBERS * MEMBERS };
    Combo combo;
    int best = -1;

    if (!find_combo(technique, &combo)) {
        return false;
    }
    for (unsigned way = 0; way < WAYS; way++) {
        u8 who[STEPS] = { FIGHTER_NONE, FIGHTER_NONE, FIGHTER_NONE };
        unsigned taken = 0, rest = way;
        int own = 0;
        bool all = true;

        for (unsigned part = 0; part < STEPS && all; part++, rest /= MEMBERS) {
            u8 other = (u8)(rest % MEMBERS);

            if (part >= combo.parts) {
                all = other == 0;
                continue;
            }
            all = !(taken >> other & 1) && can_do(&combo, part, other);
            taken |= 1u << other;
            who[part] = other;
            own += member_place_of[combo.characters[part]] == other;
        }
        if (all && (taken >> member & 1) && own > best) {
            best = own;
            memcpy(doers, who, sizeof who);
        }
    }
    return best >= 0;
}

u8 rift_doer(u8 technique, unsigned part, u8 member)
{
    u8 doers[STEPS];

    if (technique < FIRST_PAIR_TECHNIQUE) {
        return part == 0 ? member : FIGHTER_NONE;
    }
    return rift_combo(technique, member, doers) ? doers[part] : FIGHTER_NONE;
}

u8 rift_doer_for(u8 technique, u8 character, u8 member)
{
    for (unsigned part = 0; part < STEPS; part++) {
        if (technique_records[technique].characters[part] == character) {
            return rift_doer(technique, part, member);
        }
    }
    return FIGHTER_NONE;
}
