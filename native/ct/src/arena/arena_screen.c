/* arena_screen.c: the arena's windows, over the picture and drawn as the pause screen is (pause/pause_art.h). */
#include <stdio.h>

#include "arena/arena_file.h"
#include "arena/arena_parts.h"
#include "data/text_tables.h"
#include "pause/pause_art.h"
#include "rift/rift.h"

enum { TEXT = 40 };

static void window(ArtScreen *screen, ArtBox box)
{
    art_window(screen, &box, game.settings.window_design);
}

static void put_number(ArtScreen *screen, int right, int y, const char *before, u32 number, const char *behind)
{
    char text[TEXT];

    snprintf(text, sizeof text, "%s%u%s", before, (unsigned)number, behind);
    art_text(screen, right - (int)art_letters(text) * LETTER_DOTS, y, text, COLOUR_WHITE);
}

static unsigned name_letters(const u8 *name)
{
    unsigned letters = 0;

    while (letters < NAME_LETTERS - 1 && name[letters] != 0) {
        letters++;
    }
    return letters;
}

/* ---- the line at the foot ---- */

static const char *says_of_line(char text[TEXT])
{
    static const char *const lobby[] = {
        [LOBBY_GO_ON] = "Go on with the saved run", [LOBBY_NEW] = "Choose a team and begin at wave 1",
        [LOBBY_LEAVE] = "Back to the title"
    };
    static const char *const hub[] = {
        [HUB_FIGHT] = "The next wave of enemies", [HUB_SHOP] = "New wares come as you go on",
        [HUB_MENU] = "Equipment, items and techs", [HUB_REST] = NULL, [HUB_LEAVE] = "You can go on from here later"
    };
    static const char *const fighters[CHARACTERS] = {
        [CRONO] = "Crono: sword, Lightning", [MARLE] = "Marle: bow, Water and healing", [LUCCA] = "Lucca: gun, Fire",
        [ROBO] = "Robo: fists, Shadow and healing", [FROG] = "Frog: sword, Water and healing",
        [AYLA] = "Ayla: great strength, no magic", [MAGUS] = "Magus: scythe, magic of all kinds"
    };

    switch ((ArenaPage)arena.page) {
    case ARENA_LOBBY:
        return arena.chosen < LOBBY_LINES ? lobby[arena.chosen] : "";
    case ARENA_TEAM:
        return arena.chosen < CHARACTERS ? fighters[arena.chosen] : "Begin with these three";
    default:
        if (arena.chosen == HUB_REST) {
            snprintf(text, TEXT, "Heal everybody for %u G", (unsigned)arena_rest_price());
            return text;
        }
        return arena.chosen < HUB_LINES ? hub[arena.chosen] : "";
    }
}

static void draw_foot(ArtScreen *screen)
{
    enum { X = 24, Y = 194 };
    char text[TEXT];
    const char *says = "";

    switch ((ArenaWord)arena.says) {
    case ARENA_SAYS_SURE:
        says = "This ends the saved run. Again?";
        break;
    case ARENA_SAYS_NO_MONEY:
        says = "Not enough money";
        break;
    case ARENA_SAYS_RESTED:
        says = "Everybody is well again";
        break;
    case ARENA_SAYS_FULL:
        says = "Nobody needs it";
        break;
    case ARENA_SAYS_THREE:
        says = "Choose three first";
        break;
    case ARENA_SAYS_WON:
        snprintf(text, sizeof text, "Wave %u won: %u G prize%s", arena.wave - 1u, (unsigned)arena.prize,
                 arena.new_best ? ". New best!" : "");
        says = text;
        break;
    default:
        says = says_of_line(text);
        break;
    }
    window(screen, (ArtBox){ 8, 184, 30, 4 });
    art_text_large(screen, X, Y, says, COLOUR_LARGE);
}

/* ---- the pages ---- */

static void draw_line(ArtScreen *screen, int x, int y, unsigned line, const char *text)
{
    art_text(screen, x, y, text, COLOUR_WHITE);
    if (arena.chosen == line) {
        art_hand(screen, x, y);
    }
}

static void draw_lobby(ArtScreen *screen)
{
    enum { X = 80, FIRST_Y = 104, DOWN = 16 };
    const ArenaRecord *record = arena_record();
    char text[TEXT];

    window(screen, (ArtBox){ 48, 24, 20, 7 });
    art_text_large(screen, 88, 34, "Battle Arena", COLOUR_LARGE);
    if (record->best != 0) {
        snprintf(text, sizeof text, "Best: %u", record->best);
        art_text(screen, 64, 56, text, COLOUR_YELLOW);
        for (unsigned place = 0; place < PARTY; place++) {
            art_face(screen, 152 + (int)place * 16, 52, record->best_team[place]);
        }
    } else {
        art_text(screen, 72, 56, "No waves won yet", COLOUR_WHITE);
    }
    window(screen, (ArtBox){ 48, 88, 20, 9 });
    if (arena_line_there(LOBBY_GO_ON)) {
        snprintf(text, sizeof text, "Go on: wave %u", arena_run_wave());
        draw_line(screen, X, FIRST_Y, LOBBY_GO_ON, text);
    } else {
        art_text(screen, X, FIRST_Y, "Go on", COLOUR_DIM);
    }
    draw_line(screen, X, FIRST_Y + DOWN, LOBBY_NEW, "New run");
    draw_line(screen, X, FIRST_Y + 2 * DOWN, LOBBY_LEAVE, "Leave");
}

