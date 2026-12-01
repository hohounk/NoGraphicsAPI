---
spec-review:
  reviewers: [comprehension, zoom-out, code-reality]
  missing: []
  kept: 16
  rejected: 0
  deferred: []
---

# Base the fork queue on upstream petafab

## Intent

The owner wants the local projects to follow Sebastian Aaltonen's development line, `upstream/petafab`, and not `upstream/main`. `petafab` has the newer
features. The fork patch queue and `integration` move onto `petafab`. The only consumer that pins `integration` is torus-engine
(`cmake/NoGraphicsApi.cmake`, `TORUS_NGA_TAG`, now `34b2be9`). Search: `grep -rli nographicsapi` over the `CMakeLists.txt` and `*.cmake` files under
`~/katsepolygon`, outside this fork, `.deps/` and build directories. The same search finds one more project, `experiments/path-trace-triangle`. It
pins nothing: it builds from this checkout through `NOGRAPHICSAPI_DIR` and includes `examples/NoGraphicsAPI_slang.cmake` (see "Consumers").

Terms: `nga-col.N` is a bead (issue) in this repo's bd database `nga`. A "topic" is a branch of the fork patch queue, as `CLAUDE.md` lists them.

Value: torus-engine gets the upstream features before they reach `main`. The switch was worth it when torus-engine builds and runs on a
`petafab`-based pin, and later syncs onto `petafab` cost about the same as syncs onto `main`.

## Goals

- A new branch `petafab` is a fast-forward mirror of `upstream/petafab`, with no fork commits.
- Every topic of the queue replays onto `petafab`. `integration` is rebuilt from `petafab`.
- `main` stays a fast-forward mirror of `upstream/main`.
- `CLAUDE.md` names `petafab` as the base of the queue in the branch table, the rules, the branch check, the gate and the sync procedure.
- The gate passes on the rebuilt `integration`.

## Non-goals

- Changing a consumer. Each consumer changes in its own session (see "Consumers").
- Metal work. The owner has no Mac. A conflict in upstream Metal code takes upstream's side. A fork API that has a Metal definition, such as
  `calibrate_timestamps` in `src/NoGraphicsAPIMetal.mm`, keeps that definition, adapted to `petafab` by reading. The header declares it for every
  backend, so a dropped definition breaks the Apple link. If the adaptation is not clear, the definition becomes a stub that returns zeros and sets
  its cap to `false`. The commit message says that the Metal part is not compiled.
- New fork features.

## Anti-goals

- A fork commit on `petafab` or `main`.
- A resolution that puts back an API that `petafab` removed, such as `examples/NoGraphicsAPI_slang.cmake`.
- A resolution that exists only on `integration` (see nga-col.33).

## Approaches

- **A. Add a `petafab` mirror as the queue base (picked).** `main` stays a mirror, costs nothing, and shows when `petafab` lands upstream. Then the base
  returns to `main` with no replay.
- **B. Point `main` at `upstream/petafab` (rejected).** The name `main` would no longer mean upstream `main`, and every note and tool that says `main`
  would be wrong. No gain over A.
- **C. Keep `integration` on `main` and add `integration-petafab` (rejected).** Every topic needs two replays, two gates and two conflict resolutions at
  each sync. The tag `pins/integration-<sha>` of the last `main`-based tip already gives a fallback pin.
- **Cherry-pick single `petafab` features as topics (rejected).** The owner wants the whole development line, not single features.

## Facts at the time of writing (2026-11-30)

- `upstream/petafab` is `0e1ef38`. It is 40 commits ahead of `main` (`ffd9f2a`). `upstream/codex/macos-presentation` is an ancestor of it. Upstream
  merges `main` into it from time to time. The last fetch fast-forwarded it (`e71b805..0e1ef38`), so it has not been rewritten.
- 21 of the 40 commits touch `src/NoGraphicsAPIMetal.mm`.
- Conflicts of each topic against `upstream/petafab`, from `git merge-tree --write-tree --name-only upstream/petafab <topic>`:

| Topic | Own commits ahead of `main` | Conflicting files |
|---|---|---|
| `device-lost` | 2 | `src/NoGraphicsAPI.cpp`, `tests/startup_failures_test.cpp` |
| `linux-wsi` | 12 | `docs/vulkan-support.md`, `src/NoGraphicsAPI.cpp`, `tests/startup_failures_test.cpp` |
| `pr/16-fixes` | 6 | `NoGraphicsAPI.hpp`, `src/NoGraphicsAPI.cpp`, `tests/CMakeLists.txt`, `tests/api_test.cpp` |
| `clang-warnings` | 3 | none |
| `debug-utils` | 4 | `docs/vulkan-support.md`, `src/NoGraphicsAPI.cpp` |
| `surface-formats` | 3 | `tests/startup_failures_test.cpp` |
| `calibrated-timestamps` | 5 | `src/NoGraphicsAPI.cpp`, `tests/CMakeLists.txt` |
| `imgui-backend` | 28 | `examples/NoGraphicsAPI_slang.cmake` (deleted by `petafab`), `tests/CMakeLists.txt` |

  The three `presentation-*` topics merge two topics each: `presentation-device-lost` = `linux-wsi` + `device-lost`, `presentation-pr/16` =
  `linux-wsi` + `pr/16-fixes`, `presentation-imgui` = `linux-wsi` + `imgui-backend`. Their probe against `upstream/petafab` (whole branch, parents
  included) conflicts in `docs/vulkan-support.md`, `src/NoGraphicsAPI.cpp` and `tests/startup_failures_test.cpp`. `presentation-pr/16` adds
  `NoGraphicsAPI.hpp`, `tests/CMakeLists.txt` and `tests/api_test.cpp`. `presentation-imgui` adds `examples/NoGraphicsAPI_slang.cmake`. Most of this
  comes from the parents.

  The merge-tree probe merges a whole topic at once. A commit-by-commit replay can conflict at other places.

- `petafab` API changes that touch fork topics or the consumers:
  - `DeviceCaps::root_alignment`. Vulkan roots align to `minUniformBufferOffsetAlignment`, not 16 (`d6e671b`). `BumpAllocator` gains
    `allocate_root()` and a `root_alignment` argument with default 256.
  - `DeviceCaps::storage_input_output16` stays. `e71b805` only adds a comment to it and adds `storage_push_constant16`. (Corrected
    2026-12-01: an earlier version of this spec said that the field is removed.)
  - `examples/NoGraphicsAPI_slang.cmake` is deleted (`2075d4a`). `NoGraphicsAPI_compile_slang` moves to `cmake/NoGraphicsAPIShaders.cmake`, which
    still finds `NOGRAPHICSAPI_SLANGC` and `NOGRAPHICSAPI_SPIRV_VAL`. It runs the compiler through a script that packages the Vulkan shader variants
    into one `.shader` file: native descriptor-heap SPIR-V plus descriptor-buffer SPIR-V. PSO creation still accepts raw SPIR-V on a device with a
    native descriptor heap (`src/NoGraphicsAPI.cpp` on `petafab`, the PSO stage code path, and `docs/slang.md`). Both GPUs of this host, the RTX 3090
    (driver 620.73.04) and RADV Raphael (Mesa 26.2.7), report `VK_EXT_descriptor_heap` in `vulkaninfo`. So the consumers that load raw `.spv` keep
    working here, and the packaged format is needed only for a device without a descriptor heap.
  - Startup reports only the missing required Vulkan extensions (`1d734a6`). This is near the startup code of `linux-wsi`, `device-lost` and
    `surface-formats`.
  - New: `DeviceDesc::vsync`, `set_swapchain_vsync`, `set_present_interval`, `signal_timeline`, `Access::host_write`, `Stage::dispatch_indirect`.

## Design

### Branch model

