/*
 * movie_smooth.c: what the packing did to a frame, softened, so that it does not grow with the picture.
 *
 * The packing keeps a block of 8 by 8 dots as the strengths of 64 waves, each rounded to so many steps, and the colour
 * for two by two dots at a time. The rounding leaves false waves beside every edge, and steps between the blocks. A
 * frame says how coarse its steps are, so it is known how strong such a wave can be. The picture is therefore cut into
 * blocks again, at sixteen places other than the packing's, and there the waves are left out that are too weak to be
 * told from the rounding. What the sixteen say of a dot is put together, those with fewer waves left counting for more.
 * What is the picture's own is strong at most places and stays.
 */
#include <math.h>
#include <string.h>

#include "movie/movie.h"

enum { BLOCK = 8, VALUES = BLOCK * BLOCK, HALF = BLOCK / 2, LANES = 4, FOURS = BLOCK / LANES };
enum { STEP = 2, ROUND = BLOCK };       /* from one place to the next; the dots mirrored round the picture */
static const float weak_part = 0.6f;    /* of a step: a weaker wave is left out */

typedef float Four __attribute__((vector_size(16), aligned(4), may_alias));

static float half_waves[2][HALF][HALF]; /* the even waves and the odd ones, along half a block: the rest mirrors it */

static void make_waves(void)
{
    for (unsigned n = 0; n < BLOCK; n++) {
        for (unsigned at = 0; at < HALF; at++) {
            half_waves[n % 2][n / 2][at] = (n == 0 ? sqrtf(0.125f) : 0.5f)
                                           * cosf((float)((2 * at + 1) * n) * 3.14159265f / 16.0f);
        }
    }
}

/* Of each column the strengths of its waves. */
static inline void to_waves(Four rows[BLOCK][FOURS])
{
    Four made[BLOCK][FOURS];

    for (unsigned four = 0; four < FOURS; four++) {
        for (unsigned n = 0; n < HALF; n++) {
            Four even = { 0.0f }, odd = { 0.0f };

            for (unsigned y = 0; y < HALF; y++) {
                even += (rows[y][four] + rows[BLOCK - 1 - y][four]) * half_waves[0][n][y];
                odd += (rows[y][four] - rows[BLOCK - 1 - y][four]) * half_waves[1][n][y];
            }
            made[2 * n][four] = even;
            made[2 * n + 1][four] = odd;
        }
    }
    memcpy(rows, made, sizeof made);
}

/* And back. */
static inline void from_waves(Four rows[BLOCK][FOURS])
{
    Four made[BLOCK][FOURS];

    for (unsigned four = 0; four < FOURS; four++) {
        for (unsigned y = 0; y < HALF; y++) {
            Four even = { 0.0f }, odd = { 0.0f };

            for (unsigned n = 0; n < HALF; n++) {
                even += rows[2 * n][four] * half_waves[0][n][y];
                odd += rows[2 * n + 1][four] * half_waves[1][n][y];
            }
            made[y][four] = even + odd;
            made[BLOCK - 1 - y][four] = even - odd;
        }
    }
    memcpy(rows, made, sizeof made);
}

static inline void turn(Four rows[BLOCK][FOURS])
{
    float from[BLOCK][BLOCK], to[BLOCK][BLOCK];

    memcpy(from, rows, sizeof from);
    for (unsigned y = 0; y < BLOCK; y++) {
        for (unsigned x = 0; x < BLOCK; x++) {
            to[x][y] = from[y][x];
        }
    }
    memcpy(rows, to, sizeof to);
}

/* A block without its weak waves. The result is how much it counts. `weakest` is turned, as the waves are here. */
static float leave_out_weak(Four rows[BLOCK][FOURS], const float weakest[VALUES])
{
    float strengths[VALUES];
    unsigned left = 0;

    to_waves(rows);
    turn(rows);
    to_waves(rows);
    memcpy(strengths, rows, sizeof strengths);
    for (unsigned n = 0; n < VALUES; n++) {
        bool stays = fabsf(strengths[n]) >= weakest[n];

        strengths[n] = stays ? strengths[n] : 0.0f;
        left += stays;
    }
    memcpy(rows, strengths, sizeof strengths);
    from_waves(rows);
    turn(rows);
    from_waves(rows);
    return 1.0f / (float)left;
}

static unsigned mirrored(int at, unsigned size)
{
    return at < 0 ? (unsigned)(-at - 1) : at >= (int)size ? 2 * size - 1 - (unsigned)at : (unsigned)at;
}

