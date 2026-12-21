#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <NoGraphicsAPIUtility/texture_allocator.hpp>
#include <NoGraphicsAPIUtility/upload_queue.hpp>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#else
#include <pthread.h>
#endif
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
struct NativeResources
{
    int32 instances, devices, buffers, memory, semaphores, images, views, pools, queries, pipelines;
};
NativeResources live{};
thread_local const char* failure_operation = nullptr;
thread_local VkResult failure_result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
thread_local uint32 failure_skip = 0;
thread_local gpu::Span<const char* const> advertised_device_extensions{};
thread_local gpu::Span<const char* const> advertised_instance_extensions{};
thread_local bool reject_first_device_only = false;
thread_local bool hide_address_commands = false;
thread_local bool force_descriptor_buffer = false;
thread_local bool hide_optional_features = false;
thread_local VkBool32 enabled_input_output16 = VK_FALSE;
thread_local VkBool32 enabled_push_constant16 = VK_FALSE;
thread_local VkBool32 enabled_uniform_buffer16 = VK_FALSE;
thread_local bool hide_required_features = false;
thread_local bool hide_barycentric = false;
thread_local bool hide_geometry_shader = false;
thread_local VkBool32 enabled_barycentric = VK_FALSE;
thread_local VkBool32 enabled_geometry_shader = VK_FALSE;
thread_local bool enabled_barycentric_extension = false;
thread_local bool hide_memory_budget = false;
thread_local bool enabled_memory_budget_extension = false;
thread_local uint32 last_memory_type = VK_MAX_MEMORY_TYPES;
thread_local uint32 advertised_api_version = 0;
thread_local uint32 descriptor_layout_limit = 0;
thread_local uint32 device_extension_queries = 0;
thread_local gpu::Span<const uint32> surface_format_counts{};
thread_local uint32 surface_format_queries = 0;
uint32 command_allocations = 0, command_frees = 0;
VkImageUsageFlags last_view_usage = 0;
uint32 failures = 0, reports = 0;
bool reported_fatal = false;
char diagnostic[2048]{};
uint32 instance_layers = 0;

VkResult enumerate_extensions(gpu::Span<const char* const> names, uint32* count, VkExtensionProperties* values) noexcept
{
    if (!values) { *count = uint32(names.size); return VK_SUCCESS; }
    const uint32 written = *count < names.size ? *count : uint32(names.size);
    for (uint32 index = 0; index < written; ++index)
    {
        values[index] = {.specVersion = 1};
        snprintf(values[index].extensionName, sizeof(values[index].extensionName), "%s", names.data[index]);
    }
    *count = written;
    return written == names.size ? VK_SUCCESS : VK_INCOMPLETE;
}

VkResult VKAPI_CALL test_vkEnumerateDeviceExtensionProperties(VkPhysicalDevice physical, const char* layer, uint32* count, VkExtensionProperties* values)
{
    if (advertised_device_extensions.data && (!reject_first_device_only || device_extension_queries++ == 0))
        return enumerate_extensions(advertised_device_extensions, count, values);
    const VkResult result = vkEnumerateDeviceExtensionProperties(physical, layer, count, values);
    if ((hide_address_commands || hide_memory_budget || force_descriptor_buffer || descriptor_layout_limit) && values && result == VK_SUCCESS)
    {
        uint32 written = 0;
        for (uint32 index = 0; index < *count; ++index)
        {
            if (hide_address_commands && !strcmp(values[index].extensionName, VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME)) continue;
            if (hide_memory_budget && !strcmp(values[index].extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME)) continue;
            if ((force_descriptor_buffer || descriptor_layout_limit) && !strcmp(values[index].extensionName, VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME)) continue;
            values[written++] = values[index];
        }
        *count = written;
    }
    return result;
}

void VKAPI_CALL test_vkGetPhysicalDeviceFeatures2(VkPhysicalDevice physical, VkPhysicalDeviceFeatures2* features)
{
    vkGetPhysicalDeviceFeatures2(physical, features);
    if (hide_optional_features)
    {
        features->features.shaderStorageImageReadWithoutFormat = VK_FALSE;
        features->features.shaderStorageImageWriteWithoutFormat = VK_FALSE;
        features->features.textureCompressionBC = VK_FALSE;
        features->features.textureCompressionASTC_LDR = VK_FALSE;
    }
    if (hide_geometry_shader) features->features.geometryShader = VK_FALSE;
    for (VkBaseOutStructure* next = static_cast<VkBaseOutStructure*>(features->pNext); next; next = next->pNext)
    {
        if (hide_optional_features && next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES)
        {
            VkPhysicalDeviceVulkan11Features* vulkan11 = reinterpret_cast<VkPhysicalDeviceVulkan11Features*>(next);
            vulkan11->storageInputOutput16 = VK_FALSE;
            vulkan11->storagePushConstant16 = VK_FALSE;
            vulkan11->uniformAndStorageBuffer16BitAccess = VK_FALSE;
        }
        if (hide_required_features && next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES)
        {
            VkPhysicalDeviceVulkan12Features* vulkan12 = reinterpret_cast<VkPhysicalDeviceVulkan12Features*>(next);
            vulkan12->shaderFloat16 = VK_FALSE;
            vulkan12->bufferDeviceAddress = VK_FALSE;
        }
        if (hide_barycentric && next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR)
            reinterpret_cast<VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR*>(next)->fragmentShaderBarycentric = VK_FALSE;
    }
}

void VKAPI_CALL test_vkGetPhysicalDeviceProperties2(VkPhysicalDevice physical, VkPhysicalDeviceProperties2* properties)
{
    vkGetPhysicalDeviceProperties2(physical, properties);
    if (advertised_api_version) properties->properties.apiVersion = advertised_api_version;
}

void VKAPI_CALL test_vkGetDescriptorSetLayoutSupport(VkDevice device, const VkDescriptorSetLayoutCreateInfo* info, VkDescriptorSetLayoutSupport* support)
{
    vkGetDescriptorSetLayoutSupport(device, info, support);
    if (!descriptor_layout_limit || info->bindingCount != 1) return;
    for (VkBaseOutStructure* next = static_cast<VkBaseOutStructure*>(support->pNext); next; next = next->pNext)
    {
        if (next->sType != VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_LAYOUT_SUPPORT) continue;
        VkDescriptorSetVariableDescriptorCountLayoutSupport* variable = reinterpret_cast<VkDescriptorSetVariableDescriptorCountLayoutSupport*>(next);
        if (info->pBindings[0].descriptorCount > descriptor_layout_limit)
        {
            support->supported = VK_FALSE;
            variable->maxVariableDescriptorCount = 0; // Undefined for unsupported layouts; drivers need not return the limit.
        }
        else if (variable->maxVariableDescriptorCount > descriptor_layout_limit)
            variable->maxVariableDescriptorCount = descriptor_layout_limit;
    }
}

VkResult VKAPI_CALL test_vkEnumerateInstanceExtensionProperties(const char* layer, uint32* count, VkExtensionProperties* values)
{
    return advertised_instance_extensions.data ? enumerate_extensions(advertised_instance_extensions, count, values)
        : vkEnumerateInstanceExtensionProperties(layer, count, values);
}

VkResult VKAPI_CALL test_vkEnumeratePhysicalDevices(VkInstance instance, uint32* count, VkPhysicalDevice* values)
{
    const uint32 capacity = *count;
    const VkResult result = vkEnumeratePhysicalDevices(instance, count, values);
    if (reject_first_device_only && result == VK_SUCCESS && values && *count && capacity > *count)
    {
        for (uint32 index = *count; index != 0; --index) values[index] = values[index - 1];
        ++*count;
    }
    return result;
}

// Models a driver whose surface format list changes between queries: each query sees the next count, and the last count repeats.
VkResult VKAPI_CALL test_vkGetPhysicalDeviceSurfaceFormatsKHR(VkPhysicalDevice physical, VkSurfaceKHR surface, uint32* count, VkSurfaceFormatKHR* values)
{
    if (!surface_format_counts.data) return vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, count, values);
    const uint32 query = surface_format_queries++;
    const uint32 available = surface_format_counts.data[query < surface_format_counts.size ? query : surface_format_counts.size - 1];
    if (!values) { *count = available; return VK_SUCCESS; }
    const uint32 written = *count < available ? *count : available;
    for (uint32 index = 0; index < written; ++index)
        values[index] = {.format = index == 0 ? VK_FORMAT_B8G8R8A8_SRGB : VK_FORMAT_R16G16B16A16_SFLOAT,
            .colorSpace = index < 14 ? VK_COLOR_SPACE_SRGB_NONLINEAR_KHR : VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT};
    *count = written;
    return written == available ? VK_SUCCESS : VK_INCOMPLETE;
}

// A zero extent lets recreate_swapchain finish after the format check without a native swapchain.
VkResult VKAPI_CALL test_vkGetPhysicalDeviceSurfaceCapabilities2KHR(VkPhysicalDevice physical, const VkPhysicalDeviceSurfaceInfo2KHR* info,
    VkSurfaceCapabilities2KHR* capabilities)
{
    if (!surface_format_counts.data) return vkGetPhysicalDeviceSurfaceCapabilities2KHR(physical, info, capabilities);
    capabilities->surfaceCapabilities = {.minImageCount = 2, .currentExtent = {.width = 0, .height = 0},
        .supportedCompositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, .supportedUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT};
    return VK_SUCCESS;
}

