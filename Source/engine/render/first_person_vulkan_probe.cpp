#include "engine/render/first_person_vulkan_probe.hpp"

#if defined(FP_VULKAN_PROBE)
#define VK_NO_PROTOTYPES
#ifdef __ANDROID__
#define VK_USE_PLATFORM_ANDROID_KHR
#include <android/native_window.h>
#elif defined(_WIN32)
#define VK_USE_PLATFORM_WIN32_KHR
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <vulkan/vulkan.h>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <memory>
#include <utility>
#include <chrono>
#include "fp_probe_vert.h"
#include "fp_probe_frag.h"
#include "fp_world_vert.h"
#include "fp_world_frag.h"
#include "fp_material_vert.h"
#include "fp_material_frag.h"
#include "fp_ui_frag.h"
#include "engine/render/first_person_native_ui.hpp"
#include "engine/render/first_person_auto_diagnostics.hpp"
#include "engine/render/first_person_world_probe.hpp"
#include "engine/render/first_person_geometry_lab.hpp"
#include "engine/render/first_person_readback.hpp"
#include "engine/render/first_person_direct_contract.hpp"
#include <cstddef>
#if !defined(_WIN32)
#include <dlfcn.h>
#endif

namespace devilution::first_person {
namespace {
constexpr uint32_t Size = 64;
using ProfileClock=std::chrono::steady_clock;
double ProfileElapsed(ProfileClock::time_point start)
{
    return std::chrono::duration<double,std::milli>(ProfileClock::now()-start).count();
}
void Check(VkResult result, const char *stage)
{
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(stage) + ": VkResult " + std::to_string(int(result)));
}
template<class T> void Require(T ptr, const char *name)
{
    if (!ptr) throw std::runtime_error(std::string("Missing ") + name);
}

#define INSTANCE_FUNCTIONS(X) \
 X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) \
 X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkGetPhysicalDeviceFormatProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr)
#define DEVICE_FUNCTIONS(X) \
 X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) \
 X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkAllocateMemory) X(vkFreeMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) \
 X(vkCreateRenderPass) X(vkDestroyRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
 X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) \
 X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCreateBuffer) X(vkDestroyBuffer) \
 X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkCreateCommandPool) X(vkDestroyCommandPool) \
 X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdBeginRenderPass) \
 X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults) \
 X(vkCmdPushConstants) X(vkCmdNextSubpass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDrawIndexed) X(vkCmdDraw) X(vkCmdCopyImageToBuffer) X(vkCmdPipelineBarrier) \
 X(vkCreateFence) X(vkDestroyFence) X(vkResetFences) X(vkResetCommandPool) X(vkQueueSubmit) X(vkWaitForFences) X(vkMapMemory) \
 X(vkUnmapMemory) X(vkInvalidateMappedMemoryRanges) X(vkFlushMappedMemoryRanges) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) \
 X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets)

#if defined(__ANDROID__) || defined(_WIN32)
#include "engine/render/first_person_android_swapchain.inc"
#endif
struct Probe {
#if defined(_WIN32)
    HMODULE loader = nullptr;
#else
    void *loader = nullptr;
#endif
    PFN_vkGetInstanceProcAddr getInstance = nullptr;
#define DECLARE(f) PFN_##f f = nullptr;
    INSTANCE_FUNCTIONS(DECLARE)
    DEVICE_FUNCTIONS(DECLARE)
#undef DECLARE
    VkInstance instance = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkImage image = VK_NULL_HANDLE, depthImage = VK_NULL_HANDLE;
    VkImage indexedImage=VK_NULL_HANDLE;
    VkDeviceMemory indexedMemory=VK_NULL_HANDLE;
    VkImageView indexedView=VK_NULL_HANDLE;
    VkSampler indexedSampler=VK_NULL_HANDLE;
    VkShaderModule uiFrag=VK_NULL_HANDLE;
    VkPipeline uiPipeline=VK_NULL_HANDLE, labPipeline=VK_NULL_HANDLE;
    VkBuffer labBuffer=VK_NULL_HANDLE;
    VkDeviceMemory labMemory=VK_NULL_HANDLE;
    VkDeviceSize labCapacity=0, labAllocation=0;
    uint32_t labMemoryType=0;
    std::shared_ptr<const LabGeometry> uploadedLab;
    VkDeviceMemory depthMemory = VK_NULL_HANDLE, vertexMemory = VK_NULL_HANDLE;
    VkImageView depthView = VK_NULL_HANDLE;
    VkBuffer vertexBuffer = VK_NULL_HANDLE, materialBuffer=VK_NULL_HANDLE;
    VkDeviceMemory materialMemory=VK_NULL_HANDLE;
    VkDescriptorSetLayout materialLayout=VK_NULL_HANDLE;
    VkDescriptorPool materialPool=VK_NULL_HANDLE;
    VkDescriptorSet materialSet=VK_NULL_HANDLE;
    VkDeviceMemory imageMemory = VK_NULL_HANDLE, bufferMemory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkRenderPass pass = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkShaderModule vert = VK_NULL_HANDLE, frag = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    bool submitted = false;
    bool mapped = false;
    VkPhysicalDeviceProperties properties{};
    VkPhysicalDeviceMemoryProperties memory{};
    VkFormat depthFormat=VK_FORMAT_UNDEFINED;
    VkQueue queue=VK_NULL_HANDLE;
    VkCommandBuffer cmd=VK_NULL_HANDLE;
    uint32_t family=0,readType=0,vertexType=0,materialType=0;
    uint32_t cachedWidth=0,cachedHeight=0;
    VkDeviceSize vertexCapacity=0,materialCapacity=0,allocationBytes=0;
    double allocationMs=0;
    VkDeviceSize terrainCapacity=0,dynamicCapacity=0,uiCapacity=0;
    uint64_t terrainRevision=0;
    size_t uploadedAtlasBytes=0, uploadedRawBytes=0;
    std::vector<uint8_t> uiShadow, uiMaterialShadow;

    static VkDeviceSize Headroom(VkDeviceSize required, VkDeviceSize minimum, VkDeviceSize maximum)
    {
        if (required > maximum) throw std::runtime_error("Vulkan buffer capacity limit");
        return std::max(minimum, required + std::min(required / 2, maximum - required));
    }
    bool cachedLive=false,cachedDirect=false;
#if defined(__ANDROID__) || defined(_WIN32)
    NativeSwapchain windowSwap;
    bool ownsContext = true;
    // Transfer only native output ownership; the old Probe still destroys
    // its frame resources with the same live device before the new allocation.
    void TakeDirectContextFrom(Probe &old)
    {
        loader = old.loader;
        getInstance = old.getInstance;
#define COPY(f) f = old.f;
        INSTANCE_FUNCTIONS(COPY)
        DEVICE_FUNCTIONS(COPY)
#undef COPY
        instance = old.instance; device = old.device; queue = old.queue;
        properties = old.properties; memory = old.memory; family = old.family;
        depthFormat = old.depthFormat; timestampBits = old.timestampBits;
        windowSwap = std::move(old.windowSwap);
        cachedDirect = true;
        // All Direct producers use the same indexed, two-subpass render pass,
        // descriptor bindings, push constants and shaders. Viewport/scissor
        // are dynamic, so moving these objects is independent of buffer
        // capacity and internal target dimensions. Non-Direct probes never
        // enter this transfer. The retiring Probe waits for the device before
        // this Probe records new work; only framebuffer resources are retired.
        if (old.cachedDirect && old.pipeline && old.uiPipeline && old.layout
            && old.materialLayout && old.pass && old.vert && old.frag && old.uiFrag) {
            materialLayout = std::exchange(old.materialLayout, VK_NULL_HANDLE);
            pass = std::exchange(old.pass, VK_NULL_HANDLE);
            layout = std::exchange(old.layout, VK_NULL_HANDLE);
            vert = std::exchange(old.vert, VK_NULL_HANDLE);
            frag = std::exchange(old.frag, VK_NULL_HANDLE);
            uiFrag = std::exchange(old.uiFrag, VK_NULL_HANDLE);
            pipeline = std::exchange(old.pipeline, VK_NULL_HANDLE);
            uiPipeline = std::exchange(old.uiPipeline, VK_NULL_HANDLE);
            labPipeline = std::exchange(old.labPipeline, VK_NULL_HANDLE);
        }
        old.ownsContext = false;
    }
#endif
    // Keep an ordinary CPU-cached copy; never walk a possibly uncached
    // Vulkan allocation one pixel at a time in the live decoder.
    std::vector<uint8_t> readScratch;
    std::vector<uint8_t> vertexShadow, materialShadow, billboardShadow, billboardOrderShadow;
    VkQueryPool timestamps = VK_NULL_HANDLE;
    uint32_t timestampBits = 0;
    bool timestampPending = false;

