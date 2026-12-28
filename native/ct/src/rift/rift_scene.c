/* rift_scene.c: what happens on the way, shown: a stage with a painted ground and the game's own figures, where the party
   comes in from the left, and below it the text, the choices, and what each of them can bring. */
#include <stdio.h>
#include <string.h>

#include "data/field_figures_tables.h"
#include "rift/rift_parts.h"
#include "rift/rift_scene.h"
#include "system/game.h"

enum { STAGE_LEFT = 16, STAGE_RIGHT = 240, STAGE_TOP = 8, STAGE_FOOT = 80, HORIZON = 54, FLOOR = 73 };
enum { TEXT_X = 24, TEXT_END = 232, WINDOW_X = 8, WINDOW_Y = 88 };
#define RGB(r, g, b) ((u16)((r) | (g) << 5 | (b) << 10))        /* 0 to 31 each */
static const u16 white = RGB(31, 31, 31), soft = RGB(20, 21, 24), good_green = RGB(15, 31, 15), bad_red = RGB(31, 14, 12),
                 gold = RGB(31, 27, 10);

static ArtScreen *to;
static unsigned clock;                  /* updates since this page came up */

/* ---- dots ---- */

static unsigned hashed(unsigned number)
{
    number = (number ^ 61) ^ (number >> 16);
    number *= 9;
    number ^= number >> 4;
    number *= 0x27D4EB2Du;
    return number ^ number >> 15;
}

/* `part` of 16 of one colour in the other. */
static u16 mixed(u16 one, u16 other, unsigned part)
{
    unsigned red = ((one & 31) * (16 - part) + (other & 31) * part) / 16;
    unsigned green = ((one >> 5 & 31) * (16 - part) + (other >> 5 & 31) * part) / 16;
    unsigned blue = ((one >> 10 & 31) * (16 - part) + (other >> 10 & 31) * part) / 16;

    return RGB(red, green, blue);
}

/* Whether a dot gets the next shade: 0 to 16 of 16 do, evenly spread, as the game's own pictures blend. */
static bool spread(int x, int y, unsigned part)
{
    static const u8 order[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

    return part > order[y & 3][x & 3];
}

static void stage_dot(int x, int y, u16 colour)
{
    if (x >= STAGE_LEFT && x < STAGE_RIGHT && y >= STAGE_TOP && y < STAGE_FOOT) {
        art_dot(to, x, y, colour);
    }
}

/* Lays a colour over what is there already, `part` of 16. */
static void lay_over(int x, int y, u16 colour, unsigned part)
{
    u32 *dot, was;
    unsigned red, green, blue;

    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_LINES) {
        return;
    }
    dot = &to->dots[y][x];
    was = *dot;
    red = ((was >> 16 & 255) * (16 - part) + (colour & 31u) * 8 * part) / 16;
    green = ((was >> 8 & 255) * (16 - part) + (colour >> 5 & 31u) * 8 * part) / 16;
    blue = ((was & 255) * (16 - part) + (colour >> 10 & 31u) * 8 * part) / 16;
    *dot = (was & 0xFF000000u) | red << 16 | green << 8 | blue;
}

/* ---- letters: the large ones, in any colour ---- */

static int large_width(const char *text)
{
    static ArtScreen aside;

    return art_text_large(&aside, 0, 0, text, COLOUR_LARGE);
}

static void large_at(int x, int y, const char *text, u16 tint)
{
    enum { ROWS = 16 };
    static ArtScreen aside;

    memset(aside.dots, 0, ROWS * sizeof aside.dots[0]);
    (void)art_text_large(&aside, 0, 0, text, COLOUR_LARGE);
    for (int row = 0; row < ROWS && y + row < SCREEN_LINES; row++) {
        for (int column = 0; x + column < SCREEN_WIDTH; column++) {
            u32 dot = aside.dots[row][column];

            if (dot != 0) {
                to->dots[y + row][x + column] = (dot & 0xFF000000u) | (dot >> 16 & 255) * (tint & 31u) / 31 << 16
                    | (dot >> 8 & 255) * (tint >> 5 & 31u) / 31 << 8 | (dot & 255) * (tint >> 10 & 31u) / 31;
            }
        }
    }
}

enum { LINE = 64 };

/* How many letters of a text stand on a line so wide, up to the end of a word. */
static size_t line_length(const char *text, int wide)
{
    size_t fits = 0, end = 0;

    while (text[end] != 0) {
        char line[LINE];

        end += strspn(text + end, " ");
        end += strcspn(text + end, " ");
        if (end >= sizeof line) {
            break;
        }
        snprintf(line, sizeof line, "%.*s", (int)end, text);
        if (large_width(line) > wide) {
            break;
        }
        fits = end;
    }
    return fits == 0 ? strcspn(text, " ") : fits;
}