bool inject(const char* operation) noexcept
{
    if (!failure_operation || strcmp(failure_operation, operation)) return false;
    if (failure_skip) { --failure_skip; return false; }
    failure_operation = nullptr;
    return true;
}

#define TEST_CREATE(name, parameters, arguments, counter) \
    VkResult VKAPI_CALL test_##name parameters \
    { \
        if (inject(#name)) return failure_result; \
        const VkResult result = name arguments; \
        if (result == VK_SUCCESS) ++live.counter; \
        return result; \
    }
#define TEST_DESTROY(name, parameters, arguments, handle, counter) \
    void VKAPI_CALL test_##name parameters \
    { \
        if (handle) --live.counter; \
        name arguments; \
    }
#define TEST_RESULT(name, parameters, arguments) \
    VkResult VKAPI_CALL test_##name parameters \
    { \
        return inject(#name) ? failure_result : name arguments; \
    }

VkResult VKAPI_CALL test_vkCreateInstance(const VkInstanceCreateInfo* info, const VkAllocationCallbacks* allocator, VkInstance* instance)
{
    instance_layers = info->enabledLayerCount;
    if (inject("vkCreateInstance")) return failure_result;
    const VkResult result = vkCreateInstance(info, allocator, instance);
    if (result == VK_SUCCESS) ++live.instances;
    return result;
}
TEST_CREATE(vkCreateBuffer, (VkDevice device, const VkBufferCreateInfo* info, const VkAllocationCallbacks* allocator, VkBuffer* buffer),
    (device, info, allocator, buffer), buffers)
TEST_CREATE(vkAllocateMemory, (VkDevice device, const VkMemoryAllocateInfo* info, const VkAllocationCallbacks* allocator, VkDeviceMemory* memory),
    (device, info, allocator, memory), memory)
TEST_CREATE(vkCreateSemaphore, (VkDevice device, const VkSemaphoreCreateInfo* info, const VkAllocationCallbacks* allocator, VkSemaphore* semaphore),
    (device, info, allocator, semaphore), semaphores)
TEST_CREATE(vkCreateImage, (VkDevice device, const VkImageCreateInfo* info, const VkAllocationCallbacks* allocator, VkImage* image),
    (device, info, allocator, image), images)
TEST_CREATE(vkCreateCommandPool, (VkDevice device, const VkCommandPoolCreateInfo* info, const VkAllocationCallbacks* allocator, VkCommandPool* pool),
    (device, info, allocator, pool), pools)
TEST_CREATE(vkCreateQueryPool, (VkDevice device, const VkQueryPoolCreateInfo* info, const VkAllocationCallbacks* allocator, VkQueryPool* pool),
    (device, info, allocator, pool), queries)
TEST_CREATE(vkCreateComputePipelines, (VkDevice device, VkPipelineCache cache, uint32 count, const VkComputePipelineCreateInfo* info,
    const VkAllocationCallbacks* allocator, VkPipeline* pipelines), (device, cache, count, info, allocator, pipelines), pipelines)
TEST_CREATE(vkCreateGraphicsPipelines, (VkDevice device, VkPipelineCache cache, uint32 count, const VkGraphicsPipelineCreateInfo* info,
    const VkAllocationCallbacks* allocator, VkPipeline* pipelines), (device, cache, count, info, allocator, pipelines), pipelines)
TEST_RESULT(vkBindBufferMemory, (VkDevice device, VkBuffer buffer, VkDeviceMemory memory, VkDeviceSize offset), (device, buffer, memory, offset))
TEST_RESULT(vkBindImageMemory, (VkDevice device, VkImage image, VkDeviceMemory memory, VkDeviceSize offset), (device, image, memory, offset))
TEST_RESULT(vkMapMemory, (VkDevice device, VkDeviceMemory memory, VkDeviceSize offset, VkDeviceSize size, VkMemoryMapFlags flags, void** data),
    (device, memory, offset, size, flags, data))
TEST_RESULT(vkQueueSubmit2, (VkQueue queue, uint32 count, const VkSubmitInfo2* submits, VkFence fence), (queue, count, submits, fence))
TEST_RESULT(vkWaitSemaphores, (VkDevice device, const VkSemaphoreWaitInfo* info, uint64 timeout), (device, info, timeout))
TEST_RESULT(vkGetQueryPoolResults, (VkDevice device, VkQueryPool pool, uint32 first, uint32 count, size_t size, void* data, VkDeviceSize stride,
    VkQueryResultFlags flags), (device, pool, first, count, size, data, stride, flags))
TEST_RESULT(vkDeviceWaitIdle, (VkDevice device), (device))
TEST_DESTROY(vkDestroyInstance, (VkInstance instance, const VkAllocationCallbacks* allocator), (instance, allocator), instance, instances)
TEST_DESTROY(vkDestroyDevice, (VkDevice device, const VkAllocationCallbacks* allocator), (device, allocator), device, devices)
TEST_DESTROY(vkDestroyBuffer, (VkDevice device, VkBuffer buffer, const VkAllocationCallbacks* allocator), (device, buffer, allocator), buffer, buffers)
TEST_DESTROY(vkFreeMemory, (VkDevice device, VkDeviceMemory memory, const VkAllocationCallbacks* allocator), (device, memory, allocator), memory, memory)
TEST_DESTROY(vkDestroySemaphore, (VkDevice device, VkSemaphore semaphore, const VkAllocationCallbacks* allocator),
    (device, semaphore, allocator), semaphore, semaphores)
TEST_DESTROY(vkDestroyImage, (VkDevice device, VkImage image, const VkAllocationCallbacks* allocator), (device, image, allocator), image, images)
TEST_DESTROY(vkDestroyImageView, (VkDevice device, VkImageView view, const VkAllocationCallbacks* allocator), (device, view, allocator), view, views)
TEST_DESTROY(vkDestroyCommandPool, (VkDevice device, VkCommandPool pool, const VkAllocationCallbacks* allocator), (device, pool, allocator), pool, pools)
TEST_DESTROY(vkDestroyQueryPool, (VkDevice device, VkQueryPool pool, const VkAllocationCallbacks* allocator), (device, pool, allocator), pool, queries)
TEST_DESTROY(vkDestroyPipeline, (VkDevice device, VkPipeline pipeline, const VkAllocationCallbacks* allocator),
    (device, pipeline, allocator), pipeline, pipelines)

VkResult VKAPI_CALL test_vkCreateImageView(VkDevice device, const VkImageViewCreateInfo* info, const VkAllocationCallbacks* allocator, VkImageView* view)
{
    last_view_usage = 0;
    for (const VkBaseInStructure* next = static_cast<const VkBaseInStructure*>(info->pNext); next; next = next->pNext)
        if (next->sType == VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO)
            last_view_usage = reinterpret_cast<const VkImageViewUsageCreateInfo*>(next)->usage;
    if (inject("vkCreateImageView")) return failure_result;
    const VkResult result = vkCreateImageView(device, info, allocator, view);
    if (result == VK_SUCCESS) ++live.views;
    return result;
}

VkResult VKAPI_CALL test_vkAllocateCommandBuffers(VkDevice device, const VkCommandBufferAllocateInfo* info, VkCommandBuffer* commands)
{
    if (inject("vkAllocateCommandBuffers")) return failure_result;
    const VkResult result = vkAllocateCommandBuffers(device, info, commands);
    if (result == VK_SUCCESS) command_allocations += info->commandBufferCount;
    return result;
}

void VKAPI_CALL test_vkFreeCommandBuffers(VkDevice device, VkCommandPool pool, uint32 count, const VkCommandBuffer* commands)
{
    command_frees += count;
    vkFreeCommandBuffers(device, pool, count, commands);
}

#undef TEST_CREATE
#undef TEST_DESTROY
#undef TEST_RESULT

VkResult VKAPI_CALL record_vkAllocateMemory(VkDevice device, const VkMemoryAllocateInfo* info, const VkAllocationCallbacks* allocator,
                                            VkDeviceMemory* memory)
{
    last_memory_type = info->memoryTypeIndex;
    return test_vkAllocateMemory(device, info, allocator, memory);
}

VkResult VKAPI_CALL test_vkCreateDevice(VkPhysicalDevice physical, const VkDeviceCreateInfo* info,
                                       const VkAllocationCallbacks* allocator, VkDevice* device)
{
    enabled_input_output16 = VK_FALSE;
    enabled_push_constant16 = VK_FALSE;
    enabled_uniform_buffer16 = VK_FALSE;
    enabled_barycentric = VK_FALSE;
    enabled_geometry_shader = VK_FALSE;
    enabled_barycentric_extension = false;
    enabled_memory_budget_extension = false;
    for (uint32 index = 0; index < info->enabledExtensionCount; ++index)
    {
        enabled_barycentric_extension |= !strcmp(info->ppEnabledExtensionNames[index], VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME);
        enabled_memory_budget_extension |= !strcmp(info->ppEnabledExtensionNames[index], VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    }
    for (const VkBaseInStructure* next = static_cast<const VkBaseInStructure*>(info->pNext); next; next = next->pNext)
    {
        if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES)
        {
            const VkPhysicalDeviceVulkan11Features& features = *reinterpret_cast<const VkPhysicalDeviceVulkan11Features*>(next);
            enabled_input_output16 = features.storageInputOutput16;
            enabled_push_constant16 = features.storagePushConstant16;
            enabled_uniform_buffer16 = features.uniformAndStorageBuffer16BitAccess;
            if (hide_optional_features && (enabled_input_output16 || enabled_push_constant16 || enabled_uniform_buffer16)) return VK_ERROR_FEATURE_NOT_PRESENT;
        }
        if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2)
            enabled_geometry_shader = reinterpret_cast<const VkPhysicalDeviceFeatures2*>(next)->features.geometryShader;
        if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR)
            enabled_barycentric = reinterpret_cast<const VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR*>(next)->fragmentShaderBarycentric;
        if (hide_optional_features && next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2)
        {
            const VkPhysicalDeviceFeatures& features = reinterpret_cast<const VkPhysicalDeviceFeatures2*>(next)->features;
            if (features.shaderStorageImageReadWithoutFormat || features.shaderStorageImageWriteWithoutFormat ||
                features.textureCompressionBC || features.textureCompressionASTC_LDR) return VK_ERROR_FEATURE_NOT_PRESENT;
        }
    }
    if (inject("vkCreateDevice")) return failure_result;
    const VkResult result = vkCreateDevice(physical, info, allocator, device);
    if (result == VK_SUCCESS) ++live.devices;
    return result;
}
}