`main` keeps its row. A new row for `petafab`: "Mirror of `upstream/petafab`. Base of the queue. Fast-forward only. No fork commits." Each "Replay onto
`main`" in the table becomes "Replay onto `petafab`". A new topic starts from `petafab`.

The branch check becomes:

```bash
git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'
```

### Switch procedure

This is the "Upstream sync" procedure with `petafab` as the new base:

1. Precondition: the `integration` checkout has no uncommitted work. At the time of writing it holds a modified `examples/CMakeLists.txt` and an
   untracked `examples/triangle_single/`. Before step 4, the owner moves them out of this checkout (a WIP commit on a scratch branch) or discards
   them. They are not part of this switch. If they are kept, they become a new topic after the switch, which starts from `petafab` and joins the
   queue, the order lists and the `CLAUDE.md` table then.
2. Create `petafab` from `upstream/petafab`.
3. Tag the `integration` tip `pins/integration-<sha>`. Tag the tip of each topic `pre-petafab/<topic>`, so that the old queue stays reachable after
   the replay rewrites the topic branches in place. Add a detached worktree of `pins/integration-<sha>` at
   `.worktrees/pre-petafab-integration` (see "Consumers").
4. Replay each topic onto `petafab`, commit by commit, in a worktree under `.worktrees/`. The order is the one of the sync procedure in
   `CLAUDE.md`: `device-lost`, `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`, `calibrated-timestamps`,
   `imgui-backend`. Resolve each conflict
   by the adaptation rule: keep `petafab`'s API and change the patch. Drop a commit that `petafab` already covers. Record each resolution and each drop
   with its reason in the commit message.
5. Recreate the three `presentation-*` topics by merging their replayed parents, then replay their own commits.
6. Rebuild `integration` from `petafab` by `--no-ff` merges in the same order, then the three `presentation-*` topics. `CLAUDE.md` exists only on
   `integration`, in direct commits, which the branch check allows. Bring the file over in one commit with its current content, then commit the
   `CLAUDE.md` edits of this spec on top. After each merge, `git rerere status` prints nothing. A recorded resolution from `main` can apply to
   `petafab` code that differs. Before each merge commit, compare each file that rerere resolved with `git diff petafab -- <file>` and with the
   merge message of the old joint on `pre-petafab` history.
7. Run the gate of `CLAUDE.md`, section "Gate", from the root of this checkout. Run the branch check. It passes when it prints nothing.
8. Push only with the owner's yes, tag first, as `CLAUDE.md` says.

### Points to check during the replay

- `imgui-backend`: the backend writes its roots with `bump.allocate<ImGuiNgaRoot>()` in `utility/src/imgui_impl_nographicsapi.cpp`. It changes to
  `allocate_root`, and the `BumpAllocator` gets `DeviceCaps::root_alignment`. Run `test_root_layouts` (nga-col.38).
- `imgui-backend`, the Slang flags: the topic does not edit `cmake/NoGraphicsAPIShaders.cmake` or its packaging script, so that later syncs do not
  conflict in the newest upstream shader code. The topic adds one file of its own, `cmake/NoGraphicsAPI_slang_flags.cmake`. It includes upstream's
  file, reads `examples/NoGraphicsAPI_slang_flags.txt` (which stays where it is), and exports the same `NOGRAPHICSAPI_SLANG_FLAGS_*` variables as
  today. `tests/CMakeLists.txt` and `examples/CMakeLists.txt` include the new file in place of `examples/NoGraphicsAPI_slang.cmake`, and `docs/imgui.md`
  names it. `tools/write_imgui_spirv.py` and `tools/check_root_layouts.py` do not change. This narrows nga-col.21 (spec `2026-10-28-imgui-followups.md`
  item 4): the flag file stays the one source for the fork's tools, the fork's own shader rules and the consumers, but upstream's
  `NoGraphicsAPI_compile_slang` uses upstream's flags. A difference between the two flag sets is recorded in the topic commit message.
- `pr/16-fixes`: each use of `storage_input_output16` reads `petafab`'s field, also in `examples/device_info/device_info.cpp`, which this topic holds. The PR
  diagnostics must not report a capability that `petafab` removed.
