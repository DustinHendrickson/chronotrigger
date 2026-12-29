/* arena.c: the arena's course: from page to page, and from wave to wave (arena.h). */
#include <string.h>

#include "arena/arena_file.h"
#include "arena/arena_parts.h"
#include "arena/arena_touch.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "input/pads.h"
#include "menu/menu.h"
#include "menu/menu_core.h"
#include "rift/rift.h"
#include "rift/rift_help.h"
#include "sound/sound.h"
#include "system/system.h"

enum { FULL_BRIGHTNESS = 15, NO_RESULT = 0xFF };
Arena arena;

bool arena_on(void)
{
    return arena.on;
}

void arena_leave(void)
{
    memset(&arena, 0, sizeof arena);
    rift_leave();
}

bool arena_shows(void)
{
    return arena.on && arena.shows;
}

bool arena_asks_for_menu(void)
{
    bool asks = arena.asks_for_menu;

    arena.asks_for_menu = false;
    return asks;
}

/* ---- from place to place ---- */

/* The page that comes first in the place that is entered next, the wave's. Hands back where that is. */
Arrival arena_go_to(ArenaPage page)
{
    ArenaPlace at;

    arena.page = page;
    arena.shows = false;
    arena.turns = 0;
    arena.chosen = 0;
    at = arena_place();
    arena_make_script();
    return (Arrival){ .place = at.place, .x = at.x, .y = at.y, .facing = FACE_DOWN };
}

void arena_show_page(ArenaPage page)
{
    exit_taken = arena_go_to(page);
    field_requests.leave = true;
}

/* Who stands behind the first window: the team of the run, or the best there was. */
static void lobby_team(void)
{
    static const u8 usual[PARTY] = { CRONO, MARLE, LUCCA };
    const ArenaRecord *record = arena_record();

    memset(game.march, NOBODY, sizeof game.march);
    for (unsigned place = 0; place < PARTY; place++) {
        game.march[place] = arena_run_wave() != 0 ? arena_run_member(place)
                            : record->best != 0 ? record->best_team[place] : usual[place];
    }
}

static Arrival enter_lobby(void)
{
    Arrival at;

    lobby_team();
    arena.wave = 0;
    arena.enemies.count = 0;
    arena.picked = 0;
    arena.sure = false;
    arena.says = ARENA_SAYS_NOTHING;
    at = arena_go_to(ARENA_LOBBY);
    arena.chosen = arena_run_wave() != 0 ? LOBBY_GO_ON : LOBBY_NEW;
    return at;
}

void arena_enter(void)
{
    arena_leave();
    arena.on = true;
    game.arrival = enter_lobby();
}

/* ---- the lines of a page ---- */

bool arena_line_there(unsigned line)
{
    switch ((ArenaPage)arena.page) {
    case ARENA_LOBBY:
        return line < LOBBY_LINES && (line != LOBBY_GO_ON || arena_run_wave() != 0);
    case ARENA_TEAM:
        return line < TEAM_LINES;
    case ARENA_HUB:
        return line < HUB_LINES;
    default:
        return false;
    }
}

bool arena_is_picked(u8 character)
{
    for (unsigned n = 0; n < arena.picked; n++) {
        if (arena.team[n] == character) {
            return true;
        }
    }
    return false;
}

void arena_sound(void)
{
    enum { HAND_EFFECT = 0 };

    SoundRequest(SOUND_EFFECT, HAND_EFFECT, SOUND_MIDDLE, 0);
}

/* A finger moves the hand to the line that it is on. True when it has been lifted there: that one is chosen. */
static bool touch_chooses(void)
{
    PageTouch touch = { .count = 0 };
    TouchGame say = { 0 };
    Touched touched;
    u8 line;

    arena_page_touch(&touch, &say);
    touched = page_touched(&touch, arena.chosen, &line);
    if (touched != TOUCHED_NOTHING && line != arena.chosen) {
        arena.chosen = line;
        arena.says = ARENA_SAYS_NOTHING;
        arena.sure = false;
        arena_sound();
    }
    return touched == TOUCHED_ONCE || touched == TOUCHED_AGAIN;
}