static unsigned lines_of(const char *text, int wide)
{
    unsigned lines = 0;

    while (*text != 0) {
        text += line_length(text, wide);
        text += strspn(text, " ");
        lines++;
    }
    return lines;
}

/* The narrowest that takes no more lines than the whole window would: so no word is left alone on the last one. */
static int even_width(const char *text)
{
    enum { LESS = 8 };
    static const char *known;
    static int wide;

    if (known != text) {
        unsigned lines = lines_of(text, TEXT_END - TEXT_X);

        known = text;
        wide = TEXT_END - TEXT_X;
        while (lines > 1 && wide > LESS * LESS && lines_of(text, wide - LESS) == lines) {
            wide -= LESS;
        }
    }
    return wide;
}

/* Broken between words where the window ends; only the first `letters` are there yet. */
static void large_lines(int y, const char *text, unsigned letters)
{
    enum { DOWN = 15 };

    int wide = even_width(text);

    while (*text != 0 && letters > 0) {
        char line[LINE];
        size_t fits = line_length(text, wide);

        snprintf(line, sizeof line, "%.*s", (int)(fits < letters ? fits : letters), text);
        large_at(TEXT_X, y, line, white);
        letters -= (unsigned)(fits < letters ? fits : letters);
        text += fits;
        text += strspn(text, " ");
        y += DOWN;
    }
}

/* ---- figures ---- */

static void draw_shadow(int x, int y, int half)
{
    for (int down = -2; down <= 2; down++) {
        for (int across = -half; across <= half; across++) {
            if (across * across * 4 + down * down * half * half <= half * half * 4 && x + across >= STAGE_LEFT
                && x + across < STAGE_RIGHT) {
                lay_over(x + across, y + down, 0, 7);
            }
        }
    }
}

enum { STANDS = 0, WALKS = 1, HOLDS = 0xFF };    /* HOLDS: the first step of standing */

static unsigned pose_now(const FigureLook *look, unsigned animation, unsigned facing)
{
    const FigureAnimations *all = &figure_animations[look->animation];
    const u8 *poses = &figure_animation_poses[all->pose_first + facing * all->steps + animation * ANIMATION_STEPS];
    const u8 *times = &figure_animation_times[all->time_first + animation * ANIMATION_STEPS];
    unsigned steps = 0, whole = 0, at, step = 0;

    if (look->size == LOOK_HUGE) {
        return 0;
    }
    if (animation == HOLDS) {
        return figure_animation_poses[all->pose_first + facing * all->steps];
    }
    while (steps < ANIMATION_STEPS && poses[steps] != ANIMATION_POSE_END) {
        whole += times[steps++] + 1u;
    }
    if (steps == 0) {
        return 0;
    }
    at = clock % whole;
    while (at > times[step]) {
        at -= times[step++] + 1u;
    }
    return poses[step];
}

/* A figure of the game's by the spot it stands on; `lit` 16 is a figure all in white. */
static void draw_figure(const FigureLook *look, int x, int y, unsigned animation, unsigned facing, unsigned lit)
{
    unsigned count = look_sprites(look->size), pose = pose_now(look, animation, facing);
    Bytes figure = block(&figure_tiles, look->figure);
    const Tile *tiles = (const Tile *)(const void *)figure.at;
    const PoseSprite *sprites = figure_pose(look, pose);

    if ((pose + 1u) * count * sizeof *sprites > block(&figure_poses, look->poses).size) {
        return;
    }
    for (unsigned n = count; n-- > 0;) {        /* an earlier one hides a later one */
        for (unsigned at = 0; at < 4 * 64; at++) {
            u16 wanted = sprites[n].tiles[at / 64];
            unsigned number = wanted & POSE_TILE, row = at / 8 % 8, column = at % 8;
            u8 dot = number < figure.size / sizeof *tiles ? tiles[number].dots[row][column] : 0;

            if (dot != 0) {
                u16 colour = dot <= FIGURE_COLOURS ? figure_colours[look->colours][dot - 1] : 0;

                stage_dot(x + sprites[n].dx + (int)(at / 64 % 2 * 8 + (wanted & POSE_TILE_FLIPPED ? 7 - column : column)),
                          y + sprites[n].dy + (int)(at / 128 * 8 + row), lit != 0 ? mixed(colour, white, lit) : colour);
            }
        }
    }
}

/* ---- the scenes ---- */

