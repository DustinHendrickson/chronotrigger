/* choose_file.c: the screen at the start of the game: choosing a saved game or a new one, a new game with a finished
   game's things, the arena and the rift (arena/arena.h, rift/rift.h), and deleting a saved game. */
#include "arena/arena.h"
#include "menu/menu_saves.h"
#include "rift/rift.h"
#include "sound/sound.h"

enum { STEP_CHOOSE = 1, STEP_FINISHED, STEP_DELETE };
enum { CHOICES_DOWN = FILES_NEW_GAME + 1 };     /* one below the other: the three games, and the new one above them */

/* What changes from line to line: as the screen opens, after a question, and while one is open. */
enum { LINES_OPEN = 0x1B, LINES_CHOOSE = 0x5B, LINES_QUESTION = 0x7F };

bool new_game_allowed, finished_game_asked;

/* ---- what can be chosen ---- */

static bool game_there(void)
{
    return save_places_used[0] || save_places_used[1] || save_places_used[2];
}

/* A new game with a finished game's things is a choice beside the new game, and so are the arena and the rift,
   which are always there. */
static bool new_game_plus_there(void)
{
    return saved_new_game_plus && game_there();
}

static bool can_be_chosen(u8 place)
{
    return place < SAVED_PLACES ? save_places_used[place] : place == FILES_NEW_GAME && new_game_allowed;
}

/* The hand has gone to something: if that cannot be chosen it goes on the same way, to the next that can. */
static void go_on_to_choice(void)
{
    u8 step = (pressed_directions & PRESSED_UP) != 0 ? CHOICES_DOWN - 1 : 1;

    for (unsigned n = 0; n < CHOICES_DOWN && !can_be_chosen(menu_cursor); n++) {
        menu_cursor = (menu_cursor + step) % CHOICES_DOWN;
    }
}

/* Which of the new games the hand means goes by where it stands, and stays so while it is at a saved one. */
typedef struct NewGameWord { u8 column, width, text_column, hand_x; } NewGameWord;     /* its window, in cells */
static const NewGameWord three_words[] = { { 2, 11, 4, 0x08 }, { 13, 9, 15, 0x60 }, { 22, 8, 24, 0xA8 } };
static const NewGameWord four_words[] = { { 2, 10, 3, 0x08 }, { 12, 5, 13, 0x58 }, { 17, 7, 18, 0x80 }, { 24, 6, 25, 0xB8 } };

unsigned new_game_words(void)
{
    return new_game_plus_there() ? COUNT(four_words) : COUNT(three_words);
}

static const NewGameWord *word_of(unsigned word)
{
    return new_game_plus_there() ? &four_words[word] : &three_words[word];
}

unsigned new_game_word(void)
{
    unsigned word = new_game_words() - 1;

    while (word > 0 && hand_places[FILES_NEW_GAME].x != word_of(word)->hand_x) {
        word--;
    }
    return word;
}

unsigned new_game_word_at(int x)
{
    enum { CELL = 8 };
    unsigned word = new_game_words() - 1;

    while (word > 0 && x < word_of(word)->column * CELL) {
        word--;
    }
    return word;
}

static bool means_arena(void)
{
    return new_game_word() == new_game_words() - 2;
}

static bool means_rift(void)
{
    return new_game_word() == new_game_words() - 1;
}

static bool means_new_game_plus(void)
{
    return new_game_plus_there() && new_game_word() == 1;
}

static bool change_new_game(void)
{
    unsigned words = new_game_words(), step = (pressed_directions & PRESSED_LEFT) != 0 ? words - 1 : 1;

    if (cursor_before != FILES_NEW_GAME || menu_cursor != FILES_NEW_GAME
        || (pressed_directions & (PRESSED_LEFT | PRESSED_RIGHT)) == 0) {
        return false;
    }
    hand_places[FILES_NEW_GAME].x = word_of((new_game_word() + step) % words)->hand_x;
    return true;
}

/* ---- the screen ---- */

