/* rift_paint.c: what the rift's pages are painted with (rift_paint.h). */
#include <stdio.h>
#include <string.h>

#include "data/field_figures_tables.h"
#include "rift/rift_parts.h"
#include "rift/rift_paint.h"
#include "system/game.h"

ArtScreen *paint_to;
unsigned paint_clock;
int stage_foot = 80, stage_horizon = 54, stage_floor = 73;
static unsigned scene_seed;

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
u16 paint_mixed(u16 one, u16 other, unsigned part)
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
    if (x >= STAGE_LEFT && x < STAGE_RIGHT && y >= STAGE_TOP && y < stage_foot) {
        art_dot(paint_to, x, y, colour);
    }
}

/* Lays a colour over what is there already, `part` of 16. */
void paint_over(int x, int y, u16 colour, unsigned part)
{
    u32 *dot, was;
    unsigned red, green, blue;

    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_LINES) {
        return;
    }
    dot = &paint_to->dots[y][x];
    was = *dot;
    red = ((was >> 16 & 255) * (16 - part) + (colour & 31u) * 8 * part) / 16;
    green = ((was >> 8 & 255) * (16 - part) + (colour >> 5 & 31u) * 8 * part) / 16;
    blue = ((was & 255) * (16 - part) + (colour >> 10 & 31u) * 8 * part) / 16;
    *dot = (was & 0xFF000000u) | red << 16 | green << 8 | blue;
}

/* ---- letters: the large ones, in any colour ---- */

int paint_width(const char *text)
{
    static ArtScreen aside;

    return art_text_large(&aside, 0, 0, text, COLOUR_LARGE);
}

