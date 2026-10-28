# ImGui Renderer Backend Implementation Plan

> **For agentic workers:** Execution is tracked in bd (beads), not by checkbox state: convert this plan's tasks to a bd epic with child tasks (`bd create --parent`, `bd dep add` for ordering), then work it via `bd ready` / `bd update <id> --claim` / `bd close`. Every task goes through Execution Handoff step 6. A stale task gets a fresh `task-specifier` first. Every dispatched task then gets a fresh `implementer` (Agent tool). The checkbox (`- [ ]`) syntax below is for human readability.

**Goal:** Give every project of the owner a Dear ImGui renderer backend over NoGraphicsAPI, so torus-engine (bead torus-fqx.24) can draw a debug overlay through its frame ring, and a later panel or slider needs no change to the backend.

**Rejected alternatives:**
- One `RenderDrawData` that also uploads textures: Vulkan forbids copy commands inside a render pass (VUID-vkCmdCopyBufferToImage2-renderpass).
- A private upload submit with a CPU wait, as upstream `imgui_impl_vulkan` does: it stalls on every atlas change and submits on queue 0 behind the caller.
- A caller `UploadQueue` and a returned `TimelinePoint`: the largest API, and the wait is easy to forget.
- A defer callback or a `gpu::DeleteQueue*` for `WantDestroy`: torus `FrameRing` keeps its `DeleteQueue` private. The imgui `UnusedFrames` rule needs no new dependency.
- `draw_indexed`'s `vertex_offset` for `ImDrawCmd::VtxOffset`: Slang lowers `SV_VertexID` to `VertexIndex - BaseVertex` (measured with `spirv-dis` on 2026-10-28), so the offset cancels. The offset goes into the root vertex pointer instead.
- An embedded metallib: it needs macOS to write again. The backend is Vulkan only.
- A static example on `example_support`: it has no input and does not run on Linux.

**Architecture:** A static target `NoGraphicsAPI::ImGuiBackend` in `utility/` links the consumer's imgui target. `ImGui_ImplNoGraphicsAPI_UpdateTextures` records texture creation, uploads from the caller's bump allocator, and destruction, outside a render pass. `ImGui_ImplNoGraphicsAPI_RenderDrawData` copies the vertices and indices into the bump allocator and records one `draw_indexed` per `ImDrawCmd`, with a 32-byte root that holds the vertex pointer and the texture slot. The shader `imgui_impl_nographicsapi.slang` ships as embedded SPIR-V, written by `tools/write_imgui_spirv.py`.

**Tech Stack:** C++20, Vulkan 1.4 through NoGraphicsAPI, Slang 2026.18.3 and SPIRV-Tools, Dear ImGui v1.93.0-docking (`b916186e66aa3c02b72c6ca17455516512ed8049`), SDL3 3.4 for the example, CMake and CTest, Python 3 for the generator.

**Spec:** the design field of bead `nga-col.16` (`bd show nga-col.16`). The upstream contract is section 4 of `/home/hoho/katsepolygon/torus-engine/docs/superpowers/specs/2026-10-28-imgui-overlay-design.md` (torus-engine `adf1a6c`). The bead design replaces that section where the two differ.

**Detail horizon:** Tasks 1 and 2 carry full TDD depth. Tasks 3 to 5 are tapered to their frozen contracts and get specified at dispatch.

No `Suite:` is declared. The repository has no runner. Each task builds and runs the tests it names in a scratch build directory, and the orchestrator runs the Gate from the fork's `CLAUDE.md` after the merges. Self-Review item 7 (rehearsal) is skipped for that reason.

**Repository notes (this fork, overrides the skill defaults):**
- This plan lives in `prompts/`, which `.git/info/exclude` keeps out of git. The spec lives in the bead. Nothing commits either of them. Execution Handoff steps 1 and 2 (main-checkout guard, plan commit, `Spec-base` stamp) do not run. `Spec-base` is the tip of `main`, which the topic is cut from. The calibrated-timestamps topic (nga-col.7) set this precedent.
- Tasks 1 to 4 run on the topic `imgui-backend`, cut from `main`, in the worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend`. Task 5 runs on the topic `presentation-imgui`, in the worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui`, which Task 5 creates by merging `linux-wsi` and `imgui-backend`.
- The bead `nga-col.16` is the epic. Its children are the tasks below.
- Execution Handoff step 10 does not merge into `master`. The section "Finish" at the end of this plan replaces it: merges into `integration`, the `CLAUDE.md` rows, the Gate, the report to torus-fqx.24, and the follow-up beads. No push without the owner's yes.

## Global Constraints

- AGENTS.md rules apply to all C++: no C++ standard library headers (`<initializer_list>` excepted), our own `uint32`/`uint64`/`byte`, no `auto` for locals, designated initializers with named fields where the type allows them (`ImVec2` and `ImVec4` have constructors and cannot take them), no lambdas, no trivial wrappers, no hash maps, no exceptions, asserts for programmer errors, 160-column lines, `Span`/`ByteSpan`/`GpuRange` passed by value.
- Use no API that `main` lacks. `set_debug_name` and `begin_debug_label` live on the `debug-utils` topic, and `create_surface` lives on `linux-wsi`. Tasks 1 to 4 must not use them.
- ImGui pin: v1.93.0-docking, commit `b916186e66aa3c02b72c6ca17455516512ed8049`. The fork fetches imgui only when `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND` is ON and tests or examples are ON and no target named by `NOGRAPHICSAPI_IMGUI_TARGET` exists.
- `NOGRAPHICSAPI_IMGUI_TARGET` (cache string, default `imgui`) names the target that the backend links. torus-engine sets it to `torus_imgui`.
- `ImTextureID` is the slot in the backend texture descriptor heap. Slot 0 stays empty, because `ImTextureID_Invalid` is 0. The heap has `maxTextures + 1` slots.
- `WantDestroy` destroys when `UnusedFrames >= framesInFlight`.
- The backend is Vulkan only. With the option ON on Apple, configure fails with `FATAL_ERROR`.
- New scripts are Python 3 with `#!/usr/bin/env python3`, and resolve their own path with `Path(__file__).resolve()`.
- Every build and test command runs from the worktree root of its task, with a scratch build directory from `mktemp -d /tmp/nga-imgui.XXXX`. Remove it with `tmp-rm <dir>` at the end of the task. `rm -rf` is denied on this host.
- Build flags for every scratch build: `-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src`. When `/tmp/imgui-ref/src` is missing, first run `git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src` and check that `git -C /tmp/imgui-ref/src rev-parse HEAD` prints `b916186e66aa3c02b72c6ca17455516512ed8049`.
- Each GPU test registers `SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"`, as the other GPU tests of `tests/CMakeLists.txt` do. A test prints `FAIL: <what>` for each failed check.
- The upstream test `test_command_context` is a known flake ("Timestamp readback failed in batch 3"). One failure of it alone is not a finding.
- Commit messages: conventional commits, scope `imgui`, with `(nga-col.16)` at the end of the subject. End with the attribution lines the session carries.

---

### Task 1: Shader, embedded SPIR-V, CMake target, Init and Shutdown

**Status:** specified
**Spec-base:** ffd9f2ab6b7442dcfbe0cb0051d84d0edb078d89

**Deliverable:** `NoGraphicsAPI::ImGuiBackend` builds behind `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND`, `ImGui_ImplNoGraphicsAPI_Init`/`NewFrame`/`Shutdown` create and destroy the PSO, the descriptor heaps and the sampler, and the embedded SPIR-V matches a fresh compile of `imgui_impl_nographicsapi.slang`.

**Acceptance criteria:**
- `test_imgui_backend_init` passes with 0 validation messages: Init returns true, sets `RendererHasTextures`, `RendererHasVtxOffset` and the name `imgui_impl_nographicsapi`, the first frame lists the font atlas as `WantCreate`, and Shutdown clears the name, the user data and both flags.
- `test_imgui_spirv_embedded` passes: `tools/write_imgui_spirv.py --check` finds the header equal to a fresh compile, or exits 77 when `slangc` is not the version the header records.
- A configure with the option OFF creates no imgui target and fetches nothing.
- A configure with the option ON on Apple stops with `FATAL_ERROR` (read in review, no Apple host here).

**Files:**
- Modify: `CMakeLists.txt` (options block, and before `add_subdirectory(utility)`)
- Create: `cmake/NoGraphicsAPI_imgui.cmake`
- Modify: `utility/CMakeLists.txt` (new block after the `NoGraphicsAPIUtility_utility` target, before `install(TARGETS`)
- Create: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`
- Create: `utility/src/imgui_impl_nographicsapi.cpp`
- Create: `utility/src/imgui_impl_nographicsapi.slang`
- Create: `utility/src/imgui_impl_nographicsapi_shared.h`
- Create: `utility/src/imgui_impl_nographicsapi_spirv.h` (generated)
- Create: `tools/write_imgui_spirv.py`
- Modify: `tests/CMakeLists.txt` (append at the end)
- Test: `tests/imgui_backend_test.cpp`

**Interfaces:**
- Consumes: `gpu::create_graphics_pso`, `gpu::create_texture_descriptor_heap`, `gpu::create_sampler_descriptor_heap`, `gpu::write_sampler_descriptor` and their destroy functions (source: existing, `include/NoGraphicsAPI/NoGraphicsAPI.hpp` on `main`). `NoGraphicsAPI_compile_slang` flags (source: existing, `examples/NoGraphicsAPI_slang.cmake`). `NOGRAPHICSAPI_SLANGC`, `NOGRAPHICSAPI_SPIRV_VAL` (source: existing, set by `examples/NoGraphicsAPI_slang.cmake`, which `tests/CMakeLists.txt` includes).
- Produces:
  - `struct ImGui_ImplNoGraphicsAPI_InitInfo { gpu::Device* device; gpu::Format colorFormat; uint32 maxTextures = 64; uint32 framesInFlight = 2; };`
  - `bool ImGui_ImplNoGraphicsAPI_Init(const ImGui_ImplNoGraphicsAPI_InitInfo* info);`
  - `void ImGui_ImplNoGraphicsAPI_Shutdown();`
  - `void ImGui_ImplNoGraphicsAPI_NewFrame();`
  - In the backend source, file-local: `struct TextureSlot { gpu::Texture* texture; gpu::TextureHeap heap; }`, `struct BackendData { gpu::Device* device; gpu::PSO* pso; gpu::TextureDescriptorHeap* textures; gpu::SamplerDescriptorHeap* samplers; TextureSlot* slots; uint32* free_slots; uint32 free_count; uint32 frames_in_flight; uint32 srgb; }`, `void release_texture(BackendData& data, ImTextureData* texture) noexcept`.
  - Shared header: `struct ImGuiNgaVertex { float2 position; float2 uv; uint32 color; }` (20 bytes, the layout of `ImDrawVert`), `struct ImGuiNgaRoot { ImGuiNgaVertex* vertices; uint32 texture; uint32 srgb; float2 scale; float2 translate; }` (32 bytes).
  - Generated header: `static const uint32 imgui_vertex_spirv[]`, `static const uint32 imgui_fragment_spirv[]`.
  - Test file: `int check(bool ok, const char* what) noexcept`, `struct TestCase { const char* name; int (*run)(gpu::Device* device, const char* golden_output) noexcept; }`, the array `test_cases`, and `main(argc, argv)` that runs `test_imgui_backend <case> [golden_output]`.
  - CMake: option `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND`, cache string `NOGRAPHICSAPI_IMGUI_TARGET`, target `NoGraphicsAPI_ImGuiBackend` with alias `NoGraphicsAPI::ImGuiBackend`, the macro-free file `cmake/NoGraphicsAPI_imgui.cmake` that defines the target named by `NOGRAPHICSAPI_IMGUI_TARGET`.

**Assumptions:**
- A1: `ImTextureID_Invalid` is `(ImTextureID)0` in imgui v1.93.0-docking (source: `imgui.h`, observed 2026-10-28).
- A2: `ByteSpan` has a `(const void*, size_t)` constructor (source: `include/NoGraphicsAPI/span.hpp` on `main`).
- A3: `main` prints validation warnings and errors as `NoGraphicsAPI validation: ...` on stderr (source: `debug_callback` in `src/NoGraphicsAPI.cpp` on `main`).
- A4: The shader compiles with the `NoGraphicsAPI_compile_slang` flags and passes `spirv-val` (source: a prototype compile on 2026-10-28 with slangc 2026.18.3: vertex 3108 bytes, fragment 1748 bytes).

- [ ] **Step 1: Create the worktree and its compile database**

Run from the main checkout `/home/hoho/katsepolygon/forks/NoGraphicsAPI`:

```bash
git worktree add .worktrees/imgui-backend -b imgui-backend main
cd .worktrees/imgui-backend
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > /tmp/nga-clangd.cfg 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
```

Expected: `clangd=0`. Run the configure again after Step 6, with `-DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src` added, so clangd sees the new sources.

- [ ] **Step 2: Write the failing test**

Create `tests/imgui_backend_test.cpp`:

```cpp
#include <NoGraphicsAPIUtility/imgui_impl_nographicsapi.h>

#include <stdio.h>
#include <string.h>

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

struct TestCase
{
    const char* name;
    int (*run)(gpu::Device* device, const char* golden_output) noexcept;
};

const TestCase test_cases[] = {
    {.name = "init", .run = test_init},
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
```

Append to `tests/CMakeLists.txt`:

```cmake
if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)
    add_executable(test_imgui_backend imgui_backend_test.cpp)
    NoGraphicsAPI_disable_exceptions(test_imgui_backend)
    target_link_libraries(test_imgui_backend PRIVATE NoGraphicsAPI::ImGuiBackend)
    foreach(imgui_case IN ITEMS init)
        add_test(NAME test_imgui_backend_${imgui_case} COMMAND test_imgui_backend ${imgui_case})
        set_tests_properties(test_imgui_backend_${imgui_case} PROPERTIES
            SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endforeach()

    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME test_imgui_spirv_embedded
        COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/write_imgui_spirv.py --check
            --slangc ${NOGRAPHICSAPI_SLANGC} --spirv-val ${NOGRAPHICSAPI_SPIRV_VAL})
    set_tests_properties(test_imgui_spirv_embedded PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60)
