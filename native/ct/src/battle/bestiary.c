/* bestiary.c: the enemies that were beaten, their file, and the list of them (bestiary.h). */
#include <string.h>

#include "battle/bestiary.h"
#include "data/battle_enemies_tables.h"
#include "data/text_tables.h"
#include "nshvc/nshvc.h"
#include "system/language.h"

enum { FILE_VERSION = 1, MOST_TIMES = 9999 };
typedef struct BestiaryFile {
    u32 version;
    u16 times[ENEMY_KINDS];
} BestiaryFile;
static const char bestiary_file[] = "bestiary.sav";
static BestiaryFile beaten = { .version = FILE_VERSION };
static unsigned writes_in;              /* updates until it is written; 0: nothing is new */
static u8 list[ENEMY_KINDS];
static unsigned list_times[ENEMY_KINDS], listed;

void bestiary_start(void)
{
    BestiaryFile file;

    if (nshvc_save_read(bestiary_file, &file, sizeof file) == (int)sizeof file && file.version == FILE_VERSION) {
        beaten = file;
    }
}

void bestiary_beaten(u8 kind)
{
    enum { A_WHILE = 30 };

    if (beaten.times[kind] < MOST_TIMES) {
        beaten.times[kind]++;
        writes_in = A_WHILE;
    }
}

void bestiary_follow(void)
{
    if (writes_in != 0 && --writes_in == 0) {
        nshvc_save_write(bestiary_file, &beaten, sizeof beaten);
    }
}

/* ---- the list ---- */

/* Some numbers have no enemy, or one that is not named. */
static bool has_name(unsigned kind)
{
    enum { BLANK = 0xFF };

    for (unsigned n = 0; kind < ENEMY_NAMES && n < NAME_ROW; n++) {
        if (enemy_names[kind][n] != NAME_END && enemy_names[kind][n] != BLANK) {
            return true;
        }
    }
    return false;
}

static bool alike(u8 one, u8 other)
{
    const EnemyRecord *a = &enemy_records[one], *b = &enemy_records[other];
    const EnemyLoot *has = &enemy_loot[one], *had = &enemy_loot[other];

    return memcmp(enemy_names[one], enemy_names[other], NAME_ROW) == 0 && a->hp == b->hp && a->level == b->level
        && memcmp(a->elements, b->elements, sizeof a->elements) == 0 && has->experience == had->experience
        && has->money == had->money && has->dropped_item == had->dropped_item && has->robbed_item == had->robbed_item
        && has->technique_points == had->technique_points;
}

/* The end of a name, which is a space too, comes before all letters. */
static bool comes_before(const u8 *name, const u8 *other)
{
    unsigned n = 0;

    while (n < NAME_ROW - 1u && name[n] == other[n]) {
        n++;
    }
    return name[n] != other[n] && (name[n] == NAME_END || (other[n] != NAME_END && name[n] < other[n]));
}

static void put_in(u8 kind)
{
    unsigned at = listed;

    for (unsigned n = 0; n < listed; n++) {
        if (alike(list[n], kind)) {
            list_times[n] += beaten.times[kind];
            return;
        }
    }
    while (at > 0 && comes_before(enemy_names[kind], enemy_names[list[at - 1]])) {
        list[at] = list[at - 1];
        list_times[at] = list_times[at - 1];
        at--;
    }
    list[at] = kind;
    list_times[at] = beaten.times[kind];
    listed++;
}

unsigned bestiary_list(void)
{
    listed = 0;
    for (unsigned kind = 0; kind < ENEMY_KINDS; kind++) {
        if (beaten.times[kind] != 0 && has_name(kind)) {
            put_in((u8)kind);
        }
    }
    return listed;
}

u8 bestiary_kind(unsigned n)
{
    return list[n];
}

unsigned bestiary_times(unsigned n)
{
    return list_times[n];
}
