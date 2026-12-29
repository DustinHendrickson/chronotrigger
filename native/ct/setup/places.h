/* places.h: the folders of the saves and the data, and what is brought there from other copies (places.c; setup.h says
 * which they are). */
#ifndef SETUP_PLACES_H
#define SETUP_PLACES_H

#include <stdbool.h>
#include <stddef.h>

/* The folders of other copies that may have data, the one played last first; NULL behind the last. */
const char *places_other(int n);

/* Another copy's data into this one's place: copied beside it and put there when it is whole. */
bool places_take_data(const char *from, void (*progress)(void *, double), void *ctx, volatile int *cancel, char *error, size_t bytes);

/* What a start that was cut off left behind goes. */
void places_tidy_data(void);

#endif
