/* rift_screen.c: the rift's windows: the map with its paths, the cards, and the pages of the way (pause/pause_art.h). */
#include <stdio.h>
#include <string.h>

#include "data/items_tables.h"
#include "data/text_tables.h"
#include "menu/menu.h"
#include "menu/menu_gear.h"
#include "pause/pause_art.h"
#include "rift/rift_file.h"
#include "rift/rift_parts.h"

enum { TEXT = 48, MIDDLE = SCREEN_WIDTH / 2 };
static ArtScreen screen;

static void window(int x, int y, unsigned columns, unsigned rows)
{
    const ArtBox box = { (s16)x, (s16)y, (u8)columns, (u8)rows };

    art_window(&screen, &box, game.settings.window_design);
}

static void text_at(int x, int y, const char *text, PauseColour colour)
{
    art_text(&screen, x, y, text, colour);
}

static void text_right(int right, int y, const char *text, PauseColour colour)
{
    text_at(right - (int)art_letters(text) * LETTER_DOTS, y, text, colour);
}

static void title_at(int x, int y, const char *text)
{
    (void)art_text_large(&screen, x, y, text, COLOUR_LARGE);
}

static void line_at(int x, int y, unsigned line, const char *text)
{
    text_at(x, y, text, rift_line_there(line) ? COLOUR_WHITE : COLOUR_DIM);
    if (rift.chosen == line) {
        art_hand(&screen, x, y);
    }
}

/* A text over as many lines as it takes, broken between words. */
static void text_over_lines(int x, int y, int down, unsigned letters, const char *text, PauseColour colour)
{
    while (*text != 0) {
        char line[TEXT];
        size_t length = strlen(text), next;

        if (length > letters) {
            length = letters;
            while (length > 0 && text[length] != ' ') {
                length--;
            }
            length = length == 0 ? letters : length;
        }
        snprintf(line, sizeof line, "%.*s", (int)length, text);
        text_at(x, y, line, colour);
        next = length + strspn(text + length, " ");
        text += next;
        y += down;
    }
}

/* One line in the large letters, or two in the small ones when it is longer than the window. */
static void foot(const char *says)
{
    enum { X = 24, WIDE = 208, LETTERS = WIDE / LETTER_DOTS };
    static ArtScreen aside;

    window(8, 184, 30, 4);
    says = rift.says != NULL ? rift.says : says;
    if (art_text_large(&aside, 0, 0, says, COLOUR_LARGE) <= WIDE) {
        title_at(X, 194, says);
    } else {
        text_over_lines(X, 192, 10, LETTERS, says, COLOUR_WHITE);
    }
}

/* ---- small pictures ---- */

enum { ICON = 11 };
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

static void icon_at(int x, int y, NodeKind kind, bool dim)
{
    for (int row = 0; row < ICON; row++) {
        for (int column = 0; column < ICON; column++) {
            char letter = icons[kind][row][column];

            for (unsigned n = 0; n < COUNT(inks); n++) {
                if (inks[n].letter == letter) {
                    u16 colour = inks[n].colour;

                    art_dot(&screen, x + column, y + row, dim ? (u16)((colour >> 1) & 0x3DEF) : colour);
                }
            }
        }
    }
}

/* A frame around the node that the hand is at, and around those they were at. */
static void frame_at(int x, int y, u16 colour)
{
    enum { FROM = -3, TO = ICON + 2 };

    for (int n = FROM + 1; n < TO; n++) {
        art_dot(&screen, x + n, y + FROM, colour);
        art_dot(&screen, x + n, y + TO, colour);
        art_dot(&screen, x + FROM, y + n, colour);
        art_dot(&screen, x + TO, y + n, colour);
    }
}

/* ---- the map ---- */

enum { MAP_LEFT = 12, MAP_RIGHT = 244, MAP_X = 26, MAP_ACROSS = 40, MAP_MIDDLE = 63, MAP_DOWN = 23, MAP_LOW = 123 };
enum { WHITE = 0x7FFF, YELLOW = 0x2BBF, PLAIN = 0x5AD6, FAINT = 0x2D28, CLEAR = 0x7F6A, GROUND = 0x1062 };

/* A node lies a little aside of its place, always the same in the same run. */
static int aside(unsigned row, unsigned column, unsigned which, int most)
{
    u32 chance = rift.run.seed + rift.run.act * 977u + row * 131u + column * 17u + which;

    return (int)arena_chance(&chance, 2u * (unsigned)most + 1u) - most;
}

static int node_x(unsigned row, unsigned column)
{
    return MAP_X + ((int)row - (int)rift_first_seen()) * MAP_ACROSS + (row == BOSS_ROW ? 0 : aside(row, column, 1, 3));
}

/* Each step has its nodes around the middle. */
static int node_y(unsigned row, unsigned column)
{
    int middle = MAP_MIDDLE - ICON / 2;

    return row == BOSS_ROW ? middle
                           : middle + (2 * (int)column - (int)rift_step_count(&rift.map, row) + 1) * MAP_DOWN / 2
                                 + aside(row, column, 2, 2);
}