enum { FACES_UP, FACES_DOWN, FACES_LEFT, FACES_RIGHT };
enum { ON_GROUND, HOVERS };
typedef enum Motes { MOTES_NONE, MOTES_LIGHTS, MOTES_EMBERS, MOTES_SNOW, MOTES_DUST } Motes;
typedef struct Actor { bool enemy; u8 number, x, up, facing, animation, hovers, half_shadow; } Actor;
typedef struct Scene {
    u16 sky, low_sky, hills, ground;
    bool stars;
    u8 motes;
    u16 glow;                           /* around the first actor; 0: none */
    Actor actors[4];                    /* number 0 with no place: none */
} Scene;

static const Scene scenes[] = {         /* as rift_events */
    { RGB(2, 4, 12), RGB(6, 16, 20), RGB(3, 9, 12), RGB(5, 12, 10), true, MOTES_LIGHTS, RGB(10, 28, 31),
      { { false, 136, 180, 0, FACES_DOWN, STANDS, ON_GROUND, 14 } } },
    { RGB(12, 20, 28), RGB(28, 24, 18), RGB(12, 17, 10), RGB(13, 14, 6), false, MOTES_DUST, 0,
      { { false, 7, 172, 0, FACES_LEFT, STANDS, ON_GROUND, 8 }, { false, 108, 206, 0, FACES_DOWN, STANDS, ON_GROUND, 13 },
        { false, 139, 190, 0, FACES_DOWN, STANDS, ON_GROUND, 3 } } },
    { RGB(10, 20, 30), RGB(24, 29, 30), RGB(8, 19, 11), RGB(9, 20, 6), false, MOTES_LIGHTS, 0,
      { { true, 0, 182, 0, FACES_DOWN, STANDS, ON_GROUND, 16 }, { false, 173, 200, 34, FACES_DOWN, STANDS, HOVERS, 0 } } },
    { RGB(3, 1, 8), RGB(16, 4, 14), RGB(7, 2, 9), RGB(9, 4, 10), true, MOTES_EMBERS, RGB(28, 8, 18),
      { { false, 163, 180, 14, FACES_DOWN, STANDS, HOVERS, 16 } } },
    { RGB(1, 2, 8), RGB(5, 6, 20), RGB(3, 3, 12), RGB(6, 7, 14), true, MOTES_LIGHTS, RGB(8, 16, 31),
      { { false, 87, 180, 0, FACES_DOWN, STANDS, HOVERS, 26 } } },
    { RGB(20, 13, 16), RGB(31, 21, 12), RGB(10, 11, 8), RGB(9, 14, 6), false, MOTES_DUST, 0,
      { { false, 84, 156, 0, FACES_LEFT, STANDS, ON_GROUND, 6 }, { false, 153, 204, 0, FACES_DOWN, HOLDS, ON_GROUND, 15 } } },
    { RGB(8, 6, 16), RGB(22, 12, 16), RGB(8, 6, 12), RGB(10, 9, 11), true, MOTES_NONE, 0,
      { { true, 166, 182, 0, FACES_LEFT, STANDS, ON_GROUND, 14 } } },
    { RGB(1, 1, 5), RGB(8, 3, 16), RGB(3, 1, 8), RGB(6, 5, 9), false, MOTES_EMBERS, RGB(16, 6, 28),
      { { false, 95, 186, 0, FACES_DOWN, STANDS, ON_GROUND, 18 }, { false, 115, 156, 0, FACES_DOWN, STANDS, ON_GROUND, 6 },
        { false, 115, 216, 0, FACES_DOWN, STANDS, ON_GROUND, 6 } } },
    { RGB(9, 18, 30), RGB(29, 27, 22), RGB(10, 18, 10), RGB(17, 15, 8), false, MOTES_DUST, 0,
      { { true, 146, 184, 0, FACES_LEFT, WALKS, ON_GROUND, 18 }, { false, 140, 152, 34, FACES_DOWN, STANDS, HOVERS, 0 },
        { false, 140, 214, 42, FACES_DOWN, STANDS, HOVERS, 0 } } },
    { RGB(11, 9, 20), RGB(31, 20, 13), RGB(20, 13, 9), RGB(25, 19, 9), false, MOTES_DUST, RGB(31, 28, 14),
      { { false, 155, 180, 0, FACES_DOWN, STANDS, ON_GROUND, 8 } } },
    { RGB(2, 3, 10), RGB(8, 7, 16), RGB(3, 6, 7), RGB(6, 8, 6), true, MOTES_EMBERS, RGB(31, 16, 4),
      { { false, 115, 182, 0, FACES_DOWN, STANDS, ON_GROUND, 8 }, { true, 13, 156, 0, FACES_RIGHT, STANDS, ON_GROUND, 7 },
        { true, 12, 208, 0, FACES_LEFT, STANDS, ON_GROUND, 7 } } },
    { RGB(5, 5, 14), RGB(15, 13, 26), RGB(9, 8, 18), RGB(12, 11, 19), false, MOTES_LIGHTS, RGB(20, 18, 31),
      { { false, 162, 164, 24, FACES_DOWN, STANDS, HOVERS, 5 }, { false, 180, 206, 0, FACES_LEFT, STANDS, ON_GROUND, 8 },
        { false, 162, 186, 38, FACES_DOWN, STANDS, HOVERS, 0 } } },
    { RGB(9, 17, 29), RGB(27, 29, 31), RGB(9, 18, 13), RGB(10, 18, 7), false, MOTES_LIGHTS, RGB(31, 30, 20),
      { { false, 199, 182, 8, FACES_DOWN, STANDS, ON_GROUND, 14 } } },
    { RGB(2, 2, 6), RGB(7, 6, 12), RGB(4, 3, 7), RGB(8, 7, 9), false, MOTES_EMBERS, RGB(14, 28, 10),
      { { false, 183, 180, 0, FACES_DOWN, STANDS, ON_GROUND, 11 } } }
};
static const Scene camp_scene = {
    RGB(1, 2, 9), RGB(6, 7, 17), RGB(2, 5, 7), RGB(5, 8, 6), true, MOTES_EMBERS, RGB(31, 17, 5),
    { { false, 115, 168, 0, FACES_DOWN, STANDS, ON_GROUND, 8 } }
};

