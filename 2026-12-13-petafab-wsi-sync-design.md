---
spec-review:
  reviewers: [comprehension, zoom-out, code-reality]
  missing: []
  kept: 27
  rejected: 0
  deferred: []
---

# Sync upstream petafab and adopt its Linux WSI

## Intent

Bring the three new `upstream/petafab` commits into the fork queue and
`integration`:

- `f45c288`: Wayland and X11 Vulkan presentation through `LinuxWindow` in `DeviceDesc.window`.
- `903f80d`: native Linux example windows in `examples/common/example_window_linux.cpp`, built as the `NoGraphicsAPI_linux_window` library. This commit also removes the SDL3 adapter that `f45c288` added. The fork never had that adapter.
- `ee7545d`: the optional `storage_root16` capability, the fix of the descriptor heap pointer math, and test fixes.

The reason is the same as for epic nga-col.43. torus-engine and the other
local projects get the development line of upstream. A second reason is that
the fork must stay small. Each fork-only API in code that upstream edits
costs a conflict at each sync, and each joint topic costs a hand-resolved
merge at each sync.

Upstream now owns Linux presentation. The fork retires its own WSI callbacks
and uses `LinuxWindow` with no change. The fork keeps only what upstream does
not give.

## Terms

- **Queue, topic, joint topic, gate, rerere.** These are defined in the
  `CLAUDE.md` of the main checkout, sections "Branches", "Gate" and "Upstream
  sync". A topic is a branch of fork commits on `petafab`. A joint topic,
  such as `presentation-device-lost`, holds the tests that need two topics.
  It is made by a merge of those two replayed topics, and then its own
  commits are replayed on that merge.
- **The callbacks.** The `DeviceDesc` members of the current `linux-wsi`:
  `create_surface`, `drawable_extent`, `wsi_user`, `instance_extensions`
  and `instance_extension_count`.
- **The error callback.** The public `gpu::set_error_callback(ErrorCallback)`,
  where `ErrorCallback` is `void (*)(const char* message, bool fatal) noexcept`.
  It exists upstream.
- **The test window.** `open_example_window(nullptr, width, height)` of
  upstream's `NoGraphicsAPI_linux_window`. A null title gives a Wayland
  `wl_surface` with no role, or an X11 window that is not mapped. So the test
  window never shows on the desktop. When neither `WAYLAND_DISPLAY` nor
  `DISPLAY` works, it returns null, and upstream's `test_presentation` exits
  77 (skip).
- **The surface code of upstream.** The parts of `create_device` that choose
  the surface extension and create the `VkSurfaceKHR` from a `LinuxWindow`,
  and the `LinuxWindow` struct itself.

## Goals

- `petafab` is fast-forwarded to `upstream/petafab` (`ee7545d` or later). Each
  queue topic is on it, and `integration` is rebuilt from it. The gate passes.
- The public Linux presentation API of the fork is the API of upstream, with
  no change to the surface code of upstream.
- The fork keeps validation forwarding and the `validation` flag.
- The fork fixes nga-col.50 in the swapchain code of upstream.
- The window tests of the fork use the test window on the display of the
  session. They open no visible window. On this machine they must not skip.
- Every joint topic leaves the queue: `presentation-device-lost`,
  `presentation-pr/16` and `presentation-imgui`. Their parents own their
  tests and examples.
- A torus-engine bead records the migration of torus-engine from the callbacks to `LinuxWindow`.

## Non-goals

- No change to torus-engine in this epic. The pin of torus-engine stays on
  the old `integration` SHA until its own migration bead is done. Step 2 of
  "Upstream sync" in `CLAUDE.md` creates the tag `pins/integration-<sha>`
  before `integration` moves, so the old SHA stays fetchable.
- No new features beyond the ones that this document names.
- No change to the Win32 path or the Metal path.
- No gate run without a display. A gate over SSH with no display fails, and
  must run again from a graphical session.

## Anti-goals