/* Which nodes can still be come to: from the one under the hand, or from any that can be chosen now. */
static void find_open(u8 open[RIFT_ROWS])
{
    unsigned now = rift.run.rows_done;

    memset(open, 0, RIFT_ROWS);
    for (unsigned column = 0; column < RIFT_COLUMNS; column++) {
        if (rift_line_there(column) && (rift.chosen >= RIFT_COLUMNS || column == rift.chosen)) {
            open[now] |= (u8)(1u << column);
        }
    }
    for (unsigned row = now; row + 1 < RIFT_ROWS; row++) {
        for (unsigned column = 0; column < RIFT_COLUMNS; column++) {
            open[row + 1] |= open[row] & (1u << column) ? rift.map.ways[row][column] : 0;
        }
    }
}

/* A straight way from one node to one of the next step, two dots strong when it counts now. */
static void draw_way(unsigned row, unsigned from, unsigned to, u16 colour, bool strong)
{
    enum { STEPS = 64, GAP = 4 };
    int x1 = node_x(row, from) + ICON + GAP, y1 = node_y(row, from) + ICON / 2;
    int x2 = node_x(row + 1, to) - GAP - 1, y2 = node_y(row + 1, to) + ICON / 2;

    for (int n = 0; n <= STEPS; n++) {
        int x = x1 + (x2 - x1) * n / STEPS, y = y1 + (y2 - y1) * n / STEPS;

        if (x >= MAP_LEFT && x < MAP_RIGHT) {
            art_dot(&screen, x, y, colour);
            if (strong) {
                art_dot(&screen, x, y + 1, colour);
            }
        }
    }
}

/* In rounds, so that what counts lies above the rest. */
enum { WAYS_SHUT, WAYS_OPEN, WAYS_NEXT, WAYS_CHOSEN, WAYS_GONE, WAY_ROUNDS };

static unsigned way_round(const u8 open[RIFT_ROWS], unsigned row, unsigned from, unsigned to)
{
    unsigned now = rift.run.rows_done;

    if (row + 1 < now) {
        return rift.run.path[row] == from && rift.run.path[row + 1] == to ? WAYS_GONE : WAYS_SHUT;
    }
    if (row + 1 == now) {
        return rift.run.path[row] != from ? WAYS_SHUT : to == rift.chosen ? WAYS_CHOSEN : WAYS_NEXT;
    }
    return (open[row] & (1u << from)) == 0 ? WAYS_SHUT : row == now && from == rift.chosen ? WAYS_NEXT : WAYS_OPEN;
}

static void draw_ways(const u8 open[RIFT_ROWS])
{
    static const u16 colours[WAY_ROUNDS] = {
        [WAYS_SHUT] = FAINT, [WAYS_OPEN] = PLAIN, [WAYS_NEXT] = CLEAR, [WAYS_CHOSEN] = WHITE, [WAYS_GONE] = YELLOW
    };

    for (unsigned round = 0; round < WAY_ROUNDS; round++) {
        for (unsigned at = 0; at < BOSS_ROW * RIFT_COLUMNS * RIFT_COLUMNS; at++) {
            unsigned row = at / (RIFT_COLUMNS * RIFT_COLUMNS), from = at / RIFT_COLUMNS % RIFT_COLUMNS;
            unsigned to = at % RIFT_COLUMNS;

            if (rift_can_reach(&rift.map, row, from, to) && way_round(open, row, from, to) == round) {
                draw_way(row, from, to, colours[round], round >= WAYS_NEXT);
            }
        }
    }
}

static const char *node_name(NodeKind kind)
{
    static const char *const names[NODE_KINDS] = {
        [NODE_BATTLE] = "Battle", [NODE_ELITE] = "Elite battle", [NODE_BOSS] = "Boss", [NODE_SHOP] = "Shop",
        [NODE_EVENT] = "Unknown", [NODE_SHRINE] = "Shrine", [NODE_CAMP] = "Campfire", [NODE_CHEST] = "Treasure"
    };

    return names[kind];
}

static const char *node_does(NodeKind kind)
{
    static const char *const does[NODE_KINDS] = {
        [NODE_SHOP] = "Goods, healing, one upgrade", [NODE_EVENT] = "A chance, or a danger",
        [NODE_SHRINE] = "Choose a skill or strength", [NODE_CAMP] = "Rest, train or learn a skill",
        [NODE_CHEST] = "Take one of the things here"
    };

    return does[kind];
}

static void draw_party(int x, int y)
{
    char text[TEXT];

    for (unsigned place = 0; place < rift_members(); place++) {
        const Character *who = member_of(place);
        int top = y + (int)place * 36;

        art_face(&screen, x, top, who->number);
        snprintf(text, sizeof text, "LV%u", who->level);
        text_at(x + 20, top + 5, text, COLOUR_WHITE);
        snprintf(text, sizeof text, "%u/%u", who->hp, who->hp_most_with_gear);
        text_at(x, top + 18, text, who->hp <= who->hp_most_with_gear / 4 ? COLOUR_YELLOW : COLOUR_WHITE);
        snprintf(text, sizeof text, "%u/%uMP", who->mp, who->mp_most);
        text_at(x, top + 27, text, COLOUR_WHITE);
    }
}

