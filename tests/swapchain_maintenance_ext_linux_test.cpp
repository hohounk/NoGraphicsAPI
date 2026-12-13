#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
uint32 hidden_extensions = 0;

// Simulates a driver that exposes only VK_EXT_swapchain_maintenance_1.
VkResult VKAPI_CALL test_vkEnumerateDeviceExtensionProperties(VkPhysicalDevice physical, const char* layer, uint32* count, VkExtensionProperties* values)
{
    const VkResult result = vkEnumerateDeviceExtensionProperties(physical, layer, count, values);
    if (!values || result != VK_SUCCESS) return result;
    uint32 written = 0;
    for (uint32 index = 0; index < *count; ++index)
    {
        if (!strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))
        {
            ++hidden_extensions;
            continue;
        }
        values[written++] = values[index];
    }
    *count = written;
    return result;
}
}

#define vkEnumerateDeviceExtensionProperties test_vkEnumerateDeviceExtensionProperties
#include "../src/NoGraphicsAPI.cpp"

#include "example_support.hpp"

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

// Presents three frames on upstream's test window while the device sees only the EXT name. Returns 77 when the surface does not present.
int present_case(const char* surface) noexcept
{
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
    gpu::set_error_callback(receive_report);
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    check(hidden_extensions != 0, "the KHR swapchain_maintenance1 name is hidden from the device");
    check(gpu::get_device_caps(init.device).swapchain_maintenance1, "caps report swapchain_maintenance1 on a presentation device");
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    for (uint32 i = 0; i < 3; ++i)
    {
        if (i) gpu::wait_timeline(done);
        gpu::reset_command_pool(pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        const gpu::SwapchainFrame frame = gpu::acquire(commands);
        check(frame.render_view != nullptr, "acquire returns an image on a device with the EXT name only");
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
    check(reports == 0, "presentation reports no diagnostic");
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(done.semaphore);
    gpu::destroy_device(init.device);
    close_example_window(window);
    printf("EXT swapchain_maintenance1 on %s: %u failures\n", surface, failures);
    return failures ? 1 : 0;
}
}

// Each surface runs in a child process, so that the X11 case starts without the Wayland display. A case that skips does not fail the other.
int main()
{
    const char* const surfaces[]{"Wayland", "X11"};
    uint32 passed = 0;
    uint32 failed = 0;
    for (const char* surface : surfaces)
    {
        fflush(stdout);
        const pid_t child = fork();
        if (child == 0)
        {
            const int result = present_case(surface);
            fflush(stdout);
            _Exit(result);
        }
        int status = 0;
        const bool exited = child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status);
        const int result = exited ? WEXITSTATUS(status) : 1;
        printf("%s: %s\n", surface, result == 0 ? "passed" : result == 77 ? "skipped" : "FAILED");
        if (result == 0) ++passed;
        else if (result != 77) ++failed;
    }
    printf("EXT swapchain_maintenance1 cases: %u passed, %u failed\n", passed, failed);
    return failed ? 1 : passed ? 0 : 77;
}
