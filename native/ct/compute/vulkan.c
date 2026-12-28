// Independent compute queue: the movie worker never submits to the renderer's
// graphics queue. Only the input and final picture cross the host boundary.
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include "network.h"

extern void *host_vulkan_loader(void);
#define COMMANDS(X) \
 X(DestroyInstance) X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) \
 X(GetPhysicalDeviceQueueFamilyProperties) X(GetPhysicalDeviceMemoryProperties) \
 X(CreateDevice) X(DestroyDevice) X(GetDeviceQueue) X(CreateBuffer) X(DestroyBuffer) \
 X(GetBufferMemoryRequirements) X(AllocateMemory) X(FreeMemory) X(BindBufferMemory) \
 X(MapMemory) X(UnmapMemory) X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) \
 X(CreatePipelineLayout) X(DestroyPipelineLayout) X(CreateShaderModule) X(DestroyShaderModule) \
 X(CreateComputePipelines) X(DestroyPipeline) X(CreateDescriptorPool) X(DestroyDescriptorPool) \
 X(AllocateDescriptorSets) X(UpdateDescriptorSets) X(CreateCommandPool) X(DestroyCommandPool) \
 X(AllocateCommandBuffers) X(BeginCommandBuffer) X(EndCommandBuffer) X(CmdCopyBuffer) \
 X(CmdPipelineBarrier) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdDispatch) \
 X(QueueSubmit) X(QueueWaitIdle)
#define DECLARE(name) static PFN_vk##name vk##name;
COMMANDS(DECLARE)
#define OK(call) do { if ((call) != VK_SUCCESS) return 0; } while (0)
#define INFO(kind) .sType = VK_STRUCTURE_TYPE_##kind

enum { PARAMS = NET_BUFFERS, COUNT, STRIDE = 256 };
typedef struct Gpu {
    Network net;
    VkInstance instance;
    VkDevice device;
    VkQueue queue;
    VkPhysicalDeviceMemoryProperties memory;
    VkBuffer buf[COUNT];
    VkDeviceMemory mem[COUNT];
    void *mapped[COUNT];
    float *input;                       // the caller's: mapped memory can be very slow to read
    VkDescriptorSetLayout layout;
    VkDescriptorPool descriptors;
    VkShaderModule module;
    VkPipelineLayout pipeline_layout;
    VkPipeline pipeline;
    VkCommandPool pool;
    VkCommandBuffer upload, run;
} Gpu;