static const char *const ages[RIFT_ACTS] = { "Age 1", "Age 2", "Age 3" };

static unsigned name_length(const u8 *name)
{
    unsigned letters = NAME_ROW;

    while (letters > 0 && name[letters - 1] == NAME_END) {
        letters--;
    }
    return letters;
}

/* Who waits there: each kind once, and how many. */
static void draw_enemies(int x, int y, unsigned column)
{
    ArenaWave wave;
    char text[TEXT];

    rift_peek(column, &wave);
    for (unsigned n = 0; n < wave.count; n++) {
        const u8 *name = enemy_names[wave.kinds[n]];
        unsigned many = 0, first = n;

        for (unsigned other = 0; other < wave.count; other++) {
            if (wave.kinds[other] == wave.kinds[n]) {
                many++;
                first = other < first ? other : first;
            }
        }
        if (first != n) {
            continue;
        }
        if (n > 0) {
            text_at(x - LETTER_DOTS, y, ",", COLOUR_WHITE);
            x += LETTER_DOTS;
        }
        if (many > 1) {
            snprintf(text, sizeof text, "%u", many);
            text_at(x, y, text, COLOUR_WHITE);
            x += 2 * LETTER_DOTS;
        }
        art_codes(&screen, x, y, name, name_length(name), COLOUR_WHITE);
        x += (int)(name_length(name) + 1) * LETTER_DOTS;
    }
}

/* What the node under the hand is, and what can come after it. */
static void draw_node_told(int x, int y)
{
    NodeKind kind = (NodeKind)rift.map.kinds[rift.run.rows_done][rift.chosen];
    unsigned kinds = 0;

    if (kind == NODE_NONE) {
        return;
    }
    text_at(x, y, node_name(kind), COLOUR_YELLOW);
    if (kind == NODE_BATTLE || kind == NODE_ELITE || kind == NODE_BOSS) {
        draw_enemies(x, y + 11, rift.chosen);
    } else {
        text_at(x, y + 11, node_does(kind), COLOUR_WHITE);
    }
    if (rift.run.rows_done == BOSS_ROW) {
        return;
    }
    text_at(x, y + 24, "Leads to", COLOUR_DIM);
    x += 9 * LETTER_DOTS;
    for (unsigned to = 0; to < RIFT_COLUMNS; to++) {
        u8 next = rift.map.kinds[rift.run.rows_done + 1][to];

        if (rift_can_reach(&rift.map, rift.run.rows_done, rift.chosen, to) && !(kinds & (1u << next))) {
            kinds |= 1u << next;
            icon_at(x, y + 22, (NodeKind)next, false);
            x += ICON + 5;
        }
    }
}

static void draw_nodes(const u8 open[RIFT_ROWS], bool hand)
{
    unsigned now = rift.run.rows_done, first = rift_first_seen();

    for (unsigned row = first; row < first + MAP_SEEN; row++) {
        for (unsigned column = 0; column < RIFT_COLUMNS; column++) {
            bool gone = row < now && rift.run.path[row] == column, next = row == now && rift_line_there(column);
            NodeKind kind = (NodeKind)rift.map.kinds[row][column];
            int x = node_x(row, column), y = node_y(row, column);

            if (kind == NODE_NONE) {
                continue;
            }
            icon_at(x, y, kind, !gone && !next && !(open[row] & (1u << column)));
            if (gone) {
                frame_at(x, y, YELLOW);
            } else if (next && hand) {
                frame_at(x, y, column == rift.chosen ? WHITE : CLEAR);
                if (column == rift.chosen) {
                    art_hand(&screen, x - 3, y + 2);
                }
            }
        }
    }
}

/* Dark behind the ways, so that they stand out whatever window the player has chosen. */
static void draw_ground(void)
{
    enum { TOP = 7, FOOT = 137 };

    for (int y = TOP; y < FOOT; y++) {
        for (int x = MAP_LEFT; x < MAP_RIGHT; x++) {
            art_dot(&screen, x, y, GROUND);
        }
    }
}

/* The letters have no arrows. `on`: to the right. */
static void arrow_at(int x, int y, bool on)
{
    enum { HALF = 4 };

    for (int across = 0; across <= HALF; across++) {
        for (int down = -across; down <= across; down++) {
            art_dot(&screen, on ? x + HALF - across : x + across, y + HALF + down, WHITE);
        }
    }
}

/* Which step this is, and that there is more to see on either side. */
static void draw_where(void)
{
    enum { LEFT = 16, RIGHT_END = 240, Y = MAP_LOW + 4, ARROW = 12 };
    char text[TEXT];

    snprintf(text, sizeof text, "Step %u/%u", rift.run.rows_done + 1u, (unsigned)RIFT_ROWS);
    text_at(LEFT, Y, text, COLOUR_DIM);
    if (rift_first_seen() < RIFT_ROWS - MAP_SEEN) {
        text_right(RIGHT_END - ARROW, Y, "Look ahead", COLOUR_WHITE);
        arrow_at(RIGHT_END - ARROW + 3, Y - 1, true);
    } else if (rift.ahead > 0) {
        text_right(RIGHT_END - ARROW, Y, "Look back", COLOUR_WHITE);
    }
    if (rift.ahead > 0) {
        arrow_at(RIGHT_END - ARROW - 10 * LETTER_DOTS - 9, Y - 1, false);
    }
}