static const Scene *scene_now(void)
{
    return rift.node == NODE_CAMP ? &camp_scene : &scenes[rift.event % COUNT(scenes)];
}

/* How high the hills are at a place: between chance heights, evenly. */
static int hill_at(int x, unsigned layer, int wide, int high)
{
    unsigned seed = rift.event * 31u + layer * 7u;
    int from = (int)(hashed(seed + (unsigned)(x / wide)) % (unsigned)high);
    int next = (int)(hashed(seed + (unsigned)(x / wide) + 1) % (unsigned)high), part = x % wide;

    return from + (next - from) * part * part * (3 * wide - 2 * part) / (wide * wide * wide);
}

static void draw_ground(const Scene *scene)
{
    enum { SHADES = 8 };
    u16 dark = mixed(scene->ground, 0, 9), far = mixed(scene->hills, scene->low_sky, 7);

    for (int y = STAGE_TOP; y < STAGE_FOOT; y++) {
        for (int x = STAGE_LEFT; x < STAGE_RIGHT; x++) {
            bool on_ground = y >= HORIZON;
            unsigned whole = on_ground ? STAGE_FOOT - HORIZON : HORIZON - STAGE_TOP;
            unsigned at = (unsigned)(y - (on_ground ? HORIZON : STAGE_TOP)) * SHADES * 16 / whole;
            unsigned shade = (at / 16 + spread(x, y, at % 16)) * 2;
            u16 colour = on_ground ? mixed(scene->ground, dark, shade) : mixed(scene->sky, scene->low_sky, shade);

            if (!on_ground && y >= HORIZON - 4 - hill_at(x, 1, 44, 20)) {
                colour = far;
            }
            if (!on_ground && y >= HORIZON - 1 - hill_at(x, 2, 28, 11)) {
                colour = scene->hills;
            }
            if (on_ground && hashed((unsigned)(y * 256 + x)) % 23 == 0) {
                colour = mixed(colour, hashed((unsigned)(x * 7 + y)) % 2 != 0 ? white : 0, 3);
            }
            art_dot(to, x, y, colour);
        }
    }
}

static void draw_stars(void)
{
    enum { STARS = 26, HIGH = 30, SLOW = 24 };

    for (unsigned n = 0; n < STARS; n++) {
        unsigned chance = hashed(n + rift.event * 57u);
        int x = STAGE_LEFT + (int)(chance % (STAGE_RIGHT - STAGE_LEFT)), y = STAGE_TOP + 1 + (int)(chance / 512 % HIGH);

        lay_over(x, y, white, (clock / SLOW + n) % 5 == 0 ? 14 : 5 + n % 4);
    }
}

/* Light around a spot, that swells and fades. */
static void draw_glow(int x, int y, u16 colour)
{
    enum { SIZE = 34, SWING = 64 };
    int swing = (int)(clock % SWING), size = SIZE + (swing < SWING / 2 ? swing : SWING - swing) / 6;

    for (int down = -size; down <= size; down++) {
        for (int across = -size; across <= size; across++) {
            int away = across * across + down * down * 2, there = size * size - away;

            if (there > 0 && x + across >= STAGE_LEFT && x + across < STAGE_RIGHT && y + down >= STAGE_TOP
                && y + down < STAGE_FOOT) {
                unsigned part = (unsigned)(there * 9 * 16 / (size * size));

                lay_over(x + across, y + down, colour, part / 16 + spread(x + across, y + down, part % 16));
            }
        }
    }
}