- `linux-wsi`, `device-lost`, `surface-formats`: compare with `1d734a6` startup reporting and `8b810da` vsync. A topic commit that `petafab` makes
  redundant is dropped.
- `calibrated-timestamps`: its Metal `sampleTimestamps` definition follows the Metal rule of the Non-goals: adapt it, or else stub it. Never drop it.

### Gate

The gate commands of `CLAUDE.md` stay. New `petafab` tests (`barrier_batch_test` and others) run in the suite. The gate rule about the single `FAILED:` line
(`example_window_win32.cpp.o`) exists because the examples use a Win32 window on every platform except Apple, so that one file cannot compile on
Linux. `petafab` still has `examples/common/example_window_win32.cpp`. If the examples step on `petafab` fails in another file, that is a gate
failure to fix or to record in `CLAUDE.md` with its reason.

### Upstream sync after the switch

Step 1 becomes: `git fetch upstream`, fast-forward `main` to `upstream/main`, and fast-forward `petafab` to `upstream/petafab`. A non-fast-forward of
`petafab` stops the sync, and the owner decides. When `upstream/main` contains the `petafab` tip, the owner can move the base back to `main`. That move
needs no replay.

### Consumers

torus-engine moves `TORUS_NGA_TAG` in its own session, after the push. That session reads `CLAUDE.md` of this fork for the branch model. The
torus-engine spec `docs/superpowers/specs/2026-10-16-nographicsapi-integration-branch-design.md` still says that `integration` is never rewritten, and
`CLAUDE.md` superseded that before this spec. torus-engine calls `gpu::BumpAllocator(storage)` in `src/Gpu/FrameRing.cpp`.
That still compiles, but each root that torus-engine binds must come from `allocate_root()` or meet `DeviceCaps::root_alignment`. This is a
torus-engine task.

`experiments/path-trace-triangle` builds from this checkout, so it breaks when this checkout moves to the new `integration`. To leave no gap,
the switch first adds a detached worktree of `pins/integration-<sha>` at `.worktrees/pre-petafab-integration`, and the experiment builds from it
with `-DNOGRAPHICSAPI_DIR=<that path>` until its fix lands (owner decision, 2026-11-30). The fix changes its `include` line to
`cmake/NoGraphicsAPI_slang_flags.cmake` in its own session, right after the switch. That session sets `NOGRAPHICSAPI_DIR` back to this checkout,
or uses a fresh build directory, because the `-D` value stays in the CMake cache. The fix relies on what the old file gave: the flag lists, which the
fork file exports, and the tool-version gate, which `petafab`'s `cmake/NoGraphicsAPIShaders.cmake` keeps as `NoGraphicsAPI_require_tool_version`.
After the fix configures against this checkout, the fork session removes the frozen worktree. The tag stays. It uses the exported
`NOGRAPHICSAPI_SLANG_FLAGS_*` variables, which the topic keeps.

## Testing

The gate covers the fork. `test_root_layouts` and `test_debug_utils` cover the fork topics with the highest risk. A torus-engine build and run on the
new pin covers the consumer.

## Rollback

Before a push, reset `integration` to `pins/integration-<sha>` and each topic to its `pre-petafab/<topic>` tag. After a push, torus-engine keeps the
old pin, which the tag keeps fetchable. `experiments/path-trace-triangle` builds from `.worktrees/pre-petafab-integration` until it is fixed. If that
worktree was removed already, recreate it from the tag. A fix for the old pin starts a branch from the `pre-petafab/<topic>` tag. It does not land in the queue.

## Open beads that overlap

`bd search petafab`, `bd search rebase` and `bd list --limit 0 --desc-contains petafab` in `nga` find nothing. `bd search sync` finds nga-col.33
(closed). It gives the rule that a resolution must live on a topic.

## Left to the builder

- The resolution of each conflict, inside the rules above.
- Which topic commits are redundant against `petafab`.
