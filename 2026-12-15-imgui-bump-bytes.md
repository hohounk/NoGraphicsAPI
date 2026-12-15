---
plan-review:
  reviewers: [code-reality, conformance]
  missing: []
  kept: 2
  rejected: 0
  deferred: []
---

# ImGui backend BumpBytes Implementation Plan

> **For agentic workers:** Execution is tracked in bd (beads), not by checkbox state: convert this plan's tasks to a bd epic with child tasks (`bd create --parent`, `bd dep add` for ordering), then work it via `bd ready` / `bd update <id> --claim` / `bd close`. Every task goes through Execution Handoff step 6. A stale task gets a fresh `task-specifier` first. Every dispatched task then gets a fresh `implementer` (Agent tool). The checkbox (`- [ ]`) syntax below is for human readability.

**Goal:** Add `ImGui_ImplNoGraphicsAPI_BumpBytes`, an upper bound on the bump bytes of `UpdateTextures` and `RenderDrawData`, so that the backend is the one source of that size. torus-engine can then delete its copy of the private backend sizes (`kBackendVertexBytes`, `kBackendRootBytes`, `UploadBytes`, `TextureBytes` in `src/App/Overlay.cpp`), which can drift from the backend and abort torus on a backend assert.

**Rejected alternatives:**
- All-or-nothing refusal (both calls return `bool` and record nothing on a full bump): rejected by the owner. torus compiles the backend with `-UNDEBUG`, so it never writes through a null pointer, and AGENTS.md keeps documented preconditions as asserts.
- Partial refusal per texture or per root: a frame can draw half its UI, and a draw can use a texture whose upload was skipped.
- A `remaining()` query on `gpu::BumpAllocator`: that class is upstream code.
- One size function per call: torus needs only the sum.

**Architecture:** `BackendData` stores the device root alignment. One helper holds the upload rule of `UpdateTextures` (one upload of `UpdateRect`, or one per rect), and both `UpdateTextures` and `BumpBytes` call it. `BumpBytes` sums the staging bytes, the vertex and index bytes, and a worst-case root cost for each command without a callback. The allocation code of the two record calls does not change, and its asserts stay.

**Tech Stack:** C++20 (clang, libc++), NoGraphicsAPI (Vulkan), Dear ImGui v1.93.0-docking, CMake + Ninja + ctest.

