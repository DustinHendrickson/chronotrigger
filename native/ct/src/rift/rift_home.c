/* rift_home.c: the pages before a run: the lobby at the time gate, what crystals buy, and who goes. */
#include <stdio.h>

#include "rift/rift_file.h"
#include "rift/rift_pages.h"
#include "rift/rift_paint.h"

enum { TEXT = 64, MIDDLE = SCREEN_WIDTH / 2, SECOND_RULE_Y = 190, INFO_Y = 196 };

/* The line at the foot: an answer to what was just done, or else what the choice is. */
static void draw_info(const char *says, u16 colour)
{
    paint_text(TEXT_X, INFO_Y, rift.says != NULL ? rift.says : says, rift.says != NULL ? gold : colour);
}

static void draw_crystals(int right, int y)
{
    char text[TEXT];

    snprintf(text, sizeof text, "%u", (unsigned)rift_stays()->crystals);
    paint_right(right, y, text, gold);
    paint_icon(right - paint_width(text) - ICON - 4, y + 1, NODE_SHRINE, false);
}

/* ---- the lobby ---- */

static const Scene gate_scene = {
    RGB(2, 2, 9), RGB(12, 6, 20), RGB(5, 4, 12), RGB(8, 7, 15), true, MOTES_LIGHTS, RGB(10, 18, 31),
    { { false, GATE_ABOVE, 128, 0, FACES_DOWN, STANDS, HOVERS, 26 } }
};