void paint_text(int x, int y, const char *text, u16 tint)
{
    enum { ROWS = 16 };
    static ArtScreen aside;

    memset(aside.dots, 0, ROWS * sizeof aside.dots[0]);
    (void)art_text_large(&aside, 0, 0, text, COLOUR_LARGE);
    for (int row = 0; row < ROWS && y + row < SCREEN_LINES; row++) {
        for (int column = 0; x + column < SCREEN_WIDTH; column++) {
            u32 dot = aside.dots[row][column];

            if (dot != 0) {
                paint_to->dots[y + row][x + column] = (dot & 0xFF000000u) | (dot >> 16 & 255) * (tint & 31u) / 31 << 16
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
        if (paint_width(line) > wide) {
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
static int even_width(const char *text, int most)
{
    enum { LESS = 8, KEPT = 4 };
    static struct { unsigned sum; int most, wide; } known[KEPT];
    static unsigned last;
    unsigned sum = 5381, lines;
    int wide = most;

    for (const char *letter = text; *letter != 0; letter++) {
        sum = sum * 33 ^ (u8)*letter;
    }
    for (unsigned n = 0; n < KEPT; n++) {
        if (known[n].sum == sum && known[n].most == most) {
            return known[n].wide;
        }
    }
    lines = lines_of(text, most);
    while (lines > 1 && wide > LESS * LESS && lines_of(text, wide - LESS) == lines) {
        wide -= LESS;
    }
    last = (last + 1) % KEPT;
    known[last].sum = sum;
    known[last].most = most;
    known[last].wide = wide;
    return wide;
}

/* Broken between words where the window ends; only the first `letters` are there yet. */
int paint_lines(int x, int y, int end, const char *text, u16 tint, unsigned letters)
{
    enum { DOWN = 15 };

    int wide = even_width(text, end - x);

    while (*text != 0 && letters > 0) {
        char line[LINE];
        size_t fits = line_length(text, wide);

        snprintf(line, sizeof line, "%.*s", (int)(fits < letters ? fits : letters), text);
        paint_text(x, y, line, tint);
        letters -= (unsigned)(fits < letters ? fits : letters);
        text += fits;
        text += strspn(text, " ");
        y += DOWN;
    }
    return y;
}

/* ---- figures ---- */

void paint_shadow(int x, int y, int half)
{
    for (int down = -2; down <= 2; down++) {
        for (int across = -half; across <= half; across++) {
            if (across * across * 4 + down * down * half * half <= half * half * 4 && x + across >= STAGE_LEFT
                && x + across < STAGE_RIGHT) {
                paint_over(x + across, y + down, 0, 7);
            }
        }
    }
}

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
    at = paint_clock % whole;
    while (at > times[step]) {
        at -= times[step++] + 1u;
    }
    return poses[step];
}

/* How far over the ground a figure is that flies: from its lowest dots to its feet. */
int paint_figure_height(const FigureLook *look, unsigned facing)
{
    unsigned count = look_sprites(look->size);
    const PoseSprite *sprites = figure_pose(look, pose_now(look, STANDS, facing));
    Bytes figure = block(&figure_tiles, look->figure);
    const Tile *tiles = (const Tile *)(const void *)figure.at;
    int lowest = -SCREEN_LINES;

    for (unsigned at = 0; at < count * 4 * 64; at++) {
        const PoseSprite *sprite = &sprites[at / (4 * 64)];
        unsigned part = at / 64 % 4, row = at / 8 % 8, number = sprite->tiles[part] & POSE_TILE;
        int y = sprite->dy + (int)(part / 2 * 8 + row);

        if (y > lowest && number < figure.size / sizeof *tiles && tiles[number].dots[row][at % 8] != 0) {
            lowest = y;
        }
    }
    return lowest < 0 ? -lowest : 0;
}

void paint_figure(const FigureLook *look, int x, int y, unsigned animation, unsigned facing, u16 over, unsigned part)
{
    static const u16 metal[] = { RGB(9, 10, 13), RGB(19, 20, 24), RGB(30, 30, 31) };     /* what they hold */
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
                u16 colour = dot <= FIGURE_COLOURS ? figure_colours[look->colours][dot - 1] : metal[dot - FIGURE_COLOURS - 1];

                stage_dot(x + sprites[n].dx + (int)(at / 64 % 2 * 8 + (wanted & POSE_TILE_FLIPPED ? 7 - column : column)),
                          y + sprites[n].dy + (int)(at / 128 * 8 + row), part != 0 ? paint_mixed(colour, over, part) : colour);
            }
        }
    }
}

/* ---- the time gate ---- */

enum { GATE_DOTS = 64, GATE_HIGH = 60, GATE_FEET = 24 };        /* the row of its picture that its feet are in */

/* One of the two people that a gate is made of, by the numbers of its colours. */
static void read_gate(u8 dots[GATE_DOTS][GATE_DOTS], const FigureLook *look)
{
    unsigned count = look_sprites(look->size);
    Bytes figure = block(&figure_tiles, look->figure);
    const Tile *tiles = (const Tile *)(const void *)figure.at;
    const PoseSprite *sprites = figure_pose(look, pose_now(look, STANDS, FACES_DOWN));

    for (unsigned n = count; n-- > 0;) {
        for (unsigned at = 0; at < 4 * 64; at++) {
            u16 wanted = sprites[n].tiles[at / 64];
            unsigned number = wanted & POSE_TILE, row = at / 8 % 8, column = at % 8;
            u8 dot = number < figure.size / sizeof *tiles ? tiles[number].dots[row][column] : 0;
            int x = GATE_DOTS / 2 + sprites[n].dx + (int)(at / 64 % 2 * 8 + (wanted & POSE_TILE_FLIPPED ? 7 - column : column));
            int y = GATE_FEET + sprites[n].dy + (int)(at / 128 * 8 + row);

            if (dot != 0 && x >= 0 && x < GATE_DOTS && y >= 0 && y < GATE_DOTS) {
                dots[y][x] = dot;
            }
        }
    }
}

/* So high as the stage has room for. Its shades lie in a ring, and going round in it is what makes a gate turn; the last two
   are not among a figure's own colours. */
static void draw_gate(int middle, u16 light, unsigned flash)
{
    enum { SHADES = FIGURE_COLOURS + 2, A_SHADE = 5, FREE = 8, HALO = 14, FINE = 3, BOB = 4 };
    static u8 dots[GATE_DOTS][GATE_DOTS];
    static bool there;
    const int room = stage_foot - STAGE_TOP - FREE, high = room < GATE_HIGH ? room : GATE_HIGH, reach = high / 2 + HALO;
    const unsigned bob = paint_clock / 8 % (2 * BOB);
    const int centre = stage_foot - FREE / 2 - high / 2 + (bob < BOB ? 0 : 1);
    u16 shades[SHADES];

    if (!there) {
        read_gate(dots, &person_looks[GATE_ABOVE]);
        read_gate(dots, &person_looks[GATE_BELOW]);
        there = true;
    }
    memcpy(shades, figure_colours[person_looks[GATE_ABOVE].colours], FIGURE_COLOURS * sizeof *shades);
    shades[FIGURE_COLOURS] = shades[3];         /* down again as it went up */
    shades[FIGURE_COLOURS + 1] = shades[2];
    for (int down = -reach; down <= reach; down++) {
        for (int across = -reach; across <= reach; across++) {
            int left = reach * reach - across * across - down * down, x = middle + across, y = centre + down;

            if (left > 0 && x >= STAGE_LEFT && x < STAGE_RIGHT && y >= STAGE_TOP && y < stage_foot) {
                unsigned part = (unsigned)(left * 20 * 16 / (reach * reach));

                paint_over(x, y, light, part / 16 + spread(x, y, part % 16));
            }
        }
    }
    for (int at = 0; at < high * (high + 2); at++) {
        int row = at / (high + 2), column = at % (high + 2);
        unsigned sum[3] = { 0 }, hits = 0;

        for (int fine = 0; fine < FINE * FINE; fine++) {        /* a smaller one has the middle of the shades it covers */
            int from_x = GATE_DOTS / 2 + ((column * 2 - high - 2) * FINE + fine % FINE * 2 + 1) * GATE_HIGH / (2 * FINE * high);
            int from_y = 2 + (row * FINE + fine / FINE) * GATE_HIGH / (FINE * high);
            u8 dot = from_x >= 0 && from_x < GATE_DOTS && from_y < GATE_DOTS ? dots[from_y][from_x] : 0;

            if (dot != 0) {
                u16 colour = shades[(dot - 1u + paint_clock / A_SHADE) % SHADES];

                sum[0] += colour & 31;
                sum[1] += colour >> 5 & 31;
                sum[2] += colour >> 10 & 31;
                hits++;
            }
        }
        if (hits * 2 > FINE * FINE) {
            u16 colour = RGB(sum[0] / hits, sum[1] / hits, sum[2] / hits);

            stage_dot(middle - high / 2 - 1 + column, centre - high / 2 + row, paint_mixed(colour, white, flash));
        }
    }
}

/* ---- small pictures ---- */

typedef struct IconInk { char letter; u16 colour; } IconInk;
static const IconInk inks[] = {         /* 15 bits, red lowest */
    { 'w', 0x7FFF }, { 'g', 0x5294 }, { 'd', 0x2108 }, { 'r', 0x10DF }, { 'o', 0x12BF }, { 'y', 0x2BBF }, { 'b', 0x112F },
    { 'c', 0x7F6A }, { 'l', 0x7FD8 }, { 'n', 0x3B26 }, { 'p', 0x6D74 }
};
static const char *const icons[NODE_KINDS][ICON] = {
    [NODE_BATTLE] = { "w.........w", "gw.......wg", ".gw.....wg.", "..gw...wg..", "...gw.wg...", "....gwg....",
                      "...wg.gw...", "b.wg...gw.b", ".bg.....gb.", ".bb.....bb.", "b..b...b..b" },
    [NODE_ELITE] = { "..rrrrrrr..", ".rwwwwwwwr.", "rwwwwwwwwwr", "rwddwwwddwr", "rwddwwwddwr", "rwwwwdwwwwr",
                     ".rwwdddwwr.", "..rwwwwwr..", "..rwdwdwr..", "..rwdwdwr..", "...rrrrr..." },
    [NODE_BOSS] = { "r.........r", "rr.......rr", "ryr.rrr.ryr", "rrrrrrrrrrr", ".rrrrrrrrr.", ".ryyrrryyr.",
                    ".rrydrdyrr.", ".rrrrrrrrr.", "..rwrwrwr..", "...rrrrr...", "....rrr...." },
    [NODE_SHOP] = { "....ooo....", "...o...o...", "...ooooo...", "..bbbbbbb..", ".bbbbybbbb.", ".bbyyyyybb.",
                    ".bbybybbbb.", ".bbyyyyybb.", ".bbbbybybb.", ".bbyyyyybb.", "..bbbbbbb.." },
    [NODE_EVENT] = { "...ccccc...", "..ccccccc..", ".ccc...ccc.", ".ccc...ccc.", ".......ccc.", ".....cccc..",
                     "....ccc....", "....ccc....", "...........", "....ccc....", "....ccc...." },
    [NODE_SHRINE] = { ".....l.....", "....lpl....", "....lpl....", "...lpppl...", "..lppwppl..", "..lpwwppl..",
                      "..lppwppl..", "...lpppl...", "....lpl....", "....lpl....", ".....l....." },
    [NODE_CAMP] = { ".....r.....", "....rr.....", "....rrr.r..", "..r.roor...", "..rroyorr..", ".rroyyyorr.",
                    ".rooyyyoor.", "..rroyorr..", "bb.rrrr..bb", "..bbbbbbb..", "bbb.....bbb" },
    [NODE_CHEST] = { "...........", ".ooooooooo.", "obbbbbbbbbo", "obbbbbbbbbo", "ooooyyyoooo", "obbbydybbbo",
                     "obbbyyybbbo", "obbbbbbbbbo", "obbbbbbbbbo", "ooooooooooo", "..........." }
};

void paint_icon(int x, int y, NodeKind kind, bool dim)
{
    for (int row = 0; row < ICON; row++) {
        for (int column = 0; column < ICON; column++) {
            char letter = icons[kind][row][column];

            for (unsigned n = 0; n < COUNT(inks); n++) {
                if (inks[n].letter == letter) {
                    u16 colour = inks[n].colour;

                    art_dot(paint_to, x + column, y + row, dim ? (u16)((colour >> 1) & 0x3DEF) : colour);
                }
            }
        }
    }
}

/* How high the hills are at a place: between chance heights, evenly. */
static int hill_at(int x, unsigned layer, int wide, int high)
{
    unsigned seed = scene_seed * 31u + layer * 7u;
    int from = (int)(hashed(seed + (unsigned)(x / wide)) % (unsigned)high);
    int next = (int)(hashed(seed + (unsigned)(x / wide) + 1) % (unsigned)high), part = x % wide;

    return from + (next - from) * part * part * (3 * wide - 2 * part) / (wide * wide * wide);
}

static void draw_ground(const Scene *scene)
{
    enum { SHADES = 8 };
    u16 dark = paint_mixed(scene->ground, 0, 9), far = paint_mixed(scene->hills, scene->low_sky, 7);

    for (int y = STAGE_TOP; y < stage_foot; y++) {
        for (int x = STAGE_LEFT; x < STAGE_RIGHT; x++) {
            bool on_ground = y >= stage_horizon;
            unsigned whole = on_ground ? stage_foot - stage_horizon : stage_horizon - STAGE_TOP;
            unsigned at = (unsigned)(y - (on_ground ? stage_horizon : STAGE_TOP)) * SHADES * 16 / whole;
            unsigned shade = (at / 16 + spread(x, y, at % 16)) * 2;
            u16 colour = on_ground ? paint_mixed(scene->ground, dark, shade) : paint_mixed(scene->sky, scene->low_sky, shade);

            if (!on_ground && y >= stage_horizon - 4 - hill_at(x, 1, 44, 20)) {
                colour = far;
            }
            if (!on_ground && y >= stage_horizon - 1 - hill_at(x, 2, 28, 11)) {
                colour = scene->hills;
            }
            if (on_ground && hashed((unsigned)(y * 256 + x)) % 23 == 0) {
                colour = paint_mixed(colour, hashed((unsigned)(x * 7 + y)) % 2 != 0 ? white : 0, 3);
            }
            art_dot(paint_to, x, y, colour);
        }
    }
}

static void draw_stars(void)
{
    enum { STARS = 34, SLOW = 24 };
    const unsigned high = (unsigned)(stage_horizon - STAGE_TOP) * 2 / 3;

    for (unsigned n = 0; n < STARS; n++) {
        unsigned chance = hashed(n + scene_seed * 57u);
        int x = STAGE_LEFT + (int)(chance % (STAGE_RIGHT - STAGE_LEFT)), y = STAGE_TOP + 1 + (int)(chance / 512 % high);

        paint_over(x, y, white, (paint_clock / SLOW + n) % 5 == 0 ? 14 : 5 + n % 4);
    }
}

/* Light around a spot, that swells and fades. */
void paint_glow(int x, int y, u16 colour)
{
    enum { SIZE = 34, SWING = 64 };
    int swing = (int)(paint_clock % SWING), size = SIZE + (swing < SWING / 2 ? swing : SWING - swing) / 6;

    for (int down = -size; down <= size; down++) {
        for (int across = -size; across <= size; across++) {
            int away = across * across + down * down * 2, there = size * size - away;

            if (there > 0 && x + across >= STAGE_LEFT && x + across < STAGE_RIGHT && y + down >= STAGE_TOP
                && y + down < stage_foot) {
                unsigned part = (unsigned)(there * 9 * 16 / (size * size));

                paint_over(x + across, y + down, colour, part / 16 + spread(x + across, y + down, part % 16));
            }
        }
    }
}

static void draw_motes(Motes kind)
{
    enum { MOTES = 18, WIDE = STAGE_RIGHT - STAGE_LEFT };
    const unsigned high = (unsigned)(stage_foot - STAGE_TOP);
    static const u16 colours[] = { 0, RGB(28, 31, 31), RGB(31, 18, 6), RGB(31, 31, 31), RGB(31, 28, 20) };

    for (unsigned n = 0; kind != MOTES_NONE && n < MOTES; n++) {
        unsigned chance = hashed(n * 13 + 5), slow = 2 + chance / 64 % 3, gone = paint_clock / slow + chance / 1024 % high;
        unsigned sway = (paint_clock / 12 + n * 3) % 8, bright = 5 + (paint_clock / 6 + n * 5) % 8;
        int x = (int)(chance % WIDE), y = (int)(gone % high);

        if (kind == MOTES_DUST) {               /* across, with the wind */
            y = (int)(chance / 256 % high);
            x = (int)((unsigned)x + gone) % WIDE;
            bright = 4 + n % 4;
        } else if (kind != MOTES_SNOW) {
            y = (int)high - 1 - y;
        }
        x += (int)(sway < 4 ? sway : 8 - sway);
        if (x < WIDE) {
            paint_over(STAGE_LEFT + x, STAGE_TOP + y, colours[kind], bright);
        }
    }
}

static bool is_gate(const Actor *actor)
{
    return !actor->enemy && actor->number == GATE_ABOVE;
}

static void draw_actors(const Scene *scene, bool attacks)
{
    enum { FLASH = 48, EVERY = 8 };

    for (unsigned n = COUNT(scene->actors); n-- > 0;) {
        const Actor *actor = &scene->actors[n];
        const FigureLook *look = &(actor->enemy ? enemy_looks : person_looks)[actor->number];
        unsigned bob = (paint_clock / 8 + n * 3) % 8;
        int y = stage_floor - actor->up;

        if (actor->x == 0) {
            continue;
        }
        if (actor->half_shadow != 0) {
            paint_shadow(actor->x, stage_floor, actor->half_shadow);
        }
        if (is_gate(actor)) {
            draw_gate(actor->x, scene->glow, attacks && paint_clock < FLASH && paint_clock / EVERY % 2 == 0 ? 10 : 0);
            continue;
        }
        if (actor->hovers) {
            y -= (int)(bob < 4 ? bob : 8 - bob);
        }
        paint_figure(look, actor->x, y, actor->animation, actor->facing,
                    white, attacks && paint_clock < FLASH && paint_clock / EVERY % 2 == 0 ? 10 : 0);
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
void paint_party(bool comes, unsigned animation)
{
    enum { WALK = 56 };

    for (unsigned n = rift_members(); n-- > 0;) {
        const Character *who = member_of(n);
        int x = PARTY_X - (int)n * PARTY_APART, left = comes && paint_clock < WALK ? (int)(WALK - paint_clock) * 3 / 2 : 0;

        paint_shadow(x - left, stage_floor, 8);
        paint_figure(&character_looks[who->number], x - left, stage_floor, left != 0 ? WALKS : animation,
                     left != 0 || animation == STANDS ? FACES_RIGHT : FACES_DOWN, 0, 0);
        if (left == 0) {
            draw_life(x, stage_floor + 2, who);
        }
    }
}

/* Small stars that rise from everybody. */
void paint_rising(u16 colour, unsigned later)
{
    enum { STARS = 10, HIGH = 46, LASTS = 110 };

    if (paint_clock < later || paint_clock > later + LASTS) {
        return;
    }
    for (unsigned n = 0; n < rift_members() * STARS; n++) {
        unsigned chance = hashed(n * 29 + later), up = (paint_clock - later) * (2 + chance % 3) / 4;
        int x = PARTY_X - (int)(n / STARS) * PARTY_APART + (int)(chance / 16 % 23) - 11;
        int y = stage_floor - (int)(chance / 512 % 14) - (int)up;
        unsigned part = up < HIGH ? 15 - up * 12 / HIGH : 0;

        for (int arm = -1; part != 0 && arm <= 1; arm++) {
            if (y + arm >= STAGE_TOP && y + arm < stage_foot) {
                paint_over(x, y + arm, arm == 0 ? white : colour, part);
                paint_over(x + arm, y, arm == 0 ? white : colour, part);
            }
        }
    }
}

/* The whole stage in a colour that fades; `shakes` also throws its lines about. */
void paint_blow(u16 colour, bool shakes)
{
    enum { LASTS = 28 };
    unsigned part = paint_clock < LASTS ? (LASTS - paint_clock) * 9 / LASTS : 0;
    int aside = shakes && paint_clock < LASTS ? (paint_clock / 3 % 2 != 0 ? 1 : -1) * (int)(1 + (LASTS - paint_clock) / 10) : 0;

    for (int y = STAGE_TOP; part != 0 && y < stage_foot; y++) {
        if (aside != 0) {
            u32 line[STAGE_RIGHT - STAGE_LEFT];

            memcpy(line, &paint_to->dots[y][STAGE_LEFT], sizeof line);
            for (int x = 0; x < STAGE_RIGHT - STAGE_LEFT; x++) {
                int from = x + aside;

                from = from < 0 ? 0 : from >= STAGE_RIGHT - STAGE_LEFT ? STAGE_RIGHT - STAGE_LEFT - 1 : from;
                paint_to->dots[y][STAGE_LEFT + x] = line[from];
            }
        }
        for (int x = STAGE_LEFT; x < STAGE_RIGHT; x++) {
            paint_over(x, y, colour, part);
        }
    }
}

/* ---- the windows ---- */

void paint_window(int y, unsigned rows)
{
    const ArtBox box = { WINDOW_X, (s16)y, 30, (u8)rows };

    art_window(paint_to, &box, game.settings.window_design);
}

/* A line that is brightest in the middle. */
void paint_rule(int from, int end, int y)
{
    const int HALF = (end - from) / 2, CENTRE = from + HALF;

    for (int x = -HALF; x <= HALF; x++) {
        paint_over(CENTRE + x, y, RGB(24, 26, 31), (unsigned)(12 - (x < 0 ? -x : x) * 11 / HALF));
        paint_over(CENTRE + x, y + 1, 0, 6);
    }
    for (int x = -2; x <= 2; x++) {
        for (int down = -2; down <= 2; down++) {
            if ((x < 0 ? -x : x) + (down < 0 ? -down : down) <= 2) {
                art_dot(paint_to, CENTRE + x, y + down, x == 0 && down == 0 ? white : gold);
            }
        }
    }
}

/* The band behind the line that the hand is at. */
void paint_band(int from, int end, int y, int high)
{
    enum { SWING = 48 };
    unsigned swing = paint_clock % SWING, part = 3 + (swing < SWING / 2 ? swing : SWING - swing) / 9;

    for (int row = 0; row < high; row++) {
        for (int x = from - 4; x < end + 4; x++) {
            unsigned edge = (unsigned)(end + 4 - x), here = edge < 48 ? part * edge / 48 : part;

            paint_over(x, y + row, RGB(14, 20, 31), here + (row == 0 || row == high - 1 ? 2 : 0));
        }
    }
}

void paint_title(const char *title)
{
    enum { X = STAGE_LEFT + 6, Y = STAGE_TOP + 4 };
    int wide = paint_width(title);

    for (int y = STAGE_TOP; y < Y + 15; y++) {
        for (int x = STAGE_LEFT; x < X + wide + 32 && x < STAGE_RIGHT; x++) {
            int past = x - X - wide;

            paint_over(x, y, 0, past <= 0 ? 9 : (unsigned)(9 - past * 9 / 32));
        }
    }
    paint_text(X, Y, title, gold);
}

/* The page's time goes by the frames of the game, not by the pictures: a computer or a phone that draws fewer shows less of
   a movement, but it ends when it should, and a battle does not begin before its name was there to read. */
static unsigned frames_gone;

void paint_frame(void)
{
    frames_gone++;
}

/* The page's own time: from the start when another page comes up, or the same one anew. */
void paint_time(ArtScreen *screen, u32 page, unsigned turns)
{
    static u32 page_was;
    static unsigned turns_were, began;

    paint_to = screen;
    if (page != page_was || turns < turns_were) {
        page_was = page;
        began = frames_gone;
    }
    paint_clock = frames_gone - began;
    turns_were = turns;
}


/* ---- what the pages share ---- */

void paint_stage_size(unsigned rows)
{
    stage_foot = (int)rows * 8 - 8;
    stage_floor = stage_foot - 7;
    stage_horizon = stage_foot - 26;
}

void paint_scene(const Scene *scene, unsigned rows, unsigned seed, bool attacks)
{
    paint_stage_size(rows);
    scene_seed = seed;
    paint_window(0, rows);
    draw_ground(scene);
    if (scene->stars) {
        draw_stars();
    }
    if (scene->glow != 0 && !is_gate(&scene->actors[0])) {
        paint_glow(scene->actors[0].x, stage_floor - 16 - scene->actors[0].up, scene->glow);
    }
    draw_actors(scene, attacks);
    draw_motes((Motes)scene->motes);
}

void paint_right(int right, int y, const char *text, u16 tint)
{
    paint_text(right - paint_width(text), y, text, tint);
}

void paint_middle(int middle, int y, const char *text, u16 tint)
{
    paint_text(middle - paint_width(text) / 2, y, text, tint);
}

/* Twice as large, from one colour above to another below, with a dark rim. */
void paint_logo(int middle, int y, const char *text, u16 above, u16 below)
{
    enum { ROWS = 16, FULL = 200 };
    static ArtScreen aside;
    int wide;

    memset(aside.dots, 0, ROWS * sizeof aside.dots[0]);
    wide = art_text_large(&aside, 0, 0, text, COLOUR_LARGE);
    for (int round = 0; round < 2; round++) {
        for (int at = 0; at < ROWS * wide * 4; at++) {
            int row = at / (wide * 2), column = at % (wide * 2), x = middle - wide + column;
            u32 dot = aside.dots[row / 2][column / 2];

            if ((dot >> 16 & 255) < FULL) {
                continue;
            }
            if (round == 0) {
                for (int rim = 0; rim < 9; rim++) {
                    art_dot(paint_to, x + rim % 3 - 1, y + row + rim / 3 - 1, RGB(1, 1, 5));
                }
            } else {
                art_dot(paint_to, x, y + row, paint_mixed(above, below, (unsigned)(row * 16 / (ROWS * 2 - 6)) > 16
                                                          ? 16 : (unsigned)(row * 16 / (ROWS * 2 - 6))));
            }
        }
    }
}

void paint_icon_large(int middle, int y, NodeKind kind, unsigned times)
{
    static ArtScreen aside;
    ArtScreen *was = paint_to;

    memset(aside.dots, 0, ICON * sizeof aside.dots[0]);
    paint_to = &aside;
    paint_icon(0, 0, kind, false);
    paint_to = was;
    for (int row = 0; row < ICON * (int)times; row++) {
        for (int column = 0; column < ICON * (int)times; column++) {
            u32 dot = aside.dots[row / (int)times][column / (int)times];

            if (dot != 0) {
                paint_to->dots[y + row][middle - ICON * (int)times / 2 + column] = dot;
            }
        }
    }
}

void paint_bar(int x, int y, int wide, unsigned now, unsigned most, u16 colour)
{
    int full = most != 0 ? (int)(now * (unsigned)(wide - 2) / most) : 0;

    for (int down = 0; down < 5; down++) {
        for (int across = 0; across < wide; across++) {
            bool rim = down == 0 || down == 4 || across == 0 || across == wide - 1;

            art_dot(paint_to, x + across, y + down, rim ? RGB(1, 1, 3) : across > full ? RGB(7, 7, 9)
                                                    : down == 1 ? paint_mixed(colour, white, 7) : colour);
        }
    }
}

u16 paint_life_colour(const Character *who)
{
    return who->hp * 4u <= who->hp_most_with_gear ? bad_red : who->hp * 2u <= who->hp_most_with_gear ? gold : good_green;
}

void paint_arrow(int x, int y, Arrow to_where, u16 colour)
{
    enum { HALF = 4 };

    for (int along = 0; along <= HALF; along++) {
        for (int beside = -along; beside <= along; beside++) {
            int away = to_where == ARROW_RIGHT || to_where == ARROW_DOWN ? HALF - along : along;

            if (to_where == ARROW_LEFT || to_where == ARROW_RIGHT) {
                art_dot(paint_to, x + away, y + HALF + beside, colour);
            } else {
                art_dot(paint_to, x + HALF + beside, y + away, colour);
            }
        }
    }
}

/* A line to choose, with the band and the hand when it is the one. */
void paint_choice(int from, int end, int y, bool chosen, bool there, const char *label)
{
    if (chosen) {
        paint_band(from, end, y - 2, 16);
        art_hand(paint_to, from + 20, y);
    }
    paint_text(from + 22, y, label, there ? white : faint);
}

/* A name in the game's own codes, without the picture before it. */
const char *paint_name(char *name, const u8 *codes, unsigned count)
{
    static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    static const struct { u8 code; char letter; } others[] = {
        { 0xE7, '\'' }, { 0xE8, '.' }, { 0xEB, '-' }, { 0xE4, '&' }, { 0xDF, '+' }
    };
    unsigned length = 0;

    for (unsigned n = 0; n < count; n++) {
        char letter = ' ';

        if (codes[n] >= 0x20 && codes[n] < 0x30) {
            continue;
        }
        if (codes[n] >= 0xA0 && codes[n] < 0xA0 + sizeof letters - 1) {
            letter = letters[codes[n] - 0xA0];
        }
        for (unsigned other = 0; other < COUNT(others); other++) {
            letter = codes[n] == others[other].code ? others[other].letter : letter;
        }
        if (letter >= 'A' && letter <= 'Z' && length != 0 && name[length - 1] >= 'a' && name[length - 1] <= 'z') {
            name[length++] = ' ';       /* they are written as one for want of room */
        }
        if (letter != ' ' || length != 0) {
            name[length++] = letter;
        }
    }
    while (length > 0 && name[length - 1] == ' ') {
        length--;
    }
    name[length] = 0;
    return name;
}

void paint_money(void)
{
    char text[24];

    snprintf(text, sizeof text, "%u G", (unsigned)game.money);
    paint_right(STAGE_RIGHT - 6, STAGE_TOP + 4, text, white);
}

/* All seven in a row; those who go stand before the others in the light, and who is not there yet is a dark shape. */
void paint_lineup(u8 picked, u8 there, u8 chosen)
{
    enum { FIRST_X = 38, APART = 30, BACK = 9, HEAD = 42 };

    for (int near = 0; near < 2; near++) {              /* those who go stand before the others */
        for (u8 number = 0; number < CHARACTERS; number++) {
            int x = FIRST_X + number * APART, y = near ? stage_floor : stage_floor - BACK;

            if ((picked >> number & 1) != near) {
                continue;
            }
            if (near) {
                paint_glow(x, y - 16, RGB(31, 25, 10));
            }
            paint_shadow(x, y, 8);
            paint_figure(&character_looks[number], x, y, near && chosen >= CHARACTERS ? CHEERS : STANDS, FACES_DOWN, RGB(3, 2, 9),
                         near ? 0 : (there >> number & 1) ? 5 : 13);
            if (number == chosen) {
                paint_arrow(x - 4, y - HEAD - 6 - (int)(paint_clock / 8 % 4), ARROW_DOWN, white);
            }
        }
    }
}

/* ---- the ribbon that names a battle ---- */

enum { RIBBON_TOP = 8, RIBBON_HIGH = 46, RIBBON_HALF = 111 };

/* An end of it: the edge's line goes on around the side and out to a point, and a stone is set in there. `half`: how far from
   the middle the end begins. */
static void draw_ribbon_ends(int half, u16 ink, u16 line)
{
    /* so many dots beyond the ribbon, from the middle row up and down */
    static const u8 beyond[RIBBON_HIGH / 2] = { 15, 14, 13, 11, 10, 9, 8, 7, 6, 6, 5, 5, 5, 5, 6, 6, 7, 7, 7, 6, 5, 3, 0 };
    enum { STONE = 5, STONE_AT = 4 };
    const u16 dark = RGB(1, 1, 3), pale = paint_mixed(line, white, 10), deep = paint_mixed(line, dark, 8);

    for (int y = 0; y < RIBBON_HIGH; y++) {
        int row = y < RIBBON_HIGH / 2 ? RIBBON_HIGH / 2 - 1 - y : y - RIBBON_HIGH / 2, end = beyond[row];
        int out = row + 1 < RIBBON_HIGH / 2 ? beyond[row + 1] : -1, in = row > 0 ? beyond[row - 1] : end;
        int least = out < end ? out + 1 : end;          /* the line is whole where the side is flat */
        u16 ground = paint_mixed(ink, dark, (unsigned)(y * 14 / RIBBON_HIGH));

        least = in < end && in + 1 < least ? in + 1 : least;
        for (int past = -1; past < SCREEN_WIDTH / 2; past++) {
            int from_stone = (past < STONE_AT ? STONE_AT - past : past - STONE_AT) + row;
            u16 colour = row == RIBBON_HIGH / 2 - 1 || past >= least ? line : past >= least - 1 || row == RIBBON_HIGH / 2 - 2 ? dark : ground;

            if (from_stone < STONE) {
                colour = from_stone == STONE - 1 ? line : y < RIBBON_HIGH / 2 ? pale : deep;
            }
            for (int side = 0; side < 2; side++) {
                int x = side == 0 ? SCREEN_WIDTH / 2 - 1 - half - past : SCREEN_WIDTH / 2 + half + past;

                if (x < 0 || x >= SCREEN_WIDTH) {
                    continue;
                }
                if (past <= end) {
                    art_dot(paint_to, x, RIBBON_TOP + y, colour);
                } else {
                    paint_to->dots[RIBBON_TOP + y][x] = 0;
                }
            }
        }
    }
}

/* It lies over the picture and opens from the middle. Its words are there from the first and come to light with it, so there
   is something to read in every picture of it. It is alone in its rows. */
void paint_ribbon(const char *title, const char *below, u16 ink, u16 line)
{
    enum { MIDDLE = SCREEN_WIDTH / 2, FIRST = 48, OPENS = 14 };
    unsigned open = FIRST + paint_clock * OPENS;

    for (int y = 0; y < RIBBON_HIGH; y++) {
        u16 colour = y == 0 || y == RIBBON_HIGH - 1 ? line : y == 1 || y == RIBBON_HIGH - 2 ? RGB(1, 1, 3)
                   : paint_mixed(ink, RGB(1, 1, 3), (unsigned)(y * 14 / RIBBON_HIGH));

        for (int x = 0; x < SCREEN_WIDTH; x++) {
            art_dot(paint_to, x, RIBBON_TOP + y, colour);
        }
    }
    paint_logo(MIDDLE, RIBBON_TOP + 3, title, white, line);
    paint_middle(MIDDLE, RIBBON_TOP + 29, below, gold);
    draw_ribbon_ends(open < RIBBON_HALF ? (int)open : RIBBON_HALF, ink, line);
}

/* Counts up to what it is, from `later` on. */
unsigned paint_counted(unsigned count, unsigned later)
{
    enum { LASTS = 40 };
    unsigned gone = paint_clock < later ? 0 : paint_clock - later;

    return gone >= LASTS ? count : count * gone / LASTS;
}

void paint_count(int x, int end, int y, const char *name, unsigned count, unsigned later)
{
    char text[16];

    snprintf(text, sizeof text, "%u", paint_counted(count, later));
    paint_text(x, y, name, soft);
    paint_right(end, y, text, white);
}
