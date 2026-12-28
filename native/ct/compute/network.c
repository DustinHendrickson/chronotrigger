#include "network.h"

// Embed the exact same model files as Metal in the executable, including
// Android shared libraries and the builder's data-free packages.
#if defined(_WIN32)
#define SECTION ".section .rdata,\"dr\"\n"
#elif defined(__APPLE__)
#define SECTION ".section __TEXT,__const\n"
#else
#define SECTION ".section .rodata\n"
#endif
#define NAME1(x) #x
#define NAME(x) NAME1(x)
#define PREFIX NAME(__USER_LABEL_PREFIX__)
#define EMBED(name,path) __asm__(SECTION ".p2align 4\n.globl " PREFIX #name "\n" PREFIX #name ":\n" \
    ".incbin \"" path "\"\n.globl " PREFIX #name "_end\n" PREFIX #name "_end:\n.text"); \
    extern const unsigned char name[],name##_end[]
EMBED(ct96, MODEL_DIR "c96.bin");
EMBED(ct160, MODEL_DIR "c160.bin");
EMBED(program, MOVIE_PROGRAM);
#ifdef CT_D3D12
EMBED(movie_dxil, MOVIE_DXIL);
#endif

int network_init(Network *n, int w, int h, unsigned width)
{
    if ((width != 96 && width != 160) || w != 320 || h != 178) return 0;
    const unsigned char *bytes = width == 96 ? ct96 : ct160;
    const unsigned char *end = width == 96 ? ct96_end : ct160_end;
    uint32_t head[3]; // channels, layers, inputs
    enum { HEAD = 4+sizeof head };
    if (end-bytes < HEAD || memcmp(bytes,"CT4F",4)) return 0;
    memcpy(head,bytes+4,sizeof head);
    if (head[0] != width || head[1] != NET_LAYERS || head[2] != MOVIE_GPU_INPUTS) return 0;
    n->weights = bytes+HEAD;
    unsigned offset = 0;
    for (unsigned i=0; i<NET_LAYERS; i++) {
        unsigned ci = i ? width : MOVIE_GPU_INPUTS, co = i==NET_LAYERS-1 ? MOVIE_GPU_OUTPUTS : width;
        unsigned bias = offset + 9*ci*co/4;
        n->layers[i] = (Layer){w,h,ci/4,co/4,offset,bias,i,0};
        offset = bias + co/4;
        n->size[from[i]] = w*h*ci*sizeof(float);
        n->size[to[i]] = w*h*co*sizeof(float);
    }
    n->size[NET_WEIGHTS] = offset*16;
    return n->size[NET_WEIGHTS] == (size_t)(end-bytes-HEAD);
}
