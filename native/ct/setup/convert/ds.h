/* ds.h: the texts of the DS version, from the player's own cartridge (ds.py): the files of its folder msg/big. */
#ifndef CONVERT_DS_H
#define CONVERT_DS_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define DS_ROM_BYTES 134217728

/* Those files as one: how many as a word, for each its name (DS_NAME_BYTES), where it begins and how long it is, then the
 * files. That is all the restored script needs of the cartridge, and what the setup keeps of it: free() it. NULL: `rom` is
 * no such cartridge, or cannot be read. */
enum { DS_NAME_BYTES = 24, DS_ENTRY_BYTES = DS_NAME_BYTES + 8 };
uint8_t *ds_texts(FILE *rom, size_t *bytes);

/* The game's code in a cartridge's head ("YQUE"): 0 if it cannot be read. */
int ds_game(FILE *rom, char code[5]);

#endif
