/* rift_scene.c: what happens on the way, shown: a stage with a painted ground and the game's own figures, where the party
 * comes in from the left, and below it the text, the choices and what they bring. And how a run is saved, and ends. */
#include <stdio.h>
#include <string.h>

#include "data/text_tables.h"
#include "menu/menu.h"
#include "rift/rift_file.h"
#include "rift/rift_paint.h"
#include "rift/rift_pages.h"

/* ---- the scenes ---- */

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

/* ---- what a deed looks like ---- */

static u16 deed_colour(unsigned deed, bool good)
{
    return !good ? bad_red : deed == DOES_HEAL ? good_green : deed == DOES_CRYSTALS ? RGB(27, 17, 31)
         : deed == DOES_LIFE || deed == DOES_FIGURE ? RGB(12, 26, 31) : gold;
}

static void draw_stage(const char *title, bool comes, bool attacks)
{
    paint_scene(scene_now(), 11, rift.event, attacks);
    paint_party(comes, STANDS);
    paint_title(title);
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
    paint_text(TEXT_X, y, line, one == DOES_NONE ? soft : deed_colour(one, is_good(one, one_size)));
    if (chance || two != DOES_NONE) {
        deed_words(words, sizeof words, two, two_size);
        with_odds(line, sizeof line, chance ? 100u - choice->odds : 0, words);
        paint_text(TEXT_RIGHT - paint_width(line), y, line, two == DOES_NONE ? soft : deed_colour(two, is_good(two, two_size)));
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
    paint_text(TEXT_RIGHT - paint_width(tag), y, tag, colour);
}


void rift_draw_camp(void)
{
    enum { SAYS_Y = 98, RULE_Y = 116, CHOICES_Y = 122, DOWN = 16, SECOND_RULE_Y = 190, BRINGS_Y = 196, HAND_X = 44 };
    static const struct { const char *label, *brings; bool good; } lines[CAMP_LINES] = {
        [CAMP_REST] = { "Rest by the fire", "Everyone recovers 60% HP and MP", true },
        [CAMP_TRAIN] = { "Train together", "Everyone gains a level", true },
        [CAMP_STUDY] = { "Study a technique", "Learn one new skill of your choice", true },
        [CAMP_PARTY] = { "Equipment and items", "You can still rest or train afterwards", false }
    };

    draw_stage("Campfire", true, false);
    paint_money();
    paint_window(WINDOW_Y, 16);
    paint_lines(TEXT_X, SAYS_Y, TEXT_RIGHT, "All is quiet here. What will you do?", white, paint_clock * 2);
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    for (unsigned n = 0; n < CAMP_LINES; n++) {
        int y = CHOICES_Y + (int)n * DOWN;

        if (n == rift.chosen) {
            paint_band(TEXT_X, TEXT_RIGHT, y - 2, DOWN);
            art_hand(paint_to, HAND_X, y);
        }
        paint_text(HAND_X + 2, y, lines[n].label, rift_line_there(n) ? white : faint);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
    paint_text(TEXT_X, BRINGS_Y, lines[rift.chosen % CAMP_LINES].brings,
             !lines[rift.chosen % CAMP_LINES].good ? soft : rift.chosen == CAMP_REST ? good_green : gold);
}

void rift_draw_event(void)
{
    enum { SAYS_Y = 98, RULE_Y = 131, CHOICES_Y = 138, DOWN = 16, SECOND_RULE_Y = 190, BRINGS_Y = 196, HAND_X = 44 };
    const RiftEvent *event = &rift_events[rift.event];

    draw_stage(event->title, true, false);
    paint_money();
    paint_window(WINDOW_Y, 16);
    paint_lines(TEXT_X, SAYS_Y, TEXT_RIGHT, event->says, white, paint_clock * 2);
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    for (unsigned n = 0; n < EVENT_CHOICES; n++) {
        int y = CHOICES_Y + (int)n * DOWN;
        bool there = rift_line_there(n);

        if (n == rift.chosen) {
            paint_band(TEXT_X, TEXT_RIGHT, y - 2, DOWN);
            art_hand(paint_to, HAND_X, y);
        }
        paint_text(HAND_X + 2, y, event->choices[n].label, there ? white : faint);
        draw_tag(y, &event->choices[n], there);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
    draw_brings(BRINGS_Y, &event->choices[rift.chosen % EVENT_CHOICES]);
}

void rift_draw_told(void)
{
    enum { SAYS_Y = 98, RULE_Y = 131, FIRST_Y = 140, DOWN = 17, GO_Y = 192, HAND_X = 44, FIRST_AT = 24, NEXT_AT = 16 };
    bool fight = rift.follows == NODE_ELITE, hurts = false;
    unsigned line = 0;

    draw_stage(rift.node == NODE_CAMP ? "Campfire" : rift_events[rift.event].title, false, fight);
    for (unsigned n = 0; n < rift.told_lines; n++) {
        if (rift.told_good[n]) {
            paint_rising(deed_colour(rift.told_deed[n], true), n * NEXT_AT);
        }
        hurts |= rift.told_deed[n] == DOES_HURT;
    }
    if (hurts || fight) {
        paint_blow(hurts ? RGB(31, 4, 2) : white, true);
    }
    paint_window(WINDOW_Y, 16);
    paint_lines(TEXT_X, SAYS_Y, TEXT_RIGHT, rift.event_says != NULL ? rift.event_says : "", white, paint_clock * 2);
    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    for (; line < rift.told_lines; line++) {
        if (paint_clock >= FIRST_AT + line * NEXT_AT) {
            paint_text(TEXT_X, FIRST_Y + (int)line * DOWN, rift.told[line],
                     deed_colour(rift.told_deed[line], rift.told_good[line]));
        }
    }
    if ((fight || rift.follows == NODE_SHRINE) && paint_clock >= FIRST_AT + line * NEXT_AT) {
        paint_text(TEXT_X, FIRST_Y + (int)line * DOWN, fight ? "An elite battle begins!" : "Choose what you take with you",
                 fight ? bad_red : gold);
    } else if (rift.told_lines == 0 && paint_clock >= FIRST_AT) {
        paint_text(TEXT_X, FIRST_Y, "Nothing else happens", soft);
    }
    paint_band(TEXT_X, TEXT_RIGHT, GO_Y - 2, DOWN - 1);
    art_hand(paint_to, HAND_X, GO_Y);
    paint_text(HAND_X + 2, GO_Y, fight ? "Fight!" : "Continue", white);
}

/* ---- a battle begins ---- */

/* A ribbon over the picture, that opens from the middle. */
void rift_draw_fight(void)
{
    enum { TOP = 8, HIGH = 46, LETTERS = TEXT_X * 4 };
    bool boss = rift.node == NODE_BOSS, elite = rift.node == NODE_ELITE;
    u16 ink = boss ? RGB(12, 1, 2) : elite ? RGB(9, 1, 11) : RGB(2, 3, 10), line = boss ? bad_red : elite ? violet : gold;
    int half = paint_clock * 10u < SCREEN_WIDTH / 2 ? (int)paint_clock * 10 : SCREEN_WIDTH / 2;
    char names[LETTERS];

    for (int y = 0; y < HIGH; y++) {
        u16 colour = y == 0 || y == HIGH - 1 ? line : y == 1 || y == HIGH - 2 ? RGB(1, 1, 3)
                   : paint_mixed(ink, RGB(1, 1, 3), (unsigned)(y * 14 / HIGH));

        for (int x = SCREEN_WIDTH / 2 - half; x < SCREEN_WIDTH / 2 + half; x++) {
            art_dot(paint_to, x, TOP + y, colour);
        }
    }
    if (half < SCREEN_WIDTH / 2) {
        return;
    }
    paint_logo(SCREEN_WIDTH / 2, TOP + 3, boss ? "Boss battle" : elite ? "Elite battle" : "Battle", white, line);
    rift_enemies(names, sizeof names, &arena.enemies);
    paint_middle(SCREEN_WIDTH / 2, TOP + 29, names, boss || elite ? gold : white);
}

/* ---- the run is saved, and ends ---- */

static void draw_go(int y, const char *label)
{
    paint_choice(TEXT_X, TEXT_RIGHT, y, true, true, label);
}

static const Scene back_scene = {
    RGB(4, 3, 12), RGB(22, 15, 10), RGB(8, 5, 12), RGB(13, 10, 12), true, MOTES_LIGHTS, RGB(31, 25, 12),
    { { false, 87, 184, 0, FACES_DOWN, STANDS, HOVERS, 26 } }
};

void rift_draw_return(void)
{
    enum { UP_AT = 40 };
    char text[TEXT_X * 2];

    paint_scene(&back_scene, 11, 7, false);
    paint_party(false, paint_clock < UP_AT ? KNEELS : STANDS);
    for (unsigned n = 0; n < 3; n++) {
        paint_rising(n % 2 ? white : gold, n * 26);
    }
    paint_blow(RGB(31, 28, 18), false);
    paint_title("Time turns back");
    paint_window(WINDOW_Y, 16);
    paint_lines(TEXT_X, 98, TEXT_RIGHT, "The sands run upward, and time gives you another chance.", white,
                paint_clock * 2);
    paint_rule(TEXT_X, TEXT_RIGHT, 131);
    if (paint_clock >= UP_AT) {
        paint_text(TEXT_X, 140, "Everyone is back with 60% HP", good_green);
    }
    if (paint_clock >= UP_AT + 16) {
        if (rift.run.returns == 0) {
            snprintf(text, sizeof text, "This was the last time");
        } else {
            snprintf(text, sizeof text, "You can rise again %u more time%s", rift.run.returns, rift.run.returns == 1 ? "" : "s");
        }
        paint_text(TEXT_X, 157, text, rift.run.returns == 0 ? gold : soft);
    }
    draw_go(192, "Back to the map");
}

static const Scene won_scene = {
    RGB(5, 9, 22), RGB(29, 20, 14), RGB(10, 11, 16), RGB(9, 16, 9), true, MOTES_LIGHTS, RGB(31, 27, 14),
    { { false, 172, 128, 34, FACES_DOWN, STANDS, HOVERS, 12 } }
};
static const Scene lost_scene = {
    RGB(4, 2, 5), RGB(16, 4, 6), RGB(5, 3, 5), RGB(9, 7, 8), false, MOTES_DUST, RGB(18, 5, 10),
    { { false, 87, 128, 0, FACES_DOWN, STANDS, HOVERS, 26 } }
};

/* Counts up to what it is, from `later` on. */
static unsigned counted(unsigned count, unsigned later)
{
    enum { LASTS = 40 };
    unsigned gone = paint_clock < later ? 0 : paint_clock - later;

    return gone >= LASTS ? count : count * gone / LASTS;
}

static void draw_count(int x, int end, int y, const char *name, unsigned count, unsigned later)
{
    char text[16];

    snprintf(text, sizeof text, "%u", counted(count, later));
    paint_text(x, y, name, soft);
    paint_right(end, y, text, white);
}

void rift_draw_end(void)
{
    enum { ROWS = 14, LEFT_END = 116, RIGHT = 140, FIRST = 20, NEXT = 12, APART = 40 };
    const RiftRun *run = &rift.run;
    char text[TEXT_X * 2];

    paint_scene(rift.won ? &won_scene : &lost_scene, ROWS, rift.won ? 3 : 11, false);
    for (unsigned n = 0; n < rift.picked; n++) {
        static const s8 sides[PARTY] = { -1, 1, -2 };
        int x = SCREEN_WIDTH / 2 + sides[n] * APART + (sides[n] < 0 ? -8 : 8);

        paint_shadow(x, stage_floor, 8);
        paint_figure(&character_looks[rift.team[n]], x, stage_floor, rift.won ? CHEERS : paint_clock < 24 ? KNEELS : FALLEN,
                     FACES_DOWN, 0, 0);
    }
    paint_blow(rift.won ? RGB(31, 30, 22) : RGB(20, 2, 4), !rift.won);
    paint_logo(SCREEN_WIDTH / 2, STAGE_TOP + 5, rift.won ? "Time is mended!" : "The rift closes", white,
               rift.won ? gold : bad_red);
    paint_window(112, 14);
    draw_count(TEXT_X, LEFT_END, 122, "Steps taken", run->nodes, FIRST);
    draw_count(RIGHT, TEXT_RIGHT, 122, "Battles won", run->battles, FIRST + NEXT);
    draw_count(TEXT_X, LEFT_END, 137, "Elites beaten", run->elites, FIRST + 2 * NEXT);
    draw_count(RIGHT, TEXT_RIGHT, 137, "Bosses", run->bosses, FIRST + 3 * NEXT);
    paint_rule(TEXT_X, TEXT_RIGHT, 156);
    paint_icon(TEXT_X, 164, NODE_SHRINE, false);
    paint_text(TEXT_X + 18, 163, "Time Crystals", gold);
    snprintf(text, sizeof text, "+%u", counted(rift.paid, FIRST + 4 * NEXT));
    paint_right(TEXT_RIGHT, 163, text, gold);
    snprintf(text, sizeof text, "You now have %u to spend", (unsigned)rift_stays()->crystals);
    paint_text(TEXT_X + 18, 178, text, soft);
    draw_go(198, "Continue");
}
