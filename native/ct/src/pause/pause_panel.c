/*
 * pause_panel.c: the pause screen's windows over the picture (pause_panel.h). They are laid out as the settings of
 * the game's menu are, on the game's own screen of 256 by 224 dots, and drawn there anew each time (pause_art.h).
 * When that has changed, or the window has, it is made as large as the picture is shown, a dot as large as the
 * picture's, and laid over it. The picture itself stays as it is.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/arena.h"
#include "battle/bestiary.h"
#include "movie/movie.h"
#include "pause/pause_art.h"
#include "pause/pause_bestiary.h"
#include "pause/pause_panel.h"
#include "pause/pause_saved.h"
#include "scene/scene.h"
#include "system/display.h"
#include "system/language.h"
#include "system/play_options.h"
#include "system/quick_save.h"
#include "system/settings.h"

/* ---- the texts ---- */

typedef struct Words { const char *english, *japanese; } Words;

static const char *in_words(const Words *of)
{
    return VER(of->english, of->japanese);
}

/* What stands in a list, in one line or two, and what the line at the foot says about it. */
enum { LABEL_LINES = 2 };
typedef struct ItemWords { Words label[LABEL_LINES], says; } ItemWords;

/* What an action does as the game is delivered. The settings of the game can give its work to another button. */
static const ItemWords item_words[ITEMS] = {
    [ACTION_UP] = { { { "Up", "うえ" } }, { "Move up", "うえへ" } },
    [ACTION_DOWN] = { { { "Down", "した" } }, { "Move down", "したへ" } },
    [ACTION_LEFT] = { { { "Left", "ひだり" } }, { "Move left", "ひだりへ" } },
    [ACTION_RIGHT] = { { { "Right", "みぎ" } }, { "Move right", "みぎへ" } },
    [ACTION_CONFIRM] = { { { "Confirm", "けってい" } }, { "Choose, talk, open", "きめる、はなす" } },
    [ACTION_CANCEL] = { { { "Cancel", "キャンセル" } }, { "Go back, hold to dash", "もどる、ダッシュ" } },
    [ACTION_MENU] = { { { "Menu", "メニュー" } }, { "Open the menu", "メニューをひらく" } },
    [ACTION_EXCHANGE] = { { { "Party", "いれかえ" } }, { "Who goes along, warp", "なかま、ワープ" } },
    [ACTION_PREVIOUS] = { { { "Back", "まえ" } }, { "Page back, flee", "まえのページ、にげる" } },
    [ACTION_NEXT] = { { { "Next", "つぎ" } }, { "Next page, flee", "つぎのページ、にげる" } },
    [ACTION_MAP] = { { { "Map", "マップ" } }, { "Map of the world", "ワールドマップ" } },
    [ACTION_PAUSE] = { { { "Pause", "ポーズ" } }, { "This screen", "このがめん" } },
    [ACTION_FAST] = { { { "Fast", "はやおくり" } }, { "Speed up the game", "ゲームをはやくする" } },
    [ITEM_RESUME] = { { { "Resume", "つづける" } }, { "Back to the game", "ゲームにもどります" } },
    [ITEM_DEFAULTS] = {
        { { "Default", "そうさを" }, { "Controls", "もとにもどす" } },
        { "All controls as they were", "そうさをはじめのものにします" }
    },
    [ITEM_SAVE] = { { { "Quick Save", "クイックセーブ" } }, { "Save right here", "このばでセーブします" } },
    [ITEM_LOAD] = {
        { { "Quick Load", "クイックロード" } }, { "Go on from the quick save", "クイックセーブからつづけます" }
    },
    [ITEM_LOAD_AUTO] = {
        { { "Autosave", "オートセーブ" } }, { "The last few areas", "さいきんのオートセーブ" }
    },
    [ITEM_PLAY] = { { { "Gameplay", "プレイ" } }, { "Speed, help, difficulty", "プレイのせってい" } },
    [ITEM_BESTIARY] = { { { "Bestiary", "モンスター" } }, { "Enemies you have beaten", "たおしたモンスター" } },
    [ITEM_SOUND] = { { { "Sound", "サウンド" } }, { "How loud everything is", "おとのおおきさ" } },
    [ITEM_DISPLAY] = { { { "Display", "がめん" } }, { "How the picture is shown", "がめんのせってい" } },
    [ITEM_LANGUAGE] = { { { "English", "English" }, { "にほんご", "にほんご" } }, { "Language", "ことば" } },
    [ITEM_CINEMATIC] = { { { "Cinematics", "ムービー" } }, { "Cinematic Quality", "ムービーのがしつ" } },
    [ITEM_TITLE] = {
        { { "Quit to", "タイトルに" }, { "Title", "もどる" } },
        { "Unsaved progress is lost", "セーブしていないぶんはきえます" }
    },
    [ITEM_QUIT] = {
        { { "Quit Game", "ゲームをやめる" } }, { "Unsaved progress is lost", "セーブしていないぶんはきえます" }
    },
    [ITEM_WINDOW] = { { { "Screen", "がめん" } }, { "Fullscreen or a window", "ぜんがめんかウィンドウ" } },
    [ITEM_SIZE] = { { { "Window Size", "おおきさ" } }, { "How large the window is", "ウィンドウのおおきさ" } },
    [ITEM_RATE] = { { { "Frame Rate", "フレーム" } }, { "60 is easier on the PC", "60はパソコンにやさしい" } },
    [ITEM_FILTER] = { { { "Filter", "フィルター" } }, { "The look of an old TV", "むかしのテレビのように" } },
    [ITEM_BACK] = { { { "Back", "もどる" } }, { "To the pause screen", "ポーズにもどります" } },
    [ITEM_AUTOSAVE] = { { { "Autosave", "オートセーブ" } }, { "Saves in each new area", "あたらしいばしょでセーブ" } },
    [ITEM_FAST] = { { { "Fast Forward", "はやおくり" } }, { "Speed up with", "おすキー" } },
    [ITEM_FAST_SPEED] = { { { "Fast Speed", "はやさ" } }, { "How fast that is", "はやおくりのはやさ" } },
    [ITEM_RUN] = { { { "Always Run", "いつもはしる" } }, { "Hold Cancel to walk", "キャンセルであるきます" } },
    [ITEM_LIFE] = { { { "Enemy HP", "てきのHP" } }, { "Shown in battle", "せんとうちゅうにみえます" } },
    [ITEM_RUMBLE] = { { { "Rumble", "しんどう" } }, { "Controller shakes at hits", "コントローラーがふるえます" } },
    [ITEM_DIFFICULTY] = { { { "Difficulty", "なんいど" } }, { "Enemies and rewards", "てきとほうしゅう" } },
    [ITEM_PLAY_BACK] = { { { "Back", "もどる" } }, { "To the pause screen", "ポーズにもどります" } },
    [ITEM_ENEMIES] = { { { "Enemies", "てき" } }, { "Damage dealt and taken", "ダメージのおおきさ" } },
    [ITEM_EXPERIENCE] = { { { "Experience", "けいけんち" } }, { "Tech points too", "わざポイントも" } },
    [ITEM_MONEY] = { { { "Money", "おかね" } }, { "Won in battles", "せんとうでもらうおかね" } },
    [ITEM_DIFFICULTY_BACK] = { { { "Back", "もどる" } }, { "To the gameplay page", "プレイにもどります" } },
    [ITEM_MUSIC] = { { { "Music", "おんがく" } }, { "Left and right change it", "ひだりとみぎでかえます" } },
    [ITEM_EFFECTS] = { { { "Effects", "こうかおん" } }, { "Left and right change it", "ひだりとみぎでかえます" } },
    [ITEM_MOVIES] = { { { "Movies", "ムービー" } }, { "Left and right change it", "ひだりとみぎでかえます" } },
    [ITEM_AWAY] = { { { "Background", "うしろのとき" } }, { "When you switch windows", "ほかのウィンドウのとき" } },
    [ITEM_SOUND_BACK] = { { { "Back", "もどる" } }, { "To the pause screen", "ポーズにもどります" } },
    [ITEM_FIRST_AUTO] = { { { "", "" } }, { "The newest autosave", "いちばんあたらしいセーブ" } },
    [ITEM_AUTOS_BACK] = { { { "Back", "もどる" } }, { "To the pause screen", "ポーズにもどります" } }
};
static const Words words[PAUSE_WORDS] = {
    [SAYS_NO_QUICK_SAVE] = { "No quick save yet", "クイックセーブがありません" },
    [SAYS_NO_AUTOSAVE] = { "No autosave yet", "オートセーブがありません" },
    [SAYS_NO_BEASTS] = { "No enemies beaten yet", "まだいません" },
    [SAYS_OTHER_VERSION] = { "Saved by another version", "べつのバージョンのセーブです" },
    [SAYS_IN_ARENA] = { "Not in the arena", "アリーナではできません" },
    [SAYS_NOT_WRITTEN] = { "Could not be saved", "セーブできませんでした" },
    [SAYS_NOT_LOADED] = { "Could not be loaded", "ロードできませんでした" },
    [SAYS_ONLY_WINDOW] = { "Choose Windowed first", "ウィンドウでえらべます" }
};
static const Words screen_words[2] = { { "Windowed", "ウィンドウ" }, { "Fullscreen", "ぜんがめん" } };
static const Words switch_words[2] = { { "Off", "オフ" }, { "On", "オン" } };
static const Words rate_words[2] = { { "Display", "モニター" }, { "60 FPS", "60 FPS" } };
static const Words filter_words[FILTERS] = {
    [FILTER_NONE] = { "Off", "なし" }, [FILTER_SCANLINES] = { "Scanlines", "そうさせん" },
    [FILTER_CRT] = { "CRT", "ブラウンかん" }
};
static const Words fast_words[] = { { "Off", "オフ" }, { "Hold", "おしつづける" }, { "Tap", "いちどおす" } };
static const Words enemies_words[] = {
    [ENEMIES_EASY] = { "Easy", "よわい" }, [ENEMIES_NORMAL] = { "Normal", "ふつう" },
    [ENEMIES_HARD] = { "Hard", "つよい" }, [ENEMIES_HARDEST] = { "Very Hard", "とてもつよい" }
};
static const Words away_words[2] = { { "Plays", "きこえる" }, { "Muted", "きこえない" } };
static const Words text_older = { "An older autosave", "まえのオートセーブ" };
static const Words text_press = { "Press a key or button", "キーかボタンをおしてください" };
static const Words text_press_button = { "Press a button", "ボタンをおしてください" };
static const Words text_really = { "Really?", "ほんとうに?" };
static const Words text_once_more = { "Choose it again to quit", "もういちどえらぶとやめます" };

