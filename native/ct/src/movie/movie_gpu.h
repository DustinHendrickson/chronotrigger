#pragma once

/* The graph owns both shared buffers until it is released. */
void *movie_gpu_new(int w, int h, unsigned expected, float **input);
const float *movie_gpu_run(void *model);
void movie_gpu_free(void *model);
