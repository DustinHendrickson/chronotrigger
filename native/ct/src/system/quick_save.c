/* quick_save.c: the quick save: its file, and bringing it back (quick_save.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/arena.h"
#include "data/data.h"
#include "field/field.h"
#include "menu/menu.h"
#include "movie/movie.h"
#include "nshvc/nshvc.h"
#include "sound/message.h"
#include "sound/sound_state.h"
#include "system/autosave.h"
#include "system/language.h"
#include "system/print.h"
#include "system/quick_save.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"
#include "world/world.h"

/* What any build can read. FILE_VERSION goes up when anything in it changes, Game too. */
enum { FILE_VERSION = 1 };
typedef struct QuickSave {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u32 check;                          /* of all the bytes behind it */
    bool has_place;                     /* the party stood free, and game.arrival is where */
    u8 last_saved_place;                /* the saved game that was last saved or loaded */
    Game game;
} QuickSave;

/* And behind it the state, which only the build that made it can: first its own bytes, then the sound's. */
typedef struct StateHead {
    u32 program, data;                  /* the prints of the build and of its data */
    u32 state_bytes, sound_bytes;       /* no bytes of sound: it was not known */
    u32 print;                          /* of all the bytes behind it */
} StateHead;
typedef struct FileHead { QuickSave quick; StateHead state; } FileHead;
enum { STATE_AT = (sizeof(FileHead) + 15) / 16 * 16 };

static const char *const file_names[QUICK_FILES] = {
    "quick.sav", "auto.sav", "auto2.sav", "auto3.sav", "auto4.sav", "auto5.sav"
};

typedef struct Known {
    FileHead head;                      /* of the file that is there */
    bool there;                         /* and it is good */
    bool same_build;                    /* it has a state, which this build can load */
} Known;
static Known known[QUICK_FILES];
static bool wanted;                     /* a place is to be loaded as the game starts, */
static QuickFile wanted_of;             /* and this file's */
static u32 program, game_data;          /* this run's prints */

static u32 sum_of(const QuickSave *save)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)save;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(QuickSave, check) + sizeof save->check; i < sizeof *save; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

static void read_head(QuickFile file)
{
    Known *of = &known[file];
    const FileHead *head = &of->head;
    const QuickSave *quick = &head->quick;
    int bytes;

    memset(of, 0, sizeof *of);
    bytes = nshvc_save_read(file_names[file], &of->head, sizeof of->head);
    of->there = bytes == (int)sizeof *head && quick->version == FILE_VERSION && quick->size == sizeof *quick
        && quick->check == sum_of(quick);
    of->same_build = of->there && head->state.state_bytes != 0 && head->state.program == program
        && head->state.data == game_data;
}

void quick_save_start(void)
{
    program = program_print();
    game_data = data_print();
    for (unsigned file = 0; file < QUICK_FILES; file++) {
        read_head((QuickFile)file);
    }
}

const Game *quick_save_game(QuickFile file)
{
    return known[file].there ? &known[file].head.quick.game : NULL;
}

/* ---- making it ---- */

/* Whoever has the screen knows whether the party stands free, and where. */
typedef void NotePlace(Game *of);

static NotePlace *who_notes(void)
{
    const FrameWork *work = system_frame_work_now();

    if (work == NULL || movie_shows() || arena_on()) {
        return NULL;
    }
    if (work->run == FieldFrameWork && FieldMayQuickSave()) {
        return FieldQuickNote;
    }
    return work->run == WorldFrameWork && WorldMayQuickSave() ? WorldQuickNote : NULL;
}

bool quick_save_stands_free(void)
{
    return who_notes() != NULL;
}

/* The record, whose bytes are all 0 before. */
static void note_game(QuickSave *quick)
{
    NotePlace *note = who_notes();

    quick->version = FILE_VERSION;
    quick->size = sizeof *quick;
    quick->last_saved_place = last_saved_place;
    quick->game = game;
    if (note != NULL) {
        quick->has_place = true;
        note(&quick->game);
    }
    quick->check = sum_of(quick);
}