/* Of the two in the label the first is in force, or the second; the others have a name. */
static bool is_choice(PauseItem item)
{
    return item == ITEM_LANGUAGE;
}

static unsigned in_force(PauseItem item)
{
    return item == ITEM_LANGUAGE && settings_japanese();
}

/* The pages with a line for each choice. */
static bool is_of_display(PauseItem item)
{
    return item >= ITEM_WINDOW && item <= ITEM_BACK;
}

/* The other pages of lines: their items, and the lines' first and how far apart they are, in dots. */
typedef struct ChoicePage { PausePage page; PauseItem first, last; u8 y, down; } ChoicePage;
static const ChoicePage choice_pages[] = {
    { PAGE_PLAY, ITEM_AUTOSAVE, ITEM_PLAY_BACK, 32, 18 }, { PAGE_DIFFICULTY, ITEM_ENEMIES, ITEM_DIFFICULTY_BACK, 40, 24 },
    { PAGE_SOUND, ITEM_MUSIC, ITEM_SOUND_BACK, 40, 24 }, { PAGE_AUTOS, ITEM_FIRST_AUTO, ITEM_AUTOS_BACK, 36, 22 }
};

static const ChoicePage *page_of(PauseItem item)
{
    for (unsigned n = 0; n < COUNT(choice_pages); n++) {
        if (item >= choice_pages[n].first && item <= choice_pages[n].last) {
            return &choice_pages[n];
        }
    }
    return NULL;
}

