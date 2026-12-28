/* Run from assets/ with a width. Exercise the native stream, decoder, temporal
   history and GPU path in order. Only file access and job scheduling are local. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "movie/movie.h"
#include "nshvc/nshvc.h"

static FILE *stream;
nshvc_asset nshvc_asset_open(const char *path)
{
    stream = fopen(path, "rb");
    assert(stream);
    return (nshvc_asset){1};
}
u32 nshvc_asset_read(nshvc_asset a, void *data, u32 size)
{
    (void)a;
    return (u32)fread(data, 1, size, stream);
}
void nshvc_asset_close(nshvc_asset a) { (void)a; fclose(stream); }
void movie_sound_begin(void) {}
void movie_sound_off(void) {}
void movie_sound_add(u32 n, const u8 *p) { (void)n; (void)p; }

nshvc_job_group nshvc_jobs_begin(nshvc_job_fn fn, void *context, u32 count)
{
    for (u32 i = 0; i < count; i++) fn(context, i);
    return (nshvc_job_group){1};
}
void nshvc_jobs_wait(nshvc_job_group group) { (void)group; }

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return 1000.0*t.tv_sec + 1e-6*t.tv_nsec;
}

enum { FRAMES = 24, W = MOVIE_NET_WIDTH, H = MOVIE_NET_HEIGHT };
static double time_ms[FRAMES * (MOVIES - 1)];
static unsigned count;
static int compare(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static void measure(Movie movie, u32 first)
{
    static MovieParts parts[3];
    static float light[3][H][W];
    double outline = 0, dark_weight = 0, contrast = 0, motion = 0, moving = 0;
    double energy = 0, weight = 0, edges = 0;
    for (u32 k = 0; k < FRAMES + 2; k++) {
        u32 n = first + k, size;
        movie_stream_to(movie, n * UPDATES_A_FRAME);
        const u8 *data = movie_stream_frame(n, &size);
        assert(data && size);
        int a = (k+1)%3, b = (k+2)%3, c = k%3;
        double begin = now();
        const MovieParts *decoded = movie_window_frame(movie, n);
        assert(decoded);
        parts[c] = *decoded;
        movie_net_begin(&parts[c], movie, n);
        const u32 *frame = movie_net_end();
        assert(frame);
        if (k>=2) time_ms[count++] = now()-begin;
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                u32 p = frame[y*W+x];
                light[c][y][x] = .299f*((p>>16)&255) + .587f*((p>>8)&255) + .114f*(p&255);
            }
        }
        if (k<2) continue;
        for (int y = 0; y < PICTURE_HEIGHT; y++) {
            for (int x = 0; x < MOVIE_WIDTH; x++) {
                float mid = parts[b].bright[y][x];
                float d = fmaxf(fabsf(parts[a].bright[y][x]-mid),fabsf(parts[c].bright[y][x]-mid));
                float w = expf(-d*d/16);
                weight += 16*w;
                // Use the original image to select the same dark contours for every model.
                float low = mid, high = mid;
                for (int r = y-1; r <= y+1; r++) {
                    for (int s = x-1; s <= x+1; s++) {
                        if (r < 0 || s < 0 || r >= PICTURE_HEIGHT || s >= MOVIE_WIDTH) continue;
                        float v = parts[b].bright[r][s];
                        low = fminf(low,v);
                        high = fmaxf(high,v);
                    }
                }
                float dark = low < 72 && high-low > 48 ? expf(-d*d/64) : 0;
                float change = parts[c].bright[y][x] - mid;
                float actual = 0;
                dark_weight += 16*dark;
                for (int j = y*4; j < y*4+4; j++) {
                    for (int i = x*4; i < x*4+4; i++) {
                        float t = light[b][j][i] - .5f*(light[a][j][i]+light[c][j][i]);
                        float g = i ? light[b][j][i]-light[b][j][i-1] : 0;
                        actual += (light[c][j][i]-light[b][j][i])/16;
                        outline += dark*t*t;
                        contrast += dark*g*g;
                        energy += w*t*t;
                        edges += g*g;
                    }
                }
                if (fabsf(change)>24) {
                    motion += fabsf(actual-change);
                    moving++;
                }
            }
        }
    }
    printf("%d %.5f %.5f %.5f %.5f %.5f %.0f\n", movie, sqrt(energy/weight), sqrt(edges/(FRAMES*W*H)),
           sqrt(outline/fmax(1,dark_weight)), sqrt(contrast/fmax(1,dark_weight)), motion/fmax(1,moving), dark_weight);
}

int main(int argc, char **argv)
{
    /* Stretches from all twelve files, including motion across scene changes. */
    static const u32 starts[MOVIES] = {0,147,125,265,425,330,232,151,355,1130,210,1130,210};
    if (argc!=2 || !movie_net_select(atoi(argv[1]))) return 1;
    for (Movie m = MOVIE_OPENING; m < MOVIES; m++) measure(m,starts[m]);
    movie_stream_close();
    movie_net_select(0);
    qsort(time_ms,count,sizeof(double),compare);
    printf("ms median %.2f p95 %.2f max %.2f\n",time_ms[count/2],time_ms[count*95/100],time_ms[count-1]);
}
