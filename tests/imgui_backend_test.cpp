#include <NoGraphicsAPIUtility/imgui_impl_nographicsapi.h>
#include <imgui_internal.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace
{

int check(bool ok, const char* what) noexcept
{
    if (!ok) fprintf(stderr, "FAIL: %s\n", what);
    return ok ? 0 : 1;
}

int test_init(gpu::Device* device, const char*) noexcept
{
    ImGuiIO& io = ImGui::GetIO();
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = gpu::Format::rgba8_unorm};
    if (!ImGui_ImplNoGraphicsAPI_Init(&info)) return check(false, "Init returns true");
    int failures = 0;
    failures += check((io.BackendFlags & ImGuiBackendFlags_RendererHasTextures) != 0, "Init sets RendererHasTextures");
    failures += check((io.BackendFlags & ImGuiBackendFlags_RendererHasVtxOffset) != 0, "Init sets RendererHasVtxOffset");
    failures += check(io.BackendRendererName && strcmp(io.BackendRendererName, "imgui_impl_nographicsapi") == 0, "Init names the backend");

    ImGui_ImplNoGraphicsAPI_NewFrame();
    io.DisplaySize = ImVec2(64.0f, 64.0f);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::Render();
    const ImDrawData* draw_data = ImGui::GetDrawData();
    failures += check(draw_data->Textures && draw_data->Textures->Size == 1 && (*draw_data->Textures)[0]->Status == ImTextureStatus_WantCreate,
                      "the first frame asks the backend to create the font atlas");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    failures += check(!io.BackendRendererName && !io.BackendRendererUserData, "Shutdown clears the backend name and data");
    failures += check((io.BackendFlags & (ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset)) == 0, "Shutdown clears the flags");
    return failures ? 1 : 0;
}

constexpr uint64 staging_bytes = 4ull << 20;
constexpr uint32 target_width = 256;
constexpr uint32 target_height = 160;
constexpr uint64 target_bytes = uint64(target_width) * target_height * 4;
constexpr gpu::ClearColor clear_color{.x = 0.25f, .y = 0.5f, .z = 0.75f, .w = 1.0f};
constexpr ImGuiWindowFlags fixed_window_flags =
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;

struct Fixture
{
    gpu::Device* device = nullptr;
    gpu::CommandPool* pool = nullptr;
    gpu::GpuHeap staging{};
    gpu::TimelinePoint completion{};
};

bool create_fixture(Fixture& fixture, gpu::Device* device) noexcept
{
    fixture.device = device;
    fixture.pool = gpu::create_command_pool(device);
    fixture.staging = gpu::create_gpu_heap(device, staging_bytes);
    fixture.completion.semaphore = gpu::create_timeline_semaphore(device);
    return fixture.pool && fixture.staging.owner && fixture.completion.semaphore;
}

void destroy_fixture(Fixture& fixture) noexcept
{
    gpu::wait_idle(fixture.device);
    gpu::destroy_timeline_semaphore(fixture.completion.semaphore);
    gpu::destroy_gpu_heap(fixture.staging);
    gpu::destroy_command_pool(fixture.pool);
}

void submit_and_wait(Fixture& fixture, gpu::CommandBuffer* commands) noexcept
{
    gpu::end_commands(commands);
    ++fixture.completion.value;
    gpu::submit(fixture.device, {.commands = {commands}, .completion = fixture.completion});
    gpu::wait_timeline(fixture.completion);
}

void request_update(ImTextureData* texture, ImTextureRect rect) noexcept
{
    texture->Updates.push_back(rect);
    texture->UpdateRect = rect;
    texture->SetStatus(ImTextureStatus_WantUpdates);
}

// Starts one ImGui frame on a 256x160 framebuffer. The display is that size divided by framebuffer_scale.
void new_frame(float framebuffer_scale = 1.0f) noexcept
{
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(target_width) / framebuffer_scale, float(target_height) / framebuffer_scale);
    io.DisplayFramebufferScale = ImVec2(framebuffer_scale, framebuffer_scale);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui_ImplNoGraphicsAPI_NewFrame();
    ImGui::NewFrame();
}

// One ImGui frame: the texture requests are recorded, submitted and finished before it returns.
void run_frame(Fixture& fixture) noexcept
{
    new_frame();
    ImGui::Render();
    gpu::BumpAllocator bump(fixture.staging.range, gpu::get_device_caps(fixture.device).root_alignment);
    gpu::reset_command_pool(fixture.pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
    ImGui_ImplNoGraphicsAPI_UpdateTextures(ImGui::GetDrawData(), commands, bump);
    submit_and_wait(fixture, commands);
}

// Creates the fixture and initializes the backend with frames_in_flight. On a failure it destroys the fixture and returns false.
bool begin_texture_case(gpu::Device* device, Fixture& fixture, uint32 frames_in_flight) noexcept
{
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = gpu::Format::rgba8_unorm, .framesInFlight = frames_in_flight};
    if (create_fixture(fixture, device) && ImGui_ImplNoGraphicsAPI_Init(&info)) return true;
    destroy_fixture(fixture);
    return false;
}

