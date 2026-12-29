/* rift_screen.c: the map with its ways and what belongs to it, and which page is drawn (rift/rift_pages.h). */
#include <stdio.h>
#include <string.h>

#include "menu/menu.h"
#include "rift/rift_file.h"
#include "rift/rift_help.h"
#include "rift/rift_parts.h"
#include "rift/rift_pages.h"
#include "rift/rift_paint.h"

enum { TEXT = 48, MIDDLE = SCREEN_WIDTH / 2 };
static ArtScreen screen;

static void window(int x, int y, unsigned columns, unsigned rows)
{
    const ArtBox box = { (s16)x, (s16)y, (u8)columns, (u8)rows };

    art_window(&screen, &box, game.settings.window_design);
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

void rift_node_at(unsigned row, unsigned column, int *x, int *y)
{
    *x = node_x(row, column);
    *y = node_y(row, column);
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

static const char *const ages[RIFT_ACTS] = { "Age 1", "Age 2", "Age 3", "Age 4" };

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
            paint_icon(x, y, kind, !gone && !next && !(open[row] & (1u << column)));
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

/* Which step this is, and that there is more to see on either side. */
static void draw_where(void)
{
    enum { LEFT = 16, RIGHT_END = 240, Y = MAP_LOW, ARROW = 13 };
    static const char ahead[] = "Look ahead", back[] = "Look back";
    char text[TEXT];

    snprintf(text, sizeof text, "%s  Step %u/%u", ages[rift.run.act % RIFT_ACTS], rift.run.rows_done + 1u, (unsigned)RIFT_ROWS);
    paint_text(LEFT, Y, text, soft);
    snprintf(text, sizeof text, "%u", (unsigned)rift_crystals_earned());
    paint_icon(MIDDLE - 10, Y + 1, NODE_SHRINE, false);
    paint_text(MIDDLE - 10 + ICON + 3, Y, text, violet);
    if (rift_first_seen() < RIFT_ROWS - MAP_SEEN) {
        paint_right(RIGHT_END - ARROW, Y, ahead, white);
        paint_arrow(RIGHT_END - ARROW + 4, Y + 3, ARROW_RIGHT, white);
        if (rift.ahead > 0) {
            paint_arrow(RIGHT_END - ARROW - paint_width(ahead) - 9, Y + 3, ARROW_LEFT, white);
        }
    } else if (rift.ahead > 0) {
        paint_right(RIGHT_END - ARROW, Y, back, white);
        paint_arrow(RIGHT_END - ARROW - paint_width(back) - 9, Y + 3, ARROW_LEFT, white);
    }
}

enum { PANEL_X = 18, PANEL_END = 238, NAME_Y = 151, ABOUT_Y = 166 };

/* What the node under the hand is, and what can come after it. */
static void draw_node_told(void)
{
    NodeKind kind = (NodeKind)rift.map.kinds[rift.run.rows_done][rift.chosen];
    unsigned kinds = 0;
    int x = PANEL_END;
    char names[2 * TEXT];

    if (kind == NODE_NONE) {
        return;
    }
    paint_text(PANEL_X, NAME_Y, node_name(kind), kind == NODE_BOSS || kind == NODE_ELITE ? bad_red : gold);
    if (kind == NODE_BATTLE || kind == NODE_ELITE || kind == NODE_BOSS) {
        ArenaWave wave;

        rift_peek(rift.chosen, &wave);
        rift_enemies(names, sizeof names, &wave);
        paint_text(PANEL_X, ABOUT_Y, names, white);
    } else {
        paint_text(PANEL_X, ABOUT_Y, node_does(kind), white);
    }
    if (rift.run.rows_done == BOSS_ROW) {
        return;
    }
    for (unsigned to = RIFT_COLUMNS; to-- > 0;) {
        u8 next = rift.map.kinds[rift.run.rows_done + 1][to];

        if (rift_can_reach(&rift.map, rift.run.rows_done, rift.chosen, to) && !(kinds & (1u << next))) {
            kinds |= 1u << next;
            x -= ICON;
            paint_icon(x, NAME_Y + 1, (NodeKind)next, false);
            x -= 4;
        }
    }
    paint_right(x - 3, NAME_Y, "Leads to", soft);
}

static void draw_button(int x, unsigned line, const char *label, u16 colour)
{
    enum { WIDE = 64, Y = 201 };

    if (rift.chosen == line) {
        paint_band(x, x + WIDE - 8, Y - 1, 15);
        art_hand(&screen, x + 16, Y);
    }
    paint_text(x + 18, Y, label, rift.chosen == line ? white : colour);
}

/* Everybody's face and how they are, the money and the crystals. */
static void draw_state(void)
{
    enum { Y = 183, APART = 50 };
    char text[TEXT];

    for (unsigned place = 0; place < rift_members(); place++) {
        const Character *who = member_of(place);
        int x = PANEL_X + (int)place * APART;

        snprintf(text, sizeof text, "%u", who->hp);
        art_face(&screen, x, Y, who->number);
        paint_text(x + 19, Y - 2, text, paint_life_colour(who) == bad_red ? bad_red : white);
        paint_bar(x + 19, Y + 12, 26, who->hp, who->hp_most_with_gear, paint_life_colour(who));
    }
    snprintf(text, sizeof text, "%u G", (unsigned)game.money);
    paint_right(PANEL_END, Y, text, white);
}

static void draw_map(bool hand)
{
    u8 open[RIFT_ROWS];
    bool better = rift_better_there();

    find_open(open);
    window(4, 0, 31, 18);
    draw_ground();
    draw_ways(open);
    draw_nodes(open, hand);
    draw_where();
    window(4, 144, 31, 10);
    if (hand && rift.chosen < RIFT_COLUMNS) {
        draw_node_told();
    } else if (hand) {
        paint_text(PANEL_X, NAME_Y, rift.chosen == MAP_PARTY ? "Equipment" : rift.chosen == MAP_SKILLS ? "Skills and status" : "More",
                   gold);
        paint_text(PANEL_X, ABOUT_Y, rift.chosen == MAP_PARTY ? (better ? "There is better gear in your bag" : "Gear, items and settings")
                   : rift.chosen == MAP_SKILLS ? "Stats, gear, skills and powers" : "Save and quit, or end the run", white);
    }
    draw_state();
    draw_button(PANEL_X, MAP_PARTY, better ? "Equip!" : "Equip", better ? gold : white);
    draw_button(PANEL_X + 80, MAP_SKILLS, "Skills", white);
    draw_button(PANEL_X + 160, MAP_MORE, "More", white);
}

static void draw_more(void)
{
    enum { LEFT = 32, TOP = 28, X = LEFT + 16, END = LEFT + 176 };
    static const struct { const char *label, *says; } lines[MORE_LINES] = {
        [MORE_BACK] = { "Back to the map", "Choose your way" },
        [MORE_HELP] = { "How to play", "The Time Rift explained" },
        [MORE_SAVE] = { "Save and quit", "Continue from here later" },
        [MORE_GIVE_UP] = { "End this run", "You keep the crystals it earned" }
    };

    draw_map(false);
    for (int y = 0; y < SCREEN_LINES; y++) {            /* the map steps back */
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            paint_over(x, y, 0, 8);
        }
    }
    window(LEFT, TOP, 24, 17);
    paint_text(X, TOP + 10, "Take a break", gold);
    paint_rule(X, END, TOP + 28);
    for (unsigned line = 0; line < MORE_LINES; line++) {
        paint_choice(X, END, TOP + 36 + (int)line * 16, line == rift.chosen, true, lines[line].label);
    }
    paint_rule(X, END, TOP + 104);
    paint_text(X, TOP + 110, rift.says != NULL ? rift.says : lines[rift.chosen % MORE_LINES].says, rift.says != NULL ? gold : soft);
}

void rift_draw(void)
{
    if (rift.page == PAGE_HELP) {
        art_clear(&screen);
        help_draw(&screen);
        panel_put(&screen);
        return;
    }
    art_clear(&screen);
    paint_time(&screen, rift.page | (u32)rift.event << 8 | (rift.run.act * 100u + rift.run.rows_done) << 16, rift.turns);
    switch ((RiftPage)rift.page) {
    case PAGE_LOBBY: rift_draw_lobby(); break;
    case PAGE_UNLOCKS: rift_draw_unlocks(); break;
    case PAGE_TEAM: rift_draw_team(); break;
    case PAGE_MAP: draw_map(true); break;
    case PAGE_MORE: draw_more(); break;
    case PAGE_MEMBERS: rift_draw_members(); break;
    case PAGE_FIGHT: rift_draw_fight(); break;
    case PAGE_CARDS: rift_draw_cards(); break;
    case PAGE_EVENT: rift_draw_event(); break;
    case PAGE_TOLD: rift_draw_told(); break;
    case PAGE_CAMP: rift_draw_camp(); break;
    case PAGE_SHOP: rift_draw_shop(); break;
    case PAGE_WEAR: rift_draw_wear(); break;
    case PAGE_RETURN: rift_draw_return(); break;
    case PAGE_END: rift_draw_end(); break;
    default: break;
    }
    panel_put(&screen);
}