static void draw_motes(Motes kind)
{
    enum { MOTES = 18, WIDE = STAGE_RIGHT - STAGE_LEFT, HIGH = STAGE_FOOT - STAGE_TOP };
    static const u16 colours[] = { 0, RGB(28, 31, 31), RGB(31, 18, 6), RGB(31, 31, 31), RGB(31, 28, 20) };

    for (unsigned n = 0; kind != MOTES_NONE && n < MOTES; n++) {
        unsigned chance = hashed(n * 13 + 5), slow = 2 + chance / 64 % 3, gone = clock / slow + chance / 1024 % HIGH;
        unsigned sway = (clock / 12 + n * 3) % 8, bright = 5 + (clock / 6 + n * 5) % 8;
        int x = (int)(chance % WIDE), y = (int)(gone % HIGH);

        if (kind == MOTES_DUST) {               /* across, with the wind */
            y = (int)(chance / 256 % HIGH);
            x = (int)((unsigned)x + gone) % WIDE;
            bright = 4 + n % 4;
        } else if (kind != MOTES_SNOW) {
            y = HIGH - 1 - y;
        }
        x += (int)(sway < 4 ? sway : 8 - sway);
        if (x < WIDE) {
            lay_over(STAGE_LEFT + x, STAGE_TOP + y, colours[kind], bright);
        }
    }
}

static void draw_actors(const Scene *scene, bool attacks)
{
    enum { FLASH = 48, EVERY = 8 };

    for (unsigned n = COUNT(scene->actors); n-- > 0;) {
        const Actor *actor = &scene->actors[n];
        const FigureLook *look = &(actor->enemy ? enemy_looks : person_looks)[actor->number];
        unsigned bob = (clock / 8 + n * 3) % 8;
        int y = FLOOR - actor->up;

        if (actor->x == 0) {
            continue;
        }
        if (actor->half_shadow != 0) {
            draw_shadow(actor->x, FLOOR, actor->half_shadow);
        }
        if (actor->hovers) {
            y -= (int)(bob < 4 ? bob : 8 - bob);
        }
        draw_figure(look, actor->x, y, actor->animation, actor->facing,
                    attacks && clock < FLASH && clock / EVERY % 2 == 0 ? 10 : 0);
    }
}

static void draw_life(int x, int y, const Character *who)
{
    enum { WIDE = 18 };
    unsigned full = who->hp_most_with_gear != 0 ? who->hp * (WIDE - 2u) / who->hp_most_with_gear : 0;
    u16 colour = who->hp * 4u <= who->hp_most_with_gear ? bad_red : who->hp * 2u <= who->hp_most_with_gear ? gold : good_green;

    for (int down = 0; down < 4; down++) {
        for (int across = 0; across < WIDE; across++) {
            bool rim = down == 0 || down == 3 || across == 0 || across == WIDE - 1;

            stage_dot(x - WIDE / 2 + across, y + down, rim ? RGB(1, 1, 3) : across <= (int)full ? colour : RGB(7, 7, 9));
        }
    }
}

enum { PARTY_X = 92, PARTY_APART = 27 };

/* They come in from the left; on the page of what came of it they are there. */
static void draw_team(bool comes)
{
    enum { WALK = 56 };

    for (unsigned n = rift_members(); n-- > 0;) {
        const Character *who = member_of(n);
        int x = PARTY_X - (int)n * PARTY_APART, left = comes && clock < WALK ? (int)(WALK - clock) * 3 / 2 : 0;

        draw_shadow(x - left, FLOOR, 8);
        draw_figure(&character_looks[who->number], x - left, FLOOR, left != 0 ? WALKS : STANDS, FACES_RIGHT, 0);
        if (left == 0) {
            draw_life(x, FLOOR + 2, who);
        }
    }
}

/* ---- what a deed looks like ---- */

static u16 deed_colour(unsigned deed, bool good)
{
    return !good ? bad_red : deed == DOES_HEAL ? good_green : deed == DOES_CRYSTALS ? RGB(27, 17, 31)
         : deed == DOES_LIFE || deed == DOES_FIGURE ? RGB(12, 26, 31) : gold;
}

