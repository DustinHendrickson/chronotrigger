/*
 * arena.h: the battle arena: wave after wave of enemies, for a team of three that begins small. Not the original's. It is
 * a game of its own beside the story, begun from the choice of files: it has its own file (arena_file.h), and nothing it
 * does is written to the saved games, the quick save, the autosaves or the list of beaten enemies.
 *
 * It runs on the field: a wave is an ordinary battle on one of the game's maps, on which a script made here stands in for
 * the place's own (arena_script.c). What the player chooses between the waves is in windows over the picture
 * (arena_screen.c). Everybody else asks arena_on() where the arena goes another way than the story.
 */
#ifndef CT_ARENA_H
#define CT_ARENA_H

#include "data/data.h"
#include "system/game.h"

bool arena_on(void);
void arena_enter(void);                 /* from the choice of files: `game` is the arena's from here on */
void arena_leave(void);                 /* the game starts anew */

/* ---- for the field ---- */

Bytes arena_script(void);               /* in the place of the present place's */
void arena_turn(void);                  /* once in each turn of the field's main loop */
bool arena_asks_for_menu(void);         /* the player's menu is to open now; asked once */
u8 arena_song(void);

/* ---- for battles ---- */

u16 arena_strengthened(u8 kind, u16 points);            /* the hit points of an enemy in this wave */
unsigned arena_damage_percent(bool by_member);
unsigned arena_hardest_blow(unsigned hp_most);
u8 arena_defence(u8 defence);           /* an enemy's: not every team has more than its weapons */
void arena_rewards(u32 *experience, u32 *money, u32 *technique_points);

/* ---- for the menus ---- */

unsigned arena_wares(u8 *wares, unsigned most);         /* what the shop has; how many */
u32 arena_price(u8 item);
u32 arena_pays(u8 item);
u8 arena_weapon_strength(u8 number, u8 level, u8 item);          /* of a weapon, in this character's hands */

/* ---- over the picture ---- */

bool arena_shows(void);                 /* a window is up */
void arena_draw(void);

#endif