static void draw_map(bool hand)
{
    enum { X = 20, RIGHT = 236, Y = 150, BUTTONS_Y = 208 };
    char text[TEXT];
    u8 open[RIFT_ROWS];

    find_open(open);
    window(4, 0, 31, 18);
    draw_ground();
    draw_ways(open);
    draw_nodes(open, hand);
    draw_where();
    window(4, 144, 31, 10);
    if (hand && rift.chosen < RIFT_COLUMNS) {
        draw_node_told(X, Y + 2);
    } else if (hand) {
        text_at(X, Y + 2, rift.chosen == MAP_PARTY ? "Party" : rift.chosen == MAP_SKILLS ? "Skills and status" : "More",
                COLOUR_YELLOW);
        text_over_lines(X, Y + 13, 10, 26,
                        rift.chosen == MAP_PARTY ? (rift_better_there() ? "There is better gear in your bag. Put it on here."
                                                                        : "Equipment, items, order and settings.")
                        : rift.chosen == MAP_SKILLS ? "Figures, gear, every skill and power found so far."
                                                    : "Save and quit, or end the run.", COLOUR_WHITE);
    }
    snprintf(text, sizeof text, "%s", ages[rift.run.act % RIFT_ACTS]);
    text_right(RIGHT, Y + 2, text, COLOUR_DIM);
    for (unsigned place = 0; place < rift_members(); place++) {
        const Character *who = member_of(place);
        int x = X - 4 + (int)place * 50;

        snprintf(text, sizeof text, "%u", who->hp);
        art_face(&screen, x, 187, who->number);
        text_at(x + 18, 192, text, who->hp <= who->hp_most_with_gear / 4 ? COLOUR_YELLOW : COLOUR_WHITE);
    }
    snprintf(text, sizeof text, "%uG", (unsigned)game.money);
    text_right(RIGHT, 184, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "%u", (unsigned)rift_crystals_earned());
    text_right(RIGHT, 195, text, COLOUR_WHITE);
    icon_at(RIGHT - ((int)art_letters(text) + 1) * LETTER_DOTS - 6, 193, NODE_SHRINE, false);
    if (hand) {
        line_at(X + 8, BUTTONS_Y, MAP_PARTY, "Equip");
        if (rift_better_there()) {
            text_at(X + 8, BUTTONS_Y, "Equip!", COLOUR_YELLOW);
        }
        line_at(X + 88, BUTTONS_Y, MAP_SKILLS, "Skills");
        line_at(X + 168, BUTTONS_Y, MAP_MORE, "More");
    }
}

static void draw_more(void)
{
    static const char *const lines[MORE_LINES] = {
        [MORE_BACK] = "Back to the map", [MORE_SAVE] = "Save and quit", [MORE_GIVE_UP] = "End this run"
    };
    static const char *const says[MORE_LINES] = {
        [MORE_BACK] = "Choose the way", [MORE_SAVE] = "Go on from here later", [MORE_GIVE_UP] = "You keep the crystals of it"
    };

    draw_map(false);
    window(48, 40, 20, 10);
    for (unsigned line = 0; line < MORE_LINES; line++) {
        line_at(72, 56 + (int)line * 18, line, lines[line]);
    }
    foot(says[rift.chosen % MORE_LINES]);
}

/* ---- the lobby ---- */

static void draw_lobby(void)
{
    static const char *const lines[RIFT_LOBBY_LINES] = {
        [RIFT_GO_ON] = "Go on", [RIFT_NEW] = "New run", [RIFT_CRYSTALS] = "Spend crystals", [RIFT_LEAVE] = "Leave"
    };
    static const char *const says[RIFT_LOBBY_LINES] = {
        [RIFT_GO_ON] = "Go on with the saved run", [RIFT_NEW] = "Find a way through three ages",
        [RIFT_CRYSTALS] = "Characters, places and gifts", [RIFT_LEAVE] = "Back to the title"
    };
    const RiftStays *stays = rift_stays();
    char text[TEXT];

    window(48, 16, 20, 9);
    title_at(100, 26, "Time Rift");
    icon_at(64, 44, NODE_SHRINE, false);
    snprintf(text, sizeof text, "%u crystals", (unsigned)stays->crystals);
    text_at(80, 46, text, COLOUR_YELLOW);
    snprintf(text, sizeof text, "Best: %u of %u", stays->best, RIFT_ACTS * RIFT_ROWS);
    text_at(64, 60, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "Runs %u  Won %u", stays->runs, stays->wins);
    text_at(64, 71, text, COLOUR_WHITE);
    window(48, 92, 20, 10);
    for (unsigned line = 0; line < RIFT_LOBBY_LINES; line++) {
        line_at(80, 104 + (int)line * 16, line, lines[line]);
    }
    foot(says[rift.chosen % RIFT_LOBBY_LINES]);
}