- A second Linux surface creation path next to the path of upstream.
- A fork-only field, branch or test hook in the surface code of upstream.
- A fork test that repeats a check that upstream's `test_presentation` makes.
- An `integration` whose public header still has the callbacks. Check:
  `git diff petafab integration -- include/` holds none of `create_surface`,
  `drawable_extent)(`, `wsi_user`, `instance_extensions =` or
  `instance_extension_count`. The check reads the header only, because
  `src/` of upstream uses `drawable_extent` and `instance_extensions` as
  names of its own.

## Approaches

The owner chose each item below on 2026-12-13.

1. **What to do with the WSI callbacks.**
   - Chosen: retire the callbacks and adopt `LinuxWindow`.
   - Rejected: keep both paths. That gives two surface creation paths and a
     conflict in hot code at each sync.
   - Rejected: put the callbacks on the plumbing of upstream. That needs the
     most redesign, and the layer still conflicts.
2. **The test surface.** The current tests make a `VK_EXT_headless_surface`
   through the callback. `LinuxWindow` accepts only a real Wayland or X11
   window.
   - Chosen: the test window on the display of the session, and the gate
     fails when a window test skips. Measured on 2026-12-13 on this machine
     (RTX 3090, KDE Wayland): upstream's `test_presentation` passed 3 of 3
     runs on Wayland and 1 run on X11 (`WAYLAND_DISPLAY` unset), with no
     visible window. With no display it exited 77.
   - Rejected: a fork-only `bool headless` in `LinuxWindow`. It was the only
     fork API left in the new surface code of upstream. A headless surface
     also may not offer `IMMEDIATE`, which upstream asks for when `vsync` is
     off. The owner chose it first, then dropped it after the spec review.
   - Rejected: a nested `kwin_wayland --virtual`, as torus-engine
     `tools/test/nested-kwin.py` does. The owner chose it for a while, on the
     false premise that the test windows would show on the desktop. Its only
     remaining gain is a gate with no display, which is a non-goal. Its cost
     is a script of about 260 lines to keep in the fork and a `kwin_wayland`
     dependency.
   - Rejected: a test-only surface hook that the public header does not show.
3. **How `linux-wsi` crosses over.**
   - Chosen: a fresh `linux-wsi` topic on the new `petafab`.
   - Rejected: replay the 12 old commits. Most of them become empty or turn
     into deletions, and the history shows a design that no longer exists.
   - Rejected: two passes. That runs the rejected "keep both" design for one
     cycle and has two passes with conflicts.
4. **The joint topics.**
   - Chosen: fold `presentation-device-lost` into `device-lost` and
     `presentation-pr/16` into `pr/16-fixes`. Each parent gets its own window
     test executable that links `NoGraphicsAPI_linux_window`, which is
     already on `petafab`. The spec review then found that
     `presentation-imgui` needed its second parent only for a validation
     counter in the example. The author's call: fold it into `imgui-backend`
     too, and drop that counter (see "The other topics").
   - Rejected: keep the joint topics. They existed only because their tests
     needed the callbacks of `linux-wsi` for a surface. Kept, they cost two
     hand-resolved joints at each sync.

## Design

### Archive and rollback

Before any branch moves, each queue branch gets the tag
`pre-wsi-sync/<topic>` on its current tip, as the sync of
`2026-11-30-petafab-base-design.md` did with `pre-petafab/<topic>`. A `/` in
a topic name becomes `-` in the tag. The tag of `linux-wsi` keeps the
callback design and its tests readable for the torus-engine migration.

Rollback before a push: reset each queue branch to its `pre-wsi-sync/` tag,
reset `petafab` to `0e1ef38`, and reset `integration` to its
`pins/integration-<sha>` tag.

### New topic `validation-forwarding`

Validation forwarding has no link to WSI. It changes the debug messenger
block of `create_device`, so it gets its own topic from `petafab`. That
placement is the author's call. The topic takes the slot of `linux-wsi` in the
replay order, just before the new `linux-wsi`.

Behavior on upstream today, inside `#if !defined(NDEBUG)` only: the device
enables `VK_LAYER_KHRONOS_validation` when it is installed. It creates a
messenger for warnings and errors. Its `debug_callback` prints each message to
stderr with the prefix `NoGraphicsAPI validation: `.

