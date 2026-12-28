// Use precompiled DXIL on D3D12 and the same HLSL compiled as CS 5.0 on D3D11. All resources
// belong to the movie worker, including the queue and readback buffer.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <d3d11.h>
#ifdef CT_D3D12
#include <d3d12.h>
#endif
#include <d3dcompiler.h>
#include <stdio.h>
#include "network.h"

#define CHECK(call) do { HRESULT status = (call); if (FAILED(status)) { fprintf(stderr,"movie: %s failed (%08lx)\n", #call, (unsigned long)status); return 0; } } while (0)
#define DROP(obj) do { if (obj) IUnknown_Release((IUnknown *)(obj)); } while (0)

typedef struct Gpu {
    Network net;
    float *input;
    HMODULE compiler;
    ID3DBlob *code;
    ID3D11Device *dev;
    ID3D11DeviceContext *ctx;
    ID3D11ComputeShader *shader;
    ID3D11Buffer *buf[NET_BUFFERS], *params[NET_LAYERS], *readback;
    ID3D11ShaderResourceView *srv[NET_BUFFERS];
    ID3D11UnorderedAccessView *uav[NET_BUFFERS];
    int mapped;
#ifdef CT_D3D12
    HMODULE dll;
    ID3D12Device *device;
    ID3D12CommandQueue *queue;
    ID3D12CommandAllocator *allocator;
    ID3D12GraphicsCommandList *list;
    ID3D12Fence *fence;
    HANDLE event;
    UINT64 serial;
    ID3D12RootSignature *signature;
    ID3D12PipelineState *pipeline;
    ID3D12Resource *storage[NET_BUFFERS], *read;
    float *output;
#endif
} Gpu;

static int compile(Gpu *g)
{
    g->compiler = LoadLibraryA("d3dcompiler_47.dll");
    if (!g->compiler) return 0;
    pD3DCompile fn = (pD3DCompile)(void (*)(void))GetProcAddress(g->compiler,"D3DCompile");
    if (!fn) return 0;
    ID3DBlob *errors = NULL;
    D3D_SHADER_MACRO typed[] = {{"TYPED_BUFFERS","1"},{NULL,NULL}};
    HRESULT hr = fn(program,program_end-program,"movie.hlsl",typed,NULL,"main","cs_5_0",
                    D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&g->code,&errors);
    // Some compatibility compilers cannot address group-shared arrays.
    if (FAILED(hr)) {
        DROP(errors);
        errors = NULL;
        D3D_SHADER_MACRO direct[] = {{"TYPED_BUFFERS","1"},{"DIRECT_READ","1"},{NULL,NULL}};
        hr = fn(program,program_end-program,"movie.hlsl",direct,NULL,"main","cs_5_0",
                D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&g->code,&errors);
    }
    if (errors) {
        fprintf(stderr,"movie: %s\n",(const char *)ID3D10Blob_GetBufferPointer(errors));
        DROP(errors);
    }
    return SUCCEEDED(hr);
}