endif()
```

In the root `CMakeLists.txt`, after `option(NOGRAPHICSAPI_BUILD_TESTS ...)`, add:

```cmake
option(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND "Build the Dear ImGui renderer backend NoGraphicsAPI::ImGuiBackend (Vulkan only)" OFF)
set(NOGRAPHICSAPI_IMGUI_TARGET imgui CACHE STRING "The imgui target that NoGraphicsAPI::ImGuiBackend links")
```

and replace the line `add_subdirectory(utility)` with:

```cmake
if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND AND (NOGRAPHICSAPI_BUILD_TESTS OR NOGRAPHICSAPI_BUILD_EXAMPLES) AND NOT TARGET ${NOGRAPHICSAPI_IMGUI_TARGET})
    include(cmake/NoGraphicsAPI_imgui.cmake)
endif()

add_subdirectory(utility)
```

Create `cmake/NoGraphicsAPI_imgui.cmake`:

```cmake
# The fork's own tests and examples fetch imgui. A consumer provides its own imgui target.
include(FetchContent)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG b916186e66aa3c02b72c6ca17455516512ed8049 # v1.93.0-docking
)
FetchContent_MakeAvailable(imgui)

add_library(${NOGRAPHICSAPI_IMGUI_TARGET} STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
)
target_include_directories(${NOGRAPHICSAPI_IMGUI_TARGET} PUBLIC ${imgui_SOURCE_DIR})
target_compile_features(${NOGRAPHICSAPI_IMGUI_TARGET} PUBLIC cxx_std_20)
```

- [ ] **Step 3: Run the configure to verify it fails**

```bash
B=$(mktemp -d /tmp/nga-imgui.XXXX); echo "$B"
cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/imgui.cfg" 2>&1; echo "cfg=$?"; grep -n 'ImGuiBackend' "$B/imgui.cfg" | head -3
```

Expected: `cfg=1`, and a line that names `NoGraphicsAPI::ImGuiBackend` as a target that was not found.

- [ ] **Step 4: Write the shader and its shared header**

Create `utility/src/imgui_impl_nographicsapi_shared.h`:

```cpp
#pragma once

#include <NoGraphicsAPIUtility/shader_types.h>

// The layout of ImDrawVert: position, uv, packed RGBA8 color.
struct ImGuiNgaVertex
{
    float2 position;
    float2 uv;
    uint32 color;
};

struct ImGuiNgaRoot
{
    ImGuiNgaVertex* vertices; // Already offset by ImDrawCmd::VtxOffset: SV_VertexID excludes the base vertex.
    uint32 texture;
    uint32 srgb;
    float2 scale;
    float2 translate;
};

#if !defined(__SLANG__)
static_assert(sizeof(ImGuiNgaVertex) == 20);
static_assert(sizeof(ImGuiNgaRoot) == 32);
#endif
```

Create `utility/src/imgui_impl_nographicsapi.slang`:

```slang
#include <NoGraphicsAPI/shader.slang>
#include "imgui_impl_nographicsapi_shared.h"

GPU_ROOT(ImGuiNgaRoot, root);

struct VertexOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