static bool is_autosave(PauseItem item)
{
    return item >= ITEM_FIRST_AUTO && item < ITEM_AUTOS_BACK;
}

static QuickFile autosave_of(PauseItem item)
{
    return (QuickFile)(FILE_AUTO + item - ITEM_FIRST_AUTO);
}

bool panel_option(PauseItem item, PlayOption *option)
{
    static const struct { PauseItem item; PlayOption option; } options[] = {
        { ITEM_AUTOSAVE, PLAY_AUTOSAVE }, { ITEM_FAST, PLAY_FAST }, { ITEM_FAST_SPEED, PLAY_FAST_SPEED },
        { ITEM_RUN, PLAY_ALWAYS_RUN }, { ITEM_LIFE, PLAY_ENEMY_LIFE }, { ITEM_RUMBLE, PLAY_RUMBLE }, { ITEM_ENEMIES, PLAY_ENEMIES },
        { ITEM_EXPERIENCE, PLAY_EXPERIENCE }, { ITEM_MONEY, PLAY_MONEY }, { ITEM_MUSIC, PLAY_MUSIC },
        { ITEM_EFFECTS, PLAY_EFFECTS }, { ITEM_MOVIES, PLAY_MOVIES }, { ITEM_AWAY, PLAY_MUTE_AWAY }
    };

    for (unsigned n = 0; n < COUNT(options); n++) {
        if (options[n].item == item) {
            *option = options[n].option;
            return true;
        }
    }
    return false;
}

static unsigned label_lines(PauseItem item)
{
    return item_words[item].label[1].english != NULL ? 2 : 1;
}

/* ---- where everything is ---- */

/* The windows of the settings screen, each with a letter more to its side. */
static const ArtBox list_box = { 8, 16, 13, 20 }, rows_box = { 112, 16, 17, 20 }, foot_box = { 8, 176, 30, 4 };

/* In dots. The hand hangs over the window's edge, as in the game's own menus. */
enum {
    LIST_X = 24, FIRST_Y = 26, LINE_DOWN = 10, NAME_WIDE = 10 * LETTER_DOTS,
    LIST_APART = 5,                     /* between an item's last letters and the next one's */
    ROWS_X = 120, ROW_DOWN = 11, KEY_X = 184, KEY_LETTERS = 7, ROW_WIDE = KEY_X + KEY_LETTERS * LETTER_DOTS - ROWS_X,
    FOOT_X = 24, FOOT_Y = 188
};

