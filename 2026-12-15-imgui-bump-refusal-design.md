# ImGui backend: refuse a full bump in every build

Topic: `imgui-backend`. Beads: nga-col.40 (fork, widened to this scope), torus-fqx.344 (torus, the request).

## Intent

The ImGui backend of the fork checks each bump allocation with `assert` only.
In a build with `NDEBUG`, a bump without room makes `upload_rect`, `RenderDrawData` and its root allocation write through a null pointer.
torus-engine avoids that today with its own bound, `OverlayBumpBytes` in `src/App/Overlay.cpp`.
That bound copies sizes that are private to the backend: the vertex size, the root size 40 and the upload rule of `UpdateTextures`.
A change of the backend can make the torus bound too small, and only the assert of a debug build catches that.

What this gives the owner: no write through a null pointer in a release build, and one source for the byte count, in the backend.
The proof that it was worth it: torus deletes `kBackendVertexBytes`, `kBackendRootBytes` and `UploadBytes`/`TextureBytes`, and a release-build test refuses a full bump with no crash.

## Goals

- `ImGui_ImplNoGraphicsAPI_UpdateTextures` and `ImGui_ImplNoGraphicsAPI_RenderDrawData` return `bool`.
  They return `false` when the bump has no room, and then record nothing and change no state. This holds with and without `NDEBUG`.
- `ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData*)` returns an upper bound on the bytes of both calls together.
- A fork test refuses a full bump. The gate runs that test in its Release build.

## Non-goals

- A `remaining()` or a capacity query on `gpu::BumpAllocator`. That class is upstream code. The design does not need it (see Approaches).
- The exhaustion of `maxTextures` in `allocate_slot`. nga-col.65 owns it.
- Exact byte counts. The query is an upper bound.

## Constraints

- AGENTS.md: "normal code should not fail" after init, and asserts for programmer errors. A full bump depends on the UI content of the frame, so the design treats it as external data, for which AGENTS.md allows a reported error. torus-fqx.344 and nga-col.40 both ask for the report.
- No change to upstream files. Every changed file belongs to the `imgui-backend` topic.
- Upstream has no ImGui backend (`git ls-tree -r upstream/petafab` and `upstream/main`, grep `imgui`: no file, 2026-12-15). The fix goes to `imgui-backend` and then into `integration`. No upstream-first route exists.

## Approaches

1. **All-or-nothing per call (picked by the owner).** Each call computes its bytes, takes one block from the bump, and divides the block itself.
   An empty block means no room: the call returns `false` before any write or record. One allocation per call also means that a refused call loses no bytes of the bump.
2. **Partial, per item.** Skip each texture that does not fit, and stop the draw loop at the first root that does not fit.
   Rejected: a frame can draw half its UI, and a draw can use a texture whose upload was skipped.
3. **Assert plus size query only.** Keep the asserts and let the caller size the bump.
   Rejected: a release build still writes through a null pointer when the caller is wrong, and the bead criteria ask for a report.

Size query: one total function (picked by the owner), not one per call and not none.
torus needs only the sum, and a WARN can say how many bytes the frame needs.

## Design

### Public header (`utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`)

```cpp
// An upper bound on the bytes that UpdateTextures and RenderDrawData together take from a bump made with DeviceCaps::root_alignment.
IMGUI_IMPL_API uint64 ImGui_ImplNoGraphicsAPI_BumpBytes(const ImDrawData* data);
// Returns false when bump has no room. It then records nothing and changes no texture, so ImGui asks again in the next frame.
// Do not call RenderDrawData for draw data whose UpdateTextures returned false: its new textures have no ImTextureID.
IMGUI_IMPL_API bool ImGui_ImplNoGraphicsAPI_UpdateTextures(ImDrawData* data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump);
// Returns false when bump has no room. It then records nothing.
IMGUI_IMPL_API bool ImGui_ImplNoGraphicsAPI_RenderDrawData(ImDrawData* data, gpu::CommandBuffer* commands, gpu::BumpAllocator& bump);
```

The existing byte comments of the header stay, and they describe the new layout.

### Backend (`utility/src/imgui_impl_nographicsapi.cpp`)