/* Small stars that rise from everybody. */
static void draw_rising(u16 colour, unsigned later)
{
    enum { STARS = 10, HIGH = 46, LASTS = 110 };

    if (clock < later || clock > later + LASTS) {
        return;
    }
    for (unsigned n = 0; n < rift_members() * STARS; n++) {
        unsigned chance = hashed(n * 29 + later), up = (clock - later) * (2 + chance % 3) / 4;
        int x = PARTY_X - (int)(n / STARS) * PARTY_APART + (int)(chance / 16 % 23) - 11;
        int y = FLOOR - (int)(chance / 512 % 14) - (int)up;
        unsigned part = up < HIGH ? 15 - up * 12 / HIGH : 0;

        for (int arm = -1; part != 0 && arm <= 1; arm++) {
            if (y + arm >= STAGE_TOP && y + arm < STAGE_FOOT) {
                lay_over(x, y + arm, arm == 0 ? white : colour, part);
                lay_over(x + arm, y, arm == 0 ? white : colour, part);
            }
        }
    }
}

/* The whole stage in a colour that fades; `shakes` also throws its lines about. */
static void draw_blow(u16 colour, bool shakes)
{
    enum { LASTS = 28 };
    unsigned part = clock < LASTS ? (LASTS - clock) * 9 / LASTS : 0;
    int aside = shakes && clock < LASTS ? (clock / 3 % 2 != 0 ? 1 : -1) * (int)(1 + (LASTS - clock) / 10) : 0;

    for (int y = STAGE_TOP; part != 0 && y < STAGE_FOOT; y++) {
        if (aside != 0) {
            u32 line[STAGE_RIGHT - STAGE_LEFT];

            memcpy(line, &to->dots[y][STAGE_LEFT], sizeof line);
            for (int x = 0; x < STAGE_RIGHT - STAGE_LEFT; x++) {
                int from = x + aside;

                from = from < 0 ? 0 : from >= STAGE_RIGHT - STAGE_LEFT ? STAGE_RIGHT - STAGE_LEFT - 1 : from;
                to->dots[y][STAGE_LEFT + x] = line[from];
            }
        }
        for (int x = STAGE_LEFT; x < STAGE_RIGHT; x++) {
            lay_over(x, y, colour, part);
        }
    }
}

/* ---- the windows ---- */

static void draw_window(int y, unsigned rows)
{
    const ArtBox box = { WINDOW_X, (s16)y, 30, (u8)rows };

    art_window(to, &box, game.settings.window_design);
}

/* A line that is brightest in the middle. */
static void draw_rule(int y)
{
    enum { HALF = (TEXT_END - TEXT_X) / 2, CENTRE = TEXT_X + HALF };

    for (int x = -HALF; x <= HALF; x++) {
        lay_over(CENTRE + x, y, RGB(24, 26, 31), (unsigned)(12 - (x < 0 ? -x : x) * 11 / HALF));
        lay_over(CENTRE + x, y + 1, 0, 6);
    }
    for (int x = -2; x <= 2; x++) {
        for (int down = -2; down <= 2; down++) {
            if ((x < 0 ? -x : x) + (down < 0 ? -down : down) <= 2) {
                art_dot(to, CENTRE + x, y + down, x == 0 && down == 0 ? white : gold);
            }
        }
    }
}

/* The band behind the line that the hand is at. */
static void draw_band(int y, int high)
{
    enum { SWING = 48 };
    unsigned swing = clock % SWING, part = 3 + (swing < SWING / 2 ? swing : SWING - swing) / 9;

    for (int row = 0; row < high; row++) {
        for (int x = TEXT_X - 4; x < TEXT_END + 4; x++) {
            unsigned edge = (unsigned)(TEXT_END + 4 - x), here = edge < 48 ? part * edge / 48 : part;

            lay_over(x, y + row, RGB(14, 20, 31), here + (row == 0 || row == high - 1 ? 2 : 0));
        }
    }
}

static void draw_title(const char *title)
{
    enum { X = STAGE_LEFT + 6, Y = STAGE_TOP + 4 };
    int wide = large_width(title);

    for (int y = STAGE_TOP; y < Y + 15; y++) {
        for (int x = STAGE_LEFT; x < X + wide + 32 && x < STAGE_RIGHT; x++) {
            int past = x - X - wide;

            lay_over(x, y, 0, past <= 0 ? 9 : (unsigned)(9 - past * 9 / 32));
        }
    }
    large_at(X, Y, title, gold);
}

static void draw_stage(const char *title, bool comes, bool attacks)
{
    const Scene *scene = scene_now();
    const Actor *first = &scene->actors[0];

    draw_window(0, 11);
    draw_ground(scene);
    if (scene->stars) {
        draw_stars();
    }
    if (scene->glow != 0) {
        draw_glow(first->x, FLOOR - 16 - first->up, scene->glow);
    }
    draw_actors(scene, attacks);
    draw_team(comes);
    draw_motes((Motes)scene->motes);
    draw_title(title);
}