    void ReadGpuTime(VulkanFrameTiming &timing)
    {
        if (!timestampPending)
            return;
        timestampPending = false;
        uint64_t ticks[3] {};
        if (vkGetQueryPoolResults(device, timestamps, 0, 3, sizeof(ticks), ticks,
                sizeof(ticks[0]), VK_QUERY_RESULT_64_BIT) != VK_SUCCESS)
            return;
        const uint64_t mask = timestampBits == 64 ? ~uint64_t(0) : (uint64_t(1) << timestampBits) - 1;
        const double millisecondsPerTick = double(properties.limits.timestampPeriod) / 1000000.0;
        timing.gpuMs = ((ticks[2] - ticks[0]) & mask) * millisecondsPerTick;
        timing.gpuRenderMs = ((ticks[1] - ticks[0]) & mask) * millisecondsPerTick;
        timing.gpuPostRenderMs = ((ticks[2] - ticks[1]) & mask) * millisecondsPerTick;
        timing.gpuTimed = true;
    }
    bool FitsLive(const WorldProbeGeometry &world) const
    {
        const auto vertexBytes = sizeof(WorldProbeVertex);
        const bool fitsVertices = world.residentTerrain
            ? world.residentTerrain->Vertices().size() * vertexBytes <= terrainCapacity
                && world.uiFirstVertex * vertexBytes <= dynamicCapacity
                && (world.vertices.size() - world.uiFirstVertex) * vertexBytes <= uiCapacity
            : world.vertices.size() * vertexBytes <= vertexCapacity;
        return (!world.lab.geometry || labPipeline) && cachedLive && cachedWidth == world.width && cachedHeight == world.height
            && fitsVertices && world.material.RequiredWords() * sizeof(uint32_t) <= materialCapacity;
    }
    size_t UploadRanges(VkDeviceMemory allocation, uint32_t type, const void *source, size_t bytes,
        const std::vector<WorldBufferRange> &ranges, std::vector<uint8_t> *shadow = nullptr, size_t destination = 0)
    {
        const auto *pixels = static_cast<const uint8_t *>(source);
        if (ranges.empty())
            return 0;
        void *data=nullptr;
        Check(vkMapMemory(device,allocation,0,VK_WHOLE_SIZE,0,&data),"map live upload");
        size_t uploaded = 0;
        for (const auto range : ranges) {
            std::memcpy(static_cast<uint8_t *>(data) + destination + range.offset, pixels + range.offset, range.size);
            uploaded += range.size;
        }
        VkResult flushed=VK_SUCCESS;
        if(!(memory.memoryTypes[type].propertyFlags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            VkMappedMemoryRange range{};
            range.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;range.memory=allocation;range.size=VK_WHOLE_SIZE;
            flushed=vkFlushMappedMemoryRanges(device,1,&range);
        }
        vkUnmapMemory(device,allocation);
        Check(flushed,"flush live upload");
        if (shadow != nullptr) {
            shadow->resize(bytes);
            for (const auto range : ranges)
                std::memcpy(shadow->data() + range.offset, pixels + range.offset, range.size);
        }
        return uploaded;
    }

    size_t Upload(VkDeviceMemory allocation, uint32_t type, const void *source, size_t bytes,
        std::vector<uint8_t> *shadow = nullptr, size_t destination = 0, size_t blockSize = 4096)
    {
        if (bytes == 0) return 0;
        const auto ranges = shadow ? WorldDirtyRanges(static_cast<const uint8_t *>(source), bytes, *shadow, 0, 0, blockSize)
            : std::vector<WorldBufferRange> { { 0, bytes } };
        return UploadRanges(allocation, type, source, bytes, ranges, shadow, destination);
    }

    ~Probe()
    {
        if (device) {
            if ((submitted||cachedDirect) && vkDeviceWaitIdle) vkDeviceWaitIdle(device);
#if defined(__ANDROID__) || defined(_WIN32)
            // Surface acquisition/presentation may remain pending after the draw fence.
            if(windowSwap.swap&&vkDeviceWaitIdle&&!cachedDirect&&!submitted)vkDeviceWaitIdle(device);
            if (ownsContext) windowSwap.DestroyDevice(device);
#endif
            if (timestamps) vkDestroyQueryPool(device, timestamps, nullptr);
            if (mapped) vkUnmapMemory(device, bufferMemory);
            if (fence) vkDestroyFence(device, fence, nullptr);
            if (pool) vkDestroyCommandPool(device, pool, nullptr);
            if (labBuffer) vkDestroyBuffer(device, labBuffer, nullptr);
            if (labMemory) vkFreeMemory(device, labMemory, nullptr);
            if (labPipeline) vkDestroyPipeline(device, labPipeline, nullptr);
            if (uiPipeline) vkDestroyPipeline(device,uiPipeline,nullptr);
            if (pipeline) vkDestroyPipeline(device, pipeline, nullptr);
            if (layout) vkDestroyPipelineLayout(device, layout, nullptr);
            if(materialPool)vkDestroyDescriptorPool(device,materialPool,nullptr);
            if(materialLayout)vkDestroyDescriptorSetLayout(device,materialLayout,nullptr);
            if(materialBuffer)vkDestroyBuffer(device,materialBuffer,nullptr);
            if(materialMemory)vkFreeMemory(device,materialMemory,nullptr);
            if (uiFrag) vkDestroyShaderModule(device,uiFrag,nullptr);
            if (frag) vkDestroyShaderModule(device, frag, nullptr);
            if (vert) vkDestroyShaderModule(device, vert, nullptr);
            if (framebuffer) vkDestroyFramebuffer(device, framebuffer, nullptr);
            if (pass) vkDestroyRenderPass(device, pass, nullptr);
            if(indexedSampler)vkDestroySampler(device,indexedSampler,nullptr);
            if(indexedView)vkDestroyImageView(device,indexedView,nullptr);
            if(indexedImage)vkDestroyImage(device,indexedImage,nullptr);
            if(indexedMemory)vkFreeMemory(device,indexedMemory,nullptr);
            if (depthView) vkDestroyImageView(device, depthView, nullptr);
            if (depthImage) vkDestroyImage(device, depthImage, nullptr);
            if (depthMemory) vkFreeMemory(device, depthMemory, nullptr);
            if (vertexBuffer) vkDestroyBuffer(device, vertexBuffer, nullptr);
            if (vertexMemory) vkFreeMemory(device, vertexMemory, nullptr);
            if (view) vkDestroyImageView(device, view, nullptr);
            if (image) vkDestroyImage(device, image, nullptr);
            if (buffer) vkDestroyBuffer(device, buffer, nullptr);
            if (imageMemory) vkFreeMemory(device, imageMemory, nullptr);
            if (bufferMemory) vkFreeMemory(device, bufferMemory, nullptr);
#if defined(__ANDROID__) || defined(_WIN32)
            if (ownsContext && vkDestroyDevice) vkDestroyDevice(device, nullptr);
#else
            if (vkDestroyDevice) vkDestroyDevice(device, nullptr);
#endif
        }
#if defined(__ANDROID__) || defined(_WIN32)
        if (!ownsContext) return;
        windowSwap.DestroyInstance(instance);
#endif
        if (instance && vkDestroyInstance) vkDestroyInstance(instance, nullptr);
#if defined(_WIN32)
        if (loader) FreeLibrary(loader);
#else
        if (loader) dlclose(loader);
#endif
    }
    void Open(const VulkanDirectInput *direct)
    {
#if defined(_WIN32)
        loader = LoadLibraryA("vulkan-1.dll");
        if (loader) getInstance = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(loader, "vkGetInstanceProcAddr"));
#else
        loader = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
        if (loader) getInstance = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(loader, "vkGetInstanceProcAddr"));
#endif
        Require(getInstance, "Vulkan loader");
        auto create = reinterpret_cast<PFN_vkCreateInstance>(getInstance(VK_NULL_HANDLE, "vkCreateInstance"));
        Require(create, "vkCreateInstance");
        VkApplicationInfo app {};
        app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.pApplicationName = "Diablo FPS Core3 probe";
        app.apiVersion = VK_API_VERSION_1_0;
        VkInstanceCreateInfo ci {};
        ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        ci.pApplicationInfo = &app;
#if defined(__ANDROID__) || defined(_WIN32)
        const char *extensions[]={VK_KHR_SURFACE_EXTENSION_NAME,
#ifdef __ANDROID__
            VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
#else
            VK_KHR_WIN32_SURFACE_EXTENSION_NAME
#endif
        };
        if(direct){ci.enabledExtensionCount=2;ci.ppEnabledExtensionNames=extensions;}
#else
        if(direct)throw std::runtime_error("Direct presentation unavailable on this platform");
#endif
        Check(create(&ci, nullptr, &instance), "instance");
#define LOAD(f) f = reinterpret_cast<PFN_##f>(getInstance(instance, #f)); Require(f, #f);
        INSTANCE_FUNCTIONS(LOAD)
#undef LOAD
#if defined(__ANDROID__) || defined(_WIN32)
        if(direct)windowSwap.Open(instance,getInstance,direct->window);
#endif
    }
    void OpenDevice(VkPhysicalDevice physical, uint32_t family,bool direct)
    {
        float priority = 1.0f;
        VkDeviceQueueCreateInfo q {};
        q.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q.queueFamilyIndex = family;
        q.queueCount = 1;
        q.pQueuePriorities = &priority;
        VkDeviceCreateInfo ci {};
        ci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        ci.queueCreateInfoCount = 1;
        ci.pQueueCreateInfos = &q;
        const char *extension=VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        if(direct){ci.enabledExtensionCount=1;ci.ppEnabledExtensionNames=&extension;}
        Check(vkCreateDevice(physical, &ci, nullptr, &device), "device");
#define LOAD(f) f = reinterpret_cast<PFN_##f>(vkGetDeviceProcAddr(device, #f)); Require(f, #f);
        DEVICE_FUNCTIONS(LOAD)
#undef LOAD
    }
    uint32_t MemoryType(const VkPhysicalDeviceMemoryProperties &props, uint32_t bits,
        VkMemoryPropertyFlags required, VkMemoryPropertyFlags preferred)
    {
        for (auto flags : { required | preferred, required })
            for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
                if ((bits & (uint32_t(1) << i)) &&
                    (props.memoryTypes[i].propertyFlags & flags) == flags) return i;
        throw std::runtime_error("No compatible memory type");
    }
    VkDeviceMemory Allocate(const VkMemoryRequirements &req, uint32_t type)
    {
        VkMemoryAllocateInfo ai {};
        ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = type;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        const auto start = ProfileClock::now();
        Check(vkAllocateMemory(device, &ai, nullptr, &memory), "allocate");
        allocationMs += ProfileElapsed(start);
        allocationBytes+=req.size;
        return memory;
    }
    VkShaderModule Shader(const uint32_t *words, size_t bytes)
    {
        VkShaderModuleCreateInfo ci {};
        ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        ci.codeSize = bytes;
        ci.pCode = words;
        VkShaderModule result = VK_NULL_HANDLE;
        Check(vkCreateShaderModule(device, &ci, nullptr, &result), "shader");
        return result;
    }

    std::string Run(const WorldProbeGeometry *world=nullptr, VulkanWorldResult *output=nullptr,bool live=false,
        const VulkanDirectInput *direct=nullptr)
    {
        const bool textured=world&&world->Textured();
        const uint32_t width=world?world->width:Size, height=world?world->height:Size;
        const VkDeviceSize bytes=VkDeviceSize(width)*height*4;
        if(world && (world->vertices.empty() || !output))throw std::runtime_error("Empty world geometry");
        if(direct && !textured)throw std::runtime_error("Direct pipeline requires indexed material world");
        const VkRect2D scissor {{0,0},{width,height}};
        auto phaseStart=ProfileClock::now();
        const bool reuse=image!=VK_NULL_HANDLE;
        if(reuse&&(!live||!world||!FitsLive(*world)||cachedDirect!=bool(direct)))throw std::runtime_error("Incompatible live Vulkan resources");
        if(!reuse) {
        if (!device) {
        Open(direct);
        uint32_t count = 0;
        Check(vkEnumeratePhysicalDevices(instance, &count, nullptr), "enumerate");
        if (!count) throw std::runtime_error("No Vulkan device");
        std::vector<VkPhysicalDevice> devices(count);
        Check(vkEnumeratePhysicalDevices(instance, &count, devices.data()), "enumerate devices");
        VkPhysicalDevice physical = VK_NULL_HANDLE;
        for (uint32_t i = 0; i < count && !physical; ++i) {
            VkPhysicalDeviceProperties p {};
            vkGetPhysicalDeviceProperties(devices[i], &p);
            if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) continue;
            VkFormatProperties format {};
            vkGetPhysicalDeviceFormatProperties(devices[i], VK_FORMAT_R8G8B8A8_UNORM, &format);
            if (!(format.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT)) continue;
            if(direct&&(!(format.optimalTilingFeatures&VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT)||
                !(format.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)))continue;
            VkFormat candidate=VK_FORMAT_UNDEFINED;
            if(world) {
                for(VkFormat f:{VK_FORMAT_D32_SFLOAT,VK_FORMAT_X8_D24_UNORM_PACK32,VK_FORMAT_D16_UNORM}) {
                    vkGetPhysicalDeviceFormatProperties(devices[i],f,&format);
                    if(format.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT){candidate=f;break;}
                }
                if(candidate==VK_FORMAT_UNDEFINED)continue;
            }
            uint32_t n = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &n, nullptr);
            std::vector<VkQueueFamilyProperties> families(n);
            vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &n, families.data());
            for (uint32_t j = 0; j < n; ++j) {
                if (families[j].queueCount && (families[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
#if defined(__ANDROID__) || defined(_WIN32)
                    if(direct&&!windowSwap.Supports(devices[i],j))continue;
#endif
                    physical = devices[i]; properties = p; family = j; depthFormat=candidate;
                    timestampBits = families[j].timestampValidBits; break;
                }
            }
        }
        if (!physical) throw std::runtime_error("No non-CPU Vulkan graphics device");
        if(textured&&world->material.RequiredWords()*sizeof(uint32_t)>properties.limits.maxStorageBufferRange)
            throw std::runtime_error("Vulkan indexed material buffer exceeds device range");
        OpenDevice(physical, family,direct!=nullptr);
        cachedDirect=direct!=nullptr;
        vkGetDeviceQueue(device, family, 0, &queue);
        vkGetPhysicalDeviceMemoryProperties(physical, &memory);
#if defined(__ANDROID__) || defined(_WIN32)
        if(direct)windowSwap.Create(device,physical,vkGetDeviceProcAddr,vkGetPhysicalDeviceFormatProperties,direct->vsync);
#endif
        }
        if(textured&&world->material.RequiredWords()*sizeof(uint32_t)>properties.limits.maxStorageBufferRange)
            throw std::runtime_error("Vulkan indexed material buffer exceeds device range");

        VkImageCreateInfo ic {};
        ic.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ic.imageType = VK_IMAGE_TYPE_2D;
        ic.format = VK_FORMAT_R8G8B8A8_UNORM;
        ic.extent = { width, height, 1 };
        ic.mipLevels = ic.arrayLayers = 1;
        ic.samples = VK_SAMPLE_COUNT_1_BIT;
        ic.tiling = VK_IMAGE_TILING_OPTIMAL;
        ic.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        ic.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        ic.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        Check(vkCreateImage(device, &ic, nullptr, &image), "image");
        VkMemoryRequirements req {};
        vkGetImageMemoryRequirements(device, image, &req);
        imageMemory = Allocate(req, MemoryType(memory, req.memoryTypeBits, 0, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
        Check(vkBindImageMemory(device, image, imageMemory, 0), "bind image");

        VkImageViewCreateInfo vc {};
        vc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vc.image = image; vc.viewType = VK_IMAGE_VIEW_TYPE_2D; vc.format = ic.format;
        vc.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        Check(vkCreateImageView(device, &vc, nullptr, &view), "view");
        if(direct) {
            VkImageCreateInfo indexed=ic;
            indexed.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
            Check(vkCreateImage(device,&indexed,nullptr,&indexedImage),"native indexed target");
            vkGetImageMemoryRequirements(device,indexedImage,&req);
            indexedMemory=Allocate(req,MemoryType(memory,req.memoryTypeBits,0,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
            Check(vkBindImageMemory(device,indexedImage,indexedMemory,0),"bind native indexed target");
            VkImageViewCreateInfo iv=vc;iv.image=indexedImage;
            Check(vkCreateImageView(device,&iv,nullptr,&indexedView),"native indexed view");
            VkSamplerCreateInfo si{};
            si.sType=VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
            si.magFilter=si.minFilter=VK_FILTER_NEAREST;
            si.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;
            si.addressModeU=si.addressModeV=si.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            si.maxLod=0;
            Check(vkCreateSampler(device,&si,nullptr,&indexedSampler),"native indexed sampler");
        }

        if(world) {
            VkImageCreateInfo dc=ic;
            dc.format=depthFormat; dc.usage=VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            Check(vkCreateImage(device,&dc,nullptr,&depthImage),"depth image");
            vkGetImageMemoryRequirements(device,depthImage,&req);
            depthMemory=Allocate(req,MemoryType(memory,req.memoryTypeBits,0,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
            Check(vkBindImageMemory(device,depthImage,depthMemory,0),"bind depth");
            VkImageViewCreateInfo dv=vc; dv.image=depthImage; dv.format=dc.format;
            dv.subresourceRange.aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT;
            Check(vkCreateImageView(device,&dv,nullptr,&depthView),"depth view");
            VkBufferCreateInfo vb {};
            vb.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            const VkDeviceSize required=VkDeviceSize(world->vertices.size())*sizeof(WorldProbeVertex);
            constexpr VkDeviceSize MiB = 1024U * 1024U;
            if (world->residentTerrain) {
                terrainCapacity = Headroom(world->residentTerrain->Vertices().size() * sizeof(WorldProbeVertex), 8 * MiB, 64 * MiB);
                dynamicCapacity = Headroom(world->uiFirstVertex * sizeof(WorldProbeVertex), 2 * MiB, 64 * MiB);
                uiCapacity = Headroom((world->vertices.size() - world->uiFirstVertex) * sizeof(WorldProbeVertex), MiB / 4, 64 * MiB);
                vertexCapacity = terrainCapacity + dynamicCapacity + uiCapacity;
            } else {
                vertexCapacity = live ? Headroom(required, 4 * MiB, 64 * MiB) : required;
            }
            vb.size=vertexCapacity;
            vb.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT; vb.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
            Check(vkCreateBuffer(device,&vb,nullptr,&vertexBuffer),"vertex buffer");
            vkGetBufferMemoryRequirements(device,vertexBuffer,&req);
            vertexType=MemoryType(memory,req.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            vertexMemory=Allocate(req,vertexType);
            Check(vkBindBufferMemory(device,vertexBuffer,vertexMemory,0),"bind vertices");
        }
        if(textured) {
            VkBufferCreateInfo bc{};
            bc.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            const VkDeviceSize required=VkDeviceSize(world->material.RequiredWords())*sizeof(uint32_t);
            materialCapacity = live ? Headroom(required,
                std::min<VkDeviceSize>(properties.limits.maxStorageBufferRange, (direct ? 16U : 4U) * 1024U * 1024U),
                properties.limits.maxStorageBufferRange) : required;
            bc.size=materialCapacity;
            bc.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;bc.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
            Check(vkCreateBuffer(device,&bc,nullptr,&materialBuffer),"indexed buffer");
            vkGetBufferMemoryRequirements(device,materialBuffer,&req);
            materialType=MemoryType(memory,req.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            materialMemory=Allocate(req,materialType);
            Check(vkBindBufferMemory(device,materialBuffer,materialMemory,0),"bind indexed buffer");
            VkDescriptorSetLayoutBinding bindings[2]{};
            bindings[0].binding=0;bindings[0].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            bindings[0].descriptorCount=1;bindings[0].stageFlags=VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT;
            bindings[1].binding=1;bindings[1].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            bindings[1].descriptorCount=1;bindings[1].stageFlags=VK_SHADER_STAGE_FRAGMENT_BIT;
            VkDescriptorSetLayoutCreateInfo dl{};
            dl.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;dl.bindingCount=direct?2:1;dl.pBindings=bindings;
            if (!materialLayout) Check(vkCreateDescriptorSetLayout(device,&dl,nullptr,&materialLayout),"indexed descriptor layout");
            VkDescriptorPoolSize ps[2]{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1},{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}};
            VkDescriptorPoolCreateInfo dp{};
            dp.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;dp.maxSets=1;dp.poolSizeCount=direct?2:1;dp.pPoolSizes=ps;
            Check(vkCreateDescriptorPool(device,&dp,nullptr,&materialPool),"indexed descriptor pool");
            VkDescriptorSetAllocateInfo da{};
            da.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;da.descriptorPool=materialPool;
            da.descriptorSetCount=1;da.pSetLayouts=&materialLayout;
            Check(vkAllocateDescriptorSets(device,&da,&materialSet),"indexed descriptor set");
            VkDescriptorBufferInfo info{materialBuffer,0,bc.size};
            VkWriteDescriptorSet write{};
            write.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;write.dstSet=materialSet;write.dstBinding=0;
            write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;write.pBufferInfo=&info;
            vkUpdateDescriptorSets(device,1,&write,0,nullptr);
            if(direct){
                VkDescriptorImageInfo ii{indexedSampler,indexedView,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
                VkWriteDescriptorSet iw{};
                iw.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;iw.dstSet=materialSet;iw.dstBinding=1;
                iw.descriptorCount=1;iw.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;iw.pImageInfo=&ii;
                vkUpdateDescriptorSets(device,1,&iw,0,nullptr);
            }
        }
        VkAttachmentDescription attachments[3] {};
        auto &attachment=attachments[0];
        attachment.format = ic.format; attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        attachment.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        VkAttachmentReference ref {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkAttachmentReference depthRef {1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        attachments[1]=attachment;
        attachments[1].format=world?depthFormat:VK_FORMAT_D16_UNORM;
        attachments[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        // Direct: the indexed world is consumed on-device by the one native
        // UI subpass. Its sampled access also supports native store-divider copies.
        attachments[2]=attachment;
        attachments[2].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[2].finalLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        VkAttachmentReference indexedColor{2,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkAttachmentReference indexedRead{2,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkSubpassDescription sub[2]{};
        sub[0].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub[0].colorAttachmentCount = 1; sub[0].pColorAttachments = direct?&indexedColor:&ref;
        if(world)sub[0].pDepthStencilAttachment=&depthRef;
        sub[1].pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub[1].colorAttachmentCount=1;sub[1].pColorAttachments=&ref;
        sub[1].inputAttachmentCount=1;sub[1].pInputAttachments=&indexedRead;
        VkSubpassDependency deps[2]{};
        deps[0].srcSubpass=direct?1:0;deps[0].dstSubpass=VK_SUBPASS_EXTERNAL;
        deps[0].srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[0].dstStageMask=VK_PIPELINE_STAGE_TRANSFER_BIT;
        deps[0].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        deps[0].dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
        deps[1].srcSubpass=0;deps[1].dstSubpass=1;
        deps[1].srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[1].dstStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        deps[1].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        deps[1].dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
        // A store copy may sample a different pixel, so this is not a
        // framebuffer-local (BY_REGION) dependency.
        VkRenderPassCreateInfo rc {};
        rc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        rc.attachmentCount = direct?3:world?2:1; rc.pAttachments = attachments;
        rc.subpassCount = direct?2:1; rc.pSubpasses = sub;
        rc.dependencyCount = direct?2:1; rc.pDependencies = deps;
        if (!pass) Check(vkCreateRenderPass(device, &rc, nullptr, &pass), "render pass");
        VkFramebufferCreateInfo fc {};
        fc.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        const VkImageView views[]{view,depthView,indexedView};
        fc.renderPass = pass; fc.attachmentCount = direct?3:world?2:1; fc.pAttachments = views;
        fc.width = width; fc.height=height; fc.layers = 1;
        Check(vkCreateFramebuffer(device, &fc, nullptr, &framebuffer), "framebuffer");

        if (!vert) vert = textured?Shader(fp_material_vert,sizeof(fp_material_vert)):world?Shader(fp_world_vert,sizeof(fp_world_vert)):Shader(fp_probe_vert,sizeof(fp_probe_vert));
        if (!frag) frag = textured?Shader(fp_material_frag,sizeof(fp_material_frag)):world?Shader(fp_world_frag,sizeof(fp_world_frag)):Shader(fp_probe_frag,sizeof(fp_probe_frag));
        VkPipelineShaderStageCreateInfo stages[2] {};
        stages[0].sType = stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vert; stages[0].pName = "main";
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = frag; stages[1].pName = "main";
        VkPipelineVertexInputStateCreateInfo vi {};
        vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        VkVertexInputBindingDescription binding{0,sizeof(WorldProbeVertex),VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription attributes[]{{0,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(WorldProbeVertex,x)},{1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(WorldProbeVertex,r)}};
        VkVertexInputAttributeDescription indexedAttributes[]{{0,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(WorldProbeVertex,x)},
            {1,0,VK_FORMAT_R32G32_SFLOAT,offsetof(WorldProbeVertex,u)},
            {2,0,VK_FORMAT_R32G32B32A32_UINT,offsetof(WorldProbeVertex,image)},
            {3,0,VK_FORMAT_R32_SINT,offsetof(WorldProbeVertex,light)},
            {4,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(WorldProbeVertex,r)}};
        if(world){vi.vertexBindingDescriptionCount=1;vi.pVertexBindingDescriptions=&binding;vi.vertexAttributeDescriptionCount=textured?5:2;vi.pVertexAttributeDescriptions=textured?indexedAttributes:attributes;}
        VkPipelineInputAssemblyStateCreateInfo ia {};
        ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkViewport viewport {0,0,float(width),float(height),0,1};
        VkPipelineViewportStateCreateInfo vp {};
        vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        vp.viewportCount = vp.scissorCount = 1; vp.pViewports = &viewport; vp.pScissors = &scissor;
        VkPipelineRasterizationStateCreateInfo raster {};
        raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        raster.polygonMode = VK_POLYGON_MODE_FILL; raster.cullMode = VK_CULL_MODE_NONE;
        raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; raster.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms {};
        ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState blendAttachment {};
        if(direct) {
            // World outputs opaque RGB; the native UI/label quads are premultiplied.
            blendAttachment.blendEnable=VK_TRUE;
            blendAttachment.srcColorBlendFactor=blendAttachment.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE;
            blendAttachment.dstColorBlendFactor=blendAttachment.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            blendAttachment.colorBlendOp=blendAttachment.alphaBlendOp=VK_BLEND_OP_ADD;
        }
        blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo blend {};
        blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        blend.attachmentCount = 1; blend.pAttachments = &blendAttachment;
        VkPipelineLayoutCreateInfo lc {};
        lc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        if(textured){lc.setLayoutCount=1;lc.pSetLayouts=&materialLayout;}
        const VkPushConstantRange cameraRange { VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(WorldCameraPush) };
        if (textured) {
            lc.pushConstantRangeCount = 1;
            lc.pPushConstantRanges = &cameraRange;
        }
        if (!layout) Check(vkCreatePipelineLayout(device, &lc, nullptr, &layout), "layout");
        VkGraphicsPipelineCreateInfo pc {};
        pc.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pc.stageCount = 2; pc.pStages = stages; pc.pVertexInputState = &vi;
        pc.pInputAssemblyState = &ia; pc.pViewportState = &vp;
        pc.pRasterizationState = &raster; pc.pMultisampleState = &ms;
        VkPipelineDepthStencilStateCreateInfo ds {};
        ds.sType=VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        ds.depthTestEnable=ds.depthWriteEnable=VK_TRUE;ds.depthCompareOp=VK_COMPARE_OP_LESS_OR_EQUAL;
        if(world)pc.pDepthStencilState=&ds;
        pc.pColorBlendState = &blend; pc.layout = layout; pc.renderPass = pass;
        const VkDynamicState dynamicStates[] { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dynamic {};
        dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamic.dynamicStateCount = 2; dynamic.pDynamicStates = dynamicStates;
        if (direct) {
            vp.pViewports = nullptr; vp.pScissors = nullptr;
            pc.pDynamicState = &dynamic;
        }
        const auto pipelineStart = ProfileClock::now();
        const bool compilePipeline = !pipeline || (direct && !uiPipeline)
            || (direct && world->lab.geometry && !labPipeline);
        if (!pipeline) Check(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pc, nullptr, &pipeline), "graphics pipeline");
        if (direct && world->lab.geometry && !labPipeline) {
            VkVertexInputBindingDescription labBinding{0,sizeof(LabVertex),VK_VERTEX_INPUT_RATE_VERTEX};
            vi.pVertexBindingDescriptions=&labBinding;
            auto labAttributes=std::array<VkVertexInputAttributeDescription,5>{
                indexedAttributes[0],indexedAttributes[1],indexedAttributes[2],indexedAttributes[3],indexedAttributes[4]};
            for (auto &attribute : labAttributes) attribute.offset=0;
            labAttributes[3].offset=offsetof(LabVertex,normal);
            vi.pVertexAttributeDescriptions=labAttributes.data();
            Check(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&pc,nullptr,&labPipeline),"Geometry Lab pipeline");
            vi.pVertexBindingDescriptions=&binding;
            vi.pVertexAttributeDescriptions=indexedAttributes;
        }
        if (direct && !uiPipeline) {
            if (!uiFrag) uiFrag=Shader(fp_ui_frag,sizeof(fp_ui_frag));
            stages[1].module=uiFrag;
            pc.subpass=1;
            ds.depthTestEnable=ds.depthWriteEnable=VK_FALSE;
            Check(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&pc,nullptr,&uiPipeline),"native UI pipeline");
        }

        if (live && compilePipeline) output->timing.pipelineMs = ProfileElapsed(pipelineStart);
        VkBufferCreateInfo bc {};
        bc.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bc.size = bytes; bc.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        Check(vkCreateBuffer(device, &bc, nullptr, &buffer), "readback buffer");
        vkGetBufferMemoryRequirements(device, buffer, &req);
        if(live) {
            uint32_t flags[VK_MAX_MEMORY_TYPES]{};
            for(uint32_t i=0;i<memory.memoryTypeCount;++i)
                flags[i]=memory.memoryTypes[i].propertyFlags;
            readType=SelectReadbackMemoryType(req.memoryTypeBits,memory.memoryTypeCount,flags,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        } else {
            // Keep the accepted one-shot QA path unchanged.
            readType=MemoryType(memory,req.memoryTypeBits,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        }
        bufferMemory = Allocate(req, readType);
        Check(vkBindBufferMemory(device, buffer, bufferMemory, 0), "bind buffer");
        VkCommandPoolCreateInfo poolInfo {};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.queueFamilyIndex = family;
        Check(vkCreateCommandPool(device, &poolInfo, nullptr, &pool), "command pool");
        VkCommandBufferAllocateInfo ca {};
        ca.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        ca.commandPool = pool; ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount = 1;
        Check(vkAllocateCommandBuffers(device, &ca, &cmd), "command buffer");
        VkFenceCreateInfo fi {};
        fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        Check(vkCreateFence(device, &fi, nullptr, &fence), "fence");
        if (direct && timestampBits != 0) {
            VkQueryPoolCreateInfo queryInfo {};
            queryInfo.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
            queryInfo.queryType = VK_QUERY_TYPE_TIMESTAMP;
            queryInfo.queryCount = 3;
            if (vkCreateQueryPool(device, &queryInfo, nullptr, &timestamps) != VK_SUCCESS)
                timestamps = VK_NULL_HANDLE;
        }
        cachedWidth=width;cachedHeight=height;cachedLive=live;
        } else {
            // Direct presentation can overlap the next frame's CPU preparation.
            // Reuse of the one command pool, image, buffers and acquire semaphore
            // still requires completion of the preceding submission.
            if (submitted) {
                const auto waitStart = ProfileClock::now();
                Check(vkWaitForFences(device, 1, &fence, VK_TRUE, 5000000000ULL), "wait previous GPU frame");
                submitted = false;
                if (live) {
                    output->timing.wait += ProfileElapsed(waitStart);
                    ReadGpuTime(output->timing);
                    output->timing.gpuSamplePrevious = output->timing.gpuTimed;
                }
                phaseStart = ProfileClock::now();
            }
            Check(vkResetCommandPool(device,pool,0),"reset command pool");
            Check(vkResetFences(device,1,&fence),"reset fence");
        }
        if(live) {
            output->timing.resources+=ProfileElapsed(phaseStart);
            output->timing.recreated=!reuse;
            if (!reuse) output->timing.allocationMs = allocationMs;
            output->timing.direct=direct!=nullptr;
            output->timing.vertexBytes=world?world->vertices.size()*sizeof(WorldProbeVertex):0;
            output->timing.materialBytes=textured?world->material.PayloadWords()*sizeof(uint32_t):0;
            output->timing.vertexCapacity=vertexCapacity;
            output->timing.materialCapacity=materialCapacity;
            output->timing.allocationBytes=allocationBytes;
        }
        phaseStart=ProfileClock::now();
        if (world && world->residentTerrain) {
            const auto &terrain = *world->residentTerrain;
            if ((!world->lab.geometry || world->lab.worldReplacement) && terrainRevision != terrain.Revision()) {
                const auto &vertices = terrain.Vertices();
                const auto ranges = terrain.DirtySince(terrainRevision);
                output->timing.terrainUploadRanges = ranges.size();
                output->timing.terrainUploaded = UploadRanges(vertexMemory, vertexType, vertices.data(),
                    vertices.size() * sizeof(WorldProbeVertex), ranges);
                terrainRevision = terrain.Revision();
            }
            output->timing.dynamicUploaded = Upload(vertexMemory, vertexType, world->vertices.data(),
                world->uiFirstVertex * sizeof(WorldProbeVertex), &vertexShadow, terrainCapacity, 128);
            output->timing.uiVertexUploaded = Upload(vertexMemory, vertexType, world->vertices.data() + world->uiFirstVertex,
                (world->vertices.size() - world->uiFirstVertex) * sizeof(WorldProbeVertex), &uiShadow, terrainCapacity + dynamicCapacity);
            output->timing.vertexUploaded = output->timing.terrainUploaded + output->timing.dynamicUploaded
                + output->timing.uiVertexUploaded;
        } else if (world) {
            const auto uploaded = Upload(vertexMemory, vertexType, world->vertices.data(),
                world->vertices.size() * sizeof(WorldProbeVertex));
            if (live) output->timing.vertexUploaded = uploaded;
        }
        if (textured) {
            const auto &material = world->material;
            auto uploaded = Upload(materialMemory, materialType, material.words.data(),
                material.words.size() * sizeof(uint32_t), direct ? &materialShadow : nullptr);
            if (material.resident) {
                const auto append = [&](const std::vector<uint32_t> &data, size_t offset, size_t &previous) {
                    const size_t bytes = data.size() * sizeof(uint32_t);
                    if (bytes > previous) {
                        uploaded += Upload(materialMemory, materialType, data.data() + previous / sizeof(uint32_t),
                            bytes - previous, nullptr, offset * sizeof(uint32_t) + previous);
                        previous = bytes;
                    }
                };
                const size_t beforeAtlas = uploaded;
                append(material.resident->texels, ResidentWorldMaterials::Pixels, uploadedAtlasBytes);
                output->timing.atlasUploaded = uploaded - beforeAtlas;
                const size_t beforeRaw = uploaded;
                append(material.resident->raw, ResidentWorldMaterials::RawBase, uploadedRawBytes);
                output->timing.rawUploaded = uploaded - beforeRaw;
                if (world->billboards != nullptr) {
                    const auto &records = world->billboards->Records();
                    output->timing.billboardUploaded = Upload(materialMemory, materialType, records.data(),
                        records.size() * sizeof(GpuBillboardSlots::Record), &billboardShadow,
                        ResidentWorldMaterials::BillboardBase * sizeof(uint32_t), sizeof(GpuBillboardSlots::Record));
                    output->timing.billboardOrderUploaded = Upload(materialMemory, materialType, world->billboardOrder.data(),
                        world->billboardOrder.size() * sizeof(uint32_t), &billboardOrderShadow,
                        ResidentWorldMaterials::BillboardOrder * sizeof(uint32_t), 128);
                    uploaded += output->timing.billboardUploaded + output->timing.billboardOrderUploaded;
                }
                const size_t beforeUi = uploaded;
                uploaded += Upload(materialMemory, materialType, material.uiWords.data(),
                    material.uiWords.size() * sizeof(uint32_t), &uiMaterialShadow, ResidentWorldMaterials::UiBase * sizeof(uint32_t), 512);
                output->timing.uiUploaded = uploaded - beforeUi;
            }
            if (live) output->timing.materialUploaded = uploaded;
        }
        if (direct && !world->lab.geometry && labBuffer) {
            vkDestroyBuffer(device,labBuffer,nullptr);
            vkFreeMemory(device,labMemory,nullptr);
            labBuffer=VK_NULL_HANDLE;
            labMemory=VK_NULL_HANDLE;
            allocationBytes-=labAllocation;
            labAllocation=labCapacity=0;
            uploadedLab.reset();
            output->timing.allocationBytes=allocationBytes;
        }
        if (direct && world->lab.active) {
            output->timing.labThermal=world->lab.thermal;
            output->timing.labSustained=world->lab.sustained;
            output->timing.labCap=world->lab.cap;
            if (!world->lab.geometry) {
                output->timing.labMode=4;
                output->timing.labUnique=world->residentTerrain->Vertices().size()/3 + world->uiFirstVertex/3
                    + world->billboardOrder.size()*2;
                output->timing.labSubmitted=world->terrain+world->uiFirstVertex/3+world->billboardOrder.size()*2;
                output->timing.labClusters=world->terrainDraws.size();
            }
        }
        if (direct && world->lab.geometry) {
            const auto &geometry = *world->lab.geometry;
            const size_t vertexBytes = geometry.vertices.size()*sizeof(LabVertex);
            const size_t indexBytes = geometry.indices.size()*sizeof(uint32_t);
            if (vertexBytes + indexBytes > 64U*1024U*1024U)
                throw std::runtime_error("Geometry Lab buffer budget");
            if (labCapacity < vertexBytes + indexBytes) {
                if (labBuffer) vkDestroyBuffer(device,labBuffer,nullptr);
                if (labMemory) vkFreeMemory(device,labMemory,nullptr);
                labBuffer=VK_NULL_HANDLE;
                labMemory=VK_NULL_HANDLE;
                uploadedLab.reset();
                allocationBytes-=labAllocation;
                VkBufferCreateInfo info {};
                info.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
                info.size=vertexBytes+indexBytes;
                info.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
                Check(vkCreateBuffer(device,&info,nullptr,&labBuffer),"Geometry Lab buffer");
                VkMemoryRequirements req;
                vkGetBufferMemoryRequirements(device,labBuffer,&req);
                if (req.size > 64U*1024U*1024U) throw std::runtime_error("Geometry Lab allocation budget");
                labAllocation=req.size;
                labMemoryType=MemoryType(memory,req.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
                labMemory=Allocate(req,labMemoryType);
                Check(vkBindBufferMemory(device,labBuffer,labMemory,0),"Geometry Lab bind");
                labCapacity=info.size;
            }
            if (world->lab.raw || uploadedLab!=world->lab.geometry) {
                output->timing.labUploadBytes=Upload(labMemory,labMemoryType,geometry.vertices.data(),vertexBytes)
                    +Upload(labMemory,labMemoryType,geometry.indices.data(),indexBytes,nullptr,vertexBytes);
                uploadedLab=world->lab.geometry;
            }
            output->timing.allocationBytes=allocationBytes;
            output->timing.labUnique=geometry.indices.size()/3;
            if (world->lab.active) output->timing.labMode=world->lab.clay ? 3 : world->lab.raw ? 1 : 2;
            output->timing.labCap=world->lab.cap;
            output->timing.labFrustum=world->lab.frustum && world->lab.clay;
        }
        if(live)output->timing.upload=ProfileElapsed(phaseStart);
        phaseStart=ProfileClock::now();
#if defined(__ANDROID__) || defined(_WIN32)
        uint32_t presentIndex=0;
        if (direct) {
            presentIndex = windowSwap.Acquire(device);
            output->timing.acquireMs = ProfileElapsed(phaseStart);
            phaseStart = ProfileClock::now();
        }
#endif
        VkCommandBufferBeginInfo begin {};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        Check(vkBeginCommandBuffer(cmd, &begin), "begin commands");
        if (timestamps) {
            vkCmdResetQueryPool(cmd, timestamps, 0, 3);
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, timestamps, 0);
        }
        VkClearValue clear[3] {};
        clear[0].color.float32[0] = world?0.0f:1.0f; clear[0].color.float32[3] = 1.0f;
        if(direct) {
            clear[0].color.float32[3]=1;
        } else if(live) {
            clear[0].color.float32[0]=0;clear[0].color.float32[1]=1;clear[0].color.float32[2]=1;clear[0].color.float32[3]=0;
        } else if(textured) {
            const uint32_t rgb=world->material.words[WorldMaterialData::Palette];
            clear[0].color.float32[0]=float(rgb&255)/255;
            clear[0].color.float32[1]=float((rgb>>8)&255)/255;
            clear[0].color.float32[2]=float((rgb>>16)&255)/255;
            clear[0].color.float32[3]=0;
        }
        clear[1].depthStencil={1.0f,0};
        clear[2].color.float32[3]=1.0f;
        VkRenderPassBeginInfo rb {};
        rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rb.renderPass = pass; rb.framebuffer = framebuffer; rb.renderArea = scissor;
        rb.clearValueCount = direct?3:world?2:1; rb.pClearValues = clear;
        vkCmdBeginRenderPass(cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        if (direct) {
            const VkViewport currentViewport {0, 0, float(width), float(height), 0, 1};
            vkCmdSetViewport(cmd, 0, 1, &currentViewport);
            vkCmdSetScissor(cmd, 0, 1, &scissor);
        }
        if(textured)vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&materialSet,0,nullptr);
        if (textured)
            vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(world->camera), &world->camera);
        if(world) {
            VkDeviceSize offset=0;
            vkCmdBindVertexBuffers(cmd,0,1,&vertexBuffer,&offset);
            if (world->residentTerrain) {
                offset = terrainCapacity;
                vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer, &offset);
                if (world->skyVertices) vkCmdDraw(cmd, uint32_t(world->skyVertices), 1, 0, 0);
                offset = 0;
                vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer, &offset);
                WorldChunk pending {};
                const auto drawTerrain = [&](WorldChunk range) {
                    vkCmdDraw(cmd, range.count, 1, range.first, 0);
                    ++output->timing.drawCalls;
                    output->timing.visibleVertices += range.count;
                };
                if (!world->lab.geometry || world->lab.worldReplacement) for (const auto chunk : world->terrainDraws) {
                    if (pending.count != 0 && pending.first + pending.count != chunk.first) {
                        drawTerrain(pending);
                        pending = {};
                    }
                    if (pending.count == 0) pending.first = chunk.first;
                    pending.count += chunk.count;
                }
                if (pending.count != 0) drawTerrain(pending);
                output->timing.drawCalls += 2 + unsigned(world->skyVertices != 0);
                output->timing.visibleVertices += world->vertices.size();
                if (world->lab.geometry) {
                    const auto &geometry = *world->lab.geometry;
                    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,labPipeline);
                    vkCmdBindVertexBuffers(cmd,0,1,&labBuffer,&offset);
                    vkCmdBindIndexBuffer(cmd,labBuffer,geometry.vertices.size()*sizeof(LabVertex),VK_INDEX_TYPE_UINT32);
                    auto camera=world->camera;
                    camera.geometryMode=world->lab.clay ? 1 : 2;
                    constexpr std::array<std::array<unsigned,3>,7> ClayColors {{
                        {156,144,127},{133,119,100},{190,179,157},{2,2,1},{67,55,41},{141,129,108},{116,106,85}
                    }};
                    const auto paletteIndex=[&](uint32_t color) {
                        auto best=UINT32_MAX;
                        uint32_t index=0;
                        for (unsigned i=0;i<256;++i) {
                            const auto rgb=world->material.words[WorldMaterialData::Palette+i];
                            unsigned distance=0;
                            for (unsigned c=0;c<3;++c) {
                                const int delta=int((rgb>>(c*8))&255)-int(ClayColors[color][c]);
                                distance+=unsigned(delta*delta);
                            }
                            if (distance<best) { best=distance;index=i; }
                        }
                        return index;
                    };
                    std::array<uint32_t,7> colors{};
                    for (size_t i=0;i<colors.size();++i) colors[i]=paletteIndex(uint32_t(i));
                    const auto drawLab=[&](uint32_t count,uint32_t instances,uint32_t first,uint32_t color,uint32_t firstInstance) {
                        camera.geometryColor=world->lab.clay ? world->clayPalette+color*16 : colors[color];
                        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(camera),&camera);
                        vkCmdDrawIndexed(cmd,count,instances,first,0,firstInstance);
                        output->timing.labSubmitted+=uint64_t(count/3)*instances;
                        output->timing.labInstances+=instances;
                        ++output->timing.labClusters;
                        ++output->timing.drawCalls;
                    };
                    if (world->lab.clay) {
                        output->timing.clay=world->replacements;
                        std::array<bool,LabGeometry::ClayObjects> rendered{};
                        for (const auto &cluster:geometry.clusters) {
                            if (world->lab.frustum && !LabClusterVisible(cluster,world->labView)) {
                                output->timing.labCulled+=cluster.count/3;
                                continue;
                            }
                            rendered[cluster.object]=true;
                            camera.geometryMode=world->lab.worldReplacement && geometry.categories[cluster.object]==0 ? 3 : 1;
                            drawLab(cluster.count,1,cluster.first,cluster.color,0);
                        }
                        for (size_t i=0;i<rendered.size();++i) {
                            auto &count=rendered[i]?output->timing.clay.rendered:output->timing.clay.culled;
                            ++count[geometry.categories[i]];
                        }
                    } else {
                        const auto full=world->lab.triangles/LabGeometry::SyntheticTriangles;
                        const auto tail=world->lab.triangles%LabGeometry::SyntheticTriangles;
                        if (full!=0) drawLab(LabGeometry::SyntheticTriangles*3,full,0,2,0);
                        if (tail!=0) drawLab(tail*3,1,0,5,full);
                    }
                    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
                    vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(world->camera),&world->camera);
                }
                offset = terrainCapacity;
                vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer, &offset);
                const auto drawVertices = [&](size_t start, size_t end) {
                    if (end > start) vkCmdDraw(cmd, uint32_t(end - start), 1, uint32_t(start), 0);
                };
                if (world->lab.geometry && !world->lab.worldReplacement) {
                    if (world->lab.clay && !world->billboardOrder.empty())
                        vkCmdDraw(cmd,6,uint32_t(world->billboardOrder.size()),0,1);
                    drawVertices(world->billboardFirstVertex,world->uiFirstVertex);
                } else if (world->billboardOrder.empty()) {
                    drawVertices(world->skyVertices, world->uiFirstVertex);
                } else {
                    drawVertices(world->skyVertices, world->billboardFirstVertex);
                    // The shader expands each six-vertex quad from a resident slot.
                    vkCmdDraw(cmd, 6, uint32_t(world->billboardOrder.size()), 0, 1);
                    drawVertices(world->billboardFirstVertex, world->uiFirstVertex);
                    output->timing.drawCalls += 1 + unsigned(world->billboardFirstVertex > world->skyVertices
                        && world->uiFirstVertex > world->billboardFirstVertex);
                    output->timing.visibleVertices += world->billboardOrder.size() * 6;
                }
            } else {
                vkCmdDraw(cmd, uint32_t(direct ? world->uiFirstVertex : world->vertices.size()), 1, 0, 0);
            }
            if(direct) {
                vkCmdNextSubpass(cmd,VK_SUBPASS_CONTENTS_INLINE);
                vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,uiPipeline);
                vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&materialSet,0,nullptr);
                if (world->residentTerrain) {
                    offset = terrainCapacity + dynamicCapacity;
                    vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer, &offset);
                }
                vkCmdDraw(cmd, uint32_t(world->vertices.size() - world->uiFirstVertex), 1,
                    world->residentTerrain ? 0 : uint32_t(world->uiFirstVertex), 0);
            }
        }else vkCmdDraw(cmd,3,1,0,0);
        vkCmdEndRenderPass(cmd);
        if (timestamps)
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, timestamps, 1);
        // Direct frames never copy the image to a host buffer unless SHOT asks.
        if(!direct||direct->screenshot) {
        VkBufferImageCopy copy {};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        copy.imageExtent = {width,height,1};
        vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1, &copy);
        VkBufferMemoryBarrier barrier {};
        barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.buffer = buffer; barrier.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
            0, 0, nullptr, 1, &barrier, 0, nullptr);
        }
#if defined(__ANDROID__) || defined(_WIN32)
        if(direct)windowSwap.Record(cmd,vkCmdPipelineBarrier,image,width,height,presentIndex,
            direct->width,direct->height,direct->integerScale);
#endif
        if (timestamps)
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, timestamps, 2);
        Check(vkEndCommandBuffer(cmd), "end commands");
        if(live)output->timing.record=ProfileElapsed(phaseStart);
        phaseStart=ProfileClock::now();
        VkSubmitInfo submit {};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.commandBufferCount = 1; submit.pCommandBuffers = &cmd;
