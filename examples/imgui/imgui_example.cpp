#include <NoGraphicsAPIUtility/imgui_impl_nographicsapi.h>
#include <imgui_impl_sdl3.h>

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>

namespace
{

constexpr gpu::Format swapchain_format = gpu::Format::bgra8_srgb;
constexpr uint32 frames_in_flight = 2;
constexpr uint64 bump_bytes = 16ull << 20; // The vertices, indices and roots of one frame, and a new font atlas.

// A device that forwards validation messages to this callback has printed them to stderr already.
void report_error(const char* message, bool) noexcept
{
    if (strncmp(message, "NoGraphicsAPI validation:", 25) != 0) fprintf(stderr, "%s\n", message);
}

} // namespace

int main()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow("NoGraphicsAPI ImGui", 1280, 800, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if (!window)
    {
        fprintf(stderr, "SDL window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // The device keeps this pointer and reads extent at each acquire, so native outlives the device.
    const SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    gpu::LinuxWindow native{
        .display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr),
        .wayland_surface = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr),
    };
    if (!native.wayland_surface)
    {
        native = {
            .display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr),
            .x11_window = static_cast<unsigned long>(SDL_GetNumberProperty(properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0)),
        };
    }
    if (!native.display || (!native.wayland_surface && !native.x11_window))
    {
        fprintf(stderr, "The SDL video driver %s has no Wayland or X11 window\n", SDL_GetCurrentVideoDriver());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    gpu::set_error_callback(report_error);
    gpu::Device* device = gpu::create_device({
        .window = &native,
        .swapchain_format = swapchain_format,
    }).device;
    if (!device)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    printf("Using %s\n", gpu::get_device_caps(device).device_name);

    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    gpu::CommandPool* pools[frames_in_flight] = {};
    gpu::GpuHeap staging[frames_in_flight] = {};
    for (uint32 index = 0; index < frames_in_flight; ++index)
    {
        pools[index] = gpu::create_command_pool(device);
        staging[index] = gpu::create_gpu_heap(device, bump_bytes);
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui_ImplSDL3_InitForVulkan(window);
    const ImGui_ImplNoGraphicsAPI_InitInfo init_info{.device = device, .colorFormat = swapchain_format, .framesInFlight = frames_in_flight};
    const bool initialized = ImGui_ImplNoGraphicsAPI_Init(&init_info);

    // frame counts the submitted frames. Frame value v uses pools[(v - 1) % frames_in_flight] and staging[(v - 1) % frames_in_flight].
    uint64 frame = 0;
    bool running = initialized;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) running = false;
        }
        if (!running) break;
        // ImGui counts each built frame toward UnusedFrames, so build only a frame that is submitted.
        int width = 0;
        int height = 0;
        SDL_GetWindowSizeInPixels(window, &width, &height);
        native.extent = {.x = uint32(width), .y = uint32(height)};
        if (!width || !height || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
        {
            SDL_Delay(10);
            continue;
        }

        const uint32 slot = uint32(frame % frames_in_flight);
        if (frame >= frames_in_flight) gpu::wait_timeline({.semaphore = timeline, .value = frame + 1 - frames_in_flight});
        gpu::reset_command_pool(pools[slot]);
        gpu::BumpAllocator bump(staging[slot].range, gpu::get_device_caps(device).root_alignment);
        gpu::CommandBuffer* commands = gpu::begin_commands(pools[slot]);
        const gpu::SwapchainFrame swapchain = gpu::acquire(commands);
        if (!swapchain.render_view) continue;

        ImGui_ImplNoGraphicsAPI_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGui::ShowDemoWindow();
        ImGui::Begin("Window size");
        ImGui::Text("Window %d x %d pixels, swapchain %u x %u", width, height, swapchain.extent.x, swapchain.extent.y);
        if (ImGui::Button("SDL_SetWindowSize(900, 600)")) SDL_SetWindowSize(window, 900, 600);
        ImGui::End();
        ImGui::Render();
        ImDrawData* draw_data = ImGui::GetDrawData();

        ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bump);
        gpu::begin_render_pass(commands, {
            .colors = {{.render_view = swapchain.render_view, .load = gpu::LoadOp::clear, .clear = {.x = 0.05f, .y = 0.05f, .z = 0.05f}}},
        });
        ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, bump);
        gpu::end_render_pass(commands);
        gpu::end_commands(commands);
        ++frame;
        gpu::submit_and_present(device, {.commands = {&commands, 1}, .completion = {.semaphore = timeline, .value = frame}});
    }

    gpu::wait_idle(device);
    if (initialized) ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    for (uint32 index = 0; index < frames_in_flight; ++index)
    {
        gpu::destroy_gpu_heap(staging[index]);
        gpu::destroy_command_pool(pools[index]);
    }
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(device);
    SDL_DestroyWindow(window);
    SDL_Quit();

    printf("%u frames\n", uint32(frame));
    return initialized ? 0 : 1;
}