static void clean(float *values, unsigned width, unsigned height, u32 coarse)
{
    enum { LINE = MOVIE_WIDTH + 2 * ROUND, LINES = PICTURE_HEIGHT + 2 * ROUND };
    static float from[LINES][LINE], sums[LINES][LINE], weights[LINES][LINE];
    float weakest[VALUES];

    for (unsigned n = 0; n < VALUES; n++) {
        weakest[n] = n == 0 ? 0.0f
                     : weak_part * (float)(coarse * movie_coarseness[n % BLOCK * BLOCK + n / BLOCK]) / 8.0f;
    }
    for (unsigned y = 0; y < height + 2 * ROUND; y++) {
        for (unsigned x = 0; x < width + 2 * ROUND; x++) {
            from[y][x] = values[mirrored((int)y - ROUND, height) * width + mirrored((int)x - ROUND, width)];
            sums[y][x] = 0.0f;
            weights[y][x] = 0.0f;
        }
    }
    for (unsigned y = STEP; y < height + ROUND; y += STEP) {
        for (unsigned x = STEP; x < width + ROUND; x += STEP) {
            Four rows[BLOCK][FOURS];
            float weight;

            for (unsigned row = 0; row < BLOCK; row++) {
                memcpy(rows[row], &from[y + row][x], sizeof rows[row]);
            }
            weight = leave_out_weak(rows, weakest);
            for (unsigned row = 0; row < BLOCK; row++) {
                for (unsigned four = 0; four < FOURS; four++) {
                    *(Four *)&sums[y + row][x + four * LANES] += rows[row][four] * weight;
                    *(Four *)&weights[y + row][x + four * LANES] += weight;
                }
            }
        }
    }
    for (unsigned y = 0; y < height; y++) {
        for (unsigned x = 0; x < width; x++) {
            values[y * width + x] = sums[y + ROUND][x + ROUND] / weights[y + ROUND][x + ROUND];
        }
    }
}

/* A picture's brightness, 0 to 255, and its colour, which is there for two by two dots: how far from grey. */
enum { COLOUR_WIDTH = MOVIE_WIDTH / 2, COLOUR_HEIGHT = PICTURE_HEIGHT / 2 };
_Static_assert(PICTURE_TOP % 2 == 0 && PICTURE_HEIGHT % 2 == 0, "each two by two dots lie in it whole");
typedef struct Parts {
    float bright[PICTURE_HEIGHT][MOVIE_WIDTH];
    float red[COLOUR_HEIGHT][COLOUR_WIDTH], blue[COLOUR_HEIGHT][COLOUR_WIDTH];
} Parts;

static void take_apart(const u32 *texels, Parts *parts)
{
    for (unsigned y = 0; y < PICTURE_HEIGHT; y++) {
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            u32 texel = texels[y * MOVIE_WIDTH + x];
            float r = (float)(texel >> 16 & 0xFF), g = (float)(texel >> 8 & 0xFF), b = (float)(texel & 0xFF);
            float bright = 0.299f * r + 0.587f * g + 0.114f * b;

            parts->bright[y][x] = bright;
            if (y % 2 == 0 && x % 2 == 0) {
                parts->red[y / 2][x / 2] = 0.0f;
                parts->blue[y / 2][x / 2] = 0.0f;
            }
            parts->red[y / 2][x / 2] += (r - bright) / (4.0f * 1.402f);
            parts->blue[y / 2][x / 2] += (b - bright) / (4.0f * 1.772f);
        }
    }
}

/* A row of dots of a colour that is there for two by two of them: evenly between the four nearest. */
static void spread_colour(float colour[COLOUR_HEIGHT][COLOUR_WIDTH], unsigned row, float to[MOVIE_WIDTH])
{
    unsigned near = row / 2, far = row % 2 == 0 ? (near == 0 ? 0 : near - 1) : near + 1;
    float line[COLOUR_WIDTH];

    far = far < COLOUR_HEIGHT ? far : near;
    for (unsigned x = 0; x < COLOUR_WIDTH; x++) {
        line[x] = 0.75f * colour[near][x] + 0.25f * colour[far][x];
    }
    for (unsigned x = 0; x < COLOUR_WIDTH; x++) {
        float left = line[x == 0 ? 0 : x - 1], right = line[x + 1 < COLOUR_WIDTH ? x + 1 : x];

        to[2 * x] = 0.75f * line[x] + 0.25f * left;
        to[2 * x + 1] = 0.75f * line[x] + 0.25f * right;
    }
}

static inline u32 level(float value)
{
    value = value > 0.0f ? value : 0.0f;
    value = value < 255.0f ? value : 255.0f;
    return (u32)(value + 0.5f);
}

static void put_together(Parts *parts, u32 *texels)
{
    for (unsigned row = 0; row < PICTURE_HEIGHT; row++) {
        float red[MOVIE_WIDTH], blue[MOVIE_WIDTH];

        spread_colour(parts->red, row, red);
        spread_colour(parts->blue, row, blue);
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            float bright = parts->bright[row][x];

            texels[row * MOVIE_WIDTH + x] = 0xFF000000u | level(bright + 1.402f * red[x]) << 16
                                            | level(bright - 0.3437f * blue[x] - 0.7143f * red[x]) << 8
                                            | level(bright + 1.772f * blue[x]);
        }
    }
}

void movie_smooth(const u32 *from, u32 coarse, u32 *to)
{
    static Parts parts;

    take_apart(from, &parts);
    if (coarse != 0) {                  /* else nothing was rounded but what cannot be seen */
        if (half_waves[0][0][0] == 0.0f) {
            make_waves();
        }
        clean(parts.bright[0], MOVIE_WIDTH, PICTURE_HEIGHT, coarse);
        clean(parts.red[0], COLOUR_WIDTH, COLOUR_HEIGHT, coarse);
        clean(parts.blue[0], COLOUR_WIDTH, COLOUR_HEIGHT, coarse);
    }
    put_together(&parts, to);
}
