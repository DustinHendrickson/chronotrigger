/* What movie_motion.c finds in pictures whose motion is known. No GPU, and no movie. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "movie/movie.h"

enum { W = MOVIE_WIDTH, H = PICTURE_HEIGHT, ACROSS = W / MOVIE_CELL, DOWN = (H + MOVIE_CELL - 1) / MOVIE_CELL };
static float now[H * W], other[H * W];
static MovieDot now_dots[H * W], other_dots[H * W];
static MovieWay ways[DOWN * ACROSS];
static float laid[H * W][MOVIE_DOT_PARTS];

/* A smooth picture without an end, so that it can be asked for between the dots too. */
static float drawing(float x, float y, int which)
{
    float a = 0.31f + 0.17f * (float)which, b = 0.23f - 0.06f * (float)which;

    return 128.0f + 45.0f * sinf(a * x + 0.4f * sinf(0.11f * y)) + 40.0f * cosf(b * y + 0.05f * x)
           + 30.0f * sinf(0.071f * x - 0.093f * y + (float)which);
}

static float noise(float most)
{
    return most * ((float)rand() / (float)RAND_MAX * 2.0f - 1.0f);
}

/* `other` shows at x + right, y + down what `now` shows at x, y. */
static void draw(float right, float down, int now_is, int other_is, float most)
{
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int at = y * W + x;

            now[at] = drawing((float)x, (float)y, now_is) + noise(most);
            other[at] = drawing((float)x - right, (float)y - down, other_is) + noise(most);
            now_dots[at] = (MovieDot){ { now[at], now[at], 1.0f, 2.0f } };
            other_dots[at] = (MovieDot){ { other[at], other[at], 3.0f, 4.0f } };
        }
    }
    movie_motion(0, now, other, W, H, ways);
    movie_lay_over(now_dots, other_dots, ways, W, H, laid[0], MOVIE_DOT_PARTS);
}

/* The share of the cells, away from the picture's edges, that go that way to within a quarter of a dot. */
static float share(int x, int y)
{
    int right = 0, all = 0;

    for (int row = 10; row < DOWN - 10; row++) {
        for (int column = 10; column < ACROSS - 10; column++) {
            MovieWay way = ways[row * ACROSS + column];

            right += abs(way.x - x) <= 1 && abs(way.y - y) <= 1;
            all++;
        }
    }
    return (float)right / (float)all;
}

int main(void)
{
    double sum = 0.0;
    int nowhere = 0, still = 0;

    /* A hold stands still, with as much noise as the disc's smoothed frames have (1.4 levels). */
    draw(0.0f, 0.0f, 0, 0, 2.5f);
    for (int n = 0; n < DOWN * ACROSS; n++) {
        still += ways[n].x == 0 && ways[n].y == 0;
    }
    assert(still > DOWN * ACROSS * 99 / 100);
    /* Without any it is the other picture to the bit. */
    draw(0.0f, 0.0f, 0, 0, 0.0f);
    assert(memcmp(laid, other_dots, sizeof laid) == 0);
    /* Slow, between the dots, and as fast as the camera goes. */
    draw(0.5f, 0.0f, 0, 0, 1.0f);
    assert(share(2, 0) > 0.9f);
    draw(-2.25f, 1.75f, 0, 0, 1.0f);
    assert(share(-9, 7) > 0.9f);
    draw(17.0f, -9.0f, 0, 0, 2.0f);
    assert(share(68, -36) > 0.9f);
    for (int y = 40; y < H - 40; y++) {
        for (int x = 40; x < W - 40; x++) {
            sum += fabsf(laid[y * W + x][0] - now[y * W + x]);
        }
    }
    assert(sum / ((H - 80) * (W - 80)) < 4.0);
    /* After a cut most cells are nowhere, and those have the frame's own dots with its own colour. */
    draw(0.0f, 0.0f, 0, 2, 1.0f);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (ways[y / MOVIE_CELL * ACROSS + x / MOVIE_CELL].x == MOVIE_NOWHERE) {
                assert(memcmp(laid[y * W + x], &now_dots[y * W + x], sizeof(MovieDot)) == 0);
                nowhere++;
            }
        }
    }
    printf("nowhere after a cut: %.2f\n", (double)nowhere / (H * W));
    assert(nowhere > H * W / 2);
    puts("movie motion: good");
    return 0;
}