// Inject only the test translation unit's native calls; normal calls still use the real driver.
#define vkCreateInstance test_vkCreateInstance
#define vkEnumerateDeviceExtensionProperties test_vkEnumerateDeviceExtensionProperties
#define vkEnumerateInstanceExtensionProperties test_vkEnumerateInstanceExtensionProperties
#define vkEnumeratePhysicalDevices test_vkEnumeratePhysicalDevices
#define vkGetPhysicalDeviceFeatures2 test_vkGetPhysicalDeviceFeatures2
#define vkGetPhysicalDeviceProperties2 test_vkGetPhysicalDeviceProperties2
#define vkGetDescriptorSetLayoutSupport test_vkGetDescriptorSetLayoutSupport
#define vkGetPhysicalDeviceSurfaceFormatsKHR test_vkGetPhysicalDeviceSurfaceFormatsKHR
#define vkGetPhysicalDeviceSurfaceCapabilities2KHR test_vkGetPhysicalDeviceSurfaceCapabilities2KHR
#define vkCreateDevice test_vkCreateDevice
#define vkCreateBuffer test_vkCreateBuffer
#define vkAllocateMemory record_vkAllocateMemory
#define vkBindBufferMemory test_vkBindBufferMemory
#define vkMapMemory test_vkMapMemory
#define vkCreateSemaphore test_vkCreateSemaphore
#define vkCreateImage test_vkCreateImage
#define vkBindImageMemory test_vkBindImageMemory
#define vkCreateImageView test_vkCreateImageView
#define vkCreateCommandPool test_vkCreateCommandPool
#define vkAllocateCommandBuffers test_vkAllocateCommandBuffers
#define vkCreateQueryPool test_vkCreateQueryPool
#define vkCreateComputePipelines test_vkCreateComputePipelines
#define vkCreateGraphicsPipelines test_vkCreateGraphicsPipelines
#define vkDestroyInstance test_vkDestroyInstance
#define vkDestroyDevice test_vkDestroyDevice
#define vkDestroyBuffer test_vkDestroyBuffer
#define vkFreeMemory test_vkFreeMemory
#define vkDestroySemaphore test_vkDestroySemaphore
#define vkDestroyImage test_vkDestroyImage
#define vkDestroyImageView test_vkDestroyImageView
#define vkDestroyCommandPool test_vkDestroyCommandPool
#define vkFreeCommandBuffers test_vkFreeCommandBuffers
#define vkDestroyQueryPool test_vkDestroyQueryPool
#define vkDestroyPipeline test_vkDestroyPipeline
#define vkQueueSubmit2 test_vkQueueSubmit2
#define vkWaitSemaphores test_vkWaitSemaphores
#define vkGetQueryPoolResults test_vkGetQueryPoolResults
#define vkDeviceWaitIdle test_vkDeviceWaitIdle
#include "../src/NoGraphicsAPI.cpp"

namespace
{
void check(bool condition, const char* message) noexcept
{
    if (condition) return;
    fprintf(stderr, "FAIL: %s [%s]\n", message, diagnostic);
    ++failures;
}

void receive_error(const char* message, bool fatal) noexcept
{
    ++reports;
    reported_fatal |= fatal;
    snprintf(diagnostic, sizeof(diagnostic), "%s", message);
}

void arm(const char* operation, VkResult result = VK_ERROR_OUT_OF_DEVICE_MEMORY, uint32 skip = 0) noexcept
{
    failure_operation = operation;
    failure_result = result;
    failure_skip = skip;
    reports = 0;
    reported_fatal = false;
    diagnostic[0] = '\0';
}

void unchanged(const NativeResources& before) noexcept
{
    check(live.instances == before.instances && live.devices == before.devices && live.buffers == before.buffers && live.memory == before.memory
        && live.semaphores == before.semaphores && live.images == before.images && live.views == before.views && live.pools == before.pools
        && live.queries == before.queries && live.pipelines == before.pipelines, "partial native resources are released");
}

void reported(const char* operation, const NativeResources& before, bool bytes = false) noexcept
{
    char result[64];
    snprintf(result, sizeof(result), "Vulkan result %d", int(failure_result));
    check(!failure_operation, "the selected native failure was reached");
    check(reports == 1 && !reported_fatal, "one nonfatal diagnostic accompanies the returned failure");
    check(strstr(diagnostic, operation) && strstr(diagnostic, result), "diagnostic identifies the failing native operation and result");
    if (bytes) check(strstr(diagnostic, "MiB requested") != nullptr, "allocation diagnostics include the requested memory size");
    unchanged(before);
}

void extension_failures(gpu::Device* device) noexcept
{
    const NativeResources before = live;
    const char* missing_heap[]{VK_KHR_SHADER_UNTYPED_POINTERS_EXTENSION_NAME, VK_EXT_MESH_SHADER_EXTENSION_NAME, VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME};
    advertised_device_extensions = missing_heap;
    arm(nullptr);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported, "missing required device extension rejects the device");
    check(reports == 1 && !reported_fatal && strstr(diagnostic, VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME), "missing extension is reported once");
    check(!strstr(diagnostic, VK_EXT_MESH_SHADER_EXTENSION_NAME) && !strstr(diagnostic, VK_KHR_SHADER_UNTYPED_POINTERS_EXTENSION_NAME)
        && !strstr(diagnostic, VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME), "available and optional extensions are omitted from the diagnostic");
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(device->physical_device, &properties);
    check(strstr(diagnostic, properties.deviceName) != nullptr, "missing device extensions identify the GPU");
    unchanged(before);

    const char* missing_heap_and_mesh[]{VK_KHR_SHADER_UNTYPED_POINTERS_EXTENSION_NAME};
    advertised_device_extensions = missing_heap_and_mesh;
    arm(nullptr);
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "multiple missing extensions produce one failure diagnostic");
    check(strstr(diagnostic, VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME) && strstr(diagnostic, VK_EXT_MESH_SHADER_EXTENSION_NAME)
        && !strstr(diagnostic, VK_KHR_SHADER_UNTYPED_POINTERS_EXTENSION_NAME), "all missing required extensions are listed");
    unchanged(before);

    const char* missing_barycentric[]{VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME, VK_KHR_SHADER_UNTYPED_POINTERS_EXTENSION_NAME,
                                      VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME, VK_EXT_MESH_SHADER_EXTENSION_NAME};
    advertised_device_extensions = missing_barycentric;
    arm(nullptr);
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "a missing barycentric extension rejects the device");
    check(strstr(diagnostic, VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME) && !strstr(diagnostic, VK_EXT_MESH_SHADER_EXTENSION_NAME),
        "only the missing barycentric extension is listed");
    unchanged(before);

    advertised_device_extensions = missing_heap;
    reject_first_device_only = true;
    device_extension_queries = 0;
    arm(nullptr);
    init = gpu::create_device();
    check(init.device && init.error == gpu::Error::none && device_extension_queries >= 2 && reports == 0,
        "a rejected GPU does not report startup errors when another compatible candidate is selected");
    if (init.device) { gpu::wait_idle(init.device); gpu::destroy_device(init.device); }
    reject_first_device_only = false;
    advertised_device_extensions = {};
    unchanged(before);

    hide_address_commands = true;
    arm(nullptr);
    init = gpu::create_device();
    check(init.device && init.error == gpu::Error::none && reports == 0,
        "missing optional device address commands succeeds without an extension diagnostic");
    if (init.device) { gpu::wait_idle(init.device); gpu::destroy_device(init.device); }
    hide_address_commands = false;
    unchanged(before);

