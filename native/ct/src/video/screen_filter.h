/*
 * screen_filter.h: the picture as an old television shows it, for who wants that (system/display.h).
 *
 * It is laid over the whole window, menus and pause screen too, and shades what is under it. Nothing of the picture is
 * read or changed for it.
 */
#ifndef CT_SCREEN_FILTER_H
#define CT_SCREEN_FILTER_H

#include "nshvc/nshvc.h"

enum { FILTER_OVERLAY = NSHVC_OVERLAYS - 1 };   /* the last, over all others */

void screen_filter_draw(void);          /* once a picture */

#endif