static int open_device(Gpu *g, unsigned *family)
{
    static PFN_vkGetInstanceProcAddr get;
    if (!get) get = (PFN_vkGetInstanceProcAddr)host_vulkan_loader();
    if (!get) return 0;
    PFN_vkCreateInstance create = (PFN_vkCreateInstance)get(NULL,"vkCreateInstance");
    if (!create) return 0;
    VkInstanceCreateInfo info = {INFO(INSTANCE_CREATE_INFO)};
#ifdef __APPLE__
    const char *portability = "VK_KHR_portability_enumeration";
    info.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    info.enabledExtensionCount = 1;
    info.ppEnabledExtensionNames = &portability;
#endif
    OK(create(&info,NULL,&g->instance));
#define LOAD(name) vk##name = (PFN_vk##name)get(g->instance,"vk" #name); if (!vk##name) return 0;
    COMMANDS(LOAD)
    uint32_t n = 0;
    OK(vkEnumeratePhysicalDevices(g->instance,&n,NULL));
    if (!n || n>32) return 0;
    VkPhysicalDevice devices[32], best = VK_NULL_HANDLE;
    OK(vkEnumeratePhysicalDevices(g->instance,&n,devices));
    int rank = 0;
    for (unsigned i=0; i<n; i++) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i],&props);
        if (props.deviceType==VK_PHYSICAL_DEVICE_TYPE_CPU) continue;
        int score = props.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
        uint32_t count = 32;
        VkQueueFamilyProperties queues[32];
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&count,queues);
        for (unsigned j=0; j<count && score>rank; j++) {
            if (queues[j].queueFlags & VK_QUEUE_COMPUTE_BIT) {
                best = devices[i];
                *family = j;
                rank = score;
            }
        }
    }
    if (!best) return 0;
    vkGetPhysicalDeviceMemoryProperties(best,&g->memory);
    float priority = 1;
    VkDeviceQueueCreateInfo q = {INFO(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=*family,
                                  .queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo d = {INFO(DEVICE_CREATE_INFO),.queueCreateInfoCount=1,.pQueueCreateInfos=&q};
#ifdef __APPLE__
    const char *subset = "VK_KHR_portability_subset";
    d.enabledExtensionCount = 1;
    d.ppEnabledExtensionNames = &subset;
#endif
    OK(vkCreateDevice(best,&d,NULL,&g->device));
    vkGetDeviceQueue(g->device,*family,0,&g->queue);
    return 1;
}

static int buffer(Gpu *g, int i)
{
    VkDevice dev = g->device;
    VkBufferCreateInfo b = {INFO(BUFFER_CREATE_INFO),
        .size=i==PARAMS ? STRIDE*NET_LAYERS : g->net.size[i],
        .usage=i==PARAMS ? VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT : VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
    if (i==NET_OUTPUT) b.usage |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    if (i==NET_WEIGHTS) b.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    OK(vkCreateBuffer(dev,&b,NULL,&g->buf[i]));
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(dev,g->buf[i],&r);
    int host = i==NET_INPUT || i==NET_OUTPUT || i==PARAMS;
    VkMemoryPropertyFlags flags = host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
                                       : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    // The picture is read back, so cached memory comes first for it.
    VkMemoryPropertyFlags best = i==NET_OUTPUT ? flags|VK_MEMORY_PROPERTY_HOST_CACHED_BIT : flags;
    for (unsigned k=0; k<2*g->memory.memoryTypeCount; k++) {
        unsigned m = k%g->memory.memoryTypeCount;
        VkMemoryPropertyFlags wanted = k<g->memory.memoryTypeCount ? best : flags;
        if (!(r.memoryTypeBits & (1u<<m)) || (g->memory.memoryTypes[m].propertyFlags & wanted)!=wanted) continue;
        VkMemoryAllocateInfo a = {INFO(MEMORY_ALLOCATE_INFO),.allocationSize=r.size,.memoryTypeIndex=m};
        OK(vkAllocateMemory(dev,&a,NULL,&g->mem[i]));
        OK(vkBindBufferMemory(dev,g->buf[i],g->mem[i],0));
        if (host) OK(vkMapMemory(dev,g->mem[i],0,VK_WHOLE_SIZE,0,&g->mapped[i]));
        return 1;
    }
    return 0;
}

static int submit(Gpu *g, VkCommandBuffer cmd)
{
    VkSubmitInfo info = {INFO(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cmd};
    OK(vkQueueSubmit(g->queue,1,&info,VK_NULL_HANDLE));
    OK(vkQueueWaitIdle(g->queue));
    return 1;
}

static int setup(Gpu *g)
{
    unsigned family = 0;
    if (!open_device(g,&family)) return 0;
    VkDevice d = g->device;
    for (int i=0; i<COUNT; i++) if (!buffer(g,i)) return 0;
    VkDescriptorSetLayoutBinding bindings[5];
    for (int i=0; i<5; i++)
        bindings[i] = (VkDescriptorSetLayoutBinding){.binding=i,.descriptorCount=1,
            .descriptorType=i==4 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .stageFlags=VK_SHADER_STAGE_COMPUTE_BIT};
    VkDescriptorSetLayoutCreateInfo layout = {INFO(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),
        .bindingCount=5,.pBindings=bindings};
    OK(vkCreateDescriptorSetLayout(d,&layout,NULL,&g->layout));
    VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,4*NET_LAYERS},
                                    {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,NET_LAYERS}};
    VkDescriptorPoolCreateInfo pool = {INFO(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=NET_LAYERS,
        .poolSizeCount=2,.pPoolSizes=sizes};
    OK(vkCreateDescriptorPool(d,&pool,NULL,&g->descriptors));
    VkPipelineLayoutCreateInfo pl = {INFO(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&g->layout};
    OK(vkCreatePipelineLayout(d,&pl,NULL,&g->pipeline_layout));
    VkShaderModuleCreateInfo shader = {INFO(SHADER_MODULE_CREATE_INFO),.codeSize=program_end-program,
        .pCode=(const uint32_t *)program};
    OK(vkCreateShaderModule(d,&shader,NULL,&g->module));
    VkComputePipelineCreateInfo pipe = {INFO(COMPUTE_PIPELINE_CREATE_INFO),.layout=g->pipeline_layout,
        .stage={INFO(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_COMPUTE_BIT,
                .module=g->module,.pName="main"}};
    OK(vkCreateComputePipelines(d,VK_NULL_HANDLE,1,&pipe,NULL,&g->pipeline));
    VkCommandPoolCreateInfo cp = {INFO(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=family};
    OK(vkCreateCommandPool(d,&cp,NULL,&g->pool));
    VkCommandBufferAllocateInfo alloc = {INFO(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=g->pool,
        .level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    OK(vkAllocateCommandBuffers(d,&alloc,&g->upload));
    OK(vkAllocateCommandBuffers(d,&alloc,&g->run));
    VkCommandBufferBeginInfo begin = {INFO(COMMAND_BUFFER_BEGIN_INFO)};
    // Use the larger readback buffer to stage the weights once.
    if (g->net.size[NET_WEIGHTS]>g->net.size[NET_OUTPUT]) return 0;
    memcpy(g->mapped[NET_OUTPUT],g->net.weights,g->net.size[NET_WEIGHTS]);
    OK(vkBeginCommandBuffer(g->upload,&begin));
    VkBufferCopy copy = {.size=g->net.size[NET_WEIGHTS]};
    vkCmdCopyBuffer(g->upload,g->buf[NET_OUTPUT],g->buf[NET_WEIGHTS],1,&copy);
    VkMemoryBarrier barrier = {INFO(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,
                               .dstAccessMask=VK_ACCESS_SHADER_READ_BIT};
    vkCmdPipelineBarrier(g->upload,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         0,1,&barrier,0,NULL,0,NULL);
    OK(vkEndCommandBuffer(g->upload));
    if (!submit(g,g->upload)) return 0;
    VkCommandBuffer cmd = g->run;
    OK(vkBeginCommandBuffer(cmd,&begin));
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,g->pipeline);
    for (int i=0; i<NET_LAYERS; i++) {
        Layer *l = &g->net.layers[i];
        memcpy((char *)g->mapped[PARAMS]+i*STRIDE,l,sizeof *l);
        VkDescriptorSet set;
        VkDescriptorSetAllocateInfo sa = {INFO(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=g->descriptors,
            .descriptorSetCount=1,.pSetLayouts=&g->layout};
        OK(vkAllocateDescriptorSets(d,&sa,&set));
        int ids[] = {from[i],NET_WEIGHTS,i==5 ? NET_SKIP : from[i],to[i],PARAMS};
        for (int j=0; j<5; j++) {
            VkDescriptorBufferInfo b = {g->buf[ids[j]],j==4 ? i*STRIDE : 0,j==4 ? sizeof *l : VK_WHOLE_SIZE};
            VkWriteDescriptorSet write = {INFO(WRITE_DESCRIPTOR_SET),.dstSet=set,.dstBinding=j,
                .descriptorCount=1,.descriptorType=bindings[j].descriptorType,.pBufferInfo=&b};
            vkUpdateDescriptorSets(d,1,&write,0,NULL);
        }
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,g->pipeline_layout,0,1,&set,0,NULL);
        vkCmdDispatch(cmd,(l->width+7)/8,(l->height+7)/8,(l->outputs+7)/8);
        barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = i==6 ? VK_ACCESS_HOST_READ_BIT : VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            i==6 ? VK_PIPELINE_STAGE_HOST_BIT : VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&barrier,0,NULL,0,NULL);
    }
    OK(vkEndCommandBuffer(cmd));
    return 1;
}

void movie_gpu_free(void *model)
{
    Gpu *g = model;
    if (!g) return;
    VkDevice d = g->device;
    if (d) {
        vkDestroyCommandPool(d,g->pool,NULL);
        vkDestroyPipeline(d,g->pipeline,NULL);
        vkDestroyShaderModule(d,g->module,NULL);
        vkDestroyPipelineLayout(d,g->pipeline_layout,NULL);
        vkDestroyDescriptorPool(d,g->descriptors,NULL);
        vkDestroyDescriptorSetLayout(d,g->layout,NULL);
        for (int i=0; i<COUNT; i++) {
            if (g->mapped[i]) vkUnmapMemory(d,g->mem[i]);
            vkDestroyBuffer(d,g->buf[i],NULL);
            vkFreeMemory(d,g->mem[i],NULL);
        }
        vkDestroyDevice(d,NULL);
    }
    if (g->instance && vkDestroyInstance) vkDestroyInstance(g->instance,NULL);
    free(g->input);
    free(g);
}

void *movie_gpu_new(int w, int h, unsigned width, float **input)
{
    Gpu *g = calloc(1,sizeof *g);
    if (!g || !network_init(&g->net,w,h,width) || !(g->input = malloc(g->net.size[NET_INPUT])) || !setup(g)) {
        movie_gpu_free(g);
        return NULL;
    }
    *input = g->input;
    return g;
}

const float *movie_gpu_run(void *model)
{
    Gpu *g = model;
    memcpy(g->mapped[NET_INPUT],g->input,g->net.size[NET_INPUT]);
    return submit(g,g->run) ? g->mapped[NET_OUTPUT] : NULL;
}
