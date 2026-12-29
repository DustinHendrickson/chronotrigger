/* pause.c: the pause screen: when it opens and closes, moving about on it, and what choosing does (pause.h). */
#include "arena/arena.h"
#include "battle/bestiary.h"
#include "data/own_files.h"
#include "input/controls.h"
#include "input/rumble.h"
#include "input/touch.h"
#include "movie/movie.h"
#include "pause/pause.h"
#include "pause/pause_bestiary.h"
#include "pause/pause_panel.h"
#include "sound/sound.h"
#include "system/display.h"
#include "system/language.h"
#include "system/play_options.h"
#include "system/quick_save.h"
#include "system/settings.h"
#include "system/system.h"

static bool open;
static bool drawn;                      /* it is over the picture */
static PauseShows shows;
static u8 held_before;                  /* PAUSE_ bits at the last update */
static bool mouse_before;
static u8 moves_wait;                   /* updates until a held direction moves on again */

/* ---- opening and closing ---- */

static bool mouse_held(const nshvc_input *input)
{
    return (input->pointer.buttons & 1) != 0;
}

/* A movie has the game's sound held for itself, so that it stays held when the pause is over (movie/movie.h). */
static void hold_sound(bool hold)
{
    SoundSendDirect(SOUND_PAUSE, hold || movie_shows(), 0, 0);
}

/* On a phone the controls come and go with a controller. What was chosen or asked for may be gone with them. */
static void follow_controllers(void)
{
    if (shows.page == PAGE_FIRST && !panel_offers(PAGE_FIRST, shows.chosen)) {
        shows.chosen = ITEM_RESUME;
        shows.asks_for_key = false;
    }
}

static void open_screen(const nshvc_input *input)
{
    open = true;
    shows = (PauseShows){ .chosen = ITEM_RESUME, .asks_again = ITEM_NONE };
    held_before = controls_screen_held();
    mouse_before = mouse_held(input);
    hold_sound(true);
}

/* What the player still holds is not for the game. */
static void close_screen(void)
{
    open = false;
    controls_let_go();
    hold_sound(false);
}

/* ---- moving ---- */

/* The directions that move the choice in this update: new ones at once, a held one again and again. */
static u8 moves_of(u8 held, u8 pressed)
{
    enum { FIRST_WAIT = 24, NEXT_WAIT = 6 };

    if ((pressed & PAUSE_DIRECTIONS) != 0) {
        moves_wait = FIRST_WAIT;
        return pressed & PAUSE_DIRECTIONS;
    }
    if ((held & PAUSE_DIRECTIONS) != 0) {
        moves_wait--;
        if (moves_wait == 0) {
            moves_wait = NEXT_WAIT;
            return held & PAUSE_DIRECTIONS;
        }
    }
    return 0;
}

/* An option is changed by left and right too. Those that go from little to much stop at either end. */
static bool change_option(int way, bool chosen)
{
    PlayOption option;

    if (!panel_option(shows.chosen, &option)) {
        return false;
    }
    play_option_step(option, way, chosen);
    if (option == PLAY_EFFECTS) {
        enum { HAND_EFFECT = 0 };

        SoundSendDirect(SOUND_EFFECT, HAND_EFFECT, SOUND_MIDDLE, 0);    /* so that it is heard how loud they are */
    }
    if (option == PLAY_RUMBLE) {
        rumble_try();
    }
    return true;
}

static void move(u8 moves)
{
    if (moves == 0) {
        return;
    }
    shows.asks_again = ITEM_NONE;
    shows.says = SAYS_NOTHING;
    if ((moves & (PAUSE_LEFT | PAUSE_RIGHT)) != 0 && change_option(moves & PAUSE_LEFT ? -1 : 1, false)) {
        return;
    }
    shows.chosen = panel_next(shows.page, shows.chosen, moves);
}

/* ---- choosing ---- */

/* What cannot be undone asks to be chosen twice. */
static bool chosen_twice(PauseItem item)
{
    bool twice = shows.asks_again == item;

    shows.asks_again = item;
    return twice;
}

/* The controls have changed: what is held now may mean something else, and is not pressed anew by that. */
static void controls_changed(void)
{
    held_before = controls_screen_held();
    settings_save();
}

/* On the sound's page the song goes on, so that it is heard how loud it is. */
static void go_to(PausePage page, PauseItem chosen)
{
    if ((page == PAGE_SOUND) != (shows.page == PAGE_SOUND)) {
        hold_sound(page != PAGE_SOUND);
    }
    shows.page = page;
    shows.chosen = chosen;
}

