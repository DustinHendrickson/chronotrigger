#import <MetalPerformanceShadersGraph/MetalPerformanceShadersGraph.h>
#include "movie/movie_gpu.h"

#define MODEL(width) __asm__(".section __TEXT,__const\n.p2align 4\n_ct" #width ":\n" \
    ".incbin \"" MODEL_DIR "c" #width ".bin\"\n_ct" #width "_end:\n.text"); \
    extern const unsigned char ct##width[], ct##width##_end[]
MODEL(96);
MODEL(160);

@interface FilmGraph : NSObject {
@public
    MPSGraph *graph;
    id<MTLCommandQueue> queue;
    id<MTLBuffer> input, output;
    MPSGraphTensorDataDictionary *feeds, *results;
}
@end
@implementation FilmGraph
@end

const float *movie_gpu_run(void *model)
{
    @autoreleasepool {
        FilmGraph *g = (__bridge FilmGraph *)model;
        @try {
            [g->graph runWithMTLCommandQueue:g->queue feeds:g->feeds targetOperations:nil
                         resultsDictionary:g->results];
            return g->output.contents;
        } @catch (NSException *error) {
            NSLog(@"Film GPU execution failed: %@", error.reason);
            return NULL;
        }
    }
}

void *movie_gpu_new(int w, int h, unsigned expected, float **input)
{
    @autoreleasepool {
        @try {
            const unsigned char *start = expected == 96 ? ct96 : ct160;
            const unsigned char *end = expected == 96 ? ct96_end : ct160_end;
            NSData *data = [NSData dataWithBytesNoCopy:(void *)start length:end-start freeWhenDone:NO];
            if (data.length < 8 || memcmp(data.bytes, "CT4Y", 4)) return NULL;
            uint32_t width;
            memcpy(&width, (const char *)data.bytes + 4, 4);
            if (width != expected || (width != 96 && width != 160)) return NULL;
            NSUInteger count = 9*width*(4+5*width+24) + 6*width+24;
            if (data.length != 8+count*sizeof(float)) return NULL;
            id<MTLDevice> device = MTLCreateSystemDefaultDevice();
            if (!device) return NULL;
            FilmGraph *g = [FilmGraph new];
            g->queue = [device newCommandQueue];
            g->input = [device newBufferWithLength:w*h*4*sizeof(float) options:MTLResourceStorageModeShared];
            g->output = [device newBufferWithLength:w*h*24*sizeof(float) options:MTLResourceStorageModeShared];
            if (!g->queue || !g->input || !g->output) return NULL;
            MPSGraph *graph = g->graph = [MPSGraph new];
            MPSGraphConvolution2DOpDescriptor *desc =
                [MPSGraphConvolution2DOpDescriptor descriptorWithStrideInX:1 strideInY:1
                    dilationRateInX:1 dilationRateInY:1 groups:1 paddingLeft:1 paddingRight:1
                    paddingTop:1 paddingBottom:1 paddingStyle:MPSGraphPaddingStyleExplicit
                    dataLayout:MPSGraphTensorNamedDataLayoutNHWC weightsLayout:MPSGraphTensorNamedDataLayoutHWIO];
            MPSGraphTensor *x = [graph placeholderWithShape:@[@1,@(h),@(w),@4] dataType:MPSDataTypeFloat32 name:nil];
            MPSGraphTensor *t = x, *skip = nil;
            NSUInteger offset = 8;
            for (int layer = 0; layer < 7; layer++) {
                NSUInteger ci = layer ? width : 4, co = layer == 6 ? 24 : width;
                NSUInteger size = 9*ci*co*sizeof(float);
                MPSGraphTensor *weights = [graph constantWithData:[data subdataWithRange:NSMakeRange(offset,size)]
                    shape:@[@3,@3,@(ci),@(co)] dataType:MPSDataTypeFloat32];
                offset += size;
                MPSGraphTensor *bias = [graph constantWithData:[data subdataWithRange:NSMakeRange(offset,4*co)]
                    shape:@[@(co)] dataType:MPSDataTypeFloat32];
                offset += 4*co;
                t = [graph convolution2DWithSourceTensor:t weightsTensor:weights descriptor:desc name:nil];
                t = [graph additionWithPrimaryTensor:t secondaryTensor:bias name:nil];
                if (!layer) skip = t;
                else if (layer < 5) t = [graph reLUWithTensor:t name:nil];
                else if (layer == 5) t = [graph additionWithPrimaryTensor:t secondaryTensor:skip name:nil];
            }
            g->feeds = @{x:[[MPSGraphTensorData alloc] initWithMTLBuffer:g->input shape:x.shape dataType:MPSDataTypeFloat32]};
            g->results = @{t:[[MPSGraphTensorData alloc] initWithMTLBuffer:g->output shape:t.shape dataType:MPSDataTypeFloat32]};
            /* Compile during movie setup so the first enhanced frame does not stall playback. */
            if (!movie_gpu_run((__bridge void *)g)) return NULL;
            *input = g->input.contents;
            return (__bridge_retained void *)g;
        } @catch (NSException *error) {
            NSLog(@"Film GPU setup failed: %@", error.reason);
            return NULL;
        }
    }
}

void movie_gpu_free(void *model)
{
    if (model) CFRelease(model);
}