#if defined(__ANDROID__) || defined(_WIN32)
        const VkPipelineStageFlags acquireStage=VK_PIPELINE_STAGE_TRANSFER_BIT;
        if(direct) {
            submit.waitSemaphoreCount=1;submit.pWaitSemaphores=&windowSwap.acquired;
            submit.pWaitDstStageMask=&acquireStage;
            submit.signalSemaphoreCount=1;submit.pSignalSemaphores=&windowSwap.finished.at(presentIndex);
        }
#endif
        Check(vkQueueSubmit(queue, 1, &submit, fence), "submit");
        if(!direct||direct->screenshot)
            RenderReadbacks.Add(direct?ReadbackKind::Shot:live?ReadbackKind::Bridge:ReadbackKind::ExplicitProbe,bytes);
        submitted = true;
        timestampPending = timestamps != VK_NULL_HANDLE;
        if(live)output->timing.submit=ProfileElapsed(phaseStart);
#if defined(__ANDROID__) || defined(_WIN32)
        if (direct && !direct->screenshot) {
            const auto start = ProfileClock::now();
            windowSwap.Present(queue, presentIndex);
            output->timing.present = ProfileElapsed(start);
            output->width = width;
            output->height = height;
            return "DIRECT " + std::to_string(width) + "x" + std::to_string(height) + " RB=0";
        }
