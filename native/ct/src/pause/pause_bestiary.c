/* pause_bestiary.c: drawing the enemies' page, and moving about on it (pause_bestiary.h). */
#include <stdio.h>

#include "battle/bestiary.h"
#include "battle/fighters.h"
#include "data/battle_enemies_tables.h"
#include "data/text_tables.h"
#include "input/controls.h"
#include "pause/pause_bestiary.h"
#include "system/language.h"

static const ArtBox names_box = { 8, 16, 14, 20 }, facts_box = { 120, 16, 16, 20 }, foot_box = { 8, 176, 30, 4 };
enum {
    ROWS = 14, NAMES_X = 24, FIRST_Y = 26, ROW_DOWN = 10,
    FACTS_X = 128, FACTS_COLUMNS = 14, FOOT_X = 16, FOOT_Y = 183, NUMBER_TEXT = 24
};

static unsigned page_top(unsigned chosen) { return chosen / ROWS * ROWS; }

unsigned beasts_next(unsigned chosen, u8 moves)
{
    unsigned count = bestiary_list();

    if (count == 0) {
        return 0;
    }
    if (moves & PAUSE_UP) {
        return (chosen + count - 1) % count;
    }
    if (moves & PAUSE_DOWN) {
        return (chosen + 1) % count;
    }
    if (moves & PAUSE_LEFT) {
        return chosen >= ROWS ? chosen - ROWS : 0;
    }
    if (moves & PAUSE_RIGHT) {
        return chosen + ROWS < count ? chosen + ROWS : count - 1;
    }
    return chosen;
}

int beasts_at(unsigned chosen, int x, int y)
{
    int row = (y - FIRST_Y + 1) / ROW_DOWN;
    unsigned n = page_top(chosen) + (unsigned)row;

    return x >= names_box.x && x < facts_box.x && y >= FIRST_Y - 1 && row < ROWS && n < bestiary_list() ? (int)n : -1;
}

/* A name of the game's without the blanks behind it; in English its end is written as the space between two words is. Gives back where the next letter would be. */
static int draw_name(ArtScreen *screen, int x, int y, const u8 *name, PauseColour colour)
{
    unsigned letters = NAME_ROW;

    while (letters > 0 && name[letters - 1] == NAME_END) {
        letters--;
    }
    art_codes(screen, x, y, name, letters, colour);
    return x + (int)letters * LETTER_DOTS;
}

static void draw_fact(ArtScreen *screen, int y, const char *what, unsigned number)
{
    char text[NUMBER_TEXT];

    art_text(screen, FACTS_X, y, what, COLOUR_WHITE);
    snprintf(text, sizeof text, "%u", number);
    art_text(screen, FACTS_X + (FACTS_COLUMNS - (int)art_letters(text)) * LETTER_DOTS, y, text, COLOUR_WHITE);
}

/* How he takes an element, by the rule of battle/attack_effects.c (by_element): NULL: as usual. */
static const char *takes_element(u8 figure, PauseColour *colour)
{
    enum { COUNTS_LESS = 2, HARDLY = 40 };
    u8 divides = figure & ELEMENT_FIGURE;

    if (figure & ELEMENT_WEAKER) {
        divides -= COUNTS_LESS;
    }
    *colour = COLOUR_WHITE;
    if (figure & ELEMENT_DOES_GOOD) {
        return VER("Heal", "きゅうしゅう");
    }
    if (divides == 0 || divides >= HARDLY) {
        return VER("None", "むこう");
    }
    if (divides < ELEMENT_USUAL) {
        *colour = COLOUR_YELLOW;
        return VER("Weak", "よわい");
    }
    return divides > ELEMENT_USUAL ? VER("Less", "つよい") : NULL;
}

static void draw_elements(ArtScreen *screen, int y, const EnemyRecord *enemy)
{
    static const struct { const char *english, *japanese; } names[ELEMENTS] = {
        { "Lightning", "てん" }, { "Shadow", "めい" }, { "Water", "みず" }, { "Fire", "ひ" }
    };

    for (unsigned n = 0; n < ELEMENTS; n++, y += ROW_DOWN) {
        PauseColour colour;
        const char *takes = takes_element(enemy->elements[n], &colour);

        art_text(screen, FACTS_X, y, VER(names[n].english, names[n].japanese), takes != NULL ? COLOUR_WHITE : COLOUR_DIM);
        if (takes != NULL) {
            art_text(screen, FACTS_X + (FACTS_COLUMNS - (int)art_letters(takes)) * LETTER_DOTS, y, takes, colour);
        }
    }
}

/* A word and up to two items; the picture before an item's name keeps them apart. */
static void draw_items(ArtScreen *screen, int y, const char *what, u8 item, u8 other)
{
    enum { ITEMS_X = FOOT_X + 6 * LETTER_DOTS };
    int x = ITEMS_X;

    art_text(screen, FOOT_X, y, what, COLOUR_WHITE);
    if (item == 0 && other == 0) {
        art_text(screen, x + LETTER_DOTS, y, VER("Nothing", "なし"), COLOUR_DIM);
        return;
    }
    if (item != 0) {
        x = draw_name(screen, x, y, item_names[item], COLOUR_WHITE);
    }
    if (other != 0 && other != item) {
        (void)draw_name(screen, x, y, item_names[other], COLOUR_WHITE);
    }
}

void beasts_draw(ArtScreen *screen, unsigned chosen)
{
    unsigned count = bestiary_list(), top = page_top(chosen), design = game.settings.window_design;
    const EnemyRecord *enemy;
    const EnemyLoot *loot;
    char text[NUMBER_TEXT];
    u8 kind;

    art_window(screen, &names_box, design);
    art_window(screen, &facts_box, design);
    art_window(screen, &foot_box, design);
    if (chosen >= count) {
        return;
    }
    for (unsigned n = 0; n < ROWS && top + n < count; n++) {
        (void)draw_name(screen, NAMES_X, FIRST_Y + (int)n * ROW_DOWN, enemy_names[bestiary_kind(top + n)], COLOUR_WHITE);
    }
    kind = bestiary_kind(chosen);
    enemy = &enemy_records[kind];
    loot = &enemy_loot[kind];
    (void)draw_name(screen, FACTS_X, 26, enemy_names[kind], COLOUR_WHITE);
    draw_fact(screen, 40, "HP", enemy->hp);
    draw_fact(screen, 50, VER("Level", "レベル"), enemy->level);
    draw_fact(screen, 60, VER("Exp.", "けいけんち"), loot->experience);
    draw_fact(screen, 70, VER("Tech pts.", "わざポイント"), loot->technique_points);
    draw_fact(screen, 80, VER("Money", "おかね"), loot->money);
    draw_elements(screen, 94, enemy);
    draw_fact(screen, 138, VER("Beaten", "たおしたかず"), bestiary_times(chosen));
    snprintf(text, sizeof text, "%u/%u", chosen + 1, count);
    art_text(screen, FACTS_X + (FACTS_COLUMNS - (int)art_letters(text)) * LETTER_DOTS, 156, text, COLOUR_DIM);
    /* the better thing first: which of the two it is goes by chance (battle/item_theft.c) */
    draw_items(screen, FOOT_Y, VER("Charm", "ぬすむ"), loot->robbed_item, loot->dropped_item);
    draw_items(screen, FOOT_Y + ROW_DOWN, VER("Drops", "おとす"), loot->dropped_item, 0);
    art_hand(screen, NAMES_X, FIRST_Y + (int)(chosen - top) * ROW_DOWN);
}