#if defined(_WIN32) || defined(__linux__)
#if defined(_WIN32)
    const char* native_extension = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
    void* window = reinterpret_cast<void*>(uintptr(1));
#else
    const char* native_extension = VK_KHR_XLIB_SURFACE_EXTENSION_NAME;
    gpu::LinuxWindow native{.display = reinterpret_cast<void*>(uintptr(1)), .x11_window = 1};
    void* window = &native;
#endif
    const char* missing_surface[]{native_extension, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME};
    advertised_instance_extensions = missing_surface;
    arm(nullptr);
    init = gpu::create_device({.window = window});
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "missing instance extensions fail before creating a window surface");
    check(strstr(diagnostic, VK_KHR_SURFACE_EXTENSION_NAME) && !strstr(diagnostic, VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME)
        && !strstr(diagnostic, VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME), "instance diagnostic omits optional surface maintenance extensions");
    check(!strstr(diagnostic, native_extension) && !strstr(diagnostic, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME)
        && !strstr(diagnostic, VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME), "instance diagnostic omits available and unused optional extensions");
    advertised_instance_extensions = {};
    unchanged(before);
#endif
}

void descriptor_fallback_policy(gpu::Device* device) noexcept
{
    const NativeResources before = live;
    force_descriptor_buffer = true;
    arm(nullptr);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported, "heap-only startup rejects a GPU without native heaps");
    check(reports == 1 && !reported_fatal && strstr(diagnostic, VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME),
        "heap-only startup identifies the missing extension for the application's error UI");
    unchanged(before);

    static VkExtensionProperties extensions[gpu::max_device_extensions]{};
    uint32 count = 0;
    if (gpu::enumerate_device_extensions(device->physical_device, {extensions, gpu::max_device_extensions}, count) == gpu::Error::none &&
        gpu::has_name({extensions, count}, VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME))
    {
        arm(nullptr);
        init = gpu::create_device({.allow_descriptor_buffer_fallback = true});
        check(init.device && init.error == gpu::Error::none && reports == 0, "explicit opt-in permits the descriptor-buffer device");
        if (init.device)
        {
            check(gpu::get_device_caps(init.device).descriptor_buffer_fallback, "capabilities expose the selected fallback");
            const uint32 heap_only[]{0x5341474e, 1, 20, 0, 0x07230203, 0x00010500, 0, 1, 0};
            for (uint32 offset : {0u, 4u})
            {
                arm(nullptr);
                gpu::PSO* pso = gpu::create_compute_pso(init.device,
                    {.code = {reinterpret_cast<const byte*>(heap_only + offset), sizeof(heap_only) - offset * sizeof(uint32)}});
                check(!pso && reports == 1 && !reported_fatal && strstr(diagnostic, "--descriptor-buffer-fallback"),
                    "heap-only packages and raw native SPIR-V report a missing fallback before creating a pipeline");
                if (pso) gpu::destroy_pso(pso);
            }
            gpu::wait_idle(init.device);
            gpu::destroy_device(init.device);
        }
    }
    force_descriptor_buffer = false;
    unchanged(before);
    arm(nullptr);
    init = gpu::create_device({.allow_descriptor_buffer_fallback = true});
    check(init.device && !gpu::get_device_caps(init.device).descriptor_buffer_fallback, "opt-in continues to prefer native descriptor heaps");
    if (init.device) { gpu::wait_idle(init.device); gpu::destroy_device(init.device); }
    unchanged(before);
}

void descriptor_layout_limits(gpu::Device* device) noexcept
{
    VkExtensionProperties extensions[gpu::max_device_extensions]{};
    uint32 count = 0;
    if (gpu::enumerate_device_extensions(device->physical_device, {extensions, gpu::max_device_extensions}, count) != gpu::Error::none ||
        !gpu::has_name({extensions, count}, VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME)) return;
    const NativeResources before = live;
    descriptor_layout_limit = 64;
    arm(nullptr);
    const gpu::DeviceInit init = gpu::create_device({.allow_descriptor_buffer_fallback = true});
    check(init.device && init.error == gpu::Error::none && reports == 0,
        "descriptor buffers initialize when the layout limit is lower than the physical descriptor limits");
    if (init.device)
    {
        check(!init.device->descriptor_heap, "the restricted layout test uses descriptor buffers");
        for (uint32 value : init.device->descriptor_counts)
            check(value > 0 && value <= descriptor_layout_limit, "private layouts respect the driver layout limit");
        gpu::TextureDescriptorHeap* textures = gpu::create_texture_descriptor_heap(init.device, 4);
        gpu::SamplerDescriptorHeap* samplers = gpu::create_sampler_descriptor_heap(init.device, 4);
        check(textures && samplers, "descriptor heaps remain available with restricted layouts");
        gpu::wait_idle(init.device);
        gpu::destroy_texture_descriptor_heap(textures);
        gpu::destroy_sampler_descriptor_heap(samplers);
        gpu::destroy_device(init.device);
    }
    descriptor_layout_limit = 0;
    unchanged(before);
}

void capability_failures() noexcept
{
    const NativeResources before = live;
    hide_required_features = true;
    arm(nullptr);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "missing required features reject the device with one diagnostic");
    check(strstr(diagnostic, "missing required Vulkan features:") && strstr(diagnostic, "shaderFloat16") && strstr(diagnostic, "bufferDeviceAddress"),
        "the diagnostic names every missing queried feature");
    check(!strstr(diagnostic, "storagePushConstant16") && !strstr(diagnostic, "memory, shader, or presentation"),
        "the feature diagnostic omits unused features and the ambiguous catch-all");
    hide_required_features = false;
    unchanged(before);

    hide_barycentric = true;
    arm(nullptr);
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "missing fragmentShaderBarycentric rejects the device");
    check(strstr(diagnostic, "fragmentShaderBarycentric") && !strstr(diagnostic, "geometryShader"), "the diagnostic names fragmentShaderBarycentric");
    hide_barycentric = false;
    unchanged(before);

    hide_geometry_shader = true;
    arm(nullptr);
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "missing geometryShader rejects the device");
    check(strstr(diagnostic, "geometryShader") && !strstr(diagnostic, "fragmentShaderBarycentric"), "the diagnostic names geometryShader");
    hide_geometry_shader = false;
    unchanged(before);

    advertised_api_version = VK_MAKE_API_VERSION(0, 1, 3, 280);
    arm(nullptr);
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::unsupported && reports == 1, "an old Vulkan API version rejects the device");
    check(strstr(diagnostic, "Vulkan 1.3.280 reported; Vulkan 1.4 is required."), "the version diagnostic includes the actual driver API version");
    advertised_api_version = 0;
    unchanged(before);
}

