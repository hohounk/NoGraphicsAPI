---
spec-review:
  reviewers: [comprehension, zoom-out, code-reality]
  missing: []
  kept: 9
  rejected: 0
  deferred: []
---

# ImGui backend: one source for the bump size

Topic: `imgui-backend`. Beads: torus-fqx.344 (torus-engine bd, the request), a new nga-col bead for the fork change (see "Beads").
File name: the spec keeps its first name, from the first design, which refused a full bump at run time. The owner rejected that design (see Approaches).

## Intent

The ImGui backend of the fork takes its bytes from the caller's `gpu::BumpAllocator`, and asserts on each allocation.
torus-engine sizes that bump itself, with `OverlayBumpBytes` in `src/App/Overlay.cpp`.
That function copies sizes that are private to the backend: the vertex size (`kBackendVertexBytes`), the root size 40 (`kBackendRootBytes`) and the upload rule of `UpdateTextures` (`UploadBytes`, `TextureBytes`).
A change of the backend can make the torus bound too small. torus compiles the backend with `-UNDEBUG` in every preset (`src/Gpu/CMakeLists.txt`), so a bound that is too small aborts torus on the backend assert.

What this gives the owner: the backend is the one source for the byte count, so the torus bound cannot drift from it.
The proof that it was worth it: torus deletes the copied sizes, and a fork test fails when the backend takes more bytes than its own bound.

## Goals

- `ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData*)` returns an upper bound on the bytes that `UpdateTextures` and `RenderDrawData` together take for that draw data.
- The bound and the two calls use the same sizes and the same upload rule from one place in the backend.
- A fork test records frames with a bump of exactly `BumpBytes` bytes. A bound that is too small fails the test on the backend assert.

## Non-goals

- A run-time refusal of a full bump. The asserts stay (see Approaches).
- A `remaining()` or a capacity query on `gpu::BumpAllocator`. That class is upstream code.
- The exhaustion of `maxTextures` in `allocate_slot`. nga-col.65 owns it.
- An exact byte count. The bound can be larger than the bytes that a frame takes.

## Constraints

- AGENTS.md: "normal code should not fail" after init, and documented preconditions are asserts. A bump with room for the frame stays a documented precondition of both calls.
- Every backend change is on the `imgui-backend` topic. The topic's own lines in `tests/CMakeLists.txt` (the block `if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)`) also change. No upstream line changes, and `CLAUDE.md` does not change.
- Upstream has no ImGui backend: `git ls-tree -r --name-only upstream/petafab` and `upstream/main`, piped to `grep -i imgui`, print nothing (2026-12-15). The change goes to `imgui-backend` and then into `integration` by the fork workflow. No upstream-first route exists.

## Approaches

1. **Size query, asserts stay (picked by the owner).** Add `BumpBytes`. The allocation code of the two calls does not change.
2. **All-or-nothing refusal.** Both calls return `bool`, take one block per call, and record nothing when the block is empty.
   The owner first picked this. The owner rejected it after the spec review found that torus compiles the backend with `-UNDEBUG`, so torus never writes through a null pointer.
   Its remaining value was safety for builds of the backend with `NDEBUG` (the fork example). That did not pay for a second error path, against AGENTS.md and the nga-col.67 choice to keep documented preconditions as asserts.
3. **Partial refusal per item.** Rejected before approach 2: a frame can draw half its UI, and a draw can use a texture whose upload was skipped.