static void make_quick_save(void)
{
    if (quick_save_make()) {
        go_to(PAGE_SAVED, ITEM_NONE);
    } else {
        go_to(PAGE_FIRST, ITEM_SAVE);
        shows.says = SAYS_NOT_WRITTEN;
    }
}

/* Over an older one only when that has been shown and asked about. */
static void ask_to_save(void)
{
    shows.file = FILE_QUICK;
    if (arena_on()) {
        shows.says = SAYS_IN_ARENA;
    } else if (quick_save_game(FILE_QUICK) != NULL) {
        go_to(PAGE_SAVE, ITEM_YES);
    } else {
        make_quick_save();
    }
}

static void ask_to_load(QuickFile file)
{
    if (quick_save_can_load(file)) {
        shows.file = file;
        go_to(PAGE_LOAD, ITEM_YES);
    } else if (quick_save_game(file) != NULL) {
        shows.says = SAYS_OTHER_VERSION;
    } else {
        shows.says = SAYS_NO_QUICK_SAVE;
    }
}

static void show_autosaves(void)
{
    if (quick_save_game(FILE_AUTO) != NULL) {
        go_to(PAGE_AUTOS, ITEM_FIRST_AUTO);
    } else {
        shows.says = SAYS_NO_AUTOSAVE;
    }
}

static void show_beasts(void)
{
    if (bestiary_list() != 0) {
        shows.beast = 0;
        go_to(PAGE_BESTIARY, ITEM_NONE);
    } else {
        shows.says = SAYS_NO_BEASTS;
    }
}

/* Back to where the file was chosen that was asked about. */
static void leave_question(void)
{
    if (shows.file == FILE_QUICK) {
        go_to(PAGE_FIRST, ITEM_LOAD);
    } else {
        go_to(PAGE_AUTOS, (PauseItem)(ITEM_FIRST_AUTO + shows.file - FILE_AUTO));
    }
}

/* From another page back to where the screen was. */
static void leave_page(void)
{
    static const PauseItem from[] = {
        [PAGE_FIRST] = ITEM_RESUME, [PAGE_SAVE] = ITEM_SAVE, [PAGE_SAVED] = ITEM_RESUME, [PAGE_DISPLAY] = ITEM_DISPLAY,
        [PAGE_PLAY] = ITEM_PLAY, [PAGE_SOUND] = ITEM_SOUND, [PAGE_AUTOS] = ITEM_LOAD_AUTO,
        [PAGE_BESTIARY] = ITEM_BESTIARY
    };

    if (shows.page == PAGE_LOAD) {
        leave_question();
    } else if (shows.page == PAGE_DIFFICULTY) {
        go_to(PAGE_PLAY, ITEM_DIFFICULTY);
    } else {
        go_to(PAGE_FIRST, from[shows.page]);
    }
}

/* It is loaded while the sound still stands, which then goes on with the one that was loaded. A quick save made in
   a movie comes back into it. */
static void answer_yes(void)
{
    if (shows.page == PAGE_SAVE) {
        make_quick_save();
    } else if (quick_save_load(shows.file)) {
        close_screen();
    } else {
        leave_question();
        shows.says = SAYS_NOT_LOADED;
    }
}