void memory_budgets(gpu::Device* device) noexcept
{
    VkExtensionProperties extensions[gpu::max_device_extensions]{};
    uint32 count = 0;
    const bool offered = gpu::enumerate_device_extensions(device->physical_device, {extensions, gpu::max_device_extensions}, count) == gpu::Error::none &&
        gpu::has_name({extensions, count}, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    if (!offered) printf("NOTE: the driver does not offer VK_EXT_memory_budget. Only the absent case runs.\n");
    const NativeResources before = live;
    for (uint32 mode = 0; mode < 2; ++mode)
    {
        hide_memory_budget = mode == 1;
        const bool expected = offered && !hide_memory_budget;
        arm(nullptr);
        const gpu::DeviceInit init = gpu::create_device();
        check(init.device && init.error == gpu::Error::none && reports == 0, "devices initialize with VK_EXT_memory_budget offered or hidden");
        if (!init.device) continue;
        check(enabled_memory_budget_extension == expected, "create_device enables VK_EXT_memory_budget exactly when the device offers it");
        constexpr uint64 heap_size = 16ull << 20;
        for (gpu::MemoryType memory : {gpu::MemoryType::cpu_visible, gpu::MemoryType::gpu_only, gpu::MemoryType::readback})
        {
            const gpu::MemoryBudget empty = gpu::get_memory_budget(init.device, memory);
            last_memory_type = VK_MAX_MEMORY_TYPES;
            const gpu::GpuHeap heap = gpu::create_gpu_heap(init.device, heap_size, memory);
            check(heap.owner && last_memory_type < VK_MAX_MEMORY_TYPES, "the budget test heap allocates");
            if (!heap.owner) continue;
            const gpu::MemoryBudget used = gpu::get_memory_budget(init.device, memory);
            check(empty.supported == expected && used.supported == expected, "the query reports whether VK_EXT_memory_budget is enabled");
            check(used.heap_index == init.device->memory_properties.memoryTypes[last_memory_type].heapIndex,
                "the query names the Vulkan heap that create_gpu_heap allocates the memory type from");
            if (expected)
                check(used.budget_bytes > 0 && used.usage_bytes >= empty.usage_bytes + heap_size, "the heap usage grows by the allocation, under a nonzero budget");
            else
                check(used.usage_bytes == 0 && used.budget_bytes == 0, "an absent extension reports zero usage and budget");
            gpu::destroy_gpu_heap(heap);
        }
        gpu::destroy_device(init.device);
    }
    hide_memory_budget = false;
    unchanged(before);
}

void heap_failures(gpu::Device* device) noexcept
{
    const char* operations[]{"vkCreateBuffer", "vkAllocateMemory", "vkBindBufferMemory", "vkMapMemory"};
    for (const char* operation : operations)
    {
        const NativeResources before = live;
        arm(operation, strcmp(operation, "vkMapMemory") == 0 ? VK_ERROR_MEMORY_MAP_FAILED : VK_ERROR_OUT_OF_DEVICE_MEMORY);
        const gpu::GpuHeap failed = gpu::create_gpu_heap(device, 1024 * 1024, gpu::MemoryType::cpu_visible);
        check(!failed.owner && !failed.range.cpu && !failed.range.gpu && !failed.range.size, "failed mapped heap returns an empty result");
        reported(operation, before, true);
        const gpu::GpuHeap retry = gpu::create_gpu_heap(device, 1024 * 1024, gpu::MemoryType::cpu_visible);
        check(retry.owner && retry.range.cpu && retry.range.gpu && retry.range.size == 1024 * 1024, "mapped heap creation succeeds after failure");
        gpu::destroy_gpu_heap(retry);
        unchanged(before);
    }
    const NativeResources before = live;
    arm("vkAllocateMemory");
    check(!gpu::create_texture_descriptor_heap(device, 4), "descriptor heap propagates backing allocation failure");
    reported("vkAllocateMemory", before, true);
    gpu::TextureDescriptorHeap* textures = gpu::create_texture_descriptor_heap(device, 4);
    check(textures != nullptr, "texture descriptor heap creation recovers");
    gpu::destroy_texture_descriptor_heap(textures);
    arm("vkMapMemory", VK_ERROR_MEMORY_MAP_FAILED);
    check(!gpu::create_sampler_descriptor_heap(device, 4), "sampler heap propagates backing map failure");
    reported("vkMapMemory", before, true);
    gpu::SamplerDescriptorHeap* samplers = gpu::create_sampler_descriptor_heap(device, 4);
    check(samplers != nullptr, "sampler descriptor heap creation recovers");
    gpu::destroy_sampler_descriptor_heap(samplers);
    unchanged(before);
}

void texture_failures(gpu::Device* device) noexcept
{
    const gpu::TextureDesc desc{.extent = {.x = 16, .y = 16, .z = 1}, .srgb_views = true,
        .usage = gpu::TextureUsage::sampled | gpu::TextureUsage::storage | gpu::TextureUsage::color_attachment};
    const gpu::SizeAlign size = gpu::get_texture_size_align(device, desc);
    check(size.size != 0, "ordinary texture requirements are available");
    if (!size.size) return;
    const NativeResources initial = live;
    arm("vkAllocateMemory");
    const gpu::TextureHeap failed = gpu::create_texture_heap(device, size.size);
    check(!failed.owner && !failed.size, "texture heap allocation failure returns an empty result");
    reported("vkAllocateMemory", initial, true);
    const gpu::TextureHeap heap = gpu::create_texture_heap(device, size.size);
    check(heap.owner != nullptr, "texture heap creation recovers");
    if (heap.owner)
    {
        const NativeResources before = live;
        const char* operations[]{"vkCreateImage", "vkBindImageMemory"};
        for (const char* operation : operations)
        {
            arm(operation);
            check(!gpu::create_texture(device, desc, heap, 0), "image creation or binding failure returns null");
            reported(operation, before);
            gpu::Texture* retry = gpu::create_texture(device, desc, heap, 0);
            check(retry != nullptr, "image creation succeeds after failure");
            gpu::destroy_texture(retry);
            unchanged(before);
        }
        gpu::Texture* texture = gpu::create_texture(device, desc, heap, 0);
        check(texture != nullptr, "render view fixture texture is available");
        if (texture)
        {
            const NativeResources before_view = live;
            arm("vkCreateImageView");
            check(!gpu::create_render_view(texture), "render view creation failure returns null");
            reported("vkCreateImageView", before_view);
            gpu::RenderView* view = gpu::create_render_view(texture);
            check(view != nullptr, "render view creation succeeds after failure");
            check(last_view_usage == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "render views omit the parent texture's sampled/storage usages");
            gpu::destroy_render_view(view);
            view = gpu::create_render_view(texture, {.format = gpu::Format::rgba8_srgb});
            check(view != nullptr, "sRGB attachment view does not require sRGB storage-image support");
            check(last_view_usage == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "sRGB render views restrict usage to color attachments");
            gpu::destroy_render_view(view);
            gpu::destroy_texture(texture);
        }
    }
    gpu::destroy_texture_heap(heap);
    unchanged(initial);
}

void utility_failures(gpu::Device* device) noexcept
{
    const NativeResources initial = live;
    const char* upload_operations[]{"vkCreateBuffer", "vkAllocateMemory", "vkMapMemory", "vkCreateSemaphore", "vkCreateCommandPool",
        "vkAllocateCommandBuffers", "vkCreateQueryPool"};
    for (uint32 index = 0; index < sizeof(upload_operations) / sizeof(upload_operations[0]); ++index)
    {
        arm(upload_operations[index], index == 2 ? VK_ERROR_MEMORY_MAP_FAILED : VK_ERROR_OUT_OF_DEVICE_MEMORY, index >= 4 ? 1 : 0);
        gpu::UploadQueue failed(device, 65536);
        check(!failed.valid() && !failed.stats().capacity && !failed.stats().pending_batches, "failed uploader constructor leaves an empty invalid queue");
        reported(upload_operations[index], initial, index <= 2);
        failed.destroy();
        unchanged(initial);
        gpu::UploadQueue retry(device, 65536);
        check(retry.valid() && retry.stats().capacity == 65536, "uploader construction succeeds after native failure");
        gpu::UploadQueue moved(static_cast<gpu::UploadQueue&&>(retry));
        check(moved.valid() && !retry.valid(), "uploader validity follows ownership after a move");
        moved.destroy();
        check(!moved.valid(), "destroying the uploader clears validity");
        unchanged(initial);
    }

    const gpu::TextureDesc desc{.extent = {.x = 16, .y = 16, .z = 1}};
    const gpu::SizeAlign size = gpu::get_texture_size_align(device, desc);
    const uint64 alignment = gpu::get_device_caps(device).texture_heap_alignment;
    const gpu::TextureHeap heap = gpu::create_texture_heap(device, (size.size + alignment - 1) & ~(alignment - 1));
    check(heap.owner != nullptr, "texture allocator failure fixture is available");
    if (heap.owner)
    {
        gpu::TextureAllocator allocator(device, heap, 1);
        const char* operations[]{"vkCreateImage", "vkBindImageMemory"};
        for (const char* operation : operations)
        {
            const NativeResources before = live;
            arm(operation);
            gpu::PlacedTexture failed = allocator.allocate(desc);
            check(!failed.texture && !failed.token, "failed texture creation returns an empty allocator result");
            reported(operation, before);
            gpu::PlacedTexture retry = allocator.allocate(desc);
            check(retry.texture != nullptr, "failed texture reservation is reusable in a one-slot heap");
            check(!allocator.allocate(desc).texture, "successful retry consumes the only texture reservation");
            allocator.free(retry);
            check(!retry.texture && !retry.token, "freeing the successful retry restores an empty allocation");
            unchanged(before);
        }
    }
    gpu::destroy_texture_heap(heap);
    unchanged(initial);
}

void command_failures(gpu::Device* device) noexcept
{
    const NativeResources before = live;
    arm("vkCreateSemaphore");
    check(!gpu::create_timeline_semaphore(device), "timeline creation failure returns null");
    reported("vkCreateSemaphore", before);
    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    check(timeline != nullptr, "timeline creation succeeds after failure");
    gpu::destroy_timeline_semaphore(timeline);
    arm("vkCreateCommandPool");
    check(!gpu::create_command_pool(device), "command pool creation failure returns null");
    reported("vkCreateCommandPool", before);
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    check(pool != nullptr, "command pool creation succeeds after failure");
    gpu::destroy_command_pool(pool);
    const char* operations[]{"vkAllocateCommandBuffers", "vkCreateQueryPool"};
    for (const char* operation : operations)
    {
        pool = gpu::create_command_pool(device);
        check(pool != nullptr, "command failure fixture pool is available");
        if (!pool) continue;
        const NativeResources before_commands = live;
        const uint32 allocations = command_allocations, frees = command_frees;
        arm(operation);
        check(!gpu::begin_commands(pool), "first command recording failure returns null");
        reported(operation, before_commands);
        check(command_allocations - allocations == command_frees - frees, "failed first command context frees its native command buffer");
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        check(commands != nullptr, "first command recording succeeds after failure");
        if (commands) gpu::end_commands(commands);
        gpu::destroy_command_pool(pool);
        unchanged(before);
    }
}

void surface_format_failures(gpu::Device* device) noexcept
{
    struct Case
    {
        uint32 counts[2];
        gpu::Format format = gpu::Format::bgra8_srgb;
        VkColorSpaceKHR color_space = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        uint32 queries = 1;
        gpu::Error error;
        const char* message;
    };
    const Case cases[]{
        {.counts = {14, 28}, .error = gpu::Error::none, .message = "a format list that grows after the first query keeps the swapchain setup"},
        {.counts = {28, 14}, .error = gpu::Error::none, .message = "a format list that shrinks after the first query keeps the swapchain setup"},
        {.counts = {gpu::max_surface_formats + 1, gpu::max_surface_formats + 1}, .error = gpu::Error::unsupported,
            .message = "more formats than the wrapper holds reject the surface"},
        {.counts = {14, 28}, .format = gpu::Format::rgba16_float, .color_space = VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT, .queries = 2,
            .error = gpu::Error::none, .message = "a color space missing from a short first list is found by a second query"},
        {.counts = {14, 14}, .format = gpu::Format::rgba16_float, .color_space = VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT, .queries = 3,
            .error = gpu::Error::unsupported, .message = "a color space the surface never lists is unsupported after bounded queries"},
    };
    for (const Case& test : cases)
    {
        gpu::Swapchain swapchain;
        swapchain.state = device;
        swapchain.format = test.format;
        swapchain.color_space = test.color_space;
        surface_format_counts = test.counts;
        surface_format_queries = 0;
        arm(nullptr);
        const gpu::Error error = gpu::recreate_swapchain(swapchain);
        check(error == test.error && reports == 0, test.message);
        check(surface_format_queries == test.queries, "the surface format query count matches the case");
        check(error != gpu::Error::none || swapchain.recreate_required, "a zero surface extent defers the swapchain");
        surface_format_counts = {};
    }
}

gpu::ByteSpan read_shader(const char* path) noexcept
{
    FILE* file = fopen(path, "rb");
    check(file != nullptr, "compiled pipeline fixture is available");
    if (!file) return {};
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    rewind(file);
    byte* data = static_cast<byte*>(malloc(size_t(size)));
    const bool valid = size > 0 && fread(data, 1, size_t(size), file) == size_t(size);
    fclose(file);
    check(valid, "compiled pipeline fixture loads completely");
    if (!valid) { free(data); return {}; }
    return {data, uint64(size)};
}

void pipeline_failures(gpu::Device* device) noexcept
{
    const gpu::ByteSpan compute = read_shader(NOGRAPHICSAPI_FAILURE_COMPUTE);
    const gpu::ByteSpan vertex = read_shader(NOGRAPHICSAPI_FAILURE_VERTEX);
    const gpu::ByteSpan fragment = read_shader(NOGRAPHICSAPI_FAILURE_FRAGMENT);
    const NativeResources before = live;
    if (compute.data)
    {
        const gpu::ShaderStage stage{.code = compute, .entry_point = "computeMain"};
        arm("vkCreateComputePipelines");
        check(!gpu::create_compute_pso(device, stage), "compute pipeline failure returns null");
        reported("vkCreateComputePipelines", before);
        gpu::PSO* pso = gpu::create_compute_pso(device, stage);
        check(pso != nullptr, "compute pipeline creation succeeds after failure");
        gpu::destroy_pso(pso);
    }
    if (vertex.data && fragment.data)
    {
        const gpu::ColorTargetDesc target{.format = gpu::Format::rgba8_unorm};
        const gpu::GraphicsPSODesc desc{.vertex = {.code = vertex, .entry_point = "vertexMain"},
            .fragment = {.code = fragment, .entry_point = "fragmentMain"}, .color_targets = {&target, 1}};
        arm("vkCreateGraphicsPipelines");
        check(!gpu::create_graphics_pso(device, desc), "graphics pipeline failure returns null");
        reported("vkCreateGraphicsPipelines", before);
        gpu::PSO* pso = gpu::create_graphics_pso(device, desc);
        check(pso != nullptr, "graphics pipeline creation succeeds after failure");
        gpu::destroy_pso(pso);
    }
    free(const_cast<byte*>(compute.data));
    free(const_cast<byte*>(vertex.data));
    free(const_cast<byte*>(fragment.data));
    unchanged(before);
}

struct CapturedReport
{
    uint32 count = 0;
    gpu::Error error = gpu::Error::none;
    gpu::ErrorCategory category = gpu::ErrorCategory::api;
    bool fatal = false;
    char message[2048]{};

    void reset() noexcept
    {
        count = 0;
        error = gpu::Error::none;
        category = gpu::ErrorCategory::api;
        fatal = false;
        message[0] = '\0';
    }

    void record(const gpu::ErrorReport& report) noexcept
    {
        ++count;
        error = report.error;
        category = report.category;
        fatal = report.fatal;
        snprintf(message, sizeof(message), "%s", report.message ? report.message : "");
    }
};

CapturedReport structured_report{};
CapturedReport default_report{};
CapturedReport worker_report{};

void receive_structured_report(const gpu::ErrorReport& report) noexcept { structured_report.record(report); }
void receive_default_report(const gpu::ErrorReport& report) noexcept { default_report.record(report); }
void receive_worker_report(const gpu::ErrorReport& report) noexcept { worker_report.record(report); }

struct StructuredWorkerArgs
{
    bool override_callback = false;
    bool ok = false;
#if !defined(NDEBUG)
    VkInstance instance = VK_NULL_HANDLE;
    PFN_vkSubmitDebugUtilsMessageEXT submit_message = nullptr;
#endif
};

#if defined(_WIN32)
DWORD WINAPI structured_error_worker(void* argument) noexcept
#else
void* structured_error_worker(void* argument) noexcept
#endif
{
    StructuredWorkerArgs* args = static_cast<StructuredWorkerArgs*>(argument);
    if (args->override_callback) gpu::set_error_report_callback(receive_worker_report);
#if !defined(NDEBUG)
    if (args->submit_message && args->instance)
    {
        const VkDebugUtilsMessengerCallbackDataEXT warning{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "warning probe"};
        args->submit_message(args->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &warning);
        args->ok = true;
    }
    else
#endif
    {
        failure_operation = "vkCreateInstance";
        failure_result = VK_ERROR_OUT_OF_HOST_MEMORY;
        failure_skip = 0;
        const gpu::DeviceInit init = gpu::create_device();
        args->ok = !init.device && init.error == gpu::Error::out_of_memory && !failure_operation;
    }
    if (args->override_callback) gpu::set_error_report_callback(nullptr);
    return 0;
}

bool run_structured_worker(StructuredWorkerArgs& args) noexcept
{
#if defined(_WIN32)
    HANDLE worker = CreateThread(nullptr, 0, structured_error_worker, &args, 0, nullptr);
    if (!worker) return false;
    WaitForSingleObject(worker, INFINITE);
    CloseHandle(worker);
    return true;
#else
    pthread_t worker{};
    if (pthread_create(&worker, nullptr, structured_error_worker, &args) != 0) return false;
    pthread_join(worker, nullptr);
    return true;
#endif
}

void receive_fatal_structured_report(const gpu::ErrorReport& report) noexcept
{
    if (report.fatal && report.category == gpu::ErrorCategory::api && report.error == gpu::Error::device_lost &&
        report.message && report.message[0] != '\0')
    {
        printf("PASS: fatal device_lost delivered as structured ErrorReport\n");
        fflush(stdout);
        _Exit(0);
    }
    fprintf(stderr, "FAIL: unexpected fatal structured report (category=%u error=%u fatal=%d message=%s)\n",
        uint32(report.category), uint32(report.error), int(report.fatal), report.message ? report.message : "<null>");
    fflush(stderr);
    _Exit(1);
}

int structured_errors_fatal_case() noexcept
{
    gpu::set_error_callback(nullptr);
    gpu::set_default_error_report_callback(nullptr);
    gpu::set_error_report_callback(receive_fatal_structured_report);
    gpu::require_vk(VK_ERROR_DEVICE_LOST, "vkQueueSubmit2");
    fprintf(stderr, "FAIL: require_vk returned after VK_ERROR_DEVICE_LOST\n");
    return 1;
}

int structured_errors_case() noexcept
{
    gpu::set_error_callback(nullptr);
    gpu::set_default_error_report_callback(nullptr);
    gpu::set_error_report_callback(receive_structured_report);

    structured_report.reset();
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::out_of_memory, "structured OOM failure returns out_of_memory");
    check(structured_report.count == 1 && structured_report.category == gpu::ErrorCategory::api &&
        structured_report.error == gpu::Error::out_of_memory && !structured_report.fatal && structured_report.message[0] != '\0',
        "structured callback classifies vkCreateInstance OOM without prose parsing");

    structured_report.reset();
    arm("vkCreateDevice", VK_ERROR_DEVICE_LOST);
    init = gpu::create_device();
    if (init.error == gpu::Error::unsupported)
    {
        gpu::set_error_report_callback(nullptr);
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    check(!init.device && init.error == gpu::Error::device_lost, "structured device_lost failure returns device_lost");
    check(structured_report.count == 1 && structured_report.category == gpu::ErrorCategory::api &&
        structured_report.error == gpu::Error::device_lost && !structured_report.fatal,
        "structured callback classifies VK_ERROR_DEVICE_LOST");

    structured_report.reset();
    hide_required_features = true;
    arm(nullptr);
    init = gpu::create_device();
    hide_required_features = false;
    check(!init.device && init.error == gpu::Error::unsupported, "capability failure returns unsupported");
    check(structured_report.count == 1 && structured_report.category == gpu::ErrorCategory::api &&
        structured_report.error == gpu::Error::unsupported && !structured_report.fatal && structured_report.message[0] != '\0',
        "structured callback classifies capability failure as unsupported");

    structured_report.reset();
    arm(nullptr);
    init = gpu::create_device();
    if (init.error == gpu::Error::unsupported)
    {
        gpu::set_error_report_callback(nullptr);
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    if (!init.device)
    {
        gpu::set_error_report_callback(nullptr);
        return 1;
    }
    gpu::Device* device = init.device;

    const uint32 invalid_shader[4]{0x12345678u, 0, 0, 0};
    structured_report.reset();
    check(!gpu::create_compute_pso(device, {.code = {invalid_shader, sizeof(invalid_shader)}, .entry_point = "main"}),
        "invalid shader package returns null PSO");
    check(structured_report.count == 1 && structured_report.category == gpu::ErrorCategory::api &&
        structured_report.error == gpu::Error::driver_error && !structured_report.fatal,
        "invalid shader package reports driver_error");

#if !defined(NDEBUG)
    PFN_vkSubmitDebugUtilsMessageEXT submit_message = nullptr;
    if (device->debug_messenger)
    {
        submit_message = gpu::load_instance_proc<PFN_vkSubmitDebugUtilsMessageEXT>(device->instance, "vkSubmitDebugUtilsMessageEXT");
        check(submit_message != nullptr, "vkSubmitDebugUtilsMessageEXT is available for structured validation");
        if (submit_message)
        {
            const VkDebugUtilsMessengerCallbackDataEXT info{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "info probe"};
            const VkDebugUtilsMessengerCallbackDataEXT warning{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "warning probe"};
            structured_report.reset();
            submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &info);
            check(structured_report.count == 0, "info validation messages are not forwarded to structured callback");
            submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &warning);
            check(structured_report.count == 1 && structured_report.category == gpu::ErrorCategory::validation &&
                structured_report.error == gpu::Error::none && !structured_report.fatal && !strcmp(structured_report.message, "warning probe"),
                "structured validation callback receives raw message with ErrorCategory::validation");
        }
    }
#endif

    // Process-wide default fallback and cross-thread delivery.
    gpu::set_error_report_callback(nullptr);
    gpu::set_error_callback(nullptr);
    gpu::set_default_error_report_callback(receive_default_report);

    default_report.reset();
    StructuredWorkerArgs fallback_api_worker{};
    check(run_structured_worker(fallback_api_worker) && fallback_api_worker.ok, "worker API failure completes cleanly");
    check(default_report.count == 1 && default_report.category == gpu::ErrorCategory::api &&
        default_report.error == gpu::Error::out_of_memory && !default_report.fatal,
        "worker without thread-local callback delivers API failure through default fallback");

#if !defined(NDEBUG)
    if (submit_message)
    {
        default_report.reset();
        StructuredWorkerArgs fallback_validation_worker{.instance = device->instance, .submit_message = submit_message};
        check(run_structured_worker(fallback_validation_worker) && fallback_validation_worker.ok, "worker validation probe completes cleanly");
        check(default_report.count == 1 && default_report.category == gpu::ErrorCategory::validation &&
            default_report.error == gpu::Error::none && !default_report.fatal && !strcmp(default_report.message, "warning probe"),
            "worker without thread-local callback delivers validation message through default fallback");
    }
#endif

    default_report.reset();
    worker_report.reset();
    StructuredWorkerArgs override_worker{.override_callback = true};
    check(run_structured_worker(override_worker) && override_worker.ok, "worker override API failure completes cleanly");
    check(worker_report.count == 1 && worker_report.category == gpu::ErrorCategory::api &&
        worker_report.error == gpu::Error::out_of_memory && default_report.count == 0,
        "worker thread-local structured callback overrides default fallback on that thread only");

    default_report.reset();
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::out_of_memory && default_report.count == 1 &&
        default_report.category == gpu::ErrorCategory::api && default_report.error == gpu::Error::out_of_memory,
        "main thread still uses default fallback after worker override");

    // Thread-local legacy callback overrides default fallback and preserves the validation prefix.
    gpu::set_error_callback(receive_error);
    default_report.reset();
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    init = gpu::create_device();
    check(!init.device && reports == 1 && default_report.count == 0,
        "thread-local legacy callback overrides default fallback for API errors");