#endif
        phaseStart=ProfileClock::now();
        Check(vkWaitForFences(device, 1, &fence, VK_TRUE, 5000000000ULL), "wait GPU");
        submitted = false;
        if (live) {
            output->timing.wait += ProfileElapsed(phaseStart);
            if (!output->timing.gpuTimed)
                ReadGpuTime(output->timing);
            else
                timestampPending = false;
        }
        if(direct) {
#if defined(__ANDROID__) || defined(_WIN32)
            const auto start=ProfileClock::now();
            windowSwap.Present(queue,presentIndex);
            output->timing.present=ProfileElapsed(start);
#endif
            output->width=width;output->height=height;
        }
        const auto readStart=ProfileClock::now();
        phaseStart=readStart;
        void *ptr = nullptr;
        Check(vkMapMemory(device, bufferMemory, 0, VK_WHOLE_SIZE, 0, &ptr), "map");
        mapped = true;
        const auto readFlags=memory.memoryTypes[readType].propertyFlags;
        if(live) {
            output->timing.map=ProfileElapsed(phaseStart);
            output->timing.readType=readType;
            output->timing.readFlags=readFlags;
            output->timing.readBytes=bytes;
        }
        phaseStart=ProfileClock::now();
        if (!(readFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            VkMappedMemoryRange range {};
            range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
            range.memory = bufferMemory; range.size = VK_WHOLE_SIZE;
            Check(vkInvalidateMappedMemoryRanges(device, 1, &range), "invalidate");
            if(live)output->timing.invalidate=ProfileElapsed(phaseStart);
        }
        const auto *pixels = static_cast<const uint8_t *>(ptr);
        if(live) {
            // Fence + transfer/host barrier already completed. Invalidate
            // noncoherent memory above before reading. Copy exactly the
            // tightly packed image, not allocation padding.
            phaseStart=ProfileClock::now();
            readScratch.resize(size_t(bytes));
            std::memcpy(readScratch.data(),ptr,size_t(bytes));
            output->timing.bulkCopy=ProfileElapsed(phaseStart);
            phaseStart=ProfileClock::now();
            vkUnmapMemory(device,bufferMemory);mapped=false;
            output->timing.unmap=ProfileElapsed(phaseStart);
            pixels=readScratch.data();
        }
        phaseStart=ProfileClock::now();
        if(direct) {
            // Requested composited logical screenshot. No diagnostic class scan.
            output->screenshotArgb.resize(size_t(width)*height);
            for(size_t i=0;i<output->screenshotArgb.size();++i) {
                const auto *q=pixels+4*i;
                output->screenshotArgb[i]=0xff000000u|(uint32_t(q[0])<<16)|(uint32_t(q[1])<<8)|q[2];
            }
            output->timing.decode=ProfileElapsed(phaseStart);
            output->timing.readback=ProfileElapsed(readStart);
            return "DIRECT "+std::to_string(width)+"x"+std::to_string(height)+" SHOT";
        }
        if(world) {
            std::vector<uint8_t> classes(size_t(width)*height);
            size_t visible=0;
            std::array<size_t,WorldColors.size()> coverage{};
            std::map<uint32_t,uint8_t> palette;
            std::array<bool,256> used{};
            size_t colors=0;
            if(textured) {
                output->indexedPixels.resize(classes.size());
                if(live)output->depth16.resize(classes.size());
                else for(unsigned i=0;i<256;++i)palette.emplace(world->material.words[WorldMaterialData::Palette+i],uint8_t(i));
            }
            for(size_t i=0;i<classes.size();++i) {
                const auto *q=pixels+4*i;
                size_t k=0;
                if(live) {
                    k=q[3];
                    output->indexedPixels[i]=q[0];
                    output->depth16[i]=uint16_t(q[1])|(uint16_t(q[2])<<8);
                    if(k&&!used[q[0]]){used[q[0]]=true;++colors;}
                } else if(textured) {
                    k=q[3];
                    const uint32_t rgb=uint32_t(q[0])|(uint32_t(q[1])<<8)|(uint32_t(q[2])<<16);
                    const auto color=palette.find(rgb);
                    if(color==palette.end())throw std::runtime_error("GPU color outside captured palette");
                    output->indexedPixels[i]=color->second;
                    if(k&&!used[color->second]){used[color->second]=true;++colors;}
                } else for(;k<WorldColors.size();++k) {
                    const auto &rgb=WorldColors[k];
                    if(q[0]==rgb[0]&&q[1]==rgb[1]&&q[2]==rgb[2]&&q[3]==255)break;
                }
                if(k>=WorldColors.size())throw std::runtime_error("Unexpected world pixel");
                classes[i]=uint8_t(k);
                ++coverage[k];
                if(k)++visible;
            }
            if(live) {
                output->timing.decode=ProfileElapsed(phaseStart);
                output->timing.readback=ProfileElapsed(readStart);
            }
            if(mapped){vkUnmapMemory(device,bufferMemory);mapped=false;}
            if(!visible)throw std::runtime_error("World readback is empty");
            output->width=width;output->height=height;output->pixels=std::move(classes);
            const char *depth=depthFormat==VK_FORMAT_D32_SFLOAT?"D32":
                depthFormat==VK_FORMAT_X8_D24_UNORM_PACK32?"D24":"D16";
            return std::string(depth)+" T="+std::to_string(world->terrain)+" M="+std::to_string(world->meshes)+
                " P="+std::to_string(world->panels)+" PX="+std::to_string(visible)+
                " PP="+std::to_string(coverage[6])+" C="+std::to_string(world->culled)
                +(textured?" IDX="+std::to_string(world->material.uploaded)+" RGB="+std::to_string(colors)
                    +" BYTES="+std::to_string(world->material.words.size()*sizeof(uint32_t)):std::string())
                +" S="+std::to_string(world->sprites)+" SP="+std::to_string(coverage[7])
                +" TRN="+std::to_string(world->translatedSprites);
        }
        unsigned green = 0, red = 0, other = 0;
        for (uint32_t i = 0; i < Size * Size; ++i) {
            const auto *p = pixels + i*4;
            if (p[0] == 0 && p[1] == 255 && p[2] == 0 && p[3] == 255) ++green;
            else if (p[0] == 255 && p[1] == 0 && p[2] == 0 && p[3] == 255) ++red;
            else ++other;
        }
        const auto *center = pixels + (Size/2 * Size + Size/2)*4;
        if (other || green < 1000 || green > 1300 || red + green != Size*Size ||
            center[0] != 0 || center[1] != 255 || pixels[0] != 255 || pixels[1] != 0)
            throw std::runtime_error("Readback mismatch G=" + std::to_string(green) +
                " R=" + std::to_string(red) + " other=" + std::to_string(other));
        return std::string(properties.deviceName) + " G=" + std::to_string(green) +
            " R=" + std::to_string(red);
    }
};
#undef INSTANCE_FUNCTIONS
#undef DEVICE_FUNCTIONS
} // namespace