/* Without the controls: one list in the middle, each item as high as a finger needs. */
enum {
    SHORT_ROWS = 3, SHORT_DOWN = SHORT_ROWS * LETTER_DOTS, SHORT_COLUMNS = 21, SHORT_BOX_X = 44, SHORT_X = 72,
    SHORT_WIDE = 17 * LETTER_DOTS, SHORT_MIDDLE = 96
};

/* The pages of choices: a line for each item, what is chosen behind its name. */
static const ArtBox choices_box = { 8, 16, 30, 20 };
enum { CHOICES_Y = 40, CHOICES_DOWN = 24, VALUE_X = 136, CHOICES_WIDE = 26 * LETTER_DOTS };

bool panel_offers(PausePage page, PauseItem item)
{
    if (is_of_display(item)) {
        return page == PAGE_DISPLAY && (item == ITEM_WINDOW || item == ITEM_BACK || display_options());
    }
    if (item == ITEM_YES || item == ITEM_NO) {
        return page == PAGE_SAVE || page == PAGE_LOAD;
    }
    if (page_of(item) != NULL) {
        return page == page_of(item)->page && (!is_autosave(item) || quick_save_game(autosave_of(item)) != NULL);
    }
    if (page != PAGE_FIRST || item == ITEM_NONE) {
        return false;
    }
    if ((unsigned)item < ACTIONS || item == ITEM_DEFAULTS) {
        return controls_can_change();
    }
#ifdef CT_ENGLISH_ONLY
    if (item == ITEM_LANGUAGE) {
        return false;
    }
#endif
    if (item == ITEM_CINEMATIC) {
        return movie_quality() != MOVIE_CPU;
    }
    if (item == ITEM_LOAD_AUTO || item == ITEM_BESTIARY || item == ITEM_PLAY || item == ITEM_SOUND || item == ITEM_DISPLAY || item == ITEM_QUIT) {
        return settings_has_window();
    }
    /* at the title there is no game to save or to leave */
    return (item != ITEM_SAVE && item != ITEM_TITLE) || !scene_title_shows;
}

/* How many of the first page's list come before an item. */
static int short_line_of(unsigned item)
{
    int line = 0;

    for (unsigned before = ITEM_RESUME; before < item; before++) {
        line += panel_offers(PAGE_FIRST, (PauseItem)before);
    }
    return line;
}

static ArtBox short_box(void)
{
    int rows = short_line_of(ITEM_QUIT + 1) * SHORT_ROWS + 2;

    return (ArtBox){ SHORT_BOX_X, (s16)(SHORT_MIDDLE - rows * LETTER_DOTS / 2), SHORT_COLUMNS, (u8)rows };
}

/* An item's first letter, how many lines of letters it has, and what is touched for it. */
typedef struct Place { int x, y, wide, lines, above, high; } Place;

static Place short_place(PauseItem item)
{
    int first = short_box().y + 2 * LETTER_DOTS;    /* in the middle of its three rows */

    return (Place){ SHORT_X, first + short_line_of(item) * SHORT_DOWN, SHORT_WIDE, 1, LETTER_DOTS, SHORT_DOWN };
}

/* As far apart as they are to be, or closer where there are too many for that. */
static int list_gap(void)
{
    enum { ROOM = 142 };
    int items = 0, lines = 0, gap;

    for (unsigned item = ITEM_RESUME; item <= ITEM_QUIT; item++) {
        if (panel_offers(PAGE_FIRST, (PauseItem)item)) {
            items++;
            lines += (int)label_lines((PauseItem)item) - 1;
        }
    }
    gap = (ROOM - lines * LINE_DOWN - items * LETTER_DOTS) / (items - 1);
    return gap < LIST_APART ? gap : LIST_APART;
}

static Place list_place(PauseItem item)
{
    int gap = list_gap();
    Place place = { LIST_X, FIRST_Y, NAME_WIDE, (int)label_lines(item), 2, 0 };

    for (unsigned before = ITEM_RESUME; before < item; before++) {
        if (panel_offers(PAGE_FIRST, (PauseItem)before)) {
            place.y += ((int)label_lines((PauseItem)before) - 1) * LINE_DOWN + LETTER_DOTS + gap;
        }
    }
    place.high = (place.lines - 1) * LINE_DOWN + LETTER_DOTS + gap;
    return place;
}