static void draw_team(ArtScreen *screen)
{
    enum { X = 64, NAME_X = 88, FIRST_Y = 32, DOWN = 17, IN_FACE = 4, MARK_X = 144 };

    window(screen, (ArtBox){ 32, 8, 24, 21 });
    art_text(screen, 64, 18, "Choose three", COLOUR_YELLOW);
    for (unsigned number = 0; number < CHARACTERS; number++) {
        int y = FIRST_Y + (int)number * DOWN;

        art_face(screen, X, y, number);
        art_codes(screen, NAME_X, y + IN_FACE, game.names[number], name_letters(game.names[number]),
                  arena_is_picked((u8)number) ? COLOUR_YELLOW : COLOUR_WHITE);
        if (arena_is_picked((u8)number)) {
            art_text(screen, MARK_X, y + IN_FACE, "in", COLOUR_YELLOW);
        }
        if (arena.chosen == number) {
            art_hand(screen, X, y + IN_FACE);
        }
    }
    art_text(screen, X, FIRST_Y + CHARACTERS * DOWN + IN_FACE, "Begin",
             arena.picked == PARTY ? COLOUR_WHITE : COLOUR_DIM);
    if (arena.chosen == TEAM_BEGIN) {
        art_hand(screen, X, FIRST_Y + CHARACTERS * DOWN + IN_FACE);
    }
}

static void draw_member(ArtScreen *screen, int y, const Character *who)
{
    enum { X = 128, NAME_X = 148, RIGHT = 240 };
    char text[TEXT];

    art_face(screen, X, y, who->number);
    art_codes(screen, NAME_X, y, game.names[who->number], name_letters(game.names[who->number]), COLOUR_WHITE);
    put_number(screen, RIGHT, y, "LV ", who->level, "");
    snprintf(text, sizeof text, "%3u/%3u %2u", who->hp, who->hp_most_with_gear, who->mp);
    art_text(screen, NAME_X, y + 10, text, who->hp <= who->hp_most_with_gear / 4 ? COLOUR_YELLOW : COLOUR_WHITE);
}

static void draw_hub(ArtScreen *screen)
{
    enum { X = 32, FIRST_Y = 48, DOWN = 16, TEAM_Y = 24, TEAM_DOWN = 26 };
    static const char *const lines[HUB_LINES] = {
        [HUB_SHOP] = "Shop", [HUB_MENU] = "Menu", [HUB_REST] = "Rest", [HUB_LEAVE] = "Save, quit"
    };
    char text[TEXT];

    window(screen, (ArtBox){ 8, 16, 14, 16 });
    snprintf(text, sizeof text, "Wave %u", arena.wave);
    art_text_large(screen, 24, 26, text, COLOUR_LARGE);
    for (unsigned line = 0; line < HUB_LINES; line++) {
        draw_line(screen, X, FIRST_Y + (int)line * DOWN, line,
                  line != HUB_FIGHT ? lines[line] : arena.wave % BOSS_EVERY == 0 ? "Fight boss" : "Fight");
    }
    window(screen, (ArtBox){ 120, 16, 16, 16 });
    for (unsigned place = 0; place < PARTY; place++) {
        if (member_there(place)) {
            draw_member(screen, TEAM_Y + 2 + (int)place * TEAM_DOWN, member_of(place));
        }
    }
    put_number(screen, 240, 112, "", game.money, " G");
    put_number(screen, 240, 126, "Best wave ", arena_record()->best, "");
}

/* The wave as it begins, and a boss by his name. */
static void draw_fight(ArtScreen *screen)
{
    const u8 *name = enemy_names[arena.enemies.kinds[0]];
    unsigned letters = NAME_ROW;
    char text[TEXT];

    window(screen, (ArtBox){ 72, 8, 14, arena.enemies.boss ? 6 : 4 });
    snprintf(text, sizeof text, arena.enemies.boss ? "Boss wave %u" : "Wave %u", arena.wave);
    art_text_large(screen, 128 - (int)art_letters(text) * 4, 18, text, COLOUR_LARGE);
    if (!arena.enemies.boss) {
        return;
    }
    while (letters > 0 && name[letters - 1] == NAME_END) {
        letters--;
    }
    art_codes(screen, 128 - (int)letters * 4, 36, name, letters, COLOUR_YELLOW);
}

static void draw_over(ArtScreen *screen)
{
    char text[TEXT];

    window(screen, (ArtBox){ 40, 72, 22, 8 });
    snprintf(text, sizeof text, "Beaten in wave %u", arena.wave);
    art_text_large(screen, 72, 84, text, COLOUR_LARGE);
    if (arena.wave > 1) {
        snprintf(text, sizeof text, "Waves won   %u", arena.wave - 1u);
        art_text(screen, 72, 104, text, COLOUR_WHITE);
    }
    snprintf(text, sizeof text, "Best wave   %u", arena_record()->best);
    art_text(screen, 72, 116, text, arena.new_best ? COLOUR_YELLOW : COLOUR_WHITE);
}

void arena_draw(void)
{
    static ArtScreen screen;

    if (rift_on()) {
        rift_draw();
        return;
    }
    art_clear(&screen);
    switch ((ArenaPage)arena.page) {
    case ARENA_LOBBY:
        draw_lobby(&screen);
        break;
    case ARENA_TEAM:
        draw_team(&screen);
        break;
    case ARENA_HUB:
        draw_hub(&screen);
        break;
    case ARENA_FIGHT:
        draw_fight(&screen);
        break;
    default:
        draw_over(&screen);
        break;
    }
    if (arena.page != ARENA_FIGHT && arena.page != ARENA_OVER) {
        draw_foot(&screen);
    }
    panel_put(&screen);
}