The topic ports the content of `1fb885a` and `bbe7ed7`:

- `DeviceDesc` gets `bool validation = true; // Enables the validation layer
  when installed. Builds with NDEBUG have no validation.`
- With `validation = false`, the device enables neither the layer nor the
  debug-utils messenger. The `debug-utils` topic still enables
  `VK_EXT_debug_utils` for object names.
- `debug_callback` keeps the stderr print of upstream. It also calls the error
  callback with the same prefixed text and `fatal = false`, when an error
  callback is set. The text goes into a fixed buffer of 2048 bytes, as on the
  old topic.
- When `validation = true` and the layer is not installed, nothing changes
  from upstream. The device runs without the layer.
- Tests: the `validation = false` and forwarding cases of
  `startup_failures_test.cpp` (from `3078512` and `bbe7ed7`). They do not need
  a window.
- Docs: one line in `docs/vulkan-support.md` names the flag and the
  forwarding.

### New topic `linux-wsi`

The topic starts from the new `petafab`. It holds what the fork adds to the
Linux presentation of upstream. It has two commits:

1. **Fix nga-col.50 in the swapchain code of upstream.** In
   `swapchain_surface_configuration_changed`, take the `UINT_MAX` test from
   `capabilities.currentExtent` again. On Linux, `drawable_extent()` returns
   `window->extent` when `currentExtent` is `UINT_MAX`, so its result can
   never be `UINT_MAX`. The size clauses keep `drawable_extent()`. After the
   fix, a `VK_SUBOPTIMAL_KHR` recreates a swapchain on a surface with no fixed
   extent. The symptom that remains on the new base: on Wayland with Mesa
   WSI, new dmabuf feedback (for example after a change to fullscreen) makes
   each acquire and present return `VK_SUBOPTIMAL_KHR` with no change of
   size. The extent compare of upstream in `acquire` does not fire, so the
   swapchain is never recreated and direct scanout stays lost. This is
   reasoned from the code path, not reproduced (bead nga-col.50). The
   NVIDIA driver of this machine does not show it. The fix is one condition,
   so the fork carries it until upstream takes it. This function is not part of the surface code of upstream (see
   Terms). No driver gives `VK_SUBOPTIMAL_KHR` on demand, and the anti-goals
   forbid a test hook. So no automated test covers this fix. The commit
   message records the gap, and the detector is review. Close nga-col.50 with
   a note that names this gap.
2. **The zero-extent test of nga-col.28.** A new test executable links
   `NoGraphicsAPI_linux_window`, with `SKIP_RETURN_CODE 77`, as upstream's
   `test_presentation` does. It opens the test window and writes
   `extent = {0, 0}` into the `LinuxWindow`. It expects these results:
   - `acquire` returns an empty `SwapchainFrame` and does not crash.
   - After a nonzero `extent`, the next `acquire` recreates the swapchain at
     that size.

   Upstream's `test_presentation` does not check a zero extent. On X11 the
   surface has a fixed extent, so the case runs on Wayland only, and it
   exits 77 on X11.

The other presentation cases of the old topic (`3078512`, `100f706`) are not
ported. Upstream's `test_presentation` makes the same checks on the same kind
of window: the acquired extent equals the window extent, and
`get_drawable_extent` follows a resize. The old `extent_calls` and
`surface_calls` checks have no meaning without the callbacks.

The old commits and what happens to each:

| Commit | Outcome |
|---|---|
| `1fb885a`, `bbe7ed7` validation forwarding | Moved to `validation-forwarding` |
| `1228cf7` feat(wsi): Linux WSI callbacks and surface extent | Retired. `LinuxWindow` of upstream replaces it. |
| `1a9bff5`, `4cf4f08` the missing `create_surface` report and its test | Retired. The callback no longer exists. |
| `1762221` Win32 surface extension name as a string | Retired. It changed the missing-extension check for `callback_surface`, and that code no longer exists. |
| `ec88fe9` nga-col.11, instance extension names once | Retired. No application extension list is left. |
| `171c7a2` nga-col.22, Wayland resize in acquire | Retired. Upstream compares `window->extent` in `acquire`. |
| `3078512`, `100f706` presentation tests | Validation cases moved to `validation-forwarding`. Presentation cases retired: upstream covers them. |
| `bfdbad3` nga-col.28 zero-extent test | Ported (commit 2 above) |
| `717763f` nga-col.27 docs | Retired. Upstream's README and docs describe Linux presentation, and the callbacks never reach the new base. |

