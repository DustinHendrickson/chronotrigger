/*
 * languages.c: every text of the three languages through the game's own text program, without a window (languages.sh).
 *
 * It looks at what a player would see go wrong: a text that does not end, a letter that the font has nothing for, a line
 * that runs out of its window, a page with too many lines, a name that stops in its middle, a number or a name that is
 * put in elsewhere than in English. And that going from one language to another and back leaves nothing behind.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/field_scripts_tables.h"
#include "data/menu_lists_tables.h"
#include "data/text_tables.h"
#include "input/touch.h"
#include "nshvc/nshvc.h"
#include "pause/pause_art.h"
#include "system/game.h"
#include "system/print.h"
#include "world/text.h"

enum { HELP_TECHNIQUES = 121 };          /* behind these the American list has no texts */
enum { LINES = 4, RIGHT_EDGE = 248, STEPS_MOST = 4000, BLANK = 0xEF, NAME_BLANK = 0xFF };

/* ---- what the text program and the data ask of the rest of the game ---- */

Game game;
Language language_now;
bool language_japanese;
static FILE *data_file;

nshvc_asset nshvc_asset_open(const char *name)
{
    nshvc_asset asset = { .id = 1 };    /* 0 would be: not found */

    data_file = fopen(name, "rb");
    if (data_file == NULL) {
        fprintf(stderr, "%s is not there: tools/convert.py makes it\n", name);
        exit(2);
    }
    return asset;
}

u32 nshvc_asset_read(nshvc_asset asset, void *to, u32 bytes)
{
    (void)asset;
    return (u32)fread(to, 1, bytes, data_file);
}

void nshvc_asset_close(nshvc_asset asset)
{
    (void)asset;
    fclose(data_file);
}

bool touch_shows(void) { return false; }

/* Not looked at here. */
u32 art_large_codes(const char *text, u8 new_line, u8 *codes, u32 most)
{
    (void)text, (void)new_line, (void)codes, (void)most;
    return 0;
}

/* ---- one text ---- */

typedef struct Seen {
    unsigned pages, lines_most, letters, inserts;
    int widest;                         /* the dot behind the last letter, with the longest names there can be */
    bool ends, all_letters;
} Seen;

static Seen seen;

static bool has_dots(u16 letter)
{
    for (int row = 0; row < GLYPH_ROWS; row++) {
        for (int x = 0; x < GLYPH_COLUMNS; x++) {
            if (text_glyphs[letter].dots[row][x] != 0) {
                return true;
            }
        }
    }
    return false;
}

/* In place of the one that draws. */
void TextDrawLetter(TextWriter *writer, u16 letter)
{
    bool blank = letter == (JP ? NAME_BLANK : BLANK) || letter == NAME_BLANK;

    if (letter >= text_glyph_count || (!blank && !has_dots(letter))) {
        seen.all_letters = false;
        return;
    }
    writer->dots += text_glyph_widths[letter];
    writer->letters_in_line++;
    seen.letters++;
    if (!blank && writer->dots > seen.widest) {
        seen.widest = writer->dots;
    }
}

static Seen look_at(const BlockSet *texts, u16 number, TextMargin margin)
{
    TextWriter writer = { .margin = (u8)margin, .letters_a_step = 1, .item = 1 };
    unsigned lines = 1;

    seen = (Seen){ .pages = 1, .lines_most = 1, .all_letters = true };
    TextStart(&writer, texts, number);
    for (unsigned step = 0; step < STEPS_MOST; step++) {
        TextStep(&writer);
        if (writer.stop == TEXT_OVER || (writer.stop == TEXT_PAUSE && writer.pause == 0)) {
            seen.ends = true;
            break;
        }
        if (text_new_page(writer.stop)) {
            seen.pages++;
            lines = 1;
        } else if (text_new_line(writer.stop)) {
            lines++;
        }
        if (lines > seen.lines_most) {
            seen.lines_most = lines;
        }
    }
    seen.inserts = writer.inserts_used;
    return seen;
}

/* ---- all of them ---- */

static unsigned wrong, looked_at;
static const char *const names[LANGUAGES] = { "English", "Japanese", "Restored" };

static void say(const char *list, unsigned number, const char *what)
{
    wrong++;
    fprintf(stderr, "%s, %s %u: %s\n", names[language_now], list, number, what);
}

static void show(Language language)
{
    language_now = language;
    language_japanese = language == LANGUAGE_JAPANESE;
    data_language(language);
    for (unsigned name = 0; name < NAMES; name++) {     /* "MMMMM", as wide as a name can be; in Japanese any letter */
        memset(game.names[name], 0, NAME_LETTERS);
        memset(game.names[name], JP ? 0x80 : 0xAC, NAME_LETTERS - 1);
    }
}