static void choose(PauseItem item)
{
    shows.chosen = item;
    shows.says = SAYS_NOTHING;
    if (item != ITEM_TITLE && item != ITEM_QUIT) {
        shows.asks_again = ITEM_NONE;
    }
    switch (item) {
    case ITEM_RESUME:
        close_screen();
        break;
    case ITEM_DEFAULTS:
        controls_defaults();
        controls_changed();
        break;
    case ITEM_SAVE:
        ask_to_save();
        break;
    case ITEM_LOAD:
        ask_to_load(FILE_QUICK);
        break;
    case ITEM_LOAD_AUTO:
        show_autosaves();
        break;
    case ITEM_BESTIARY:
        show_beasts();
        break;
    case ITEM_PLAY:
        go_to(PAGE_PLAY, ITEM_AUTOSAVE);
        break;
    case ITEM_DIFFICULTY:
        go_to(PAGE_DIFFICULTY, ITEM_ENEMIES);
        break;
    case ITEM_SOUND:
        go_to(PAGE_SOUND, ITEM_MUSIC);
        break;
    case ITEM_YES:
        answer_yes();
        break;
    case ITEM_NO:
    case ITEM_BACK:
    case ITEM_PLAY_BACK:
    case ITEM_DIFFICULTY_BACK:
    case ITEM_SOUND_BACK:
    case ITEM_AUTOS_BACK:
        leave_page();
        break;
    case ITEM_DISPLAY:
        go_to(PAGE_DISPLAY, settings_has_window() ? ITEM_WINDOW : ITEM_RATE);
        break;
    case ITEM_WINDOW:
        settings_switch_full_screen();
        break;
    case ITEM_SIZE:
        if (display_has_sizes()) {
            display_next_size();
        } else {
            shows.says = SAYS_ONLY_WINDOW;
        }
        break;
    case ITEM_RATE:
        display_switch_per_update();
        break;
    case ITEM_FILTER:
        display_next_filter();
        break;
    case ITEM_LANGUAGE:
        language_choose_next();
        break;
    case ITEM_CINEMATIC:
        movie_quality_cycle();
        break;
    case ITEM_FILES:
        shows.says = own_files_ask() ? SAYS_NEXT_START : SAYS_NOT_WRITTEN;
        break;
    case ITEM_TITLE:
        if (chosen_twice(item)) {
            close_screen();
            system_restart();
        }
        break;
    case ITEM_QUIT:
        if (chosen_twice(item)) {
            nshvc_quit();
        }
        break;
    default:
        if ((unsigned)item < ACTIONS) {
            shows.asks_for_key = true;
        } else if (item >= ITEM_FIRST_AUTO && item < ITEM_AUTOS_BACK) {
            ask_to_load((QuickFile)(FILE_AUTO + item - ITEM_FIRST_AUTO));
        } else {
            (void)change_option(1, true);
        }
        break;
    }
}

/* The chosen row waits: the next key or button is its own from now on. */
static void wait_for_key(bool clicked)
{
    u8 key;
    u16 control;

    if (clicked || controls_escape_pressed()) {
        shows.asks_for_key = false;
    } else if (controls_caught(&key, &control)) {
        if (key != 0) {
            controls_bind_key((Action)shows.chosen, key);
        } else {
            controls_bind_control((Action)shows.chosen, control);
        }
        shows.asks_for_key = false;
        controls_changed();
    }
}

/* On the enemies' page a name is chosen by touching it, and anything else that is touched leads back. */
static void run_beasts(u8 moves, bool clicked, float x, float y)
{
    int across, down, touched = -1;

    if (clicked && panel_dot_at(x, y, &across, &down)) {
        touched = beasts_at(shows.beast, across, down);
    }
    if (touched >= 0) {
        shows.beast = (unsigned)touched;
    } else if (clicked) {
        leave_page();
    } else {
        shows.beast = beasts_next(shows.beast, moves);
    }
}

/* ---- each update ---- */

static void run_screen(const nshvc_input *input)
{
    u8 held = controls_screen_held(), pressed = held & (u8)~held_before;
    bool clicked = mouse_held(input) && !mouse_before;
    float x = input->pointer.x, y = input->pointer.y;

    held_before = held;
    mouse_before = mouse_held(input);
    follow_controllers();
    if (!clicked) {
        clicked = touch_tapped(&x, &y);
    }
    if (shows.asks_for_key) {
        wait_for_key(clicked);
        return;
    }
    if (shows.page == PAGE_SAVED) {
        if (clicked || (pressed & (PAUSE_CHOOSE | PAUSE_BACK))) {
            leave_page();
        }
        return;
    }
    if (shows.page == PAGE_BESTIARY && !(pressed & PAUSE_BACK)) {
        run_beasts(moves_of(held, pressed), clicked, x, y);
        return;
    }
    if (clicked) {
        PauseItem item = panel_item_at(shows.page, x, y);

        if (item != ITEM_NONE) {
            choose(item);
        }
        return;
    }
    if (pressed & PAUSE_BACK) {
        if (shows.page != PAGE_FIRST) {
            leave_page();
        } else if (shows.asks_again != ITEM_NONE) {
            shows.asks_again = ITEM_NONE;
        } else {
            close_screen();
        }
        return;
    }
    move(moves_of(held, pressed));
    if (pressed & PAUSE_CHOOSE) {
        choose(shows.chosen);
    }
}

bool pause_update(const nshvc_input *input)
{
    if (open) {
        run_screen(input);
    } else if (controls_pause_pressed()) {
        open_screen(input);
    }
    return open;
}

bool pause_is_up(void)
{
    return open;
}

void pause_draw(void)
{
    bool arena = !open && arena_shows();

    if (open) {
        panel_show(&shows);
    } else if (arena) {
        arena_draw();
    } else if (drawn) {
        panel_hide();
    }
    drawn = open || arena;
}