/* All of a new file; gives back how many bytes it has, 0 if it cannot be made. */
static size_t make_file(u8 *file)
{
    FileHead made;
    size_t state = state_copy_size(), sound = sound_state_size();
    u8 *at = file + STATE_AT;

    memset(&made, 0, sizeof made);
    if (!state_copy(at)) {
        return 0;
    }
    if (!sound_state_copy(at + state)) {
        fprintf(stderr, "quick save: made without the sound\n");
        sound = 0;
    }
    note_game(&made.quick);
    made.state = (StateHead){
        .program = program, .data = game_data, .state_bytes = (u32)state, .sound_bytes = (u32)sound,
        .print = print_of(at, state + sound)
    };
    memcpy(file, &made, sizeof made);
    return STATE_AT + state + sound;
}

/* What stands in the file afterwards is looked at, as that is what will be loaded. One that could not be written leaves
   the older one as it was. */
static bool write_file(QuickFile file, const void *data, size_t bytes)
{
    bool written = bytes != 0 && nshvc_save_write(file_names[file], data, (u32)bytes) == 0;

    if (written) {
        read_head(file);
        written = known[file].there && memcmp(&known[file].head, data, sizeof(FileHead)) == 0;
    }
    if (!written) {
        fprintf(stderr, "quick save: %s could not be written\n", file_names[file]);
    }
    return written;
}

bool quick_save_make(void)
{
    u8 *file = arena_on() ? NULL : calloc(1, STATE_AT + state_copy_size() + sound_state_size());
    bool written = file != NULL && write_file(FILE_QUICK, file, file != NULL ? make_file(file) : 0);

    free(file);
    return written;
}

/* The autosaves before `gap` each become the next older one. They were read once, or looked at when they were written. */
static void make_room(unsigned gap)
{
    for (unsigned file = gap; file > FILE_AUTO; file--) {
        known[file] = known[file - 1];
        nshvc_save_write(file_names[file], &known[file].head, sizeof known[file].head);
    }
}

/* Whoever goes in and out of a door does not lose the older ones by it: no place is there twice. */
static unsigned room_for(u16 place)
{
    unsigned file = FILE_AUTO;

    while (file < QUICK_FILES - 1 && known[file].there && known[file].head.quick.game.arrival.place != place) {
        file++;
    }
    return file;
}

bool quick_save_make_auto(void)
{
    static FileHead made;

    memset(&made, 0, sizeof made);
    note_game(&made.quick);
    if (!made.quick.has_place) {
        return false;
    }
    make_room(room_for(made.quick.game.arrival.place));
    return write_file(FILE_AUTO, &made, sizeof made);
}

/* ---- loading it ---- */

bool quick_save_can_load(QuickFile file)
{
    return known[file].there && (known[file].same_build || known[file].head.quick.has_place);
}

/* The state in the place of the one there is. The saved games are not of it: they stay as they are now. The game is in
   the language it was in when the state was made, until it changes (language.h). */
static bool take_state(u8 *state, size_t bytes, u8 *sound)
{
    if (sound != NULL && !sound_state_unpack(sound)) {
        return false;
    }
    if (!state_take(state, bytes)) {
        return false;
    }
    data_language(language_japanese);
    picture_came_back();
    saved_games_read_again();
    sound_state_take(sound);
    return true;
}

static bool load_state(QuickFile of)
{
    const FileHead *head = &known[of].head;
    size_t state = head->state.state_bytes, sound = head->state.sound_bytes, bytes = STATE_AT + state + sound;
    u8 *file;
    bool taken;

    if (sound != 0 && sound != sound_state_size()) {
        return false;
    }
    file = malloc(bytes);
    taken = file != NULL && nshvc_save_read(file_names[of], file, (u32)bytes) == (int)bytes
        && memcmp(file, head, sizeof *head) == 0 && print_of(file + STATE_AT, state + sound) == head->state.print
        && take_state(file + STATE_AT, state, sound != 0 ? file + STATE_AT + state : NULL);
    free(file);
    return taken;
}

/* When the state is not good after all, the place still is. */
bool quick_save_load(QuickFile file)
{
    if (known[file].same_build && load_state(file)) {
        autosave_forget();
        return true;
    }
    if (!known[file].there || !known[file].head.quick.has_place) {
        return false;
    }
    autosave_forget();
    wanted = true;
    wanted_of = file;
    system_restart();
    return true;
}

bool quick_save_return(void)
{
    if (!wanted) {
        return false;
    }
    wanted = false;
    game = known[wanted_of].head.quick.game;
    language_names_fit(&game);
    last_saved_place = known[wanted_of].head.quick.last_saved_place;
    play_time_stopped = false;
    SoundRequest(SOUND_MONO, game.settings.mono, 0, 0);
    return true;
}
