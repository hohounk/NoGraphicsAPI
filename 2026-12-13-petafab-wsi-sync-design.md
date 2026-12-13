# Sync upstream petafab and adopt its Linux WSI

## Intent

Bring the three new `upstream/petafab` commits into the fork queue and
`integration`:

- `f45c288`: Wayland and X11 Vulkan presentation through `LinuxWindow` in `DeviceDesc.window`.
- `903f80d`: native Linux example windows, and the removal of the SDL3 utility adapter.
- `ee7545d`: the optional `storage_root16` capability, the fix of the descriptor heap pointer math, and test fixes.

The reason is the same as for epic nga-col.43. torus-engine and the other
local projects get the development line of upstream. A second reason is that
the fork must stay small. Each fork-only API in code that upstream edits
costs a conflict at each sync.

Upstream now owns Linux presentation. The fork retires its own WSI callbacks
and uses `LinuxWindow`. The fork keeps only what upstream does not give.

## Goals

- `petafab` is fast-forwarded to `upstream/petafab` (`ee7545d` or later). Each
  queue topic is on it, and `integration` is rebuilt from it. The gate of
  `CLAUDE.md` passes.
- The public Linux presentation API of the fork is the API of upstream, plus one
  extension: a headless `LinuxWindow`.
- The fork keeps validation forwarding and the `validation` flag.
- The fork fixes nga-col.50 in the code of upstream.
- The presentation tests of the fork run with no display.
- A torus-engine bead records the migration of torus-engine from the callbacks to `LinuxWindow`.

## Non-goals

- No change to torus-engine in this epic. The pin of torus-engine stays on
  the old `integration` SHA until its own migration bead is done. The tag
  `pins/integration-<sha>` keeps the old SHA fetchable.
- No new features beyond the ones that this document names.
- No change to the Win32 path or the Metal path.

## Anti-goals

- A second Linux surface creation path next to the path of upstream.
- A test-only hook that the public header does not show.
- An `integration` on which `git diff petafab integration` still holds
  `create_surface`, `drawable_extent`, `wsi_user`, `instance_extensions` or
  `instance_extension_count`.

## Approaches

The owner chose each item below on 2026-12-13.

1. **What to do with the WSI callbacks.**
   - Chosen: retire the callbacks and adopt `LinuxWindow`.
   - Rejected: keep both paths. That gives two surface creation paths and a
     conflict in hot code at each sync.
   - Rejected: put the callbacks on the plumbing of upstream. That needs the
     most redesign, and the layer still conflicts.
2. **The test surface.**
   - Chosen: a headless `LinuxWindow` that makes a `VK_EXT_headless_surface`.
   - Rejected: real windows that skip when no display exists. Then the gate
     depends on the compositor, and a session with no display skips the
     coverage and does not report it.
   - Rejected: a test-only surface hook. That is a backdoor that the public
     API does not show.
3. **How `linux-wsi` crosses over.**
   - Chosen: a fresh `linux-wsi` topic on the new `petafab`.
   - Rejected: replay the 12 old commits. Most of them become empty or turn
     into deletions, and the history shows a design that no longer exists.
   - Rejected: two passes. That runs the rejected "keep both" design for one
     cycle and has two passes with conflicts.

## Design

### The new `linux-wsi` topic

The topic starts from the new `petafab`. The old branch tip `bfdbad3` gets
the tag `archive/linux-wsi-callbacks` before the branch moves. The topic has
these commits, in this order:

1. **Validation forwarding.** Port the content of `1fb885a` and `bbe7ed7` and
   the `validation` field of `DeviceDesc`. On `petafab`, upstream always
   enables the layer when it is installed, and its own messenger prints each
   validation message to stderr. The fork forwards each
   message to the error callback, and `validation = false` creates no
   messenger and enables no layer. Keep the comment text of `linux-wsi` for
   the field.
2. **Headless `LinuxWindow`.** Add `bool headless = false;` to `LinuxWindow`.
   When it is true, `display`, `wayland_surface` and `x11_window` must be null
   or zero. The device then enables `VK_EXT_headless_surface`, makes a headless
   surface, and takes the size from `extent`, as on Wayland. The surface of a
   headless window has no fixed extent. The device chooses FIFO, because
   upstream chooses mailbox only for a Wayland surface. Update the assert of
   upstream in `create_device`: the window is headless, or it has a display and
   exactly one native handle. The field is explicit so that a zero-initialized
   `LinuxWindow` still fails the assert. A null display does not silently
   create a headless device.
3. **Fix nga-col.50 on the code of upstream.**
   `swapchain_surface_configuration_changed` must not compare
   `drawable_extent()` with `UINT_MAX`, because on Linux that function returns
   `window->extent` when `currentExtent` is `UINT_MAX`. Take `extent` from
   `capabilities.currentExtent` again for the `UINT_MAX` clause, so that a
   `VK_SUBOPTIMAL_KHR` recreates a swapchain on a surface with no fixed
   extent. The size clauses keep `drawable_extent()`. Add a regression test
   to the headless presentation test: a `VK_SUBOPTIMAL_KHR` on a headless
   surface must recreate the swapchain. If a headless surface cannot give
   `VK_SUBOPTIMAL_KHR` on demand, the plan replaces this test with a unit
   check of the function, and records why.
4. **Tests on the headless window.** Port the presentation cases of
   `startup_failures_test.cpp` (`3078512`, `100f706`, `bfdbad3`) to a
   headless `LinuxWindow`. These cases are presentation, `validation = false`,
   forwarding, and the zero drawable extent of nga-col.28. Drop the cases that
   test the callbacks (`1a9bff5`, `4cf4f08`, `ec88fe9`). Drop the
   Wayland and XCB windows of the test. Upstream's
   `tests/presentation_linux_test.cpp` covers real windows.