static void look_at_list(const char *name, const BlockSet *texts, u32 count, TextMargin margin)
{
    for (u16 n = 0; n < count && n < texts->count; n++) {
        Seen now = look_at(texts, n, margin);

        looked_at++;
        if (!now.ends) {
            say(name, n, "does not end");
        }
        if (!now.all_letters) {
            say(name, n, "has a letter that the font has not");
        }
    }
}

/* What the restored script has of its own fits, and has the same things put in. */
static void compare_dialogue(unsigned list)
{
    char name[24];
    u32 count;
    Seen *english;

    snprintf(name, sizeof name, "dialogue %u, text", list);
    show(LANGUAGE_ENGLISH);
    count = dialogue_texts[list].count;
    english = calloc(count, sizeof *english);
    const u8 **before = calloc(count, sizeof *before);
    u32 *sizes = calloc(count, sizeof *sizes);
    for (u16 n = 0; n < count; n++) {
        Bytes text = block(&dialogue_texts[list], n);

        english[n] = look_at(&dialogue_texts[list], n, TEXT_MARGIN_WINDOW);
        before[n] = text.at;
        sizes[n] = text.size;
    }
    show(LANGUAGE_RESTORED);
    if (dialogue_texts[list].count != count) {
        say(name, 0, "the list is longer or shorter than in English");
    }
    for (u16 n = 0; n < count && n < dialogue_texts[list].count; n++) {
        Bytes text = block(&dialogue_texts[list], n);
        Seen now;

        if (text.size == sizes[n] && memcmp(text.at, before[n], text.size) == 0) {
            continue;
        }
        now = look_at(&dialogue_texts[list], n, TEXT_MARGIN_WINDOW);
        if (now.widest > RIGHT_EDGE) {
            say(name, n, "runs out of the window");
        }
        if (now.lines_most > LINES) {
            say(name, n, "has a page with too many lines");
        }
        if (now.inserts != english[n].inserts) {
            say(name, n, "puts in more or fewer numbers and names than in English");
        }
        if (now.letters == 0 && english[n].letters != 0) {
            say(name, n, "is empty");
        }
    }
    free(english);
    free(before);
    free(sizes);
}

/* A name is said up to its first common blank: behind that there may be nothing else. Two of the American version's have
   it in their middle, before the 2. */
static void look_at_names(const char *list, const u8 (*rows)[NAME_ROW], unsigned count)
{
    for (unsigned n = 0; n < count && language_now == LANGUAGE_RESTORED; n++) {
        bool over = false;

        for (unsigned at = 1; at < NAME_ROW; at++) {    /* the first can be a picture */
            over |= rows[n][at] == NAME_END;
            if (over && rows[n][at] != NAME_END) {
                say(list, n, "is said only up to its middle");
                break;
            }
        }
    }
}

static u32 print_of_language(void)
{
    u32 print = 0;

    for (unsigned list = 0; list < DIALOGUE_LISTS; list++) {
        const BlockSet *texts = &dialogue_texts[list];

        print = print * 31 + print_of(texts->bytes, texts->starts[texts->count]);
    }
    print = print * 31 + print_of(item_names, ITEM_NAMES * NAME_ROW);
    return print * 31 + print_of(text_glyphs, text_glyph_count * sizeof(Glyph));
}

int main(void)
{
    u32 prints[LANGUAGES];

    data_load();
    if (!data_has(LANGUAGE_RESTORED)) {
        fprintf(stderr, "game.dat has no restored script\n");
        return 2;
    }
    for (unsigned language = 0; language < LANGUAGES; language++) {
        show((Language)language);
        prints[language] = print_of_language();
        for (unsigned list = 0; list < DIALOGUE_LISTS; list++) {
            char name[24];

            snprintf(name, sizeof name, "dialogue %u, text", list);
            look_at_list(name, &dialogue_texts[list], dialogue_texts[list].count, TEXT_MARGIN_WINDOW);
        }
        look_at_list("chest text", &chest_texts, chest_texts.count, TEXT_MARGIN_WINDOW);
        look_at_list("help of item", &menu_item_help, ITEM_NAMES, TEXT_MARGIN_NONE);
        look_at_list("help of technique", &menu_technique_help, HELP_TECHNIQUES, TEXT_MARGIN_NONE);
        look_at_names("item", item_names, ITEM_NAMES);
        look_at_names("technique", technique_names, TECHNIQUE_NAMES);
    }
    for (unsigned list = 0; list < DIALOGUE_LISTS; list++) {
        compare_dialogue(list);
    }
    for (unsigned change = 0; change < 3 * LANGUAGES; change++) {
        Language language = (Language)(change * 2 % LANGUAGES);

        show(language);
        if (print_of_language() != prints[language]) {
            say("data", change, "is not what it was before the languages changed");
        }
    }
    if (prints[LANGUAGE_RESTORED] == prints[LANGUAGE_ENGLISH]) {
        say("data", 0, "is only the English one");
    }
    printf("%u texts, %u wrong\n", looked_at, wrong);
    return wrong != 0;
}
