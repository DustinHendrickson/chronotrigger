/* arena_team.c: a new team: three who begin at the same level, with little gear and a few things in the bag. */
#include <string.h>

#include "arena/arena_parts.h"
#include "battle/battle_party.h"
#include "data/items_tables.h"
#include "menu/menu_gear.h"

enum { FIRST_LEVEL = 5, FIRST_MONEY = 600 };
enum { HIDE_TUNIC = 0x5B, HIDE_CAP = 0x7C, MAGIC_SCARF = 0x99 };
enum { TONIC = 0xBD, HEAL = 0xC6, REVIVE = 0xC7 };

/* One technique each. Some of the first cost nothing, as those who have them have them when they join. */
static void make_techniques(u8 number)
{
    enum { KNOWN = 1, FIRST_COST = 90 };
    u16 cost = points_for_technique[number][KNOWN];

    game.techniques_counted[number] = KNOWN;
    game.techniques[number] = 0x80;
    game.characters[number].points_wanted = cost > FIRST_COST ? cost : FIRST_COST;
    game.characters[number].technique_points = 0;
    game.characters[number].marks = 0;
}

static void make_member(u8 number, u8 level)
{
    Character *who = &game.characters[number];

    character_to_level(who, level);
    who->armour = HIDE_TUNIC;
    who->helmet = HIDE_CAP;
    if (number == MAGUS) {
        who->accessory = MAGIC_SCARF;
    }
    make_techniques(number);
}

static void put_in_bag(unsigned place, u8 item, u8 count)
{
    game.bag_items[place] = item;
    game.bag_counts[place] = count;
}

void arena_make_characters(u8 level)
{
    enum { WHOLE_PRICE = 256, ALL = 0xFF };

    MenuNewGameMemory();
    game.story[STORY_GAME] = 1;
    game.story[STORY_MAGIC_TAUGHT] = ALL;       /* nobody waits for it */
    story_word_set(STORY_SHOP_PRICES, WHOLE_PRICE);
    game.begun = true;
    game.joined = 0;
    game.money = FIRST_MONEY;
    put_in_bag(0, TONIC, 5);
    put_in_bag(1, REVIVE, 2);
    put_in_bag(2, HEAL, 2);
    for (u8 number = 0; number < CHARACTERS; number++) {
        make_member(number, level);
    }
}

void arena_make_team(void)
{
    enum { FIRST = 0x80 };

    arena_make_characters(FIRST_LEVEL);
    for (unsigned place = 0; place < PARTY; place++) {
        game.march[place] = arena.team[place];
        game.joined |= (u8)(FIRST >> arena.team[place]);
    }
    MenuUpdateAllValues();
    MenuFillHitPoints();
    MenuFillMagicPoints();
}
