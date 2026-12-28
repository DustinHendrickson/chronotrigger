/* rift_gifts.c: what stays from run to run: the characters, their places, and the gifts, each bought with crystals. */
#include <string.h>

#include "battle/battle_party.h"
#include "menu/menu.h"
#include "menu/menu_gear.h"
#include "rift/rift_file.h"
#include "rift/rift_parts.h"

typedef struct Unlock { const char *name, *does; u8 first_price, more, steps; } Unlock;        /* the next costs so much more */
static const Unlock unlocks[UNLOCKS] = {
    { "Marle", 
      "Marle can join your runs. She heals, freezes enemies and hastens friends.", 10, 0, 1 }, { "Lucca", 
      "Lucca can join your runs. She has fire, bombs, sleep and strong magic.", 10, 0, 1 },
    { "Robo", 
      "Robo can join your runs. He takes the most hits, and heals everybody at once.", 25, 0, 1 }, { "Frog", 
      "Frog can join your runs. He has a sword, water magic and healing.", 25, 0, 1 },
    { "Ayla", 
      "Ayla can join your runs. She hits the hardest, needs no weapon and has no magic.", 40, 0, 1 }, { "Magus", 
      "Magus can join your runs. He begins with fire, ice and lightning on all enemies.", 60, 0, 1 },
    [UNLOCK_SLOT] = { "Party place", 
      "Take one more character along from the start of each run, up to three together.", 40, 80, 2 },
    [UNLOCK_GIFTS + GIFT_VITALITY] = { "Vitality", 
      "Everybody begins each run with 20 more max HP for each step you buy.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_MIGHT] = { "Might", 
      "Everybody begins with 2 more Power and 2 more Hit for each step you buy.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_MIND] = { "Mind", 
      "Everybody begins with 2 more Magic and 4 more max MP for each step you buy.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_GUARD] = { "Guard", 
      "Everybody begins with 3 more Stamina and 3 more Magic defense for each step.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_SWIFTNESS] = { "Swiftness", 
      "Everybody begins with 1 more Speed for each step, and so acts more often.", 25, 25, 2 },
    [UNLOCK_GIFTS + GIFT_PURSE] = { "Purse", 
      "Begin each run with 300 G more for each step you buy.", 6, 6, 4 },
    [UNLOCK_GIFTS + GIFT_SUPPLIES] = { "Supplies", 
      "Begin each run with 3 more Tonics and 1 more Revive for each step you buy.", 6, 6, 3 },
    [UNLOCK_GIFTS + GIFT_START] = { "Head start", 
      "Choose an upgrade before the first battle of each run, one for each step.", 20, 30, 2 },
    [UNLOCK_GIFTS + GIFT_REDRAW] = { "Redraw", 
      "Do not like the upgrades you are offered? See others, once a run for each step.", 10, 10, 3 },
    [UNLOCK_GIFTS + GIFT_INSIGHT] = { "Insight", 
      "Whenever you choose an upgrade there are four to choose from, not three.", 50, 0, 1 },
    [UNLOCK_GIFTS + GIFT_PROSPECTOR] = { "Prospector", 
      "Each run pays 10% more Time Crystals for each step you buy.", 15, 15, 3 },
    [UNLOCK_GIFTS + GIFT_PHOENIX] = { "Phoenix", 
      "Once in each run, when you are beaten, you rise again with 60% of your HP.", 60, 0, 1 }
};

const char *rift_unlock_name(unsigned line)
{
    return unlocks[line].name;
}

const char *rift_unlock_does(unsigned line)
{
    return unlocks[line].does;
}

void rift_unlock_steps(unsigned line, unsigned *have, unsigned *most)
{
    *have = rift_stays()->steps[line];
    *most = unlocks[line].steps;
}

u32 rift_unlock_price(unsigned line)
{
    unsigned have, most;

    rift_unlock_steps(line, &have, &most);
    return have < most ? unlocks[line].first_price + (u32)unlocks[line].more * have : 0;
}

bool rift_unlock(unsigned line)
{
    RiftStays *stays = rift_stays();
    u32 price = rift_unlock_price(line);

    if (price == 0 || stays->crystals < price) {
        return false;
    }
    stays->crystals -= price;
    stays->steps[line]++;
    rift_file_changed();
    return true;
}

unsigned rift_gift(Gift gift)
{
    return rift_stays()->steps[UNLOCK_GIFTS + gift];
}

bool rift_owned(u8 character)
{
    return character == CRONO || (character < CHARACTERS && rift_stays()->steps[character - 1] != 0);
}

unsigned rift_party_places(void)
{
    return 1u + rift_stays()->steps[UNLOCK_SLOT];
}

/* How far it went counts, and what was beaten on the way; most of all the end of an age. */
u32 rift_crystals_earned(void)
{
    enum { AN_ELITE = 3, A_BOSS = 10, THE_END = 25 };
    const RiftRun *run = &rift.run;
    u32 earned = run->nodes + run->battles + AN_ELITE * run->elites + A_BOSS * run->bosses
               + (run->bosses >= RIFT_ACTS ? THE_END : 0) + run->crystals;

    return earned * (100 + (rift_has(POWER_CRYSTALS) ? 25 : 0) + 10 * rift_gift(GIFT_PROSPECTOR)) / 100;
}

static void give_gifts(Character *who)
{
    enum { LIFE = 20, MIND = 4 };
    int might = 2 * (int)rift_gift(GIFT_MIGHT), mind = (int)rift_gift(GIFT_MIND), guard = 3 * (int)rift_gift(GIFT_GUARD);

    rift_raise(who, FIGURE_LIFE, LIFE * (int)rift_gift(GIFT_VITALITY));
    rift_raise(who, FIGURE_POWER, might);
    rift_raise(who, FIGURE_HIT, might);
    rift_raise(who, FIGURE_MAGIC, 2 * mind);
    rift_raise(who, FIGURE_MIND, MIND * mind);
    rift_raise(who, FIGURE_STAMINA, guard);
    rift_raise(who, FIGURE_WARD, guard);
    rift_raise(who, FIGURE_SPEED, (int)rift_gift(GIFT_SWIFTNESS));
}

void rift_make_team(void)
{
    enum { FIRST = 0x80, TONIC = 0xBD, REVIVE = 0xC7, A_PURSE = 300, TONICS = 3, FIRST_LEVEL = 1 };

    arena_make_characters(FIRST_LEVEL);
    for (u8 character = 0; character < CHARACTERS; character++) {
        (void)rift_learn(character, (u8)(1 + OWN_SKILLS * character));
        give_gifts(&game.characters[character]);
    }
    for (unsigned place = 0; place < rift.picked; place++) {
        game.march[place] = rift.team[place];
        game.joined |= (u8)(FIRST >> rift.team[place]);
    }
    game.money += A_PURSE * rift_gift(GIFT_PURSE);
    if (rift_gift(GIFT_SUPPLIES) != 0) {
        MenuBagAdd(TONIC, (u8)(TONICS * rift_gift(GIFT_SUPPLIES)));
        MenuBagAdd(REVIVE, (u8)rift_gift(GIFT_SUPPLIES));
    }
    MenuUpdateAllValues();
    MenuFillHitPoints();
    MenuFillMagicPoints();
}
