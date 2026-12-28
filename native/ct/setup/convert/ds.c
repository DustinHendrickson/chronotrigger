/* ds.c: the files with the texts out of the DS version's cartridge (ds.py). They have names there (NitroFS). */
#include <stdlib.h>
#include <string.h>

#include "ds.h"
#include "../files.h"

enum { HEAD = 0x50, GAME_AT = 12, FILE_NAMES_AT = 0x40 };       /* in the head: the names' place and size, then the files' own */
enum { FOLDER = 0x80, LENGTH = 0x7F, NUMBER = 0x0FFF };
enum { MOST_NAMES = 1 << 20, MOST_FILES = 0x2000, MOST_BYTES = 8 << 20 };

typedef struct Names { uint8_t *p; uint32_t bytes; } Names;

static uint32_t half(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static uint32_t word(const uint8_t *p) { return half(p) | half(p + 2) << 16; }

static int read_at(FILE *rom, uint32_t at, void *to, size_t bytes)
{
    return su_seek(rom, at) && fread(to, 1, bytes, rom) == bytes;
}

int ds_game(FILE *rom, char code[5])
{
    memset(code, 0, 5);
    return read_at(rom, GAME_AT, code, 4);
}

/* The names of a folder from `at` on, and the number of the first file of it. 0: it is not there. */
static int folder(const Names *names, uint32_t number, uint32_t *at, uint32_t *file)
{
    if (number * 8 + 8 > names->bytes) {
        return 0;
    }
    *at = word(names->p + number * 8);
    *file = half(names->p + number * 8 + 4);
    return *at < names->bytes;
}

/* The folder of a name in another one. */
static int folder_in(const Names *names, uint32_t in, const char *name, uint32_t *number)
{
    uint32_t at, file, size;

    if (!folder(names, in, &at, &file)) {
        return 0;
    }
    for (; at < names->bytes && names->p[at]; at += 1 + size + (names->p[at] & FOLDER ? 2 : 0)) {
        size = names->p[at] & LENGTH;
        if (at + 3 + size > names->bytes) {
            return 0;
        }
        if (names->p[at] & FOLDER && size == strlen(name) && memcmp(names->p + at + 1, name, size) == 0) {
            *number = half(names->p + at + 1 + size) & NUMBER;
            return 1;
        }
    }
    return 0;
}

static void put_word(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24);
}

/* All the files of a folder. */
static uint8_t *taken(FILE *rom, const Names *names, uint32_t in, uint32_t places, uint32_t places_bytes, size_t *bytes)
{
    uint32_t at, file, first, count = 0, size, total;
    uint8_t *out = NULL, *wider;

    if (!folder(names, in, &at, &file)) {
        return NULL;
    }
    first = at;
    for (; at < names->bytes && names->p[at]; at += 1 + size) {
        size = names->p[at];
        if (size & FOLDER || size >= DS_NAME_BYTES || at + 1 + size >= names->bytes) {
            return NULL;                                        /* (none is in it) */
        }
        count++;
    }
    total = 4 + count * DS_ENTRY_BYTES;
    if (count == 0 || count > MOST_FILES || (out = calloc(1, total)) == NULL) {
        return NULL;
    }
    put_word(out, count);
    for (at = first, count = 0; names->p[at]; at += 1 + size, count++, file++) {
        uint8_t place[8], *entry;
        uint32_t from, long_;

        size = names->p[at];
        if ((file + 1) * 8 > places_bytes || !read_at(rom, places + file * 8, place, sizeof place)) {
            break;
        }
        from = word(place);
        long_ = word(place + 4) - from;
        if (word(place + 4) < from || long_ > MOST_BYTES || total + long_ > MOST_BYTES
            || (wider = realloc(out, total + long_)) == NULL) {
            break;
        }
        out = wider;
        entry = out + 4 + count * DS_ENTRY_BYTES;
        memcpy(entry, names->p + at + 1, size);
        put_word(entry + DS_NAME_BYTES, total);
        put_word(entry + DS_NAME_BYTES + 4, long_);
        if (!read_at(rom, from, out + total, long_)) {
            break;
        }
        total += long_;
    }
    if (names->p[at]) {
        free(out);
        return NULL;
    }
    *bytes = total;
    return out;
}

uint8_t *ds_texts(FILE *rom, size_t *bytes)
{
    uint8_t head[HEAD], *out = NULL;
    uint32_t msg, big;
    Names names;

    if (!read_at(rom, 0, head, sizeof head)) {
        return NULL;
    }
    names.bytes = word(head + FILE_NAMES_AT + 4);
    if (names.bytes < 8 || names.bytes > MOST_NAMES || (names.p = malloc(names.bytes)) == NULL) {
        return NULL;
    }
    if (read_at(rom, word(head + FILE_NAMES_AT), names.p, names.bytes) && folder_in(&names, 0, "msg", &msg)
        && folder_in(&names, msg, "big", &big)) {
        out = taken(rom, &names, big, word(head + FILE_NAMES_AT + 8), word(head + FILE_NAMES_AT + 12), bytes);
    }
    free(names.p);
    return out;
}