/* What the choice under the hand holds, and the mark at it. */
static void show_choice(void)
{
    save_place = menu_cursor < SAVED_PLACES ? menu_cursor : SAVED_PLACES;
    save_cursor = (save_place + 1) % CHOICES_DOWN;      /* the new game's window lies above the others */
    MenuSaveMarkSlot();
    MenuSaveShowPlace();
}

/*
 * @routine C2:E743 MenuFileShow
 * WHAT IT DOES: Keeps the hand on what can be chosen, and shows what that holds when the hand has come to another one.
 * Left and right change between the new game, the one with a finished game's things, the arena and the rift.
 */
static void MenuFileShow(void)
{
    go_on_to_choice();
    if (menu_cursor != cursor_before) {
        MenuCursorSound();
        show_choice();
    } else if (change_new_game()) {
        MenuCursorSound();
    }
}

static void write_word(unsigned word, const u8 *letters, unsigned count)
{
    enum { ROW = 1 };

    for (unsigned n = 0; n < count; n++) {
        menu_cells[menu_at(LAYER_3, word_of(word)->text_column + (int)n, ROW)] =
            menu_letter_cell(letters[n], letter_look);
    }
}

/* The windows and texts for a new game of each kind there is. The list has one window for all, and its text. */
static void draw_new_game(void)
{
    enum { WINDOW_ROW = 33, WINDOW_ROWS = 4, TITLE_CELLS = 2 * MENU_ROW };
    static const u8 new_game[] = { 0xAD, 0xBE, 0xD0, 0xEF, 0xA6, 0xBA, 0xC6, 0xBE };
    static const u8 new_game_plus[] = { 0xAD, 0xA6, 0xEC };     /* NG+ */
    static const u8 arena[] = { 0xA0, 0xCB, 0xBE, 0xC7, 0xBA };
    static const u8 rift_word[] = { 0xB1, 0xC2, 0xBF, 0xCD };
    u8 look = letter_look;

    MenuCommandsRun(LIST_FILES);
    MenuFill(menu_at(LAYER_3, 0, 0), TITLE_CELLS, menu_cell(0, 0));
    for (unsigned word = 0; word < new_game_words(); word++) {
        MenuWindow(menu_at(LAYER_2, word_of(word)->column, WINDOW_ROW), word_of(word)->width, WINDOW_ROWS,
                   DESIGN_OF_MENUS, LOOK_PAGE);
    }
    letter_look = LOOK_IN_FRONT;
    write_word(0, new_game, COUNT(new_game));
    if (new_game_plus_there()) {
        write_word(1, new_game_plus, COUNT(new_game_plus));
    }
    write_word(new_game_words() - 2, arena, COUNT(arena));
    write_word(new_game_words() - 1, rift_word, COUNT(rift_word));
    letter_look = look;
    hand_places[FILES_NEW_GAME].x = word_of(0)->hand_x;
}

/*
 * @routine C2:E7C3 MenuFileDraw
 * WHAT IT DOES: Draws the screen for choosing a game. The hand is on the one saved last, or on the new game if there is
 * none. The second choice beside the new game is there once a game has been finished.
 */
static void MenuFileDraw(void)
{
    enum { CHOICE_COLOURS = 2 * 16, OF_SAVING = 5, COLOURS = 8, FILES_COLOURS = 7 * 16, ALL_COLOURS = 16 };

    letter_look = 0;
    MenuCommandsRun(LIST_SLOTS);
    MenuSlotsDraw();
    draw_new_game();
    menu_lines_on = LINES_OPEN;
    MenuColours(CHOICE_COLOURS, menu_choice_colours[OF_SAVING], COLOURS);
    MenuColours(FILES_COLOURS, menu_files_colours, ALL_COLOURS);

    menu_cursor = !game_there() ? FILES_NEW_GAME : last_saved_place < SAVED_PLACES ? last_saved_place : 0;
    pressed_directions = 0;
    go_on_to_choice();
    show_choice();
    MenuShow(SHOW_LAYER_1);
    MenuShow(SHOW_LAYER_2);
    MenuShow(SHOW_LAYER_3);
}

/*
 * @routine C2:E613 MenuFileStart
 * WHAT IT DOES: The choice of a game opens.
 */
Flow MenuFileStart(void)
{
    MenuFileDraw();
    menu_step++;
    MenuStartFadeIn();
    return FLOW_DONE;
}

