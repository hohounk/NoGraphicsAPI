#include "example_support.hpp"
#include <stdio.h>

namespace
{
uint32 failures = 0;

void check(bool condition, const char* message) noexcept
{
    if (condition) return;
    fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
}
}

int main()
{
    void* window = open_example_window(nullptr, 256, 192);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    if (!native.wayland_surface)
    {
        printf("SKIP: an X11 window has a fixed extent, so the zero extent runs on Wayland only.\n");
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
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    // Restore the first size after the zero extent, so that only the zero extent can make acquire rebuild the swapchain.
    const gpu::uint32x2 extents[]{{.x = 256, .y = 192}, {}, {}, {.x = 256, .y = 192}};
    for (uint32 i = 0; i < 4; ++i)
    {
        native.extent = extents[i];
        if (i) gpu::wait_timeline(done);
        gpu::reset_command_pool(pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        const gpu::SwapchainFrame frame = gpu::acquire(commands);
        if (!native.extent.x)
            check(!frame.render_view && !frame.extent.x && !frame.extent.y, "acquire returns an empty frame at a zero extent");
        else if (i)
            check(frame.render_view && frame.extent.x == native.extent.x && frame.extent.y == native.extent.y,
                "acquire after a zero extent returns a frame of the restored extent");
        gpu::end_commands(commands);
        ++done.value;
        if (frame.render_view)
            gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
        else
            gpu::submit(init.device, {.commands = {commands}, .completion = done});
    }
    gpu::wait_idle(init.device);
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(done.semaphore);
    gpu::destroy_device(init.device);
    close_example_window(window);
    printf("Zero extent on Wayland: %u failures\n", failures);
    return failures ? 1 : 0;
}