static int setup11(Gpu *g)
{
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    CHECK(D3D11CreateDevice(NULL,D3D_DRIVER_TYPE_HARDWARE,NULL,0,&level,1,D3D11_SDK_VERSION,
                           &g->dev,NULL,&g->ctx));
    CHECK(ID3D11Device_CreateComputeShader(g->dev,ID3D10Blob_GetBufferPointer(g->code),
          ID3D10Blob_GetBufferSize(g->code),NULL,&g->shader));
    for (int i=0; i<NET_BUFFERS; i++) {
        int reads = i!=NET_OUTPUT, writes = i!=NET_INPUT && i!=NET_WEIGHTS;
        D3D11_BUFFER_DESC b = {.ByteWidth=g->net.size[i],.Usage=D3D11_USAGE_DEFAULT,
            .BindFlags=(reads ? D3D11_BIND_SHADER_RESOURCE : 0) | (writes ? D3D11_BIND_UNORDERED_ACCESS : 0)};
        D3D11_SUBRESOURCE_DATA data = {.pSysMem=g->net.weights};
        CHECK(ID3D11Device_CreateBuffer(g->dev,&b,i==NET_WEIGHTS ? &data : NULL,&g->buf[i]));
        if (reads) {
            D3D11_SHADER_RESOURCE_VIEW_DESC v = {.ViewDimension=D3D11_SRV_DIMENSION_BUFFER};
            v.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
            v.Buffer.NumElements = b.ByteWidth/16;
            CHECK(ID3D11Device_CreateShaderResourceView(g->dev,(ID3D11Resource *)g->buf[i],&v,&g->srv[i]));
        }
        if (writes) {
            D3D11_UNORDERED_ACCESS_VIEW_DESC v = {.ViewDimension=D3D11_UAV_DIMENSION_BUFFER};
            v.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
            v.Buffer.NumElements = b.ByteWidth/16;
            CHECK(ID3D11Device_CreateUnorderedAccessView(g->dev,(ID3D11Resource *)g->buf[i],&v,&g->uav[i]));
        }
    }
    for (int i=0; i<NET_LAYERS; i++) {
        D3D11_BUFFER_DESC b = {.ByteWidth=sizeof(Layer),.Usage=D3D11_USAGE_IMMUTABLE,
                               .BindFlags=D3D11_BIND_CONSTANT_BUFFER};
        D3D11_SUBRESOURCE_DATA data = {.pSysMem=&g->net.layers[i]};
        CHECK(ID3D11Device_CreateBuffer(g->dev,&b,&data,&g->params[i]));
    }
    D3D11_BUFFER_DESC read = {.ByteWidth=g->net.size[NET_OUTPUT],.Usage=D3D11_USAGE_STAGING,
                              .CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    CHECK(ID3D11Device_CreateBuffer(g->dev,&read,NULL,&g->readback));
    g->input = malloc(g->net.size[NET_INPUT]);
    return g->input!=NULL;
}

static const float *run11(Gpu *g)
{
    ID3D11DeviceContext *ctx = g->ctx;
    if (g->mapped) ID3D11DeviceContext_Unmap(ctx,(ID3D11Resource *)g->readback,0);
    g->mapped = 0;
    ID3D11DeviceContext_UpdateSubresource(ctx,(ID3D11Resource *)g->buf[NET_INPUT],0,NULL,g->input,0,0);
    ID3D11DeviceContext_CSSetShader(ctx,g->shader,NULL,0);
    for (int i=0; i<NET_LAYERS; i++) {
        Layer *l = &g->net.layers[i];
        ID3D11ShaderResourceView *views[] = {g->srv[from[i]],g->srv[NET_WEIGHTS],g->srv[NET_SKIP]};
        if (!i) views[2] = views[0];
        ID3D11DeviceContext_CSSetShaderResources(ctx,0,3,views);
        ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx,3,1,&g->uav[to[i]],NULL);
        ID3D11DeviceContext_CSSetConstantBuffers(ctx,4,1,&g->params[i]);
        ID3D11DeviceContext_Dispatch(ctx,(l->width+7)/8,(l->height+7)/8,(l->outputs+7)/8);
        ID3D11UnorderedAccessView *none = NULL;
        ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx,3,1,&none,NULL);
    }
    ID3D11DeviceContext_CopyResource(ctx,(ID3D11Resource *)g->readback,(ID3D11Resource *)g->buf[NET_OUTPUT]);
    D3D11_MAPPED_SUBRESOURCE view;
    if (FAILED(ID3D11DeviceContext_Map(ctx,(ID3D11Resource *)g->readback,0,D3D11_MAP_READ,0,&view))) return NULL;
    g->mapped = 1;
    return view.pData;
}

#ifdef CT_D3D12
extern const char *rr_name(void);
extern const unsigned char movie_dxil[], movie_dxil_end[];

static int resource(Gpu *g, size_t bytes, D3D12_HEAP_TYPE heap, D3D12_RESOURCE_STATES state,
                    int writable, ID3D12Resource **out)
{
    D3D12_HEAP_PROPERTIES h = {.Type=heap,.CreationNodeMask=1,.VisibleNodeMask=1};
    D3D12_RESOURCE_DESC b = {.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER,.Width=bytes,.Height=1,
        .DepthOrArraySize=1,.MipLevels=1,.SampleDesc.Count=1,.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
        .Flags=writable ? D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS : 0};
    CHECK(ID3D12Device_CreateCommittedResource(g->device,&h,D3D12_HEAP_FLAG_NONE,&b,state,NULL,
                                              &IID_ID3D12Resource,(void **)out));
    return 1;
}

static void transition(Gpu *g, int id, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER barrier = {.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION};
    barrier.Transition = (D3D12_RESOURCE_TRANSITION_BARRIER){g->storage[id],0,before,after};
    ID3D12GraphicsCommandList_ResourceBarrier(g->list,1,&barrier);
}

