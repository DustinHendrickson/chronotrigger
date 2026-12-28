#pragma once

/* What goes in for a dot: five frames of four numbers, the picture drawn last and how many frames that stands for.
   What comes out is the dot's picture. movie_net.c has both. */
enum { MOVIE_GPU_INPUTS = 48, MOVIE_GPU_OUTPUTS = 24, MOVIE_GPU_LAYERS = 7 };

/* The graph owns both shared buffers until it is released. */
void *movie_gpu_new(int w, int h, unsigned expected, float **input);
const float *movie_gpu_run(void *model);
void movie_gpu_free(void *model);
