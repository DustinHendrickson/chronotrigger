/* movies.h: the movies of the PlayStation version, from the image of the player's own disc (movies.py). */
#ifndef CONVERT_MOVIES_H
#define CONVERT_MOVIES_H

#include <stdint.h>
#include <stdio.h>

enum { MOVIES = 12, MOVIE_SECTOR = 2352 };

/* A movie: the file beside game.dat that it goes into, and where it is on the disc. */
typedef struct Movie { const char *name; uint32_t first, sectors; } Movie;

/* Finds the movies on the disc whose image `disc` is, in their fixed order. 0: it is no such disc. */
int movies_find(FILE *disc, Movie out[MOVIES]);
/* The bytes of all their files. */
uint64_t movies_bytes(const Movie movies[MOVIES]);
/* The name of the PlayStation program on the disc, as "SLUS_013.63"; 0 if the file is no raw image of a PlayStation disc. */
int movies_disc_program(FILE *disc, char *out, size_t bytes);

#endif
