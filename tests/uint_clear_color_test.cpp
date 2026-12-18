#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <stdio.h>

using namespace gpu;

namespace
{
constexpr uint32 width = 16;
constexpr uint32 height = 16;
constexpr uint32 pixel_count = width * height;
constexpr uint64 r32_bytes = uint64(pixel_count) * 4;
constexpr uint64 rgba32_bytes = uint64(pixel_count) * 16;
constexpr uint64 rgba8_bytes = uint64(pixel_count) * 4;

constexpr uint64 align_up(uint64 value, uint64 align) noexcept
{
    return (value + align - 1) & ~(align - 1);
}

bool check_r32(const byte* data, uint32 expected, const char* label) noexcept
{
    const uint32* pixels = reinterpret_cast<const uint32*>(data);
    for (uint32 pixel = 0; pixel < pixel_count; ++pixel)
    {
        if (pixels[pixel] != expected)
        {
            fprintf(stderr, "%s: pixel %u got 0x%08X, expected 0x%08X.\n", label, pixel, pixels[pixel], expected);
            return false;
        }
    }
    return true;
}

bool check_rgba32(const byte* data, uint32x4 expected, const char* label) noexcept
{
    const uint32* pixels = reinterpret_cast<const uint32*>(data);
    for (uint32 pixel = 0; pixel < pixel_count; ++pixel)
    {
        const uint32* value = pixels + pixel * 4;
        if (value[0] != expected.x || value[1] != expected.y || value[2] != expected.z || value[3] != expected.w)
        {
            fprintf(stderr, "%s: pixel %u got (0x%08X, 0x%08X, 0x%08X, 0x%08X), expected (0x%08X, 0x%08X, 0x%08X, 0x%08X).\n",
                    label, pixel, value[0], value[1], value[2], value[3], expected.x, expected.y, expected.z, expected.w);
            return false;
        }
    }
    return true;
}

bool check_rgba8(const byte* data, uint8 r, uint8 g, uint8 b, uint8 a, const char* label) noexcept
{
    for (uint32 pixel = 0; pixel < pixel_count; ++pixel)
    {
        const byte* value = data + pixel * 4;
        if (value[0] != r || value[1] != g || value[2] != b || value[3] != a)
        {
            fprintf(stderr, "%s: pixel %u got (%u, %u, %u, %u), expected (%u, %u, %u, %u).\n",
                    label, pixel, value[0], value[1], value[2], value[3], r, g, b, a);
            return false;
        }
    }
    return true;
}
}

