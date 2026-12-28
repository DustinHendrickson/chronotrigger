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

static void foot(const char *says)
{
    window(8, 184, 30, 4);
    title_at(24, 194, rift.says != NULL ? rift.says : says);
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

enum { MAP_X = 26, MAP_ACROSS = 32, MAP_FOOT = 162, MAP_UP = 18 };
enum { WHITE = 0x7FFF, YELLOW = 0x2BBF, FAINT = 0x4210, CLEAR = 0x7F6A };

static int node_x(unsigned column) { return MAP_X + (int)column * MAP_ACROSS; }
static int node_y(unsigned row) { return MAP_FOOT - (int)row * MAP_UP; }

static void draw_way(unsigned row, unsigned from, unsigned to)
{
    enum { STEPS = 32 };
    int x1 = node_x(from) + ICON / 2, y1 = node_y(row) - 2, x2 = node_x(to) + ICON / 2, y2 = node_y(row + 1) + ICON + 1;
    bool walked = rift.run.path[row] == from && rift.run.path[row + 1] == to && row + 1 < rift.run.rows_done;
    bool open = row + 1 == rift.run.rows_done && rift.run.path[row] == from;

    for (int n = 0; n <= STEPS; n++) {
        if (walked || open || n % 4 < 2) {
            int x = x1 + (x2 - x1) * n / STEPS, y = y1 + (y2 - y1) * n / STEPS;

            art_dot(&screen, x, y, walked ? YELLOW : open ? WHITE : FAINT);
            art_dot(&screen, x + 1, y, walked ? YELLOW : open ? WHITE : FAINT);
        }
    }
}

static const char *node_says(NodeKind kind)
{
    static const char *const says[NODE_KINDS] = {
        [NODE_BATTLE] = "Battle: money and experience", [NODE_ELITE] = "Elite: hard, a great upgrade",
        [NODE_BOSS] = "The boss of this age", [NODE_SHOP] = "Shop: goods and upgrades",
        [NODE_EVENT] = "Who knows what happens here", [NODE_SHRINE] = "Shrine: choose an upgrade",
        [NODE_CAMP] = "Campfire: rest or train", [NODE_CHEST] = "Treasure: choose one"
    };

    return says[kind];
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

static void draw_map(bool hand)
{
    char text[TEXT];

    window(8, 0, 21, 23);
    for (unsigned row = 0; row + 1 < RIFT_ROWS; row++) {
        for (unsigned from = 0; from < RIFT_COLUMNS; from++) {
            for (unsigned to = 0; to < RIFT_COLUMNS; to++) {
                if (rift.map.kinds[row][from] != NODE_NONE && rift_can_reach(&rift.map, row, from, to)) {
                    draw_way(row, from, to);
                }
            }
        }
    }
    for (unsigned row = 0; row < RIFT_ROWS; row++) {
        for (unsigned column = 0; column < RIFT_COLUMNS; column++) {
            bool was = row < rift.run.rows_done, next = row == rift.run.rows_done && hand && rift_line_there(column);
            NodeKind kind = (NodeKind)rift.map.kinds[row][column];

            if (kind == NODE_NONE) {
                continue;
            }
            icon_at(node_x(column), node_y(row), kind, was);
            if (was && rift.run.path[row] == column) {
                frame_at(node_x(column), node_y(row), YELLOW);
            } else if (next) {
                frame_at(node_x(column), node_y(row), column == rift.chosen ? WHITE : FAINT);
                if (column == rift.chosen) {
                    art_hand(&screen, node_x(column) - 4, node_y(row) + 2);
                }
            }
        }
    }
    window(176, 0, 10, 23);
    title_at(186, 8, ages[rift.run.act % RIFT_ACTS]);
    draw_party(186, 25);
    snprintf(text, sizeof text, "%uG", (unsigned)game.money);
    text_right(248, 134, text, COLOUR_WHITE);
    icon_at(186, 144, NODE_SHRINE, false);
    snprintf(text, sizeof text, "%u", (unsigned)rift_crystals_earned());
    text_right(248, 146, text, COLOUR_WHITE);
    if (hand) {
        text_at(184, 160, "Menu key", COLOUR_DIM);
        text_at(184, 169, "for more", COLOUR_DIM);
        foot(rift.chosen < RIFT_COLUMNS ? node_says((NodeKind)rift.map.kinds[rift.run.rows_done][rift.chosen]) : "");
    }
}

static void draw_more(void)
{
    static const char *const lines[MORE_LINES] = {
        [MORE_BACK] = "Back to the map", [MORE_MENU] = "Items, equipment", [MORE_TEAM] = "Skills, powers",
        [MORE_SAVE] = "Save and quit", [MORE_GIVE_UP] = "End this run"
    };
    static const char *const says[MORE_LINES] = {
        [MORE_BACK] = "Choose the way", [MORE_MENU] = "The game's own menu", [MORE_TEAM] = "What you have found so far",
        [MORE_SAVE] = "Go on from here later", [MORE_GIVE_UP] = "You keep the crystals of it"
    };

    draw_map(false);
    window(32, 40, 21, 13);
    for (unsigned line = 0; line < MORE_LINES; line++) {
        line_at(56, 54 + (int)line * 17, line, lines[line]);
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
    enum { IN_VIEW = 9, X = 40, FIRST_Y = 44, DOWN = 15 };
    char text[TEXT];

    window(8, 8, 30, 22);
    title_at(24, 18, "Time Crystals");
    snprintf(text, sizeof text, "%u", (unsigned)rift_stays()->crystals);
    text_right(232, 22, text, COLOUR_YELLOW);
    icon_at(232 - ((int)art_letters(text) + 2) * LETTER_DOTS, 20, NODE_SHRINE, false);
    if (rift.chosen < rift.top) {
        rift.top = rift.chosen;
    } else if (rift.chosen >= rift.top + IN_VIEW) {
        rift.top = (u8)(rift.chosen - IN_VIEW + 1);
    }
    for (unsigned n = 0; n < IN_VIEW; n++) {
        unsigned line = rift.top + n, have, most;
        int y = FIRST_Y + (int)n * DOWN;
        u32 price = rift_unlock_price(line);

        rift_unlock_steps(line, &have, &most);
        line_at(X, y, line, rift_unlock_name(line));
        if (most > 1) {
            snprintf(text, sizeof text, "%u/%u", have, most);
            text_at(160, y, text, COLOUR_WHITE);
        }
        snprintf(text, sizeof text, "%u", (unsigned)price);
        text_right(232, y, price == 0 ? "Have" : text,
                   price == 0 ? COLOUR_DIM : price <= rift_stays()->crystals ? COLOUR_YELLOW : COLOUR_WHITE);
    }
    foot(rift_unlock_does(rift.chosen));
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
    text_at(24, 36, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "Power %2u Magic %2u Speed %2u", who->with_gear.power, who->with_gear.magic, who->with_gear.speed);
    text_at(24, 50, text, COLOUR_WHITE);
    snprintf(text, sizeof text, "Hit   %2u Evade %2u Stam. %2u", who->with_gear.accuracy, who->with_gear.evasion,
             who->with_gear.stamina);
    text_at(24, 61, text, COLOUR_WHITE);
    for (unsigned n = 0; n < OWN_SKILLS; n++) {
        u8 skill = rift.run.skills[who->number][n];
        int y = 80 + (int)n * 12;

        if (skill == 0) {
            text_at(40, y, "-", COLOUR_DIM);
            continue;
        }
        line_at(40, y, n, skill_texts[skill].name);
        text_at(144, y, rift_names[(skill - 1) / OWN_SKILLS], COLOUR_DIM);
        snprintf(text, sizeof text, "%u", technique_records[skill].costs[0]);
        text_right(232, y, text, COLOUR_WHITE);
    }
    foot(skill_texts[rift.run.skills[who->number][rift.chosen % OWN_SKILLS]].does);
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
    unsigned letters = NAME_ROW;

    while (letters > 0 && name[letters - 1] == NAME_END) {
        letters--;
    }
    art_codes(&screen, x, y, name, letters, COLOUR_WHITE);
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
    static const char *const lines[CAMP_LINES] = { [CAMP_REST] = "Rest", [CAMP_TRAIN] = "Train", [CAMP_STUDY] = "Study" };
    static const char *const says[CAMP_LINES] = {
        [CAMP_REST] = "Heal 60% of HP and MP", [CAMP_TRAIN] = "Everybody gains a level",
        [CAMP_STUDY] = "Choose one new skill"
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
        [SHOP_GOODS] = "Goods", [SHOP_CARDS] = "Upgrade", [SHOP_HEAL] = "Healing", [SHOP_LEAVE] = "Leave"
    };
    char text[TEXT];

    window(8, 16, 17, 20);
    title_at(24, 28, "Shop");
    icon_at(112, 28, NODE_SHOP, false);
    for (unsigned line = 0; line < SHOP_LINES; line++) {
        line_at(40, 60 + (int)line * 20, line, lines[line]);
    }
    draw_side_party();
    if (rift.chosen == SHOP_CARDS && !rift.cards_bought) {
        snprintf(text, sizeof text, "Choose an upgrade: %u G", (unsigned)rift_cards_price());
    } else if (rift.chosen == SHOP_HEAL) {
        snprintf(text, sizeof text, "Heal 50%% of HP and MP: %u G", (unsigned)rift_heal_price());
    } else {
        snprintf(text, sizeof text, "%s", rift.chosen == SHOP_GOODS ? "Buy, sell and equip"
                                          : rift.chosen == SHOP_LEAVE ? "Back to the way" : "Sold");
    }
    foot(text);
}

static void draw_fight(void)
{
    const u8 *name = enemy_names[arena.enemies.kinds[0]];
    const char *title = rift.node == NODE_BOSS ? "Boss battle" : rift.node == NODE_ELITE ? "Elite battle" : "Battle";
    unsigned letters = NAME_ROW;

    window(72, 8, 14, rift.node == NODE_BATTLE ? 4 : 6);
    title_at(MIDDLE - (int)art_letters(title) * 7 / 2, 18, title);
    if (rift.node == NODE_BATTLE) {
        return;
    }
    while (letters > 0 && name[letters - 1] == NAME_END) {
        letters--;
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
    case PAGE_RETURN: draw_return(); break;
    case PAGE_END: draw_end(); break;
    default: break;
    }
    panel_put(&screen);
}
