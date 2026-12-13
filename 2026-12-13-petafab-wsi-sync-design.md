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
costs a conflict at each sync.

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
- **Nested KWin.** `kwin_wayland --virtual` in a private D-Bus session. It
  is a Wayland compositor with no screen, so a test can open a real Wayland
  window without a window on the desktop of the user.

## Goals

- `petafab` is fast-forwarded to `upstream/petafab` (`ee7545d` or later). Each
  queue topic is on it, and `integration` is rebuilt from it. The gate passes.
- The public Linux presentation API of the fork is the API of upstream, with
  no change to `LinuxWindow` and no change to the surface code of upstream.
- The fork keeps validation forwarding and the `validation` flag.
- The fork fixes nga-col.50 in the code of upstream.
- The presentation tests of the fork run on real Wayland windows in a nested
  KWin. They need no display of the user and open no window on the desktop.
- A torus-engine bead records the migration of torus-engine from the callbacks to `LinuxWindow`.

## Non-goals

- No change to torus-engine in this epic. The pin of torus-engine stays on
  the old `integration` SHA until its own migration bead is done. Step 2 of
  "Upstream sync" in `CLAUDE.md` creates the tag `pins/integration-<sha>`
  before `integration` moves, so the old SHA stays fetchable.
- No new features beyond the ones that this document names.
- No change to the Win32 path or the Metal path.

## Anti-goals

- A second Linux surface creation path next to the path of upstream.
- A fork-only field, branch or test hook in the surface code of upstream.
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
   - Chosen: real Wayland windows from `NoGraphicsAPI_linux_window`, in a
     nested KWin that the gate starts. The owner first chose a headless
     `LinuxWindow`, then changed to this after the spec review. The headless
     field was the only fork API left in the new surface code of upstream. A
     headless surface also may not offer `IMMEDIATE`, which upstream asks for
     when `vsync` is off.
   - Rejected: a fork-only `bool headless` in `LinuxWindow`, for the reasons
     above.
   - Rejected: real windows on the desktop of the user. Windows show during
     each gate run, and a session with no display skips the coverage.
   - Rejected: a test-only surface hook that the public header does not show.
3. **How `linux-wsi` crosses over.**
   - Chosen: a fresh `linux-wsi` topic on the new `petafab`.
   - Rejected: replay the 12 old commits. Most of them become empty or turn
     into deletions, and the history shows a design that no longer exists.
   - Rejected: two passes. That runs the rejected "keep both" design for one
     cycle and has two passes with conflicts.

## Design

### Archive

Before any branch moves, the old `linux-wsi` tip `bfdbad3` gets the tag
`archive/linux-wsi-callbacks`. The tag keeps the callback design and its tests
readable for the torus-engine migration.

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

### New topic `linux-wsi`

The topic starts from the new `petafab`. It has these commits, in this order:

1. **The nested KWin wrapper.** Copy torus-engine
   `tools/test/nested-kwin.py` to `tools/nested-kwin.py`. Remove the parts
   that only torus-engine needs, for example `TORUS_*` variables. Rename
   them. The wrapper starts `dbus-run-session -- kwin_wayland --virtual`. It
   runs the command with `WAYLAND_DISPLAY` of the nested socket and with no
   `DISPLAY`, so `NoGraphicsAPI_linux_window` cannot fall back to the X
   server of the desktop. It stops KWin after the command. When
   `kwin_wayland` is missing, it runs the command with no display, so each
   window test exits 77 (skip). A copy is chosen over a reference into
   torus-engine because the fork must build and gate alone.