**Spec:** `2026-12-15-imgui-bump-refusal-design.md` on the branch `plans` (worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans`), at eb7d362.

**Detail horizon:** The plan has one task, and it is specified at full depth. No task is tapered.

No `Suite:` is declared: the suite of this repository builds before it reports, and the task runs the ImGui backend tests itself. Self-Review item 7 (rehearsal) is skipped for that reason. Self-Review item 8 (lane trailers) is skipped: the main checkout holds no `projects.toml`.

**Branch:** the code lands on the fork topic `imgui-backend`, which exists (tip f844488). The epic branch is cut from it (Execution Handoff step 5, paragraph "A plan on a branch that exists"), and step 10 merges the epic branch back into `imgui-backend` by hand. After that, by the fork `CLAUDE.md` ("Rules"): merge `imgui-backend` into `integration` with `--no-ff` in the main checkout, run the Gate of the fork `CLAUDE.md`, then file the torus follow-up (see "After the epic").

## Global Constraints

- Every rule of `/home/hoho/katsepolygon/forks/NoGraphicsAPI/AGENTS.md` applies. In particular: no C++ standard-library headers or facilities, our own `uint64`/`uint32` types, no `auto` for locals, no lambdas, designated initializers with named fields, `Span`/`GpuRange` parameters by value, line length 160.
- The asserts of the backend on allocation results stay (`imgui_impl_nographicsapi.cpp`, `upload_rect` and `ImGui_ImplNoGraphicsAPI_RenderDrawData`).
- No change to an upstream line. Every changed line is in a file of the `imgui-backend` topic, or in its block `if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)` of `tests/CMakeLists.txt`. `CLAUDE.md` does not change.
- The bound is for a `gpu::BumpAllocator` constructed with `gpu::get_device_caps(device).root_alignment`. Call `BumpBytes` after `ImGui::Render` and before `UpdateTextures`.
- `BumpBytes` does not copy the early return of `RenderDrawData`.
- `dense_update` keeps its 144 and 96 bytes.

---

### Task 1: BumpBytes, its shared upload rule, its test and its docs

**Status:** specified
**Spec-base:** f8444889a4a4884ecafe6cd4d7fd07463b367712

**Deliverable:** `ImGui_ImplNoGraphicsAPI_BumpBytes` exists in the public header and the backend, shares the upload rule with `UpdateTextures`, is documented in `docs/imgui.md`, and the ctest `test_imgui_backend_bump_bytes` records frames with a bump of exactly its size.

**Acceptance criteria:**
- `ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData*)` is declared in `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` with `IMGUI_IMPL_API`, and returns `uint64`.
- It returns, for draw data after `ImGui::Render`: the sum over textures in `WantCreate` of `step(Width * Height * 4)`; over textures in `WantUpdates`, `step(UpdateRect.w * UpdateRect.h * 4)` when the upload rule picks `UpdateRect`, else the sum of `step(w * h * 4)` over the rects; when `TotalVtxCount > 0`, `step(TotalVtxCount * sizeof(ImGuiNgaVertex)) + step(TotalIdxCount * sizeof(ImDrawIdx))`; and, for each command without `UserCallback`, `root_alignment - 16 + step(sizeof(ImGuiNgaRoot))`. `step` rounds up to `gpu::BumpAllocator::alignment`.
- `UpdateTextures` and `BumpBytes` call one function for the upload rule. The three allocation asserts are unchanged.
- ctest `test_imgui_backend_bump_bytes` passes in a build with asserts on, and every other `test_imgui_backend_*` ctest still passes.
- A mutant that drops the 16-byte step of each rect makes the case abort with "the bump allocator has no room for the texture bytes". A mutant that drops the root padding term makes it abort with "the bump allocator has no room for a root".
- `docs/imgui.md`, section "Bump allocator budget", names `ImGui_ImplNoGraphicsAPI_BumpBytes`, when to call it, and the root alignment of the bump.

**Files:**
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`
- Modify: `utility/src/imgui_impl_nographicsapi.cpp`
- Modify: `docs/imgui.md`
- Test: `tests/imgui_backend_test.cpp`
- Test: `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `gpu::get_device_caps(const Device*)` and `DeviceCaps::root_alignment` (`uint64`) (source: existing, `include/NoGraphicsAPI/NoGraphicsAPI.hpp`).
- Consumes: `gpu::BumpAllocator::alignment` (`static constexpr uint64 = 16`) (source: existing, `utility/include/NoGraphicsAPIUtility/bump_allocator.hpp`).
- Consumes: `ImGuiNgaVertex` (20 bytes) and `ImGuiNgaRoot` (40 bytes) (source: existing, `utility/src/imgui_impl_nographicsapi_shared.h`).
- Consumes, in the test: `begin_case`, `new_frame`, `submit_and_wait`, `request_painted_update`, `empty_callback`, `destroy_render_target`, `destroy_fixture`, `clear_color`, `check` (source: existing, `tests/imgui_backend_test.cpp`).
- Produces: `IMGUI_IMPL_API uint64 ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData* data);`

**Assumptions:**
- A1: The device of this host reports `root_alignment` 64 (`src/NoGraphicsAPI.cpp`, the `.root_alignment =` line of the device caps: `minUniformBufferOffsetAlignment` when the native descriptor heap is used; `vulkaninfo` shows 0x40 and `VK_EXT_descriptor_heap` on the RTX 3090). With 16, the padding term is 0, and the root mutant of Step 6 survives. Then report it, do not change the test.
- A2: ImGui hides the fallback window when nothing writes to it (`imgui.cpp`, `IsFallbackWindow && WriteAccessed == false`), so a frame with no widget and no draw-list call has no command list, and its bound holds only staging bytes.
- A3: `ImTextureData::Create` zeroes the pixels (`imgui_draw.cpp`, `memset(Pixels, 0, ...)`).
- A4: Each `AddImage` with a texture other than the one of the command before starts a new `ImDrawCmd`, and `RenderDrawData` opens a new root for it, because the texture changes. A callback command opens no root, so the sampler callback adds no slack to the bound.
- A5: The build of Step 2 has no `CMAKE_BUILD_TYPE`, so `assert` is active in the backend.

- [ ] **Step 1: Configure a build of the epic worktree**

Run from the epic working root. The imgui source of `imgui-backend`'s `build-dev` avoids a fetch from GitHub.

```bash
mkdir -p build-bump && cmake -S . -B build-bump -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend/build-dev/_deps/imgui-src > build-bump/cfg.log 2>&1; echo "cfg=$?"
```

Expected: `cfg=0`. `/build*/` in `.gitignore` keeps `build-bump/` out of git.

- [ ] **Step 2: Write the failing test**

In `tests/imgui_backend_test.cpp`, insert this function after `test_dense_update` (it ends with `return failures ? 1 : 0;` and `}` before `struct TestCase`):

```cpp
// Each frame records UpdateTextures and RenderDrawData with bumps of exactly ImGui_ImplNoGraphicsAPI_BumpBytes bytes, so a bound that is
// too small fails a bump assert of the backend. Frame 0 creates the font atlas and two 64x64 textures, and frame 1 updates them, one
// dense and one sparse. Neither frame draws, so its bound holds only staging bytes and has no root slack. Frames 2 and 3 draw eight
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
            request_painted_update(&textures[0], {{.x = 8, .y = 8, .w = 3, .h = 3}, {.x = 11, .y = 8, .w = 3, .h = 3}, {.x = 8, .y = 11, .w = 3, .h = 3},
                                                  {.x = 11, .y = 11, .w = 3, .h = 3}}, yellow);
            request_painted_update(&textures[1], {{.x = 0, .y = 0, .w = 3, .h = 3}, {.x = 61, .y = 61, .w = 3, .h = 3}}, cyan);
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
```

`part_bytes` is `bytes + root_alignment` rounded up to a multiple of `root_alignment`, so part `k` starts at a multiple of the root alignment plus `offset`, and no two parts overlap. Part 0 stays free for the `UpdateTextures` bump, which takes nothing in frame 2. The staging heap holds 4 MiB, and frame 2 needs about 5 parts of a few KiB. Frames 0 and 1 have no command list, so their `RenderDrawData` records nothing, but the case calls it anyway: the bound covers both calls.

In the same file, add the case to `test_cases`, after the `dense_update` line:

```cpp
    {.name = "dense_update", .run = test_dense_update},
    {.name = "bump_bytes", .run = test_bump_bytes},
