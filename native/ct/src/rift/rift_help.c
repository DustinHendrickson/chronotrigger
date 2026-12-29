/* rift_help.c: how to play the arena and the rift (rift_help.h). What it says of figures is so in arena.c, arena_team.c,
   rift_cards.c, rift_gifts.c and rift_events.c. */
#include <stdio.h>

#include "input/pads.h"
#include "menu/menu.h"
#include "menu/menu_core.h"
#include "rift/rift_help.h"
#include "rift/rift_paint.h"

enum { ENTRIES = 4, CAST = 3, NOBODY_THERE = 0 };
typedef struct HelpEntry { u8 kind; const char *name, *text; } HelpEntry;      /* a NodeKind has its picture before it */
typedef struct Cast { u8 x, number, animation, facing; } Cast;                  /* x 0: nobody */
typedef struct HelpPage {
    const char *title;
    HelpEntry entries[ENTRIES];
    Cast cast[CAST];
    Actor actors[3];
    u16 glow;                           /* around the first actor, or behind the middle when there is none */
} HelpPage;

#define GATE(x) { false, GATE_ABOVE, x, 0, FACES_DOWN, STANDS, HOVERS, 20 }
#define TORCH(x) { false, 115, x, 0, FACES_DOWN, STANDS, ON_GROUND, 6 }
#define FOE(number, x, half) { true, number, x, 0, FACES_LEFT, STANDS, ON_GROUND, half }
#define CRYSTAL(x) { false, 172, x, 8, FACES_DOWN, STANDS, HOVERS, 8 }
#define BLUE RGB(10, 18, 31)
#define WARM RGB(31, 20, 8)

/* The same in both. */
#define BATTLES { "In battle", \
    { { 0, "Your turn", "A fighter with a full bar can attack, or use a tech or an item." }, \
      { 0, "Keep moving", "Enemies act while you choose." }, \
      { 0, "No way out", "You cannot run from battles." } }, \
    { { 60, CRONO, STANDS, FACES_RIGHT }, { 92, LUCCA, STANDS, FACES_RIGHT } }, \
    { FOE(12, 164, 8), FOE(166, 204, 14) }, 0 }

static const HelpPage arena_pages[] = {
    { "The Battle Arena",
      { { 0, "Your goal", "Pick three fighters and win as many waves of battle as you can." },
        { 0, "Your record", "Your best wave is kept, with the team that reached it." } },
      { { 128, CRONO, CHEERS, FACES_DOWN }, { 94, MARLE, STANDS, FACES_DOWN }, { 162, LUCCA, STANDS, FACES_DOWN } },
      { TORCH(40), TORCH(216) }, 0 },
    { "Waves and bosses",
      { { 0, "Waves", "Each one is a little stronger." },
        { 0, "Bosses", "Every fifth wave. Winning fills everyone's HP and MP." },
        { 0, "Defeat", "If all three fall, it is over." } },
      { { 60, FROG, STANDS, FACES_RIGHT } }, { FOE(166, 180, 14), TORCH(128) }, 0 },
    BATTLES,
    { "Between the waves",
      { { 0, "Shop", "Weapons and armor. There is more to buy the further you get." },
        { 0, "Equip", "Put on what you bought." },
        { 0, "Rest", "Pay to fill everyone's HP and MP." } },
      { { 88, MARLE, STANDS, FACES_DOWN }, { 168, ROBO, STANDS, FACES_DOWN } }, { TORCH(128) }, 0 },
    { "Growing stronger",
      { { 0, "Money", "Every win pays a prize." },
        { 0, "Techs", "Tech Points from battles teach single, double and triple techs." },
        { 0, "Healing items", "Enemies drop them." } },
      { { 92, AYLA, CHEERS, FACES_DOWN }, { 128, CRONO, CHEERS, FACES_DOWN }, { 164, MAGUS, STANDS, FACES_DOWN } }, { { 0 } }, WARM },
    { "Saving",
      { { 0, "Your run", "It is saved before and after every wave. Continue goes on with it." },
        { 0, "Your story", "The Arena never touches your story saves." } },
      { { 128, LUCCA, CHEERS, FACES_DOWN } }, { TORCH(84), TORCH(172) }, 0 }
};