2. **Fix nga-col.50 on the code of upstream.** In
   `swapchain_surface_configuration_changed`, take the `UINT_MAX` test from
   `capabilities.currentExtent` again. On Linux, `drawable_extent()` returns
   `window->extent` when `currentExtent` is `UINT_MAX`, so its result can
   never be `UINT_MAX`. The size clauses keep `drawable_extent()`. After the
   fix, a `VK_SUBOPTIMAL_KHR` recreates a swapchain on a surface with no fixed
   extent. No driver gives `VK_SUBOPTIMAL_KHR` on demand, and the anti-goals
   forbid a test hook. So no automated test covers this fix. The commit
   message records the gap, and the detector is review. Close nga-col.50 with
   a note that names this gap.
3. **Presentation tests on a real window.** Port the presentation cases of
   `startup_failures_test.cpp` (`3078512`, `100f706`, `bfdbad3`) to a
   `LinuxWindow` from `NoGraphicsAPI_linux_window`. Move them into a new
   test executable that links that library, as upstream's `test_presentation`
   does, with `SKIP_RETURN_CODE 77`. Keep the cases that do not need a window
   in `test_startup_failures`. The zero-extent case of nga-col.28 writes
   `extent = {0, 0}` into the `LinuxWindow` and expects these results:
   - `acquire` returns an empty `SwapchainFrame` and does not crash.
   - After a nonzero `extent`, the next `acquire` recreates the swapchain at
     that size.

   The test changes `extent` itself. It does not need the compositor to
   resize the window. Drop the cases that test the callbacks (`1a9bff5`,
   `4cf4f08`, `ec88fe9`), the Wayland and XCB windows of the old test, and
   its headless surface.
4. **Docs.** Remove every mention of the callbacks from `README.md` and
   `docs/`. Add one line to `docs/building.md`: the presentation tests need
   `kwin_wayland` and run through `tools/nested-kwin.py`.

The old commits and what happens to each:

| Commit | Outcome |
|---|---|
| `1fb885a`, `bbe7ed7` validation forwarding | Moved to `validation-forwarding` |
| `1228cf7` feat(wsi): Linux WSI callbacks and surface extent | Retired. `LinuxWindow` of upstream replaces it. |
| `1a9bff5`, `4cf4f08` the missing `create_surface` report and its test | Retired. The callback no longer exists. |
| `1762221` Win32 surface extension name as a string | Retired. It changed the missing-extension check for `callback_surface`, and that code no longer exists. |
| `ec88fe9` nga-col.11, instance extension names once | Retired. No application extension list is left. |
| `171c7a2` nga-col.22, Wayland resize in acquire | Retired. Upstream compares `window->extent` in `acquire`. |
| `3078512`, `100f706`, `bfdbad3` tests | Ported (commit 3 above, and `validation-forwarding`) |
| `717763f` nga-col.27 docs | Retired. Upstream's README and docs describe Linux presentation. |

Bead nga-col.51 (the application extension names in the startup diagnostic)
is closed as obsolete, because no application extension list is left.

### The other topics

The replay rules of `CLAUDE.md` "Upstream sync" stay. In the replay order,
`validation-forwarding, linux-wsi` replaces `linux-wsi`. Notes for this sync:

- **`upstream-test-fixes`.** `ee7545d` adds `set(CMAKE_LINK_DEPENDS_USE_LINKER
  FALSE)` to `tests/shader_install_test.py`, and it changes
  `tests/startup_failures_test.cpp`. For each commit of the topic, `cf3b931`
  (nga-col.46) and `8807a01` (nga-col.45), build the bare new `petafab` and
  run the test that the commit fixed (`test_shader_install` and
  `test_startup_failures`). Drop the commit when that test passes without it.
  A topic that becomes empty leaves the queue.
- **`presentation-device-lost`** and **`presentation-pr/16`** are joint
  topics. They are made again by a merge of their two replayed topics, and
  then their own commits are replayed. Their test cases move to the window
  test executable of commit 3 and use a `LinuxWindow`, not `create_surface`.
  The old resolution of the `linux-wsi` × `device-lost` joint was about the
  callbacks. Do not take it from rerere. Resolve the new joint by hand and
  record it in the merge message, as step 4 of "Upstream sync" says.
