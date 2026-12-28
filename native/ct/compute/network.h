#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "movie/movie_gpu.h"

enum { NET_INPUT, NET_SKIP, NET_A, NET_B, NET_OUTPUT, NET_WEIGHTS, NET_BUFFERS, NET_LAYERS = MOVIE_GPU_LAYERS };
typedef struct Layer {
    uint32_t width, height, inputs, outputs, weights, bias, layer, reserved;
} Layer;

typedef struct Network {
    Layer layers[NET_LAYERS];
    size_t size[NET_BUFFERS];
    const void *weights;
} Network;

static const int from[NET_LAYERS] = {NET_INPUT, NET_SKIP, NET_A, NET_B, NET_A, NET_B, NET_A};
static const int to[NET_LAYERS] = {NET_SKIP, NET_A, NET_B, NET_A, NET_B, NET_A, NET_OUTPUT};
int network_init(Network *net, int w, int h, unsigned width);
extern const unsigned char program[], program_end[];