static Place item_place(PauseItem item)
{
    if (item == ITEM_YES || item == ITEM_NO) {
        return (Place){
            SAVED_ANSWERS_X, item == ITEM_YES ? SAVED_YES_Y : SAVED_NO_Y, 4 * LETTER_DOTS, 1, LETTER_DOTS / 2,
            SAVED_NO_Y - SAVED_YES_Y
        };
    }
    if (is_of_display(item)) {
        int line = (int)item - ITEM_WINDOW;

        return (Place){ LIST_X, CHOICES_Y + line * CHOICES_DOWN, CHOICES_WIDE, 1, LETTER_DOTS, CHOICES_DOWN };
    }
    if (page_of(item) != NULL) {
        const ChoicePage *page = page_of(item);
        int line = (int)item - (int)page->first;

        return (Place){ LIST_X, page->y + line * page->down, CHOICES_WIDE, 1, (page->down - LETTER_DOTS) / 2, page->down };
    }
    if (!controls_can_change()) {
        return short_place(item);
    }
    if ((unsigned)item < ACTIONS) {
        return (Place){ ROWS_X, FIRST_Y + (int)item * ROW_DOWN, ROW_WIDE, 1, 2, ROW_DOWN };
    }
    return list_place(item);
}

/* The hand points at the middle of an item's lines. */
static int hand_line(PauseItem item)
{
    Place place = item_place(item);

    return place.y + (place.lines - 1) * LINE_DOWN / 2;
}

/* ---- going from one to the next ---- */

typedef struct Range { unsigned first, end; } Range;
static const Range rows_range = { 0, ACTIONS }, list_range = { ITEM_RESUME, ITEM_QUIT + 1 };
static const Range display_range = { ITEM_WINDOW, ITEM_BACK + 1 };
static const Range answers_range = { ITEM_YES, ITEM_NO + 1 };

static Range range_of(PauseItem item)
{
    const ChoicePage *page = page_of(item);

    if (page != NULL) {
        return (Range){ page->first, page->last + 1 };
    }
    return (unsigned)item < ACTIONS ? rows_range : item <= ITEM_QUIT ? list_range
         : is_of_display(item) ? display_range : answers_range;
}

static PauseItem next_in_list(PausePage page, PauseItem from, bool up)
{
    Range range = range_of(from);
    unsigned count = range.end - range.first, item = from;

    do {
        item = range.first + (item - range.first + (up ? count - 1 : 1)) % count;
    } while (item != from && !panel_offers(page, (PauseItem)item));
    return (PauseItem)item;
}

static PauseItem nearest_beside(PausePage page, PauseItem from)
{
    Range range = (unsigned)from < ACTIONS ? list_range : rows_range;
    PauseItem nearest = from;
    int line = hand_line(from), least = SCREEN_LINES;

    for (unsigned item = range.first; item < range.end && page == PAGE_FIRST; item++) {
        int away = panel_offers(page, (PauseItem)item) ? abs(hand_line((PauseItem)item) - line) : SCREEN_LINES;

        if (away < least) {
            least = away;
            nearest = (PauseItem)item;
        }
    }
    return nearest;
}

PauseItem panel_next(PausePage page, PauseItem from, u8 way)
{
    if (!panel_offers(page, from)) {
        return from;
    }
    return way & (PAUSE_UP | PAUSE_DOWN) ? next_in_list(page, from, way & PAUSE_UP) : nearest_beside(page, from);
}

/* Where the game's screen is in the window, and how large its dots are there, as in the picture (view.h): the 256 by
   224 of them fill a screen of 4 to 3. */
typedef struct Screen { float left, top, dot_wide, dot_high; } Screen;

static Screen find_screen(void)
{
    const float middle = 4.0f / 3.0f, dot_shape = middle * SCREEN_LINES / SCREEN_WIDTH;
    nshvc_display window = nshvc_display_info();
    float wide = (float)window.width, high = (float)window.height;
    Screen screen;

    if (wide >= high * middle) {
        screen.dot_high = high / SCREEN_LINES;
        screen.dot_wide = screen.dot_high * dot_shape;
    } else {
        screen.dot_wide = wide / SCREEN_WIDTH;
        screen.dot_high = screen.dot_wide / dot_shape;
    }
    screen.left = roundf((wide - screen.dot_wide * SCREEN_WIDTH) / 2);
    screen.top = roundf((high - screen.dot_high * SCREEN_LINES) / 2);
    return screen;
}

bool panel_dot_at(float x, float y, int *across, int *down)
{
    Screen screen = find_screen();

    if (screen.dot_wide <= 0 || screen.dot_high <= 0) {
        return false;
    }
    *across = (int)floorf((x - screen.left) / screen.dot_wide);
    *down = (int)floorf((y - screen.top) / screen.dot_high);
    return true;
}

PauseItem panel_item_at(PausePage page, float x, float y)
{
    int across, down;

    if (!panel_dot_at(x, y, &across, &down)) {
        return ITEM_NONE;
    }
    for (unsigned item = 0; item < ITEMS; item++) {
        Place place;

        if (!panel_offers(page, (PauseItem)item)) {
            continue;
        }
        place = item_place((PauseItem)item);
        if (across >= place.x - ART_HAND && across < place.x + place.wide && down >= place.y - place.above
            && down < place.y - place.above + place.high) {
            return (PauseItem)item;
        }
    }
    return ITEM_NONE;
}