5. **Docs.** `docs/vulkan-support.md` names the headless `LinuxWindow` and
   validation forwarding in one or two lines each. Remove every mention of
   the callbacks.

The commits that the new topic retires, each with its reason:

| Commit | Reason |
|---|---|
| `1228cf7` feat(wsi): Linux WSI callbacks and surface extent | Replaced by `LinuxWindow` of upstream |
| `1a9bff5`, `4cf4f08` the missing `create_surface` report and its test | The callback no longer exists |
| `1762221` Win32 surface extension name as a string | Upstream changed this code. The plan checks if the fix is still necessary on the new `petafab`, and keeps it as its own commit if it is. |
| `ec88fe9` nga-col.11, instance extension names once | No application extension list is left |
| `171c7a2` nga-col.22, Wayland resize in acquire | Upstream compares `window->extent` in `acquire` |
| `717763f` nga-col.27 docs | Upstream's README and docs describe Linux presentation |

Bead nga-col.51 (the application extension names in the startup diagnostic)
is closed as obsolete. No application extension list is left.

### The other topics

The replay order and rules of `CLAUDE.md` "Upstream sync" stay. Notes for this sync:

- **`upstream-test-fixes`.** `ee7545d` changes `tests/shader_install_test.py`
  for the ld dependency file, and changes `tests/startup_failures_test.cpp`.
  The replay drops `cf3b931` (nga-col.46) and `8807a01` (nga-col.45) if
  upstream fixed the same failure. The plan checks each one against the gate
  on the new `petafab` with that commit left out. A topic that becomes empty
  leaves the queue, as the rule of `CLAUDE.md` says.
- **`presentation-device-lost`** and **`presentation-pr/16`** are recreated
  as before. Their test cases use the headless `LinuxWindow` and no
  `create_surface`. The joint of `linux-wsi` and `device-lost` is resolved by
  hand once. The new resolution is recorded in the merge message, because the
  old `rr-cache` entries no longer apply.
- **`presentation-imgui`.** The SDL3 ImGui example keeps SDL3 for its window
  and its ImGui input. It fills a `LinuxWindow` from the SDL3 window
  properties `SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER`,
  `SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER`, `SDL_PROP_WINDOW_X11_DISPLAY_POINTER`
  and `SDL_PROP_WINDOW_X11_WINDOW_NUMBER`. It writes `extent` from
  `SDL_GetWindowSizeInPixels` before each acquire. The example is also the
  reference code for the torus-engine migration. The example must not use
  upstream's native Linux example window, because that window has no input
  layer for ImGui.
- **`imgui-backend`**, `device-lost`, `pr/16-fixes`, `clang-warnings`,
  `debug-utils`, `surface-formats`, `calibrated-timestamps` and
  `feature/nga-col.57-fragment-barycentric` replay with the normal rules.
  `pr/16-fixes` and `surface-formats` touch swapchain code that `f45c288`
  changed, so expect conflicts there.

### Gate change

The examples of upstream now build on Linux with `example_window_linux.cpp`
and no longer with `example_window_win32.cpp`. The gate rule "the only
`FAILED:` line names `example_window_win32.cpp.o`" becomes "no `FAILED:`
line". The configure needs Xlib, or wayland-client with wayland-scanner and
wayland-protocols (`cmake/NoGraphicsAPILinuxWindow.cmake`). The examples
step of the gate must build at least one example target. The plan updates
the "Gate" section of `CLAUDE.md` in the same commit that names the new
queue.

### `CLAUDE.md` changes

- In the queue table, the `linux-wsi` row now reads: "Headless
  `LinuxWindow`, validation forwarding, nga-col.50".
- Remove the `upstream-test-fixes` row if that topic is empty.
- The gate rule changes as the section above says.
- The rerere text about the `linux-wsi` × `device-lost` joint names the new
  resolution commit.

## Error handling

No new runtime errors. A headless window whose instance has no
`VK_EXT_headless_surface` fails `create_device` with the error path of
upstream for a missing surface extension. The `headless` precondition is an
assert, as are the other preconditions of `LinuxWindow`.

## Testing

- The gate of `CLAUDE.md` with the new examples rule.
- `test_startup_failures` covers the headless presentation, the zero extent,
  `validation = false`, forwarding, and the nga-col.50 regression test.
- The new tests of upstream (`test_presentation_linux`, `root_storage16`) pass,
  or skip with no display as upstream designed them.
- `git diff petafab integration` holds none of the retired callback names
  (see Anti-goals).
- A manual check runs the SDL3 ImGui example on KDE Wayland, resizes the
  window, and confirms that the image does not stretch. Use the same
  procedure as nga-col.22.

## Follow-ups filed by the plan

- torus-engine: change `src/Gpu/Device.cpp` and `src/App` from
  `create_surface`/`drawable_extent` to a `LinuxWindow` from SDL3 window
  properties, with `extent` written before each acquire. Then update
  `tests/Gpu/DeviceTests.cpp`, which checks the `create_surface` error text.
  After that, move the pin to the new `integration` SHA.
- nga-col.50 can be offered upstream as a report. Per `CLAUDE.md`, the owner
  does that, not an agent.

## Open beads that overlap

`bd search` in the NoGraphicsAPI bd for `wsi`, `upstream` and
`LinuxWindow` found these beads:

- nga-col.50 (open): fixed by commit 3 of the new topic.
- nga-col.51 (open): obsolete, to close.

No open bead covers the `petafab` sync or `LinuxWindow`.

## Left to the builder

- The exact text of the commits and of the merge messages.
- Where the headless branch goes in `create_device`, near the surface
  extension choice of upstream.
- Whether `1762221` is still necessary (see the table above).
