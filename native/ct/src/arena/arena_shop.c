/* arena_shop.c: the arena's shop: gear, better as the waves go on, and only what the team can use; and what it costs. What
   heals is not sold: there is the rest for that, and the enemies drop it. The rift's merchants have that, too, and other
   gear. Things that nobody sells in the story have prices of their own here. */
#include "arena/arena_parts.h"
#include "data/arena_weapons.h"
#include "data/items_tables.h"
#include "rift/rift.h"

enum { NEVER = 0xFF, DARK_SCYTHE = 0x4B };

typedef struct Offer { u8 item; u8 wave; u32 price; } Offer;    /* from which wave on; 0: the item's own price */

static const Offer things[] = {         /* the rift's */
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

/* From which wave on the arena has a piece, so that everybody finds something better every few waves. */
static const Offer weapons[] = {
    { 0x02, 1, 0 }, { 0x03, 3, 0 }, { 0x04, 7, 1600 }, { 0x0F, 10, 2800 },          /* Crono: Iron Blade, Steel Saber, .. */
    { 0x05, 13, 0 }, { 0x06, 16, 0 }, { 0x07, 19, 0 }, { 0x08, 23, 0 }, { 0x09, 27, 0 }, { 0x0A, 30, 0 }, { 0x0B, 33, 0 },
    { 0x0C, 36, 0 }, { 0x53, 39, 34000 }, { 0x0D, 40, 0 }, { 0x0E, 43, 0 }, { 0x55, 48, 0 },
    { 0x12, 3, 0 }, { 0x13, 7, 0 }, { 0x14, 10, 0 }, { 0x15, 12, 0 }, { 0x16, 15, 0 }, { 0x17, 18, 0 },         /* Marle */
    { 0x18, 21, 0 }, { MOON_BOW, 25, 0 }, { 0x1A, 30, 22000 }, { 0x19, 37, 32000 },
    { 0x20, 2, 0 }, { 0x21, 5, 0 }, { 0x22, 8, 0 }, { 0x23, 11, 0 }, { 0x24, 14, 5200 }, { 0x25, 17, 0 },       /* Lucca */
    { 0x26, 20, 0 }, { 0x27, 23, 0 }, { NOVA_GUN, 28, 0 }, { 0x28, 35, 30000 },
    { 0x2F, 4, 1200 }, { 0x30, 8, 2200 }, { 0x31, 12, 4000 }, { 0x32, 16, 6200 }, { 0x33, 20, 0 },               /* Robo */
    { 0x34, 24, 0 }, { 0x35, 27, 0 }, { 0x36, 30, 0 }, { 0x37, 33, 0 }, { 0x38, 36, 0 },
    { 0x3C, 4, 0 }, { LONG_SWORD, 8, 0 }, { KNIGHT_EDGE, 13, 0 }, { RIVER_BLADE, 18, 0 }, { 0x3D, 22, 11000 },   /* Frog */
    { 0x3E, 27, 0 }, { 0x3F, 30, 0 }, { 0x43, 33, 0 }, { 0x40, 33, 0 }, { 0x41, 37, 0 }, { 0x42, 45, 50000 },
    { HIDE_WRAPS, 3, 0 }, { BONE_KNUCKLE, 7, 0 }, { TIGER_CLAW, 12, 0 }, { STONE_GLOVE, 17, 0 },                 /* Ayla */
    { DINO_CLAW, 23, 0 }, { SUN_KNUCKLE, 30, 0 },
    { BONE_SCYTHE, 3, 0 }, { IRON_SCYTHE, 8, 0 }, { GRIM_SICKLE, 13, 0 }, { SOUL_REAPER, 19, 0 },               /* Magus */
    { 0x4C, 25, 14000 }, { 0x4D, 32, 24000 }, { 0x4E, 39, 36000 },
    { DARK_SCYTHE, NEVER, 200 }         /* what he comes with is not to be turned into riches */
};
/* Of armour and helmets most have the wave that their price asks for (dearest); these are to come sooner. */
static const Offer protection[] = {
    { 0x60, 5, 0 }, { 0x61, 7, 1800 }, { 0x62, 10, 2800 },              /* Titan Vest, Gold Suit, Ruby Vest */
    { 0x65, 13, 4500 }, { 0x68, 17, 7500 },                             /* Meso Mail, Lode Vest */
    { 0x81, 5, 1400 }, { 0x82, 8, 2200 },                               /* Rock Helm, Cera Topper */
    { 0x84, 11, 3600 }, { 0x85, 14, 5500 }, { 0x86, 18, 8800 }          /* Lode Helm, Aeon Helm, Prism Helm */
};

static const Offer *offer_in(const Offer *offers, unsigned count, u8 item)
{
    for (unsigned n = 0; n < count; n++) {
        if (offers[n].item == item) {
            return &offers[n];
        }
    }
    return NULL;
}

/* The arena's own word on a piece; NULL: it goes by its price. */
static const Offer *offer_of(u8 item)
{
    return item < FIRST_ARMOUR ? offer_in(weapons, COUNT(weapons), item) : offer_in(protection, COUNT(protection), item);
}

static u32 price_of(u8 item)
{
    const Offer *offer = rift_on() ? NULL : offer_of(item);

    if (offer != NULL && offer->price != 0) {
        return offer->price;
    }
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

/* What the arena pays: never more than half of what it asks. */
u32 arena_pays(u8 item)
{
    u32 value = item_facts[item].value, price = rift_on() ? value : price_of(item);

    return ((price < value ? price : value) + 1) / 2;
}

/* A weapon that somebody has long before he could buy it is not yet of its full strength in his hands: Magus has no smaller
   one than his first. In the rift that goes for all of his. */
u8 arena_weapon_strength(u8 number, u8 level, u8 item)
{
    enum { A_LEVEL = 4 };
    unsigned most = level * (unsigned)A_LEVEL;
    u8 strength = item_facts[item].strength;

    return number == MAGUS && (item == DARK_SCYTHE || rift_on()) && most < strength ? (u8)most : strength;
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

    if ((facts->wearers & wearers) == 0) {
        return false;
    }
    if (rift_on()) {
        if (arena_weapon_new((u8)item)) {
            return false;
        }
    } else if (item < FIRST_ARMOUR || offer_of((u8)item) != NULL) {
        return offer_of((u8)item) != NULL && offer_of((u8)item)->wave <= arena.wave;
    }
    return (facts->flags & (ITEM_NOT_FOR_SALE | ITEM_OF_THE_STORY)) == 0
        && facts->value >= A_PRICE && facts->value <= dearest();
}

/* So many of the strongest pieces between two numbers that one of these can wear, the strongest first. In the arena those
   that are as strong as one another count as one. */
static void add_best(Wares *wares, unsigned first, unsigned end, u8 wearers, unsigned count)
{
    unsigned below = 0x100;             /* of the ones added already, the weakest */
    unsigned before = end;

    for (;;) {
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
        if (rift_on() || item_facts[best].strength != below) {
            if (count == 0) {
                return;
            }
            count--;
        }
        add(wares, (u8)best);
        below = item_facts[best].strength;
        before = best;
    }
}

unsigned arena_wares(u8 *items, unsigned most)
{
    enum { FIRST = 0x80, OF_EACH = 3, OF_EACH_IN_RIFT = 2 };
    unsigned each = rift_on() ? OF_EACH_IN_RIFT : OF_EACH;
    Wares wares = { items, 0, most };

    if (rift_on()) {
        add_offers(&wares, things, COUNT(things));
    }
    for (unsigned place = 0; place < PARTY; place++) {
        add_best(&wares, 1, FIRST_ARMOUR, FIRST >> arena.team[place], each);
    }
    for (unsigned place = 0; place < PARTY; place++) {
        add_best(&wares, FIRST_ARMOUR + 1, FIRST_HELMET, FIRST >> arena.team[place], each);
    }
    for (unsigned place = 0; place < PARTY; place++) {
        add_best(&wares, FIRST_HELMET + 1, FIRST_ACCESSORY, FIRST >> arena.team[place], each);
    }
    add_offers(&wares, accessories, COUNT(accessories));
    return wares.count;
}
