/* arena_weapons.h: weapons of the battle arena's own, for those whom the story gives few: they have numbers that no item
   of the original has, so nobody comes by them in the story. */
#ifndef CT_DATA_ARENA_WEAPONS_H
#define CT_DATA_ARENA_WEAPONS_H

#include "data/data.h"

enum ArenaWeaponNumber {
    HIDE_WRAPS = 0x1B, BONE_KNUCKLE, TIGER_CLAW, DINO_CLAW,
    LONG_SWORD = 0x2A, KNIGHT_EDGE, RIVER_BLADE, MOON_BOW,
    NOVA_GUN = 0x3A,
    STONE_GLOVE = 0x49, SUN_KNUCKLE,
    BONE_SCYTHE = 0x56, IRON_SCYTHE, GRIM_SICKLE, SOUL_REAPER
};

void data_add_arena_weapons(void);      /* data.c: to the tables that are bound */
bool arena_weapon_new(u8 item);

#endif