[shader("vertex")]
VertexOutput vertexMain(uint vertex_id : SV_VertexID)
{
    ImGuiNgaVertex vertex = root.vertices[vertex_id];
    float4 color = float4(uint4(vertex.color, vertex.color >> 8, vertex.color >> 16, vertex.color >> 24) & 0xffu) / 255.0f;
    if (root.srgb != 0) color.rgb = select(color.rgb <= 0.04045f, color.rgb / 12.92f, pow((color.rgb + 0.055f) / 1.055f, 2.4f));

    VertexOutput output;
    output.position = float4(vertex.position * root.scale + root.translate, 0.0f, 1.0f);
    output.uv = vertex.uv;
    output.color = color;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target0
{
    Texture2D<float4> texture = gpu_texture<Texture2D<float4>>(root.texture);
    return input.color * texture.Sample(gpu_sampler(0), input.uv);
}
```

- [ ] **Step 5: Write the generator script and the embedded header**

Create `tools/write_imgui_spirv.py` and make it executable (`chmod +x`):

```python
#!/usr/bin/env python3
"""Compile the ImGui backend shader and write its embedded SPIR-V header.

Without --check, the script writes utility/src/imgui_impl_nographicsapi_spirv.h.
With --check, it compares that header with a fresh compile. It exits 1 on a
difference and 77 when slangc is not the version that the header records.
"""
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "utility" / "src" / "imgui_impl_nographicsapi.slang"
HEADER = ROOT / "utility" / "src" / "imgui_impl_nographicsapi_spirv.h"
STAGES = (
    ("vertexMain", "vertex", "imgui_vertex_spirv"),
    ("fragmentMain", "fragment", "imgui_fragment_spirv"),
)
VERSION_PREFIX = "// slangc "


def slangc_version(slangc: str) -> str:
    result = subprocess.run([slangc, "-version"], capture_output=True, text=True, check=True)
    return (result.stdout + result.stderr).strip()


def compile_stage(slangc: str, spirv_val: str, entry: str, stage: str, output: Path) -> list[int]:
    subprocess.run(
        [slangc, str(SOURCE), "-target", "spirv", "-profile", "spirv_1_5", "-emit-spirv-directly",
         "-fvk-use-entrypoint-name", "-entry", entry, "-stage", stage,
         "-fvk-use-c-layout", "-matrix-layout-row-major",
         "-I", str(SOURCE.parent), "-I", str(ROOT / "include"), "-I", str(ROOT / "utility" / "include"),
         "-capability", "spvDescriptorHeapEXT", "-o", str(output)],
        check=True)
    subprocess.run([spirv_val, "--target-env", "vulkan1.4", "--scalar-block-layout", str(output)], check=True)
    data = output.read_bytes()
    if len(data) % 4 or data[:4] != b"\x03\x02\x23\x07":
        raise SystemExit(f"{output}: not a little-endian SPIR-V module")
    return [int.from_bytes(data[index:index + 4], "little") for index in range(0, len(data), 4)]


def render(version: str, arrays: list[tuple[str, list[int]]]) -> str:
    lines = [
        "// Generated by tools/write_imgui_spirv.py from imgui_impl_nographicsapi.slang. Do not edit.",
        f"{VERSION_PREFIX}{version}",
        "#pragma once",
        "",
        "#include <NoGraphicsAPI/types.h>",
        "",
    ]
    for name, words in arrays:
        lines.append(f"static const uint32 {name}[] = {{")
        for index in range(0, len(words), 8):
            lines.append("    " + ", ".join(f"0x{word:08x}u" for word in words[index:index + 8]) + ",")
        lines.append("};")
        lines.append("")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--slangc", default="slangc")
    parser.add_argument("--spirv-val", default="spirv-val")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()

    version = slangc_version(args.slangc)
    if args.check:
        recorded = next((line[len(VERSION_PREFIX):] for line in HEADER.read_text().splitlines() if line.startswith(VERSION_PREFIX)), None)
        if recorded != version:
            print(f"skip: the header records slangc {recorded}, this host has {version}")
            return 77
    with tempfile.TemporaryDirectory() as scratch:
        arrays = [(name, compile_stage(args.slangc, args.spirv_val, entry, stage, Path(scratch) / f"{stage}.spv"))
                  for entry, stage, name in STAGES]
    text = render(version, arrays)
    if args.check:
        if HEADER.read_text() != text:
            print(f"FAIL: {HEADER.relative_to(ROOT)} differs from a fresh compile; run tools/write_imgui_spirv.py")
            return 1
        print("embedded SPIR-V matches the shader source")
        return 0
    HEADER.write_text(text)
    print(f"wrote {HEADER.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
```

Run:

```bash
chmod +x tools/write_imgui_spirv.py && tools/write_imgui_spirv.py && tools/write_imgui_spirv.py --check; echo "check=$?"
```

Expected: `wrote utility/src/imgui_impl_nographicsapi_spirv.h`, then `embedded SPIR-V matches the shader source` and `check=0`. The header starts with `// slangc 2026.18.3`.

- [ ] **Step 6: Write the backend header, source and target**

Create `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`:

```cpp
#pragma once

#include <NoGraphicsAPIUtility/bump_allocator.hpp>

#include <imgui.h>

// Dear ImGui renderer backend over NoGraphicsAPI, Vulkan only. It sets RendererHasTextures and RendererHasVtxOffset.
// ImTextureID is the slot of the texture in the backend's texture descriptor heap. Slot 0 stays empty, because 0 is ImTextureID_Invalid.
// Call NewFrame once for each submitted frame, with at most framesInFlight frames in flight: a texture that ImGui
// wants destroyed is destroyed when its UnusedFrames reaches framesInFlight.
struct ImGui_ImplNoGraphicsAPI_InitInfo
{
    gpu::Device* device = nullptr;
    gpu::Format colorFormat = gpu::Format::undefined; // The target format. An _srgb format linearizes the vertex colors.
    uint32 maxTextures = 64; // The font atlas and the user textures.
    uint32 framesInFlight = 2;
};

// Returns false when the PSO or a descriptor heap cannot be created. The error callback has the detail.
IMGUI_IMPL_API bool ImGui_ImplNoGraphicsAPI_Init(const ImGui_ImplNoGraphicsAPI_InitInfo* info);
// Call after wait_idle. Destroys every texture of ImGui::GetPlatformIO().Textures.
IMGUI_IMPL_API void ImGui_ImplNoGraphicsAPI_Shutdown();
IMGUI_IMPL_API void ImGui_ImplNoGraphicsAPI_NewFrame();
```

Create `utility/src/imgui_impl_nographicsapi.cpp`:

```cpp
#include <NoGraphicsAPIUtility/imgui_impl_nographicsapi.h>
#include "imgui_impl_nographicsapi_shared.h"
#include "imgui_impl_nographicsapi_spirv.h"

#include <assert.h>

namespace
{

struct TextureSlot
{
    gpu::Texture* texture = nullptr;
    gpu::TextureHeap heap{};
};

struct BackendData
{
    gpu::Device* device = nullptr;
    gpu::PSO* pso = nullptr;
    gpu::TextureDescriptorHeap* textures = nullptr;
    gpu::SamplerDescriptorHeap* samplers = nullptr;
    TextureSlot* slots = nullptr; // maxTextures + 1 entries. Slot 0 stays empty.
    uint32* free_slots = nullptr; // A stack of free slots; the lowest slot is on top.
    uint32 free_count = 0;
    uint32 frames_in_flight = 0;
    uint32 srgb = 0;
};

void release_texture(BackendData& data, ImTextureData* texture) noexcept
{
    const uint32 slot = uint32(texture->TexID);
    gpu::destroy_texture(data.slots[slot].texture);
    gpu::destroy_texture_heap(data.slots[slot].heap);
    data.slots[slot] = {};
    data.free_slots[data.free_count++] = slot;
    texture->SetTexID(ImTextureID_Invalid);
    texture->SetStatus(ImTextureStatus_Destroyed);
}

} // namespace

bool ImGui_ImplNoGraphicsAPI_Init(const ImGui_ImplNoGraphicsAPI_InitInfo* info)
{
    IMGUI_CHECKVERSION();
    ImGuiIO& io = ImGui::GetIO();
    assert(info && info->device && info->colorFormat != gpu::Format::undefined && info->maxTextures && info->framesInFlight);
    assert(!io.BackendRendererUserData && "a renderer backend is already initialized");

    gpu::PSO* pso = gpu::create_graphics_pso(info->device, {
        .vertex = {.code = {imgui_vertex_spirv, sizeof(imgui_vertex_spirv)}, .entry_point = "vertexMain"},
        .fragment = {.code = {imgui_fragment_spirv, sizeof(imgui_fragment_spirv)}, .entry_point = "fragmentMain"},
        .color_targets = {{
            .format = info->colorFormat,
            .blend = {
                .enabled = true,
                .color = {.source = gpu::BlendFactor::source_alpha, .destination = gpu::BlendFactor::one_minus_source_alpha},
                .alpha = {.source = gpu::BlendFactor::one, .destination = gpu::BlendFactor::one_minus_source_alpha},
            },
        }},
    });
    gpu::TextureDescriptorHeap* textures = gpu::create_texture_descriptor_heap(info->device, info->maxTextures + 1);
    gpu::SamplerDescriptorHeap* samplers = gpu::create_sampler_descriptor_heap(info->device, 1);
    if (!pso || !textures || !samplers)
    {
        gpu::destroy_sampler_descriptor_heap(samplers);
        gpu::destroy_texture_descriptor_heap(textures);
        if (pso) gpu::destroy_pso(pso);
        return false;
    }
    gpu::write_sampler_descriptor(samplers, 0, {
        .address_u = gpu::AddressMode::clamp_to_edge,
        .address_v = gpu::AddressMode::clamp_to_edge,
        .address_w = gpu::AddressMode::clamp_to_edge,
    });

    const gpu::Format format = info->colorFormat;
    BackendData* data = new BackendData{
        .device = info->device,
        .pso = pso,
        .textures = textures,
        .samplers = samplers,
        .slots = new TextureSlot[info->maxTextures + 1]{},
        .free_slots = new uint32[info->maxTextures],
        .free_count = info->maxTextures,
        .frames_in_flight = info->framesInFlight,
        .srgb = format == gpu::Format::r8_srgb || format == gpu::Format::rg8_srgb || format == gpu::Format::rgba8_srgb || format == gpu::Format::bgra8_srgb,
    };
    for (uint32 index = 0; index < info->maxTextures; ++index) data->free_slots[index] = info->maxTextures - index;

    io.BackendRendererUserData = data;
    io.BackendRendererName = "imgui_impl_nographicsapi";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;
    return true;
}

void ImGui_ImplNoGraphicsAPI_Shutdown()
{
    ImGuiIO& io = ImGui::GetIO();
    BackendData* data = static_cast<BackendData*>(io.BackendRendererUserData);
    assert(data && "no renderer backend to shut down");
    for (ImTextureData* texture : ImGui::GetPlatformIO().Textures)
        if (texture->RefCount == 1 && texture->TexID != ImTextureID_Invalid) release_texture(*data, texture);
    gpu::destroy_sampler_descriptor_heap(data->samplers);
    gpu::destroy_texture_descriptor_heap(data->textures);
    gpu::destroy_pso(data->pso);
    delete[] data->free_slots;
    delete[] data->slots;
    delete data;
    io.BackendRendererName = nullptr;
    io.BackendRendererUserData = nullptr;
    io.BackendFlags &= ~(ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures);
}

void ImGui_ImplNoGraphicsAPI_NewFrame()
{
    assert(ImGui::GetIO().BackendRendererUserData && "call ImGui_ImplNoGraphicsAPI_Init first");
}
```

In `utility/CMakeLists.txt`, after the `target_link_libraries(NoGraphicsAPIUtility_utility INTERFACE ...)` line and before `install(TARGETS`, add:

```cmake
if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)
    if(APPLE)
        message(FATAL_ERROR "NOGRAPHICSAPI_BUILD_IMGUI_BACKEND supports Vulkan only: the backend embeds SPIR-V")
    endif()
    if(NOT TARGET ${NOGRAPHICSAPI_IMGUI_TARGET})
        message(FATAL_ERROR "NOGRAPHICSAPI_BUILD_IMGUI_BACKEND links the imgui target '${NOGRAPHICSAPI_IMGUI_TARGET}', which does not exist. "
            "Define it before adding NoGraphicsAPI, or set NOGRAPHICSAPI_IMGUI_TARGET.")
    endif()
    # Not installed: the backend links the consumer's imgui target, which no export set of this project holds.
    add_library(NoGraphicsAPI_ImGuiBackend STATIC
        include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h
        src/imgui_impl_nographicsapi.cpp
        src/imgui_impl_nographicsapi_shared.h
        src/imgui_impl_nographicsapi_spirv.h
        src/imgui_impl_nographicsapi.slang
    )
    set_source_files_properties(src/imgui_impl_nographicsapi.slang PROPERTIES HEADER_FILE_ONLY TRUE)
    add_library(NoGraphicsAPI::ImGuiBackend ALIAS NoGraphicsAPI_ImGuiBackend)
    target_compile_features(NoGraphicsAPI_ImGuiBackend PUBLIC cxx_std_20)
    target_link_libraries(NoGraphicsAPI_ImGuiBackend PUBLIC NoGraphicsAPIUtility::allocators ${NOGRAPHICSAPI_IMGUI_TARGET}
        PRIVATE NoGraphicsAPIUtility::types)
    NoGraphicsAPI_disable_exceptions(NoGraphicsAPI_ImGuiBackend)
    if(MSVC)
        target_compile_options(NoGraphicsAPI_ImGuiBackend PRIVATE /W4 /permissive-)
    else()
        target_compile_options(NoGraphicsAPI_ImGuiBackend PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()
```

- [ ] **Step 7: Build and run the tests to verify they pass**

```bash
cmake -S . -B "$B" > "$B/imgui.cfg" 2>&1; echo "cfg=$?"
cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"; grep -n 'warning:' "$B/imgui.build" | grep -v '_deps' | head
ctest --test-dir "$B" -R '^test_imgui_' --output-on-failure --timeout 120 > "$B/imgui.ctest" 2>&1; echo "ctest=$?"; grep -E 'tests passed|Failed|\*\*\*' "$B/imgui.ctest"
```

Expected: `cfg=0`, `build=0`, no `warning:` line from a fork file, `ctest=0`, `100% tests passed, 0 tests failed out of 2`.

- [ ] **Step 8: Prove the checks with mutants**

Each call must print `KILLED` on its first line and exit 0.

```bash
bash ~/.claude/skills/writing-plans/mutate.sh --run "cmake --build $B --target test_imgui_backend > /dev/null && $B/tests/test_imgui_backend init" \
    --expect '^FAIL: Shutdown clears the flags' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'io.BackendFlags &= ~(ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures);' 'io.BackendFlags &= ~ImGuiBackendFlags_RendererHasVtxOffset;'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$PWD/tools/write_imgui_spirv.py --check" \
    --expect '^FAIL: utility/src/imgui_impl_nographicsapi_spirv.h differs' \
    --edit utility/src/imgui_impl_nographicsapi.slang 'input.color * texture.Sample' 'input.color.bgra * texture.Sample'
```

- [ ] **Step 9: Configure with the option OFF and check that nothing is fetched**

```bash
C=$(mktemp -d /tmp/nga-imgui.XXXX)
cmake -S . -B "$C" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$C/imgui.cfg" 2>&1; echo "cfg=$?"
test -d "$C/_deps/imgui-src" && echo fetched || echo "not fetched"; grep -c '^add_test(\[=\[test_imgui' "$C/tests/CTestTestfile.cmake"
tmp-rm "$C"
```

Expected: `cfg=0`, `not fetched`, `0`. Run on `$B` (option ON, Step 7), the same `grep -c` prints `2`: `test_imgui_backend_init` and `test_imgui_spirv_embedded`.

- [ ] **Step 10: Commit**

```bash
git add CMakeLists.txt cmake/NoGraphicsAPI_imgui.cmake utility/CMakeLists.txt utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h \
  utility/src/imgui_impl_nographicsapi.cpp utility/src/imgui_impl_nographicsapi.slang utility/src/imgui_impl_nographicsapi_shared.h \
  utility/src/imgui_impl_nographicsapi_spirv.h tools/write_imgui_spirv.py tests/CMakeLists.txt tests/imgui_backend_test.cpp
git commit -m "feat(imgui): ImGui backend target, shader and Init/Shutdown (nga-col.16)"
```

Keep `$B` for Task 2 when the same session runs it. Otherwise `tmp-rm "$B"`. The logs are inside it.

---

### Task 2: UpdateTextures: create, update and destroy

**Status:** specified
**Spec-base:** ffd9f2ab6b7442dcfbe0cb0051d84d0edb078d89

**Deliverable:** `ImGui_ImplNoGraphicsAPI_UpdateTextures` handles `WantCreate`, `WantUpdates` and `WantDestroy` for every texture of `ImDrawData::Textures`, with staging from the caller's bump allocator, and destroys a texture only when `UnusedFrames >= framesInFlight`.

**Acceptance criteria:**
- `test_imgui_backend_lifecycle` passes with 0 validation messages.
- The font atlas gets slot 1 and status OK on the first frame. A user RGBA32 texture gets slot 2. An Alpha8 texture reaches OK.
- An update of a rect returns the texture to OK.
- With `framesInFlight = 2`, a texture whose `WantDestroyNextFrame` is set is still alive (status `WantDestroy`, slot 2) after one frame, and `Destroyed` with `ImTextureID_Invalid` after the second frame.
- A texture created after that destruction reuses slot 2.
- Shutdown with live textures sets their `TexID` to `ImTextureID_Invalid`, and `destroy_device` reports no leaked object (the validation regex of the test).

**Files:**
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` (append one declaration)
- Modify: `utility/src/imgui_impl_nographicsapi.cpp` (add `upload_rect` in the anonymous namespace, add `ImGui_ImplNoGraphicsAPI_UpdateTextures` at the end; add `#include <string.h>`)
- Modify: `tests/CMakeLists.txt` (`init` becomes `init lifecycle` in the `foreach`)
- Test: `tests/imgui_backend_test.cpp`

**Interfaces:**
- Consumes: `BackendData`, `TextureSlot`, `release_texture` (source: Task 1 Produces). `check`, `TestCase`, `test_cases` (source: Task 1 Produces). `gpu::BumpAllocator::allocate(uint64)` returning `GpuCpuRange<byte>`, `gpu::gpu_range`, `gpu::copy_memory_to_texture`, `gpu::initialize_texture`, `gpu::write_texture_descriptor`, `gpu::barrier` (source: existing).
- Produces:
  - `void ImGui_ImplNoGraphicsAPI_UpdateTextures(ImDrawData* data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump);`
  - In the backend source, file-local: `void upload_rect(gpu::CommandBuffer* commands, gpu::BumpAllocator& bump, gpu::Texture* destination, ImTextureData* texture, ImTextureRect rect) noexcept`.
  - Test file: `struct Fixture { gpu::Device* device; gpu::CommandPool* pool; gpu::GpuHeap staging; gpu::TimelinePoint completion; }`, `constexpr uint64 staging_bytes`, `bool create_fixture(Fixture& fixture, gpu::Device* device) noexcept`, `void destroy_fixture(Fixture& fixture) noexcept`, `void run_frame(Fixture& fixture) noexcept` (one ImGui frame at 256x160, UpdateTextures, submit, wait).

**Assumptions:**
- A1: `ImTextureDataUpdateNewFrame` turns `WantDestroyNextFrame` into `WantDestroy` at `ImGui::NewFrame` and then increments `UnusedFrames`, which starts at 0 and never resets (source: `imgui_draw.cpp` of v1.93.0-docking, observed 2026-10-28).
- A2: `ImTextureData::Create` sets `WantCreate` and allocates zeroed pixels. `ImTextureDataUpdateNewFrame` clears `Updates` only for a texture in status OK (source: `imgui_draw.cpp`).
- A3: `ImGui::RegisterUserTexture` and `UnregisterUserTexture` are declared in `imgui_internal.h`, and `ImGui::GetPlatformIO().Textures` holds the user textures after `ImGui::Render` (source: `imgui.cpp` `UpdateTexturesEndFrame`).
- A4: Every destroy function of NoGraphicsAPI accepts a null or empty handle (source: `src/NoGraphicsAPI.cpp` on `main`).
- A5: Queue 0 is a general queue, so texture copies need no granularity alignment (source: `DeviceCaps` comment in `NoGraphicsAPI.hpp`).

- [ ] **Step 1: Write the failing test**

In `tests/imgui_backend_test.cpp`, add `#include <imgui_internal.h>` after the backend include. In the anonymous namespace, after `test_init`, add:

```cpp
constexpr uint64 staging_bytes = 4ull << 20;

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
    fixture = {};
}

// One ImGui frame: the texture requests are recorded, submitted and finished before it returns.
void run_frame(Fixture& fixture) noexcept
{
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(256.0f, 160.0f);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui_ImplNoGraphicsAPI_NewFrame();
    ImGui::NewFrame();
    ImGui::Render();
    gpu::BumpAllocator bump(fixture.staging.range);
    gpu::reset_command_pool(fixture.pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
    ImGui_ImplNoGraphicsAPI_UpdateTextures(ImGui::GetDrawData(), commands, bump);
    gpu::end_commands(commands);
    ++fixture.completion.value;
    gpu::submit(fixture.device, {.commands = {commands}, .completion = fixture.completion});
    gpu::wait_timeline(fixture.completion);
}

int test_lifecycle(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    if (!create_fixture(fixture, device))
    {
        destroy_fixture(fixture);
        return check(false, "the fixture is created");
    }
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = gpu::Format::rgba8_unorm, .framesInFlight = 2};
    if (!ImGui_ImplNoGraphicsAPI_Init(&info))
    {
        destroy_fixture(fixture);
        return check(false, "Init returns true");
    }
    int failures = 0;

    run_frame(fixture);
    ImTextureData* atlas = ImGui::GetIO().Fonts->TexData;
    failures += check(atlas->Status == ImTextureStatus_OK && atlas->TexID == 1, "the font atlas is created in slot 1");

    ImTextureData user;
    user.Create(ImTextureFormat_RGBA32, 4, 4);
    ImGui::RegisterUserTexture(&user);
    run_frame(fixture);
    failures += check(user.Status == ImTextureStatus_OK && user.TexID == 2, "a user texture is created in slot 2");

    const ImTextureRect rect{.x = 1, .y = 1, .w = 2, .h = 2};
    user.Updates.push_back(rect);
    user.UpdateRect = rect;
    user.SetStatus(ImTextureStatus_WantUpdates);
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
```

Add the row `{.name = "lifecycle", .run = test_lifecycle},` to `test_cases`. In `tests/CMakeLists.txt`, change `foreach(imgui_case IN ITEMS init)` to `foreach(imgui_case IN ITEMS init lifecycle)`.

- [ ] **Step 2: Run the build to verify it fails**

When `$B` from Task 1 is gone, make it again: `B=$(mktemp -d /tmp/nga-imgui.XXXX)`, then the configure command of Task 1 Step 3 (it now ends with `cfg=0`).

```bash
cmake -S . -B "$B" > "$B/imgui.cfg" 2>&1; cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"; grep -n 'ImGui_ImplNoGraphicsAPI_UpdateTextures' "$B/imgui.build" | head -2
```

Expected: `build=1`, with an error that `ImGui_ImplNoGraphicsAPI_UpdateTextures` is undeclared.

- [ ] **Step 3: Write the implementation**

Append to `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`:

```cpp
// Record outside a render pass, before RenderDrawData. Creates, updates and destroys the textures of data->Textures.
// The staging bytes come from bump: a new texture costs width * height * 4 bytes.
IMGUI_IMPL_API void ImGui_ImplNoGraphicsAPI_UpdateTextures(ImDrawData* data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump);
```

In `utility/src/imgui_impl_nographicsapi.cpp`, add `#include <string.h>` after `#include <assert.h>`, and in the anonymous namespace, after `release_texture`, add:

```cpp
// Packs the rect as RGBA8 into bump storage and records its copy. Alpha8 texels become white with that alpha.
void upload_rect(gpu::CommandBuffer* commands, gpu::BumpAllocator& bump, gpu::Texture* destination, ImTextureData* texture, ImTextureRect rect) noexcept
{
    const uint64 row_bytes = uint64(rect.w) * 4;
    const gpu::GpuCpuRange<byte> staging = bump.allocate(row_bytes * rect.h);
    assert(staging.size && "the bump allocator has no room for the texture bytes");
    for (uint32 y = 0; y < rect.h; ++y)
    {
        const byte* source = static_cast<const byte*>(texture->GetPixelsAt(rect.x, rect.y + int(y)));
        byte* row = staging.cpu + y * row_bytes;
        if (texture->Format == ImTextureFormat_RGBA32)
        {
            memcpy(row, source, size_t(row_bytes));
        }
        else
        {
            for (uint32 x = 0; x < rect.w; ++x)
            {
                row[x * 4 + 0] = 255;
                row[x * 4 + 1] = 255;
                row[x * 4 + 2] = 255;
                row[x * 4 + 3] = source[x];
            }
        }
    }
    gpu::copy_memory_to_texture(commands, gpu::gpu_range(staging), destination, {
        .offset = {.x = rect.x, .y = rect.y, .z = 0},
        .extent = {.x = rect.w, .y = rect.h, .z = 1},
    });
}
```

Append to the end of the file:

```cpp
void ImGui_ImplNoGraphicsAPI_UpdateTextures(ImDrawData* draw_data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump)
{
    BackendData* data = static_cast<BackendData*>(ImGui::GetIO().BackendRendererUserData);
    assert(data && draw_data && commands && "call ImGui_ImplNoGraphicsAPI_Init first");
    if (!draw_data->Textures) return;
    bool copied = false;
    for (ImTextureData* texture : *draw_data->Textures)
    {
        if (texture->Status == ImTextureStatus_WantCreate)
        {
            assert(texture->Width > 0 && texture->Height > 0 && data->free_count && "maxTextures is exhausted");
            const uint32 slot = data->free_slots[--data->free_count];
            const gpu::TextureDesc desc{
                .extent = {.x = uint32(texture->Width), .y = uint32(texture->Height), .z = 1},
                .format = gpu::Format::rgba8_unorm,
                .usage = gpu::TextureUsage::sampled | gpu::TextureUsage::transfer_destination,
            };
            TextureSlot& entry = data->slots[slot];
            entry.heap = gpu::create_texture_heap(data->device, gpu::get_texture_size_align(data->device, desc).size);
            entry.texture = gpu::create_texture(data->device, desc, entry.heap, 0);
            assert(entry.texture && "texture creation failed");
            gpu::initialize_texture(commands, entry.texture);
            gpu::write_texture_descriptor(data->textures, slot, entry.texture, gpu::TextureDescriptorType::sampled);
            upload_rect(commands, bump, entry.texture, texture,
                        {.x = 0, .y = 0, .w = uint16(texture->Width), .h = uint16(texture->Height)});
            texture->SetTexID(ImTextureID(slot));
            texture->SetStatus(ImTextureStatus_OK);
            copied = true;
        }
        else if (texture->Status == ImTextureStatus_WantUpdates)
        {
            gpu::Texture* destination = data->slots[uint32(texture->TexID)].texture;
            for (const ImTextureRect& rect : texture->Updates) upload_rect(commands, bump, destination, texture, rect);
            texture->SetStatus(ImTextureStatus_OK);
            copied = true;
        }
        else if (texture->Status == ImTextureStatus_WantDestroy && texture->UnusedFrames >= int(data->frames_in_flight))
        {
            release_texture(*data, texture);
        }
    }
    if (copied) gpu::barrier(commands, gpu::Stage::transfer, gpu::Access::transfer_write, gpu::Stage::fragment, gpu::Access::shader_read);
}
```

- [ ] **Step 4: Build and run the tests to verify they pass**

```bash
cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"; grep -n 'warning:' "$B/imgui.build" | grep -v '_deps' | head
ctest --test-dir "$B" -R '^test_imgui_' --output-on-failure --timeout 120 > "$B/imgui.ctest" 2>&1; echo "ctest=$?"; grep -E 'tests passed|Failed|\*\*\*' "$B/imgui.ctest"
```

Expected: `build=0`, no `warning:` line from a fork file, `ctest=0`, `100% tests passed, 0 tests failed out of 3`. Before Step 3 the same `ctest` reported no test, because the build failed.

- [ ] **Step 5: Prove the checks with mutants**

Each call must print `KILLED` on its first line and exit 0.

```bash
R="cmake --build $B --target test_imgui_backend > /dev/null && $B/tests/test_imgui_backend lifecycle"
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" --expect '^FAIL: a texture unused for one frame survives' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'texture->UnusedFrames >= int(data->frames_in_flight)' 'texture->UnusedFrames > 0'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" --expect '^FAIL: a new texture reuses the freed slot 2' \
    --edit utility/src/imgui_impl_nographicsapi.cpp '    data.free_slots[data.free_count++] = slot;' '    (void)slot;'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" --expect 'NoGraphicsAPI validation:|Validation Error' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'if (texture->RefCount == 1 && texture->TexID != ImTextureID_Invalid) release_texture(*data, texture);' 'if (false) release_texture(*data, texture);'
```

The third mutant shows that a texture left alive at Shutdown reaches the validation output, which the ctest regex turns into a failure. If it prints `SURVIVED`, the validation layer does not report the leak on this driver: record that in the bead notes and keep the `Shutdown destroys every live texture` check as the guard.

- [ ] **Step 6: Commit**

```bash
git add utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h utility/src/imgui_impl_nographicsapi.cpp tests/CMakeLists.txt tests/imgui_backend_test.cpp
git commit -m "feat(imgui): create, update and destroy ImGui textures (nga-col.16)"
```

---

### Task 3: RenderDrawData, the golden and the scissor case

**Status:** specified
**Spec-base:** 55906f382ba116b2b45e7e9139a35df1765f770f

**Deliverable:** `ImGui_ImplNoGraphicsAPI_RenderDrawData` draws `ImDrawData` into an open render pass, and a headless golden test of one known ImGui window passes with 0 validation messages.

**Acceptance criteria:**
- `test_imgui_backend_golden` passes: three frames of a 256x160 `rgba8_unorm` target cleared to a fixed color, with a window "Golden" at (8, 8), size (240, 144), flags NoMove, NoResize, NoCollapse, NoSavedSettings, holding `Text`, `Button`, `SliderFloat` at 0.5, `ColorButton`, and `ImGui::Image` of a 4x4 RGBA32 user texture with a known pattern that one `WantUpdates` rect changed. Every channel of every pixel of the third frame matches `tests/golden/imgui_backend.rgba` within 8.
- `test_imgui_backend golden <path>` writes the raw RGBA8 image to `<path>` and exits 0. The committed golden was written this way, and a PNG made from it was looked at and shows the window, the text, the button, the slider, the color button and the 4x4 pattern.
- `test_imgui_backend_scissor` passes with 0 validation messages: one window partly off the top-left corner and one partly off the bottom-right corner, and a pixel inside each visible part differs from the clear color.
- `ImDrawCmd::VtxOffset` is honored through the root vertex pointer, and `draw_indexed` gets `vertex_offset` 0. The index type follows `sizeof(ImDrawIdx)`.
- The scissor is `(ClipRect - DisplayPos) * FramebufferScale`, clamped to the framebuffer. A command with an empty scissor records no draw.
- A command with a `UserCallback` calls it. `ImGui::GetPlatformIO().DrawCallback_ResetRenderState`, set by Init to a backend identifier function and cleared by Shutdown, binds the PSO and the heaps again.
- A root is allocated only when the texture or the vertex pointer changes from the previous command.
- With `DisplaySize` zero or no command lists, the call records nothing.

**Files:**
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` (append one declaration)
- Modify: `utility/src/imgui_impl_nographicsapi.cpp` (`#include <math.h>`; `reset_render_state` and `bind_render_state` in the anonymous namespace; one line each in Init and Shutdown; `ImGui_ImplNoGraphicsAPI_RenderDrawData` at the end)
- Modify: `tests/imgui_backend_test.cpp` (`#include <stdlib.h>`; target constants; `new_frame` split out of `run_frame`; `RenderTarget`, `create_render_target`, `destroy_render_target`, `render_frame`, `pixel_differs`, `test_golden`, `count_callback`, `test_scissor`; two rows of `test_cases`)
- Modify: `tests/CMakeLists.txt` (the `foreach` of the imgui cases)
- Create: `tests/golden/imgui_backend.rgba` (binary, 163840 bytes, written by `test_imgui_backend golden <path>` in Step 6)

**Interfaces:**
- Consumes: `BackendData`, `ImGuiNgaRoot`, `ImGuiNgaVertex` (source: Task 1 Produces). `ImGui_ImplNoGraphicsAPI_UpdateTextures`, `Fixture`, `create_fixture`, `destroy_fixture`, `run_frame`, `staging_bytes` (source: Task 2 Produces). `check`, `TestCase` (source: Task 1 Produces). `gpu::begin_render_pass`, `gpu::set_scissor`, `gpu::bind_pso`, `gpu::set_texture_descriptor_heap`, `gpu::set_sampler_descriptor_heap`, `gpu::draw_indexed`, `gpu::copy_texture_to_memory` (source: existing).
- Produces:
  - `void ImGui_ImplNoGraphicsAPI_RenderDrawData(ImDrawData* data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump);`
  - Test cases `golden` and `scissor` in `test_cases`, and the CTest entries `test_imgui_backend_golden` (run with `WORKING_DIRECTORY` or an argument that finds the golden in the source tree) and `test_imgui_backend_scissor`.

**Assumptions:**
- A1: Slang lowers `SV_VertexID` to `VertexIndex - BaseVertex` (source: `spirv-dis` of the prototype vertex shader on 2026-10-28).
- A2: `begin_render_pass` resets the viewport and the scissor to the full render area (source: the comment above `set_viewport` in `NoGraphicsAPI.hpp`).
- A3: `ImGui::GetPlatformIO().DrawCallback_ResetRenderState` exists in v1.93.0-docking, and the macro `ImDrawCallback_ResetRenderState` is obsolete (source: `imgui.h`, `imgui.cpp` changelog entry 1.92.8).
- A4: The default font of v1.93.0-docking renders on the CPU, so the golden varies only through GPU rasterization and filtering.

- [ ] **Step 1: Make the scratch build directory**

Run every command of this task from the worktree root `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend`.

```bash
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
B=$(mktemp -d /tmp/nga-imgui.XXXX); echo "$B" > /tmp/nga-imgui-task3.path; echo "$B"
cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/imgui.cfg" 2>&1; echo "cfg=$?"
```

Expected: `b916186e66aa3c02b72c6ca17455516512ed8049`, the path, and `cfg=0`. Each Bash call runs in a new shell, so every later block reads the path back from `/tmp/nga-imgui-task3.path`.

- [ ] **Step 2: Write the failing tests**

All edits of this step are in `tests/imgui_backend_test.cpp`, except the last one.

(a) After `#include <stdio.h>`, add:

```cpp
#include <stdlib.h>
```

(b) Replace the line `constexpr uint64 staging_bytes = 4ull << 20;` with:

```cpp
constexpr uint64 staging_bytes = 4ull << 20;
constexpr uint32 target_width = 256;
constexpr uint32 target_height = 160;
constexpr uint64 target_bytes = uint64(target_width) * target_height * 4;
constexpr gpu::ClearColor clear_color{.x = 0.25f, .y = 0.5f, .z = 0.75f, .w = 1.0f};
constexpr ImGuiWindowFlags fixed_window_flags =
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
```

(c) Replace these lines at the start of `run_frame`, with its comment:

```cpp
// One ImGui frame: the texture requests are recorded, submitted and finished before it returns.
void run_frame(Fixture& fixture) noexcept
{
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(256.0f, 160.0f);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui_ImplNoGraphicsAPI_NewFrame();
    ImGui::NewFrame();
    ImGui::Render();
```

with:

```cpp
// Starts one ImGui frame on a 256x160 display.
void new_frame() noexcept
{
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(target_width), float(target_height));
    io.DeltaTime = 1.0f / 60.0f;
    ImGui_ImplNoGraphicsAPI_NewFrame();
    ImGui::NewFrame();
}

// One ImGui frame: the texture requests are recorded, submitted and finished before it returns.
void run_frame(Fixture& fixture) noexcept
{
    new_frame();
    ImGui::Render();
```

The rest of `run_frame` stays as it is. `test_lifecycle` behaves as before.

(d) Directly before `struct TestCase`, after the closing brace of `test_lifecycle`, add:

```cpp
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
    gpu::end_commands(commands);
    ++fixture.completion.value;
    gpu::submit(fixture.device, {.commands = {commands}, .completion = fixture.completion});
    gpu::wait_timeline(fixture.completion);
    return true;
}

void destroy_render_target(RenderTarget& target) noexcept
{
    gpu::destroy_render_view(target.view);
    gpu::destroy_texture(target.texture);
    gpu::destroy_texture_heap(target.heap);
    gpu::destroy_gpu_heap(target.readback);
    target = {};
}

// Ends the ImGui frame that new_frame began and draws it into the target, cleared to clear_color. The work is finished before it
// returns. With read_back, target.readback holds the bytes of the target afterwards.
void render_frame(Fixture& fixture, RenderTarget& target, bool read_back) noexcept
{
    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    gpu::BumpAllocator bump(fixture.staging.range);
    gpu::reset_command_pool(fixture.pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(fixture.pool);
    ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bump);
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
    gpu::end_commands(commands);
    ++fixture.completion.value;
    gpu::submit(fixture.device, {.commands = {commands}, .completion = fixture.completion});
    gpu::wait_timeline(fixture.completion);
}

// True when a channel of the pixel (x, y) of the read-back target differs by more than 8 from the pixel (reference_x, reference_y).
bool pixel_differs(const RenderTarget& target, uint32 x, uint32 y, uint32 reference_x, uint32 reference_y) noexcept
{
    const uint8* pixel = target.readback.range.cpu + (uint64(y) * target_width + x) * 4;
    const uint8* reference = target.readback.range.cpu + (uint64(reference_y) * target_width + reference_x) * 4;
    for (uint32 channel = 0; channel < 4; ++channel)
        if (abs(int(pixel[channel]) - int(reference[channel])) > 8) return true;
    return false;
}

// Without golden_output, the third frame is compared with golden/imgui_backend.rgba, relative to the working directory.
// With golden_output, the third frame is written to that path instead.
int test_golden(gpu::Device* device, const char* golden_output) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!create_fixture(fixture, device) || !create_render_target(fixture, target, gpu::Format::rgba8_unorm))
    {
        destroy_render_target(target);
        destroy_fixture(fixture);
        return check(false, "the fixture and the render target are created");
    }
    // An Alpha8 atlas draws the same pixels as the default RGBA32 one, and takes the Alpha8 path of the texture upload.
    ImGui::GetIO().Fonts->TexDesiredFormat = ImTextureFormat_Alpha8;
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = gpu::Format::rgba8_unorm};
    if (!ImGui_ImplNoGraphicsAPI_Init(&info))
    {
        destroy_render_target(target);
        destroy_fixture(fixture);
        return check(false, "Init returns true");
    }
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
            const ImTextureRect rect{.x = 1, .y = 1, .w = 2, .h = 2};
            for (int y = 1; y < 3; ++y)
                for (int x = 1; x < 3; ++x)
                {
                    uint8* pixel = static_cast<uint8*>(user.GetPixelsAt(x, y));
                    pixel[0] = 255;
                    pixel[1] = 255;
                    pixel[2] = 0;
                }
            user.Updates.push_back(rect);
            user.UpdateRect = rect;
            user.SetStatus(ImTextureStatus_WantUpdates);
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
        failures += check(rows == target_height && differing == 0, "the third frame matches the golden within 8");
    }

    ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui::UnregisterUserTexture(&user);
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

void count_callback(const ImDrawList*, const ImDrawCmd* command) noexcept
{
    ++*static_cast<uint32*>(command->UserCallbackData);
}

int test_scissor(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!create_fixture(fixture, device) || !create_render_target(fixture, target, gpu::Format::rgba8_unorm))
    {
        destroy_render_target(target);
        destroy_fixture(fixture);
        return check(false, "the fixture and the render target are created");
    }
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = gpu::Format::rgba8_unorm};
    if (!ImGui_ImplNoGraphicsAPI_Init(&info))
    {
        destroy_render_target(target);
        destroy_fixture(fixture);
        return check(false, "Init returns true");
    }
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
        ImGui::End();
        ImGui::SetNextWindowPos(ImVec2(176.0f, 100.0f));
        ImGui::SetNextWindowSize(ImVec2(120.0f, 90.0f));
        ImGui::Begin("Bottom right", nullptr, fixed_window_flags);
        ImGui::GetWindowDrawList()->AddCallback(count_callback, &callback_count);
        ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
        ImGui::Text("Bottom right");
        ImGui::End();
        render_frame(fixture, target, frame == 2);
    }
    // (30, 130) is covered by nothing, so it holds the clear color.
    failures += check(pixel_differs(target, 20, 20, 30, 130), "the window off the top-left corner is drawn");
    failures += check(pixel_differs(target, 230, 140, 30, 130), "the window off the bottom-right corner is drawn");
    failures += check(pixel_differs(target, 125, 75, 30, 130), "a rect whose clip rect exceeds the target is drawn");
    failures += check(callback_count == 3, "RenderDrawData calls the user callback once in each frame");

    ImGui_ImplNoGraphicsAPI_Shutdown();
    failures += check(ImGui::GetPlatformIO().DrawCallback_ResetRenderState == nullptr, "Shutdown clears DrawCallback_ResetRenderState");
    destroy_render_target(target);
    destroy_fixture(fixture);
    return failures ? 1 : 0;
}

```

(e) In `test_cases`, after the row `{.name = "lifecycle", .run = test_lifecycle},`, add:

```cpp
    {.name = "golden", .run = test_golden},
    {.name = "scissor", .run = test_scissor},
```

(f) In `tests/CMakeLists.txt`, replace:

```cmake
    foreach(imgui_case IN ITEMS init lifecycle)
        add_test(NAME test_imgui_backend_${imgui_case} COMMAND test_imgui_backend ${imgui_case})
```

with:

```cmake
    # golden reads golden/imgui_backend.rgba relative to this directory.
    foreach(imgui_case IN ITEMS init lifecycle golden scissor)
        add_test(NAME test_imgui_backend_${imgui_case} COMMAND test_imgui_backend ${imgui_case} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
```

The `set_tests_properties` line and `endforeach()` stay as they are.

- [ ] **Step 3: Run the build to verify it fails**

```bash
B=$(cat /tmp/nga-imgui-task3.path)
cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"; grep -n 'ImGui_ImplNoGraphicsAPI_RenderDrawData' "$B/imgui.build" | head -2
```

Expected: `build=1`, with `error: use of undeclared identifier 'ImGui_ImplNoGraphicsAPI_RenderDrawData'` in `tests/imgui_backend_test.cpp`. Before Step 2 the same build printed `build=0`.

- [ ] **Step 4: Write the implementation**

(a) Append to `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`:

```cpp
// Record inside a render pass on a color target of InitInfo::colorFormat, after UpdateTextures. One draw_indexed for each ImDrawCmd.
// The bytes come from bump: TotalVtxCount * 20 bytes of vertices, TotalIdxCount * sizeof(ImDrawIdx) bytes of indices, and 32 bytes
// for each root, each allocation rounded up to 16 bytes. A new root starts when the texture or the vertex offset changes.
// It leaves the backend PSO, the backend texture and sampler descriptor heaps and the last scissor bound.
IMGUI_IMPL_API void ImGui_ImplNoGraphicsAPI_RenderDrawData(ImDrawData* data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump);
```

In `utility/src/imgui_impl_nographicsapi.cpp`:

(b) After `#include <assert.h>`, add:

```cpp
#include <math.h>
```

(c) In the anonymous namespace, after the closing brace of `upload_rect` and before `} // namespace`, add:

```cpp
// The value of ImGui::GetPlatformIO().DrawCallback_ResetRenderState. RenderDrawData compares against it and never calls it.
void reset_render_state(const ImDrawList*, const ImDrawCmd*) noexcept
{
}

void bind_render_state(const BackendData& data, gpu::CommandBuffer* commands) noexcept
{
    gpu::set_texture_descriptor_heap(commands, data.textures);
    gpu::set_sampler_descriptor_heap(commands, data.samplers);
    gpu::bind_pso(commands, data.pso);
}
```

(d) In `ImGui_ImplNoGraphicsAPI_Init`, directly after the line `io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;`, add:

```cpp
    ImGui::GetPlatformIO().DrawCallback_ResetRenderState = reset_render_state;
```

(e) In `ImGui_ImplNoGraphicsAPI_Shutdown`, directly after the line `delete data;`, add:

```cpp
    ImGui::GetPlatformIO().DrawCallback_ResetRenderState = nullptr;
```

(f) Append to the end of the file:

```cpp
void ImGui_ImplNoGraphicsAPI_RenderDrawData(ImDrawData* draw_data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump)
{
    const BackendData* data = static_cast<const BackendData*>(ImGui::GetIO().BackendRendererUserData);
    assert(data && draw_data && commands && "call ImGui_ImplNoGraphicsAPI_Init first");
    const float framebuffer_width = draw_data->DisplaySize.x * draw_data->FramebufferScale.x;
    const float framebuffer_height = draw_data->DisplaySize.y * draw_data->FramebufferScale.y;
    if (framebuffer_width <= 0.0f || framebuffer_height <= 0.0f || draw_data->CmdLists.Size == 0) return;

    gpu::GpuCpuRange<ImGuiNgaVertex> vertices{};
    gpu::GpuCpuRange<ImDrawIdx> indices{};
    if (draw_data->TotalVtxCount > 0)
    {
        vertices = bump.allocate<ImGuiNgaVertex>(uint64(draw_data->TotalVtxCount));
        indices = bump.allocate<ImDrawIdx>(uint64(draw_data->TotalIdxCount));
        assert(vertices.size && indices.size && "the bump allocator has no room for the vertices and indices");
        ImGuiNgaVertex* vertex_cursor = vertices.cpu;
        ImDrawIdx* index_cursor = indices.cpu;
        for (const ImDrawList* list : draw_data->CmdLists)
        {
            memcpy(vertex_cursor, list->VtxBuffer.Data, size_t(list->VtxBuffer.Size) * sizeof(ImDrawVert));
            memcpy(index_cursor, list->IdxBuffer.Data, size_t(list->IdxBuffer.Size) * sizeof(ImDrawIdx));
            vertex_cursor += list->VtxBuffer.Size;
            index_cursor += list->IdxBuffer.Size;
        }
    }

    constexpr gpu::IndexType index_type = sizeof(ImDrawIdx) == 2 ? gpu::IndexType::uint16 : gpu::IndexType::uint32;
    const float2 scale{.x = 2.0f / draw_data->DisplaySize.x, .y = 2.0f / draw_data->DisplaySize.y};
    const float2 translate{.x = -1.0f - draw_data->DisplayPos.x * scale.x, .y = -1.0f - draw_data->DisplayPos.y * scale.y};
    const ImVec2 clip_offset = draw_data->DisplayPos;
    const ImVec2 clip_scale = draw_data->FramebufferScale;
    bind_render_state(*data, commands);

    // The vertex pointer carries the vertex offset, because SV_VertexID excludes the base vertex of draw_indexed.
    const ImGuiNgaRoot* root = nullptr;
    uint32 root_texture = 0;
    const ImGuiNgaVertex* root_vertices = nullptr;
    uint32 vertex_base = 0;
    uint32 index_base = 0;
    for (const ImDrawList* list : draw_data->CmdLists)
    {
        for (const ImDrawCmd& command : list->CmdBuffer)
        {
            if (command.UserCallback)
            {
                if (command.UserCallback == reset_render_state) bind_render_state(*data, commands);
                else command.UserCallback(list, &command);
                continue;
            }
            const float min_x = fmaxf((command.ClipRect.x - clip_offset.x) * clip_scale.x, 0.0f);
            const float min_y = fmaxf((command.ClipRect.y - clip_offset.y) * clip_scale.y, 0.0f);
            const float max_x = fminf((command.ClipRect.z - clip_offset.x) * clip_scale.x, framebuffer_width);
            const float max_y = fminf((command.ClipRect.w - clip_offset.y) * clip_scale.y, framebuffer_height);
            if (max_x <= min_x || max_y <= min_y) continue;
            gpu::set_scissor(commands, {.x = int32(min_x), .y = int32(min_y), .width = uint32(max_x - min_x), .height = uint32(max_y - min_y)});

            const uint32 texture = uint32(command.GetTexID());
            ImGuiNgaVertex* command_vertices = vertices.gpu + vertex_base + command.VtxOffset;
            if (!root || texture != root_texture || command_vertices != root_vertices)
            {
                const gpu::GpuCpuRange<ImGuiNgaRoot> allocation = bump.allocate<ImGuiNgaRoot>();
                assert(allocation.size && "the bump allocator has no room for a root");
                *allocation.cpu = {.vertices = command_vertices, .texture = texture, .srgb = data->srgb, .scale = scale, .translate = translate};
                root = allocation.gpu;
                root_texture = texture;
                root_vertices = command_vertices;
            }
            gpu::draw_indexed(commands, root, gpu::gpu_range(indices), index_type, command.ElemCount, 1, index_base + command.IdxOffset, 0);
        }
        vertex_base += uint32(list->VtxBuffer.Size);
        index_base += uint32(list->IdxBuffer.Size);
    }
}
```

- [ ] **Step 5: Build, run the scissor case, and see the golden case fail for its missing image**

```bash
B=$(cat /tmp/nga-imgui-task3.path)
cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"; grep -n 'warning:' "$B/imgui.build" | grep -v '_deps' | grep 'imgui'
"$B/tests/test_imgui_backend" scissor; echo "scissor=$?"
(cd tests && "$B/tests/test_imgui_backend" golden); echo "golden=$?"
```

Expected: `build=0`, no `warning:` line that names an imgui file of the fork, `ImGui backend scissor: passed`, `scissor=0`, then these lines and `golden=1`:

```
FAIL: golden/imgui_backend.rgba holds 256x160 RGBA8 pixels
FAIL: the third frame matches the golden within 8
ImGui backend golden: failed
```

A `warning:` line from `src/NoGraphicsAPI.cpp` is upstream code and not a finding.

- [ ] **Step 6: Write the golden image and look at it**

```bash
B=$(cat /tmp/nga-imgui-task3.path)
mkdir -p tests/golden
"$B/tests/test_imgui_backend" golden "$PWD/tests/golden/imgui_backend.rgba"; echo "write=$?"; stat -c %s tests/golden/imgui_backend.rgba
python3 - tests/golden/imgui_backend.rgba "$B/imgui_backend.png" <<'EOF'
import struct, sys, zlib
width, height = 256, 160
data = open(sys.argv[1], 'rb').read()
assert len(data) == width * height * 4, len(data)
rows = b''.join(b'\0' + data[y * width * 4:(y + 1) * width * 4] for y in range(height))
def chunk(kind, body):
    return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
header = struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))
print('png=0')
EOF
```

Expected: `ImGui backend golden: passed`, `write=0`, `163840`, `png=0`.

Open `$B/imgui_backend.png` with the Read tool and look at it. It must show, on a light blue background: a dark window with the title bar "Golden"; the text "NoGraphicsAPI"; a blue "Button"; a slider that shows "0.500" and the label "Slider"; an orange square; and, to the right of the square, a 32x32 image with red, green, blue and white columns, blurred by linear filtering, with a yellow center. If any of these is missing, stop and report the PNG: do not commit the golden.

- [ ] **Step 7: Run every imgui test**

```bash
B=$(cat /tmp/nga-imgui-task3.path)
ctest --test-dir "$B" -R '^test_imgui_' --output-on-failure --timeout 120 > "$B/imgui.ctest" 2>&1; echo "ctest=$?"; grep -E 'tests passed|Failed|\*\*\*' "$B/imgui.ctest"
ctest --test-dir "$B" -R '^test_imgui_backend_golden$' --repeat until-fail:3 --timeout 120 > "$B/imgui.repeat" 2>&1; echo "repeat=$?"; grep -E 'tests passed|Failed' "$B/imgui.repeat"
```

Expected: `ctest=0`, `100% tests passed, 0 tests failed out of 5`, `repeat=0`, `100% tests passed, 0 tests failed out of 1`. Before Step 6 the first command reported `80% tests passed, 1 tests failed out of 5`, with `test_imgui_backend_golden` failed.

- [ ] **Step 8: Prove the checks with mutants**

Give each Bash call a 600000 ms timeout. Each call must print `KILLED` on its first line and exit 0.

```bash
B=$(cat /tmp/nga-imgui-task3.path)
G="cmake --build $B --target test_imgui_backend > /dev/null && cd tests && $B/tests/test_imgui_backend golden"
bash ~/.claude/skills/writing-plans/mutate.sh --run "$G" --expect '^FAIL: the third frame matches the golden within 8' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'row[x * 4 + 0] = 255;' 'row[x * 4 + 0] = 0;'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$G" --expect '^FAIL: the third frame matches the golden within 8' \
    --edit utility/src/imgui_impl_nographicsapi.cpp '.offset = {.x = rect.x, .y = rect.y, .z = 0}' '.offset = {.x = 0, .y = 0, .z = 0}'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$G" --expect '^FAIL: the third frame matches the golden within 8' \
    --edit utility/src/imgui_impl_nographicsapi.cpp '!root || texture != root_texture || command_vertices != root_vertices' '!root || command_vertices != root_vertices'
```

The first mutant breaks the Alpha8 expansion of the font atlas, the second puts the update rect of the user texture at (0, 0), and the third keeps the font atlas root for the `Image` command.

```bash
B=$(cat /tmp/nga-imgui-task3.path)
S="cmake --build $B --target test_imgui_backend > /dev/null && $B/tests/test_imgui_backend scissor"
bash ~/.claude/skills/writing-plans/mutate.sh --run "$S" --expect '^FAIL: the window off the (top-left|bottom-right) corner is drawn' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'vertices.gpu + vertex_base + command.VtxOffset' 'vertices.gpu + command.VtxOffset'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$S" --expect '^FAIL: RenderDrawData calls the user callback once in each frame' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'else command.UserCallback(list, &command);' 'else (void)list;'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$S" --expect '^FAIL: Init sets DrawCallback_ResetRenderState' \
    --edit utility/src/imgui_impl_nographicsapi.cpp '    ImGui::GetPlatformIO().DrawCallback_ResetRenderState = reset_render_state;' ''
bash ~/.claude/skills/writing-plans/mutate.sh --run "$S" --expect '^FAIL: Shutdown clears DrawCallback_ResetRenderState' \
    --edit utility/src/imgui_impl_nographicsapi.cpp '    ImGui::GetPlatformIO().DrawCallback_ResetRenderState = nullptr;' ''
```

The Init mutant also ends the run with an assert in `ImDrawList::AddCallback`, because the callback is null. The `FAIL:` line comes first, so the verdict is still `KILLED`.

The scissor clamp and the empty-scissor skip are proven by the validation layer, which the CTest regex turns into a failure:

```bash
B=$(cat /tmp/nga-imgui-task3.path)
V="cmake --build $B --target test_imgui_backend > /dev/null && ctest --test-dir $B -R test_imgui_backend_scissor --output-on-failure"
bash ~/.claude/skills/writing-plans/mutate.sh --run "$V" --expect 'Validation Error|NoGraphicsAPI validation:' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'fmaxf((command.ClipRect.x - clip_offset.x) * clip_scale.x, 0.0f)' '(command.ClipRect.x - clip_offset.x) * clip_scale.x'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$V" --expect 'Validation Error|NoGraphicsAPI validation:' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'if (max_x <= min_x || max_y <= min_y) continue;' 'if (false) continue;'
```

The first gives `set_scissor` the offset -64. The second records the circle whose clip rect lies outside the target, with a width that wraps around, so the offset plus the extent overflows.

- [ ] **Step 9: Commit**

```bash
git add utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h utility/src/imgui_impl_nographicsapi.cpp tests/imgui_backend_test.cpp tests/CMakeLists.txt \
  tests/golden/imgui_backend.rgba
git commit -m "feat(imgui): draw ImGui draw data, with a golden test and a scissor test (nga-col.16)"
```

End the message with the attribution lines your session carries.

- [ ] **Step 10: Remove the scratch build directory**

```bash
B=$(cat /tmp/nga-imgui-task3.path)
tmp-rm "$B" /tmp/nga-imgui-task3.path; echo "rm=$?"
```

Expected: `rm=0`. The build logs and the PNG were inside `$B`.

---

### Task 4: sRGB check and documentation

**Status:** specified
**Spec-base:** e4f4c77b78b023558a401f045e97e3915bace612

**Deliverable:** A test shows that an `_srgb` target gets linearized vertex colors, and `docs/imgui.md` documents the backend.

**Acceptance criteria:**
- `test_imgui_backend_srgb` passes with 0 validation messages: a quad of one opaque color drawn with the font atlas white texel into an `rgba8_srgb` target reads back as the input bytes of that color, within 1 for each channel. With the `srgb` root field forced to 0 (a mutant), the same check fails.
- `docs/imgui.md` describes, in Simplified Technical English and within the documentation guidelines of AGENTS.md: the option, `NOGRAPHICSAPI_IMGUI_TARGET`, the call order (NewFrame, UpdateTextures outside the render pass, RenderDrawData inside it), the `framesInFlight` contract, the bump budget of a new texture, `ImTextureID` as the descriptor slot with slot 0 empty, the heap bindings that RenderDrawData leaves bound, the sRGB behavior, Vulkan only, and `tools/write_imgui_spirv.py`.
- `README.md` links `docs/imgui.md` where it lists the other documents.

**Files:**
- Modify: `tests/imgui_backend_test.cpp` (`test_srgb` above `struct TestCase`; one row of `test_cases`)
- Modify: `tests/CMakeLists.txt` (the `foreach` of the imgui cases)
- Create: `docs/imgui.md`
- Modify: `README.md` (one line of the "Documentation" list)

**Interfaces:**
- Consumes: `ImGui_ImplNoGraphicsAPI_RenderDrawData`, the render-pass and readback helpers of the test file (source: Task 3 Produces). `BackendData::srgb` (source: Task 1 Produces).
- Produces: the test case `srgb` and the CTest entry `test_imgui_backend_srgb`. `docs/imgui.md`.

**Assumptions:**
- A1: The font atlas holds an opaque white texel at `ImFontAtlas::TexUvWhitePixel` (source: imgui `ImDrawList::PrimRect` uses it for solid fills).
- A2: `README.md` lists the documents of `docs/` (source: to check at dispatch; if it does not, the task links nothing and records that).
- A3 (added at dispatch): `bind_render_state` sets the viewport to the framebuffer size, so `RenderDrawData` leaves the viewport set as well as the PSO, the heaps and the last scissor (source: Task 3 review fix `e4f4c77`).
- A4 (added at dispatch): `BackendData::srgb` is 1 only for `r8_srgb`, `rg8_srgb`, `rgba8_srgb` and `bgra8_srgb`. A float target gets no conversion, and the docs say so (source: Task 1 review finding; `ImGui_ImplNoGraphicsAPI_Init` in `utility/src/imgui_impl_nographicsapi.cpp`).

The sRGB conversion landed in Task 1, so the new test passes as soon as it exists. The red half of its TDD cycle is Step 4: two mutants that
turn the conversion off must each make the check fail.

- [ ] **Step 1: Make the scratch build directory**

Run every command of this task from the worktree root `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend`.

```bash
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
B=$(mktemp -d /tmp/nga-imgui.XXXX); echo "$B" > /tmp/nga-imgui-task4.path; echo "$B"
cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/imgui.cfg" 2>&1; echo "cfg=$?"
cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"
"$B/tests/test_imgui_backend" srgb; echo "srgb=$?"
```

Expected: `b916186e66aa3c02b72c6ca17455516512ed8049`, the path, `cfg=0`, `build=0`, then `unknown case: srgb` and `srgb=2`. This is the
state before the test exists. Each Bash call runs in a new shell, so every later block reads the path back from `/tmp/nga-imgui-task4.path`.

- [ ] **Step 2: Write the test**

(a) In `tests/imgui_backend_test.cpp`, insert this function directly above the line `struct TestCase`, after the closing brace of
`test_scissor` and its blank line:

```cpp
// One opaque quad, drawn with the white texel of the font atlas into an rgba8_srgb target. The backend converts the vertex color to
// linear and the target converts it back, so the target holds the bytes of the vertex color.
int test_srgb(gpu::Device* device, const char*) noexcept
{
    Fixture fixture{};
    RenderTarget target{};
    if (!create_fixture(fixture, device) || !create_render_target(fixture, target, gpu::Format::rgba8_srgb))
    {
        destroy_render_target(target);
        destroy_fixture(fixture);
        return check(false, "the fixture and the render target are created");
    }
    const ImGui_ImplNoGraphicsAPI_InitInfo info{.device = device, .colorFormat = gpu::Format::rgba8_srgb};
    if (!ImGui_ImplNoGraphicsAPI_Init(&info))
    {
        destroy_render_target(target);
        destroy_fixture(fixture);
        return check(false, "Init returns true");
    }

    // Mid values, because 0 and 255 read back the same with and without the conversion.
    const uint8 color[4] = {64, 128, 192, 255};
    for (uint32 frame = 0; frame < 2; ++frame)
    {
        new_frame();
        ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(32.0f, 32.0f), ImVec2(224.0f, 128.0f), IM_COL32(color[0], color[1], color[2], color[3]));
        render_frame(fixture, target, frame == 1);
    }
    // (128, 80) is the center of the quad.
    const uint8* pixel = target.readback.range.cpu + (uint64(80) * target_width + 128) * 4;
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

```

(b) In `test_cases` of the same file, replace:

```cpp
    {.name = "scissor", .run = test_scissor},
```

with:

```cpp
    {.name = "scissor", .run = test_scissor},
    {.name = "srgb", .run = test_srgb},
```

(c) In `tests/CMakeLists.txt`, replace:

```cmake
    foreach(imgui_case IN ITEMS init lifecycle golden scissor)
```

with:

```cmake
    foreach(imgui_case IN ITEMS init lifecycle golden scissor srgb)
```

The `add_test` and `set_tests_properties` lines in the loop stay as they are. They give the new entry `test_imgui_backend_srgb` the
`SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:"` of the other cases.

- [ ] **Step 3: Build and run the test**

```bash
B=$(cat /tmp/nga-imgui-task4.path)
cmake --build "$B" --target test_imgui_backend > "$B/imgui.build" 2>&1; echo "build=$?"; grep -n 'warning:' "$B/imgui.build" | grep -v '_deps' | grep 'imgui'
"$B/tests/test_imgui_backend" srgb; echo "srgb=$?"
ctest --test-dir "$B" -R '^test_imgui_backend_srgb$' --output-on-failure --timeout 120 > "$B/srgb.ctest" 2>&1; echo "ctest=$?"; grep -E 'tests passed|No tests were found|Failed|\*\*\*' "$B/srgb.ctest"
```

Expected: `build=0`, no `warning:` line that names an imgui file of the fork, `ImGui backend srgb: passed`, `srgb=0`, `ctest=0` and
`100% tests passed, 0 tests failed out of 1`. Before Step 2 the binary printed `unknown case: srgb` with `srgb=2` (Step 1), and the
`ctest` line printed `No tests were found!!!`. The build re-runs the configure, because `tests/CMakeLists.txt` changed.

A `warning:` line from `src/NoGraphicsAPI.cpp` is upstream code and not a finding. If the check fails, the `read back` line on stderr
gives the bytes. Stop and report them: do not widen the tolerance.

- [ ] **Step 4: Prove the check with mutants**

Give each Bash call a 600000 ms timeout. Each `mutate.sh` call must print `KILLED` on its first line and exit 0.

```bash
B=$(cat /tmp/nga-imgui-task4.path)
R="cmake --build $B --target test_imgui_backend > /dev/null && $B/tests/test_imgui_backend srgb"
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" --expect '^FAIL: an rgba8_srgb target reads back the vertex color within 1' \
    --edit utility/src/imgui_impl_nographicsapi.cpp '.srgb = data->srgb,' '.srgb = 0,'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" --expect '^FAIL: an rgba8_srgb target reads back the vertex color within 1' \
    --edit utility/src/imgui_impl_nographicsapi.cpp 'format == gpu::Format::rgba8_srgb ||' 'false ||'
```

The first mutant forces the `srgb` root field to 0, the mutant that the acceptance criteria name. The second one drops `rgba8_srgb` from
the formats that `Init` converts for. Under each mutant the `read back` line shows about `137 188 225 255`: the target encodes the
unconverted bytes as linear values, so they come back lighter.

- [ ] **Step 5: Run every imgui test**

```bash
B=$(cat /tmp/nga-imgui-task4.path)
ctest --test-dir "$B" -R '^test_imgui_' --output-on-failure --timeout 120 > "$B/imgui.ctest" 2>&1; echo "ctest=$?"; grep -E 'tests passed|Failed|\*\*\*' "$B/imgui.ctest"
```

Expected: `ctest=0` and `100% tests passed, 0 tests failed out of 6`. Before Step 2 the same command reported `out of 5`. The six are
the five imgui cases and `test_imgui_spirv_embedded`. A `test_imgui_spirv_embedded` that reports `Not Run` or `Skipped` on a host with a
different `slangc` counts as passed by CTest and is not a finding.

- [ ] **Step 6: Commit the test**

```bash
git add tests/imgui_backend_test.cpp tests/CMakeLists.txt
git commit -m "test(imgui): check that an _srgb target gets linearized vertex colors (nga-col.16)"
```

End the message with the attribution lines your session carries.

- [ ] **Step 7: Write the documentation**

Create `docs/imgui.md` with this content:

```markdown
# Dear ImGui renderer backend

`NoGraphicsAPI::ImGuiBackend` draws [Dear ImGui](https://github.com/ocornut/imgui) with NoGraphicsAPI.
The API is in [`imgui_impl_nographicsapi.h`](../utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h).
The backend sets `ImGuiBackendFlags_RendererHasTextures` and `ImGuiBackendFlags_RendererHasVtxOffset`.

## Build

The CMake option `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND` builds the target. It is `OFF` by default.
The backend links the imgui target that the cache variable `NOGRAPHICSAPI_IMGUI_TARGET` names. The default is `imgui`.
Define that target before you add NoGraphicsAPI. If the target does not exist, configure fails.
The tests and examples of this repository fetch Dear ImGui v1.93.0-docking when the target does not exist.
The backend is Vulkan only, because it embeds SPIR-V. With the option `ON`, configure fails on Apple platforms.
Do not define `IMGUI_USE_BGRA_PACKED_COLOR`. The shader reads `ImDrawVert::col` as RGBA8, and the backend does not compile with that define.

## Frame

`ImGui_ImplNoGraphicsAPI_Init` creates the PSO for `InitInfo::colorFormat`, the descriptor heaps and the sampler.
In each frame:

1. Call `ImGui_ImplNoGraphicsAPI_NewFrame`, the `NewFrame` of your platform backend, and `ImGui::NewFrame`.
2. Build the UI and call `ImGui::Render`.
3. Outside a render pass, call `ImGui_ImplNoGraphicsAPI_UpdateTextures` with `ImGui::GetDrawData()`.
   It records the creation, the upload and the destruction of textures. Vulkan does not allow copies in a render pass.
4. In a render pass on a color target of `InitInfo::colorFormat`, call `ImGui_ImplNoGraphicsAPI_RenderDrawData` with the same draw data.
   It records one `draw_indexed` for each `ImDrawCmd`.
5. Submit the command buffer.

At shutdown, call `wait_idle`, then `ImGui_ImplNoGraphicsAPI_Shutdown`. Shutdown destroys every texture that ImGui still holds.

## Frames in flight

Set `InitInfo::framesInFlight` to the largest number of frames that the GPU executes at the same time. The default is 2.
When ImGui asks to destroy a texture, the backend destroys it after `framesInFlight` frames that do not use it.
Build an ImGui frame, from `ImGui::NewFrame` to `RenderDrawData`, only for a frame that you submit.
For example, do not build a frame while the window is minimized. ImGui counts each built frame toward `ImTextureData::UnusedFrames`.
A frame that you build but do not submit can thus destroy a texture that an earlier frame still reads.

## Bump allocator budget

Both record calls take their bytes from your [`gpu::BumpAllocator`](../utility/include/NoGraphicsAPIUtility/bump_allocator.hpp).
Do not reset or reuse that memory until the GPU completes the frame.

| Call | Bytes |
| --- | --- |
| `UpdateTextures` | `width * height * 4` for each new texture, and `w * h * 4` for each rect of a texture update |
| `RenderDrawData` | `TotalVtxCount * 20` of vertices, `TotalIdxCount * sizeof(ImDrawIdx)` of indices, and 32 for each root |

Each allocation rounds up to 16 bytes. The largest single need is a new font atlas.
When ImGui grows the atlas, it asks for a new texture of the larger size.
An allocation that does not fit is a programmer error, and the backend asserts.

## Textures and root data

`ImTextureID` is the slot of the texture in the texture descriptor heap of the backend.
Slot 0 stays empty, because `ImTextureID_Invalid` is 0. The heap has `InitInfo::maxTextures + 1` slots.
`maxTextures` counts the font atlas and the user textures. The default is 64.
The backend creates each texture as `rgba8_unorm`, and expands an `ImTextureFormat_Alpha8` texture to white with that alpha.
To show your own image, put its pixels in an `ImTextureData` and register it with `ImGui::RegisterUserTexture`.
The backend has no call that adds a `gpu::Texture` that you create.

Each draw gets a 32-byte root, [`ImGuiNgaRoot`](../utility/src/imgui_impl_nographicsapi_shared.h): a GPU pointer to the vertices,
the texture slot, the sRGB flag, and the scale and translation of the display.
The vertex shader reads the vertices through the pointer, with no vertex input state.
The pointer includes `ImDrawCmd::VtxOffset`, because `SV_VertexID` excludes the base vertex of `draw_indexed`.

## Render state

`RenderDrawData` sets the viewport to the framebuffer size. It binds the backend PSO and the texture and sampler descriptor heaps of the backend.
It sets the scissor of each draw command. These bindings stay after the call.
Bind your own PSO, heaps, viewport and scissor again before you record more draws in the same command buffer.
A user callback of `ImDrawList::AddCallback` runs during the call. If the callback changes the state,
add `ImGui::GetPlatformIO().DrawCallback_ResetRenderState` after it. This callback binds the state of the backend again.

## sRGB targets

ImGui colors are sRGB values. With a `colorFormat` of `r8_srgb`, `rg8_srgb`, `rgba8_srgb` or `bgra8_srgb`,
the vertex shader converts the vertex colors to linear.
The target converts them back when it writes, so the pixels have the ImGui color values.
Only these four formats get the conversion. Other formats, float formats such as `rgba16_float` included, get the sRGB values unchanged.
On a linear target, for example an `rgba16_float` swapchain in the extended sRGB linear color space, the colors thus show lighter than in ImGui.
The conversion applies to vertex colors only. On an `_srgb` target, an `ImGui::Image` shows lighter than its texel bytes,
because the backend samples textures as `rgba8_unorm`.

## Shader

The shader is [`imgui_impl_nographicsapi.slang`](../utility/src/imgui_impl_nographicsapi.slang).
Its SPIR-V is embedded in `utility/src/imgui_impl_nographicsapi_spirv.h`, so a build needs no shader tools.
After you change the shader, run [`tools/write_imgui_spirv.py`](../tools/write_imgui_spirv.py) to write the header again.
It uses `slangc` and `spirv-val` from `PATH`, or the paths of `--slangc` and `--spirv-val`.
The test `test_imgui_spirv_embedded` runs the script with `--check`. The test fails when the header differs from a fresh compile.
It skips when `slangc` is not the version that the header records.
```

- [ ] **Step 8: Link the document from the README**

In `README.md`, under `## Documentation`, replace:

```markdown
- [Building and integration](docs/building.md)
```

with:

```markdown
- [Building and integration](docs/building.md)
- [Dear ImGui renderer backend](docs/imgui.md)
```

- [ ] **Step 9: Check the links and the topics of the documentation**

```bash
python3 - docs/imgui.md <<'EOF'
import re
import sys
from pathlib import Path
doc = Path(sys.argv[1])
text = doc.read_text()
links = [link.split('#')[0] for link in re.findall(r'\]\(([^)]+)\)', text) if not link.startswith('https://')]
missing = [link for link in links if not (doc.parent / link).is_file()]
topics = ['NOGRAPHICSAPI_BUILD_IMGUI_BACKEND', 'NOGRAPHICSAPI_IMGUI_TARGET', 'Outside a render pass', 'In a render pass on a color target',
          'framesInFlight', 'width * height * 4', 'ImTextureID_Invalid', 'texture and sampler descriptor heaps', 'sets the viewport',
          'Only these four formats', 'Vulkan only', 'write_imgui_spirv.py']
absent = [topic for topic in topics if topic not in text]
print(f'links={len(links)} missing={missing} topics={len(topics) - len(absent)}/{len(topics)} absent={absent}')
EOF
grep -c '](docs/imgui.md)' README.md
```

Expected: `links=5 missing=[] topics=12/12 absent=[]`, then `1`. Before Step 7 the script stopped with
`FileNotFoundError: [Errno 2] No such file or directory: 'docs/imgui.md'`. Before Step 8 the `grep -c` printed `0`.

- [ ] **Step 10: Commit the documentation**

```bash
git add docs/imgui.md README.md
git commit -m "docs(imgui): document the ImGui backend (nga-col.16)"
```

End the message with the attribution lines your session carries.

- [ ] **Step 11: Remove the scratch build directory**

```bash
B=$(cat /tmp/nga-imgui-task4.path)
tmp-rm "$B" /tmp/nga-imgui-task4.path; echo "rm=$?"
```

Expected: `rm=0`. The build logs were inside `$B`.

---

### Task 5: SDL3 example on the topic presentation-imgui

**Status:** specified
**Spec-base:** 910f4a45cf6772146e426ad721cf70ec900f4d34

**Deliverable:** On a new topic `presentation-imgui` (merge of `linux-wsi` and `imgui-backend`), `examples/imgui/` opens an SDL3 window on Linux and shows `ImGui::ShowDemoWindow` with mouse and keyboard input.

**Acceptance criteria:**
- The topic is created in the worktree `.worktrees/presentation-imgui` from `linux-wsi` by `git merge --no-ff imgui-backend`. The merge has no conflict, or its resolution is recorded in the merge message.
- `example_imgui` builds when `NOGRAPHICSAPI_BUILD_EXAMPLES` and `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND` are ON, and is skipped otherwise. It does not link `NoGraphicsAPI_example_support`, so the examples build of the Gate shows no new `FAILED:` line.
- SDL3 comes from `find_package(SDL3 REQUIRED CONFIG)`. imgui's `backends/imgui_impl_sdl3.cpp` compiles into the example.
- The device is created with `create_surface` through `SDL_Vulkan_CreateSurface`, `instance_extensions` from `SDL_Vulkan_GetInstanceExtensions`, `drawable_extent` from `SDL_GetWindowSizeInPixels`, and `swapchain_format` `bgra8_srgb`.
- The frame loop keeps two frames in flight with one command pool and one bump range for each, waits on the timeline before a slot is reused, calls `ImGui_ImplNoGraphicsAPI_UpdateTextures` before `begin_render_pass` and `ImGui_ImplNoGraphicsAPI_RenderDrawData` inside it, and presents with `submit_and_present`. A zero drawable extent skips the frame without building it.
- Shutdown order: `wait_idle`, `ImGui_ImplNoGraphicsAPI_Shutdown`, `ImGui_ImplSDL3_Shutdown`, `ImGui::DestroyContext`, then the resources and `destroy_device`.
- A run on this host shows the demo window and reports 0 validation messages for 10 seconds of mouse use. A person checks the window (the owner, or a screenshot through `SendUserFile`).

**Files:**
- Modify: `examples/CMakeLists.txt`
- Create: `examples/imgui/CMakeLists.txt`
- Create: `examples/imgui/imgui_example.cpp`

**Interfaces:**
- Consumes: `ImGui_ImplNoGraphicsAPI_Init`, `NewFrame`, `UpdateTextures`, `RenderDrawData`, `Shutdown` (source: Tasks 1 to 3 Produces). `DeviceDesc::create_surface`, `instance_extensions`, `instance_extension_count`, `drawable_extent`, `wsi_user` (source: existing on `linux-wsi`). The imgui target defined by `cmake/NoGraphicsAPI_imgui.cmake`, which exposes `imgui_SOURCE_DIR` (source: Task 1 Produces).
- Produces: the target `example_imgui`. No API.

**Assumptions:**
- A1: SDL3 3.4.16 is installed with a CMake config package (source: `pkg-config --modversion sdl3` on 2026-10-28; the config package is to check at dispatch).
- A2: `linux-wsi` and `imgui-backend` touch no common line (source: to check at dispatch with the merge itself).
- A3: The example needs no validation-forwarding hook: `linux-wsi` forwards validation messages to the error callback (source: commit `d98db9d` on `linux-wsi`).

The first acceptance criterion is met already: the orchestrator created the worktree from `linux-wsi` and merged `imgui-backend` with no conflict (commit `910f4a4`). The steps start after that merge.

- [ ] **Step 1: Make the scratch build directory and see the target missing**

Run every command of this task from the worktree root `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui`.

```bash
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
B=$(mktemp -d /tmp/nga-imgui.XXXX); echo "$B" > /tmp/nga-imgui-task5.path; echo "$B"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src)
cmake -S . -B "$B/ex" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > "$B/ex.cfg" 2>&1; echo "cfg=$?"
cmake --build "$B/ex" --target example_imgui 2>&1 | tail -n 1
cmake --build "$B/ex" --target help | grep -c 'example_imgui'
```

Expected: `b916186e66aa3c02b72c6ca17455516512ed8049`, the path, `cfg=0`, `ninja: error: unknown target 'example_imgui'`, and `0`. Each Bash call runs in a new shell, so every later block reads the path back from `/tmp/nga-imgui-task5.path`.

- [ ] **Step 2: Add the example directory to the examples build**

In `examples/CMakeLists.txt`, replace

```cmake
add_subdirectory(triangle)
add_subdirectory(cube)
add_subdirectory(deferred_renderer)
```

with

```cmake
add_subdirectory(triangle)
add_subdirectory(cube)
add_subdirectory(deferred_renderer)
if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)
    add_subdirectory(imgui)
endif()
```

The example does not use `NoGraphicsAPI_add_example`, because that function links `NoGraphicsAPI_example_support`, whose Win32 window source fails to compile on Linux. `NoGraphicsAPI_make_release_gui` acts on Win32 only, so the example does not call it.

- [ ] **Step 3: Write the example CMake file**

Create `examples/imgui/CMakeLists.txt` with this content:

```cmake
if(NOT imgui_SOURCE_DIR)
    message(FATAL_ERROR "example_imgui compiles backends/imgui_impl_sdl3.cpp from imgui_SOURCE_DIR, which only the fetched imgui target sets")
endif()
find_package(SDL3 REQUIRED CONFIG)

add_executable(example_imgui
    imgui_example.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
)
target_include_directories(example_imgui PRIVATE ${imgui_SOURCE_DIR}/backends)
NoGraphicsAPI_disable_exceptions(example_imgui)
target_link_libraries(example_imgui PRIVATE NoGraphicsAPI::ImGuiBackend SDL3::SDL3)
```

`imgui_SOURCE_DIR` is set by `FetchContent_MakeAvailable(imgui)` in `cmake/NoGraphicsAPI_imgui.cmake`, which the top-level `CMakeLists.txt` includes at its own scope. A consumer that defines its own imgui target does not set it, and then configure fails with that message.

- [ ] **Step 4: Write the example**

Create `examples/imgui/imgui_example.cpp` with this content:

```cpp
#include <NoGraphicsAPIUtility/imgui_impl_nographicsapi.h>
#include <imgui_impl_sdl3.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include <stdio.h>
#include <string.h>

namespace
{

constexpr gpu::Format swapchain_format = gpu::Format::bgra8_srgb;
constexpr uint32 frames_in_flight = 2;
constexpr uint64 bump_bytes = 16ull << 20; // The vertices, indices and roots of one frame, and a new font atlas.

uint32 validation_messages = 0;

// The device prints each validation message to stderr itself. Count those, and print the other diagnostics.
void report_error(const char* message, bool) noexcept
{
    if (strncmp(message, "NoGraphicsAPI validation:", 25) == 0) ++validation_messages;
    else fprintf(stderr, "%s\n", message);
}

VkSurfaceKHR_T* create_window_surface(VkInstance_T* instance, void* user) noexcept
{
    VkSurfaceKHR_T* surface = nullptr;
    if (!SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(user), instance, nullptr, &surface))
        fprintf(stderr, "SDL_Vulkan_CreateSurface failed: %s\n", SDL_GetError());
    return surface;
}

gpu::uint32x2 window_drawable_extent(void* user) noexcept
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(static_cast<SDL_Window*>(user), &width, &height);
    return {.x = uint32(width), .y = uint32(height)};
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
    Uint32 extension_count = 0;
    const char* const* extensions = window ? SDL_Vulkan_GetInstanceExtensions(&extension_count) : nullptr;
    if (!extensions)
    {
        fprintf(stderr, "SDL window creation failed: %s\n", SDL_GetError());
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    gpu::set_error_callback(report_error);
    gpu::Device* device = gpu::create_device({
        .swapchain_format = swapchain_format,
        .instance_extensions = extensions,
        .instance_extension_count = extension_count,
        .create_surface = create_window_surface,
        .drawable_extent = window_drawable_extent,
        .wsi_user = window,
    }).device;
    if (!device)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    printf("Using %s\n", gpu::get_device_caps(device).device_name);

    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    gpu::CommandPool* pools[frames_in_flight] = {gpu::create_command_pool(device), gpu::create_command_pool(device)};
    const gpu::GpuHeap staging[frames_in_flight] = {gpu::create_gpu_heap(device, bump_bytes), gpu::create_gpu_heap(device, bump_bytes)};
    gpu::BumpAllocator bumps[frames_in_flight] = {gpu::BumpAllocator(staging[0].range), gpu::BumpAllocator(staging[1].range)};

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui_ImplSDL3_InitForVulkan(window);
    const ImGui_ImplNoGraphicsAPI_InitInfo init_info{.device = device, .colorFormat = swapchain_format, .framesInFlight = frames_in_flight};
    const bool initialized = ImGui_ImplNoGraphicsAPI_Init(&init_info);

    // frame counts the submitted frames. Frame value v uses pools[(v - 1) % frames_in_flight] and bumps[(v - 1) % frames_in_flight].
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
        const gpu::uint32x2 extent = window_drawable_extent(window);
        if (!extent.x || !extent.y || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
        {
            SDL_Delay(10);
            continue;
        }

        const uint32 slot = uint32(frame % frames_in_flight);
        if (frame >= frames_in_flight) gpu::wait_timeline({.semaphore = timeline, .value = frame + 1 - frames_in_flight});
        gpu::reset_command_pool(pools[slot]);
        bumps[slot].reset();
        gpu::CommandBuffer* commands = gpu::begin_commands(pools[slot]);
        const gpu::SwapchainFrame swapchain = gpu::acquire(commands);
        if (!swapchain.render_view) continue;

        ImGui_ImplNoGraphicsAPI_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGui::ShowDemoWindow();
        ImGui::Render();
        ImDrawData* draw_data = ImGui::GetDrawData();

        ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bumps[slot]);
        gpu::begin_render_pass(commands, {
            .colors = {{.render_view = swapchain.render_view, .load = gpu::LoadOp::clear, .clear = {.x = 0.05f, .y = 0.05f, .z = 0.05f}}},
        });
        ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, bumps[slot]);
        gpu::end_render_pass(commands);
        gpu::end_commands(commands);
        ++frame;
        gpu::submit_and_present(device, {.commands = {&commands, 1}, .completion = {.semaphore = timeline, .value = frame}});
    }

    gpu::wait_idle(device);
    if (initialized) ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    gpu::destroy_gpu_heap(staging[1]);
    gpu::destroy_gpu_heap(staging[0]);
    gpu::destroy_command_pool(pools[1]);
    gpu::destroy_command_pool(pools[0]);
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(device);
    SDL_DestroyWindow(window);
    SDL_Quit();

    printf("%u frames, %u validation messages\n", uint32(frame), validation_messages);
    return initialized && !validation_messages ? 0 : 1;
}
```

Notes for the reader, not for the file:
- The frame acquires before it builds the ImGui frame. An empty acquire, or a zero or minimized window, skips the frame with no `ImGui::NewFrame`, so every built frame is submitted (`docs/imgui.md`, "Frames in flight"). The unsubmitted buffer of an empty acquire is discarded by the next `reset_command_pool`, as in `examples/triangle/triangle.cpp`.
- `ImGui_ImplSDL3_InitForVulkan` returns `true` on every path in imgui v1.93.0, so its result is not checked.
- `io.IniFilename = nullptr` keeps the run from writing `imgui.ini` into the working directory.
- SDL installs handlers for SIGINT and SIGTERM that post `SDL_EVENT_QUIT`. The runs below stop the example with SIGTERM, so they go through the whole shutdown path.
- The rehearsal of this file on 2026-10-28 (NVIDIA GeForce RTX 3090) gave 1569 frames in 10 seconds on Wayland and 0 validation messages.

- [ ] **Step 5: Build the example, the other examples, and the build without the backend**

```bash
B=$(cat /tmp/nga-imgui-task5.path)
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src)
cmake -S . -B "$B/ex" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > "$B/ex.cfg" 2>&1; echo "cfg=$?"
cmake --build "$B/ex" --target example_imgui > "$B/ex.imgui" 2>&1; echo "imgui=$?"
cmake --build "$B/ex" -- -k 0 > "$B/ex.build" 2>&1; grep '^FAILED:' "$B/ex.build"
cmake --build "$B/ex" --target help | grep -c 'example_imgui'
cmake -S . -B "$B/off" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/off.cfg" 2>&1; echo "offcfg=$?"
cmake --build "$B/off" --target help | grep -c 'example_imgui'
```

Expected:
- `cfg=0` and `imgui=0`. Before Steps 2 to 4 the target build printed `ninja: error: unknown target 'example_imgui'`. `imgui=0` also shows that the example does not link `NoGraphicsAPI_example_support`: that library fails to compile on Linux, so a target that depends on it cannot build.
- Exactly one `FAILED:` line, and it names `examples/CMakeFiles/NoGraphicsAPI_example_support.dir/common/example_window_win32.cpp.o`. Any other `FAILED:` line is a finding.
- `1` from the first `help` count (Before: `0`, in Step 1), `offcfg=0`, and `0` from the second count: with the backend OFF, the example is skipped.

`$B/ex.imgui` may hold one inherited warning from `src/NoGraphicsAPI.cpp` (`-Wsign-conversion` on `VkQueueFlags`). A warning that names `examples/imgui/imgui_example.cpp` is a finding.

- [ ] **Step 6: Run the example on Wayland for 10 seconds**

The window opens on the owner's desktop for 10 seconds. Give the Bash call a 60000 ms timeout.

```bash
B=$(cat /tmp/nga-imgui-task5.path)
timeout --preserve-status -k 5 -s TERM 10 "$B/ex/examples/imgui/example_imgui" > "$B/run.out" 2> "$B/run.err"; echo "run=$?"
cat "$B/run.out"
grep -cE 'NoGraphicsAPI validation:|Validation Error' "$B/run.err"
cat "$B/run.err"
test -e imgui.ini && echo "imgui.ini written" || echo "no imgui.ini"
```

Expected: `run=0`; `Using <the GPU name>` and `<N> frames, 0 validation messages` with N well above 0 (the rehearsal had 1569); `0`; no other line in `run.err`; `no imgui.ini`. A validation message makes the example exit 1, and the library prints the message to `run.err`. `run=137` means the example ignored SIGTERM and was killed: report it with `run.out` and `run.err`.

- [ ] **Step 7: Run the example under X11 and save a screenshot**

The X11 run goes through Xwayland and the Xlib surface, so a second WSI path presents. `import` captures only the example window. Give the Bash call a 60000 ms timeout.

```bash
B=$(cat /tmp/nga-imgui-task5.path)
(SDL_VIDEO_DRIVER=x11 timeout --preserve-status -k 5 -s TERM 10 "$B/ex/examples/imgui/example_imgui" > "$B/x11.out" 2> "$B/x11.err"; echo "x11=$?" > "$B/x11.status") &
W=$(timeout 5 xdotool search --sync --name '^NoGraphicsAPI ImGui$' | head -n 1); echo "window=$W"
sleep 3; import -window "$W" /tmp/nga-imgui-example.png; echo "import=$?"
wait
cat "$B/x11.status" "$B/x11.out"
grep -cE 'NoGraphicsAPI validation:|Validation Error' "$B/x11.err"
identify /tmp/nga-imgui-example.png
```

Expected: `window=<a number>`, `import=0`, `x11=0`, `Using <the GPU name>`, `<N> frames, 0 validation messages`, `0`, and `/tmp/nga-imgui-example.png PNG 1280x800 ...`.

Open `/tmp/nga-imgui-example.png` with the Read tool. Expected: a dark gray window with the "Dear ImGui Demo" window in it, its title bar, the menu bar `Menu  Examples  Tools`, the line `dear imgui says hello! (1.93.0)`, and the collapsed sections `Help` to `Inputs & Focus`, with readable text. A black or empty image, or garbled glyphs, is a finding. The screenshot stays in `/tmp` for the owner. When `xdotool` or `import` fails, report it and go on: the owner checks the window in any case.

- [ ] **Step 8: Prove the validation count and the slot wait with mutants**

Each call builds the example and runs it for 5 seconds, twice: the control and the mutant. The window opens four times. Give each Bash call a 600000 ms timeout. Each call must print `KILLED` on its first line and exit 0.

```bash
B=$(cat /tmp/nga-imgui-task5.path)
R="cmake --build $B/ex --target example_imgui > /dev/null && timeout --preserve-status -k 5 -s TERM 5 $B/ex/examples/imgui/example_imgui 2>&1"
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" \
    --expect '^NoGraphicsAPI validation: vkCmdDrawIndexed\(\): VkRenderingInfo::pColorAttachments\[0\]\.imageView format' \
    --edit examples/imgui/imgui_example.cpp '.colorFormat = swapchain_format,' '.colorFormat = gpu::Format::rgba8_unorm,'
bash ~/.claude/skills/writing-plans/mutate.sh --run "$R" \
    --expect '^NoGraphicsAPI validation: vkResetCommandPool\(\): .* is in use' \
    --edit examples/imgui/imgui_example.cpp \
    '        if (frame >= frames_in_flight) gpu::wait_timeline({.semaphore = timeline, .value = frame + 1 - frames_in_flight});' ''
```

The first mutant gives the backend PSO a format that differs from the swapchain. It proves that the run sees validation messages, so the `0 validation messages` of Steps 6 and 7 is not vacuous. The second mutant drops the wait before a slot is reused: the layer reports the reset of a command pool whose buffer is still in use. In the rehearsal the first mutant gave 10 messages and the second 20, each with exit 1.

- [ ] **Step 9: Run the tests of both merged topics**

The merge `910f4a4` combined the test registrations of `linux-wsi` and `imgui-backend` in `tests/CMakeLists.txt`. Give the Bash call a 600000 ms timeout.

```bash
B=$(cat /tmp/nga-imgui-task5.path)
cmake -S . -B "$B/t" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/t.cfg" 2>&1 && cmake --build "$B/t" > "$B/t.build" 2>&1; echo "build=$?"
timeout -k 5 300 ctest --test-dir "$B/t" -R '^test_(imgui|startup_failures)' --timeout 120 > "$B/t.ctest" 2>&1; echo "ctest=$?"
grep -E 'tests passed|Failed|\*\*\*' "$B/t.ctest"
```

Expected: `build=0`, `ctest=0`, `100% tests passed, 0 tests failed out of 9`. The nine are `test_startup_failures`, `_present` and `_validation_forwarding`, the five `test_imgui_backend_*` cases and `test_imgui_spirv_embedded`.

- [ ] **Step 10: Refresh the compile database of the worktree**

The worktree's `build-clangd` was configured with the examples and the backend ON. A new source file needs a configure run (fork `CLAUDE.md`, "clangd").

```bash
grep -c '"file": ".*/examples/imgui/imgui_example.cpp"' build-clangd/compile_commands.json
cmake -S . -B build-clangd > /tmp/nga-clangd.cfg 2>&1; echo "clangd=$?"
grep -c '"file": ".*/examples/imgui/imgui_example.cpp"' build-clangd/compile_commands.json
clangd --check=examples/imgui/imgui_example.cpp 2>&1 | grep -E '^E\[[^]]*\] \['
```

Expected: `0` (Before), `clangd=0`, `1` (After), and nothing from the last command. `clangd --check` also prints `tweak: ExtractFunction ==> FAIL` lines; the pattern drops them, because they are failed refactoring tweaks and not diagnostics.

- [ ] **Step 11: Commit**

```bash
git add examples/CMakeLists.txt examples/imgui/CMakeLists.txt examples/imgui/imgui_example.cpp
git status --short
git commit -m "feat(imgui): show the ImGui demo window in an SDL3 example (nga-col.16)"
```

Expected from `git status --short`: exactly the three lines `M  examples/CMakeLists.txt`, `A  examples/imgui/CMakeLists.txt` and `A  examples/imgui/imgui_example.cpp`. End the message with the attribution lines your session carries.

- [ ] **Step 12: Remove the scratch build directory**

```bash
B=$(cat /tmp/nga-imgui-task5.path)
tmp-rm "$B" /tmp/nga-imgui-task5.path; echo "rm=$?"
ls -l /tmp/nga-imgui-example.png
```

Expected: `rm=0`, and the screenshot is still there. The build logs were inside `$B`.

- [ ] **Step 13: Report the owner check**

The last acceptance criterion needs a person: 10 seconds of mouse use with 0 validation messages, and a look at the window. These steps do not move the pointer, because `xdotool` would move the owner's own pointer on the live desktop. In the report, give the frame counts and the validation counts of Steps 6 and 7, the path `/tmp/nga-imgui-example.png`, and the command for the owner to run:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
B=$(mktemp -d /tmp/nga-imgui.XXXX)
cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
  -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > /dev/null \
  && cmake --build "$B" --target example_imgui > /dev/null && "$B/examples/imgui/example_imgui"; echo "exit=$?"; tmp-rm "$B"
```

The owner moves the mouse over the demo window, opens sections, drags a slider, types into a text field, and closes the window. Expected: the last stdout line reads `<N> frames, 0 validation messages`, and `exit=0`. The criterion stays open until the owner confirms. The orchestrator asks.

---

## Finish (the orchestrator, after Task 5 closes)

This section replaces Execution Handoff step 10 for this fork.

1. Run `/simplify` and the epic review (steps 8 to 9) on `imgui-backend` against `main`, and on `presentation-imgui` against `linux-wsi`.
2. In the main checkout on `integration`: `git merge --no-ff imgui-backend`, then `git merge --no-ff presentation-imgui`. A conflict is resolved on the topic, and the merge is repeated.
3. Commit a `CLAUDE.md` change on `integration`: the rows `imgui-backend` (replay onto `main`) and `presentation-imgui` (recreate by merging `linux-wsi` and `imgui-backend`, then replay its own commits); both names in the replay order of "Upstream sync", `imgui-backend` after `calibrated-timestamps` and `presentation-imgui` after `presentation-pr/16`; `-DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON` in the suite and the examples configure of the Gate; and a line that names `FETCHCONTENT_SOURCE_DIR_IMGUI` for an offline Gate.
4. Run the Gate from `CLAUDE.md`. Then run the branch check, which must print nothing.
5. `bd note torus-fqx.24` in `/home/hoho/katsepolygon/torus-engine`: the new `integration` SHA, and the API differences from section 4 of the torus spec (the `UpdateTextures` split, `framesInFlight`, `NOGRAPHICSAPI_IMGUI_TARGET` for `torus_imgui`, the bump budget of a new atlas, the heap bindings that `RenderDrawData` leaves bound). State the frame contract as a requirement on the torus plan: build the overlay (`ImGui::NewFrame` to `RenderDrawData`) only inside a `FrameRing` frame that is submitted. A frame that is built but not submitted, for example while the window is minimized or the drawable extent is zero, counts toward `UnusedFrames` without a GPU frame, so a texture that an in-flight frame still reads can be destroyed.
6. File in this fork's bd, under `nga-col`: `RendererHasViewports` (multi-viewport); an embedded metallib for Apple; a registration API for GPU-made user textures; `DrawCallback_SetSamplerLinear` and `DrawCallback_SetSamplerNearest`.
7. Do not push. Ask the owner.
