#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include "shader_code.h"

#include <stdio.h>
#include <stdlib.h>

namespace
{
constexpr uint32 size = 8;
constexpr uint64 pixel_bytes = size * size * 4;

// The triangle covers corners (0, 0), (2 * size, 0) and (0, 2 * size) in pixels, so a pixel center (x, y) has
// barycentrics (1 - (x + y) / (2 * size), x / (2 * size), y / (2 * size)). Its second copy has primitive ID 1.
uint32 count_pixel_errors(const uint8* pixels) noexcept
{
    uint32 errors = 0;
    for (uint32 y = 0; y < size; ++y)
        for (uint32 x = 0; x < size; ++x)
        {
            const float u = (float(x) + 0.5f) / float(2 * size);
            const float v = (float(y) + 0.5f) / float(2 * size);
            const float expected[4]{1.0f - u - v, u, v, 1.0f / 255.0f};
            const uint8* pixel = pixels + (y * size + x) * 4;
            for (uint32 channel = 0; channel < 4; ++channel)
            {
                const float difference = float(pixel[channel]) - expected[channel] * 255.0f;
                errors += difference > 1.0f || difference < -1.0f;
            }
        }
    return errors;
}
} // namespace

int main()
{
    const gpu::DeviceInit initialized = gpu::create_device({.allow_descriptor_buffer_fallback = true});
    if (initialized.error == gpu::Error::unsupported) return 77;
    if (initialized.error != gpu::Error::none) return 1;
    gpu::Device* device = initialized.device;
    gpu::Span<byte> vertex = read_shader(NOGRAPHICSAPI_BARYCENTRIC_VERTEX_SPV);
    gpu::Span<byte> fragment = read_shader(NOGRAPHICSAPI_BARYCENTRIC_FRAGMENT_SPV);
    if (!vertex.data || !fragment.data) return 1;
    gpu::PSO* pso = gpu::create_graphics_pso(device, {
        .vertex = {.code = {vertex.data, vertex.size}, .entry_point = "vertexMain"},
        .fragment = {.code = {fragment.data, fragment.size}, .entry_point = "fragmentMain"},
        .color_targets = {{.format = gpu::Format::rgba8_unorm}},
    });
    free(vertex.data);
    free(fragment.data);
    if (!pso) return 1;
    const gpu::TextureDesc target_desc{
        .extent = {.x = size, .y = size, .z = 1},
        .usage = gpu::TextureUsage::color_attachment | gpu::TextureUsage::transfer_source,
    };
    gpu::TextureHeap texture_heap = gpu::create_texture_heap(device, gpu::get_texture_size_align(device, target_desc).size);
    gpu::Texture* target = gpu::create_texture(device, target_desc, texture_heap, 0);
    gpu::RenderView* view = gpu::create_render_view(target);
    gpu::GpuHeap readback = gpu::create_gpu_heap(device, pixel_bytes, gpu::MemoryType::readback);
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    gpu::TimelinePoint completion{.semaphore = gpu::create_timeline_semaphore(device), .value = 1};
    if (!target || !view || !readback.owner || !pool || !completion.semaphore) return 1;

    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    gpu::initialize_texture(commands, target);
    const gpu::ColorAttachment color{.render_view = view, .load = gpu::LoadOp::clear};
    gpu::begin_render_pass(commands, {.colors = {&color, 1}});
    gpu::bind_pso(commands, pso);
    gpu::draw(commands, {}, 6);
    gpu::end_render_pass(commands);
    gpu::barrier(commands, gpu::Stage::color_output, gpu::Access::color_write, gpu::Stage::transfer, gpu::Access::transfer_read);
    gpu::copy_texture_to_memory(commands, target, {.gpu = readback.range.gpu, .size = pixel_bytes});
    gpu::barrier(commands, gpu::Stage::transfer, gpu::Access::transfer_write, gpu::Stage::host, gpu::Access::host_read);
    gpu::end_commands(commands);
    gpu::submit(device, {.commands = {commands}, .completion = completion});
    gpu::wait_timeline(completion);
    const uint32 errors = count_pixel_errors(readback.range.cpu);

    gpu::wait_idle(device);
    gpu::destroy_command_pool(pool);
    gpu::destroy_render_view(view);
    gpu::destroy_texture(target);
    gpu::destroy_texture_heap(texture_heap);
    gpu::destroy_gpu_heap(readback);
    gpu::destroy_timeline_semaphore(completion.semaphore);
    gpu::destroy_pso(pso);
    gpu::destroy_device(device);
    printf("Fragment barycentrics and primitive IDs: %u channel errors\n", errors);
    return errors ? 1 : 0;
}