static const HelpPage rift_pages[] = {
    { "The Time Rift",
      { { 0, "Your goal", "Cross four ages and beat the boss at the end of the fourth." },
        { 0, "Each run", "You start at level 1. If everyone falls, the run ends, but it still pays Time Crystals." } },
      { { 76, CRONO, STANDS, FACES_RIGHT } }, { GATE(150) }, BLUE },
    { "Finding your way",
      { { 0, "The map", "Each age has nine steps and a boss. Choose one place at every step." },
        { 0, "Look ahead", "Left and right show later steps. Bright paths are the ones you can still reach." } },
      { { 60, CRONO, WALKS, FACES_RIGHT }, { 36, MARLE, WALKS, FACES_RIGHT } }, { GATE(196) }, BLUE },
    { "Fights and surprises",
      { { NODE_BATTLE, "Battle", "Money and experience" },
        { NODE_ELITE, "Elite battle", "Harder, with a strong upgrade" },
        { NODE_BOSS, "Boss", "Ends the age, then heals you" },
        { NODE_EVENT, "Unknown", "You see the odds, then choose" } },
      { { 60, CRONO, STANDS, FACES_RIGHT } }, { FOE(166, 180, 14) }, 0 },
    { "Rests and finds",
      { { NODE_SHOP, "Shop", "Gear, healing or an upgrade" },
        { NODE_CAMP, "Campfire", "Rest, gain a level or a skill" },
        { NODE_SHRINE, "Shrine", "Choose a free upgrade" },
        { NODE_CHEST, "Treasure", "Choose an item to keep" } },
      { { 92, MARLE, STANDS, FACES_RIGHT }, { 164, ROBO, STANDS, FACES_LEFT } }, { TORCH(128) }, WARM },
    BATTLES,
    { "Upgrades",
      { { 0, "Stats", "One fighter gets stronger." },
        { 0, "Skills", "Anyone can learn up to eight." },
        { 0, "Powers", "They help the whole team. All upgrades last until the run ends." } },
      { { 128, CRONO, CHEERS, FACES_DOWN } }, { { 0 } }, RGB(24, 14, 31) },
    { "Skills that fit",
      { { 0, "Passives", "Every fighter has a passive. Read it on the Skills page." },
        { 0, "Green and red", "A green skill is stronger with that fighter. A red one is weaker." } },
      { { 92, FROG, STANDS, FACES_DOWN }, { 128, MAGUS, STANDS, FACES_DOWN }, { 164, AYLA, STANDS, FACES_DOWN } }, { { 0 } },
      RGB(12, 26, 12) },
    { "Double and triple techs",
      { { 0, "Who can", "Any fighters who know the right skills, whoever they are." },
        { 0, "How", "When all of them have a full bar and enough MP, choose Comb in the battle menu." } },
      { { 104, CRONO, CHEERS, FACES_DOWN }, { 152, MARLE, CHEERS, FACES_DOWN } }, { { 0 } }, WARM },
    { "Time Crystals",
      { { 0, "Earn them", "Every step, battle and boss pays, even in a run you lose." },
        { 0, "Spend them", "Buy a party place first. Then you can buy friends, and their skills join the upgrades." } },
      { { 84, CRONO, CHEERS, FACES_DOWN } }, { CRYSTAL(150) }, RGB(24, 14, 31) },
    { "Saving",
      { { 0, "Your run", "It is saved whenever you see the map. More has Save and quit." },
        { 0, "Your story", "The Rift never touches your story saves." } },
      { { 128, LUCCA, CHEERS, FACES_DOWN } }, { GATE(190) }, BLUE }
};

static struct { u8 book, page; } help;

static const HelpPage *pages_of(unsigned *count)
{
    *count = help.book == HELP_RIFT ? COUNT(rift_pages) : COUNT(arena_pages);
    return help.book == HELP_RIFT ? rift_pages : arena_pages;
}

void help_open(HelpBook book)
{
    help.book = (u8)book;
    help.page = 0;
}

/* ---- turning the pages ---- */

/* False behind the last one. */
static bool turn_page(bool back)
{
    unsigned count;

    pages_of(&count);
    if (back && help.page == 0) {
        return true;
    }
    arena_sound();
    if (!back && help.page + 1u == count) {
        return false;
    }
    help.page = (u8)(help.page + (back ? -1 : 1));
    return true;
}

bool help_turn(void)
{
    PageTouch touch = { .count = 0 };
    TouchGame say = { 0 };
    Touched touched;
    unsigned count;
    u8 line = TOUCH_AFTER;

    pages_of(&count);
    help_touch(&touch, &say);
    touched = page_touched(&touch, 0, &line);
    if (touched == TOUCHED_ONCE || touched == TOUCHED_AGAIN) {
        return turn_page(line == TOUCH_BEFORE);
    }
    if (buttons.pressed & WORK_CONFIRM) {
        return turn_page(false);
    }
    if (buttons.pressed & WORK_CANCEL) {
        arena_sound();
        return false;
    }
    if (buttons.pressed & (BUTTON_LEFT | BUTTON_UP)) {
        return turn_page(true);
    }
    if ((buttons.pressed & (BUTTON_RIGHT | BUTTON_DOWN)) && help.page + 1u < count) {
        return turn_page(false);
    }
    return true;
}

