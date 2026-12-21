#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
struct NativeResources
{
    int32 instances, devices, buffers, memory, semaphores, images, views, pools, queries, pipelines;
};
NativeResources live{};
bool hide_khr_swapchain_maintenance1 = false;
bool offered_khr_swapchain_maintenance1 = false;
uint32 hidden_extensions = 0;

// With hide_khr_swapchain_maintenance1, simulates a driver that exposes only VK_EXT_swapchain_maintenance_1.
VkResult VKAPI_CALL test_vkEnumerateDeviceExtensionProperties(VkPhysicalDevice physical, const char* layer, uint32* count, VkExtensionProperties* values)
{
    const VkResult result = vkEnumerateDeviceExtensionProperties(physical, layer, count, values);
    if (!values || result != VK_SUCCESS) return result;
    uint32 written = 0;
    for (uint32 index = 0; index < *count; ++index)
    {
        if (!strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))
        {
            offered_khr_swapchain_maintenance1 = true;
            if (hide_khr_swapchain_maintenance1)
            {
                ++hidden_extensions;
                continue;
            }
        }
        values[written++] = values[index];
    }
    *count = written;
    return result;
}

// Counts the native objects of the device, as test_startup_failures does, so that each case can check that it releases them.
#define TEST_CREATE(name, parameters, arguments, counter) \
    VkResult VKAPI_CALL test_##name parameters \
    { \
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

TEST_CREATE(vkCreateInstance, (const VkInstanceCreateInfo* info, const VkAllocationCallbacks* allocator, VkInstance* instance),
    (info, allocator, instance), instances)
TEST_CREATE(vkCreateDevice, (VkPhysicalDevice physical, const VkDeviceCreateInfo* info, const VkAllocationCallbacks* allocator, VkDevice* device),
    (physical, info, allocator, device), devices)
TEST_CREATE(vkCreateBuffer, (VkDevice device, const VkBufferCreateInfo* info, const VkAllocationCallbacks* allocator, VkBuffer* buffer),
    (device, info, allocator, buffer), buffers)
TEST_CREATE(vkAllocateMemory, (VkDevice device, const VkMemoryAllocateInfo* info, const VkAllocationCallbacks* allocator, VkDeviceMemory* memory),
    (device, info, allocator, memory), memory)
TEST_CREATE(vkCreateSemaphore, (VkDevice device, const VkSemaphoreCreateInfo* info, const VkAllocationCallbacks* allocator, VkSemaphore* semaphore),
    (device, info, allocator, semaphore), semaphores)
TEST_CREATE(vkCreateImage, (VkDevice device, const VkImageCreateInfo* info, const VkAllocationCallbacks* allocator, VkImage* image),
    (device, info, allocator, image), images)
TEST_CREATE(vkCreateImageView, (VkDevice device, const VkImageViewCreateInfo* info, const VkAllocationCallbacks* allocator, VkImageView* view),
    (device, info, allocator, view), views)
TEST_CREATE(vkCreateCommandPool, (VkDevice device, const VkCommandPoolCreateInfo* info, const VkAllocationCallbacks* allocator, VkCommandPool* pool),
    (device, info, allocator, pool), pools)
TEST_CREATE(vkCreateQueryPool, (VkDevice device, const VkQueryPoolCreateInfo* info, const VkAllocationCallbacks* allocator, VkQueryPool* pool),
    (device, info, allocator, pool), queries)
TEST_CREATE(vkCreateComputePipelines, (VkDevice device, VkPipelineCache cache, uint32 count, const VkComputePipelineCreateInfo* info,
    const VkAllocationCallbacks* allocator, VkPipeline* pipelines), (device, cache, count, info, allocator, pipelines), pipelines)
TEST_CREATE(vkCreateGraphicsPipelines, (VkDevice device, VkPipelineCache cache, uint32 count, const VkGraphicsPipelineCreateInfo* info,
    const VkAllocationCallbacks* allocator, VkPipeline* pipelines), (device, cache, count, info, allocator, pipelines), pipelines)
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

#undef TEST_CREATE
#undef TEST_DESTROY
}

#define vkEnumerateDeviceExtensionProperties test_vkEnumerateDeviceExtensionProperties
#define vkCreateInstance test_vkCreateInstance
#define vkCreateDevice test_vkCreateDevice
#define vkCreateBuffer test_vkCreateBuffer
#define vkAllocateMemory test_vkAllocateMemory
#define vkCreateSemaphore test_vkCreateSemaphore
#define vkCreateImage test_vkCreateImage
#define vkCreateImageView test_vkCreateImageView
#define vkCreateCommandPool test_vkCreateCommandPool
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
#define vkDestroyQueryPool test_vkDestroyQueryPool
#define vkDestroyPipeline test_vkDestroyPipeline
#include "../src/NoGraphicsAPI.cpp"

#include "example_support.hpp"
#ifdef NOGRAPHICSAPI_X11
#include <X11/Xlib.h>
#endif

