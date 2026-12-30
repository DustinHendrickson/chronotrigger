/* display.c: the player's choices for the picture, and their file (display.h). */
#include "nshvc/nshvc.h"
#include "system/display.h"

/* FILE_VERSION goes up when SavedDisplay changes. */
enum { FILE_VERSION = 1 };
typedef struct SavedDisplay {
    u32 version;
    u16 wide, high;                     /* the size chosen; 0: none, the window is as the engine opens it */
    u8 per_update, filter;
    u8 none[2];
} SavedDisplay;

static const char display_file[] = "display.sav";
static SavedDisplay chosen = { .version = FILE_VERSION };

#ifdef NSHVC_DISPLAY_OPTIONS
typedef struct WindowSize { u16 wide, high; } WindowSize;
static const WindowSize sizes[] = {
    { 960, 720 }, { 1280, 720 }, { 1280, 960 }, { 1600, 900 }, { 1920, 1080 }, { 1920, 1440 }, { 2560, 1440 }
};

static bool has_room(const nshvc_display *display, WindowSize size)
{
    return size.wide <= display->room_width && size.high <= display->room_height;
}

static void save(void)
{
    nshvc_save_write(display_file, &chosen, sizeof chosen);
}

/* The engine shows one of the filters itself. The others are laid over the picture (video/screen_filter.c). */
static void show_filter(void)
{
#ifdef CT_FILTER
    nshvc_display_filter(chosen.filter == FILTER_TUBE ? NSHVC_FILTER_CRT : NSHVC_FILTER_NONE);
#endif
}

/* A file that is not whole is left alone, and everything is as usual. */
void display_start(void)
{
    SavedDisplay file;

    if (nshvc_save_read(display_file, &file, sizeof file) == (int)sizeof file && file.version == FILE_VERSION
        && file.filter < FILTERS) {
        chosen = file;
    }
#ifndef CT_FILTER
    if (chosen.filter == FILTER_TUBE) {
        chosen.filter = FILTER_CRT;     /* the nearest there is */
    }
#endif
    if (chosen.wide != 0 && chosen.high != 0) {
        nshvc_window_size(chosen.wide, chosen.high);
    }
    nshvc_picture_per_update(chosen.per_update != 0);
    show_filter();
}

bool display_options(void)
{
    return true;
}

bool display_has_sizes(void)
{
    nshvc_display display = nshvc_display_info();

    return !display.full_screen && has_room(&display, sizes[0]);
}

void display_next_size(void)
{
    nshvc_display display = nshvc_display_info();
    unsigned next = 0;

    if (!display_has_sizes()) {
        return;
    }
    for (unsigned n = 0; n < COUNT(sizes); n++) {
        if (sizes[n].wide == display.width && sizes[n].high == display.height) {
            next = n + 1;
        }
    }
    while (next < COUNT(sizes) && !has_room(&display, sizes[next])) {
        next++;
    }
    if (next == COUNT(sizes)) {
        next = 0;
    }
    chosen.wide = sizes[next].wide;
    chosen.high = sizes[next].high;
    nshvc_window_size(chosen.wide, chosen.high);
    save();
}

void display_switch_per_update(void)
{
    chosen.per_update = !chosen.per_update;
    nshvc_picture_per_update(chosen.per_update);
    save();
}

void display_next_filter(void)
{
    chosen.filter = (u8)((chosen.filter + 1) % FILTERS);
#ifndef CT_FILTER
    if (chosen.filter == FILTER_TUBE) {
        chosen.filter = FILTER_NONE;
    }
#endif
    show_filter();
    save();
}
#else
void display_start(void) { (void)display_file; }
bool display_options(void) { return false; }
bool display_has_sizes(void) { return false; }
void display_next_size(void) {}
void display_switch_per_update(void) {}
void display_next_filter(void) {}
#endif

void display_size(int *wide, int *high)
{
    nshvc_display display = nshvc_display_info();

    *wide = display.width;
    *high = display.height;
}

bool display_per_update(void)
{
    return chosen.per_update != 0;
}

ScreenFilter display_filter(void)
{
    return (ScreenFilter)chosen.filter;
}
