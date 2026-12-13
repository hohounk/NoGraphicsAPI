#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
const char* failure_operation = nullptr;

bool inject(const char* operation) noexcept
{
    if (!failure_operation || strcmp(failure_operation, operation)) return false;
    failure_operation = nullptr;
    return true;
}

VkResult VKAPI_CALL test_vkWaitForFences(VkDevice device, uint32 count, const VkFence* fences, VkBool32 wait_all, uint64 timeout)
{
    return inject("vkWaitForFences") ? VK_ERROR_DEVICE_LOST : vkWaitForFences(device, count, fences, wait_all, timeout);
}

VkResult VKAPI_CALL test_vkGetFenceStatus(VkDevice device, VkFence fence)
{
    return inject("vkGetFenceStatus") ? VK_ERROR_DEVICE_LOST : vkGetFenceStatus(device, fence);
}
}

#define vkWaitForFences test_vkWaitForFences
#define vkGetFenceStatus test_vkGetFenceStatus
#include "../src/NoGraphicsAPI.cpp"

#include "example_support.hpp"
#ifdef NOGRAPHICSAPI_X11
#include <X11/Xlib.h>
#endif

namespace
{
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
    _Exit(1);
}

void arm_lost(const char* site) noexcept
{
    if (!strcmp(lost_operation, site)) failure_operation = site;
}

bool lost_without_stop(const char* site) noexcept
{
    if (strcmp(lost_operation, site)) return false;
    if (failure_operation)
        fprintf(stderr, "FAIL: %s was never called\n", site);
    else
        fprintf(stderr, "FAIL: %s returned after a lost device without a fatal report\n", site);
    return true;
}

// get_drawable_extent marks the swapchain for recreation once it sees the new extent.
bool resize(gpu::Device* device, gpu::LinuxWindow& native, gpu::uint32x2 extent) noexcept
{
#ifdef NOGRAPHICSAPI_X11
    if (!native.wayland_surface)
    {
        Display* display = static_cast<Display*>(native.display);
        // Bypass the window manager so XSync covers the resize of this unmapped window.
        XSetWindowAttributes attributes{.override_redirect = True};
        XChangeWindowAttributes(display, native.x11_window, CWOverrideRedirect, &attributes);
        XResizeWindow(display, native.x11_window, extent.x, extent.y);
        XSync(display, False);
        // The driver sees an X11 resize some time after the server applies it.
        for (uint32 attempt = 0; attempt < 10000; ++attempt)
        {
            const gpu::uint32x2 current = gpu::get_drawable_extent(device);
            if (current.x == extent.x && current.y == extent.y) return true;
            usleep(100);
        }
        return false;
    }
#endif
    native.extent = extent;
    const gpu::uint32x2 current = gpu::get_drawable_extent(device);
    return current.x == extent.x && current.y == extent.y;
}

// A present fence stays pending until swapchain recreation polls it or wait_idle waits for it.
int lose_present_fence(const char* surface, gpu::Device* device, gpu::CommandPool* pool, gpu::LinuxWindow& native) noexcept
{
    printf("Losing the device on the %s surface.\n", surface);
    gpu::set_error_callback(receive_device_lost);
    arm_lost("vkGetFenceStatus");
    if (!strcmp(lost_operation, "vkGetFenceStatus"))
    {
        // Without swapchain maintenance, recreation waits for the queue and never polls a present fence.
        if (!device->swapchain_maintenance)
        {
            printf("SKIP: vkGetFenceStatus needs swapchain maintenance on the %s surface.\n", surface);
            return 77;
        }
        if (!resize(device, native, {.x = native.extent.x + 16, .y = native.extent.y + 16}))
        {
            fprintf(stderr, "FAIL: the drawable extent did not follow the window resize\n");
            return 1;
        }
        gpu::reset_command_pool(pool);
        (void)gpu::acquire(gpu::begin_commands(pool));
    }
    if (lost_without_stop("vkGetFenceStatus")) return 1;
    arm_lost("vkWaitForFences");
    gpu::wait_idle(device);
    if (lost_without_stop("vkWaitForFences")) return 1;
    fprintf(stderr, "FAIL: unknown present device-lost operation %s\n", lost_operation);
    return 1;
}

// Presents one frame on upstream's test window, then loses the device at the operation. Returns 77 when the surface does not present.
int present_fence_case(const char* operation, const char* surface) noexcept
{
    lost_operation = operation;
    if (!strcmp(surface, "X11"))
    {
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("WAYLAND_SOCKET");
    }
    void* window = open_example_window(nullptr, 256, 192);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    if (!strcmp(surface, "Wayland") && !native.wayland_surface)
    {
        printf("SKIP: the test window is not a Wayland surface.\n");
        close_example_window(window);
        return 77;
    }
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    const gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device), .value = 1};
    gpu::reset_command_pool(pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    const gpu::SwapchainFrame frame = gpu::acquire(commands);
    if (!frame.render_view)
    {
        fprintf(stderr, "FAIL: acquire returns no image on the %s surface\n", surface);
        return 1;
    }
    gpu::end_commands(commands);
    gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
    gpu::wait_timeline(done);
    return lose_present_fence(surface, init.device, pool, native);
}
}

// Each case loses the device, so each one runs in a child process. A case that skips does not fail the others.
int main()
{
    const char* const operations[]{"vkWaitForFences", "vkGetFenceStatus"};
    const char* const surfaces[]{"Wayland", "X11"};
    uint32 passed = 0;
    uint32 failed = 0;
    for (const char* operation : operations)
        for (const char* surface : surfaces)
        {
            fflush(stdout);
            const pid_t child = fork();
            if (child == 0)
            {
                const int result = present_fence_case(operation, surface);
                fflush(stdout);
                _Exit(result);
            }
            int status = 0;
            const bool exited = child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status);
            const int result = exited ? WEXITSTATUS(status) : 1;
            printf("%s on %s: %s\n", operation, surface, result == 0 ? "passed" : result == 77 ? "skipped" : "FAILED");
            if (result == 0) ++passed;
            else if (result != 77) ++failed;
        }
    printf("Present fence device-lost cases: %u passed, %u failed\n", passed, failed);
    return failed ? 1 : passed ? 0 : 77;
}
