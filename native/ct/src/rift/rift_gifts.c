/* rift_gifts.c: what stays from run to run: the characters, their places, and the gifts, each bought with crystals. */
#include <string.h>

#include "battle/battle_party.h"
#include "menu/menu.h"
#include "menu/menu_gear.h"
#include "rift/rift_file.h"
#include "rift/rift_parts.h"

typedef struct Unlock { const char *name, *does; u8 first_price, more, steps; } Unlock;        /* the next costs so much more */
static const Unlock unlocks[UNLOCKS] = {
    { "Marle", "Unlocks Marle, and her skills for everyone: healing, ice, haste.", 10, 0, 1 },
    { "Lucca", "Unlocks Lucca, and her skills for everyone: fire, bombs, sleep.", 10, 0, 1 },
    { "Robo", "Unlocks Robo, and his skills for everyone: punches, beams, healing.", 25, 0, 1 },
    { "Frog", "Unlocks Frog, and his skills for everyone: sword, water, healing.", 25, 0, 1 },
    { "Ayla", "Unlocks Ayla, and her skills for everyone: kicks, charm, quakes.", 40, 0, 1 },
    { "Magus", "Unlocks Magus, and his skills for everyone: strong magic on all.", 60, 0, 1 },
    [UNLOCK_SLOT] = { "Party place", "Take one more friend along from the start of each run.", 40, 80, 2 },
    [UNLOCK_GIFTS + GIFT_VITALITY] = { "Vitality", "Each step gives everyone 20 more max HP.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_MIGHT] = { "Might", "Each step gives everyone 2 more Power and 2 more Hit.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_MIND] = { "Mind", "Each step gives everyone 2 more Magic and 4 more max MP.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_GUARD] = { "Guard", "Each step gives everyone 3 more Stamina and Magic defense.", 8, 6, 5 },
    [UNLOCK_GIFTS + GIFT_SWIFTNESS] = { "Swiftness", "Each step gives everyone 1 more Speed. They act more often.", 25, 25, 2 },
    [UNLOCK_GIFTS + GIFT_PURSE] = { "Purse", "Each step adds 300 G to the money you begin with.", 6, 6, 4 },
    [UNLOCK_GIFTS + GIFT_SUPPLIES] = { "Supplies", "Each step adds 3 Tonics and 1 Revive to what you begin with.", 6, 6, 3 },
    [UNLOCK_GIFTS + GIFT_START] = { "Head start", "Choose an upgrade before the first battle, one for each step.", 20, 30, 2 },
    [UNLOCK_GIFTS + GIFT_REDRAW] = { "Redraw", "Swap the upgrades you are offered, once a run for each step.", 10, 10, 3 },
    [UNLOCK_GIFTS + GIFT_INSIGHT] = { "Insight", "Choose each upgrade from four cards instead of three.", 50, 0, 1 },
    [UNLOCK_GIFTS + GIFT_PROSPECTOR] = { "Prospector", "Each step makes every run pay 10% more Time Crystals.", 15, 15, 3 },
    [UNLOCK_GIFTS + GIFT_PHOENIX] = { "Phoenix", "Once a run, when you are beaten, rise again with 60% HP.", 60, 0, 1 }
};

/* The page has the party's places first, as nobody can be taken along without one; in the file they are behind the friends. */
unsigned rift_unlock_line(unsigned row)
{
    return row == 0 ? UNLOCK_SLOT : row <= UNLOCK_SLOT ? row - 1 : row;
}

/* Friends can be bought once there is a place for one. */
bool rift_unlock_open(unsigned line)
{
    return line >= UNLOCK_SLOT || rift_stays()->steps[UNLOCK_SLOT] != 0;
}

const char *rift_unlock_name(unsigned line)
{
    return unlocks[line].name;
}

const char *rift_unlock_does(unsigned line)
{
    return line == UNLOCK_SLOT && rift_stays()->steps[line] == 0 ? "Room for a second fighter. Friends can be bought after this."
        : unlocks[line].does;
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

    if (price == 0 || stays->crystals < price || !rift_unlock_open(line)) {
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

const char *rift_no_room(void)
{
    return rift_party_places() == 1 ? "Buy a party place to take both" : "Full. Leave someone here first";
}

const char *rift_still_locked(void)
{
    return rift_unlock_open(0) ? "Spend crystals to open this friend" : "Buy a party place, then this friend";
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