```

In `tests/CMakeLists.txt`, in the block `if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)`, add `bump_bytes` to the `foreach` list:

```cmake
    foreach(imgui_case IN ITEMS init lifecycle shutdown_pending one_frame golden scissor srgb scale empty_callback sampler user_texture dense_update bump_bytes record_time)
```

- [ ] **Step 3: Run the build to verify it fails**

```bash
cmake --build build-bump --target test_imgui_backend > build-bump/build.log 2>&1; echo "build=$?"; command grep -m1 -o "undeclared identifier 'ImGui_ImplNoGraphicsAPI_BumpBytes'" build-bump/build.log
```

Before Step 4: `build=1`, and grep prints `undeclared identifier 'ImGui_ImplNoGraphicsAPI_BumpBytes'`. After Step 4: `build=0`, and grep prints nothing.

- [ ] **Step 4: Write the implementation**

In `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`, insert before the comment block of `ImGui_ImplNoGraphicsAPI_UpdateTextures` (the line `// Record outside a render pass, before RenderDrawData. ...`):

```cpp
// An upper bound on the bytes that UpdateTextures and RenderDrawData together take from a bump made with DeviceCaps::root_alignment.
// Call it after ImGui::Render and before UpdateTextures, which changes the texture statuses that it reads.
IMGUI_IMPL_API uint64 ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData* data);

```

In `utility/src/imgui_impl_nographicsapi.cpp`:

(a) In `struct BackendData`, after `uint32 sampler = 0; ...`, add the field:

```cpp
    uint64 root_alignment = 0; // DeviceCaps::root_alignment of the device.
```

and in `ImGui_ImplNoGraphicsAPI_Init`, in the designated initializer of `BackendData`, after `.srgb = gpu::get_texture_format_info(info->colorFormat).srgb,`, add:

```cpp
        .root_alignment = gpu::get_device_caps(info->device).root_alignment,
```

`reset` stays the last field and keeps its default, so the designated order stays valid.

(b) In the anonymous namespace, after `release_texture` and before the comment of `upload_rect`, add:

```cpp
// byte_size rounded up to the 16-byte step of each bump allocation.
uint64 bump_step(uint64 byte_size) noexcept
{
    return (byte_size + gpu::BumpAllocator::alignment - 1) & ~(gpu::BumpAllocator::alignment - 1);
}

// The upload rule of a texture update: one upload of UpdateRect, the bounding box, when the sum of the rect areas is at least half of
// its area, and one upload per rect otherwise.
bool uploads_update_rect(const ImTextureData& texture) noexcept
{
    uint64 rect_texels = 0;
    for (const ImTextureRect& rect : texture.Updates) rect_texels += uint64(rect.w) * rect.h;
    return rect_texels && uint64(texture.UpdateRect.w) * texture.UpdateRect.h <= 2 * rect_texels;
}
```

(c) In `ImGui_ImplNoGraphicsAPI_UpdateTextures`, replace these lines of the `WantUpdates` branch:

```cpp
            // One upload of UpdateRect, the bounding box, replaces one per rect when the sum of the rect areas is at least half of its area.
            uint64 rect_texels = 0;
            for (const ImTextureRect& rect : texture->Updates) rect_texels += uint64(rect.w) * rect.h;
            if (rect_texels && uint64(texture->UpdateRect.w) * texture->UpdateRect.h <= 2 * rect_texels)
                upload_rect(commands, bump, destination, texture, texture->UpdateRect);
```

with:

```cpp
            if (uploads_update_rect(*texture))
                upload_rect(commands, bump, destination, texture, texture->UpdateRect);
```

The `else` line after it stays.

(d) Insert this function after `ImGui_ImplNoGraphicsAPI_RemoveTexture` and before `ImGui_ImplNoGraphicsAPI_UpdateTextures`:

```cpp
uint64 ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData* draw_data)
{
    const BackendData* data = static_cast<const BackendData*>(ImGui::GetIO().BackendRendererUserData);
    assert(data && draw_data && "call ImGui_ImplNoGraphicsAPI_Init first");
    uint64 bytes = 0;
    if (draw_data->Textures)
        for (const ImTextureData* texture : *draw_data->Textures)
        {
            if (texture->Status == ImTextureStatus_WantCreate)
                bytes += bump_step(uint64(texture->Width) * uint64(texture->Height) * 4);
            else if (texture->Status == ImTextureStatus_WantUpdates && uploads_update_rect(*texture))
                bytes += bump_step(uint64(texture->UpdateRect.w) * texture->UpdateRect.h * 4);
            else if (texture->Status == ImTextureStatus_WantUpdates)
                for (const ImTextureRect& rect : texture->Updates) bytes += bump_step(uint64(rect.w) * rect.h * 4);
        }
    if (draw_data->TotalVtxCount > 0)
        bytes += bump_step(uint64(draw_data->TotalVtxCount) * sizeof(ImGuiNgaVertex)) + bump_step(uint64(draw_data->TotalIdxCount) * sizeof(ImDrawIdx));
    // A root starts only at a command without a callback. Each root takes at most its padding to the root alignment and its 16-byte step.
    const uint64 root_bytes = data->root_alignment - gpu::BumpAllocator::alignment + bump_step(sizeof(ImGuiNgaRoot));
    for (const ImDrawList* list : draw_data->CmdLists)
        for (const ImDrawCmd& command : list->CmdBuffer)
            if (!command.UserCallback) bytes += root_bytes;
    return bytes;
}
```

- [ ] **Step 5: Run the tests to verify they pass**

```bash
cmake --build build-bump --target test_imgui_backend > build-bump/build.log 2>&1; echo "build=$?"
ctest --test-dir build-bump -R '^test_imgui_backend_' --timeout 120 --output-on-failure > build-bump/ctest.log 2>&1; echo "ctest=$?"
command grep -E 'tests passed|Failed|\*\*\*|Not Run' build-bump/ctest.log
command grep -Ec 'Test +#[0-9]+: test_imgui_backend_bump_bytes \.+ +Passed' build-bump/ctest.log
```

Before Step 4: `build=1`, and no ctest runs the new case. After Step 4: `build=0`, `ctest=0`, `100% tests passed, 0 tests failed out of 14`, and the last count prints `1`. `test_imgui_backend_record_time` is a timing case. When it is the only failure, run ctest again and record it in the bd task notes.