static int execute(Gpu *g)
{
    ID3D12CommandList *list = (ID3D12CommandList *)g->list;
    ID3D12CommandQueue_ExecuteCommandLists(g->queue,1,&list);
    ++g->serial;
    CHECK(ID3D12CommandQueue_Signal(g->queue,g->fence,g->serial));
    CHECK(ID3D12Fence_SetEventOnCompletion(g->fence,g->serial,g->event));
    return WaitForSingleObject(g->event,INFINITE)==WAIT_OBJECT_0 &&
           ID3D12Fence_GetCompletedValue(g->fence)==g->serial;
}

static int setup12(Gpu *g)
{
    g->dll = LoadLibraryA("d3d12.dll");
    if (!g->dll) return 0;
    PFN_D3D12_CREATE_DEVICE create = (PFN_D3D12_CREATE_DEVICE)(void (*)(void))GetProcAddress(g->dll,"D3D12CreateDevice");
    PFN_D3D12_SERIALIZE_ROOT_SIGNATURE serialize = (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)(void (*)(void))
        GetProcAddress(g->dll,"D3D12SerializeRootSignature");
    if (!create || !serialize) return 0;
    CHECK(create(NULL,D3D_FEATURE_LEVEL_11_0,&IID_ID3D12Device,(void **)&g->device));
    D3D12_COMMAND_QUEUE_DESC q = {.Type=D3D12_COMMAND_LIST_TYPE_COMPUTE};
    CHECK(ID3D12Device_CreateCommandQueue(g->device,&q,&IID_ID3D12CommandQueue,(void **)&g->queue));
    CHECK(ID3D12Device_CreateCommandAllocator(g->device,q.Type,&IID_ID3D12CommandAllocator,(void **)&g->allocator));
    CHECK(ID3D12Device_CreateFence(g->device,0,D3D12_FENCE_FLAG_NONE,&IID_ID3D12Fence,(void **)&g->fence));
    g->event = CreateEventA(NULL,FALSE,FALSE,NULL);
    if (!g->event) return 0;
    D3D12_ROOT_PARAMETER params[5] = {0};
    for (int i=0; i<4; i++) {
        params[i].ParameterType = i==3 ? D3D12_ROOT_PARAMETER_TYPE_UAV : D3D12_ROOT_PARAMETER_TYPE_SRV;
        params[i].Descriptor.ShaderRegister = i;
    }
    params[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[4].Constants = (D3D12_ROOT_CONSTANTS){4,0,sizeof(Layer)/4};
    D3D12_ROOT_SIGNATURE_DESC desc = {.NumParameters=5,.pParameters=params};
    ID3DBlob *blob = NULL;
    CHECK(serialize(&desc,D3D_ROOT_SIGNATURE_VERSION_1,&blob,NULL));
    HRESULT hr = ID3D12Device_CreateRootSignature(g->device,0,ID3D10Blob_GetBufferPointer(blob),
        ID3D10Blob_GetBufferSize(blob),&IID_ID3D12RootSignature,(void **)&g->signature);
    DROP(blob);
    CHECK(hr);
    D3D12_COMPUTE_PIPELINE_STATE_DESC pso = {.pRootSignature=g->signature,
        .CS={movie_dxil,movie_dxil_end-movie_dxil}};
    CHECK(ID3D12Device_CreateComputePipelineState(g->device,&pso,&IID_ID3D12PipelineState,(void **)&g->pipeline));
    CHECK(ID3D12Device_CreateCommandList(g->device,0,q.Type,g->allocator,g->pipeline,
          &IID_ID3D12GraphicsCommandList,(void **)&g->list));
    const D3D12_RESOURCE_STATES srv = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    const D3D12_RESOURCE_STATES uav = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    for (int i=NET_SKIP; i<=NET_OUTPUT; i++)
        if (!resource(g,g->net.size[i],D3D12_HEAP_TYPE_DEFAULT,srv,1,&g->storage[i])) return 0;
    // Reuse the upload heap for input after the single filter upload.
    size_t bytes = g->net.size[NET_WEIGHTS];
    if (bytes<g->net.size[NET_INPUT]) bytes = g->net.size[NET_INPUT];
    if (!resource(g,bytes,D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ,0,&g->storage[NET_INPUT]) ||
        !resource(g,g->net.size[NET_WEIGHTS],D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COPY_DEST,0,&g->storage[NET_WEIGHTS]) ||
        !resource(g,g->net.size[NET_OUTPUT],D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST,0,&g->read)) return 0;
    D3D12_RANGE empty = {0,0};
    void *upload;
    CHECK(ID3D12Resource_Map(g->storage[NET_INPUT],0,&empty,&upload));
    memcpy(upload,g->net.weights,g->net.size[NET_WEIGHTS]);
    ID3D12GraphicsCommandList_CopyBufferRegion(g->list,g->storage[NET_WEIGHTS],0,g->storage[NET_INPUT],0,g->net.size[NET_WEIGHTS]);
    transition(g,NET_WEIGHTS,D3D12_RESOURCE_STATE_COPY_DEST,srv);
    CHECK(ID3D12GraphicsCommandList_Close(g->list));
    if (!execute(g)) return 0;
    CHECK(ID3D12CommandAllocator_Reset(g->allocator));
    CHECK(ID3D12GraphicsCommandList_Reset(g->list,g->allocator,g->pipeline));
    ID3D12GraphicsCommandList_SetComputeRootSignature(g->list,g->signature);
    for (int i=0; i<NET_LAYERS; i++) {
        Layer *l = &g->net.layers[i];
        transition(g,to[i],srv,uav);
        int ids[] = {from[i],NET_WEIGHTS,i==5 ? NET_SKIP : from[i]};
        for (int j=0; j<3; j++)
            ID3D12GraphicsCommandList_SetComputeRootShaderResourceView(g->list,j,
                ID3D12Resource_GetGPUVirtualAddress(g->storage[ids[j]]));
        ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(g->list,3,
            ID3D12Resource_GetGPUVirtualAddress(g->storage[to[i]]));
        ID3D12GraphicsCommandList_SetComputeRoot32BitConstants(g->list,4,sizeof *l/4,l,0);
        ID3D12GraphicsCommandList_Dispatch(g->list,(l->width+7)/8,(l->height+7)/8,(l->outputs+7)/8);
        transition(g,to[i],uav,srv);
    }
    transition(g,NET_OUTPUT,srv,D3D12_RESOURCE_STATE_COPY_SOURCE);
    ID3D12GraphicsCommandList_CopyResource(g->list,g->read,g->storage[NET_OUTPUT]);
    transition(g,NET_OUTPUT,D3D12_RESOURCE_STATE_COPY_SOURCE,srv);
    CHECK(ID3D12GraphicsCommandList_Close(g->list));
    CHECK(ID3D12Resource_Map(g->read,0,NULL,(void **)&g->output));
    // Keep the history filter's reads off write-combined upload memory.
    g->input = malloc(g->net.size[NET_INPUT]);
    ID3D12Resource_Unmap(g->storage[NET_INPUT],0,NULL);
    return g->input!=NULL;
}
#endif

void movie_gpu_free(void *model)
{
    Gpu *g = model;
    if (!g) return;
#ifdef CT_D3D12
    if (g->output) ID3D12Resource_Unmap(g->read,0,NULL);
    DROP(g->list); DROP(g->allocator); DROP(g->pipeline); DROP(g->signature);
    DROP(g->queue); DROP(g->fence); DROP(g->read);
    for (int i=0; i<NET_BUFFERS; i++) DROP(g->storage[i]);
    if (g->event) CloseHandle(g->event);
    DROP(g->device);
    if (g->dll) FreeLibrary(g->dll);
#endif
    if (g->mapped) ID3D11DeviceContext_Unmap(g->ctx,(ID3D11Resource *)g->readback,0);
    DROP(g->ctx); DROP(g->shader); DROP(g->readback);
    for (int i=0; i<NET_BUFFERS; i++) {
        DROP(g->srv[i]); DROP(g->uav[i]); DROP(g->buf[i]);
    }
    for (int i=0; i<NET_LAYERS; i++) DROP(g->params[i]);
    DROP(g->dev); DROP(g->code);
    if (g->compiler) FreeLibrary(g->compiler);
    free(g->input);
    free(g);
}

void *movie_gpu_new(int w, int h, unsigned width, float **input)
{
    Gpu *g = calloc(1,sizeof *g);
    if (!g || !network_init(&g->net,w,h,width)) goto fail;
#ifdef CT_D3D12
    if (strcmp(rr_name(),"d3d12")==0) {
        if (!setup12(g)) goto fail;
    } else
#endif
    if (!compile(g) || !setup11(g)) goto fail;
    *input = g->input;
    return g;
fail:
    movie_gpu_free(g);
    return NULL;
}

const float *movie_gpu_run(void *model)
{
    Gpu *g = model;
#ifdef CT_D3D12
    if (g->device) {
        D3D12_RANGE empty = {0,0};
        void *upload;
        if (FAILED(ID3D12Resource_Map(g->storage[NET_INPUT],0,&empty,&upload))) return NULL;
        memcpy(upload,g->input,g->net.size[NET_INPUT]);
        ID3D12Resource_Unmap(g->storage[NET_INPUT],0,NULL);
        return execute(g) ? g->output : NULL;
    }
#endif
    return run11(g);
}