int test_lifecycle(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    if (!begin_texture_case(device, fixture, 2)) return check(false, "the fixture and the backend are created");
    int failures = 0;

    run_frame(fixture);
    ImTextureData* atlas = ImGui::GetIO().Fonts->TexData;
    failures += check(atlas->Status == ImTextureStatus_OK && atlas->TexID == 1, "the font atlas is created in slot 1");

    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 4, 4);
    ImGui::RegisterUserTexture(&user);
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_OK && user.TexID == 2, "a user texture is created in slot 2");

    request_update(&user, {.x = 1, .y = 1, .w = 2, .h = 2});
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_OK, "an update returns the texture to OK");

    user.WantDestroyNextFrame = true;
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_WantDestroy && user.TexID == 2, "a texture unused for one frame survives with framesInFlight 2");
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_Destroyed && user.TexID == ImTextureID_Invalid,
                      "a texture unused for framesInFlight frames is destroyed");
    ImGui::UnregisterUserTexture(&user);

    ImTextureData second;
    second.Create(ImTextureFormat_RGBA32, 2, 2);
    ImGui::RegisterUserTexture(&second);
    ImTextureData alpha;
    alpha.Create(ImTextureFormat_Alpha8, 3, 3);
    ImGui::RegisterUserTexture(&alpha);
    run_frame(fixture);
    failures += check(second.Status == ImTextureStatus_OK && second.TexID == 2, "a new texture reuses the freed slot 2");
    failures += check(alpha.Status == ImTextureStatus_OK && alpha.TexID == 3, "an Alpha8 texture is created in slot 3");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    failures += check(atlas->TexID == ImTextureID_Invalid && second.TexID == ImTextureID_Invalid && alpha.TexID == ImTextureID_Invalid,
                      "Shutdown destroys every live texture");
    ImGui::UnregisterUserTexture(&alpha);
    ImGui::UnregisterUserTexture(&second);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// Shutdown destroys a texture that waits for its frames in flight to end.
int test_shutdown_pending(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    if (!begin_texture_case(device, fixture, 2)) return check(false, "the fixture and the backend are created");
    int failures = 0;

    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 4, 4);
    ImGui::RegisterUserTexture(&user);
    run_frame(fixture);
    user.WantDestroyNextFrame = true;
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_WantDestroy && user.TexID == 2, "a texture unused for one frame waits with framesInFlight 2");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    failures += check(user.TexID == ImTextureID_Invalid, "Shutdown destroys a texture that waits for destruction");
    ImGui::UnregisterUserTexture(&user);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// With framesInFlight 1, a texture is destroyed after one frame that does not use it.
int test_one_frame(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    if (!begin_texture_case(device, fixture, 1)) return check(false, "the fixture and the backend are created");
    int failures = 0;

    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 4, 4);
    ImGui::RegisterUserTexture(&user);
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_OK && user.TexID == 2, "a user texture is created in slot 2");
    user.WantDestroyNextFrame = true;
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_Destroyed && user.TexID == ImTextureID_Invalid,
                      "a texture unused for one frame is destroyed with framesInFlight 1");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui::UnregisterUserTexture(&user);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

struct RenderTarget
{
    gpu::TextureHeap heap{};
    gpu::Texture* texture = nullptr;
    gpu::RenderView* view = nullptr;
    gpu::GpuHeap readback{};
};

// A 256x160 color target, initialized, and a readback heap for its bytes.
bool create_render_target(Fixture& fixture, RenderTarget& target, gpu::Format format) noexcept
{
    const gpu::TextureDesc desc{
        .extent = {.x = target_width, .y = target_height, .z = 1},
        .format = format,
        .usage = gpu::TextureUsage::color_attachment | gpu::TextureUsage::transfer_source,
    };
    target.heap = gpu::create_texture_heap(fixture.device, gpu::get_texture_size_align(fixture.device, desc).size);
    target.readback = gpu::create_gpu_heap(fixture.device, target_bytes, gpu::MemoryType::readback);
    if (!target.heap.owner || !target.readback.owner) return false;
    target.texture = gpu::create_texture(fixture.device, desc, target.heap, 0);
    if (!target.texture) return false;
    target.view = gpu::create_render_view(target.texture);
    if (!target.view) return false;
    gpu::reset_command_pool(fixture.pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
    gpu::initialize_texture(commands, target.texture);
    submit_and_wait(fixture, commands);
    return true;
}

void destroy_render_target(RenderTarget& target) noexcept
{
    gpu::destroy_render_view(target.view);
    gpu::destroy_texture(target.texture);
    gpu::destroy_texture_heap(target.heap);
    gpu::destroy_gpu_heap(target.readback);
}

// Creates the fixture and the target and initializes the backend for format. On a failure it destroys what it created and returns false.
bool begin_case(gpu::Device* device, Fixture& fixture, RenderTarget& target, gpu::Format format) noexcept
{
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = format};
    if (create_fixture(fixture, device) && create_render_target(fixture, target, format) && ImGui_ImplNoGraphicsAPI_Init(&info)) return true;
    destroy_render_target(target);
    destroy_fixture(fixture);
    return false;
}

// The command buffer that render_frame records, for user callbacks.
gpu::CommandBuffer* frame_commands = nullptr;

// Ends the ImGui frame that new_frame began and draws it into the target, cleared to clear_color. The work is finished before it
// returns. With read_back, target.readback holds the bytes of the target afterwards. Returns the bytes that UpdateTextures took from bump.
uint64 render_frame(Fixture& fixture, RenderTarget& target, bool read_back) noexcept
{
    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    gpu::BumpAllocator bump(fixture.staging.range, gpu::get_device_caps(fixture.device).root_alignment);
    gpu::reset_command_pool(fixture.pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
    frame_commands = commands;
    ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bump);
    const uint64 update_bytes = uint64(bump.allocate(16).cpu - fixture.staging.range.cpu);
    const gpu::ColorAttachment color{.render_view = target.view, .load = gpu::LoadOp::clear, .clear = clear_color};
    gpu::begin_render_pass(commands, {.colors = {&color, 1}});
    ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, bump);
    gpu::end_render_pass(commands);
    if (read_back)
    {
        gpu::barrier(commands, gpu::Stage::color_output, gpu::Access::color_write, gpu::Stage::transfer, gpu::Access::transfer_read);
        gpu::copy_texture_to_memory(commands, target.texture, gpu::gpu_range(target.readback));
        gpu::barrier(commands, gpu::Stage::transfer, gpu::Access::transfer_write, gpu::Stage::host, gpu::Access::host_read);
    }
    submit_and_wait(fixture, commands);
    return update_bytes;
}

const uint8* pixel_at(const RenderTarget& target, uint32 x, uint32 y) noexcept
{
    return target.readback.range.cpu + (uint64(y) * target_width + x) * 4;
}