- [ ] **Step 6: Prove the test catches a bound that is too small**

Give each Bash call a 600000 ms timeout. Each must print `KILLED` on its first line.

```bash
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run 'cmake --build build-bump --target test_imgui_backend > /dev/null 2>&1 && ctest --test-dir build-bump -R "^test_imgui_backend_bump_bytes$" --output-on-failure' \
    --expect 'the bump allocator has no room for the texture bytes' \
    --edit utility/src/imgui_impl_nographicsapi.cpp \
    'for (const ImTextureRect& rect : texture->Updates) bytes += bump_step(uint64(rect.w) * rect.h * 4);' \
    'for (const ImTextureRect& rect : texture->Updates) bytes += uint64(rect.w) * rect.h * 4;'
```

```bash
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run 'cmake --build build-bump --target test_imgui_backend > /dev/null 2>&1 && ctest --test-dir build-bump -R "^test_imgui_backend_bump_bytes$" --output-on-failure' \
    --expect 'the bump allocator has no room for a root' \
    --edit utility/src/imgui_impl_nographicsapi.cpp \
    'const uint64 root_bytes = data->root_alignment - gpu::BumpAllocator::alignment + bump_step(sizeof(ImGuiNgaRoot));' \
    'const uint64 root_bytes = bump_step(sizeof(ImGuiNgaRoot));'
```

The first mutant takes 72 bytes for the two sparse rects of frame 1, where the backend takes 96. The second takes 48 bytes for each root, where the backend takes 64 after the first root. `SURVIVED` or `WRONG REASON` is a finding: report it, do not weaken the mutant. After both calls, rebuild once so that `build-bump` holds the unmutated code: `cmake --build build-bump --target test_imgui_backend > /dev/null 2>&1; echo "build=$?"`, expected `build=0`.

- [ ] **Step 7: Document BumpBytes**

In `docs/imgui.md`, section "Bump allocator budget", insert this line directly before the line
`An allocation that does not fit is a programmer error, and the backend asserts.`, which stays:

```markdown
Call `ImGui_ImplNoGraphicsAPI_BumpBytes` after `ImGui::Render` and before `UpdateTextures` for an upper bound on the bytes of both calls from this bump.
```

- [ ] **Step 8: Commit**

```bash
git add utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h utility/src/imgui_impl_nographicsapi.cpp docs/imgui.md tests/imgui_backend_test.cpp tests/CMakeLists.txt
git commit -m "feat(imgui): ImGui_ImplNoGraphicsAPI_BumpBytes bounds the bump bytes of a frame (nga-col.68)

A caller sized the bump with its own copy of the private vertex and root
sizes and of the upload rule, which can drift from the backend. BumpBytes
is the one source now. UpdateTextures and BumpBytes share the upload rule.
The case bump_bytes records frames with a bump of exactly that size, so a
bound that is too small fails a backend assert.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97T2DZ84fG94ixb198H"
```

## After the epic

These steps follow Execution Handoff step 10, in the execution session:

1. In the main checkout (`/home/hoho/katsepolygon/forks/NoGraphicsAPI`, on `integration`): `git merge --no-ff imgui-backend`, with the message `merge: imgui-backend into integration again: ImGui_ImplNoGraphicsAPI_BumpBytes (nga-col.68)`.
2. Run the branch check and the Gate of the fork `CLAUDE.md`, in a session with `WAYLAND_DISPLAY`. A failure blocks the next step.
3. File the torus follow-up in the torus-engine bd under torus-fqx (`bd-file --repo /home/hoho/katsepolygon/torus-engine`): bump `TORUS_NGA_TAG` to the new `integration` SHA (runbook section Dependencies). Make `OverlayBumpBytes` call `ImGui_ImplNoGraphicsAPI_BumpBytes`, or replace it. Delete `kBackendVertexBytes`, `kBackendRootBytes`, `UploadBytes` and `TextureBytes`. Delete `tests/Unit/App/OverlayBumpTests.cpp`, or move its cases to the GPU overlay tests, because `BumpBytes` needs an initialized backend. Update the declaration of `OverlayBumpBytes` in `src/App/Overlay.hpp`. `Overlay::Record` keeps its reserve-and-WARN logic.
4. Close torus-fqx.344 with a note: its criterion 2 moved to the follow-up.
5. Ask the owner before any `git push`.
