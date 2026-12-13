---
spec-review:
  reviewers: [comprehension, zoom-out, code-reality]
  missing: []
  kept: 0
  rejected: 0
  deferred: []
---

# create_device returns an error for a malformed LinuxWindow (nga-col.67)

## Outcome: not built (2026-12-13)

The owner rejected this design after the review. The zoom-out review found that it reverses the decision of the nga-col.59 design,
`2026-12-13-petafab-wsi-sync-design.md`, section Error handling: "No new runtime errors. Each `LinuxWindow` precondition stays the
assert of upstream". It also adds a fork change to the surface code of upstream. The owner kept that decision. The reasons are a
small fork with no sync conflicts in upstream code, and the rule of upstream AGENTS.md that documented preconditions are asserts.
torus-engine compiles the fork with `-UNDEBUG` in every preset, so a rule that upstream makes stricter ends the torus tests at once.
Only a rule that upstream relaxes drifts with no signal. nga-col.67 is closed as won't-do. torus-fqx.288 records `CheckWindow` as a
deliberate copy and adds a pin-bump comparison.

The review also found these defects, which the text below still holds:
- The gate uses each name in `R` as a build target and as a test name, so three ctest names of one target fail the Release build.
- The torus-engine tests match the detail text of `CheckWindow`, and this design leaves the fork wording open.
- torus-engine compiles the fork with asserts in every preset, not only in Debug.
- The gate cannot detect the `-Wswitch` warning, because the build has no `-Werror`.

## Intent

`create_device` on Linux checks the `LinuxWindow` rules with an assert only. The rules are: `display` is not null, and exactly one of
`wayland_surface` and `x11_window` is set. With asserts on, a malformed window ends the process. With `NDEBUG`, the check is gone,
and the malformed window goes on into Vulkan surface creation. torus-engine builds its Debug presets with asserts on. So it copies
the three rules into `CheckWindow` in its `src/Gpu/Device.cpp` and calls that before `gpu::create_device`. That copy drifts silently
when the fork changes the rules.

What this gives: the fork owns the rules, every user gets an error and not an abort, and torus-engine deletes `CheckWindow`.
It was worth it when torus-engine deletes `CheckWindow` and its tests still pass with the fork error mapped to
`surface_creation_failed`.

Goals:
- `create_device` returns `DeviceInit{.device = nullptr, .error = Error::invalid_window}` for each of the three malformed windows,
  in builds with and without `NDEBUG`.
- One fork test for each malformed window.

Non-goals:
- No other `DeviceDesc` check changes. `desired_queue_count` and `desired_swapchain_image_count` stay asserts.
- No Win32 or Metal change. The Win32 `window` is an opaque `HWND`, and the owner has no Mac.
- No check that the handles are live or of the right kind. Fake non-null handles pass the check.

Anti-goal: a general input-validation layer. AGENTS.md treats the library as a thin wrapper. This change only moves a check that
exists into the error path, because the window comes from the platform at initialization, which AGENTS.md lets return an error.

## Approaches

The owner chose the error value and the handling of `device_info` (2026-12-13, this session):

1. **New `Error::invalid_window` (chosen).** It goes after `out_of_memory`, so the values 0 to 4 do not change. torus-engine maps it
   1:1 to `surface_creation_failed`.
2. `Error::unsupported` (rejected). torus-engine maps `unsupported` to `no_capable_device` (`src/Gpu/Device.cpp`, the return of
   the `create_device` failure branch). A malformed window would then read as "no capable GPU".
3. New `Error::invalid_argument` (rejected). It is less precise. Its only benefit is later checks of other inputs, and AGENTS.md
   discourages those.

The `-Wswitch` warning: `examples/device_info/device_info.cpp` exists on `pr/16-fixes` only (`git cat-file -e <branch>:<path>` on `petafab` and
each queue topic). It switches over `gpu::Error` with
no `default`, so the new value makes clang warn on `integration`. Chosen: one commit on `pr/16-fixes` adds `default: break;`.
That commit compiles before `invalid_window` exists, so the two topics stay independent. Rejected: cut nga-col.67 from
`pr/16-fixes` (ties a general fix to the PR #16 carry), and leave the warning.

## Design

Topic `feature/nga-col.67-linux-window-error`, cut from `petafab` `ee7545d`. The assert came from upstream commit `f45c288`,
which is on `petafab`, so no fork topic owns the line.

1. `include/NoGraphicsAPI/NoGraphicsAPI.hpp`: append `invalid_window` to `enum class Error`. In the comment above
   `struct LinuxWindow`, say that `create_device` returns `Error::invalid_window` when the rules do not hold.
2. `src/NoGraphicsAPI.cpp`, `create_device`, the `__linux__` branch: replace the assert with an `if` that runs before any
   Vulkan call. It calls `error_callback` once, not fatal, with one message for each case (null display, neither surface,
   both surfaces), and returns `{.error = Error::invalid_window}`. A null `desc.window` stays valid (no presentation).
3. `tests/api_test.cpp`: the `static_assert` on the `Error` values also checks `invalid_window == 5`.
4. New `tests/linux_window_errors_test.cpp`, target `test_linux_window_errors`, only when `CMAKE_SYSTEM_NAME` is `Linux`. It links
   `NoGraphicsAPI::NoGraphicsAPI` only, needs no window system and no GPU, and uses fake handles (`uintptr(1)`), as
   `test_startup_failures` already does. Three ctest entries, one process each, so an abort in one case does not hide another:
   `test_linux_window_null_display`, `test_linux_window_no_surface`, `test_linux_window_both_surfaces`. Each one checks
   `!init.device`, `init.error == gpu::Error::invalid_window`, one callback report, not fatal, and the case's message.
5. `docs/vulkan-support.md`, the `LinuxWindow` paragraph: one sentence about `Error::invalid_window`.

`pr/16-fixes`: one commit adds `default: break;` to the switch in `examples/device_info/device_info.cpp`.

`integration`, in this checkout:
- `CLAUDE.md` commits: a queue row for the topic, the topic at the end of the replay order of "Upstream sync" step 3, and the
  three test names in the gate list `R`, because the check must hold under `NDEBUG`. They are not window tests, so not in `W`.
- Before the merges, `git merge-tree --write-tree --name-only` of the topic against each queue topic. `validation-forwarding`,
  `pr/16-fixes`, `debug-utils`, `calibrated-timestamps`, `feature/nga-col.57-fragment-barycentric` and `imgui-backend` change the
  header, `tests/api_test.cpp` or `docs/vulkan-support.md` (`git diff --stat petafab...<topic>`). A conflict is resolved on the topic.
- Merge `pr/16-fixes` again and the topic with `--no-ff`. Run the gate. The examples build must not warn about the switch.

After `integration` has the change: file a torus-engine bead under torus-fqx (`bd-file --repo /home/hoho/katsepolygon/torus-engine`)
for the pin bump, the mapping of `invalid_window` to `surface_creation_failed`, and the removal of `CheckWindow`.

## Testing

TDD: the three tests and the `api_test` assert come first and fail. In a Debug build the old assert aborts each case. Then the
change makes them pass. The gate runs them in the suite build and in the Release build.

## Left to the builder

The wording of the three messages, and the CMake layout of the new test.

## Overlap

`bd search LinuxWindow`, `bd search 'invalid window'` and `bd list --desc-contains create_device` in the `nga` database find
no open bead that overlaps, apart from nga-col.67.
