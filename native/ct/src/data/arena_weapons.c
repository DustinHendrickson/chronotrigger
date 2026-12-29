/* arena_weapons.c: the arena's own weapons, put into copies of the tables that weapons are looked up in. The converter's
   file is as it was: what these need is said here, and each looks and sounds like one that there is. */
#include <string.h>

#include "data/arena_weapons.h"
#include "data/btlgfx_actions_tables.h"
#include "data/items_tables.h"
#include "data/text_tables.h"

typedef struct ArenaWeapon {
    u8 item, owner;
    u8 like;                            /* the weapon whose look, sounds, colours and chance of a critical blow it has */
    u8 strength;
    u16 price;
    const char *name;                   /* at most 10 letters */
} ArenaWeapon;

static const ArenaWeapon weapons[] = {
    { HIDE_WRAPS, AYLA, 0x44, 6, 800, "Hide Wraps" },
    { BONE_KNUCKLE, AYLA, 0x44, 12, 1700, "Bone Fist" },
    { TIGER_CLAW, AYLA, 0x44, 20, 3800, "Tiger Claw" },
    { STONE_GLOVE, AYLA, 0x44, 30, 7000, "StoneGlove" },
    { DINO_CLAW, AYLA, 0x44, 42, 12000, "Dino Claw" },
    { SUN_KNUCKLE, AYLA, 0x44, 58, 20000, "Sun Fist" },
    { LONG_SWORD, FROG, 0x3C, 20, 2000, "Long Sword" },
    { KNIGHT_EDGE, FROG, 0x3C, 36, 4500, "KnightEdge" },
    { RIVER_BLADE, FROG, 0x3E, 55, 8000, "RiverBlade" },
    { MOON_BOW, MARLE, 0x18, 120, 15000, "Moon Bow" },
    { NOVA_GUN, LUCCA, 0x27, 135, 18000, "Nova Gun" },
    { BONE_SCYTHE, MAGUS, 0x4B, 40, 800, "BoneScythe" },
    { IRON_SCYTHE, MAGUS, 0x4B, 60, 2000, "IronScythe" },
    { GRIM_SICKLE, MAGUS, 0x4C, 85, 4500, "GrimSickle" },
    { SOUL_REAPER, MAGUS, 0x4C, 112, 9000, "SoulReaper" }
};

static ItemFacts facts[ITEMS];
static WeaponRecord records[WEAPONS];
static u8 names[ITEM_NAMES][NAME_ROW];
static ActionArt looks[WEAPON_LOOKS][BLOW_LOOKS];
static u8 sounds[WEAPON_LOOKS][2];
static u16 colours[WEAPON_LOOKS][3];

bool arena_weapon_new(u8 item)
{
    for (unsigned n = 0; n < COUNT(weapons); n++) {
        if (weapons[n].item == item) {
            return true;
        }
    }
    return false;
}

/* The picture of its kind, as its like has it, and the letters. */
static void write_name(u8 *row, const u8 *like, const char *name)
{
    enum { CAPITAL_A = 0xA0, SMALL_A = CAPITAL_A + 26, SPACE = 0xFF, BLANK = 0xEF };

    memset(row, BLANK, NAME_ROW);
    row[0] = like[0];
    for (unsigned n = 0; n < NAME_ROW - 1u && name[n] != 0; n++) {
        row[n + 1] = (u8)(name[n] == ' ' ? SPACE : name[n] >= 'a' ? name[n] - 'a' + SMALL_A : name[n] - 'A' + CAPITAL_A);
    }
}

void data_add_arena_weapons(void)
{
    enum { FIRST = 0x80 };

    memcpy(facts, item_facts, sizeof facts);
    memcpy(records, weapon_records, sizeof records);
    memcpy(names, item_names, sizeof names);
    memcpy(looks, weapon_looks, sizeof looks);
    memcpy(sounds, weapon_sounds, sizeof sounds);
    memcpy(colours, weapon_colours, sizeof colours);
    for (unsigned n = 0; n < COUNT(weapons); n++) {
        const ArenaWeapon *weapon = &weapons[n];
        u8 item = weapon->item, like = weapon->like;

        facts[item] = (ItemFacts){
            .value = weapon->price, .wearers = (u8)(FIRST >> weapon->owner), .strength = weapon->strength
        };
        records[item] = (WeaponRecord){ .power = weapon->strength, .critical_chance = records[like].critical_chance };
        write_name(names[item], names[like], weapon->name);
        memcpy(looks[item], looks[like], sizeof looks[0]);
        memcpy(sounds[item], sounds[like], sizeof sounds[0]);
        memcpy(colours[item], colours[like], sizeof colours[0]);
    }
    item_facts = facts;
    weapon_records = records;
    item_names = (const u8 (*)[NAME_ROW])names;
    weapon_looks = (const ActionArt (*)[BLOW_LOOKS])looks;
    weapon_sounds = (const u8 (*)[2])sounds;
    weapon_colours = (const u16 (*)[3])colours;
}
