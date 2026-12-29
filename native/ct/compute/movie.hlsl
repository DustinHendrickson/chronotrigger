// NHWC activations, HWIO filters. One group produces an 8x8 tile of 32
// channels. A lane reuses four weights across eight adjacent output pixels.
#ifdef TYPED_BUFFERS
#define StructuredBuffer Buffer
#define RWStructuredBuffer RWBuffer
#endif
StructuredBuffer<float4> source : register(t0);
StructuredBuffer<float4> filters : register(t1);
StructuredBuffer<float4> residual : register(t2);
RWStructuredBuffer<float4> result : register(u3);
cbuffer Layer : register(b4) {
    uint width, height, inputs, outputs; // channels in groups of four
    uint weights, bias, layer, reserved;
};

#ifndef DIRECT_READ
groupshared float4 tile[400]; // 10x10 including the convolution halo, 16 channels
#endif
[numthreads(8,8,1)]
void main(uint3 group : SV_GroupID, uint3 lane : SV_GroupThreadID, uint index : SV_GroupIndex) {
    uint out4 = group.z * 8 + lane.x;
    uint channel = min(out4,outputs-1);
    float4 sum[8];
    [unroll] for (uint p=0;p<8;p++) sum[p] = filters[bias+channel];
    [loop] for (uint base=0;base<inputs;base+=4) {
#ifndef DIRECT_READ
        [loop] for (uint i=index;i<400;i+=64) {
            uint x = group.x*8 + (i/4)%10 - 1;
            uint y = group.y*8 + i/40 - 1;
            uint k = base + i%4;
            float4 value = 0;
            if (x<width && y<height && k<inputs) value = source[(y*width+x)*inputs+k];
            tile[i] = value;
        }
        GroupMemoryBarrierWithGroupSync();
#endif
        [loop] for (uint tap=0;tap<9;tap++) {
            [loop] for (uint j=0;j<4 && base+j<inputs;j++) {
                uint w = weights + (tap*inputs+base+j)*4*outputs + channel;
                float4 a=filters[w], b=filters[w+outputs], c=filters[w+2*outputs], d=filters[w+3*outputs];
                uint pos = ((lane.y+tap/3)*10 + tap%3)*4 + j;
                [unroll] for (uint q=0;q<8;q++) {
#ifdef DIRECT_READ
                    uint sx = group.x*8 + q + tap%3 - 1;
                    uint sy = group.y*8 + lane.y + tap/3 - 1;
                    float4 v = 0;
                    if (sx<width && sy<height) v = source[(sy*width+sx)*inputs+base+j];
#else
                    float4 v = tile[pos+4*q];
#endif
                    sum[q] += v.x*a;
                    sum[q] += v.y*b;
                    sum[q] += v.z*c;
                    sum[q] += v.w*d;
                }
            }
        }
#ifndef DIRECT_READ
        GroupMemoryBarrierWithGroupSync();
#endif
    }
    uint row = group.y*8+lane.y;
    if (out4<outputs && row<height) {
        [unroll] for (uint r=0;r<8;r++) {
            uint col = group.x*8+r;
            uint dst = (row*width+col)*outputs+out4;
            float4 v = sum[r];
            if (layer>=1 && layer<=4) v = max(v,0.0);
            if (layer==5) v += residual[dst];
            if (col<width) result[dst] = v;
        }
    }
}