#if !defined(NDEBUG)
    if (submit_message)
    {
        const VkDebugUtilsMessengerCallbackDataEXT warning{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "warning probe"};
        default_report.reset();
        arm(nullptr);
        submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &warning);
        check(reports == 1 && !reported_fatal && !strcmp(diagnostic, "NoGraphicsAPI validation: warning probe") && default_report.count == 0,
            "thread-local legacy callback overrides default fallback and keeps validation prefix");
    }
#endif

    // Thread-local structured callback takes precedence over both legacy and default fallback.
    gpu::set_error_report_callback(receive_structured_report);
    structured_report.reset();
    default_report.reset();
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    init = gpu::create_device();
    check(!init.device && structured_report.count == 1 && structured_report.error == gpu::Error::out_of_memory &&
        reports == 0 && default_report.count == 0,
        "thread-local structured callback takes precedence over legacy and default callbacks");

    // Clearing all callbacks silences diagnostics.
    gpu::set_error_report_callback(nullptr);
    gpu::set_error_callback(nullptr);
    gpu::set_default_error_report_callback(nullptr);
    structured_report.reset();
    default_report.reset();
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    init = gpu::create_device();
    check(!init.device && !failure_operation && structured_report.count == 0 && reports == 0 && default_report.count == 0,
        "clearing all error callbacks silences diagnostics");

    gpu::wait_idle(device);
    gpu::destroy_device(device);
    printf("Structured errors: %u failures\n", failures);
    return failures ? 1 : 0;
}

