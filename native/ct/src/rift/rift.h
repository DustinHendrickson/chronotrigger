/*
 * rift.h: the time rift: a run through four ages by paths that part and meet, each step of them a battle, a shop, a
 * camp, a find or something that happens. Not the original's. Crono begins alone; what a run brings in crystals opens
 * more characters, places for them beside him, and gifts for every run that follows (rift_gifts.c). What is found on the
 * way, figures, techniques of anybody's and powers for all, is there for that run (rift_cards.c).
 *
 * It stands on the arena (arena/arena.h): arena_on() is true in it too, and its battles, places and shop are the arena's.
 * Like that one it has a file of its own (rift_file.h) and writes to nothing of the story's.
 */
#ifndef CT_RIFT_H
#define CT_RIFT_H

#include "arena/arena.h"
#include "battle/fighters.h"

bool rift_on(void);
void rift_enter(void);                  /* from the choice of files, as arena_enter */
void rift_leave(void);

/* ---- for the arena ---- */

struct ArenaWave;
void rift_turn(void);
void rift_draw(void);
bool rift_boss_in_parts(unsigned *place, unsigned *up);  /* of two parts, the second in that place of the enemies */
unsigned rift_place(void);              /* which of the arena's places */
void rift_make_wave(struct ArenaWave *wave);
unsigned rift_level(void);              /* how strong enemies are meant to be */
unsigned rift_life_percent(void);       /* of an enemy's hit points */
unsigned rift_damage_percent(bool by_member);
unsigned rift_quicker(void);            /* so much more speed an enemy has */
void rift_rewards(u32 *experience, u32 *money, u32 *technique_points);
u32 rift_price(u32 price);

/* ---- for battles ---- */

u8 rift_skill(u8 character, unsigned place);    /* a technique he has, whosesoever; 0 none */
unsigned rift_skill_percent(u8 number);  /* how much of a technique's strength is there at this step */
u8 rift_healing(u8 strength);            /* the same for AttackStep.strength of one that heals */
void rift_member_begins(Fighter *fighter);      /* what the powers do for him through the whole battle */

#endif