Bead nga-col.51 (the application extension names in the startup diagnostic)
is closed as obsolete, because no application extension list is left.

### The other topics

The replay rules of `CLAUDE.md` "Upstream sync" stay. In the replay order,
`validation-forwarding, linux-wsi` replaces `linux-wsi`, and the three joint
topics leave. After this sync the queue has no joint topic. Notes for this
sync:

- **`upstream-test-fixes`.** `ee7545d` adds `set(CMAKE_LINK_DEPENDS_USE_LINKER
  FALSE)` to `tests/shader_install_test.py`, and it changes
  `tests/startup_failures_test.cpp`. For each commit of the topic, `cf3b931`
  (nga-col.46) and `8807a01` (nga-col.45), build the bare new `petafab` and
  run the test that the commit fixed (`test_shader_install` and
  `test_startup_failures`). Drop the commit when that test passes without it.
  A topic that becomes empty leaves the queue.
- **`device-lost`** gets the present-fence cases of
  `presentation-device-lost` (`4097c8a`, `ad10ced`, `ce23312`). They go into
  a window test executable of the topic that links
  `NoGraphicsAPI_linux_window` and uses the test window. They no longer use
  `create_surface` or a headless surface. Their checks stay the same.
- **`pr/16-fixes`** gets the cases of `presentation-pr/16` (`18a1a40`,
  `12ce343`) in the same way.
- **`presentation-imgui`** folds into `imgui-backend`: its commits replay
  onto `imgui-backend`, and the joint leaves the queue. Today the example
  counts the messages that start with `NoGraphicsAPI validation:` through
  the error callback and returns a failure exit status when the count is not
  zero. That counter needs `validation-forwarding`. Drop the counter and its
  exit status. Upstream already prints each message to stderr with that
  prefix, and no gate runs the example. The SDL3 ImGui
  example keeps SDL3 for its window and its ImGui input. Its CMake still
  finds SDL3 itself, as it does today. The example fills one `LinuxWindow`
  from the SDL3 window properties `SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER`,
  `SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER`,
  `SDL_PROP_WINDOW_X11_DISPLAY_POINTER` and
  `SDL_PROP_WINDOW_X11_WINDOW_NUMBER`. The device keeps the pointer from
  `DeviceDesc.window` and reads `extent` from it at each `acquire`. So the
  `LinuxWindow` must outlive the device and must not be a copy. The example
  writes `extent` from `SDL_GetWindowSizeInPixels` before each acquire. It is
  the reference code for the torus-engine migration. It must not use
  upstream's native example window, because that window has no input layer
  for ImGui. The plan also updates `2026-10-28-imgui-backend.md`: assumption
  A3, which names `linux-wsi` as the source of the forwarding, and each line
  that names the merge of `linux-wsi` and `imgui-backend` or the callbacks as
  the APIs that the example uses.
- **`imgui-backend`**, `clang-warnings`, `debug-utils`, `surface-formats`,
  `calibrated-timestamps` and `feature/nga-col.57-fragment-barycentric`
  replay with the normal rules. `pr/16-fixes` and `surface-formats` touch
  swapchain code that `f45c288` changed, so expect conflicts there.
  `debug-utils` and `validation-forwarding` touch the same messenger block.
  With the joint topics gone, the `linux-wsi` × `device-lost` rerere joint is
  gone too. Any new conflict between two topics is resolved by hand and
  recorded in the merge message, as step 4 of "Upstream sync" says.

### Gate change

- The gate runs from a session with `WAYLAND_DISPLAY` set. The zero-extent
  test runs on Wayland only.