void validation_disabled() noexcept
{
    const NativeResources before = live;
    arm(nullptr);
    const gpu::DeviceInit init = gpu::create_device({.validation = false});
    check(init.device != nullptr, "device creation without validation succeeds");
    if (!init.device) return;
    check(!instance_layers && !init.device->debug_messenger, "validation = false enables no layer and no messenger");
    gpu::destroy_device(init.device);
    unchanged(before);
}

int validation_forwarding_case() noexcept
{
#if defined(NDEBUG)
    printf("SKIP: builds with NDEBUG have no validation.\n");
    return 77;
#else
    gpu::set_error_callback(receive_error);
    const gpu::DeviceInit init = gpu::create_device();
    if (init.error == gpu::Error::unsupported)
    {
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    if (!init.device) return 1;
    gpu::Device* device = init.device;
    if (!device->debug_messenger)
    {
        printf("SKIP: VK_EXT_debug_utils is unavailable.\n");
        gpu::destroy_device(device);
        return 77;
    }
    const PFN_vkSubmitDebugUtilsMessageEXT submit_message =
        gpu::load_instance_proc<PFN_vkSubmitDebugUtilsMessageEXT>(device->instance, "vkSubmitDebugUtilsMessageEXT");
    check(submit_message != nullptr, "vkSubmitDebugUtilsMessageEXT is available with VK_EXT_debug_utils");
    if (submit_message)
    {
        const VkDebugUtilsMessengerCallbackDataEXT info{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "info probe"};
        const VkDebugUtilsMessengerCallbackDataEXT warning{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "warning probe"};
        arm(nullptr);
        submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &info);
        check(reports == 0, "messages below warning severity are not forwarded");
        submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &warning);
        check(reports == 1 && !reported_fatal && !strcmp(diagnostic, "NoGraphicsAPI validation: warning probe"),
            "a validation warning reaches the error callback as nonfatal");
    }
    gpu::destroy_device(device);
    gpu::set_error_callback(nullptr);
    printf("Validation forwarding: %u failures\n", failures);
    return failures ? 1 : 0;
#endif
}

