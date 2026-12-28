/* arena_shop.c: the arena's shop: better wares as the waves go on, and only what the team can use; and what they cost.
   Things that nobody sells in the story have prices of their own here. */
#include "arena/arena_parts.h"
#include "data/items_tables.h"
#include "rift/rift.h"

typedef struct Offer { u8 item; u8 wave; u32 price; } Offer;    /* from which wave on; 0: the item's own price */

static const Offer things[] = {
    { 0xBD, 1, 0 }, { 0xBE, 4, 0 }, { 0xBF, 14, 0 },                    /* Tonic, Mid Tonic, Full Tonic */
    { 0xC0, 4, 0 }, { 0xC1, 14, 0 }, { 0xC2, 24, 0 },                   /* Ether, Mid Ether, Full Ether */
    { 0xC4, 26, 0 }, { 0xC3, 28, 0 }, { 0xC5, 36, 0 },                  /* HyperEther, Elixir, MegaElixir */
    { 0xC6, 1, 0 }, { 0xC7, 1, 0 }, { 0xCA, 9, 0 },                     /* Heal, Revive, Lapis */
    { 0xCC, 14, 0 }, { 0xCB, 14, 0 },                                   /* Shield, Barrier */
    { 0xCD, 11, 8000 }, { 0xCE, 11, 8000 }, { 0xCF, 21, 25000 }         /* Power Tab, Magic Tab, Speed Tab */
};
static const Offer accessories[] = {
    { 0x95, 1, 500 }, { 0x96, 1, 500 }, { 0x97, 3, 1200 },              /* Bandana, Ribbon, PowerGlove */
    { 0x98, 3, 1200 }, { 0x99, 3, 1200 },                               /* Defender, MagicScarf */
    { 0xA0, 6, 4000 }, { 0xAD, 8, 4500 }, { 0xAC, 8, 4500 },            /* SilverErng, Speed Belt, PowerScarf */
    { 0xAB, 8, 3500 }, { 0x9A, 11, 8000 }, { 0xA6, 11, 6000 },          /* Berserker, Amulet, Rage Band */
    { 0xA2, 11, 9000 }, { 0x9D, 16, 9000 }, { 0x9E, 16, 9000 },         /* SilverStud, Power Ring, Magic Ring */
    { 0x9F, 16, 9000 }, { 0x9C, 16, 9000 }, { 0x9B, 16, 14000 },        /* Wall Ring, Hit Ring, Dash Ring */
    { 0xB4, 18, 14000 }, { 0xA8, 21, 16000 }, { 0xA7, 21, 18000 },      /* MuscleRing, Third Eye, FrenzyBand */
    { 0xA1, 21, 20000 }, { 0xAA, 26, 40000 }, { 0xB6, 26, 28000 },      /* Gold Erng, GreenDream, Magic Seal */
    { 0xB7, 26, 28000 }, { 0xA3, 31, 50000 }, { 0xBA, 36, 60000 },      /* Power Seal, Gold Stud, Sun Shades */
    { 0xBB, 46, 65000 }                                                /* PrismSpecs */
};

static u32 price_of(u8 item)
{
    for (unsigned n = 0; n < COUNT(things); n++) {
        if (things[n].item == item && things[n].price != 0) {
            return things[n].price;
        }
    }
    for (unsigned n = 0; n < COUNT(accessories); n++) {
        if (accessories[n].item == item) {
            return accessories[n].price;
        }
    }
    return item_facts[item].value;
}

u32 arena_price(u8 item)
{
    u32 price = price_of(item);

    return rift_on() ? rift_price(price) : price;
}

/* A weapon that somebody has long before he could buy it is not yet of its full strength in his hands: Magus has no smaller
   one than his first. */
u8 arena_weapon_strength(u8 number, u8 level, u8 strength)
{
    enum { A_LEVEL = 4 };
    unsigned most = level * (unsigned)A_LEVEL;

    return number == MAGUS && most < strength ? (u8)most : strength;
}

/* ---- the wares ---- */

typedef struct Wares { u8 *items; unsigned count, most; } Wares;

static void add(Wares *wares, u8 item)
{
    for (unsigned n = 0; n < wares->count; n++) {
        if (wares->items[n] == item) {
            return;
        }
    }
    if (wares->count < wares->most) {
        wares->items[wares->count++] = item;
    }
}

static void add_offers(Wares *wares, const Offer *offers, unsigned count)
{
    for (unsigned n = 0; n < count; n++) {
        if (offers[n].wave <= arena.wave) {
            add(wares, offers[n].item);
        }
    }
}

/* What a piece may cost at the most. */
static u32 dearest(void)
{
    return 500 + 60 * arena.wave + 22 * arena.wave * arena.wave;
}

static bool is_sold(unsigned item, u8 wearers)
{
    enum { A_PRICE = 10 };
    const ItemFacts *facts = &item_facts[item];

    return (facts->wearers & wearers) != 0 && (facts->flags & (ITEM_NOT_FOR_SALE | ITEM_OF_THE_STORY)) == 0
        && facts->value >= A_PRICE && facts->value <= dearest();
}

/* So many of the strongest pieces between two numbers that one of these can wear, the strongest first. */
static void add_best(Wares *wares, unsigned first, unsigned end, u8 wearers, unsigned count)
{
    unsigned below = 0x100;             /* of the ones added already, the weakest */
    unsigned before = end;

    for (; count > 0; count--) {
        unsigned best = 0;

        for (unsigned item = first; item < end; item++) {
            unsigned strength = item_facts[item].strength;

            if (is_sold(item, wearers) && (strength < below || (strength == below && item > before))
                && (best == 0 || strength > item_facts[best].strength)) {
                best = item;
            }
        }
        if (best == 0) {
            return;
        }
        add(wares, (u8)best);
        below = item_facts[best].strength;
        before = best;
    }
}

unsigned arena_wares(u8 *items, unsigned most)
{
    enum { FIRST = 0x80, WEAPONS_EACH = 2, ARMOUR_EACH = 2, HELMETS_EACH = 2 };
    Wares wares = { items, 0, most };

    add_offers(&wares, things, COUNT(things));
    for (unsigned place = 0; place < PARTY; place++) {
        add_best(&wares, 1, FIRST_ARMOUR, FIRST >> arena.team[place], WEAPONS_EACH);
    }
    for (unsigned place = 0; place < PARTY; place++) {
        add_best(&wares, FIRST_ARMOUR + 1, FIRST_HELMET, FIRST >> arena.team[place], ARMOUR_EACH);
    }
    for (unsigned place = 0; place < PARTY; place++) {
        add_best(&wares, FIRST_HELMET + 1, FIRST_ACCESSORY, FIRST >> arena.team[place], HELMETS_EACH);
    }
    add_offers(&wares, accessories, COUNT(accessories));
    return wares.count;
}