- **`presentation-imgui`.** The SDL3 ImGui example keeps SDL3 for its window
  and its ImGui input. Its CMake still finds SDL3 itself, as it does today.
  The example fills one `LinuxWindow` from the SDL3 window properties
  `SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER`,
  `SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER`,
  `SDL_PROP_WINDOW_X11_DISPLAY_POINTER` and
  `SDL_PROP_WINDOW_X11_WINDOW_NUMBER`. The device keeps the pointer from
  `DeviceDesc.window` and reads `extent` from it at each `acquire`. So the
  `LinuxWindow` must outlive the device and must not be a copy. The example
  writes `extent` from `SDL_GetWindowSizeInPixels` before each acquire. It
  is the reference code for the torus-engine migration. It must not use
  upstream's native example window, because that window has no input layer
  for ImGui.
- **`imgui-backend`**, `device-lost`, `pr/16-fixes`, `clang-warnings`,
  `debug-utils`, `surface-formats`, `calibrated-timestamps` and
  `feature/nga-col.57-fragment-barycentric` replay with the normal rules.
  `pr/16-fixes` and `surface-formats` touch swapchain code that `f45c288`
  changed, so expect conflicts there. `debug-utils` and
  `validation-forwarding` touch the same messenger block.

### Gate change

- The suite `ctest` of the gate runs as `tools/nested-kwin.py -- ctest ...`.
- The examples of upstream now build on Linux with `example_window_linux.cpp`
  and not with `example_window_win32.cpp`. So the rule "the only `FAILED:`
  line names `example_window_win32.cpp.o`" becomes "no `FAILED:` line, and
  the examples step builds at least one example target". The configure needs
  Xlib, or wayland-client with wayland-scanner and wayland-protocols
  (`cmake/NoGraphicsAPILinuxWindow.cmake`).
- The gate also requires that the window tests ran and did not skip. A skip
  of `test_presentation` or of the fork window tests fails the gate on this
  machine, because `kwin_wayland` is installed here.

### `CLAUDE.md` changes

These changes go in the commit on `integration` that names the new queue:

- New queue rows: `validation-forwarding` ("validation flag and forwarding
  to the error callback") and `linux-wsi` ("nga-col.50 fix, presentation
  tests on `LinuxWindow` in a nested KWin").
- The replay order changes as "The other topics" says.
- Remove the `upstream-test-fixes` row if that topic is empty.
- The "Gate" section changes as "Gate change" says.
- The rerere text about the `linux-wsi` × `device-lost` joint names the new
  resolution merge.

## Error handling

No new runtime errors. Each `LinuxWindow` precondition stays the assert of
upstream. `tools/nested-kwin.py` exits 2 with a line that starts with
`nested-kwin:` when KWin does not start, and the gate then fails.

## Testing

- The gate with the changes above.
- `test_startup_failures` covers `validation = false` and forwarding.
- The fork window test executable covers presentation, the zero extent of
  nga-col.28, and the cases of `presentation-device-lost` and
  `presentation-pr/16`.
- Upstream's new tests `test_presentation`, `test_root_storage16` and
  `test_root_storage16_descriptor_buffer` pass.
- The anti-goal check on the header.
- A manual check on KDE Wayland, not in the nested KWin:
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
- nga-col.50 and a headless `LinuxWindow` as a test aid can be offered
  upstream. Per `CLAUDE.md`, the owner does that, not an agent.

## Open beads that overlap

`bd search` in the NoGraphicsAPI bd for `wsi`, `upstream` and
`LinuxWindow` found these beads:

- nga-col.50 (open): fixed by commit 2 of the new `linux-wsi`.
- nga-col.51 (open): obsolete, to close.

No open bead covers the `petafab` sync or `LinuxWindow`.

## Left to the builder

- The exact text of the commits and of the merge messages.
- The name of the fork window test executable.
- Which parts of `nested-kwin.py` torus-engine alone needs.