int main()
{
    const DeviceInit initialized = create_device({.timestamp_query_count = 0});
    if (initialized.error == Error::unsupported) return 77;
    if (initialized.error != Error::none) return 1;
    Device* device = initialized.device;

    const TextureUsage usage = TextureUsage::color_attachment | TextureUsage::transfer_source;
    const TextureDesc r32_desc{.extent = {.x = width, .y = height, .z = 1}, .format = Format::r32_uint, .usage = usage};
    const TextureDesc rgba32_desc{.extent = {.x = width, .y = height, .z = 1}, .format = Format::rgba32_uint, .usage = usage};
    const TextureDesc rgba8_desc{.extent = {.x = width, .y = height, .z = 1}, .format = Format::rgba8_unorm, .usage = usage};

    const SizeAlign r32_sa = get_texture_size_align(device, r32_desc);
    const SizeAlign rgba32_sa = get_texture_size_align(device, rgba32_desc);
    const SizeAlign rgba8_sa = get_texture_size_align(device, rgba8_desc);
    const uint64 r32_offset = 0;
    const uint64 rgba32_offset = align_up(r32_offset + r32_sa.size, rgba32_sa.align);
    const uint64 rgba8_offset = align_up(rgba32_offset + rgba32_sa.size, rgba8_sa.align);
    const TextureHeap heap = create_texture_heap(device, rgba8_offset + rgba8_sa.size);

    Texture* r32_texture = create_texture(device, r32_desc, heap, r32_offset);
    Texture* rgba32_texture = create_texture(device, rgba32_desc, heap, rgba32_offset);
    Texture* rgba8_texture = create_texture(device, rgba8_desc, heap, rgba8_offset);
    RenderView* r32_view = create_render_view(r32_texture);
    RenderView* rgba32_view = create_render_view(rgba32_texture);
    RenderView* rgba8_view = create_render_view(rgba8_texture);

    const uint64 off_r32_qnan = 0;
    const uint64 off_r32_snan = off_r32_qnan + r32_bytes;
    const uint64 off_r32_small = off_r32_snan + r32_bytes;
    const uint64 off_r32_default = off_r32_small + r32_bytes;
    const uint64 off_rgba32_pattern = off_r32_default + r32_bytes;
    const uint64 off_rgba32_default = off_rgba32_pattern + rgba32_bytes;
    const uint64 off_rgba8 = off_rgba32_default + rgba32_bytes;
    const GpuHeap readback = create_gpu_heap(device, off_rgba8 + rgba8_bytes, MemoryType::readback);

    CommandPool* pool = create_command_pool(device);
    TimelinePoint completion{.semaphore = create_timeline_semaphore(device)};
    CommandBuffer* commands = begin_commands(pool);

    initialize_texture(commands, r32_texture);
    initialize_texture(commands, rgba32_texture);
    initialize_texture(commands, rgba8_texture);

    const uint32x4 r32_cases[4]{
        {.x = 0xFFFFFFFFu},
        {.x = 0x7F800001u},
        {.x = 7u},
        {},
    };
    const uint64 r32_offsets[4]{off_r32_qnan, off_r32_snan, off_r32_small, off_r32_default};
    for (uint32 index = 0; index < 4; ++index)
    {
        if (index > 0) barrier(commands, Stage::transfer, Access::none, Stage::color_output, Access::color_write);
        ColorAttachment attachment{.render_view = r32_view, .load = LoadOp::clear};
        if (index < 3) attachment.clear_uint = r32_cases[index];
        else attachment.clear = {.x = 1.0f, .y = 1.0f, .z = 1.0f};
        begin_render_pass(commands, {.colors = {&attachment, 1}});
        end_render_pass(commands);
        barrier(commands, Stage::color_output, Access::color_write, Stage::transfer, Access::transfer_read);
        copy_texture_to_memory(commands, r32_texture, {.gpu = readback.range.gpu + r32_offsets[index], .size = r32_bytes});
    }

    const uint32x4 rgba32_expected{.x = 0xFFFFFFFFu, .y = 0x7F800001u, .z = 0x80000000u, .w = 42u};
    begin_render_pass(commands, {
        .colors = {
            {.render_view = rgba32_view, .load = LoadOp::clear, .clear_uint = rgba32_expected},
            {.render_view = rgba8_view, .load = LoadOp::clear, .clear = {.x = 1.0f}, .clear_uint = {.y = 255u, .z = 255u}},
        },
    });
    end_render_pass(commands);
    barrier(commands, Stage::color_output, Access::color_write, Stage::transfer, Access::transfer_read);
    copy_texture_to_memory(commands, rgba32_texture, {.gpu = readback.range.gpu + off_rgba32_pattern, .size = rgba32_bytes});
    copy_texture_to_memory(commands, rgba8_texture, {.gpu = readback.range.gpu + off_rgba8, .size = rgba8_bytes});

    barrier(commands, Stage::transfer, Access::none, Stage::color_output, Access::color_write);
    begin_render_pass(commands, {.colors = {{.render_view = rgba32_view, .load = LoadOp::clear}}});
    end_render_pass(commands);
    barrier(commands, Stage::color_output, Access::color_write, Stage::transfer, Access::transfer_read);
    copy_texture_to_memory(commands, rgba32_texture, {.gpu = readback.range.gpu + off_rgba32_default, .size = rgba32_bytes});

    barrier(commands, Stage::transfer, Access::transfer_write, Stage::host, Access::host_read);
    end_commands(commands);
    submit(device, {.commands = {commands}, .completion = {.semaphore = completion.semaphore, .value = ++completion.value}});
    wait_timeline(completion);

    bool valid = true;
    valid = check_r32(readback.range.cpu + off_r32_qnan, 0xFFFFFFFFu, "r32_uint 0xFFFFFFFF") && valid;
    valid = check_r32(readback.range.cpu + off_r32_snan, 0x7F800001u, "r32_uint 0x7F800001") && valid;
    valid = check_r32(readback.range.cpu + off_r32_small, 7u, "r32_uint 7") && valid;
    valid = check_r32(readback.range.cpu + off_r32_default, 0u, "r32_uint default") && valid;
    valid = check_rgba32(readback.range.cpu + off_rgba32_pattern, rgba32_expected, "rgba32_uint pattern") && valid;
    valid = check_rgba32(readback.range.cpu + off_rgba32_default, {}, "rgba32_uint default") && valid;
    valid = check_rgba8(readback.range.cpu + off_rgba8, 255, 0, 0, 255, "rgba8_unorm float clear") && valid;

    wait_idle(device);
    destroy_command_pool(pool);
    destroy_render_view(rgba8_view);
    destroy_render_view(rgba32_view);
    destroy_render_view(r32_view);
    destroy_texture(rgba8_texture);
    destroy_texture(rgba32_texture);
    destroy_texture(r32_texture);
    destroy_texture_heap(heap);
    destroy_gpu_heap(readback);
    destroy_timeline_semaphore(completion.semaphore);
    destroy_device(device);

    printf("Unsigned integer color attachment clears: %s\n", valid ? "passed" : "failed");
    return valid ? 0 : 1;
}