static void move_hand(void)
{
    enum { LINES_MOST = 16 };
    u16 back = BUTTON_UP, on = BUTTON_DOWN;
    u8 step;

    if (arena.page == ARENA_TEAM) {     /* they stand side by side */
        back |= BUTTON_LEFT;
        on |= BUTTON_RIGHT;
    }
    if ((buttons.pressed & (back | on)) == 0) {
        return;
    }
    step = buttons.pressed & back ? LINES_MOST - 1 : 1;
    do {
        arena.chosen = (arena.chosen + step) % LINES_MOST;
    } while (!arena_line_there(arena.chosen));
    arena.says = ARENA_SAYS_NOTHING;
    arena.sure = false;
    arena_sound();
}

/* ---- the lobby and the team ---- */

static void go_on_with_run(void)
{
    arena.wave = arena_run_wave();
    if (arena_run_take(&arena.seed)) {
        for (unsigned place = 0; place < PARTY; place++) {
            arena.team[place] = game.march[place];
        }
        arena.picked = PARTY;
        SoundRequest(SOUND_MONO, game.settings.mono, 0, 0);
        arena_show_page(ARENA_HUB);
    }
}

static void choose_in_lobby(void)
{
    switch ((LobbyLine)arena.chosen) {
    case LOBBY_GO_ON:
        go_on_with_run();
        break;
    case LOBBY_NEW:
        if (arena_run_wave() != 0 && !arena.sure) {
            arena.sure = true;
            arena.says = ARENA_SAYS_SURE;
            break;
        }
        arena.page = ARENA_TEAM;
        arena.chosen = 0;
        arena.picked = 0;
        arena.says = ARENA_SAYS_NOTHING;
        break;
    case LOBBY_HELP:
        arena.page = ARENA_HELP;
        help_open(HELP_ARENA);
        break;
    default:
        arena.shows = false;
        system_restart();
        break;
    }
}

static void pick(u8 character)
{
    unsigned n = 0;

    if (!arena_is_picked(character)) {
        if (arena.picked < PARTY) {
            arena.team[arena.picked++] = character;
        }
        if (arena.picked == PARTY) {
            arena.chosen = TEAM_BEGIN;
        }
        return;
    }
    while (arena.team[n] != character) {
        n++;
    }
    arena.picked--;
    memmove(&arena.team[n], &arena.team[n + 1], arena.picked - n);
}

static void begin_run(void)
{
    arena.seed = arena.seed * 1664525u + arena.turns * 1013904223u + game.number_begun;
    arena.wave = 1;
    arena_make_team();
    arena_run_begins();
    arena_run_keep(arena.wave, arena.seed);
    arena_show_page(ARENA_HUB);
}

static void choose_in_team(void)
{
    arena.says = ARENA_SAYS_NOTHING;
    if (arena.chosen < CHARACTERS) {
        pick(arena.chosen);
    } else if (arena.picked == PARTY) {
        begin_run();
    } else {
        arena.says = ARENA_SAYS_THREE;
    }
}

/* ---- between the waves ---- */

static bool all_well(void)
{
    for (unsigned place = 0; place < PARTY; place++) {
        const Character *who = member_of(place);

        if (who->hp < who->hp_most_with_gear || who->mp < who->mp_most) {
            return false;
        }
    }
    return true;
}

static void rest(void)
{
    u32 price = arena_rest_price();

    if (all_well()) {
        arena.says = ARENA_SAYS_FULL;
    } else if (game.money < price) {
        arena.says = ARENA_SAYS_NO_MONEY;
    } else {
        game.money -= price;
        MenuFillHitPoints();
        MenuFillMagicPoints();
        arena.says = ARENA_SAYS_RESTED;
    }
}

void arena_open_shop(void)
{
    enum { SHOP_ASKED = 0x80 };

    arena.shows = false;
    field_requests.menu = true;
    field_requests.menu_asked = SHOP_ASKED;
}

static void choose_in_hub(void)
{
    arena.says = ARENA_SAYS_NOTHING;
    switch ((HubLine)arena.chosen) {
    case HUB_FIGHT:
        arena_run_keep(arena.wave, arena.seed);
        arena_show_page(ARENA_FIGHT);
        break;
    case HUB_SHOP:
        arena_open_shop();
        break;
    case HUB_MENU:
        arena.shows = false;
        arena.asks_for_menu = true;
        break;
    case HUB_REST:
        rest();
        break;
    default:
        arena_run_keep(arena.wave, arena.seed);
        arena.shows = false;
        system_restart();
        break;
    }
}