// True when a channel of the pixel (x, y) of the read-back target differs by more than 8 from the pixel (reference_x, reference_y).
bool pixel_differs(const RenderTarget& target, uint32 x, uint32 y, uint32 reference_x, uint32 reference_y) noexcept
{
    const uint8* pixel = pixel_at(target, x, y);
    const uint8* reference = pixel_at(target, reference_x, reference_y);
    for (uint32 channel = 0; channel < 4; ++channel)
        if (abs(int(pixel[channel]) - int(reference[channel])) > 8) return true;
    return false;
}

// Without golden_output, the third frame is compared with golden/imgui_backend.rgba, relative to the working directory.
// With golden_output, the third frame is written to that path instead.
int test_golden(gpu::Device* device, const char* golden_output) noexcept
{
    // An Alpha8 atlas draws the same pixels as the default RGBA32 one, and takes the Alpha8 path of the texture upload.
    ImGui::GetIO().Fonts->TexDesiredFormat = ImTextureFormat_Alpha8;
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");
    int failures = 0;

    // Four columns: red, green, blue and white. After the first frame, an update paints the center 2x2 texels yellow.
    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 4, 4);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
        {
            uint8* pixel = static_cast<uint8*>(user.GetPixelsAt(x, y));
            pixel[0] = x == 0 || x == 3 ? 255 : 0;
            pixel[1] = x == 1 || x == 3 ? 255 : 0;
            pixel[2] = x == 2 || x == 3 ? 255 : 0;
            pixel[3] = 255;
        }
    ImGui::RegisterUserTexture(&user);

    float slider = 0.5f;
    for (uint32 frame = 0; frame < 3; ++frame)
    {
        new_frame();
        ImGui::SetNextWindowPos(ImVec2(8.0f, 8.0f));
        ImGui::SetNextWindowSize(ImVec2(240.0f, 144.0f));
        ImGui::Begin("Golden", nullptr, fixed_window_flags);
        ImGui::Text("NoGraphicsAPI");
        ImGui::Button("Button");
        ImGui::SliderFloat("Slider", &slider, 0.0f, 1.0f);
        ImGui::ColorButton("Color", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
        ImGui::SameLine();
        ImGui::Image(user.GetTexRef(), ImVec2(32.0f, 32.0f));
        ImGui::End();
        render_frame(fixture, target, frame == 2);
        if (frame == 0)
        {
            for (int y = 1; y < 3; ++y)
                for (int x = 1; x < 3; ++x)
                {
                    uint8* pixel = static_cast<uint8*>(user.GetPixelsAt(x, y));
                    pixel[0] = 255;
                    pixel[1] = 255;
                    pixel[2] = 0;
                }
            request_update(&user, {.x = 1, .y = 1, .w = 2, .h = 2});
        }
    }
    failures += check(ImGui::GetIO().Fonts->TexData->Format == ImTextureFormat_Alpha8, "the font atlas of the golden is Alpha8");
    failures += check(user.Status == ImTextureStatus_OK, "the user texture update is done");

    if (golden_output)
    {
        FILE* file = fopen(golden_output, "wb");
        const bool written = file && fwrite(target.readback.range.cpu, 1, target_bytes, file) == target_bytes;
        if (file) fclose(file);
        failures += check(written, "the third frame is written to the golden output path");
    }
    else
    {
        FILE* file = fopen("golden/imgui_backend.rgba", "rb");
        uint8 row[target_width * 4];
        uint32 rows = 0;
        uint32 differing = 0;
        for (; file && rows < target_height && fread(row, 1, sizeof(row), file) == sizeof(row); ++rows)
            for (uint32 index = 0; index < sizeof(row); ++index)
                differing += abs(int(row[index]) - int(target.readback.range.cpu[rows * sizeof(row) + index])) > 8;
        if (file) fclose(file);
        if (differing) fprintf(stderr, "%u channels differ from the golden by more than 8\n", differing);
        failures += check(rows == target_height, "golden/imgui_backend.rgba holds 256x160 RGBA8 pixels");
        failures += check(differing == 0, "the third frame matches the golden within 8");
    }

    ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui::UnregisterUserTexture(&user);
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// Counts its calls and leaves a 1x1 viewport, which the reset callback that follows it must replace.
void count_callback(const ImDrawList*, const ImDrawCmd* command) noexcept
{
    ++*static_cast<uint32*>(command->UserCallbackData);
    gpu::set_viewport(frame_commands, {.width = 1.0f, .height = 1.0f});
}

int test_scissor(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");
    int failures = 0;
    failures += check(ImGui::GetPlatformIO().DrawCallback_ResetRenderState != nullptr, "Init sets DrawCallback_ResetRenderState");

    // The first window reaches past the top-left corner. It holds a rect whose clip rect exceeds the target on every side, and a circle
    // whose clip rect lies outside the target. The circle gives the first draw list more vertices than the second one indexes, so a
    // draw that ignores the vertex base of the second list draws only geometry of the first. The second window reaches past the
    // bottom-right corner.
    uint32 callback_count = 0;
    for (uint32 frame = 0; frame < 3; ++frame)
    {
        new_frame();
        ImGui::SetNextWindowPos(ImVec2(-40.0f, -30.0f));
        ImGui::SetNextWindowSize(ImVec2(120.0f, 90.0f));
        ImGui::Begin("Top left", nullptr, fixed_window_flags);
        ImGui::Text("Top left");
        ImDrawList* list = ImGui::GetWindowDrawList();
        list->PushClipRect(ImVec2(-64.0f, -64.0f), ImVec2(320.0f, 224.0f));
        list->AddRectFilled(ImVec2(100.0f, 60.0f), ImVec2(150.0f, 90.0f), IM_COL32(255, 0, 255, 255));
        list->PopClipRect();
        list->PushClipRect(ImVec2(300.0f, 200.0f), ImVec2(340.0f, 240.0f));
        list->AddCircleFilled(ImVec2(320.0f, 220.0f), 16.0f, IM_COL32(255, 0, 255, 255), 64);
        list->PopClipRect();
        // Past 65536 vertices ImGui starts a command with a new VtxOffset, so the last rect draws only through that offset.
        list->PushClipRect(ImVec2(0.0f, 0.0f), ImVec2(256.0f, 160.0f));
        for (uint32 index = 0; index < 16400; ++index) list->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32(255, 0, 255, 255));
        list->AddRectFilled(ImVec2(100.0f, 130.0f), ImVec2(120.0f, 150.0f), IM_COL32(255, 0, 255, 255));
        list->PopClipRect();
        ImGui::End();
        ImGui::SetNextWindowPos(ImVec2(176.0f, 100.0f));
        ImGui::SetNextWindowSize(ImVec2(120.0f, 90.0f));
        ImGui::Begin("Bottom right", nullptr, fixed_window_flags);
        ImGui::GetWindowDrawList()->AddCallback(count_callback, &callback_count);
        ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
        ImGui::Text("Bottom right");
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(220.0f, 140.0f), ImVec2(250.0f, 158.0f), IM_COL32(255, 0, 255, 255));
        ImGui::End();
        render_frame(fixture, target, frame == 2);
    }
    // (30, 130) is covered by nothing, so it holds the clear color.
    failures += check(pixel_differs(target, 20, 20, 30, 130), "the window off the top-left corner is drawn");
    failures += check(pixel_differs(target, 230, 140, 30, 130), "the window off the bottom-right corner is drawn");
    failures += check(pixel_differs(target, 125, 75, 30, 130), "a rect whose clip rect exceeds the target is drawn");
    failures += check(pixel_differs(target, 240, 150, 185, 155), "the reset callback restores the viewport after a user callback");
    failures += check(pixel_differs(target, 110, 140, 30, 130), "a rect past 65536 vertices of one draw list is drawn");
    failures += check(callback_count == 3, "RenderDrawData calls the user callback once in each frame");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    failures += check(ImGui::GetPlatformIO().DrawCallback_ResetRenderState == nullptr, "Shutdown clears DrawCallback_ResetRenderState");
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// One opaque quad, drawn with the white texel of the font atlas into an rgba8_srgb target. The backend converts the vertex color to
// linear and the target converts it back, so the target holds the bytes of the vertex color.
int test_srgb(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_srgb)) return check(false, "the fixture, the render target and the backend are created");

    // Mid values, because 0 and 255 read back the same with and without the conversion.
    const uint8 color[4] = {64, 128, 192, 255};
    for (uint32 frame = 0; frame < 2; ++frame)
    {
        new_frame();
        ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(32.0f, 32.0f), ImVec2(224.0f, 128.0f), IM_COL32(color[0], color[1], color[2], color[3]));
        render_frame(fixture, target, frame == 1);
    }
    // (128, 80) is the center of the quad.
    const uint8* pixel = pixel_at(target, 128, 80);
    bool matches = true;
    for (uint32 channel = 0; channel < 4; ++channel) matches = matches && abs(int(pixel[channel]) - int(color[channel])) <= 1;
    if (!matches)
        fprintf(stderr, "read back %d %d %d %d for the vertex color %d %d %d %d\n", pixel[0], pixel[1], pixel[2], pixel[3], color[0], color[1], color[2],
                color[3]);
    const int failures = check(matches, "an rgba8_srgb target reads back the vertex color within 1");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures;
}

