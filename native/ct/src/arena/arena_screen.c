/* arena_screen.c: the arena's pages: small stages above a text, painted as the rift's are (rift/rift_paint.h). */
#include <stdio.h>

#include "arena/arena_file.h"
#include "arena/arena_parts.h"
#include "arena/arena_touch.h"
#include "rift/rift.h"
#include "rift/rift_help.h"
#include "rift/rift_pages.h"
#include "rift/rift_paint.h"

enum { TEXT = 64, MIDDLE = SCREEN_WIDTH / 2, LOW_Y = 112, LOW_ROWS = 14, FIRST_Y = 122, RULE_Y = 190, INFO_Y = 196 };

/* Torches on both sides, under an evening sky. */
#define TORCHES(left, right) { { false, 115, left, 0, FACES_DOWN, STANDS, ON_GROUND, 6 }, \
                               { false, 115, right, 0, FACES_DOWN, STANDS, ON_GROUND, 6 } }
static const Scene arena_scene = {
    RGB(8, 5, 14), RGB(29, 14, 8), RGB(11, 6, 8), RGB(17, 12, 8), true, MOTES_EMBERS, 0, TORCHES(36, 220)
};
static const Scene team_scene = {
    RGB(8, 5, 14), RGB(29, 14, 8), RGB(11, 6, 8), RGB(17, 12, 8), true, MOTES_EMBERS, 0, { { 0 } }
};
static const Scene hub_scene = {
    RGB(8, 5, 14), RGB(29, 14, 8), RGB(11, 6, 8), RGB(17, 12, 8), true, MOTES_EMBERS, 0, TORCHES(146, 220)
};
static const Scene boss_scene = {
    RGB(6, 1, 3), RGB(24, 3, 4), RGB(8, 2, 4), RGB(12, 6, 6), false, MOTES_EMBERS, 0, TORCHES(146, 220)
};
static const Scene over_scene = {
    RGB(4, 2, 5), RGB(16, 4, 6), RGB(5, 3, 5), RGB(9, 7, 8), false, MOTES_DUST, 0, { { 0 } }
};

static const char *name_of(char text[TEXT], u8 number)
{
    unsigned letters = 0;

    while (letters < NAME_LETTERS - 1 && game.names[number][letters] != 0) {
        letters++;
    }
    return paint_name(text, game.names[number], letters);
}

static bool boss_comes(void)
{
    return arena.wave % BOSS_EVERY == 0;
}

/* ---- the lobby ---- */