static void draw_unlocks(void)
{
    enum { IN_VIEW = 7, X = 40, FIRST_Y = 38, DOWN = 13, ABOUT_Y = 154 };
    u32 price = rift_unlock_price(rift.chosen);
    char text[TEXT];

    window(8, 4, 30, 17);
    title_at(24, 13, "Time Crystals");
    snprintf(text, sizeof text, "%u", (unsigned)rift_stays()->crystals);
    text_right(232, 17, text, COLOUR_YELLOW);
    icon_at(232 - ((int)art_letters(text) + 2) * LETTER_DOTS, 15, NODE_SHRINE, false);
    if (rift.chosen < rift.top) {
        rift.top = rift.chosen;
    } else if (rift.chosen >= rift.top + IN_VIEW) {
        rift.top = (u8)(rift.chosen - IN_VIEW + 1);
    }
    for (unsigned n = 0; n < IN_VIEW; n++) {
        unsigned line = rift.top + n, have, most;
        int y = FIRST_Y + (int)n * DOWN;
        u32 costs = rift_unlock_price(line);

        rift_unlock_steps(line, &have, &most);
        line_at(X, y, line, rift_unlock_name(line));
        if (most > 1) {
            snprintf(text, sizeof text, "%u/%u", have, most);
            text_at(160, y, text, COLOUR_WHITE);
        }
        snprintf(text, sizeof text, "%u", (unsigned)costs);
        text_right(232, y, costs == 0 ? "Have" : text,
                   costs == 0 ? COLOUR_DIM : costs <= rift_stays()->crystals ? COLOUR_YELLOW : COLOUR_WHITE);
    }
    window(8, 140, 30, 10);
    text_at(24, ABOUT_Y - 4, rift_unlock_name(rift.chosen), COLOUR_YELLOW);
    snprintf(text, sizeof text, "%u of %u", rift.chosen + 1u, (unsigned)UNLOCKS);
    text_right(232, ABOUT_Y - 4, text, COLOUR_DIM);
    text_over_lines(24, ABOUT_Y + 8, 10, 26, rift_unlock_does(rift.chosen), COLOUR_WHITE);
    if (rift.says != NULL) {
        text_at(24, 204, rift.says, COLOUR_YELLOW);
    } else if (price == 0) {
        text_at(24, 204, "You have all of this", COLOUR_DIM);
    } else {
        snprintf(text, sizeof text, "Costs %u, you have %u", (unsigned)price, (unsigned)rift_stays()->crystals);
        text_at(24, 204, text, COLOUR_DIM);
    }
}

static void draw_team(void)
{
    enum { X = 64, FIRST_Y = 32, DOWN = 17 };
    char text[TEXT];

    window(32, 8, 24, 21);
    snprintf(text, sizeof text, "Who goes: %u of %u", rift.picked, rift_party_places());
    text_at(56, 18, text, COLOUR_YELLOW);
    for (u8 number = 0; number < CHARACTERS; number++) {
        int y = FIRST_Y + number * DOWN;

        if (rift_owned(number)) {
            art_face(&screen, X, y, number);
        }
        line_at(X + 24, y + 4, number, rift_owned(number) ? rift_names[number] : "Locked");
        if (rift_picked(number)) {
            text_at(152, y + 4, "in", COLOUR_YELLOW);
        }
    }
    line_at(X + 24, FIRST_Y + CHARACTERS * DOWN + 4, TEAM_GO, "Begin");
    foot(rift.chosen == TEAM_GO ? "Step into the rift" : "Crystals open more");
}

/* ---- what they have ---- */

static void item_name_at(int x, int y, u8 item);

static void draw_members(void)
{
    char text[TEXT];
    const Character *who;

    window(8, 8, 30, 22);
    text_right(232, 18, "Left, right: more", COLOUR_DIM);
    if (rift.member >= rift_members()) {
        unsigned shown = 0;

        title_at(24, 14, "Powers");
        for (unsigned power = 0; power < POWERS; power++) {
            if (rift_has((Power)power)) {
                text_at(24 + (int)(shown % 2) * 108, 40 + (int)(shown / 2) * 16, power_texts[power].name, COLOUR_WHITE);
                shown++;
            }
        }
        if (shown == 0) {
            text_at(24, 40, "None yet", COLOUR_DIM);
        }
        snprintf(text, sizeof text, "Rise again: %u", rift.run.returns);
        text_at(24, 140, text, COLOUR_WHITE);
        snprintf(text, sizeof text, "Redraws: %u", rift.run.redraws);
        text_at(24, 156, text, COLOUR_WHITE);
        foot("Powers work for everybody");
        return;
    }
    who = member_of(rift.member);
    art_face(&screen, 24, 14, who->number);
    title_at(44, 14, rift_names[who->number]);
    snprintf(text, sizeof text, "LV %u  HP %u/%u  MP %u/%u", who->level, who->hp, who->hp_most_with_gear, who->mp, who->mp_most);
    text_at(24, 32, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "Power %2u Magic %2u Speed %2u", who->with_gear.power, who->with_gear.magic, who->with_gear.speed);
    text_at(24, 43, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "Hit   %2u Evade %2u Stam. %2u", who->with_gear.accuracy, who->with_gear.evasion,
             who->with_gear.stamina);
    text_at(24, 53, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "Attack %u  Defense %u", who->attack, who->defence);
    text_at(24, 63, text, COLOUR_YELLOW);
    for (unsigned class = 0; class < WORN_PLACES; class++) {
        item_name_at(24 + (int)(class % 2) * 104, 74 + (int)(class / 2) * 10,
                     *worn_item(member_of(rift.member), (ItemClass)class));
    }
    for (unsigned n = 0; n < OWN_SKILLS; n++) {
        u8 skill = rift.run.skills[who->number][n];
        int y = 97 + (int)n * 10;

        if (skill == 0) {
            text_at(40, y, "-", COLOUR_DIM);
            continue;
        }
        line_at(40, y, n, skill_texts[skill].name);
        text_at(144, y, rift_names[(skill - 1) / OWN_SKILLS], COLOUR_DIM);
        snprintf(text, sizeof text, "%u", technique_records[skill].costs[0]);
        text_right(232, y, text, COLOUR_WHITE);
    }
    snprintf(text, sizeof text, "%s", skill_texts[rift.run.skills[who->number][rift.chosen % OWN_SKILLS]].does);
    foot(text);
}