void optional_capabilities(gpu::Device* device) noexcept
{
    VkExtensionProperties extensions[gpu::max_device_extensions]{};
    uint32 count = 0;
    const bool buffer_available =
        gpu::enumerate_device_extensions(device->physical_device, {extensions, gpu::max_device_extensions}, count) == gpu::Error::none &&
        gpu::has_name({extensions, count}, VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME);
    const NativeResources before = live;
    for (uint32 mode = 0; mode < (buffer_available ? 4u : 2u); ++mode)
    {
        force_descriptor_buffer = mode >= 2;
        hide_optional_features = (mode & 1u) != 0;
        arm(nullptr);
        const gpu::DeviceInit init = gpu::create_device({.allow_descriptor_buffer_fallback = force_descriptor_buffer});
        check(init.device && init.error == gpu::Error::none && reports == 0,
            "devices initialize with optional 16-bit, compression and legacy formatless features present or hidden");
        if (init.device)
        {
            check(!force_descriptor_buffer || !init.device->descriptor_heap, "the compatibility regression exercises descriptor buffers");
            const gpu::DeviceCaps& caps = gpu::get_device_caps(init.device);
            check(caps.descriptor_buffer_fallback == !init.device->descriptor_heap, "capabilities identify the active descriptor backend");
            VkPhysicalDeviceVulkan11Features reported{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
            VkPhysicalDeviceFeatures2 features{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &reported};
            vkGetPhysicalDeviceFeatures2(init.device->physical_device, &features);
            const bool uniform_buffer16 = !hide_optional_features && reported.uniformAndStorageBuffer16BitAccess == VK_TRUE;
            check(caps.storage_root16 == (!init.device->descriptor_heap || uniform_buffer16),
                "16-bit root storage matches the selected binding and advertised uniform-buffer support");
            check((enabled_uniform_buffer16 == VK_TRUE) == (init.device->descriptor_heap && uniform_buffer16),
                "native heaps enable 16-bit uniform storage when supported");
            check(caps.storage_input_output16 == (!hide_optional_features && reported.storageInputOutput16 == VK_TRUE),
                "the stage interface capability matches the driver's advertised support");
            check(caps.storage_push_constant16 == (!hide_optional_features && reported.storagePushConstant16 == VK_TRUE),
                "the push constant capability matches the driver's advertised support");
            check(caps.storage_input_output16 == (enabled_input_output16 == VK_TRUE) &&
                caps.storage_push_constant16 == (enabled_push_constant16 == VK_TRUE), "advertised 16-bit capabilities are actually enabled");
            if (hide_optional_features)
            {
                check(!caps.texture_compression_bc && !caps.texture_compression_astc, "unavailable compression is reported through capabilities");
                check(!gpu::supports_texture_format(init.device, gpu::Format::bc7_unorm, gpu::TextureUsage::sampled) &&
                    !gpu::supports_texture_format(init.device, gpu::Format::astc_4x4_unorm, gpu::TextureUsage::sampled),
                    "formats remain unavailable when their compression features are disabled");
            }
            check(gpu::supports_texture_format(init.device, gpu::Format::rgba8_unorm, gpu::TextureUsage::sampled),
                "uncompressed sampled textures remain available");
            VkFormatFeatureFlags2& format_features = init.device->format_features[static_cast<uint32>(gpu::Format::rgba8_unorm)];
            const VkFormatFeatureFlags2 original = format_features;
            constexpr VkFormatFeatureFlags2 required[]{VK_FORMAT_FEATURE_2_STORAGE_READ_WITHOUT_FORMAT_BIT,
                                                      VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT};
            for (VkFormatFeatureFlags2 bit : required)
            {
                format_features = original & ~bit;
                check(!gpu::supports_texture_format(init.device, gpu::Format::rgba8_unorm, gpu::TextureUsage::storage),
                    "storage usage still requires both per-format read/write-without-format bits");
            }
            format_features = original;
            pipeline_failures(init.device);
            gpu::wait_idle(init.device);
            gpu::destroy_device(init.device);
        }
        unchanged(before);
    }
    force_descriptor_buffer = false;
    hide_optional_features = false;
}

const char* lost_operation = nullptr;

void receive_device_lost(const char* message, bool fatal) noexcept
{
    if (!fatal) return;
    if (strstr(message, lost_operation) && strstr(message, "VK_ERROR_DEVICE_LOST"))
    {
        printf("PASS: %s reports a lost device as fatal\n", lost_operation);
        fflush(stdout);
        _Exit(0);
    }
    fprintf(stderr, "FAIL: unexpected fatal report: %s\n", message);
    fflush(stderr);
    _Exit(1);
}

void arm_lost(const char* operation, const char* site) noexcept
{
    if (!strcmp(operation, site)) arm(site, VK_ERROR_DEVICE_LOST);
}

bool lost_without_stop(const char* operation, const char* site) noexcept
{
    if (strcmp(operation, site)) return false;
    if (failure_operation)
        fprintf(stderr, "FAIL: %s was never called\n", site);
    else
        fprintf(stderr, "FAIL: %s returned after a lost device without a fatal report\n", site);
    return true;
}

int device_lost_case(const char* operation) noexcept
{
    const gpu::DeviceInit init = gpu::create_device({.timestamp_query_count = 8});
    if (init.error == gpu::Error::unsupported)
    {
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    if (!init.device)
    {
        fprintf(stderr, "FAIL: device creation failed\n");
        return 1;
    }
    gpu::Device* device = init.device;
    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    gpu::CommandBuffer* commands = timeline && pool ? gpu::begin_commands(pool) : nullptr;
    if (!commands)
    {
        fprintf(stderr, "FAIL: device-lost fixture is unavailable\n");
        return 1;
    }
    uint64 timestamp = 0;
    gpu::write_timestamp(commands, &timestamp);
    if (commands->timestamp_count == 0 && !strcmp(operation, "vkGetQueryPoolResults"))
    {
        printf("SKIP: the queue has no 64-bit timestamps.\n");
        return 77;
    }
    gpu::end_commands(commands);
    lost_operation = operation;
    gpu::set_error_callback(receive_device_lost);
    arm_lost(operation, "vkQueueSubmit2");
    gpu::submit(device, {.commands = {&commands, 1}, .completion = {.semaphore = timeline, .value = 1}});
    if (lost_without_stop(operation, "vkQueueSubmit2")) return 1;
    arm_lost(operation, "vkWaitSemaphores");
    gpu::wait_timeline({.semaphore = timeline, .value = 1});
    if (lost_without_stop(operation, "vkWaitSemaphores")) return 1;
    arm_lost(operation, "vkGetQueryPoolResults");
    gpu::read_timestamps(pool);
    if (lost_without_stop(operation, "vkGetQueryPoolResults")) return 1;
    arm_lost(operation, "vkDeviceWaitIdle");
    gpu::wait_idle(device);
    if (lost_without_stop(operation, "vkDeviceWaitIdle")) return 1;
    fprintf(stderr, "FAIL: unknown device-lost operation %s\n", operation);
    return 1;
}

#if defined(_WIN32)
DWORD WINAPI callback_thread(void*) noexcept
{
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    const gpu::DeviceInit init = gpu::create_device();
    return !init.device && init.error == gpu::Error::out_of_memory && !failure_operation ? 0 : 1;
}
#endif
}

int main(int argc, char** argv)
{
    if (argc == 3 && !strcmp(argv[1], "--device-lost")) return device_lost_case(argv[2]);
    gpu::set_error_callback(receive_error);
    if (argc == 2 && !strcmp(argv[1], "--validation-forwarding")) return validation_forwarding_case();
    if (argc == 2 && !strcmp(argv[1], "--structured-errors")) return structured_errors_case();
    if (argc == 2 && !strcmp(argv[1], "--structured-errors-fatal")) return structured_errors_fatal_case();
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::out_of_memory, "instance allocation failure returns an error instead of terminating");
    reported("vkCreateInstance", {});
    validation_disabled();
    arm(nullptr);
    init = gpu::create_device({.timestamp_query_count = 8});
    if (init.error == gpu::Error::unsupported)
    {
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    check(init.device && init.error == gpu::Error::none, "device creation succeeds after instance failure");
    if (!init.device) return 1;
    gpu::Device* device = init.device;
    check(enabled_barycentric == VK_TRUE && enabled_geometry_shader == VK_TRUE && enabled_barycentric_extension,
        "the device enables fragmentShaderBarycentric, its extension, and geometryShader");
    extension_failures(device);
    descriptor_fallback_policy(device);
    capability_failures();
    optional_capabilities(device);
    memory_budgets(device);
    descriptor_layout_limits(device);
    const NativeResources before_device = live;
    arm("vkCreateDevice");
    init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::out_of_memory, "logical device allocation failure returns an error");
    reported("vkCreateDevice", before_device);
    heap_failures(device);
    texture_failures(device);
    command_failures(device);
    utility_failures(device);
    pipeline_failures(device);
    surface_format_failures(device);
    arm("vkCreateBuffer");
    gpu::set_error_callback(nullptr);
    const gpu::GpuHeap silent = gpu::create_gpu_heap(device, 1024);
    check(!silent.owner && !failure_operation && reports == 0, "clearing the callback suppresses diagnostics without changing failure returns");
    gpu::set_error_callback(receive_error);
#if defined(_WIN32)
    arm(nullptr);
    HANDLE worker = CreateThread(nullptr, 0, callback_thread, nullptr, 0, nullptr);
    check(worker != nullptr, "callback isolation worker starts");
    if (worker)
    {
        WaitForSingleObject(worker, INFINITE);
        DWORD result = 1;
        GetExitCodeThread(worker, &result);
        CloseHandle(worker);
        check(result == 0 && reports == 0, "startup callback is not inherited by another thread");
    }
    arm("vkCreateBuffer");
    check(!gpu::create_gpu_heap(device, 1024).owner, "main thread callback remains installed after the worker finishes");
    reported("vkCreateBuffer", before_device, true);
#endif
    gpu::wait_idle(device);
    gpu::destroy_device(device);
    gpu::set_error_callback(nullptr);
    unchanged({});
    printf("Startup failure returns and cleanup: %u failures\n", failures);
    return failures ? 1 : 0;
}