- The gate proves that the window tests ran. A missing test passes a check
  for `Skipped`, because upstream registers `test_presentation` only when
  `NoGraphicsAPI_linux_window` exists, and that target disappears without an
  error when the suite configures with `NOGRAPHICSAPI_BUILD_EXAMPLES=OFF`
  and finds neither Xlib nor Wayland. So the gate checks the ctest log for a
  `Passed` line of `test_presentation` and of each fork window test, and a
  missing line fails the gate.
- The Release run also builds and runs the fork window tests, because
  `assert_vk` is a no-op under `NDEBUG`. Its `-R` regex names them next to
  `test_startup_failures` and `test_debug_utils`. Each `ctest` call of the
  gate gets `--no-tests=error`, so a regex that matches no test fails.
- The examples of upstream now build on Linux with `example_window_linux.cpp`
  and not with `example_window_win32.cpp`. So the rule "the only `FAILED:`
  line names `example_window_win32.cpp.o`" becomes "no `FAILED:` line, and
  the examples step builds at least one example target". The configure needs
  Xlib, or wayland-client with wayland-scanner and wayland-protocols
  (`cmake/NoGraphicsAPILinuxWindow.cmake`).

### `CLAUDE.md` changes

These changes go in the commit on `integration` that names the new queue:

- New queue rows: `validation-forwarding` ("validation flag and forwarding
  to the error callback") and `linux-wsi` ("nga-col.50 fix and the
  zero-extent test on `LinuxWindow`").
- Remove the rows of `presentation-device-lost`, `presentation-pr/16` and
  `presentation-imgui`.
- The replay order changes as "The other topics" says.
- Remove the `upstream-test-fixes` row if that topic is empty.
- The "Gate" section changes as "Gate change" says.
- Remove the rerere text about the `linux-wsi` × `device-lost` joint and the
  `presentation-device-lost` merge.
- Step 4 of "Upstream sync" also says that `main()` of
  `tests/startup_failures_test.cpp` from ffe55ac is a joint that no single
  topic holds (nga-col.33). After the replay, the plan checks whether that
  joint still exists. `validation-forwarding`, `device-lost`,
  `surface-formats` and `upstream-test-fixes` touch that file. Keep the
  sentence when the joint exists, with its new commit, and remove it when it
  does not.

## Error handling

No new runtime errors. Each `LinuxWindow` precondition stays the assert of
upstream.

## Testing

- The gate with the changes above.
- `test_startup_failures` covers `validation = false` and forwarding.
- The window test of `linux-wsi` covers the zero extent of nga-col.28.
- The window tests of `device-lost` and `pr/16-fixes` cover the cases of the
  old joint topics.
- Upstream's new tests `test_presentation`, `test_root_storage16` and
  `test_root_storage16_descriptor_buffer` pass.
- The anti-goal check on the header.
- A manual check on KDE Wayland:
  1. Run the SDL3 ImGui example.
  2. Resize the window by hand and with `SDL_SetWindowSize(900, 600)`.
  3. Confirm that the swapchain size follows the window size and that the
     image does not stretch.

## Follow-ups filed by the plan

- torus-engine: move from the callbacks to a `LinuxWindow` from SDL3 window
  properties, with `extent` written before each acquire. The code to change
  is `src/Gpu/Device.cpp`, `src/Gpu/Device.hpp` (`WsiCallbacks`), `src/App`,
  `tests/Unit/App/WindowTests.cpp`, `tests/Gpu/DeviceTests.cpp` (the
  `create_surface` error text), `tests/Gpu/DeviceWindowTests.cpp`,
  `tests/Gpu/OverlayWindowTests.cpp` and `tests/Gpu/TerrainPassWindowTests.cpp`.
  After that, move the pin to the new `integration` SHA.
- nga-col.50 can be offered upstream. Per `CLAUDE.md`, the owner does that,
  not an agent.

## Open beads that overlap

`bd search` in the NoGraphicsAPI bd for `wsi`, `upstream` and
`LinuxWindow` found these beads:

- nga-col.50 (open): fixed by commit 1 of the new `linux-wsi`.
- nga-col.51 (open): obsolete, to close.

No open bead covers the `petafab` sync or `LinuxWindow`.

## Left to the builder

- The exact text of the commits and of the merge messages.
- The names of the window test executables.