/* ---- cards ---- */

static const char *item_kind(u8 item)
{
    static const char *const kinds[] = {
        [CLASS_WEAPON] = "Weapon", [CLASS_ARMOUR] = "Armor", [CLASS_HELMET] = "Helmet", [CLASS_ACCESSORY] = "Accessory",
        [CLASS_OTHER] = "Item"
    };

    return kinds[MenuItemClass(item)];
}

static void item_name_at(int x, int y, u8 item)
{
    const u8 *name = item_names[item];

    art_codes(&screen, x, y, name, name_length(name), COLOUR_WHITE);
}

/* What a thing is good for; `text` has room for it. */
static const char *item_does(char text[TEXT], u8 item)
{
    static const struct { u8 item; const char *does; } known[] = {
        { 0xBD, "Restores 50 HP" }, { 0xBE, "Restores 200 HP" }, { 0xBF, "Restores 500 HP" }, { 0xC0, "Restores 10 MP" },
        { 0xC1, "Restores 30 MP" }, { 0xC2, "Restores 60 MP" }, { 0xC3, "Restores all HP and MP" },
        { 0xC4, "Restores all MP" }, { 0xC5, "All HP and MP, for everybody" }, { 0xC6, "Cures ailments" },
        { 0xC7, "Raises a fallen ally" }, { 0xCA, "Heals everybody" }, { 0xCB, "Less damage from magic" },
        { 0xCC, "Less damage from blows" }, { 0xCD, "Power up for good" }, { 0xCE, "Magic up for good" },
        { 0xCF, "Speed up for good" }
    };
    const ItemFacts *facts = &item_facts[item];
    u8 class = MenuItemClass(item);

    for (unsigned n = 0; n < COUNT(known); n++) {
        if (known[n].item == item) {
            return known[n].does;
        }
    }
    if (class == CLASS_ACCESSORY) {
        return "Wear it from the menu";
    }
    for (unsigned place = 0; place < rift_members(); place++) {
        Character *who = member_of(place);

        if ((facts->wearers & (0x80 >> who->number)) && class < WORN_PLACES) {
            snprintf(text, TEXT, "%s: %s %u, now %u", rift_names[who->number], class == CLASS_WEAPON ? "attack" : "defense",
                     facts->strength, item_facts[*worn_item(who, (ItemClass)class)].strength);
            return text;
        }
    }
    return "Wear it from the menu";
}

static const char *card_does(char text[TEXT], const RiftCard *card)
{
    switch ((CardKind)card->kind) {
    case CARD_SKILL:
        return skill_texts[card->value].does;
    case CARD_POWER:
        return power_texts[card->value].does;
    case CARD_ITEM:
        return item_does(text, card->value);
    default:
        snprintf(text, TEXT, "%s's %s for this run", rift_names[card->who], figure_names[card->value]);
        return text;
    }
}

static void draw_card(int y, unsigned line, const RiftCard *card)
{
    enum { X = 56 };
    char text[TEXT];

    switch ((CardKind)card->kind) {
    case CARD_SKILL:
        art_face(&screen, X, y, card->who);
        text_at(X + 24, y, skill_texts[card->value].name, card->rare ? COLOUR_YELLOW : COLOUR_WHITE);
        snprintf(text, sizeof text, "For %s, %u MP", rift_names[card->who], technique_records[card->value].costs[0]);
        break;
    case CARD_POWER:
        icon_at(X + 2, y + 2, NODE_SHRINE, false);
        text_at(X + 24, y, power_texts[card->value].name, COLOUR_YELLOW);
        snprintf(text, sizeof text, "Power for everybody");
        break;
    case CARD_ITEM:
        icon_at(X + 2, y + 2, NODE_CHEST, false);
        item_name_at(X + 24, y, card->value);
        if (card->amount > 1) {
            snprintf(text, sizeof text, "%s, %u of them", item_kind(card->value), card->amount);
        } else {
            snprintf(text, sizeof text, "%s", item_kind(card->value));
        }
        break;
    default:
        art_face(&screen, X, y, card->who);
        snprintf(text, sizeof text, "%s +%u", figure_names[card->value], card->amount);
        text_at(X + 24, y, text, card->rare ? COLOUR_YELLOW : COLOUR_WHITE);
        snprintf(text, sizeof text, "%s", rift_names[card->who]);
        break;
    }
    text_at(X + 24, y + 10, text, COLOUR_DIM);
    if (rift.chosen == line) {
        art_hand(&screen, X, y + 4);
    }
}