VulkanProbeResult RunVulkanProbe()
{
    try {
        Probe probe;
        return {true, probe.Run()};
    } catch (const std::exception &e) {
        return {false, e.what()};
    } catch (...) {
        return {false, "Unknown Vulkan failure"};
    }
}
static void EnsureWorldWitnesses()
{
        // One hardware depth check per process before real world snapshots.
        // This is a separate 64x64 image, never overlaid on game geometry.
        static bool depthPassed=false;
        if(!depthPassed) {
            const auto witness=BuildWorldDepthWitness();
            VulkanWorldResult depth;
            { Probe probe; probe.Run(&witness,&depth); }
            const auto green=std::count(depth.pixels.begin(),depth.pixels.end(),uint8_t(5));
            const auto brown=std::count(depth.pixels.begin(),depth.pixels.end(),uint8_t(4));
            if(depth.pixels.size()!=4096||green!=1152||brown!=0||depth.pixels[32*64+32]!=5)
                throw std::runtime_error("Vulkan depth witness mismatch");
            depthPassed=true;
        }
        static bool materialPassed=false;
        if(!materialPassed) {
            const auto witness=BuildIndexedMaterialWitness();
            VulkanWorldResult sample;
            { Probe probe;probe.Run(&witness,&sample); }
            const auto check=[&](unsigned x,uint8_t index,uint8_t kind) {
                const size_t i=32*64+x;
                return sample.indexedPixels.size()==4096&&sample.pixels.size()==4096&&
                    sample.indexedPixels[i]==index&&sample.pixels[i]==kind;
            };
            if(!check(8,7,5)||!check(24,22,5)||!check(40,9,1)||!check(56,5,1))
                throw std::runtime_error("Vulkan indexed material witness mismatch");
            materialPassed=true;
        }
        static bool spritePassed=false;
        if(!spritePassed) {
            const auto witness=BuildSpriteMaterialWitness();
            VulkanWorldResult sample;
            { Probe probe;probe.Run(&witness,&sample); }
            const auto check=[&](unsigned x,uint8_t index,uint8_t kind) {
                const size_t i=32*64+x;
                return sample.indexedPixels.size()==4096&&sample.pixels.size()==4096&&
                    sample.indexedPixels[i]==index&&sample.pixels[i]==kind;
            };
            if(!check(8,7,7)||!check(24,50,7)||!check(40,17,7)||!check(56,9,4))
                throw std::runtime_error("Vulkan sprite material witness mismatch");
            spritePassed=true;
        }
}

