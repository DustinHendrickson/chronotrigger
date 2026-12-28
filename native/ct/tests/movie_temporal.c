/* Synthetic brightness in normalized model inputs. */
#include <assert.h>
#include <math.h>
#include "movie/movie.h"

static float pixels[PICTURE_HEIGHT][MOVIE_WIDTH][4];

static void picture(int shift, int delta)
{
    for (int y = 0; y < PICTURE_HEIGHT; y++) {
        for (int x = 0; x < MOVIE_WIDTH; x++) {
            float v = (40 + (((x + shift) * 37 + y * 17 + (x + shift) * y * 3) % 100) + delta) / 255.0f;
            pixels[y][x][0] = pixels[y][x][1] = v;
            pixels[y][x][2] = pixels[y][x][3] = 0;
        }
    }
}

int main(void)
{
    float *input = &pixels[0][0][0];
    picture(0,0);
    movie_temporal(input, false);
    picture(2,2);
    float before = pixels[44][90][1];
    float bottom = pixels[177][90][1];
    pixels[42][91][1] = 1;
    pixels[45][90][2] = 0.5f;
    float colour = pixels[45][90][1];
    movie_temporal(input, true);
    assert(pixels[44][90][1] < before && pixels[44][90][1] > before - 2.0f/255);
    assert(pixels[177][90][1] < bottom);
    assert(pixels[42][91][1] == 1 && pixels[45][90][1] == colour);
    picture(2,2);
    movie_temporal(input, false);
    assert(pixels[44][90][1] == before);
    picture(0,100);
    float cut = pixels[44][90][1];
    movie_temporal(input, true);
    assert(pixels[44][90][1] == cut);
}
