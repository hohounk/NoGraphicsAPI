# ImGui Backend Follow-ups Implementation Plan

> **For agentic workers:** Execution is tracked in bd (beads), not by checkbox state. The batch epic is `nga-col.26`. Each task below is one bead that nga-col.26 tracks, and each bead gets bd child tasks (`bd create --parent <bead>`). Work them with `bd update <id> --claim` and `bd close`. The checkbox (`- [ ]`) syntax below is for human readability.

**Goal:** Finish the gaps that the nga-col.16 review left in the Dear ImGui backend, so torus-engine and later consumers can draw pixel art unfiltered, show their own GPU textures, trust one Slang flag source, and get sRGB detection and atlas uploads that do not need a hand-kept list.

**Rejected alternatives:**
- A core topic for `TextureFormatInfo::srgb`: the owner chose to keep the commit on `imgui-backend` (2026-10-28).
- A second sampler slot read by the shader through a constant index per PSO: it doubles the PSO. A root field switches the sampler for each draw.
- Compiling the backend shader in CMake through `NoGraphicsAPI_compile_slang`: the owner rejected it. Consumers must build with no `slangc`, so the SPIR-V stays embedded.
- A change to core `draw_indexed` that skips an unchanged root or index binding: out of scope for this topic (owner, 2026-10-28). nga-col.25 records the reason and the numbers.

**Architecture:** All five changes edit `utility/src/imgui_impl_nographicsapi.cpp`, so they run in sequence on the topic branch `imgui-backend`. The sampler heap grows to two entries and `ImGuiNgaRoot` gets a sampler index. The slot table of the backend gets caller-owned entries. The Slang flags move to one checked-in file that CMake and the generator both read.

**Tech Stack:** C++20, Vulkan 1.4 through NoGraphicsAPI, Slang 2026.18.3 and SPIRV-Tools, Dear ImGui v1.93.0-docking (`b916186`), CMake and CTest, Python 3 (`unittest`) for the generator test.

**Spec:** the section "Spec" below. The owner approved the design in session nga-col.16-exec on 2026-10-28 (handoff on bead `nga-col.26`).

**Detail horizon:** Task 1 carries full TDD depth. Tasks 2 to 5 are tapered to their frozen contracts and get specified in this file, in a separate commit, immediately before their work starts.

No `Suite:` is declared. The suite needs a GPU and three CMake configurations. Each task builds and runs the tests it names in the build directory `build-dev` of the topic worktree. The Gate from the fork `CLAUDE.md` runs after each task. Self-Review item 7 (rehearsal) is skipped for that reason.

## Global Constraints

- Code rules: `AGENTS.md` of the topic worktree. No standard-library headers except `<initializer_list>`, no lambdas, no exceptions, designated initializers, `Span` by value, 160-column lines.
- Commit on `imgui-backend` only, in `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend`. Do not merge into `presentation-imgui` or `integration`. Do not push.
- Read every anchor in the topic worktree, not in the main checkout (nga-col.15).
- The Gate of the fork `CLAUDE.md` runs after each task. The Release line names `test_debug_utils`, which this topic does not have: build and run `test_startup_failures` only there, and say so in the bead note.
- An offline Gate adds `-DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src` (a checkout of `b916186`).
- After a shader change, run `tools/write_imgui_spirv.py` and commit the header with the shader.

## Spec

