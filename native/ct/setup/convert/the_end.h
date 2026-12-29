/* the_end.h: the picture of Crono and Marle by night over the words "THE END" (the_end.c). */
#ifndef CONVERT_THE_END_H
#define CONVERT_THE_END_H

#include "base.h"

void the_end_centre(Pack *pack);                /* the place with the picture in the middle, and the map tiles it needs */
void the_end_script(int number, Bytes *block);  /* the two scripts that have to do with it changed, others as they are */

#endif