/* ---- the game begins ---- */

/*
 * @routine C2:E694 MenuFileBegin
 * WHAT IT DOES: Gets the game going that was loaded or made: the sound program is told whether the player wants stereo.
 * What is left then is to leave the menus.
 */
static void MenuFileBegin(void)
{
    SoundRequest(SOUND_MONO, game.settings.mono, 0, 0);
    game.number_begun = menu_frame_count;
}

/*
 * @routine C2:E683 MenuFileBeginNew
 * WHAT IT DOES: Begins a new game. The save screen will offer it the first place without a game, or the first of all.
 */
static void MenuFileBeginNew(void)
{
    last_saved_place = 0;
    for (u8 place = SAVED_PLACES; place-- > 0;) {
        if (!save_places_used[place]) {
            last_saved_place = place;
        }
    }
    MenuFileBegin();
}

/* ---- the question which finished game ---- */

/*
 * @routine C2:E841 MenuFileAskFinished
 * WHAT IT DOES: Writes the question with which game's things the new game is to begin.
 */
static void MenuFileAskFinished(void)
{
    enum { COLUMN = 4, ROW = 19, LINES = 2, FIRST_LINE_TILES = 8, SECOND_LINE_TILES = 9 };
    const u8 look = LOOK_IN_FRONT | 4 * LOOK_FIRST_PALETTE;

    finished_game_asked = true;
    if (JP) {
        MenuCommandsRun(LIST_FILES_WHICH);
    } else {
        (void)MenuTextDraw(&menu_front_tiles, FRONT_NOTICE, LINES, &menu_notices, NOTICE_WHICH_FILE);
        (void)MenuTextTilesPlace(menu_at(LAYER_3, COLUMN, ROW), FRONT_NOTICE, FIRST_LINE_TILES, look);
        /* the second line's first tile is its margin */
        (void)MenuTextTilesPlace(menu_at(LAYER_3, COLUMN, ROW + LINES), FRONT_NOTICE + HELP_TILES + 1,
                                 SECOND_LINE_TILES, look);
    }
    MenuShow(SHOW_LAYER_3_SCREEN);
}

static void take_question_away(void)
{
    enum { ROW = 19, ROWS = 4 };

    finished_game_asked = false;
    MenuFillBox(menu_at(LAYER_3, 0, ROW), MENU_ROW, ROWS, menu_cell(0, 0));
    MenuShow(SHOW_LAYER_3_SCREEN);
}

/* ---- deleting ---- */

/*
 * @routine C2:E891 MenuFileDeleteAsk
 * WHAT IT DOES: Shows the question whether the saved game under the hand is to be deleted.
 */
static void MenuFileDeleteAsk(void)
{
    MenuCursorSound();
    menu_question_open = true;
    menu_step = STEP_DELETE;
    menu_cursor = FILES_YES;
    menu_lines_on = LINES_QUESTION;
    MenuCommandsRun(LIST_FILE_DELETE);
    MenuShow(SHOW_LAYER_1_LOWER);
    MenuShow(SHOW_LAYER_2_SCREEN);
}

/*
 * @routine C2:E8B7 MenuFileDelete
 * WHAT IT DOES: Deletes a saved game: its place is drawn as an empty one, in a plain window. Without any game left the
 * choice of a finished game's things goes away too.
 */
static void MenuFileDelete(void)
{
    MenuSaveDelete(save_place);
    save_places_used[save_place] = false;
    MenuSlotChapter();
    MenuSlotWindow();
    if (!game_there() && saved_new_game_plus) {
        saved_new_game_plus = false;
        saved_common_write();
        draw_new_game();
        MenuShow(SHOW_LAYER_2_LOWER);
    }
}

/* ---- the steps ---- */

/* Both shoulder buttons together, on a saved game. */
static bool wants_to_delete(void)
{
    enum { SHOULDERS = BUTTON_L | BUTTON_R };

    return menu_cursor < SAVED_PLACES && save_places_used[menu_cursor]
        && (pad_now & SHOULDERS) == SHOULDERS && (pad_new & SHOULDERS) != 0;
}