static void draw_cards(void)
{
    enum { FIRST_Y = 46, X = 56 };
    int down = rift.card_count > 3 ? 27 : 34;
    char text[TEXT];
    const char *title = rift.sort == CARDS_ITEMS ? "Take one" : rift.sort == CARDS_SKILLS ? "Learn a skill" : "Choose an upgrade";

    window(8, 8, 30, 22);
    title_at(24, 18, title);
    for (unsigned n = 0; n < rift.card_count; n++) {
        draw_card(FIRST_Y + (int)n * down, n, &rift.cards[n]);
    }
    if (rift.run.redraws != 0) {
        snprintf(text, sizeof text, "Redraw (%u)", rift.run.redraws);
        line_at(X, 154, rift_line_redraw(), text);
    }
    line_at(X, 167, rift_line_nothing(), "Take nothing");
    foot(rift.chosen < rift.card_count ? card_does(text, &rift.cards[rift.chosen])
         : rift.chosen == rift_line_redraw() ? "See others instead" : "Go on without");
}

/* ---- what happens ---- */

/* Gear that was just taken: who puts it on, and what that changes. */
static void draw_wear(void)
{
    ItemClass class = MenuItemClass(rift.found);
    unsigned line = 0;
    char text[TEXT];
    u8 place;

    window(8, 8, 30, 22);
    title_at(24, 18, "Put it on now?");
    item_name_at(24, 44, rift.found);
    if (class != CLASS_ACCESSORY) {
        snprintf(text, sizeof text, "%s %u", class == CLASS_WEAPON ? "Attack" : "Defense", item_facts[rift.found].strength);
        text_right(232, 44, text, COLOUR_YELLOW);
    }
    for (; (place = rift_wearer(line)) != PARTY; line++) {
        Character *who = member_of(place);
        int y = 66 + (int)line * 26;

        art_face(&screen, 40, y, who->number);
        text_at(64, y, rift_names[who->number], COLOUR_WHITE);
        if (rift.chosen == line) {
            art_hand(&screen, 40, y + 4);
        }
        item_name_at(64, y + 10, *worn_item(who, class));
        if (class != CLASS_ACCESSORY) {
            snprintf(text, sizeof text, "now %u", item_facts[*worn_item(who, class)].strength);
            text_right(232, y + 10, text, COLOUR_DIM);
        }
    }
    line_at(40, 156, line, "Keep it in the bag");
    foot(rift.chosen == line ? "Put it on later: Equip, on the map" : "The old piece goes into the bag");
}

static void draw_event(void)
{
    const RiftEvent *event = &rift_events[rift.event];
    char text[TEXT];

    window(8, 8, 30, 22);
    title_at(24, 20, event->title);
    for (unsigned n = 0; n < EVENT_LINES && event->lines[n] != NULL; n++) {
        text_at(24, 48 + (int)n * 12, event->lines[n], COLOUR_WHITE);
    }
    for (unsigned n = 0; n < EVENT_CHOICES; n++) {
        line_at(40, 104 + (int)n * 20, n, event->choices[n].label);
    }
    for (unsigned n = 0; n < EVENT_CHOICES; n++) {
        const Outcome *good = &event->choices[n].good, *bad = &event->choices[n].bad;
        const Outcome *paid = good->deed == DOES_MONEY ? good : bad->deed == DOES_MONEY ? bad : NULL;

        if (n == rift.chosen && paid != NULL) {
            snprintf(text, sizeof text, "%s %u G. You have %u G", paid->amount < 0 && paid == good ? "Costs" : "About",
                     (unsigned)rift_event_money(paid->amount), (unsigned)game.money);
            foot(text);
            return;
        }
    }
    foot("What will you do?");
}

static void draw_told(void)
{
    window(8, 48, 30, 12);
    title_at(24, 62, rift.event_says != NULL ? rift.event_says : "");
    for (unsigned n = 0; n < rift.told_lines; n++) {
        text_at(24, 88 + (int)n * 14, rift.told[n], COLOUR_YELLOW);
    }
    line_at(40, 124, 0, "");
    text_at(40, 124, "Go on", COLOUR_WHITE);
}

static void draw_side_party(void)
{
    window(152, 16, 12, 20);
    draw_party(168, 28);
    {
        char text[TEXT];

        snprintf(text, sizeof text, "%u G", (unsigned)game.money);
        text_right(236, 158, text, COLOUR_WHITE);
    }
}