1. **sRGB flag (nga-col.24).** `gpu::TextureFormatInfo` gets `bool srgb = false` after `stencil`. `get_texture_format_info` sets it for every `Format` whose name ends in `_srgb`: `r8_srgb`, `rg8_srgb`, `rgba8_srgb`, `bgra8_srgb`, `astc_4x4_srgb`, `bc3_srgb`, `bc7_srgb`. The struct stays 16 bytes. The backend sets `BackendData::srgb` from `get_texture_format_info(info->colorFormat).srgb`. `docs/imgui.md` names the rule, not the list of four.
2. **Sampler callbacks (nga-col.20).** The sampler descriptor heap has 2 entries: 0 linear, 1 nearest, both clamp to edge. `ImGuiNgaRoot` gets `uint32 sampler` after `srgb`, and the fragment shader samples with `gpu_sampler(root.sampler)`. The root grows from 32 to 40 bytes (36 plus padding to the 8-byte pointer alignment). Init sets `DrawCallback_SetSamplerLinear` and `DrawCallback_SetSamplerNearest` of the platform IO to two empty backend functions, and Shutdown clears them. `RenderDrawData` recognizes both by address and never calls them. Each one sets the sampler of the draws that follow it. `DrawCallback_ResetRenderState` and the start of each `RenderDrawData` select linear. A new root starts when the texture, the vertex pointer or the sampler changes.
3. **User GPU textures (nga-col.19).** `ImTextureID ImGui_ImplNoGraphicsAPI_AddTexture(gpu::Texture* texture)` writes a sampled descriptor of the caller texture into a free slot of the slot table and returns the slot. `void ImGui_ImplNoGraphicsAPI_RemoveTexture(ImTextureID id)` frees that slot. The caller keeps ownership: the slot is marked as external, `release_texture` asserts that it never sees an external slot, and Shutdown destroys no external texture. The caller creates the texture with `TextureUsage::sampled`, makes it readable by the fragment stage before `RenderDrawData`, and calls `RemoveTexture` only after no frame in flight uses the id. Added textures count toward `maxTextures`.
4. **One Slang flag source (nga-col.21).** A checked-in file `examples/NoGraphicsAPI_slang_flags.txt` holds three lines: the flags common to every target, the SPIR-V target flags of `slangc`, and the flags of `spirv-val`. `NoGraphicsAPI_compile_slang` reads it at configure time and lists it as a dependency of each compile. `tools/write_imgui_spirv.py` reads the same file. A Python `unittest` drives `main(["--check"])` with an injected `subprocess.run`: one case where the compile output differs from the header (exit 1), one where the module has a bad magic number (the magic check fails), one where the version differs (exit 77), and one that asserts that the `slangc` and `spirv-val` command lines hold every flag of the file. It needs no compiler, and CTest runs it as `test_imgui_spirv_check`.
5. **Efficiency (nga-col.25).** A test case `record_time` builds the ImGui demo window and reports the mean CPU time of `RenderDrawData` over 1000 frames. It runs once before and once after the change. `UpdateTextures` uploads `ImTextureData::UpdateRect` as one rect when its area is at most 2 times the sum of the areas of `Updates`, and each rect of `Updates` otherwise. Core `draw_indexed` does not change. The bead records that decision and the numbers.

---

### Task 1: sRGB flag in TextureFormatInfo (nga-col.24)

**Status:** specified
**Spec-base:** 9c52dc0eb1b031fa91c353a130a3d5b4e35e4138

**Deliverable:** `TextureFormatInfo::srgb` exists, is set for every `_srgb` format, and the ImGui backend reads it instead of a list of four formats.

**Acceptance criteria:**
- A compile-time check in `tests/api_test.cpp` loops over every `Format` and fails when `srgb` differs from "the name ends in `_srgb`".
- `test_imgui_backend_srgb` and `test_api` pass.
- `ImGui_ImplNoGraphicsAPI_Init` names no `_srgb` format.

**Files:**
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (`struct TextureFormatInfo`, `get_texture_format_info`)
- Modify: `utility/src/imgui_impl_nographicsapi.cpp` (`ImGui_ImplNoGraphicsAPI_Init`)
- Modify: `docs/imgui.md` (section "sRGB targets")
- Test: `tests/api_test.cpp` (`texture_formats`, `valid_texture_formats`, the `TextureFormatInfo` layout assert)

**Interfaces:**
- Consumes: `gpu::get_texture_format_info(Format) -> TextureFormatInfo` (existing).
- Produces: `bool TextureFormatInfo::srgb`, at offset 14.

**Assumptions:**
- A1: `texture_formats` in `tests/api_test.cpp` lists every format in enum order, and a static_assert checks that order (observed at 9c52dc0).

- [ ] **Step 1: Write the failing test.** In `tests/api_test.cpp`, add a name table beside `texture_formats` and a constexpr check:

```cpp
constexpr const char* texture_format_names[] = {
    "r8_srgb", "rg8_srgb", "rgba8_srgb", "bgra8_srgb", "rgba4_unorm", "r5g5b5a1_unorm", "r5g6b5_unorm", "r8_unorm", "rg8_unorm", "rgba8_unorm",
    "bgra8_unorm", "r16_unorm", "rg16_unorm", "rgba16_unorm", "r8_uint", "rg8_uint", "rgba8_uint", "bgra8_uint", "r16_uint", "rg16_uint",
    "rgba16_uint", "r32_uint", "rg32_uint", "rgba32_uint", "r16_float", "rg16_float", "rgba16_float", "r32_float", "rg32_float", "rgba32_float",
    "rgb10a2_unorm", "rg11b10_float", "d16_unorm", "d24_unorm_s8_uint", "d32_float", "s8_uint", "d32_float_s8_uint", "eac_rg", "astc_4x4_srgb",
    "astc_4x4_unorm", "bc3_srgb", "bc3_unorm", "bc5_rg", "bc6h_ufloat", "bc6h_sfloat", "bc7_srgb", "bc7_unorm",
};
static_assert(sizeof(texture_format_names) / sizeof(texture_format_names[0]) == texture_format_count);

constexpr bool ends_with_srgb(const char* name) noexcept
{
    size_t length = 0;
    while (name[length]) ++length;
    return length >= 5 && name[length - 5] == '_' && name[length - 4] == 's' && name[length - 3] == 'r' && name[length - 2] == 'g' && name[length - 1] == 'b';
}

constexpr bool srgb_matches_format_names() noexcept
{
    for (size_t index = 0; index < texture_format_count; ++index)
        if (gpu::get_texture_format_info(texture_formats[index]).srgb != ends_with_srgb(texture_format_names[index])) return false;
    return true;
}
static_assert(srgb_matches_format_names());
```

Extend the layout assert with `offsetof(gpu::TextureFormatInfo, srgb) == 14`.

- [ ] **Step 2: Run it to see it fail.** `cmake --build build-dev --target test_api`. Expected: a compile error, `no member named 'srgb'`.

- [ ] **Step 3: Implement.** Add `bool srgb = false;` after `stencil` in `TextureFormatInfo`. In each `return` of `get_texture_format_info` whose case list holds an `_srgb` format, add `.srgb = format == Format::r8_srgb` (and so on for that case list). The 4x4 block case gets `.srgb = format == Format::astc_4x4_srgb || format == Format::bc3_srgb || format == Format::bc7_srgb`.

- [ ] **Step 4: Run it to see it pass.** `cmake --build build-dev --target test_api && ctest --test-dir build-dev -R '^test_api$'`. Expected: build succeeds, test passes.

- [ ] **Step 5: Switch the backend.** In `ImGui_ImplNoGraphicsAPI_Init`, replace the four comparisons with `.srgb = gpu::get_texture_format_info(info->colorFormat).srgb,`. Update the section "sRGB targets" of `docs/imgui.md`: an `_srgb` color format gets the conversion. Run `cmake --build build-dev && ctest --test-dir build-dev -R '^test_imgui_backend'`. Expected: all pass.

- [ ] **Step 6: Commit.** `feat(core): add srgb to TextureFormatInfo, read it in the ImGui backend (nga-col.24)`.

### Task 2: Sampler callbacks (nga-col.20)

**Status:** specified
**Spec-base:** 169b0dd

**Deliverable:** The backend supports `DrawCallback_SetSamplerLinear` and `DrawCallback_SetSamplerNearest`.

**Acceptance criteria:**
- Init sets both callbacks, and Shutdown sets both to `nullptr`.
- A test draws a 4x4 texture enlarged under the nearest callback and under the linear callback. The nearest image holds only the 4 texel colors along a row, the linear image holds a blended pixel between two texels.
- A `DrawCallback_ResetRenderState` after the nearest callback brings back linear sampling.
- `test_imgui_spirv_embedded` passes after the header is written again, and every existing imgui case still passes.