/* The left half goes back, the right half on. */
void help_touch(PageTouch *touch, TouchGame *say)
{
    enum { TOP = 8, HIGH = 208 };

    if (help.page > 0) {
        page_touch_add(touch, STAGE_LEFT, TOP, SCREEN_WIDTH / 2 - STAGE_LEFT, HIGH, TOUCH_BEFORE);
    }
    page_touch_add(touch, SCREEN_WIDTH / 2, TOP, STAGE_RIGHT - SCREEN_WIDTH / 2, HIGH, TOUCH_AFTER);
    say->spots |= SPOT_BIT(SPOT_BACK);
}

/* ---- the picture ---- */

static void draw_help_stage(const HelpPage *page)
{
    enum { ROWS = 9 };
    Scene scene = { RGB(2, 2, 9), RGB(12, 6, 20), RGB(5, 4, 12), RGB(8, 7, 15), true, MOTES_LIGHTS, 0, { { 0 } } };

    if (help.book == HELP_ARENA) {
        scene = (Scene){ RGB(8, 5, 14), RGB(29, 14, 8), RGB(11, 6, 8), RGB(17, 12, 8), true, MOTES_EMBERS, 0, { { 0 } } };
    }
    for (unsigned n = 0; n < COUNT(page->actors); n++) {
        scene.actors[n] = page->actors[n];
    }
    scene.glow = page->actors[0].x != 0 ? page->glow : 0;
    paint_scene(&scene, ROWS, 5u + help.page, false);
    if (page->actors[0].x == 0 && page->glow != 0) {
        paint_glow(SCREEN_WIDTH / 2, stage_floor - 14, page->glow);
    }
    for (unsigned n = 0; n < CAST; n++) {
        const Cast *one = &page->cast[n];

        if (one->x != NOBODY_THERE) {
            paint_shadow(one->x, stage_floor, 8);
            paint_figure(&character_looks[one->number], one->x, stage_floor, one->animation, one->facing, 0, 0);
        }
    }
    paint_title(page->title);
}

/* A dot for each page, and what turns them. */
static void draw_foot(unsigned count)
{
    enum { RULE_Y = 201, Y = 205, APART = 9, SIZE = 4, ARROW = 12 };
    bool last = help.page + 1u == count;

    paint_rule(TEXT_X, TEXT_RIGHT, RULE_Y);
    if (help.page > 0) {
        paint_arrow(TEXT_X, Y + 1, ARROW_LEFT, white);
        paint_text(TEXT_X + ARROW, Y, "Back", soft);
    }
    for (unsigned n = 0; n < count; n++) {
        int x = SCREEN_WIDTH / 2 - (int)count * APART / 2 + (int)n * APART + (APART - SIZE) / 2;

        for (int dot = 0; dot < SIZE * SIZE; dot++) {
            art_dot(paint_to, x + dot % SIZE, Y + 6 + dot / SIZE, n == help.page ? gold : RGB(11, 12, 17));
        }
    }
    if (last) {
        paint_right(TEXT_RIGHT, Y, "Done", gold);
    } else {
        paint_right(TEXT_RIGHT - ARROW, Y, "Next", white);
        paint_arrow(TEXT_RIGHT - 8, Y + 1, ARROW_RIGHT, white);
    }
}

void help_draw(ArtScreen *screen)
{
    enum { TOP = 72, ROWS = 19, FIRST_Y = 80, NAME_DOWN = 14, GAP = 4, ICON_ROOM = ICON + 5 };
    unsigned count;
    const HelpPage *page = &pages_of(&count)[help.page];
    int y = FIRST_Y;

    paint_time(screen, 0x40000000u | (u32)help.book << 8 | help.page, 1);
    draw_help_stage(page);
    paint_window(TOP, ROWS);
    for (unsigned n = 0; n < ENTRIES && page->entries[n].name != NULL; n++) {
        const HelpEntry *entry = &page->entries[n];
        int x = TEXT_X;

        if (entry->kind != NODE_NONE) {         /* a list: closer together */
            paint_icon(x, y + 1, (NodeKind)entry->kind, false);
            x += ICON_ROOM;
        }
        paint_text(x, y, entry->name, gold);
        y = paint_lines(x, y + NAME_DOWN, TEXT_RIGHT, entry->text, white, ALL_LETTERS) + (entry->kind != NODE_NONE ? 0 : GAP);
    }
    draw_foot(count);
}