static void draw_camp(void)
{
    static const char *const lines[CAMP_LINES] = { [CAMP_REST] = "Rest", [CAMP_TRAIN] = "Train", [CAMP_STUDY] = "Study",
                                                      [CAMP_PARTY] = "Equip" };
    static const char *const says[CAMP_LINES] = {
        [CAMP_REST] = "Heal 60% of HP and MP", [CAMP_TRAIN] = "Everybody gains a level",
        [CAMP_STUDY] = "Choose one new skill", [CAMP_PARTY] = "Equipment and items"
    };

    window(8, 16, 17, 20);
    title_at(24, 28, "Campfire");
    icon_at(112, 28, NODE_CAMP, false);
    for (unsigned line = 0; line < CAMP_LINES; line++) {
        line_at(40, 64 + (int)line * 20, line, lines[line]);
    }
    draw_side_party();
    foot(says[rift.chosen % CAMP_LINES]);
}

static void draw_shop(void)
{
    static const char *const lines[SHOP_LINES] = {
        [SHOP_GOODS] = "Goods", [SHOP_CARDS] = "Upgrade", [SHOP_HEAL] = "Healing", [SHOP_PARTY] = "Equip", [SHOP_LEAVE] = "Leave"
    };
    char text[TEXT];

    window(8, 16, 17, 20);
    title_at(24, 28, "Shop");
    icon_at(112, 28, NODE_SHOP, false);
    for (unsigned line = 0; line < SHOP_LINES; line++) {
        line_at(40, 56 + (int)line * 18, line, lines[line]);
    }
    draw_side_party();
    if (rift.chosen == SHOP_CARDS && !rift.cards_bought) {
        snprintf(text, sizeof text, "Choose an upgrade: %u G", (unsigned)rift_cards_price());
    } else if (rift.chosen == SHOP_HEAL) {
        snprintf(text, sizeof text, "Heal 50%% of HP and MP: %u G", (unsigned)rift_heal_price());
    } else {
        snprintf(text, sizeof text, "%s", rift.chosen == SHOP_GOODS ? "Buy, sell and equip"
                                          : rift.chosen == SHOP_LEAVE ? "Back to the way"
                                          : rift.chosen == SHOP_PARTY ? "Equipment and items" : "Sold");
    }
    foot(text);
}

static void draw_fight(void)
{
    const u8 *name = enemy_names[arena.enemies.kinds[0]];
    unsigned letters = name_length(name);
    const char *title = rift.node == NODE_BOSS ? "Boss battle" : rift.node == NODE_ELITE ? "Elite battle" : "Battle";

    window(72, 8, 14, rift.node == NODE_BATTLE ? 4 : 6);
    title_at(MIDDLE - (int)art_letters(title) * 7 / 2, 18, title);
    if (rift.node == NODE_BATTLE) {
        return;
    }
    art_codes(&screen, MIDDLE - (int)letters * LETTER_DOTS / 2, 36, name, letters, COLOUR_YELLOW);
}

static void draw_return(void)
{
    window(8, 64, 30, 8);
    title_at(24, 78, "Time turns back");
    text_at(24, 100, "You rise again, 60% healed.", COLOUR_WHITE);
}

static void draw_end(void)
{
    const RiftRun *run = &rift.run;
    const struct { const char *name; unsigned count; } rows[] = {
        { "Steps", run->nodes }, { "Battles", run->battles }, { "Elites", run->elites }, { "Bosses", run->bosses }
    };
    char text[TEXT];

    window(40, 32, 22, 18);
    title_at(64, 44, rift.won ? "You mended time!" : "The rift closes");
    for (unsigned n = 0; n < COUNT(rows); n++) {
        text_at(64, 72 + (int)n * 13, rows[n].name, COLOUR_WHITE);
        snprintf(text, sizeof text, "%u", rows[n].count);
        text_right(192, 72 + (int)n * 13, text, COLOUR_WHITE);
    }
    icon_at(64, 132, NODE_SHRINE, false);
    text_at(80, 134, "Crystals", COLOUR_YELLOW);
    snprintf(text, sizeof text, "+%u", (unsigned)rift.paid);
    text_right(192, 134, text, COLOUR_YELLOW);
    snprintf(text, sizeof text, "Now you have %u", (unsigned)rift_stays()->crystals);
    text_at(64, 152, text, COLOUR_WHITE);
}

void rift_draw(void)
{
    art_clear(&screen);
    switch ((RiftPage)rift.page) {
    case PAGE_LOBBY: draw_lobby(); break;
    case PAGE_UNLOCKS: draw_unlocks(); break;
    case PAGE_TEAM: draw_team(); break;
    case PAGE_MAP: draw_map(true); break;
    case PAGE_MORE: draw_more(); break;
    case PAGE_MEMBERS: draw_members(); break;
    case PAGE_FIGHT: draw_fight(); break;
    case PAGE_CARDS: draw_cards(); break;
    case PAGE_EVENT: draw_event(); break;
    case PAGE_TOLD: draw_told(); break;
    case PAGE_CAMP: draw_camp(); break;
    case PAGE_SHOP: draw_shop(); break;
    case PAGE_WEAR: draw_wear(); break;
    case PAGE_RETURN: draw_return(); break;
    case PAGE_END: draw_end(); break;
    default: break;
    }
    panel_put(&screen);
}
