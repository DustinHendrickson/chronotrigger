/* rift_paint.h: what the rift's pages and the arena's are painted with: the game's large letters in any colour, its figures, stages with a
   painted ground, light, windows, rules and bands. Everything is drawn into paint_to; paint_time first. */
#ifndef CT_RIFT_PAINT_H
#define CT_RIFT_PAINT_H

#include "data/field_figures_tables.h"
#include "pause/pause_art.h"
#include "rift/rift_parts.h"

enum { STAGE_LEFT = 16, STAGE_RIGHT = 240, STAGE_TOP = 8 };
enum { TEXT_X = 24, TEXT_RIGHT = 232, WINDOW_X = 8, WINDOW_Y = 88, ICON = 11, ALL_LETTERS = 999 };
#define RGB(r, g, b) ((u16)((r) | (g) << 5 | (b) << 10))        /* 0 to 31 each */
static const u16 white = RGB(31, 31, 31), soft = RGB(22, 26, 31), faint = RGB(20, 21, 23),
                 good_green = RGB(15, 31, 15), bad_red = RGB(31, 14, 12),
                 gold = RGB(31, 27, 10), violet = RGB(27, 17, 31), sky_blue = RGB(12, 26, 31);

extern ArtScreen *paint_to;
extern unsigned paint_clock;            /* the game's frames since this page came up */
extern int stage_foot, stage_horizon, stage_floor;      /* lines of the stage that was painted last */
/* `page`: any number that is another for another page; `turns`: that it has been up. */
void paint_time(ArtScreen *screen, u32 page, unsigned turns);
void paint_frame(void);                 /* a frame of the game has gone by, drawn or not */

u16 paint_mixed(u16 one, u16 other, unsigned part);     /* `part` of 16 of the other */
void paint_over(int x, int y, u16 colour, unsigned part);

/* ---- letters ---- */

int paint_width(const char *text);
void paint_text(int x, int y, const char *text, u16 tint);
void paint_right(int right, int y, const char *text, u16 tint);
void paint_middle(int middle, int y, const char *text, u16 tint);
/* Over lines of about the same length, 15 apart; only the first `letters` are there yet. Hands back the line below. */
int paint_lines(int x, int y, int end, const char *text, u16 tint, unsigned letters);
void paint_logo(int middle, int y, const char *text, u16 above, u16 below);
const char *paint_name(char *name, const u8 *codes, unsigned count);    /* `name` has room for twice as many */

/* ---- figures and pictures ---- */

enum { FACES_UP, FACES_DOWN, FACES_LEFT, FACES_RIGHT };
enum { STANDS = 0, WALKS = 1, FALLEN = 8, CHEERS = 9, KNEELS = 14, HOLDS = 0xFF };   /* HOLDS: the first step of standing */
void paint_shadow(int x, int y, int half);
/* By the spot it stands on, on the stage; `part` of 16 of the colour `over` it. */
int paint_figure_height(const FigureLook *look, unsigned facing);
void paint_figure(const FigureLook *look, int x, int y, unsigned animation, unsigned facing, u16 over, unsigned part);
void paint_icon(int x, int y, NodeKind kind, bool dim);
void paint_icon_large(int middle, int y, NodeKind kind, unsigned times);
typedef enum Arrow { ARROW_LEFT, ARROW_RIGHT, ARROW_UP, ARROW_DOWN } Arrow;
void paint_arrow(int x, int y, Arrow to_where, u16 colour);
void paint_bar(int x, int y, int wide, unsigned now, unsigned most, u16 colour);
void paint_money(void);                 /* in the corner of the stage */
u16 paint_life_colour(const Character *who);

/* ---- the stage ---- */

enum { ON_GROUND, HOVERS };
enum { GATE_ABOVE = 87, GATE_BELOW = 88 };              /* the people whose figures are the halves of a time gate: an actor
                                                           with the first number is the whole of it, over the ground */
typedef enum Motes { MOTES_NONE, MOTES_LIGHTS, MOTES_EMBERS, MOTES_SNOW, MOTES_DUST } Motes;
typedef struct Actor { bool enemy; u8 number, x, up, facing, animation, hovers, half_shadow; } Actor;
typedef struct Scene {
    u16 sky, low_sky, hills, ground;
    bool stars;
    u8 motes;
    u16 glow;                           /* around the first actor; 0: none */
    Actor actors[4];                    /* number 0 with no place: none */
} Scene;
void paint_stage_size(unsigned rows);
void paint_scene(const Scene *scene, unsigned rows, unsigned seed, bool attacks);       /* a window at the top, so high */
void paint_party(bool comes, unsigned animation);       /* on the left; `comes`: they walk in */
void paint_title(const char *title);
void paint_glow(int x, int y, u16 colour);
void paint_rising(u16 colour, unsigned later);          /* small stars from everybody */
void paint_blow(u16 colour, bool shakes);
void paint_lineup(u8 picked, u8 there, u8 chosen);      /* bits by character; `chosen` past them: nobody */
void paint_ribbon(const char *title, const char *below, u16 ink, u16 line);     /* no stage, but over the picture */

/* ---- windows ---- */

void paint_window(int y, unsigned rows);
void paint_rule(int from, int end, int y);
void paint_band(int from, int end, int y, int high);
void paint_choice(int from, int end, int y, bool chosen, bool there, const char *label);
unsigned paint_counted(unsigned count, unsigned later); /* counts up to it, from that time on */
void paint_count(int x, int end, int y, const char *name, unsigned count, unsigned later);

#endif