**Files:**
- Modify: `utility/src/imgui_impl_nographicsapi_shared.h` (`ImGuiNgaRoot`), `utility/src/imgui_impl_nographicsapi.slang` (`fragmentMain`), `utility/src/imgui_impl_nographicsapi_spirv.h` (generated)
- Modify: `utility/src/imgui_impl_nographicsapi.cpp` (`BackendData`, the callbacks, `ImGui_ImplNoGraphicsAPI_Init`, `ImGui_ImplNoGraphicsAPI_Shutdown`, `ImGui_ImplNoGraphicsAPI_RenderDrawData`)
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` (RenderDrawData comment), `docs/imgui.md` (bump budget, root, render state)
- Test: `tests/imgui_backend_test.cpp` (new case `sampler`), `tests/CMakeLists.txt` (case list)

**Interfaces:**
- Consumes: `ImGuiPlatformIO::DrawCallback_SetSamplerLinear`, `DrawCallback_SetSamplerNearest` (imgui v1.93.0).
- Produces: `uint32 ImGuiNgaRoot::sampler` at offset 16, `sizeof(ImGuiNgaRoot) == 40`.

**Assumptions:**
- A1: `gpu_sampler<T = SamplerState>(uint index)` in `include/NoGraphicsAPI/shader.slang` takes a runtime index (observed at 169b0dd).
- A2: imgui v1.93.0 calls neither callback itself; only a backend reads them.

**Design note.** The three backend callbacks must have different addresses, because `RenderDrawData` tells them apart by address. A linker with identical code folding (MSVC `/OPT:ICF`, lld `--icf=all`) merges functions with identical bodies. So the two sampler callbacks are not empty: each one writes its sampler index into `BackendData::sampler`, and `RenderDrawData` calls them. `reset_render_state` stays empty and is never called. `RenderDrawData` sets `sampler = 0` at its start and at each reset. A sampler callback is not a user callback, so it does not reset the cached scissor.

- [ ] **Step 1: Write the failing test.** Case `sampler` in `tests/imgui_backend_test.cpp`, added to `test_cases` and to the CTest case list. A 4x4 RGBA32 user texture with columns red, green, blue, white. Each frame draws six 64x64 images with `ImDrawList::AddImage` on the foreground draw list, in this order: Z at (0, 80) with no callback before it; `SetSamplerNearest`, A at (0, 0); `ResetRenderState`, B at (64, 0); `SetSamplerNearest`, C at (128, 0); `SetSamplerLinear`, D at (192, 0); `SetSamplerNearest`, E at (64, 80). Two frames, read back the second. One texel spans 16 pixels. The pixel at x = base + 15, y = base + 8 is red under nearest, and a red-green blend under linear (about 135, 120, 0). The check `is_nearest(pixel)`: R >= 250 and G <= 5. The check `is_linear(pixel)`: R and G both in [64, 192]. Expect: A, C, E nearest; Z, B, D linear. Z proves that each `RenderDrawData` starts linear, because frame 1 ends with E under nearest. Also check that Init sets both platform IO callbacks and that Shutdown clears them.
- [ ] **Step 2: Run it to see it fail.** `cmake --build build-dev --target test_imgui_backend && ctest --test-dir build-dev -R '^test_imgui_backend_sampler$' --output-on-failure`. Before: FAIL, "Init sets DrawCallback_SetSamplerNearest" (the callback is `nullptr`; with a `nullptr` callback `AddCallback` asserts, so the case checks the callbacks first and returns early).
- [ ] **Step 3: Shader and root.** Add `uint32 sampler;` after `srgb` in `ImGuiNgaRoot`; change the root static_assert to 40. In `fragmentMain`, sample with `gpu_sampler(root.sampler)`. Run `tools/write_imgui_spirv.py`.
- [ ] **Step 4: Backend.** Sampler heap of 2: entry 0 linear (existing), entry 1 `{.min_filter = nearest, .mag_filter = nearest, .mip_filter = nearest}` with clamp to edge. `BackendData::sampler`. Two callbacks `set_sampler_linear` and `set_sampler_nearest` that set it to 0 and 1. Init and Shutdown set and clear them. In `RenderDrawData`: `data` is non-const; `data->sampler = 0` before the loop; a reset sets it to 0; a sampler callback is called and then `continue`s without the scissor reset; the root comparison and the root fill include the sampler.
- [ ] **Step 5: Run it to see it pass.** `cmake --build build-dev && ctest --test-dir build-dev -R '^test_imgui' --output-on-failure`. After: all pass, `test_imgui_spirv_embedded` included.
- [ ] **Step 6: Mutants.** (a) the shader reads `gpu_sampler(0)` again (write the header again): the case fails on A. (b) `RenderDrawData` does not reset the sampler at its start: the case fails on Z.
- [ ] **Step 7: Docs and commit.** Root 40 bytes, "a new root starts when the texture, the vertex pointer or the sampler changes", the two callbacks in "Render state". Commit `feat(imgui): DrawCallback_SetSamplerLinear and SetSamplerNearest (nga-col.20)`.

### Task 3: User GPU textures (nga-col.19)

**Status:** specified
**Spec-base:** d07db77

**Deliverable:** `ImGui_ImplNoGraphicsAPI_AddTexture` and `ImGui_ImplNoGraphicsAPI_RemoveTexture` register and release a caller-owned `gpu::Texture`.

**Acceptance criteria:**
- A test renders a color into a texture on the GPU, registers it, draws it with `ImGui::Image`, and reads back that color from the target.
- The same test removes the texture, and a later texture created by ImGui reuses the freed slot.
- Shutdown with a registered texture still live does not destroy it (the test destroys it after Shutdown, with no validation error).
- `docs/imgui.md` describes the two calls and no longer says that no such call exists.

**Files:**
- Modify: `utility/src/imgui_impl_nographicsapi.cpp` (`TextureSlot`, a new `allocate_slot`, `release_texture`, `ImGui_ImplNoGraphicsAPI_UpdateTextures`, the two new calls)
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`, `docs/imgui.md` (section "Textures and root data")
- Test: `tests/imgui_backend_test.cpp` (new case `user_texture`), `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `gpu::write_texture_descriptor(TextureDescriptorHeap*, uint32, Texture*, TextureDescriptorType)` (existing).
- Produces: `IMGUI_IMPL_API ImTextureID ImGui_ImplNoGraphicsAPI_AddTexture(gpu::Texture* texture)`, `IMGUI_IMPL_API void ImGui_ImplNoGraphicsAPI_RemoveTexture(ImTextureID id)`.

**Assumptions:**
- A1: Shutdown and `release_texture` reach only slots of `ImTextureData` textures, through `ImGui::GetPlatformIO().Textures` and `UpdateTextures` (observed at d07db77). So an external slot needs a mark only for the asserts of `release_texture` and `RemoveTexture`.

- [ ] **Step 1: Write the failing test.** Case `user_texture`. Create a 16x16 `rgba8_unorm` texture with usage `sampled | color_attachment`, a render view, `initialize_texture`, and a render pass that clears it to (0.25, 0.75, 0.5, 1). Barrier `color_output, color_write -> fragment, shader_read`. `AddTexture` returns an id other than `ImTextureID_Invalid`. Two frames: a window at (0, 0) with `ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground` holds `ImGui::Image(ImTextureRef(id), ImVec2(64, 64))`, so the image covers (8, 8)-(72, 72). Read back the second frame: the pixel (40, 40) is (64, 191, 128, 255) within 1. Then `RemoveTexture(id)`, register a 4x4 `ImTextureData`, run a frame: its `TexID` equals the freed id. Then `AddTexture` the same texture again, Shutdown, and destroy the texture and its heap and view after Shutdown. CTest fails on a validation error, so a Shutdown that destroyed the texture fails the case.
- [ ] **Step 2: Run it to see it fail.** Before: a link error, `undefined reference to ImGui_ImplNoGraphicsAPI_AddTexture`.
- [ ] **Step 3: Implement.** `TextureSlot` gets `bool external = false`. Move the slot scan of `UpdateTextures` into `uint32 allocate_slot(const BackendData&)`, with its assert. `AddTexture` asserts Init and a texture, takes a slot, stores `{.texture = texture, .external = true}`, writes the sampled descriptor, returns the slot. `RemoveTexture` asserts that the id names an external slot, and clears it. `release_texture` asserts that its slot is not external. Header comment: the caller owns the texture, creates it with `TextureUsage::sampled`, makes it readable by the fragment stage before `RenderDrawData`, calls `RemoveTexture` only after no frame in flight uses the id, and destroys the texture after `RemoveTexture` or Shutdown; the slot counts toward `maxTextures`.
- [ ] **Step 4: Run it to see it pass.** `cmake --build build-dev && ctest --test-dir build-dev -R '^test_imgui' --output-on-failure`. After: all pass.
- [ ] **Step 5: Mutants.** (a) `AddTexture` does not write the descriptor: the pixel check fails. (b) `RemoveTexture` does not clear the slot: the reuse check fails.
- [ ] **Step 6: Docs and commit.** `docs/imgui.md`: replace "The backend has no call that adds a `gpu::Texture` that you create." with the two calls and their contract. `maxTextures` counts them. Commit `feat(imgui): AddTexture and RemoveTexture for caller-owned GPU textures (nga-col.19)`.

### Task 4: One Slang flag source (nga-col.21)

**Status:** specified
**Spec-base:** d1fcdd5

**Deliverable:** `examples/NoGraphicsAPI_slang_flags.txt` is the one home of the Slang and `spirv-val` flags, and a compiler-free test covers the `--check` paths of the generator.

**Acceptance criteria:**
- `NoGraphicsAPI_compile_slang` and `tools/write_imgui_spirv.py` hold no literal copy of the flags of the file.
- The examples and the tests still compile their shaders, and `test_imgui_spirv_embedded` still passes.
- `test_imgui_spirv_check` passes, and a mutant that drops the magic check or returns 0 on a difference makes it fail.

**Files:**
- Create: `examples/NoGraphicsAPI_slang_flags.txt`, `tools/write_imgui_spirv_test.py`
- Modify: `examples/NoGraphicsAPI_slang.cmake` (top level, `NoGraphicsAPI_compile_slang`), `tools/write_imgui_spirv.py` (`compile_stage`, `main`), `tests/CMakeLists.txt` (the imgui block), `docs/imgui.md` (section "Shader")

**Interfaces:**
- Consumes: nothing new.
- Produces: `main(argv: list[str] | None = None) -> int` and `read_flags(path: Path) -> dict[str, list[str]]` in `tools/write_imgui_spirv.py`. The file format: `#` comment lines, then one line per list, `<name> <flags separated by spaces>`, with the names `common`, `spirv` and `spirv-val`. CMake variables `NOGRAPHICSAPI_SLANG_FLAGS_common`, `NOGRAPHICSAPI_SLANG_FLAGS_spirv`, `NOGRAPHICSAPI_SLANG_FLAGS_spirv_val`.