The query is one total function (owner's pick), not one function per call. torus needs only the sum.

## Design

### Public header (`utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`)

```cpp
// An upper bound on the bytes that UpdateTextures and RenderDrawData together take from a bump made with DeviceCaps::root_alignment.
// Call it after ImGui::Render and before UpdateTextures, which changes the texture statuses that the bound reads.
IMGUI_IMPL_API uint64 ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData* data);
```

"A bump made with DeviceCaps::root_alignment" means a `gpu::BumpAllocator` whose constructor got `gpu::get_device_caps(device).root_alignment`, as the header already asks.
The bound holds at any offset of such a bump, because it counts the worst padding of each root.
The byte comments of `UpdateTextures` and `RenderDrawData` stay as they are: the allocations do not change.

### Backend (`utility/src/imgui_impl_nographicsapi.cpp`)

- `BumpBytes` reads the root alignment with `gpu::get_device_caps(data->device).root_alignment`. `BackendData` keeps no copy of it.
- One helper gives the staging bytes of one texture. `UpdateTextures` uses the same helper, or the same decision function, to pick between one upload of `UpdateRect` and one upload per rect. The two cannot disagree.
- `BumpBytes` returns the sum of three parts. `step(x)` is `x` rounded up to `gpu::BumpAllocator::alignment` (16), as each allocation of the bump is.
  - Staging: for each texture of `data->Textures` with `ImTextureStatus_WantCreate`, `step(Width * Height * 4)`. For each with `ImTextureStatus_WantUpdates`, `step(UpdateRect.w * UpdateRect.h * 4)` when the decision picks `UpdateRect`, else the sum of `step(w * h * 4)` over its rects.
  - Vertices and indices: when `TotalVtxCount > 0`, `step(TotalVtxCount * sizeof(ImGuiNgaVertex)) + step(TotalIdxCount * sizeof(ImDrawIdx))`.
  - Roots: the count of commands without `UserCallback` in all lists, times `root_alignment - 16 + step(sizeof(ImGuiNgaRoot))`.
    A root starts only at a command without a callback, so the count bounds the roots. The roots part counts also when `TotalVtxCount` is 0, because the draw loop still runs.
  - `BumpBytes` does not copy the early return of `RenderDrawData` (a framebuffer of size 0, or no command list). The bound stays safe without it, and a copy of that rule could drift.
- The three asserts on allocation results stay.

### Callers in the fork

- `examples/imgui/imgui_example.cpp` does not change. Its bump is large, and the example does not need the bound.
- `docs/imgui.md`, section "Bump allocator budget": add one sentence about `BumpBytes`, after the table. The table and the assert sentence stay.

### Test (`tests/imgui_backend_test.cpp`, `tests/CMakeLists.txt`)

New case `bump_bytes` (ctest `test_imgui_backend_bump_bytes`), in the `foreach` list of the topic block. Write it first: it does not compile before `BumpBytes` exists.

For each of these frames, get `n = BumpBytes(draw_data)` after `ImGui::Render`, then record both calls with a new bump over exactly `n` bytes of the fixture staging heap:

1. The first frame, which creates the font atlas.
2. A frame with a dense and a sparse texture update. The dense `UpdateRect` and the first sparse rect take 72 and 36 bytes, which are not multiples of 16. The last rect takes exactly 16 bytes, because the last allocation of a bump needs no step and would hide a missing one.
3. A frame with many draw commands that change the texture and the sampler, so it opens several roots, and with one callback-only draw list.

Frames 1 and 2 start the bump storage at the start of the staging heap.
Frame 3 has no texture work. After its `UpdateTextures`, it calls `RenderDrawData` once for each multiple of 16 below `DeviceCaps::root_alignment`, inside one render pass, each time with a new bump of `n` bytes in its own part of the staging heap. Each part starts at that offset above a multiple of the root alignment, and no two parts overlap, because the GPU reads all of them at submit.
The heap start satisfies `DeviceCaps::root_alignment` (`NoGraphicsAPI.hpp`, the comment of `create_gpu_heap`), so the sweep gives the first root of the frame each possible padding, the worst one too.
The case builds its frames itself, not with `render_frame`, because `render_frame` takes a 16-byte probe allocation between the two calls.

The case passes when each frame records and submits. The suite build of the gate has no `CMAKE_BUILD_TYPE`, so the asserts are on. A bound that is too small aborts the case on a backend assert. The `FAIL_REGULAR_EXPRESSION` of the topic block fails the case on a validation message.
The Release run of the gate builds no ImGui target and does not change.

The existing cases do not change. `dense_update` keeps its 144 and 96 bytes.

### torus follow-up (not in this session)

After the merge into `integration`, file a bead under torus-fqx: bump `TORUS_NGA_TAG`, make `OverlayBumpBytes` call `ImGui_ImplNoGraphicsAPI_BumpBytes` or replace it, and delete `kBackendVertexBytes`, `kBackendRootBytes`, `UploadBytes` and `TextureBytes`.
`Overlay::Record` keeps its "reserve once, skip with a WARN" logic.
The bead also names `tests/Unit/App/OverlayBumpTests.cpp` and the declaration of `OverlayBumpBytes` in `src/App/Overlay.hpp`.
Those unit tests build draw data with no GPU, and `BumpBytes` needs a backend made by `ImGui_ImplNoGraphicsAPI_Init` with a device. So the suite is deleted, or its cases move to the GPU overlay tests.

## Beads

`bd search bump`, `bd search imgui` and `bd list --limit 0 --desc-contains bump` in the nga bd, 2026-12-15, found two overlaps:

- nga-col.40: a full bump in `UpdateTextures` asserts, and the bump has no `remaining()`. Its criteria ask for a skip without an assert and for `remaining()`. The owner's pick rejects both. This work does not close it as written.
- nga-col.65: other assert-only contracts of the backend (`allocate_slot`, the Init failure path). Not in scope.

A new nga-col bead tracks `BumpBytes`. nga-col.40 is closed as won't-do, with the owner's decision in its notes, as nga-col.67 was closed (`2026-12-13-linux-window-error-design.md`). An open nga-col.40 would invite a later session to build the refusal again.

## Left to the builder

- The names of the helpers in the backend.
- The UI of test frame 3, within the stated properties.