/* A choice was confirmed. True: a game begins; false: it is still to be said with which finished game. */
static bool begin_chosen(void)
{
    enum { GAME_BEGUN = 1 };

    MenuCursorSound();
    if (menu_cursor < SAVED_PLACES) {
        MenuSaveRead(menu_cursor);
        MenuFileBegin();
        return true;
    }
    MenuNewGameMemory();
    game.story[STORY_GAME] = GAME_BEGUN;
    if (means_arena()) {
        MenuFileBegin();
        arena_enter();
        return true;
    }
    if (means_rift()) {
        MenuFileBegin();
        rift_enter();
        return true;
    }
    if (!game_there()) {
        saved_new_game_plus = false;
        saved_rounds = 0;
        saved_common_write();
    }
    game.rounds_finished = saved_rounds;
    if (!means_new_game_plus()) {
        MenuFileBeginNew();
        return true;
    }
    new_game_allowed = false;
    MenuFileAskFinished();
    menu_step = STEP_FINISHED;
    go_on_to_choice();
    show_choice();
    return false;
}

/*
 * @routine C2:E61B MenuFileStep
 * WHAT IT DOES: A game is chosen. Confirm loads a saved one or begins a new one; for one with a finished game's things
 * that game is chosen in a step of its own. Both shoulder buttons on a saved game ask whether to delete it.
 */
Flow MenuFileStep(void)
{
    enum { CHOOSING, LEAVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        MenuReadButtons();
        MenuFileShow();
        if (wants_to_delete()) {
            MenuFileDeleteAsk();
            return flow_done();
        }
        if ((menu_buttons & MENU_CONFIRM) == 0 || !can_be_chosen(menu_cursor) || !begin_chosen()) {
            return flow_done();
        }
        step->at = LEAVING;
    }
    if (MenuLeaveToGame() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C2:E6AE MenuFileFinishedStep
 * WHAT IT DOES: A finished game is chosen, for a new game with its things. Confirm takes them and begins; cancel goes
 * back to choosing a game.
 */
Flow MenuFileFinishedStep(void)
{
    enum { CHOOSING, LEAVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        MenuReadButtons();
        if ((menu_buttons & MENU_CANCEL) != 0 && (menu_buttons & MENU_CONFIRM) == 0) {
            MenuCursorSound();
            menu_step = STEP_CHOOSE;
            new_game_allowed = true;
            menu_cursor = FILES_NEW_GAME;
            take_question_away();
            show_choice();
            return flow_done();
        }
        MenuFileShow();
        if ((menu_buttons & MENU_CONFIRM) == 0 || !can_be_chosen(menu_cursor)) {
            return flow_done();
        }
        MenuCursorSound();
        MenuSaveReadNewGame(menu_cursor);
        last_saved_place = menu_cursor;
        MenuFileBegin();
        step->at = LEAVING;
    }
    if (MenuLeaveToGame() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C2:E705 MenuFileDeleteStep
 * WHAT IT DOES: The question whether a saved game is to be deleted. Yes deletes it; no and cancel do not. Then it goes
 * back to choosing a game.
 */
Flow MenuFileDeleteStep(void)
{
    bool yes;

    MenuReadButtons();
    if ((menu_buttons & (MENU_CONFIRM | MENU_CANCEL)) == 0) {
        if (menu_cursor != cursor_before) {
            MenuCursorSound();
        }
        return FLOW_WAITS;
    }
    yes = (menu_buttons & MENU_CONFIRM) != 0 && menu_cursor == FILES_YES;
    MenuCommandsRun(LIST_QUESTION_DONE);
    menu_question_open = false;
    if (yes) {
        MenuFileDelete();
    }
    menu_lines_on = LINES_CHOOSE;
    menu_cursor = save_place;
    pressed_directions = 0;
    go_on_to_choice();
    show_choice();
    menu_step = STEP_CHOOSE;
    MenuCursorSound();
    MenuShow(SHOW_LAYER_1_SCREEN);
    MenuShow(SHOW_LAYER_2_SCREEN);
    MenuShow(SHOW_LAYER_3_SCREEN);
    return FLOW_DONE;
}