VulkanWorldResult RunVulkanWorldProbe(const SceneFrame &scene)
{
    VulkanWorldResult result;
    try {
        EnsureWorldWitnesses();
        const auto world=BuildWorldProbeGeometry(scene,true);
        Probe probe;
        result.detail=probe.Run(&world,&result);
        result.passed=true;
    } catch(const std::exception &e) {
        result={false,e.what(),0,0,{}};
    } catch(...) {
        result={false,"Unknown Vulkan world failure",0,0,{}};
    }
    return result;
}
// Separate lifetime for live frames; diagnostic probes never mutate it.
static std::unique_ptr<Probe> LiveProbe;
#if defined(__ANDROID__) || defined(_WIN32)
static std::unique_ptr<Probe> DirectProbe;
static ResidentTerrain DirectTerrain;
static ResidentBillboards DirectEntities;
static GpuBillboardSlots DirectBillboards;
static ResidentMeshes DirectMeshes;
static ResidentWorldMaterials DirectImages;
static NativeUiPacketCache DirectUi;
static NativeUiFrame DirectResidentUi;

static void RebuildDirectFrameResources()
{
    auto next = std::make_unique<Probe>();
    if (DirectProbe && DirectProbe->device && DirectProbe->windowSwap.swap)
        next->TakeDirectContextFrom(*DirectProbe);
    DirectProbe.reset(); // waits and retires only the old frame allocations
    DirectProbe = std::move(next);
}
#endif
void ResetVulkanDirectFrame(){
#if defined(__ANDROID__) || defined(_WIN32)
    DirectProbe.reset();
    DirectTerrain = {};
    DirectEntities = {};
    DirectBillboards = {};
    DirectMeshes = {};
    DirectImages = {};
    DirectUi = {};
    DirectResidentUi = {};
#endif
}
void ResetVulkanWorldFrame(){LiveProbe.reset();ResetVulkanDirectFrame();}