- `BackendData` gets `root_alignment`, read at Init from `gpu::get_device_caps(device).root_alignment`.
- One helper gives the staging bytes of one texture: `width * height * 4` for `WantCreate`, and the dense-or-per-rect rule for `WantUpdates`, each upload rounded up to `BumpAllocator::alignment`. The sizing pass and the upload loop both use it, so the two cannot disagree.
- `UpdateTextures`: sum the bytes of every texture with `WantCreate` or `WantUpdates`. If the sum is not zero, take one block with `bump.allocate(sum)`. An empty block returns `false` before the loop, so no texture is created, uploaded, destroyed or changed in status. The loop gives each upload the next 16-byte-aligned part of the block. `upload_rect` takes that part, not the bump.
- `RenderDrawData`: count the commands without `UserCallback` (an upper bound on the roots). Take one block with `bump.allocate_root(roots * root_stride + vertex_bytes + index_bytes)`, where `root_stride` is `sizeof(ImGuiNgaRoot)` rounded up to `root_alignment`. Roots come first, at the root-aligned start, then the vertices, then the indices, each part 16-byte aligned. An empty block returns `false` before `bind_render_state`. The draw loop writes roots one after another in the root part, and keeps its rule of a new root only when the texture, the vertex pointer or the sampler changes.
- `BumpBytes`: the staging sum, plus `root_alignment - BumpAllocator::alignment` for the worst root padding, plus the render block.
- The three asserts on an allocation result go away. No other assert changes.

A call with nothing to do (no texture work, or `TotalVtxCount == 0`) allocates nothing and returns `true`, as today.

### Callers

- `examples/imgui/imgui_example.cpp`: skip `RenderDrawData` when `UpdateTextures` returns `false`. Print one line for each refused call.
- `docs/imgui.md`, section "Bump allocator budget": replace "An allocation that does not fit is a programmer error, and the backend asserts" with the `false` return, the rule to skip `RenderDrawData`, and `BumpBytes`. Keep the table.

### Tests (`tests/imgui_backend_test.cpp`, `tests/CMakeLists.txt`)

New case `full_bump` (ctest `test_imgui_backend_full_bump`), written before the backend change (test first):

1. A first frame with a new atlas, and a bump over 16 bytes: `UpdateTextures` returns `false`. The atlas keeps `ImTextureStatus_WantCreate` and `ImTextureID_Invalid`.
2. The same draw data with a bump of exactly `BumpBytes(draw_data)` bytes, whose storage starts 16 bytes after a multiple of the root alignment (the worst padding): both calls return `true`, and the target shows the UI.
3. A later frame with no texture work, and a bump over 16 bytes: `RenderDrawData` returns `false`, and the command buffer submits.

The `FAIL_REGULAR_EXPRESSION` of the ctest loop in `tests/CMakeLists.txt` fails the case on a validation message, as for every other case.

The existing cases keep their byte checks: `dense_update` expects 144 and 96 bytes, and the one block per call takes the same sum.

### Gate (`CLAUDE.md` on `integration`)

The Release run of the gate configures without `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND`, so it builds no ImGui test today.
Add `-DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON` to its configure, `test_imgui_backend` to its build targets, and `test_imgui_backend_full_bump` to its ctest pattern and its `MISSING:` check.
`R` holds both build targets and test names today. The plan splits it where a test name is not a target.

### torus follow-up (not in this session)

After the merge into `integration`, file a bead under torus-fqx: bump `TORUS_NGA_TAG`, replace `OverlayBumpBytes` with `ImGui_ImplNoGraphicsAPI_BumpBytes`, delete `kBackendVertexBytes`, `kBackendRootBytes` and the upload-size helpers, and check both `bool` returns.

## Overlapping beads

`bd search bump`, `bd search imgui` and `bd list --limit 0 --desc-contains bump` in the nga bd, 2026-12-15:

- nga-col.40: the same defect for `UpdateTextures`, plus a `remaining()` on the bump. This design closes it. Its `remaining()` criterion is dropped, because the one-block allocation reports a full bump without it.
- nga-col.65: other assert-only contracts of the backend (`allocate_slot`, the Init failure path). Not in scope.

## Left to the builder

- The names of the helpers inside the backend.
- The text of the example's line for a refused call.