void rift_draw_lobby(void)
{
    static const struct { const char *label, *says; } lines[RIFT_LOBBY_LINES] = {
        [RIFT_GO_ON] = { "Continue", "Go on with your saved run" },
        [RIFT_NEW] = { "New run", "Find a way through four ages" },
        [RIFT_CRYSTALS] = { "Spend crystals", "Friends and gifts for every run" },
        [RIFT_LEAVE] = { "Leave", "Back to the title screen" }
    };
    enum { ROWS = 14, FIRST_Y = 122, DOWN = 16, CHOICES_END = 136, SIDE = 156, NO_ROOM = 1000 };
    const RiftStays *stays = rift_stays();
    const struct { const char *name; unsigned count; } counts[] = { { "Runs", stays->runs }, { "Won", stays->wins } };
    unsigned stands = 0;
    char text[TEXT];

    paint_scene(&gate_scene, ROWS, 5, false);
    for (unsigned number = 0; number < CHARACTERS; number++) {          /* all who can come, on both sides of the gate */
        if (rift_owned((u8)number)) {
            int away = 43 + (int)(stands / 2) * 20, x = MIDDLE + (stands % 2 ? away : -away);

            paint_shadow(x, stage_floor, 8);
            paint_figure(&character_looks[number], x, stage_floor, STANDS, stands % 2 ? FACES_LEFT : FACES_RIGHT, 0, 0);
            stands++;
        }
    }
    paint_logo(MIDDLE, STAGE_TOP + 6, "Time Rift", white, RGB(10, 20, 31));
    paint_window(112, 14);
    for (unsigned n = 0; n < RIFT_LOBBY_LINES; n++) {
        paint_choice(TEXT_X, CHOICES_END, FIRST_Y + (int)n * DOWN, n == rift.chosen, rift_line_there(n), lines[n].label);
    }
    if (stays->crystals < NO_ROOM) {
        paint_text(SIDE, FIRST_Y, "Crystals", soft);         /* else their sign says it */
    }
    draw_crystals(TEXT_RIGHT, FIRST_Y);
    paint_text(SIDE, FIRST_Y + DOWN, "Best", soft);
    snprintf(text, sizeof text, "%u/%u", stays->best, RIFT_ACTS * RIFT_ROWS);
    paint_right(TEXT_RIGHT, FIRST_Y + DOWN, text, white);
    for (unsigned n = 0; n < COUNT(counts); n++) {
        paint_text(SIDE, FIRST_Y + (int)(n + 2) * DOWN, counts[n].name, soft);
        snprintf(text, sizeof text, "%u", counts[n].count);
        paint_right(TEXT_RIGHT, FIRST_Y + (int)(n + 2) * DOWN, text, white);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
    draw_info(lines[rift.chosen % RIFT_LOBBY_LINES].says, soft);
}

/* ---- what crystals buy ---- */

/* What stands for each gift: one of the game's own things, and its light. */
static const struct { u8 person, up; u16 light; } gift_looks[GIFTS + 1] = {
    { 172, 8, RGB(12, 31, 14) }, { 172, 8, RGB(31, 14, 10) }, { 172, 8, RGB(24, 14, 31) }, { 172, 8, RGB(12, 20, 31) },
    { 172, 8, RGB(31, 28, 10) }, { 183, 0, RGB(31, 25, 8) }, { 183, 0, RGB(14, 28, 18) }, { 172, 8, RGB(31, 20, 28) },
    { 206, 8, RGB(18, 26, 31) }, { 149, 8, RGB(31, 20, 31) }, { 172, 8, RGB(31, 27, 10) }, { 115, 4, RGB(31, 14, 4) },
    { GATE_ABOVE, 0, RGB(10, 18, 31) }          /* a place in the party */
};

static void draw_unlock_stage(unsigned line)
{
    enum { ROWS = 8, X = 150 };
    Scene scene = {
        RGB(2, 2, 9), RGB(13, 7, 20), RGB(5, 4, 12), RGB(8, 7, 15), true, MOTES_LIGHTS, RGB(16, 12, 28),
        { { false, 0, X, 0, FACES_DOWN, STANDS, HOVERS, 12 } }
    };

    if (line < UNLOCK_SLOT) {
        u8 number = (u8)(line + 1);
        bool have = rift_owned(number);

        scene.actors[0] = (Actor){ 0 };
        scene.glow = 0;
        paint_scene(&scene, ROWS, 9, false);
        paint_glow(X, stage_floor - 16, have ? RGB(31, 26, 12) : RGB(12, 12, 24));
        paint_shadow(X, stage_floor, 10);
        paint_figure(&character_looks[number], X, stage_floor, have ? CHEERS : STANDS, FACES_DOWN, RGB(3, 2, 9), have ? 0 : 12);
    } else {
        unsigned look = line == UNLOCK_SLOT ? GIFTS : line - (unsigned)UNLOCK_GIFTS;

        scene.actors[0].number = gift_looks[look].person;
        scene.actors[0].up = gift_looks[look].up;
        scene.glow = gift_looks[look].light;
        paint_scene(&scene, ROWS, 9, false);
    }
    paint_title("Time Crystals");
    draw_crystals(STAGE_RIGHT - 6, STAGE_TOP + 4);
}

/* A small square for each step, full when it is bought. */
static void draw_steps(int right, int y, unsigned have, unsigned most)
{
    enum { SIZE = 5, APART = 7 };

    for (unsigned n = 0; n < most; n++) {
        for (int dot = 0; dot < SIZE * SIZE; dot++) {
            int across = dot % SIZE, down = dot / SIZE;
            bool rim = across == 0 || down == 0 || across == SIZE - 1 || down == SIZE - 1;

            art_dot(paint_to, right - (int)(most - n) * APART + across, y + down,
                    n < have ? (rim ? RGB(22, 16, 4) : gold) : rim ? RGB(15, 16, 19) : RGB(4, 5, 9));
        }
    }
}

void rift_draw_unlocks(void)
{
    enum { IN_VIEW = UNLOCKS_SEEN, FIRST_Y = 74, DOWN = 16, TAGS_END = 218, STEPS_END = 182, RULE_Y = 156, ABOUT_Y = 161 };
    unsigned chosen = rift_unlock_line(rift.chosen);
    u32 price = rift_unlock_price(chosen);
    char text[TEXT];

    draw_unlock_stage(chosen);
    paint_window(64, 20);
    if (rift.chosen < rift.top) {
        rift.top = rift.chosen;
    } else if (rift.chosen >= rift.top + IN_VIEW) {
        rift.top = (u8)(rift.chosen - IN_VIEW + 1);
    }
    for (unsigned n = 0; n < IN_VIEW; n++) {
        unsigned row = rift.top + n, line = rift_unlock_line(row), have, most;
        int y = FIRST_Y + (int)n * DOWN;
        u32 costs = rift_unlock_price(line);
        bool open = costs == 0 || rift_unlock_open(line);

        rift_unlock_steps(line, &have, &most);
        paint_choice(TEXT_X, TEXT_RIGHT, y, row == rift.chosen, open, rift_unlock_name(line));
        if (most > 1) {
            draw_steps(STEPS_END, y + 4, have, most);
        }
        snprintf(text, sizeof text, "%u", (unsigned)costs);
        paint_right(TAGS_END, y, costs == 0 ? "Yours" : open ? text : "Locked",
                    costs == 0 ? good_green : open && costs <= rift_stays()->crystals ? gold : soft);
    }
    if (rift.top > 0) {
        paint_arrow(TEXT_RIGHT - 8, FIRST_Y + 3, ARROW_UP, white);
    }
    if (rift.top + IN_VIEW < UNLOCKS) {
        paint_arrow(TEXT_RIGHT - 8, FIRST_Y + (IN_VIEW - 1) * DOWN + 5, ARROW_DOWN, white);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    paint_lines(TEXT_X, ABOUT_Y, TEXT_RIGHT, rift_unlock_does(chosen), white, ALL_LETTERS);
    if (price == 0) {
        draw_info("You have all of this", good_green);
    } else if (!rift_unlock_open(chosen)) {
        draw_info("Buy a party place first", bad_red);
    } else if (price > rift_stays()->crystals) {
        snprintf(text, sizeof text, "%u more crystals needed", (unsigned)(price - rift_stays()->crystals));
        draw_info(text, soft);
    } else {
        snprintf(text, sizeof text, "Buy it for %u crystal%s", (unsigned)price, price == 1 ? "" : "s");
        draw_info(text, gold);
    }
}

/* ---- who goes ---- */

static const Scene team_scene = {
    RGB(2, 2, 9), RGB(12, 6, 20), RGB(5, 4, 12), RGB(9, 8, 16), true, MOTES_LIGHTS, 0, { { 0 } }
};

void rift_draw_team(void)
{
    enum { ROWS = 14 };
    static const char *const roles[CHARACTERS] = {
        "Quick sword, lightning on everyone", "Bow, healing, ice and haste", "Fire, bombs and strong magic",
        "Takes the most hits, heals everyone", "Sword, water magic and healing", "Hits the hardest, has no magic",
        "Fire, ice and lightning on all"
    };
    bool go = rift.chosen == TEAM_GO, owned = !go && rift_owned(rift.chosen), in = !go && rift_picked(rift.chosen);
    bool full = rift.picked >= rift_party_places();
    u8 picked = 0, there = 0;
    char text[TEXT];

    paint_scene(&team_scene, ROWS, 5, false);
    for (u8 number = 0; number < CHARACTERS; number++) {
        picked |= (u8)(rift_picked(number) << number);
        there |= (u8)(rift_owned(number) << number);
    }
    paint_lineup(picked, there, rift.chosen);
    paint_title("Who goes into the rift?");
    paint_window(112, 14);
    snprintf(text, sizeof text, "%u of %u", rift.picked, rift_party_places());
    paint_text(TEXT_X, 122, go ? "Your team" : rift_names[rift.chosen], gold);
    if (go) {
        paint_right(TEXT_RIGHT, 122, text, white);
        text[0] = 0;
        for (unsigned n = 0; n < rift.picked; n++) {
            size_t length = 0;

            while (text[length] != 0) {
                length++;
            }
            snprintf(text + length, sizeof text - length, "%s%s", n != 0 ? ", " : "", rift_names[rift.team[n]]);
        }
        paint_text(TEXT_X, 138, text[0] != 0 ? text : "Nobody yet", white);
    } else {
        paint_right(TEXT_RIGHT, 122, in ? "Coming along" : !owned ? "Locked" : full ? "No room" : "Ready",
                    in ? good_green : !owned ? bad_red : full ? soft : white);
        paint_text(TEXT_X, 138, roles[rift.chosen], owned ? white : soft);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, 159);
    paint_choice(TEXT_X, TEXT_RIGHT, 168, go, rift.picked != 0, "Begin the run");
    snprintf(text, sizeof text, "%u of %u places taken", rift.picked, rift_party_places());
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
    draw_info(go ? "Step into the rift" : in ? "Choose again to leave them here"
              : owned ? (full ? rift_no_room() : text) : rift_still_locked(), soft);
}