void InvalidateVulkanDirectScene()
{
#if defined(__ANDROID__) || defined(_WIN32)
    // A level change invalidates scene residency, not the native output.
    if (DirectProbe) RebuildDirectFrameResources();
    DirectTerrain = {};
    DirectEntities = {};
    DirectBillboards = {};
    DirectMeshes = {};
    DirectImages = {};
    DirectUi = {};
    DirectResidentUi = {};
#endif
}

#if defined(__ANDROID__) || defined(_WIN32)
static void AppendDirectQuad(WorldProbeGeometry &world, const VulkanDirectUiQuad &q,
    unsigned logicalW, unsigned logicalH)
{
    const auto x = q.x, y = q.y;
    const auto w = q.width, h = q.height, texW = q.texWidth, texH = q.texHeight;
    if (!q.source || !q.sourceGeneration || !w || !h || !texW || !texH || !q.stride
            || size_t(q.srcX) + texW > q.stride || size_t(q.srcY) + texH > q.source->size() / q.stride
            || world.vertices.size() > 999999 - 6)
        throw std::runtime_error("Direct UI budget");
    auto &regions = world.material.resident->rawRegions;
    const ResidentWorldMaterials::RegionKey key { q.sourceGeneration, q.srcX, q.srcY, texW, texH, q.stride };
    const auto cached = regions.find(key);
    uint32_t offset;
    if (cached != regions.end()) {
        offset = cached->second;
    } else {
        std::vector<uint32_t> pixels(size_t(texW) * texH);
        for (size_t row = 0; row < texH; ++row)
            std::copy_n(q.source->data() + (q.srcY + row) * q.stride + q.srcX, texW, pixels.data() + row * texW);
        offset = world.material.AppendRaw(pixels.data(), pixels.size());
        if (offset < ResidentWorldMaterials::UiBase && regions.size() < 4096)
            regions.emplace(key, offset);
    }
    constexpr float depth = 0;
    const float l=2.0f*x/logicalW-1,r=2.0f*(float(x)+w)/logicalW-1;
    const float t=2.0f*y/logicalH-1,b=2.0f*(float(y)+h)/logicalH-1;
    for(const auto &p:std::array<std::array<float,4>,6>{{{l,t,0,0},{r,t,1,0},{r,b,1,1},
        {l,t,0,0},{r,b,1,1},{l,b,0,1}}}) {
        WorldProbeVertex vertex{p[0],p[1],depth,1,0,0,0};
        vertex.u=p[2];vertex.v=p[3];vertex.image=offset;vertex.fallback=texW;vertex.kind=texH;vertex.flags=32;
        world.vertices.push_back(vertex);
    }
}
// Same material storage and draw call as the other direct quads.
// Weapon clipping is in final render-target pixels, not logical pixels.
// Draw after world labels, before the native HUD and touch sprites.
static void AppendDirectWeapon(WorldProbeGeometry &world,const VulkanDirectWeapon &q,
    unsigned logicalW,unsigned logicalH)
{
    if(!q.texWidth||!q.texHeight||!q.clipBottom||q.clipBottom>logicalH||
        q.rgba.size()!=size_t(q.texWidth)*q.texHeight||
        world.vertices.size()>999999-6)throw std::runtime_error("Direct weapon budget");
    const auto offset = world.material.AppendRaw(q.rgba.data(), q.rgba.size());
    constexpr unsigned order[]={0,1,2,0,2,3};
    constexpr float uv[4][2]={{0,0},{1,0},{1,1},{0,1}};
    const auto clip=int32_t(std::round(double(q.clipBottom)*world.height/logicalH));
    for(unsigned i:order) {
        const auto &p=q.corners[i];
        WorldProbeVertex vertex{2.0f*p[0]/logicalW-1,2.0f*p[1]/logicalH-1,0,1,0,0,0};
        vertex.u=uv[i][0];vertex.v=uv[i][1];vertex.image=offset;
        vertex.fallback=q.texWidth;vertex.kind=q.texHeight;vertex.flags=32|64;vertex.light=clip;
        world.vertices.push_back(vertex);
    }
}
// Logical coordinates are interpolated separately from clip coordinates so
// the procedural grain stays in native logical pixel space at any render scale.
// Submit in native order, after the shield and before HUD composition.
static void AppendDirectWeaponTriangle(WorldProbeGeometry &world,
    const VulkanDirectWeaponTriangle &q,unsigned logicalW,unsigned logicalH)
{
    if(!logicalW||!logicalH||!q.clipBottom||q.clipBottom>logicalH||
        world.vertices.size()>999999-3)
        throw std::runtime_error("Direct procedural weapon budget");
    const auto offset = world.material.AppendRaw(q.rgba.data(), q.rgba.size());
    const auto clip=int32_t(std::round(double(q.clipBottom)*world.height/logicalH));
    for(const auto &p:q.points) {
        WorldProbeVertex vertex{2.0f*p[0]/logicalW-1,2.0f*p[1]/logicalH-1,0,1,0,0,0};
        vertex.u=p[0];vertex.v=p[1];vertex.image=offset;vertex.flags=128;vertex.light=clip;
        world.vertices.push_back(vertex);
    }
}
static void AppendNativeUiVertices(WorldProbeGeometry &world,NativeUiRect rect,float depth,
    uint32_t image,uint32_t flags,unsigned logicalW,unsigned logicalH)
{
    if(rect.Empty()||world.vertices.size()>999999-6)throw std::runtime_error("Native UI vertex budget");
    const float l=2.0f*rect.x/logicalW-1,r=2.0f*(float(rect.x)+rect.w)/logicalW-1;
    const float t=2.0f*rect.y/logicalH-1,b=2.0f*(float(rect.y)+rect.h)/logicalH-1;
    for(const auto &p:std::array<std::array<float,4>,6>{{{l,t,0,0},{r,t,1,0},{r,b,1,1},
        {l,t,0,0},{r,b,1,1},{l,b,0,1}}}) {
        WorldProbeVertex v{p[0],p[1],depth,1,0,0,0};
        v.u=p[2];v.v=p[3];v.image=image;v.fallback=unsigned(rect.w);v.kind=unsigned(rect.h);v.flags=flags;
        world.vertices.push_back(v);
    }
}
#endif