/* ---- drawing ---- */

enum { KEY_TEXT = 32 };

static bool is_plain(const char *text)
{
    while (*text > 0 && *text < 0x7F) {
        text++;
    }
    return *text == '\0';
}

/* The whole name of the key or the button. One that the game has no letters for goes by its number. */
static void key_name(Action action, char text[KEY_TEXT])
{
    controls_name(action, text, KEY_TEXT);
    if (is_plain(text) && art_has_letters(text)) {
        return;
    }
    if (controls_controller() == NO_CONTROLLER) {
        snprintf(text, KEY_TEXT, "Key %u", (unsigned)bindings.keys[action]);
    } else {
        unsigned number = 1;

        while (bindings.controls[action] >> number != 0) {
            number++;
        }
        snprintf(text, KEY_TEXT, "No. %u", number);
    }
}

/* A name for the row. In one that is too long the words that every button has are left out, "A" for "A Button" and "Up"
   for "D-pad Up", and "Left" and "Right" before another word are a letter. What is still too long ends with a dot. The
   line at the foot has the whole name. */
static void shorten(char text[KEY_TEXT])
{
    static const struct { const char *begins, *as; } shorter[] = {
        { "Button ", "No. " }, { "D-pad ", "" }, { "D-Pad ", "" }, { "DPad ", "" }, { "Direction Pad ", "" },
        { "Directional Pad ", "" }, { "Left ", "L " }, { "Right ", "R " }
    };
    static const char last_word[] = " Button";
    char whole[KEY_TEXT];
    size_t letters = strlen(text), last = sizeof last_word - 1;

    if (letters > KEY_LETTERS && strcmp(text + letters - last, last_word) == 0) {
        letters -= last;
        text[letters] = '\0';
    }
    for (unsigned n = 0; n < COUNT(shorter) && strlen(text) > KEY_LETTERS; n++) {
        size_t begins = strlen(shorter[n].begins);

        if (strncmp(text, shorter[n].begins, begins) == 0) {
            memcpy(whole, text, sizeof whole);
            snprintf(text, KEY_TEXT, "%s%s", shorter[n].as, whole + begins);
        }
    }
    if (strlen(text) > KEY_LETTERS) {
        text[KEY_LETTERS - 1] = '.';
        text[KEY_LETTERS] = '\0';
    }
}

static void draw_row(ArtScreen *screen, Action action, const PauseShows *shows)
{
    Place place = item_place((PauseItem)action);
    char key[KEY_TEXT];

    key_name(action, key);
    shorten(key);
    if (shows->asks_for_key && shows->chosen == (PauseItem)action) {
        snprintf(key, sizeof key, "...");
    }
    art_text(screen, place.x, place.y, in_words(&item_words[action].label[0]), COLOUR_WHITE);
    art_text(screen, KEY_X, place.y, key, COLOUR_WHITE);
}

/* Of two things to choose from the one in force is white and the other dim, as in the game's settings. */
static PauseColour label_colour(PauseItem item, unsigned line)
{
    if (is_choice(item)) {
        return line == in_force(item) ? COLOUR_WHITE : COLOUR_DIM;
    }
    return (item == ITEM_SAVE && arena_on()) || (item == ITEM_LOAD && !quick_save_can_load(FILE_QUICK))
         || (item == ITEM_BESTIARY && bestiary_list() == 0) || (item == ITEM_LOAD_AUTO && !quick_save_can_load(FILE_AUTO)) || (item == ITEM_SIZE && !display_has_sizes())
         ? COLOUR_DIM : COLOUR_WHITE;
}

/* The second line of a label is below the first, or behind it where there is room. */
static void draw_item(ArtScreen *screen, PauseItem item, const PauseShows *shows)
{
    Place place = item_place(item);
    int x = place.x, y = place.y;

    if (shows->asks_again == item) {
        art_text(screen, x, y, in_words(&text_really), COLOUR_WHITE);
        return;
    }
    for (unsigned line = 0; line < label_lines(item); line++) {
        const char *text = in_words(&item_words[item].label[line]);

        art_text(screen, x, y, text, label_colour(item, line));
        if (place.lines > 1) {
            y += LINE_DOWN;
        } else {
            x += (int)(art_letters(text) + 1) * LETTER_DOTS;
        }
    }
}

/* What the item is that the hand is on, and how it stands, as the settings say it: the name in white, the rest in
   yellow. In Japanese they have both in white. */