// A 128x80 display with a framebuffer scale of 2 fills the 256x160 target. A rect at (40, 20)-(60, 40) gets the clip rect
// (45, 25)-(55, 35), so the target shows it at (90, 50)-(110, 70). The clip rect cuts the rect on every side.
int test_scale(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");

    for (uint32 frame = 0; frame < 2; ++frame)
    {
        new_frame(2.0f);
        ImDrawList* list = ImGui::GetForegroundDrawList();
        list->PushClipRect(ImVec2(45.0f, 25.0f), ImVec2(55.0f, 35.0f));
        list->AddRectFilled(ImVec2(40.0f, 20.0f), ImVec2(60.0f, 40.0f), IM_COL32(255, 0, 255, 255));
        list->PopClipRect();
        render_frame(fixture, target, frame == 1);
    }
    // (200, 140) is covered by nothing, so it holds the clear color.
    int failures = 0;
    failures += check(pixel_differs(target, 100, 60, 200, 140), "the clipped rect is drawn at twice its display position");
    failures += check(!pixel_differs(target, 85, 60, 200, 140), "the clip rect cuts the rect on the left at twice its display position");
    failures += check(!pixel_differs(target, 115, 60, 200, 140), "the clip rect cuts the rect on the right at twice its display position");
    failures += check(!pixel_differs(target, 100, 45, 200, 140), "the clip rect cuts the rect at the top at twice its display position");
    failures += check(!pixel_differs(target, 100, 75, 200, 140), "the clip rect cuts the rect at the bottom at twice its display position");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// Its body is empty, as is the body of a reset callback that identical code folding (lld --icf=all, MSVC /OPT:ICF) could merge with it.
void empty_callback(const ImDrawList*, const ImDrawCmd*) noexcept
{
}

// count_callback leaves a 1x1 viewport. An empty user callback must not reset it, so the first rect is not drawn. The reset callback
// that follows restores the viewport, so the second rect is drawn.
int test_empty_callback(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");

    uint32 callback_count = 0;
    for (uint32 frame = 0; frame < 2; ++frame)
    {
        new_frame();
        ImDrawList* list = ImGui::GetForegroundDrawList();
        list->AddCallback(count_callback, &callback_count);
        list->AddCallback(empty_callback, nullptr);
        list->AddRectFilled(ImVec2(20.0f, 40.0f), ImVec2(50.0f, 70.0f), IM_COL32(255, 0, 255, 255));
        list->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
        list->AddRectFilled(ImVec2(60.0f, 40.0f), ImVec2(90.0f, 70.0f), IM_COL32(255, 0, 255, 255));
        render_frame(fixture, target, frame == 1);
    }
    // (200, 140) is covered by nothing, so it holds the clear color.
    int failures = 0;
    failures += check(!pixel_differs(target, 35, 55, 200, 140), "a rect after an empty user callback keeps the viewport of the callback before it");
    failures += check(pixel_differs(target, 75, 55, 200, 140), "a rect after the reset callback is drawn");
    failures += check(callback_count == 2, "RenderDrawData calls the counting callback once in each frame");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// Under nearest sampling, each of the 64 pixels of a row of the image holds the color of its texel column: red, green, blue or white.
bool row_is_nearest(const RenderTarget& target, uint32 x, uint32 y) noexcept
{
    for (uint32 offset = 0; offset < 64; ++offset)
    {
        const uint32 column = offset / 16;
        const uint8* pixel = pixel_at(target, x + offset, y);
        const int expected[3] = {column == 0 || column == 3 ? 255 : 0, column == 1 || column == 3 ? 255 : 0, column == 2 || column == 3 ? 255 : 0};
        for (uint32 channel = 0; channel < 3; ++channel)
            if (abs(int(pixel[channel]) - expected[channel]) > 5) return false;
    }
    return true;
}

// A red-green blend under linear sampling, about (135, 120, 0).
bool is_linear(const uint8* pixel) noexcept
{
    return pixel[0] >= 64 && pixel[0] <= 192 && pixel[1] >= 64 && pixel[1] <= 192;
}

// Six 64x64 images of a 4x4 texture, so one texel spans 16 pixels. The callback before each image selects its sampler. Z comes first,
// with no callback, and the frame before ends under nearest, so Z shows that each RenderDrawData starts linear.
int test_sampler(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");
    const ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    int failures = 0;
    failures += check(platform.DrawCallback_SetSamplerLinear != nullptr, "Init sets DrawCallback_SetSamplerLinear");
    failures += check(platform.DrawCallback_SetSamplerNearest != nullptr, "Init sets DrawCallback_SetSamplerNearest");
    if (failures)
    {
        ImGui_ImplNoGraphicsAPI_Shutdown();
        destroy_render_target(target);
        destroy_fixture(fixture);
        return 1;
    }

    // Four columns: red, green, blue and white.
    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 4, 4);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
        {
            uint8* pixel = static_cast<uint8*>(user.GetPixelsAt(x, y));
            pixel[0] = x == 0 || x == 3 ? 255 : 0;
            pixel[1] = x == 1 || x == 3 ? 255 : 0;
            pixel[2] = x == 2 || x == 3 ? 255 : 0;
            pixel[3] = 255;
        }
    ImGui::RegisterUserTexture(&user);

    struct Image
    {
        const char* name;
        ImDrawCallback callback;
        float x;
        float y;
        bool nearest;
    };
    const Image images[] = {
        {.name = "Z, first in the frame", .callback = nullptr, .x = 0.0f, .y = 80.0f, .nearest = false},
        {.name = "A, after SetSamplerNearest", .callback = platform.DrawCallback_SetSamplerNearest, .x = 0.0f, .y = 0.0f, .nearest = true},
        {.name = "B, after ResetRenderState", .callback = platform.DrawCallback_ResetRenderState, .x = 64.0f, .y = 0.0f, .nearest = false},
        {.name = "C, after SetSamplerNearest", .callback = platform.DrawCallback_SetSamplerNearest, .x = 128.0f, .y = 0.0f, .nearest = true},
        {.name = "D, after SetSamplerLinear", .callback = platform.DrawCallback_SetSamplerLinear, .x = 192.0f, .y = 0.0f, .nearest = false},
        {.name = "E, after SetSamplerNearest", .callback = platform.DrawCallback_SetSamplerNearest, .x = 64.0f, .y = 80.0f, .nearest = true},
    };
    for (uint32 frame = 0; frame < 2; ++frame)
    {
        new_frame();
        ImDrawList* list = ImGui::GetForegroundDrawList();
        for (const Image& image : images)
        {
            if (image.callback) list->AddCallback(image.callback, nullptr);
            list->AddImage(user.GetTexRef(), ImVec2(image.x, image.y), ImVec2(image.x + 64.0f, image.y + 64.0f));
        }
        render_frame(fixture, target, frame == 1);
    }
    for (const Image& image : images)
    {
        const uint8* pixel = pixel_at(target, uint32(image.x) + 15, uint32(image.y) + 8);
        const bool matches = image.nearest ? row_is_nearest(target, uint32(image.x), uint32(image.y) + 8) : is_linear(pixel);
        if (!matches) fprintf(stderr, "%s reads %d %d %d\n", image.name, pixel[0], pixel[1], pixel[2]);
        failures += check(matches, image.nearest ? "an image after SetSamplerNearest is sampled nearest" : "an image without nearest is sampled linear");
    }

    ImGui_ImplNoGraphicsAPI_Shutdown();
    failures += check(platform.DrawCallback_SetSamplerLinear == nullptr && platform.DrawCallback_SetSamplerNearest == nullptr,
                      "Shutdown clears both sampler callbacks");
    ImGui::UnregisterUserTexture(&user);
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// A 16x16 texture that the GPU clears to (0.25, 0.75, 0.5, 1), drawn through ImGui_ImplNoGraphicsAPI_AddTexture. After RemoveTexture,
// a texture of ImGui takes the freed slot. A second AddTexture stays registered through Shutdown, and the case destroys the texture after
// Shutdown, so a Shutdown that destroyed it would destroy it twice.
int test_user_texture(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");
    int failures = 0;

    const gpu::TextureDesc desc{
        .extent = {.x = 16, .y = 16, .z = 1},
        .format = gpu::Format::rgba8_unorm,
        .usage = gpu::TextureUsage::sampled | gpu::TextureUsage::color_attachment,
    };
    const gpu::TextureHeap heap = gpu::create_texture_heap(device, gpu::get_texture_size_align(device, desc).size);
    gpu::Texture* texture = heap.owner ? gpu::create_texture(device, desc, heap, 0) : nullptr;
    gpu::RenderView* view = texture ? gpu::create_render_view(texture) : nullptr;
    failures += check(view != nullptr, "the user texture is created");
    if (view)
    {
        gpu::reset_command_pool(fixture.pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
        gpu::initialize_texture(commands, texture);
        const gpu::ColorAttachment color{.render_view = view, .load = gpu::LoadOp::clear, .clear = {.x = 0.25f, .y = 0.75f, .z = 0.5f, .w = 1.0f}};
        gpu::begin_render_pass(commands, {.colors = {&color, 1}});
        gpu::end_render_pass(commands);
        gpu::barrier(commands, gpu::Stage::color_output, gpu::Access::color_write, gpu::Stage::fragment, gpu::Access::shader_read);
        submit_and_wait(fixture, commands);

        const ImTextureID id = ImGui_ImplNoGraphicsAPI_AddTexture(texture);
        failures += check(id != ImTextureID_Invalid, "AddTexture returns a valid ImTextureID");
        for (uint32 frame = 0; frame < 2; ++frame)
        {
            new_frame();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::Begin("User texture", nullptr, fixed_window_flags | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground);
            ImGui::Image(ImTextureRef(id), ImVec2(64.0f, 64.0f));
            ImGui::End();
            render_frame(fixture, target, frame == 1);
        }
        // The window padding puts the image at (8, 8)-(72, 72).
        const uint8* pixel = pixel_at(target, 40, 40);
        const int expected[4] = {64, 191, 128, 255};
        bool matches = true;
        for (uint32 channel = 0; channel < 4; ++channel) matches = matches && abs(int(pixel[channel]) - expected[channel]) <= 1;
        if (!matches) fprintf(stderr, "the image reads %d %d %d %d\n", pixel[0], pixel[1], pixel[2], pixel[3]);
        failures += check(matches, "ImGui::Image of an added texture shows its GPU-rendered color");

        ImGui_ImplNoGraphicsAPI_RemoveTexture(id);
        ImTextureData reused;
        reused.Create(ImTextureFormat_RGBA32, 4, 4);
        ImGui::RegisterUserTexture(&reused);
        run_frame(fixture);
        failures += check(reused.Status == ImTextureStatus_OK && reused.TexID == id, "a texture of ImGui reuses the slot that RemoveTexture freed");

        const ImTextureID kept = ImGui_ImplNoGraphicsAPI_AddTexture(texture);
        failures += check(kept != ImTextureID_Invalid && kept != id, "a second AddTexture takes a free slot");
        ImGui_ImplNoGraphicsAPI_Shutdown();
        ImGui::UnregisterUserTexture(&reused);
    }
    else
    {
        ImGui_ImplNoGraphicsAPI_Shutdown();
    }
    gpu::destroy_render_view(view);
    gpu::destroy_texture(texture);
    gpu::destroy_texture_heap(heap);
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// Wall-clock seconds. C has no portable monotonic clock before C23, so a clock step during a run skews that run.
double seconds_now() noexcept
{
    timespec now{};
    timespec_get(&now, TIME_UTC);
    return double(now.tv_sec) + double(now.tv_nsec) * 1e-9;
}

// The wall time of UpdateTextures and RenderDrawData on a 1280x720 target, over 1000 frames after 10 warm-up frames. Each frame draws the
// ImGui demo window, which has few draw commands with its sections closed, and a window of 64 child windows, each with its own draw list.
// The case reports the times and fails only when a resource cannot be created.
int test_record_time(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    const gpu::TextureDesc desc{.extent = {.x = 1280, .y = 720, .z = 1}, .format = gpu::Format::rgba8_unorm, .usage = gpu::TextureUsage::color_attachment};
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = desc.format};
    gpu::TextureHeap heap{};
    gpu::Texture* texture = nullptr;
    gpu::RenderView* view = nullptr;
    if (create_fixture(fixture, device)) heap = gpu::create_texture_heap(device, gpu::get_texture_size_align(device, desc).size);
    if (heap.owner) texture = gpu::create_texture(device, desc, heap, 0);
    if (texture) view = gpu::create_render_view(texture);
    const bool created = view && ImGui_ImplNoGraphicsAPI_Init(&info);
    if (created)
    {
        gpu::reset_command_pool(fixture.pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
        gpu::initialize_texture(commands, texture);
        submit_and_wait(fixture, commands);

        constexpr uint32 warm_up_frames = 10;
        constexpr uint32 measured_frames = 1000;
        ImGuiIO& io = ImGui::GetIO();
        double update_seconds = 0.0;
        double render_seconds = 0.0;
        uint64 draw_commands = 0;
        uint64 bump_bytes = 0;
        for (uint32 frame = 0; frame < warm_up_frames + measured_frames; ++frame)
        {
            io.DisplaySize = ImVec2(1280.0f, 720.0f);
            io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
            io.DeltaTime = 1.0f / 60.0f;
            ImGui_ImplNoGraphicsAPI_NewFrame();
            ImGui::NewFrame();
            ImGui::ShowDemoWindow();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImVec2(640.0f, 720.0f));
            ImGui::Begin("Cells", nullptr, fixed_window_flags);
            for (int index = 0; index < 64; ++index)
            {
                if (index % 8) ImGui::SameLine();
                ImGui::PushID(index);
                ImGui::BeginChild("Cell", ImVec2(72.0f, 80.0f), ImGuiChildFlags_Borders);
                ImGui::Text("Cell %d", index);
                ImGui::Button("Go");
                ImGui::ProgressBar(float(index) / 64.0f, ImVec2(-1.0f, 0.0f));
                ImGui::EndChild();
                ImGui::PopID();
            }
            ImGui::End();
            ImGui::Render();
            ImDrawData* draw_data = ImGui::GetDrawData();
            gpu::BumpAllocator bump(fixture.staging.range, gpu::get_device_caps(fixture.device).root_alignment);
            gpu::reset_command_pool(fixture.pool);
            commands = gpu::begin_commands(fixture.pool);
            const double update_start = seconds_now();
            ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bump);
            const double update_end = seconds_now();
            const gpu::ColorAttachment color{.render_view = view, .load = gpu::LoadOp::clear, .clear = clear_color};
            gpu::begin_render_pass(commands, {.colors = {&color, 1}});
            const double render_start = seconds_now();
            ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, bump);
            const double render_end = seconds_now();
            gpu::end_render_pass(commands);
            const gpu::GpuCpuRange<byte> probe = bump.allocate(16);
            submit_and_wait(fixture, commands);
            if (frame < warm_up_frames) continue;
            update_seconds += update_end - update_start;
            render_seconds += render_end - render_start;
            for (const ImDrawList* list : draw_data->CmdLists) draw_commands += uint64(list->CmdBuffer.Size);
            bump_bytes += uint64(probe.cpu - fixture.staging.range.cpu);
        }
        printf("record_time: UpdateTextures %.2f us, RenderDrawData %.2f us, %.1f draw commands, %.0f bump bytes per frame over %u frames\n",
               update_seconds * 1e6 / measured_frames, render_seconds * 1e6 / measured_frames, double(draw_commands) / measured_frames,
               double(bump_bytes) / measured_frames, measured_frames);
        ImGui_ImplNoGraphicsAPI_Shutdown();
    }
    gpu::wait_idle(device);
    gpu::destroy_render_view(view);
    gpu::destroy_texture(texture);
    gpu::destroy_texture_heap(heap);
    destroy_fixture(fixture);
    return check(created, "the fixture, the 1280x720 target and the backend are created");
}

// Paints the rects of texture with color and asks for their update, with UpdateRect as their bounding box.
void request_painted_update(ImTextureData* texture, gpu::Span<const ImTextureRect> rects, const uint8 (&color)[3]) noexcept
{
    int min_x = texture->Width;
    int min_y = texture->Height;
    int max_x = 0;
    int max_y = 0;
    for (size_t index = 0; index < rects.size; ++index)
    {
        const ImTextureRect& rect = rects.data[index];
        for (int y = rect.y; y < rect.y + rect.h; ++y)
            for (int x = rect.x; x < rect.x + rect.w; ++x) memcpy(texture->GetPixelsAt(x, y), color, 3);
        texture->Updates.push_back(rect);
        min_x = rect.x < min_x ? rect.x : min_x;
        min_y = rect.y < min_y ? rect.y : min_y;
        max_x = rect.x + rect.w > max_x ? rect.x + rect.w : max_x;
        max_y = rect.y + rect.h > max_y ? rect.y + rect.h : max_y;
    }
    texture->UpdateRect = {.x = uint16(min_x), .y = uint16(min_y), .w = uint16(max_x - min_x), .h = uint16(max_y - min_y)};
    texture->SetStatus(ImTextureStatus_WantUpdates);
}

// A 64x64 texture drawn 1:1 at (0, 0). A dense update, four 3x3 rects that tile the 6x6 square at (8, 8), takes one upload of its
// UpdateRect: 144 bytes, where four uploads of 36 bytes each round up to 4 * 48. A sparse update, two 3x3 rects at opposite corners,
// keeps one upload per rect: 2 * 48 bytes, where its 64x64 UpdateRect would take 16384.
int test_dense_update(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");
    int failures = 0;

    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
        {
            uint8* pixel = static_cast<uint8*>(user.GetPixelsAt(x, y));
            pixel[0] = 0;
            pixel[1] = 0;
            pixel[2] = 0;
            pixel[3] = 255;
        }
    ImGui::RegisterUserTexture(&user);

    const uint8 yellow[3] = {255, 255, 0};
    const uint8 cyan[3] = {0, 255, 255};
    uint64 update_bytes[3] = {};
    // ImGui::NewFrame clears the Updates of a texture in ImTextureStatus_OK, so each request follows new_frame.
    for (uint32 frame = 0; frame < 3; ++frame)
    {
        new_frame();
        if (frame == 1)
            request_painted_update(&user, {{.x = 8, .y = 8, .w = 3, .h = 3}, {.x = 11, .y = 8, .w = 3, .h = 3}, {.x = 8, .y = 11, .w = 3, .h = 3},
                                           {.x = 11, .y = 11, .w = 3, .h = 3}}, yellow);
        if (frame == 2) request_painted_update(&user, {{.x = 0, .y = 0, .w = 3, .h = 3}, {.x = 61, .y = 61, .w = 3, .h = 3}}, cyan);
        ImGui::GetForegroundDrawList()->AddImage(user.GetTexRef(), ImVec2(0.0f, 0.0f), ImVec2(64.0f, 64.0f));
        update_bytes[frame] = render_frame(fixture, target, frame == 2);
    }
    if (update_bytes[1] != 144 || update_bytes[2] != 96) fprintf(stderr, "the updates take %llu and %llu bytes\n", (unsigned long long)update_bytes[1],
                                                                 (unsigned long long)update_bytes[2]);
    failures += check(update_bytes[1] == 144, "a dense update takes one upload of its UpdateRect");
    failures += check(update_bytes[2] == 96, "a sparse update takes one upload per rect");
    const uint8* dense = pixel_at(target, 12, 12);
    const uint8* sparse = pixel_at(target, 62, 62);
    const uint8* untouched = pixel_at(target, 30, 30);
    failures += check(dense[0] == 255 && dense[1] == 255 && dense[2] == 0, "the dense update reaches the texture");
    failures += check(sparse[0] == 0 && sparse[1] == 255 && sparse[2] == 255, "the sparse update reaches the texture");
    failures += check(untouched[0] == 0 && untouched[1] == 0 && untouched[2] == 0, "texels outside the updates keep their color");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui::UnregisterUserTexture(&user);
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

// Each frame records UpdateTextures and RenderDrawData with bumps of exactly ImGui_ImplNoGraphicsAPI_BumpBytes bytes, so a bound that is
// too small fails a bump assert of the backend. Frame 0 creates the font atlas and two 64x64 textures, and frame 1 updates them, one
// dense and one sparse. The dense UpdateRect of 6x3 texels and the first sparse rect take 72 and 36 bytes, which are not multiples of the
// 16-byte step. The last sparse rect takes exactly 16 bytes, so the bump keeps no slack after it. Neither frame draws, so its bound holds
// only staging bytes and has no root slack. Frames 2 and 3 draw eight
// images that alternate between the two textures, so each opens a root, switch to nearest sampling before the fifth, and add a
// callback-only background list. Frame 2 has no texture work and records RenderDrawData once for each start offset below the root
// alignment, so its first root meets each padding. Each of those recordings takes its own part of the staging heap, because the GPU
// reads all of them at submit. Frame 3 also updates a texture, so both calls share one bump and the roots follow the staging bytes.
int test_bump_bytes(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!begin_case(device, fixture, target, gpu::Format::rgba8_unorm)) return check(false, "the fixture, the render target and the backend are created");
    const uint64 root_alignment = gpu::get_device_caps(device).root_alignment;
    int failures = 0;

    ImTextureData textures[2];
    for (ImTextureData& texture : textures)
    {
        texture.Create(ImTextureFormat_RGBA32, 64, 64);
        ImGui::RegisterUserTexture(&texture);
    }
    const uint8 yellow[3] = {255, 255, 0};
    const uint8 cyan[3] = {0, 255, 255};
    for (uint32 frame = 0; frame < 4; ++frame)
    {
        new_frame();
        // ImGui::NewFrame clears the Updates of a texture in ImTextureStatus_OK, so each request follows new_frame.
        if (frame == 1)
        {
            request_painted_update(&textures[0], {{.x = 8, .y = 8, .w = 3, .h = 3}, {.x = 11, .y = 8, .w = 3, .h = 3}}, yellow);
            request_painted_update(&textures[1], {{.x = 0, .y = 0, .w = 3, .h = 3}, {.x = 62, .y = 62, .w = 2, .h = 2}}, cyan);
        }
        if (frame == 3) request_painted_update(&textures[0], {{.x = 20, .y = 20, .w = 3, .h = 3}}, cyan);
        if (frame >= 2)
        {
            ImGui::GetBackgroundDrawList()->AddCallback(empty_callback, nullptr);
            for (uint32 image = 0; image < 8; ++image)
            {
                if (image == 4) ImGui::GetForegroundDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest, nullptr);
                const ImVec2 corner(float(image % 4) * 64.0f, float(image / 4) * 64.0f);
                ImGui::GetForegroundDrawList()->AddImage(textures[image % 2].GetTexRef(), corner, ImVec2(corner.x + 64.0f, corner.y + 64.0f));
            }
        }
        ImGui::Render();
        ImDrawData* draw_data = ImGui::GetDrawData();
        const uint64 bytes = ImGui_ImplNoGraphicsAPI_BumpBytes(draw_data);
        failures += check(bytes > 0, "BumpBytes counts the bytes of a frame with texture work or draws");
        if (!bytes) break;
        gpu::reset_command_pool(fixture.pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
        gpu::BumpAllocator bump({.cpu = fixture.staging.range.cpu, .gpu = fixture.staging.range.gpu, .size = bytes}, root_alignment);
        ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bump);
        const gpu::ColorAttachment color{.render_view = target.view, .load = gpu::LoadOp::clear, .clear = clear_color};
        gpu::begin_render_pass(commands, {.colors = {&color, 1}});
        if (frame == 2)
        {
            const uint64 part_bytes = (bytes + 2 * root_alignment - 1) & ~(root_alignment - 1);
            for (uint64 offset = 0; offset < root_alignment; offset += gpu::BumpAllocator::alignment)
            {
                const uint64 start = (offset / gpu::BumpAllocator::alignment + 1) * part_bytes + offset;
                gpu::BumpAllocator part({.cpu = fixture.staging.range.cpu + start, .gpu = fixture.staging.range.gpu + start, .size = bytes}, root_alignment);
                ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, part);
            }
        }
        else
            ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, bump);
        gpu::end_render_pass(commands);
        submit_and_wait(fixture, commands);
    }

    ImGui_ImplNoGraphicsAPI_Shutdown();
    for (ImTextureData& texture : textures) ImGui::UnregisterUserTexture(&texture);
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