/* The page's own time: from the start when another page or another event comes up. */
static void keep_time(void)
{
    static unsigned page, event, node;
    unsigned node_now = rift.run.act * 100u + rift.run.rows_done;

    clock++;
    if (page != rift.page || event != rift.event || node != node_now || rift.turns == 0) {
        page = rift.page;
        event = rift.event;
        node = node_now;
        clock = 0;
    }
}

/* ---- the choices ---- */

static void deed_words(char *words, size_t size, Deed deed, int amount)
{
    unsigned much = (unsigned)(amount < 0 ? -amount : amount);

    switch (deed) {
    case DOES_HEAL: snprintf(words, size, "+%u%% HP", much); break;
    case DOES_HURT: snprintf(words, size, "-%u%% HP", much); break;
    case DOES_MONEY: snprintf(words, size, "%s%u G", amount < 0 ? "-" : "+", (unsigned)rift_event_money(amount)); break;
    case DOES_CRYSTALS: snprintf(words, size, "%u Time Crystals", much); break;
    case DOES_LEVEL: snprintf(words, size, "Gain a level"); break;
    case DOES_LIFE: snprintf(words, size, "%s%u%% max HP", amount < 0 ? "-" : "+", much); break;
    case DOES_CARDS: snprintf(words, size, amount == CARDS_SKILLS ? "Learn a skill" : "Rare upgrade"); break;
    case DOES_POWER: snprintf(words, size, "New power"); break;
    case DOES_FIGHT: snprintf(words, size, "Elite battle"); break;
    case DOES_FIGURE: snprintf(words, size, "%s%u to one stat", amount < 0 ? "-" : "+", much); break;
    default: snprintf(words, size, "Nothing happens"); break;
    }
}

static bool is_good(Deed deed, int amount)
{
    return deed != DOES_HURT && deed != DOES_FIGHT && (amount >= 0 || deed == DOES_CARDS);
}

static void with_odds(char *line, size_t size, unsigned odds, const char *words)
{
    if (odds != 0) {
        snprintf(line, size, "%u%%: %s", odds, words);
    } else {
        snprintf(line, size, "%s", words);
    }
}

/* What the choice under the hand can bring: both things that it does, or either with its likelihood. */
static void draw_brings(int y, const EventChoice *choice)
{
    enum { WORDS = 40 };
    bool chance = choice->odds < 100;
    Deed one = (Deed)choice->good.deed, two = (Deed)(chance ? choice->bad.deed : choice->good.deed_2);
    int one_size = choice->good.amount, two_size = chance ? choice->bad.amount : choice->good.amount_2;
    char words[WORDS], line[WORDS + 16];

    deed_words(words, sizeof words, one, one_size);
    with_odds(line, sizeof line, chance ? choice->odds : 0, words);
    large_at(TEXT_X, y, line, one == DOES_NONE ? soft : deed_colour(one, is_good(one, one_size)));
    if (chance || two != DOES_NONE) {
        deed_words(words, sizeof words, two, two_size);
        with_odds(line, sizeof line, chance ? 100u - choice->odds : 0, words);
        large_at(TEXT_END - large_width(line), y, line, two == DOES_NONE ? soft : deed_colour(two, is_good(two, two_size)));
    }
}

/* At the end of a choice's line: its price, or how likely it goes well, or that there will be blood. */
static void draw_tag(int y, const EventChoice *choice, bool there)
{
    char tag[24] = "";
    u16 colour = soft;

    if (choice->odds < 100) {
        snprintf(tag, sizeof tag, "%u%%", choice->odds);
    } else if (choice->good.deed == DOES_MONEY && choice->good.amount < 0) {
        snprintf(tag, sizeof tag, "%u G", (unsigned)rift_event_money(choice->good.amount));
        colour = there ? gold : bad_red;
    } else if (choice->good.deed == DOES_FIGHT) {
        snprintf(tag, sizeof tag, "Battle");
        colour = bad_red;
    }
    large_at(TEXT_END - large_width(tag), y, tag, colour);
}

static void draw_money(void)
{
    char text[24];

    snprintf(text, sizeof text, "%u G", (unsigned)game.money);
    large_at(STAGE_RIGHT - 6 - large_width(text), STAGE_TOP + 4, text, white);
}