namespace
{
uint32 failures = 0;
uint32 reports = 0;

void check(bool condition, const char* message) noexcept
{
    if (condition) return;
    fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
}

void receive_report(const char* message, bool) noexcept
{
    fprintf(stderr, "Report: %s\n", message);
    ++reports;
}

void unchanged(const NativeResources& before) noexcept
{
    check(live.instances == before.instances && live.devices == before.devices && live.buffers == before.buffers && live.memory == before.memory
        && live.semaphores == before.semaphores && live.images == before.images && live.views == before.views && live.pools == before.pools
        && live.queries == before.queries && live.pipelines == before.pipelines, "partial native resources are released");
}

// A Wayland surface has no fixed extent, so acquire alone must follow the window extent, also to and from 0x0. An X11 window takes the new size
// from the server and cannot be 0x0, so it returns to its first size instead.
void resize(gpu::Device* device, gpu::LinuxWindow& native, gpu::uint32x2 extent) noexcept
{
#ifdef NOGRAPHICSAPI_X11
    if (!native.wayland_surface)
    {
        if (!extent.x) extent = {.x = 64, .y = 48};
        if (native.extent.x == extent.x && native.extent.y == extent.y) return;
        Display* display = static_cast<Display*>(native.display);
        // Bypass the window manager so XSync covers the resize of this unmapped window.
        XSetWindowAttributes attributes{.override_redirect = True};
        XChangeWindowAttributes(display, native.x11_window, CWOverrideRedirect, &attributes);
        XResizeWindow(display, native.x11_window, extent.x, extent.y);
        XSync(display, False);
        check(pump_example_window(&native) && native.extent.x == extent.x && native.extent.y == extent.y, "the X11 window takes the new extent");
        // The driver sees an X11 resize some time after the server applies it.
        for (uint32 attempt = 0; attempt < 10000; ++attempt)
        {
            const gpu::uint32x2 current = gpu::get_drawable_extent(device);
            if (current.x == extent.x && current.y == extent.y) return;
            usleep(100);
        }
        return;
    }
#endif
    native.extent = extent;
}

// Presents five frames on upstream's test window and resizes it 64x48 -> 80x56 -> 0x0 -> 80x56. With ext_only, the device sees only the EXT name.
// Returns 77 when the surface does not present, or when the driver does not offer the KHR name for the KHR case.
int present_case(const char* surface, bool ext_only) noexcept
{
    hide_khr_swapchain_maintenance1 = ext_only;
    if (!strcmp(surface, "X11"))
    {
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("WAYLAND_SOCKET");
    }
    void* window = open_example_window(nullptr, 64, 48);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    if (!strcmp(surface, "Wayland") && !native.wayland_surface)
    {
        printf("SKIP: the test window is not a Wayland surface.\n");
        close_example_window(window);
        return 77;
    }
    gpu::set_error_callback(receive_report);
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    if (!ext_only && !offered_khr_swapchain_maintenance1)
    {
        printf("SKIP: the driver does not offer %s.\n", VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME);
        gpu::destroy_device(init.device);
        close_example_window(window);
        return 77;
    }
    if (ext_only) check(hidden_extensions != 0, "the KHR swapchain_maintenance1 name is hidden from the device");
    check(gpu::get_device_caps(init.device).swapchain_maintenance1, "caps report swapchain_maintenance1 on a presentation device");
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    const gpu::uint32x2 extents[]{{.x = 64, .y = 48}, {.x = 64, .y = 48}, {.x = 80, .y = 56}, {}, {.x = 80, .y = 56}};
    for (uint32 i = 0; i < 5; ++i)
    {
        if (i) gpu::wait_timeline(done);
        resize(init.device, native, extents[i]);
        gpu::reset_command_pool(pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        const gpu::SwapchainFrame frame = gpu::acquire(commands);
        if (!native.extent.x)
            check(!frame.render_view && !frame.extent.x && !frame.extent.y, "acquire returns an empty frame at a zero extent");
        else
            check(frame.render_view && frame.extent.x == native.extent.x && frame.extent.y == native.extent.y, "acquire returns an image of the window extent");
        if (frame.render_view)
        {
            gpu::begin_render_pass(commands, {.colors = {{.render_view = frame.render_view, .load = gpu::LoadOp::clear}}});
            gpu::end_render_pass(commands);
        }
        gpu::end_commands(commands);
        ++done.value;
        if (frame.render_view)
            gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
        else
            gpu::submit(init.device, {.commands = {commands}, .completion = done});
    }
    gpu::wait_idle(init.device);
    const gpu::uint32x2 extent = gpu::get_drawable_extent(init.device);
    check(extent.x == native.extent.x && extent.y == native.extent.y, "get_drawable_extent returns the window extent");
    check(reports == 0, "presentation reports no diagnostic");
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(done.semaphore);
    gpu::destroy_device(init.device);
    close_example_window(window);
    unchanged({});
    printf("%s swapchain_maintenance1 on %s: %u failures\n", ext_only ? "EXT" : "KHR", surface, failures);
    return failures ? 1 : 0;
}
}

// Each case runs in a child process, so that the X11 cases start without the Wayland display. A case that skips does not fail the others.
int main()
{
    const char* const surfaces[]{"Wayland", "X11"};
    uint32 passed = 0;
    uint32 failed = 0;
    for (const char* surface : surfaces)
    {
        for (uint32 ext_only = 0; ext_only < 2; ++ext_only)
        {
            fflush(stdout);
            const pid_t child = fork();
            if (child == 0)
            {
                const int result = present_case(surface, ext_only);
                fflush(stdout);
                _Exit(result);
            }
            int status = 0;
            const bool exited = child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status);
            const int result = exited ? WEXITSTATUS(status) : 1;
            printf("%s, %s: %s\n", surface, ext_only ? "EXT only" : "KHR", result == 0 ? "passed" : result == 77 ? "skipped" : "FAILED");
            if (result == 0) ++passed;
            else if (result != 77) ++failed;
        }
    }
    printf("swapchain_maintenance1 cases: %u passed, %u failed\n", passed, failed);
    return failed ? 1 : passed ? 0 : 77;
}
