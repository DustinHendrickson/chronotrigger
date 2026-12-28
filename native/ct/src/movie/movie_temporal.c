/* Stabilize the two brightness planes before enlargement. The last two channels
   are chroma, used for match rejection only: the net predicts colour residuals
   against the current frame's unfiltered colour. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "movie/movie.h"

enum { SIDE = 8, SEARCH = 3, CHANNELS = 4 };
typedef float Pixel[CHANNELS];
static Pixel history[PICTURE_HEIGHT][MOVIE_WIDTH];

/* Track slow pans. Penalize displacement so an ambiguous flat or repeating
   pattern stays put. Sample every other dot, then check every dot before use. */
static float error(Pixel *now, int x, int y, int dx, int dy, int rows)
{
    float sum = 0;
    for (int j = 0; j < rows; j += 2) {
        const Pixel *old = &history[y + j + dy][x + dx];
        const Pixel *line = now + (y + j) * MOVIE_WIDTH + x;
        for (int i = 0; i < SIDE; i += 2) {
            sum += fabsf(line[i][1] - old[i][1]);
        }
    }
    return sum * (255.0f / (rows * SIDE / 4)) + 0.12f * (abs(dx) + abs(dy));
}

static void stabilize(Pixel *now, int x, int y, int rows)
{
    int mx = 0, my = 0;
    float best = error(now, x, y, 0, 0, rows);
    if (best > 1.5f) {
        for (int dy = -SEARCH; dy <= SEARCH; dy++) {
            if (y + dy < 0 || y + dy + rows > PICTURE_HEIGHT) continue;
            for (int dx = -SEARCH; dx <= SEARCH; dx++) {
                if (x + dx < 0 || x + dx + SIDE > MOVIE_WIDTH) continue;
                float cost = error(now, x, y, dx, dy, rows);
                if (cost < best) {
                    best = cost;
                    mx = dx;
                    my = dy;
                }
            }
        }
    }
    if (best >= 14.0f) return;
    float confidence = 0.72f * (1.0f - best / 14.0f);
    for (int j = 0; j < rows; j++) {
        for (int i = 0; i < SIDE; i++) {
            float *p = now[(y + j) * MOVIE_WIDTH + x + i];
            const float *q = history[y + j + my][x + i + mx];
            float change = fmaxf(fabsf(p[1] - q[1]), 0.5f * fabsf(p[0] - q[0]));
            change = fmaxf(change, fmaxf(fabsf(p[2] - q[2]), fabsf(p[3] - q[3])));
            float weight = confidence * fmaxf(0.0f, 1.0f - change * (255.0f / 16.0f));
            p[0] += weight * (q[0] - p[0]);
            p[1] += weight * (q[1] - p[1]);
        }
    }
}

void movie_temporal(float *input, bool continuous)
{
    _Static_assert(MOVIE_WIDTH % SIDE == 0 && PICTURE_HEIGHT % 2 == 0, "even sample grid");
    if (continuous) {
        for (int y = 0; y < PICTURE_HEIGHT; y += SIDE) {
            int rows = y + SIDE <= PICTURE_HEIGHT ? SIDE : PICTURE_HEIGHT - y;
            for (int x = 0; x < MOVIE_WIDTH; x += SIDE) {
                stabilize((Pixel *)input, x, y, rows);
            }
        }
    }
    memcpy(history, input, sizeof history);
}