struct TestCase
{
    const char* name;
    int (*run)(gpu::Device* device, const char* golden_output) noexcept;
};

const TestCase test_cases[] = {
    {.name = "init", .run = test_init},
    {.name = "lifecycle", .run = test_lifecycle},
    {.name = "shutdown_pending", .run = test_shutdown_pending},
    {.name = "one_frame", .run = test_one_frame},
    {.name = "golden", .run = test_golden},
    {.name = "scissor", .run = test_scissor},
    {.name = "srgb", .run = test_srgb},
    {.name = "scale", .run = test_scale},
    {.name = "empty_callback", .run = test_empty_callback},
    {.name = "sampler", .run = test_sampler},
    {.name = "user_texture", .run = test_user_texture},
    {.name = "dense_update", .run = test_dense_update},
    {.name = "bump_bytes", .run = test_bump_bytes},
    {.name = "record_time", .run = test_record_time},
};

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2 || argc > 3)
    {
        fprintf(stderr, "usage: test_imgui_backend <case> [golden_output]\n");
        return 2;
    }
    const TestCase* selected = nullptr;
    for (const TestCase& test : test_cases)
        if (strcmp(test.name, argv[1]) == 0) selected = &test;
    if (!selected)
    {
        fprintf(stderr, "unknown case: %s\n", argv[1]);
        return 2;
    }
    const gpu::DeviceInit initialized = gpu::create_device({});
    if (initialized.error == gpu::Error::unsupported) return 77;
    if (initialized.error != gpu::Error::none) return 1;
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    const int result = selected->run(initialized.device, argc == 3 ? argv[2] : nullptr);
    ImGui::DestroyContext();
    gpu::wait_idle(initialized.device);
    gpu::destroy_device(initialized.device);
    printf("ImGui backend %s: %s\n", argv[1], result ? "failed" : "passed");
    return result;
}