void rift_draw_camp(ArtScreen *screen)
{
    enum { SAYS_Y = 98, RULE_Y = 116, CHOICES_Y = 122, DOWN = 16, SECOND_RULE_Y = 190, BRINGS_Y = 196, HAND_X = 44 };
    static const struct { const char *label, *brings; bool good; } lines[CAMP_LINES] = {
        [CAMP_REST] = { "Rest by the fire", "Everyone recovers 60% HP and MP", true },
        [CAMP_TRAIN] = { "Train together", "Everyone gains a level", true },
        [CAMP_STUDY] = { "Study a technique", "Learn one new skill of your choice", true },
        [CAMP_PARTY] = { "Equipment and items", "You can still rest or train afterwards", false }
    };

    to = screen;
    keep_time();
    draw_stage("Campfire", true, false);
    draw_money();
    draw_window(WINDOW_Y, 16);
    large_lines(SAYS_Y, "All is quiet here. What will you do?", clock * 2);
    draw_rule(RULE_Y);
    for (unsigned n = 0; n < CAMP_LINES; n++) {
        int y = CHOICES_Y + (int)n * DOWN;

        if (n == rift.chosen) {
            draw_band(y - 2, DOWN);
            art_hand(to, HAND_X, y);
        }
        large_at(HAND_X + 2, y, lines[n].label, rift_line_there(n) ? white : soft);
    }
    draw_rule(SECOND_RULE_Y);
    large_at(TEXT_X, BRINGS_Y, lines[rift.chosen % CAMP_LINES].brings,
             !lines[rift.chosen % CAMP_LINES].good ? soft : rift.chosen == CAMP_REST ? good_green : gold);
}

void rift_draw_event(ArtScreen *screen)
{
    enum { SAYS_Y = 98, RULE_Y = 131, CHOICES_Y = 138, DOWN = 16, SECOND_RULE_Y = 190, BRINGS_Y = 196, HAND_X = 44 };
    const RiftEvent *event = &rift_events[rift.event];

    to = screen;
    keep_time();
    draw_stage(event->title, true, false);
    draw_money();
    draw_window(WINDOW_Y, 16);
    large_lines(SAYS_Y, event->says, clock * 2);
    draw_rule(RULE_Y);
    for (unsigned n = 0; n < EVENT_CHOICES; n++) {
        int y = CHOICES_Y + (int)n * DOWN;
        bool there = rift_line_there(n);

        if (n == rift.chosen) {
            draw_band(y - 2, DOWN);
            art_hand(to, HAND_X, y);
        }
        large_at(HAND_X + 2, y, event->choices[n].label, there ? white : soft);
        draw_tag(y, &event->choices[n], there);
    }
    draw_rule(SECOND_RULE_Y);
    draw_brings(BRINGS_Y, &event->choices[rift.chosen % EVENT_CHOICES]);
}

void rift_draw_told(ArtScreen *screen)
{
    enum { SAYS_Y = 98, RULE_Y = 131, FIRST_Y = 140, DOWN = 17, GO_Y = 192, HAND_X = 44, FIRST_AT = 24, NEXT_AT = 16 };
    bool fight = rift.follows == NODE_ELITE, hurts = false;
    unsigned line = 0;

    to = screen;
    keep_time();
    draw_stage(rift.node == NODE_CAMP ? "Campfire" : rift_events[rift.event].title, false, fight);
    for (unsigned n = 0; n < rift.told_lines; n++) {
        if (rift.told_good[n]) {
            draw_rising(deed_colour(rift.told_deed[n], true), n * NEXT_AT);
        }
        hurts |= rift.told_deed[n] == DOES_HURT;
    }
    if (hurts || fight) {
        draw_blow(hurts ? RGB(31, 4, 2) : white, true);
    }
    draw_window(WINDOW_Y, 16);
    large_lines(SAYS_Y, rift.event_says != NULL ? rift.event_says : "", clock * 2);
    draw_rule(RULE_Y);
    for (; line < rift.told_lines; line++) {
        if (clock >= FIRST_AT + line * NEXT_AT) {
            large_at(TEXT_X, FIRST_Y + (int)line * DOWN, rift.told[line],
                     deed_colour(rift.told_deed[line], rift.told_good[line]));
        }
    }
    if ((fight || rift.follows == NODE_SHRINE) && clock >= FIRST_AT + line * NEXT_AT) {
        large_at(TEXT_X, FIRST_Y + (int)line * DOWN, fight ? "An elite battle begins!" : "Choose what you take with you",
                 fight ? bad_red : gold);
    } else if (rift.told_lines == 0 && clock >= FIRST_AT) {
        large_at(TEXT_X, FIRST_Y, "Nothing else happens", soft);
    }
    draw_band(GO_Y - 2, DOWN - 1);
    art_hand(to, HAND_X, GO_Y);
    large_at(HAND_X + 2, GO_Y, fight ? "Fight!" : "Continue", white);
}