VulkanWorldResult RunVulkanDirectFrame(const SceneFrame &scene,const VulkanDirectInput &input)
{
    VulkanWorldResult result;
#if defined(__ANDROID__) || defined(_WIN32)
    try {
        auto phaseStart=ProfileClock::now();
        EnsureWorldWitnesses();
        result.timing.witness=ProfileElapsed(phaseStart);
        phaseStart=ProfileClock::now();
        if(!input.window||!input.width||!input.height||scene.view.width!=int(input.width)||
            scene.view.height<=0||scene.view.height>int(input.height)||!input.nativeUi||!input.blendLut||
            input.nativeUi->width!=input.width||input.nativeUi->height!=input.height)
            throw std::runtime_error("Invalid direct viewport or native UI");
        VisualReplacementLayer replacements;
        VisualReplacementStats stats;
        if (scene.lab.clay && scene.lab.geometry) {
            for (size_t i=0;i<LabGeometry::ClayObjects;++i) {
                ++stats.imported[scene.lab.geometry->categories[i]];
                if (scene.lab.worldReplacement) replacements.Add(scene.lab.geometry->replacementKeys[i]);
            }
        }
        std::array<bool,11> matched{}, unmatched{};
        if (scene.lab.worldReplacement) for (const auto &mesh:scene.triangles) {
            const auto base=TownBuildingVisualKey(0);
            if (mesh.visualKey<base || mesh.visualKey>=base+matched.size()) continue;
            const size_t slot=mesh.visualKey-base;
            if (replacements.Contains(mesh.visualKey)) matched[slot]=true;
            else unmatched[slot]=true;
        }
        if (scene.lab.worldReplacement)
            for (const auto &billboard:scene.billboards)
                if (billboard.entity.kind==SceneEntityKind::Scenery && !replacements.Contains(billboard.visualKey))
                    ++stats.unmatchedScenery;
        stats.replacedBuildings=std::count(matched.begin(),matched.end(),true);
        stats.unmatchedBuildings=std::count(unmatched.begin(),unmatched.end(),true);
        const auto build = [&] {
            return BuildWorldProbeGeometry(scene, true, true, nullptr, nullptr, true, &DirectImages, &DirectTerrain, &DirectEntities, &DirectMeshes, &DirectBillboards,
                scene.lab.worldReplacement ? &replacements : nullptr);
        };
        auto hits = DirectImages.hits, misses = DirectImages.misses;
        WorldProbeGeometry world;
        try {
            world = build();
        } catch (const ResidentAtlasFull &) {
            InvalidateVulkanDirectScene();
            hits = misses = 0;
            world = build();
        }
        result.timing.entityReused = world.billboards ? DirectBillboards.reused : DirectEntities.reused;
        result.timing.entityRevised = world.billboards ? DirectBillboards.revised : DirectEntities.revised;
        result.timing.entityCreated = world.billboards ? DirectBillboards.created : DirectEntities.created;
        result.timing.entityRemoved = world.billboards ? DirectBillboards.removed : DirectEntities.removed;
        result.timing.meshReused = DirectMeshes.reused;
        result.timing.meshRevised = DirectMeshes.revised;
        result.timing.materialHits = DirectImages.hits - hits;
        result.timing.materialMisses = DirectImages.misses - misses;
        result.timing.terrainReused = world.terrainReused;
        result.timing.geometryChunks = DirectTerrain.geometryChunks;
        result.timing.lightChunks = DirectTerrain.lightChunks;
        result.timing.terrainBoundsChanged = DirectTerrain.boundsChanged;
        result.timing.terrainCompacted = DirectTerrain.compacted;
        result.timing.terrainChunks = DirectTerrain.ChunkCount();
        result.timing.culledChunks = DirectTerrain.ChunkCount() - world.terrainDraws.size();
        result.timing.residentMaterials = DirectImages.records.size();
        result.timing.residentBytes = world.atlasBytes;
        result.timing.sceneGeometry = ProfileElapsed(phaseStart);
        const auto uiStart = ProfileClock::now();
        const float fraction=float(scene.view.height)/input.height;
        world.camera = BuildWorldCameraPush(scene.view, fraction);
        world.lab = scene.lab;
        world.replacements=stats;
        world.labView = scene.view;
        for (auto &v : world.vertices)
            if ((v.flags & ModelSpaceTerrain) == 0)
                v.y = v.y * fraction + v.w * (fraction - 1);
        const double scale=std::min({1.0,1280.0/input.width,720.0/input.height});
        world.width=unsigned(std::max(1.0,std::round(input.width*scale)));
        world.height=unsigned(std::max(1.0,std::round(input.height*scale)));
        world.material.words[3]=3; // native indexed direct world, resolved by GPU UI subpass.
        world.material.words[2]=unsigned(std::clamp(std::round(double(world.height)*fraction),1.0,double(world.height)));
        auto uiStage = ProfileClock::now();
        result.timing.uiResidentBytes = PackResidentUi(*input.nativeUi, DirectResidentUi,
            [&](const uint32_t *pixels, size_t count) {
                return input.transientUiAssets ? UINT32_MAX : DirectImages.AddRaw(pixels, count);
            }) * sizeof(uint32_t);
        result.timing.uiAssetMs = ProfileElapsed(uiStage);
        uiStage = ProfileClock::now();
        const auto exact = DirectUi.exactHits, layout = DirectUi.layoutHits, missesUi = DirectUi.layoutMisses;
        const auto packet = DirectUi.Append(DirectResidentUi, world.material.uiWords, input.blendLut,
            WorldMaterialData::MaxWords - ResidentWorldMaterials::UiBase, ResidentWorldMaterials::UiBase);
        result.timing.uiLayoutMs = ProfileElapsed(uiStage);
        result.timing.uiExactHits = DirectUi.exactHits - exact;
        result.timing.uiLayoutHits = DirectUi.layoutHits - layout;
        result.timing.uiLayoutMisses = DirectUi.layoutMisses - missesUi;
        result.timing.uiMissMask = DirectUi.miss;
        result.timing.uiDirtyTiles = DirectUi.dirtyTiles;
        result.timing.uiTileRefs = DirectUi.TileReferences();
        result.timing.uiPeakOccupancy = DirectUi.PeakTileOccupancy();
        result.timing.uiClxHits = input.nativeUi->clxHits;
        result.timing.uiClxDecodes = input.nativeUi->clxDecodes;
        result.timing.uiClxMs = input.nativeUi->clxMs;
        for(const auto &label:DirectResidentUi.labels) {
            const bool pixels=label.op==NativeUiOp::Pixels;
            AppendNativeUiVertices(world,label.rect,label.depth,NativeUiArgument(label,packet.payload),
                pixels?256u:512u,input.width,input.height);
        }
        result.timing.uiBytes=packet.words*4;
        result.timing.uiCommands=input.nativeUi->commands.size();
        result.timing.labels=input.nativeUi->labels.size();
        world.uiFirstVertex=world.vertices.size();
        AppendNativeUiVertices(world,{0,0,int(input.width),int(input.height)},0,packet.header,1024u,input.width,input.height);
        // True RGB foreground materials must follow indexed world/UI resolve.
        for(const auto &q:input.weapons)AppendDirectWeapon(world,q,input.width,input.height);
        for(const auto &q:input.weaponTriangles)AppendDirectWeaponTriangle(world,q,input.width,input.height);
        // Native UI resolve and touch artwork share the final GPU subpass.
        // The native command packet is source assets and draw commands, never a CPU-rendered screen.
        for(const auto &q:input.uiQuads)
            AppendDirectQuad(world, q, input.width, input.height);
        if (world.lab.clay && world.lab.geometry) {
            static std::array<uint32_t,7*16> ramp{};
            static std::array<uint32_t,256> previousPalette{};
            static std::array<std::array<float,3>,7> previousMaterials{};
            const auto first=world.material.words.begin()+WorldMaterialData::Palette;
            if (previousMaterials!=world.lab.geometry->materials || !std::equal(previousPalette.begin(),previousPalette.end(),first)) {
                previousMaterials=world.lab.geometry->materials;
                std::copy_n(first,previousPalette.size(),previousPalette.begin());
                for (size_t color=0;color<7;++color) for (unsigned step=0;step<16;++step) {
                    std::array<int,3> target{};
                    for (unsigned c=0;c<3;++c) {
                        const double linear=world.lab.geometry->materials[color][c]*step/15.0;
                        target[c]=int(std::lround(255*(linear<=.0031308 ? 12.92*linear : 1.055*std::pow(linear,1/2.4)-.055)));
                    }
                    unsigned best=UINT32_MAX;
                    for (unsigned idx=0;idx<256;++idx) {
                        const auto rgb=world.material.words[WorldMaterialData::Palette+idx];
                        unsigned error=0;
                        for (unsigned c=0;c<3;++c) {
                            const int delta=int((rgb>>(c*8))&255)-target[c];
                            error+=unsigned(delta*delta);
                        }
                        if (error<best) { best=error; ramp[color*16+step]=idx; }
                    }
                }
            }
            world.clayPalette=world.material.AppendRaw(ramp.data(),ramp.size());
        }
        result.timing.uiPacket = ProfileElapsed(uiStart);
        result.timing.geometry=ProfileElapsed(phaseStart);
        phaseStart=ProfileClock::now();
        result.timing.bufferGrowth = DirectProbe && DirectProbe->cachedWidth == world.width
            && DirectProbe->cachedHeight == world.height && (!world.lab.geometry || DirectProbe->labPipeline)
            && !DirectProbe->FitsLive(world);
        if (!DirectProbe || !DirectProbe->windowSwap.Fits(input.window,input.vsync)) {
            DirectProbe.reset(); DirectProbe=std::make_unique<Probe>();
        } else if (DirectProbe->image && !DirectProbe->FitsLive(world)) {
            // Different logical resolution/geometry capacity: retain instance,
            // device, native window, VkSurfaceKHR and swapchain.
            RebuildDirectFrameResources();
        }
        result.timing.resources=ProfileElapsed(phaseStart);
        result.detail=DirectProbe->Run(&world,&result,true,&input)+
            " T="+std::to_string(world.terrain)+" M="+std::to_string(world.meshes)+
            " S="+std::to_string(world.sprites)+" UI="+std::to_string(packet.words*4)+
            " UIC="+std::to_string(input.nativeUi->commands.size())+" LBL="+std::to_string(input.nativeUi->labels.size())+
            " UIQ="+std::to_string(input.uiQuads.size())+" WQ="+std::to_string(input.weapons.size())+" WT="+std::to_string(input.weaponTriangles.size());
        result.timing.reliefEvidence=world.reliefEvidence;
        result.passed=true;
    } catch(const std::exception &e) {
        ResetVulkanDirectFrame();result={false,e.what(),0,0,{}};
    } catch(...) {
        ResetVulkanDirectFrame();result={false,"Unknown direct Vulkan error",0,0,{}};
    }
#else
    (void)scene;(void)input;result.detail="Direct presentation not built";
#endif
    return result;
}
VulkanWorldResult RunVulkanWorldFrame(const SceneFrame &scene)
{
    VulkanWorldResult result;
    try {
        auto phaseStart=ProfileClock::now();
        EnsureWorldWitnesses();
        result.timing.witness=ProfileElapsed(phaseStart);
        phaseStart=ProfileClock::now();
        auto world=BuildWorldProbeGeometry(scene,true,true);
        world.material.words[3]=1; // exact index + packed fragment depth, not RGB round trip
        result.timing.geometry=ProfileElapsed(phaseStart);
        phaseStart=ProfileClock::now();
        if(!LiveProbe||!LiveProbe->FitsLive(world)) {
            LiveProbe.reset();
            LiveProbe=std::make_unique<Probe>();
        }
        result.timing.resources=ProfileElapsed(phaseStart);
        result.detail=LiveProbe->Run(&world,&result,true);
        result.passed=true;
    } catch(const std::exception &e) {
        LiveProbe.reset();result={false,e.what(),0,0,{}};
    } catch(...) {
        LiveProbe.reset();result={false,"Unknown live Vulkan failure",0,0,{}};
    }
    return result;
}
} // namespace devilution::first_person
#else
namespace devilution::first_person {
VulkanProbeResult RunVulkanProbe() { return {false, "Vulkan probe not built for this platform"}; }
VulkanWorldResult RunVulkanWorldProbe(const SceneFrame &) { return {false,"Vulkan world probe not built",0,0,{}}; }
VulkanWorldResult RunVulkanWorldFrame(const SceneFrame &) { return {false,"Vulkan live renderer not built",0,0,{}}; }
void ResetVulkanWorldFrame(){}
void ResetVulkanDirectFrame(){}
void InvalidateVulkanDirectScene(){}
VulkanWorldResult RunVulkanDirectFrame(const SceneFrame &,const VulkanDirectInput &){return {false,"Direct presentation not built",0,0,{}};}
}
#endif