**Assumptions:**
- A1: `NoGraphicsAPI_compile_slang` is the only CMake site that runs `slangc` (grep for `SLANGC`, `spirv_1_5`, `spvDescriptorHeapEXT` and `scalar-block-layout` over `CMakeLists.txt` and `*.cmake`, build directories excluded, at d07db77: only `examples/NoGraphicsAPI_slang.cmake` and the `--check` test in `tests/CMakeLists.txt`). The upstream tool `tools/check_root_layouts.py` has its own reflection flags and stays out of scope.
- A2: moving `-capability spvDescriptorHeapEXT` before `-entry` does not change the SPIR-V; `test_imgui_spirv_embedded` checks it.

**The file:**

```
# Slang flags of NoGraphicsAPI_compile_slang (NoGraphicsAPI_slang.cmake) and tools/write_imgui_spirv.py.
# One list per line: its name, then its flags, separated by spaces.
common -fvk-use-c-layout -matrix-layout-row-major
spirv -target spirv -profile spirv_1_5 -emit-spirv-directly -fvk-use-entrypoint-name -capability spvDescriptorHeapEXT
spirv-val --target-env vulkan1.4 --scalar-block-layout
```

- [ ] **Step 1: Write the failing test.** `tools/write_imgui_spirv_test.py`, `unittest`. It imports the generator from its own directory and replaces `write_imgui_spirv.subprocess.run` with a fake that records each command line. The fake answers `-version` with the version that the header records (or another one), writes chosen bytes to the path after `-o`, and accepts `spirv-val`. Cases: (1) the fake writes the words of the header, parsed from its arrays: `main(["--check"])` returns 0; (2) the fake writes valid magic and other words: returns 1 and prints `FAIL:`; (3) the fake writes a module with a bad magic number: `SystemExit` whose text names "not a little-endian SPIR-V module"; (4) the fake reports another version: returns 77; (5) each `slangc` compile command holds the lists `spirv` and `common` of the flags file as contiguous runs, and each `spirv-val` command holds the list `spirv-val`. CTest: `test_imgui_spirv_check` runs the file with `Python3_EXECUTABLE`.
- [ ] **Step 2: Run it to see it fail.** Before: case 5 fails (`read_flags` missing, and `main` takes no argv).
- [ ] **Step 3: Implement.** The flags file. CMake reads it with `file(STRINGS)` at the top of `NoGraphicsAPI_slang.cmake`, splits each line with `separate_arguments(UNIX_COMMAND)`, sets the three variables, stops with `FATAL_ERROR` when one is missing, and adds the file to `CMAKE_CONFIGURE_DEPENDS`. `NoGraphicsAPI_compile_slang` uses the variables in place of the literals: the Metal branch keeps its own `-target metal` flags and uses `common`. The script gets `read_flags`, `main(argv)`, and a magic check that stays in `compile_stage`.
- [ ] **Step 4: Run it to see it pass.** Reconfigure `build-dev`, build, `ctest --test-dir build-dev -R '^test_imgui_spirv'`. After: both pass.
- [ ] **Step 5: Mutants.** (a) drop the magic check: case 3 fails. (b) `--check` returns 0 on a difference: case 2 fails. (c) the script hardcodes `-capability spvDescriptorHeapEXT` again and the flags file loses it: case 5 fails.
- [ ] **Step 6: Docs and commit.** `docs/imgui.md` section "Shader": the flags file, and the two tests. Commit `build(imgui): one Slang flag file for CMake and write_imgui_spirv.py (nga-col.21)`.

