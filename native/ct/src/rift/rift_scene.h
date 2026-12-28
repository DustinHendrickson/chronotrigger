/* rift_scene.h: the pages of what happens on the way, each a small stage above a text (rift_scene.c). */
#ifndef CT_RIFT_SCENE_H
#define CT_RIFT_SCENE_H

#include "pause/pause_art.h"

void rift_draw_event(ArtScreen *screen);        /* PAGE_EVENT */
void rift_draw_camp(ArtScreen *screen);         /* PAGE_CAMP */
void rift_draw_told(ArtScreen *screen);         /* PAGE_TOLD: what came of it, or of a rest */

#endif
