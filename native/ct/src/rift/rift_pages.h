/* rift_pages.h: the pages of the rift, each drawn into paint_to (rift/rift_paint.h) once paint_time has been called. */
#ifndef CT_RIFT_PAGES_H
#define CT_RIFT_PAGES_H

#include <stddef.h>

#include "arena/arena_parts.h"

/* rift_scene.c: small stages above a text */
void rift_draw_event(void);
void rift_draw_camp(void);
void rift_draw_told(void);              /* what came of it, or of a rest */
void rift_draw_fight(void);
void rift_draw_return(void);
void rift_draw_end(void);

/* rift_home.c: before the run */
void rift_draw_lobby(void);
void rift_draw_unlocks(void);
void rift_draw_team(void);

/* rift_finds.c: what there is to take, and what they have */
void rift_draw_cards(void);
void rift_draw_wear(void);
void rift_draw_shop(void);
void rift_draw_members(void);
void rift_enemies(char *names, size_t size, const ArenaWave *wave);     /* each kind once, and how many */

#endif