static void draw_foot(ArtScreen *screen, const PauseShows *shows)
{
    enum { APART = 8 };
    const char *says = in_words(&item_words[shows->chosen].says);
    char key[KEY_TEXT] = "";
    const char *stands = key;
    int x;

    if (shows->asks_for_key) {
        says = in_words(settings_has_window() ? &text_press : &text_press_button);
    } else if (shows->says != SAYS_NOTHING) {
        says = in_words(&words[shows->says]);
    } else if (shows->asks_again != ITEM_NONE) {
        says = in_words(&text_once_more);
    } else if ((unsigned)shows->chosen < ACTIONS) {
        key_name((Action)shows->chosen, key);
    } else if (shows->chosen == ITEM_FAST) {
        key_name(ACTION_FAST, key);
    } else if (shows->chosen == ITEM_CINEMATIC) {
        stands = movie_quality() == MOVIE_HIGH ? VER("High", "こうがしつ") :
                 movie_quality() == MOVIE_MEDIUM ? VER("Medium", "ふつう") : VER("Original", "オリジナル");
    } else if (is_autosave(shows->chosen) && shows->chosen != ITEM_FIRST_AUTO) {
        says = in_words(&text_older);
    } else if (is_choice(shows->chosen)) {
        stands = in_words(&item_words[shows->chosen].label[in_force(shows->chosen)]);
    }
    art_window(screen, &foot_box, game.settings.window_design);
    x = art_text_large(screen, FOOT_X, FOOT_Y, says, COLOUR_LARGE);
    art_text_large(screen, x + APART, FOOT_Y, stands, VER(COLOUR_YELLOW, COLOUR_LARGE));
}

static void draw_first_page(ArtScreen *screen, const PauseShows *shows)
{
    if (controls_can_change()) {
        art_window(screen, &list_box, game.settings.window_design);
        art_window(screen, &rows_box, game.settings.window_design);
        for (unsigned action = 0; action < ACTIONS; action++) {
            draw_row(screen, (Action)action, shows);
        }
    } else {
        ArtBox box = short_box();

        art_window(screen, &box, game.settings.window_design);
    }
    for (unsigned item = ITEM_RESUME; item <= ITEM_QUIT; item++) {
        if (panel_offers(PAGE_FIRST, (PauseItem)item)) {
            draw_item(screen, (PauseItem)item, shows);
        }
    }
    draw_foot(screen, shows);
}

static const char *option_words(PauseItem item, char *text, size_t size)
{
    enum { SLOWEST = 2 };
    PlayOption option;
    unsigned chosen;

    if (!panel_option(item, &option)) {
        return "";
    }
    chosen = play_option(option);
    switch (option) {
    case PLAY_FAST:
        return in_words(&fast_words[chosen]);
    case PLAY_FAST_SPEED:
        snprintf(text, size, "%ux", SLOWEST + chosen);
        return text;
    case PLAY_ENEMIES:
        return in_words(&enemies_words[chosen]);
    case PLAY_EXPERIENCE:
    case PLAY_MONEY:
        snprintf(text, size, "%u%%", play_reward_percent(option));
        return text;
    case PLAY_MUSIC:
    case PLAY_EFFECTS:
    case PLAY_MOVIES:
        snprintf(text, size, "%u%%", chosen * 100 / PLAY_LOUDEST);
        return text;
    case PLAY_MUTE_AWAY:
        return in_words(&away_words[chosen]);
    default:
        return in_words(&switch_words[chosen]);
    }
}

/* What is chosen of an item with a line of its own. */
static const char *choice_of(PauseItem item, char *text, size_t size)
{
    int wide, high;

    switch (item) {
    case ITEM_WINDOW:
        return in_words(&screen_words[settings_full_screen()]);
    case ITEM_SIZE:
        display_size(&wide, &high);
        snprintf(text, size, "%dx%d", wide, high);
        return text;
    case ITEM_RATE:
        return in_words(&rate_words[display_per_update()]);
    case ITEM_FILTER:
        return in_words(&filter_words[display_filter()]);
    default:
        return option_words(item, text, size);
    }
}

/* The time played, and which chapter it was. */
static void draw_autosave(ArtScreen *screen, PauseItem item)
{
    enum { CHAPTER_X = 72, HIGHER = 2, MOST_HOURS = 99, MOST_MINUTES = 59 };
    const Game *saved = quick_save_game(autosave_of(item));
    bool over = saved->time.past_hundred_hours;
    Place place = item_place(item);
    char text[KEY_TEXT];

    snprintf(text, sizeof text, "%2u:%02u", over ? MOST_HOURS : saved->time.hour_tens * 10u + saved->time.hour_ones,
             over ? MOST_MINUTES : saved->time.minute_tens * 10u + saved->time.minute_ones);
    art_text(screen, place.x, place.y, text, COLOUR_WHITE);
    art_story_name(screen, CHAPTER_X, place.y - HIGHER, saved_chapter(saved));
}