### Task 5: Record time and dense atlas updates (nga-col.25)

**Status:** specified
**Spec-base:** 932ed24

**Deliverable:** A measured `RenderDrawData` record time for the demo window, before and after, and `UpdateTextures` uploading `UpdateRect` for dense updates.

**Acceptance criteria:**
- `test_imgui_backend record_time` prints the mean CPU time of `RenderDrawData` over 1000 demo-window frames.
- A test case shows that a dense update (several adjacent rects) takes one upload of `UpdateRect`, and a sparse one keeps one upload per rect, by the bytes taken from the bump allocator.
- The bead note holds the before and after numbers and the decision to keep core `draw_indexed` unchanged.

**Files:**
- Modify: `utility/src/imgui_impl_nographicsapi.cpp` (the `WantUpdates` branch of `ImGui_ImplNoGraphicsAPI_UpdateTextures`), `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` (UpdateTextures budget), `docs/imgui.md` (bump budget)
- Test: `tests/imgui_backend_test.cpp` (cases `record_time`, `dense_update`), `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `ImTextureData::UpdateRect`, `ImTextureData::Updates` (imgui v1.93.0).
- Produces: nothing.

**Assumptions:**
- A1: imgui sets `UpdateRect` to the bounding box of `Updates` (imgui.h v1.93.0: "Bounding box encompassing all queued Updates[]").
- A2: `BumpAllocator` has no getter for the bytes used; the test reads the offset of a 16-byte probe allocation (observed at 932ed24).

- [ ] **Step 1: Measure before.** Case `record_time`: its own 1280x720 `rgba8_unorm` color target (no readback), `ImGui::ShowDemoWindow` each frame, 1000 frames after 10 warm-up frames. Each frame records `UpdateTextures` and, inside a render pass, `RenderDrawData`, timed with `timespec_get` around each call, then submits and waits. It prints the mean microseconds of each call, the draw commands per frame and the bump bytes per frame. Build the same case on a temporary worktree at `9c52dc0` (before this batch) and run it there too: that is the batch "before". Run each three times and keep the medians.
- [ ] **Step 2: Write the failing test.** Case `dense_update`: a 64x64 RGBA32 user texture, created in a first frame. Dense: four 3x3 rects that tile the 6x6 square at (8, 8), sum 36 texels, `UpdateRect` 6x6. Each 3x3 rect costs 36 bytes, rounded to 48, so per-rect uploads take 192 bytes and the union 144. Sparse: two 3x3 rects at (0, 0) and (61, 61); `UpdateRect` is 64x64, so per-rect uploads take 96 bytes. The case paints the rects a new color, draws the texture 1:1 at (0, 0), and reads back a pixel in a dense rect and one in a sparse rect. Before: the dense bytes check fails (192, not 144).
- [ ] **Step 3: Implement.** In the `WantUpdates` branch: sum `w * h` over `Updates`; when `UpdateRect.w * UpdateRect.h <= 2 * sum`, call `upload_rect` once with `UpdateRect`, else once per rect.
- [ ] **Step 4: Run it to see it pass.** `ctest --test-dir build-dev -R '^test_imgui' --output-on-failure`. After: all pass.
- [ ] **Step 5: Mutants.** (a) always upload per rect: dense bytes fail. (b) always upload `UpdateRect`: sparse bytes fail.
- [ ] **Step 6: Measure after**, as in step 1, on the topic tip. Record both sets in the bead note, with the decision: core `draw_indexed` stays unchanged in this topic.
- [ ] **Step 7: Docs and commit.** The `UpdateTextures` budget: an update costs `UpdateRect.w * UpdateRect.h * 4` when that area is at most twice the sum of the rect areas, else `w * h * 4` for each rect. Commit `perf(imgui): upload UpdateRect for dense texture updates, measure the record time (nga-col.25)`.