/* ---- the wave ---- */

/* The wave is named for a moment; then its battle begins. */
void arena_run_fight(void)
{
    enum { NAMED_FOR = 75, BOSS_SONG = 0x29, NO_ESCAPE = 0x80 };       /* SETUP_NO_ESCAPE (btlgfx/btlgfx_screen.h) */

    arena.shows = true;
    if (++arena.turns < NAMED_FOR) {
        return;
    }
    if (arena.enemies.boss) {
        battle_song = BOSS_SONG;
    }
    battle_request.setup = NO_ESCAPE;
    battle_request.options = BATTLE_MAY_BE_LOST;
    game.story[STORY_BATTLE_RESULT] = NO_RESULT;
    field_requests.battle = true;
    field_requests.battle_done = false;
    arena.shows = false;
    arena.page = ARENA_FOUGHT;
}

static void wave_won(void)
{
    arena.new_best = arena_beaten(arena.wave, arena.team);
    arena.prize = arena_prize();
    game.money = game.money + arena.prize < MOST_MONEY ? game.money + arena.prize : MOST_MONEY;
    if (arena.enemies.boss) {
        MenuFillHitPoints();
        MenuFillMagicPoints();
    }
    arena.wave++;
    arena.won = true;
    arena.says = ARENA_SAYS_WON;
    arena_run_keep(arena.wave, arena.seed);
    arena_show_page(ARENA_HUB);
}

ArenaResult arena_battle_result(void)
{
    if (!field_requests.battle_done) {
        return ARENA_FIGHTS_ON;
    }
    field_requests.battle_done = false;
    if (game.story[STORY_BATTLE_RESULT] == BATTLE_LOST) {
        return ARENA_LOST;
    }
    MenuUpdateAllValues();              /* a level that was gained counts at once, not after the next battle */
    return ARENA_WON;
}

static void run_fought(void)
{
    ArenaResult result = arena_battle_result();

    if (result == ARENA_FIGHTS_ON) {
        return;
    }
    if (result == ARENA_LOST) {
        arena_run_ends();
        arena.page = ARENA_OVER;
        arena.turns = 0;
    } else {
        wave_won();
    }
}

static void run_over(void)
{
    enum { SEEN_FOR = 40 };

    arena.shows = true;
    if (arena.turns < SEEN_FOR) {
        arena.turns++;
    } else if (buttons.pressed & (WORK_CONFIRM | WORK_CANCEL)) {
        arena_sound();
        MenuNewGameMemory();
        exit_taken = enter_lobby();
        field_requests.leave = true;
    }
}

static void run_lines(void)
{
    arena.shows = true;
    arena.turns++;
    arena.seed += arena.page != ARENA_HUB;
    move_hand();
    if (touch_chooses() || (buttons.pressed & WORK_CONFIRM)) {
        arena_sound();
        if (arena.page == ARENA_LOBBY) {
            choose_in_lobby();
        } else if (arena.page == ARENA_TEAM) {
            choose_in_team();
        } else {
            choose_in_hub();
        }
    } else if ((buttons.pressed & WORK_CANCEL) && arena.page == ARENA_TEAM) {
        arena_sound();
        if (arena.picked != 0) {
            arena.picked--;
        } else {
            arena.page = ARENA_LOBBY;
            arena.chosen = LOBBY_NEW;
            arena.sure = false;
        }
    }
}

/* Nobody walks about in the arena: the party waits while the player chooses. */
void arena_turn(void)
{
    if (!arena.on) {
        return;
    }
    field_party.player_control = false;
    if (field_screen.brightness != FULL_BRIGHTNESS || field_leaves.way != WAY_NONE || field_requests.menu
        || field_requests.battle || field_requests.leave) {
        return;
    }
    if (rift_on()) {
        rift_turn();
        return;
    }
    switch ((ArenaPage)arena.page) {
    case ARENA_FIGHT:
        arena_run_fight();
        break;
    case ARENA_FOUGHT:
        run_fought();
        break;
    case ARENA_OVER:
        run_over();
        break;
    case ARENA_HELP:
        arena.shows = true;
        if (!help_turn()) {
            arena.page = ARENA_LOBBY;
            arena.chosen = LOBBY_HELP;
        }
        break;
    default:
        run_lines();
        break;
    }
}