static void draw_choices(ArtScreen *screen, const PauseShows *shows)
{
    char text[KEY_TEXT];

    art_window(screen, &choices_box, game.settings.window_design);
    for (unsigned item = ITEM_WINDOW; item <= ITEM_AUTOS_BACK; item++) {
        if (!panel_offers(shows->page, (PauseItem)item)) {
            continue;
        }
        if (is_autosave((PauseItem)item)) {
            draw_autosave(screen, (PauseItem)item);
        } else {
            draw_item(screen, (PauseItem)item, shows);
            art_text(screen, VALUE_X, item_place((PauseItem)item).y, choice_of((PauseItem)item, text, sizeof text),
                     label_colour((PauseItem)item, 0));
        }
    }
    draw_foot(screen, shows);
}

static void draw_screen(ArtScreen *screen, const PauseShows *shows)
{
    art_clear(screen);
    if (shows->page == PAGE_FIRST) {
        draw_first_page(screen, shows);
    } else if (shows->page == PAGE_BESTIARY) {
        beasts_draw(screen, shows->beast);
    } else if (shows->page != PAGE_SAVE && shows->page != PAGE_LOAD && shows->page != PAGE_SAVED) {
        draw_choices(screen, shows);
    } else {
        saved_draw(screen, quick_save_game(shows->file), shows->page);
    }
    if (panel_offers(shows->page, shows->chosen)) {
        art_hand(screen, item_place(shows->chosen).x, hand_line(shows->chosen));
    }
}

/* ---- over the picture ---- */

enum { OVERLAY = 1 };                   /* the one before is the picture's (video/picture_lines.h) */
static nshvc_image image;               /* a pixel to each of the window's; what is not used is see-through */
static u32 image_wide, image_high;
static u32 *pixels;
static ArtScreen shown;                 /* what the image holds, */
static Screen shown_at;                 /* and how large */

/* An image at least so large. A larger one is made in steps, so that a window drawn larger does not need many. */
static bool image_fits(u32 wide, u32 high)
{
    enum { STEP = 512 };

    if (wide > image_wide || high > image_high) {
        u32 new_wide = (wide > image_wide ? wide : image_wide) + STEP - 1;
        u32 new_high = (high > image_high ? high : image_high) + STEP - 1;
        nshvc_image larger;

        new_wide -= new_wide % STEP;
        new_high -= new_high % STEP;
        larger = nshvc_image_create(new_wide, new_high, NSHVC_IMAGE_RGBA);
        if (larger.id == 0) {
            return false;
        }
        free(pixels);
        pixels = calloc((size_t)new_wide * new_high, sizeof *pixels);
        image = larger;
        image_wide = pixels != NULL ? new_wide : 0;
        image_high = pixels != NULL ? new_high : 0;
        shown_at = (Screen){ 0 };       /* it holds nothing yet */
    }
    return pixels != NULL;
}

/* Every pixel is the dot it lies in, with nothing mixed in between. */
static void enlarge(const ArtScreen *screen, const Screen *at, u32 wide, u32 high)
{
    memset(pixels, 0, (size_t)image_wide * image_high * sizeof *pixels);
    for (u32 y = 0; y < high; y++) {
        u32 *line = &pixels[(size_t)y * image_wide];
        unsigned row = (unsigned)(((float)y + 0.5f) / at->dot_high);

        for (u32 x = 0; x < wide; x++) {
            unsigned column = (unsigned)(((float)x + 0.5f) / at->dot_wide);

            if (row < SCREEN_LINES && column < SCREEN_WIDTH) {
                line[x] = screen->dots[row][column];
            }
        }
    }
    nshvc_image_write(image, pixels);
}

void panel_put(const ArtScreen *drawn)
{
    Screen at = find_screen();
    u32 wide = (u32)ceilf(at.dot_wide * SCREEN_WIDTH), high = (u32)ceilf(at.dot_high * SCREEN_LINES);

    if (wide == 0 || high == 0 || !image_fits(wide, high)) {
        return;
    }
    if (memcmp(drawn, &shown, sizeof shown) != 0 || memcmp(&at, &shown_at, sizeof at) != 0) {
        enlarge(drawn, &at, wide, high);
        shown = *drawn;
        shown_at = at;
    }
    nshvc_overlay_set(OVERLAY, image,
                      (const float[]){ at.left, at.top, at.left + (float)image_wide, at.top, at.left,
                                       at.top + (float)image_high }, 1);
}

void panel_show(const PauseShows *shows)
{
    static ArtScreen drawn;
    /* The language chosen here is seen here at once; the game behind may take a moment. */
    bool before = language_show(settings_japanese());

    draw_screen(&drawn, shows);
    (void)language_show(before);
    panel_put(&drawn);
}

void panel_hide(void)
{
    nshvc_overlay_set(OVERLAY, (nshvc_image){ 0 }, NULL, 0);
}
