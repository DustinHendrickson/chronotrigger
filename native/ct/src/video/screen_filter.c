/*
 * screen_filter.c: the lines and stripes of a television over the picture (screen_filter.h).
 *
 * The image has a pixel to each of the window's and is made anew only when the window, the view or the choice changes.
 * What is under a pixel is multiplied by twice its value (nshvc_overlay_shade), so that the lines may be brighter in
 * their middle than the picture is, which makes up for the dark between them, and black stays black.
 */
#include <math.h>
#include <stdlib.h>

#include "system/display.h"
#include "video/picture.h"
#include "video/screen_filter.h"
#include "video/view.h"

#ifdef NSHVC_DISPLAY_OPTIONS
/* How bright, 1 being as it is: between two rows and in the middle of one, and a stripe's own colour and the others. */
typedef struct Look { float between, middle, own, others; } Look;
static const Look looks[FILTERS] = {
    [FILTER_NONE] = { 1.0f, 1.0f, 1.0f, 1.0f },
    [FILTER_SCANLINES] = { 0.62f, 1.18f, 1.0f, 1.0f },
    [FILTER_CRT] = { 0.55f, 1.25f, 1.28f, 0.84f }
};
enum { STRIPES = 3, STRIPE_LINES = 1080 };      /* red, green, blue; a stripe is a pixel wide for each so many lines */

typedef struct Shown { int wide, high, top, picture_high, rows; ScreenFilter filter; } Shown;
static Shown shown;
static nshvc_image image;
static u32 image_wide, image_high;
static u32 *pixels;

/* An image at least so large. A larger one is made in steps, so that a window drawn larger does not need many. */
static bool image_fits(u32 wide, u32 high)
{
    enum { STEP = 512 };

    if (wide > image_wide || high > image_high) {
        u32 new_wide = (wide > image_wide ? wide : image_wide) + STEP - 1;
        u32 new_high = (high > image_high ? high : image_high) + STEP - 1;
        nshvc_image larger;

        new_wide -= new_wide % STEP;
        new_high -= new_high % STEP;
        larger = nshvc_image_create(new_wide, new_high, NSHVC_IMAGE_RGBA);
        if (larger.id == 0) {
            return false;
        }
        free(pixels);
        pixels = malloc((size_t)new_wide * new_high * sizeof *pixels);
        image = larger;
        image_wide = pixels != NULL ? new_wide : 0;
        image_high = pixels != NULL ? new_high : 0;
        shown = (Shown){ 0 };           /* it holds nothing yet */
    }
    return pixels != NULL;
}

/* The mean over a pixel's height of a wave that is 0 between two rows and 1 in the middle of one. So rows that are not
   whole pixels high make no pattern of their own, and in a small window the lines go away. */
static float line_of(int y, const Shown *of)
{
    const float turn = 6.2831853f;
    float row = turn * (float)of->rows / (float)of->picture_high, from = (float)(y - of->top) * row;

    return 0.5f - 0.5f * (sinf(from + row) - sinf(from)) / row;
}

static u32 shade_of(float bright)
{
    float value = bright * 127.5f + 0.5f;

    return value >= 255.0f ? 255 : (u32)value;
}

static void make(const Shown *of)
{
    const Look *look = &looks[of->filter];
    int stripe = (of->high + STRIPE_LINES / 2) / STRIPE_LINES;

    stripe = stripe < 1 ? 1 : stripe;
    for (u32 y = 0; y < image_high; y++) {
        float line = look->between + (look->middle - look->between) * line_of((int)y, of);
        u32 own = shade_of(line * look->own), others = shade_of(line * look->others), colours[STRIPES];

        for (unsigned n = 0; n < STRIPES; n++) {
            u32 at = 16 - 8 * n;

            colours[n] = 0xFF000000 | (others * 0x010101 & ~(0xFFu << at)) | own << at;
        }
        for (u32 x = 0; x < image_wide; x++) {
            pixels[(size_t)y * image_wide + x] = colours[x / (u32)stripe % STRIPES];
        }
    }
    nshvc_image_write(image, pixels);
}

void screen_filter_draw(void)
{
    Shown now = {
        .top = view.top, .picture_high = view.high, .rows = SCREEN_LINES + 2 * view.margin_rows,
        .filter = display_filter()
    };

    display_size(&now.wide, &now.high);
    if (now.filter == FILTER_NONE || now.filter == FILTER_TUBE || now.wide <= 0 || now.high <= 0 || now.picture_high <= 0
        || !image_fits((u32)now.wide, (u32)now.high)) {
        nshvc_overlay_set(FILTER_OVERLAY, (nshvc_image){ 0 }, NULL, 0);
        return;
    }
    if (now.wide != shown.wide || now.high != shown.high || now.top != shown.top
        || now.picture_high != shown.picture_high || now.rows != shown.rows || now.filter != shown.filter) {
        make(&now);
        shown = now;
    }
    nshvc_overlay_shade(FILTER_OVERLAY, image,
                        (const float[]){ 0, 0, (float)image_wide, 0, 0, (float)image_high });
}
#else
void screen_filter_draw(void) {}
#endif