static void draw_lobby(void)
{
    enum { DOWN = 16, CHOICES_END = 136, SIDE = 150, APART = 34 };
    static const char *const says[LOBBY_LINES] = {
        [LOBBY_GO_ON] = "Go on with your saved run", [LOBBY_NEW] = "Choose a team and begin at wave 1",
        [LOBBY_HELP] = "The Battle Arena explained", [LOBBY_LEAVE] = "Back to the title screen"
    };
    const ArenaRecord *record = arena_record();
    bool sure = arena.says == ARENA_SAYS_SURE;
    char text[TEXT];

    paint_scene(&arena_scene, LOW_ROWS, 5, false);
    for (unsigned place = 0; place < PARTY; place++) {          /* the run's team, or the best there was */
        static const s8 sides[PARTY] = { 0, -1, 1 };
        int x = MIDDLE + sides[place] * APART;

        if (game.march[place] < CHARACTERS) {
            paint_shadow(x, stage_floor, 8);
            paint_figure(&character_looks[game.march[place]], x, stage_floor, STANDS, FACES_DOWN, 0, 0);
        }
    }
    paint_logo(MIDDLE, STAGE_TOP + 6, "Battle Arena", white, RGB(31, 20, 6));
    paint_window(LOW_Y, LOW_ROWS);
    paint_choice(TEXT_X, CHOICES_END, FIRST_Y, arena.chosen == LOBBY_GO_ON, arena_line_there(LOBBY_GO_ON), "Continue");
    paint_choice(TEXT_X, CHOICES_END, FIRST_Y + DOWN, arena.chosen == LOBBY_NEW, true, "New run");
    paint_choice(TEXT_X, CHOICES_END, FIRST_Y + 2 * DOWN, arena.chosen == LOBBY_HELP, true, "How to play");
    paint_choice(TEXT_X, CHOICES_END, FIRST_Y + 3 * DOWN, arena.chosen == LOBBY_LEAVE, true, "Leave");
    if (arena_line_there(LOBBY_GO_ON)) {
        snprintf(text, sizeof text, "%u", arena_run_wave());
        paint_text(SIDE, FIRST_Y, "At wave", soft);
        paint_right(TEXT_RIGHT, FIRST_Y, text, white);
    }
    if (record->best != 0) {
        paint_text(SIDE, FIRST_Y + DOWN, "Best wave", soft);
        snprintf(text, sizeof text, "%u", record->best);
        paint_right(TEXT_RIGHT, FIRST_Y + DOWN, text, gold);
        paint_text(SIDE, FIRST_Y + 2 * DOWN, "with", soft);
        for (unsigned place = 0; place < PARTY; place++) {
            art_face(paint_to, TEXT_RIGHT - (int)(PARTY - place) * (ART_FACE + 1), FIRST_Y + 2 * DOWN - 2, record->best_team[place]);
        }
    } else {
        paint_text(SIDE, FIRST_Y + DOWN, "No record yet", soft);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    paint_text(TEXT_X, INFO_Y, sure ? "Ends your saved run! Sure?" : says[arena.chosen % LOBBY_LINES],
               sure ? gold : soft);
}

/* ---- three of the seven ---- */

static void draw_team(void)
{
    static const char *const roles[CHARACTERS] = {
        [CRONO] = "Sword and lightning", [MARLE] = "Bow, water magic and healing", [LUCCA] = "Gun and fire magic",
        [ROBO] = "Fists, shadow magic and healing", [FROG] = "Sword, water magic and healing",
        [AYLA] = "Great strength, no magic", [MAGUS] = "Scythe, magic of all kinds"
    };
    bool begins = arena.chosen >= CHARACTERS, in = !begins && arena_is_picked(arena.chosen), full = arena.picked == PARTY;
    char text[TEXT], name[TEXT];
    u8 picked = 0;

    for (u8 number = 0; number < CHARACTERS; number++) {
        picked |= (u8)(arena_is_picked(number) << number);
    }
    paint_scene(&team_scene, LOW_ROWS, 5, false);
    paint_lineup(picked, 0xFF, arena.chosen);
    paint_title("Choose your three fighters");
    paint_window(LOW_Y, LOW_ROWS);
    snprintf(text, sizeof text, "%u of %u", arena.picked, PARTY);
    paint_text(TEXT_X, FIRST_Y, begins ? "Your team" : name_of(name, arena.chosen), gold);
    if (begins) {
        int x = TEXT_X;

        paint_right(TEXT_RIGHT, FIRST_Y, text, white);
        for (unsigned n = 0; n < arena.picked; n++) {
            snprintf(text, sizeof text, "%s%s", name_of(name, arena.team[n]), n + 1u < arena.picked ? ", " : "");
            paint_text(x, FIRST_Y + 16, text, white);
            x += paint_width(text);
        }
        if (arena.picked == 0) {
            paint_text(TEXT_X, FIRST_Y + 16, "Nobody yet", white);
        }
    } else {
        paint_right(TEXT_RIGHT, FIRST_Y, in ? "In the team" : "Ready", in ? good_green : white);
        paint_text(TEXT_X, FIRST_Y + 16, roles[arena.chosen], white);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, 159);
    paint_choice(TEXT_X, TEXT_RIGHT, 168, begins, full, "Begin the fight");
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    snprintf(text, sizeof text, "%u of %u chosen", arena.picked, PARTY);
    if (arena.says == ARENA_SAYS_THREE) {
        paint_text(TEXT_X, INFO_Y, "Choose three fighters first", gold);
    } else {
        paint_text(TEXT_X, INFO_Y, begins ? (full ? "Wave 1 is waiting" : text) : in ? "Choose again to leave them out"
                   : full ? "Your team is full" : text, soft);
    }
}

/* ---- between two waves ---- */

/* The face, the level, and how much life and magic there is. */
static void draw_member(int y, const Character *who)
{
    enum { X = 140, TEXT_AT = 160, BAR_AT = 211 };
    char text[TEXT];

    art_face(paint_to, X, y + 1, who->number);
    snprintf(text, sizeof text, "Lv %u", who->level);
    paint_text(TEXT_AT, y - 2, text, soft);
    snprintf(text, sizeof text, "%u MP", who->mp);
    paint_right(TEXT_RIGHT, y - 2, text, sky_blue);
    snprintf(text, sizeof text, "%u/%u", who->hp, who->hp_most_with_gear);
    paint_text(TEXT_AT, y + 11, text, paint_life_colour(who) == bad_red ? bad_red : white);
    paint_bar(BAR_AT, y + 14, TEXT_RIGHT - BAR_AT, who->hp, who->hp_most_with_gear, paint_life_colour(who));
}

/* One of each kind that waits, between the torches. */
static void draw_next(const ArenaWave *wave)
{
    enum { CENTRE = 183, APART = 17, HIGHEST = 8 };
    bool two = wave->count > 1 && wave->kinds[1] != wave->kinds[0];

    for (unsigned n = two ? 2 : 1; n-- > 0;) {
        const FigureLook *look = &enemy_looks[wave->kinds[n]];
        unsigned facing = wave->boss ? FACES_DOWN : FACES_LEFT;
        int high = paint_figure_height(look, facing);      /* those who fly, lower, or the money hides them */
        int x = CENTRE + (two ? (n == 0 ? -APART : APART) : 0);

        paint_shadow(x, stage_floor, 11);
        paint_figure(look, x, stage_floor + (high > HIGHEST ? high - HIGHEST : 0), STANDS, facing, 0, 0);
    }
}

static void draw_hub_info(const ArenaWave *next)
{
    static const char *const hub[HUB_LINES] = {
        [HUB_SHOP] = "More for sale the further you get",
        [HUB_MENU] = "Equipment, items and techs", [HUB_REST] = "Everyone gets all HP and MP back",
        [HUB_LEAVE] = "You can continue from here later"
    };
    const char *says = hub[arena.chosen % HUB_LINES];
    u16 colour = soft;
    char text[2 * TEXT];

    switch ((ArenaWord)arena.says) {
    case ARENA_SAYS_NO_MONEY:
        says = "Not enough money";
        colour = bad_red;
        break;
    case ARENA_SAYS_RESTED:
        says = "Everyone is well again";
        colour = good_green;
        break;
    case ARENA_SAYS_FULL:
        says = "Nobody needs a rest";
        colour = gold;
        break;
    case ARENA_SAYS_WON:
        snprintf(text, sizeof text, "Wave %u won: +%u G", arena.wave - 1u, (unsigned)arena.prize);
        says = text;
        colour = gold;
        if (arena.new_best) {
            paint_right(TEXT_RIGHT, INFO_Y, "New best!", good_green);
        }
        break;
    default:
        if (arena.chosen == HUB_FIGHT) {
            rift_enemies(text, sizeof text, next);
            says = text;
            colour = next->boss ? bad_red : white;
        }
        break;
    }
    paint_text(TEXT_X, INFO_Y, says, colour);
}

static void draw_hub(void)
{
    enum { CHOICES_END = 126, LINES_Y = 98, DOWN = 18, MEMBERS_Y = 100, MEMBERS_DOWN = 30 };
    static const char *const lines[HUB_LINES] = {
        [HUB_SHOP] = "Shop", [HUB_MENU] = "Equip", [HUB_REST] = "Rest", [HUB_LEAVE] = "Save and quit"
    };
    bool boss = boss_comes(), won = arena.says == ARENA_SAYS_WON;
    ArenaWave next;
    char text[TEXT];

    arena_peek(&next);
    paint_scene(boss ? &boss_scene : &hub_scene, 11, 17, false);
    draw_next(&next);
    paint_party(false, won ? CHEERS : STANDS);
    if (won) {
        paint_rising(gold, 0);
        paint_rising(white, 26);
    }
    snprintf(text, sizeof text, boss ? "Wave %u: boss" : "Wave %u", arena.wave);
    paint_title(text);
    paint_money();
    snprintf(text, sizeof text, "Best wave %u", arena_record()->best);
    paint_text(STAGE_LEFT + 6, STAGE_TOP + 18, text, soft);
    paint_window(WINDOW_Y, 16);
    for (unsigned line = 0; line < HUB_LINES; line++) {
        paint_choice(TEXT_X, CHOICES_END, LINES_Y + (int)line * DOWN, line == arena.chosen, true,
                     line != HUB_FIGHT ? lines[line] : boss ? "Fight boss" : "Fight");
    }
    snprintf(text, sizeof text, "%u G", (unsigned)arena_rest_price());
    paint_right(CHOICES_END, LINES_Y + HUB_REST * DOWN, text, arena_rest_price() <= game.money ? gold : bad_red);
    for (unsigned place = 0; place < PARTY; place++) {
        if (member_there(place)) {
            draw_member(MEMBERS_Y + (int)place * MEMBERS_DOWN, member_of(place));
        }
    }
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    draw_hub_info(&next);
}

/* ---- the wave begins ---- */

static void draw_fight(void)
{
    char title[TEXT], names[2 * TEXT];

    snprintf(title, sizeof title, arena.enemies.boss ? "Boss wave %u" : "Wave %u", arena.wave);
    rift_enemies(names, sizeof names, &arena.enemies);
    paint_ribbon(title, names, arena.enemies.boss ? RGB(12, 1, 2) : RGB(2, 3, 10), arena.enemies.boss ? bad_red : gold);
}

/* ---- the team was beaten ---- */

static void draw_over(void)
{
    enum { APART = 52, FALL_AT = 24, FIRST = 20, NEXT = 14, DOWN = 15 };
    bool best = arena.new_best && arena.wave > 1;

    paint_scene(&over_scene, LOW_ROWS, 11, false);
    for (unsigned place = 0; place < PARTY; place++) {
        int x = MIDDLE + ((int)place - 1) * APART;

        paint_shadow(x, stage_floor, 8);
        paint_figure(&character_looks[arena.team[place]], x, stage_floor, paint_clock < FALL_AT ? KNEELS : FALLEN, FACES_DOWN,
                     0, 0);
    }
    paint_blow(RGB(20, 2, 4), true);
    paint_logo(MIDDLE, STAGE_TOP + 6, "Defeated!", white, bad_red);
    paint_window(LOW_Y, LOW_ROWS);
    paint_count(TEXT_X, TEXT_RIGHT, FIRST_Y - 1, "Beaten in wave", arena.wave, FIRST);
    paint_count(TEXT_X, TEXT_RIGHT, FIRST_Y - 1 + DOWN, "Waves won", arena.wave - 1u, FIRST + NEXT);
    paint_count(TEXT_X, TEXT_RIGHT, FIRST_Y - 1 + 2 * DOWN, "Best wave", arena_record()->best, FIRST + 2 * NEXT);
    paint_rule(TEXT_X, TEXT_RIGHT, 170);
    paint_text(TEXT_X, 176, best ? "A new best! It stays on record." : "This run is over. Try another team?",
               best ? gold : soft);
    paint_choice(TEXT_X, TEXT_RIGHT, 197, true, true, "Continue");
}

/* ---- by touch ---- */

/* What draw_lobby, draw_team and draw_hub have drawn there. */
void arena_page_touch(PageTouch *touch, TouchGame *say)
{
    static const struct { u8 x, end, y, down; } rows[] = {
        [ARENA_LOBBY] = { TEXT_X, 136, 120, 16 }, [ARENA_HUB] = { TEXT_X, 126, 96, 18 }
    };
    enum { FIGHTERS_X = 23, APART = 30, FIGHTERS_Y = 34, HIGH = 70, BEGIN_Y = 166, BEGIN_HIGH = 18, SEEN_FOR = 40 };

    switch ((ArenaPage)arena.page) {
    case ARENA_TEAM:
        for (unsigned number = 0; number < CHARACTERS; number++) {
            page_touch_add(touch, FIGHTERS_X + (int)number * APART, FIGHTERS_Y, APART, HIGH, number);
        }
        page_touch_add(touch, TEXT_X, BEGIN_Y, TEXT_RIGHT - TEXT_X, BEGIN_HIGH, TEAM_BEGIN);
        say->spots |= SPOT_BIT(SPOT_BACK);
        break;
    case ARENA_LOBBY:
    case ARENA_HUB:
        for (unsigned line = 0; line < HUB_LINES; line++) {
            if (arena_line_there(line)) {
                page_touch_add(touch, rows[arena.page].x, rows[arena.page].y + (int)line * rows[arena.page].down,
                               rows[arena.page].end - rows[arena.page].x, rows[arena.page].down, line);
            }
        }
        break;
    case ARENA_HELP:
        help_touch(touch, say);
        break;
    case ARENA_OVER:
        if (arena.turns >= SEEN_FOR) {
            say->layout = TOUCH_TALK;   /* a touch anywhere goes on */
            say->spots |= SPOT_BIT(SPOT_NEXT);
        }
        break;
    default:
        break;
    }
}

void arena_draw(void)
{
    static ArtScreen screen;

    if (rift_on()) {
        rift_draw();
        return;
    }
    art_clear(&screen);
    paint_time(&screen, 0x80000000u | arena.page | (u32)arena.wave << 8, 1);
    switch ((ArenaPage)arena.page) {
    case ARENA_LOBBY: draw_lobby(); break;
    case ARENA_TEAM: draw_team(); break;
    case ARENA_HUB: draw_hub(); break;
    case ARENA_FIGHT: draw_fight(); break;
    case ARENA_HELP: help_draw(&screen); break;
    default: draw_over(); break;
    }
    panel_put(&screen);
}
