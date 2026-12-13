---
plan-review:
  reviewers: [code-reality, conformance]
  missing: []
  kept: 2
  rejected: 0
  deferred: []
---

# Petafab WSI Sync Implementation Plan

> **For agentic workers:** Execution is tracked in bd (beads), not by checkbox state: convert this plan's tasks to a bd epic with child tasks (`bd create --parent`, `bd dep add` for ordering), then work it via `bd ready` / `bd update <id> --claim` / `bd close`. Every task goes through Execution Handoff step 6. A stale task gets a fresh `task-specifier` first. Every dispatched task then gets a fresh `implementer` (Agent tool). The checkbox (`- [ ]`) syntax below is for human readability.

**Goal:** Move the fork queue and `integration` onto `upstream/petafab` `ee7545d`, which adds native Linux presentation through `LinuxWindow`. The fork retires its own WSI callbacks and its three joint topics. torus-engine and the other consumers then get the development line of upstream, and the fork stays small: no fork API in the new surface code of upstream, and no hand-resolved joint at each later sync.

**Rejected alternatives:**
- Keep the WSI callbacks beside `LinuxWindow`: two surface creation paths, and a conflict in hot upstream code at each sync.
- Rebuild the callbacks on the plumbing of upstream: the most redesign, and the layer still conflicts.
- A fork-only `bool headless` in `LinuxWindow` for the tests: the only fork API in the new surface code of upstream. A headless surface also may not offer `IMMEDIATE`.
- A nested `kwin_wayland --virtual` for the window tests: its premise was false, because upstream's test window is an unmapped surface. A gate with no display is a non-goal.
- A test-only surface hook: a backdoor that the public header does not show.
- Replay the 12 old `linux-wsi` commits: most become empty or turn into deletions.
- Sync in two passes: one cycle of the rejected "keep both" design.
- Keep the joint topics: they existed only because their tests needed the callbacks for a surface.

**Architecture:** `petafab` fast-forwards to `upstream/petafab`. Each queue branch gets a `pre-wsi-sync/<topic>` tag first. Two topics are new on `petafab`: `validation-forwarding` and a fresh `linux-wsi`. Every other topic is rebased onto `petafab` in its worktree. The tests of the joint topics move into window test executables of their parent topics, which link upstream's `NoGraphicsAPI_linux_window`. `integration` is rebuilt with `--no-ff` merges and `CLAUDE.md` commits, and the new gate runs on it.

**Tech Stack:** git (rebase, merge, rerere, range-diff), CMake, Ninja, clang with libc++, CTest, Slang and SPIRV-Tools, Wayland and Xlib, SDL3, Python 3.

**Spec:** `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans/2026-12-13-petafab-wsi-sync-design.md` (branch `plans`, commit `3bfd552`).

**Detail horizon:** Tasks 1 and 2 carry full depth. Tasks 3 to 10 are tapered to their frozen contracts and get specified at dispatch. A replay conflict depends on the code at dispatch time, so a step written now would be stale.

No `Suite:` is declared. The repository has no test runner. Each task builds and runs the tests it names in a scratch build directory, and Task 10 runs the gate of `CLAUDE.md`. Self-Review item 7 (rehearsal) is skipped for that reason. Self-Review item 8 (lane trailers) is skipped: the main checkout holds no `projects.toml`.

**Repository notes (this fork, overrides the skill defaults):**
- This plan and its spec live on the orphan branch `plans`, in `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans`. Execution Handoff step 2 commits them there with plain `git commit`, not with `main-checkout-commit`, because `main` takes no fork commits. `Spec-base` of a task is the tip of the branch whose tree the task reads: `upstream/petafab` (`ee7545df613e9337c67088e2d2c7f3dd6c4f198e`) for Tasks 1 and 2.
- No epic branch is cut, and Execution Handoff step 5 (`bead-start`) does not run. Each task works in the worktree that it names. The topic worktrees exist already under `.worktrees/`. The main checkout stays on `integration`.
- Execution Handoff steps 8 and 9 (`/simplify`, `review-branch`) do not run as written. Every task goes through its task review (step 7), the replays and the new window tests of Tasks 3, 4, 5 and 7 included. Task 10 runs `review-branch --base petafab` over the rebuilt `integration` once, so that it reads the whole fork diff (`CLAUDE.md`: `git diff petafab integration` is the whole fork), as the epic review. Step 10 does not merge into `main` or `master`. The section "Finish" at the end of this plan replaces it.
- A rebase stops at each conflict. Continue it with `GIT_EDITOR=true git rebase --continue`, so that no editor opens. An interactive rebase (`-i`) is not available here.

## Global Constraints

- The adaptation rule of `CLAUDE.md`: when a replay conflicts, keep `petafab`'s API and edit the patch to match. Never put back an API, a field, a file or a signature that `petafab` removed.
- The callbacks retire: `DeviceDesc::create_surface`, `drawable_extent`, `wsi_user`, `instance_extensions` and `instance_extension_count` never reach the new `petafab`. A replayed commit that uses them is adapted to `LinuxWindow` of upstream or dropped, with the reason.
- No change to the surface code of upstream: `LinuxWindow`, and the parts of `create_device` that choose the surface extension and create the `VkSurfaceKHR`. No fork field, branch or test hook there.
- A window test uses upstream's test window, `open_example_window(nullptr, width, height)` of `NoGraphicsAPI_linux_window`, with `SKIP_RETURN_CODE 77`, as upstream's `test_presentation` does. Its CMake registration sits inside `if(TARGET NoGraphicsAPI_linux_window)`. It does not repeat a check that `test_presentation` makes.
- Drop a topic commit that `petafab` already covers. A dropped commit has no commit of its own: record each drop with its reason in the bd task notes. Task 10 copies every drop into the message of the `integration` merge of that topic, or, for a topic that left the queue, into the message of its `CLAUDE.md` commit.
- Commit messages during a replay. A commit that replays with no conflict keeps its original message. At a commit where the rebase stops on a conflict, resolve it, `git add` the files, and run `git commit -F <file>` with the original message plus one paragraph that names each resolved file and the reason. Then run `GIT_EDITOR=true git rebase --continue`. A replayed commit keeps its original subject.
- New commits (a new topic commit, a fold commit, a merge commit, a `CLAUDE.md` commit) end the subject with the bd id of their task in parentheses, written below as `(<task bead>)`. Replace that token with the id that Execution Handoff step 4 gave the task.
- A rerere resolution is checked, not trusted. The `rr-cache` holds resolutions of joints between the old topics, some about the callbacks. After each merge or rebase step that rerere resolved, compare each such file with `git diff petafab -- <file>` before the commit. A resolution that brings back a retired callback is wrong: run `git rerere forget <file>` and resolve by hand.
- Fix the replay, add no feature beyond the spec. A gap that a task finds becomes a bead under nga-col.
- No fork commit on `petafab` or `main`. Both are fast-forward mirrors.
- No resolution that exists only on `integration` (nga-col.33). A conflict in a merge into `integration` is resolved on a topic, and the merge is repeated.
- No `git push`. The section "Finish" asks the owner.
- No `git stash`, no `git reset --hard` (denied on this host), no `rm -rf` (use `tmp-rm`). A worktree that must move a branch uses `git switch -C` or `git rebase`.
- `.git/hooks/pre-commit` rejects staged conflict markers. Never pass `--no-verify`.
- Build flags of every scratch build: `-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi"`. A scratch build directory comes from `mktemp -d /tmp/nga-wsi-sync.XXXX` and is removed with `tmp-rm` at the end of the task.
- A build with `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON` adds `-DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src`. When that directory is missing, first run `git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src` and check that `git -C /tmp/imgui-ref/src rev-parse HEAD` prints `b916186e66aa3c02b72c6ca17455516512ed8049`.
- Window tests run from a session with `WAYLAND_DISPLAY` set. A window test that exits 77 on this machine is a failure of the task, not a pass.
- The upstream test `test_command_context` is a known flake ("Timestamp readback failed in batch 3"). One failure of it alone is not a finding. Record it in the bd task notes.
- AGENTS.md rules apply to every line of C++ that a task writes: no C++ standard library headers, our own integer types, no `auto` for locals, designated initializers, no lambdas, 160-column lines, `Span`/`ByteSpan`/`GpuRange` by value.
- Commit messages: conventional commits. End with the attribution lines that the session carries.

---

### Task 1: Base branch, safety tags and the end of `upstream-test-fixes`

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** `petafab` equals `upstream/petafab`, every queue branch has a `pre-wsi-sync/<topic>` tag, `integration` has its `pins/integration-<sha>` tag, and a measurement on the new `petafab` shows that `upstream-test-fixes` has no commit left to carry.

**Acceptance criteria:**
- `git rev-parse petafab` equals `git rev-parse upstream/petafab`, and that sha starts with `ee7545d` or is a descendant of it.
- 13 tags `pre-wsi-sync/<topic>` exist, each equal to the tip of its branch before this task. A `/` in a branch name is `-` in the tag.
- The tag `pins/integration-<short sha>` points at the `integration` tip.
- On the new `petafab`, `test_startup_failures` and `test_shader_install` pass in a Debug build with the gate flags, and both fixes of `upstream-test-fixes` are present in the tree of `petafab`. The bd task notes record that the topic leaves the queue, with the two drop reasons.

**Files:**
- none. The task creates refs and measures.

**Interfaces:**
- Consumes: the remote-tracking branch `upstream/petafab` (source: existing). The queue branches of `CLAUDE.md` (source: existing).
- Produces: `petafab` at `upstream/petafab`. Tag `pins/integration-<sha>`. Tags `pre-wsi-sync/upstream-test-fixes`, `pre-wsi-sync/device-lost`, `pre-wsi-sync/linux-wsi`, `pre-wsi-sync/pr-16-fixes`, `pre-wsi-sync/clang-warnings`, `pre-wsi-sync/debug-utils`, `pre-wsi-sync/surface-formats`, `pre-wsi-sync/calibrated-timestamps`, `pre-wsi-sync/feature-nga-col.57-fragment-barycentric`, `pre-wsi-sync/imgui-backend`, `pre-wsi-sync/presentation-device-lost`, `pre-wsi-sync/presentation-pr-16`, `pre-wsi-sync/presentation-imgui`. The decision "`upstream-test-fixes` leaves the queue", recorded in the bd task notes.

**Assumptions:**
- A1: every queue branch has `petafab` `0e1ef38` as an ancestor, and `petafab` fast-forwards to `upstream/petafab` (source: `git merge-base --is-ancestor`, 2026-12-13).
- A2: the tree of `upstream/petafab` holds `values[index] = {.specVersion = 1};` in `tests/startup_failures_test.cpp` and `set(CMAKE_LINK_DEPENDS_USE_LINKER FALSE)` in `tests/shader_install_test.py`, and both tests passed on it with the gate flags (source: measurement of 2026-12-13 in a scratch build).
- A3: the main checkout is on `integration` and clean (source: `git worktree list`, 2026-12-13).

- [ ] **Step 1: Check the main checkout and the worktrees for uncommitted work**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git status --porcelain
for w in $(git worktree list --porcelain | sed -n 's/^worktree //p'); do s=$(git -C "$w" status --porcelain); test -n "$s" && echo "DIRTY: $w"; done; echo done
```

Expected: no status lines and no `DIRTY:` line, then `done`. When the output names a worktree, stop and ask the owner. Do not commit or discard another session's work.

- [ ] **Step 2: Fetch upstream and check that no ref of this task exists yet**

```bash
git fetch upstream
git merge-base --is-ancestor petafab upstream/petafab; echo "ff=$?"
git tag -l 'pre-wsi-sync/*' | wc -l
git rev-parse --short upstream/petafab
```

Expected: `ff=0`, `0`, and a sha that is `ee7545d` or newer. If `ff=1`, upstream rewrote `petafab`: stop and ask the owner (`CLAUDE.md`, "Upstream sync" step 1). If the count is not 0, an earlier run left tags: stop and report. If the sha is newer than `ee7545d`, report the new commits with `git log --oneline ee7545d..upstream/petafab` in the bd task notes before you go on.

- [ ] **Step 3: Tag the `integration` tip and every queue branch**

```bash
T="pins/integration-$(git rev-parse --short=7 integration)"
git rev-parse --verify -q "refs/tags/$T" || git tag "$T" integration
test "$(git rev-parse "$T^{commit}")" = "$(git rev-parse integration)" && echo "pin ok: $T"
for b in upstream-test-fixes device-lost linux-wsi pr/16-fixes clang-warnings debug-utils surface-formats calibrated-timestamps \
         feature/nga-col.57-fragment-barycentric imgui-backend presentation-device-lost presentation-pr/16 presentation-imgui; do
    t="pre-wsi-sync/$(printf '%s' "$b" | tr / -)"
    git tag "$t" "$b" || echo "FAIL: tag $t"
    test "$(git rev-parse "$t^{commit}")" = "$(git rev-parse "refs/heads/$b")" || echo "FAIL: $t differs from $b"
done
git tag -l 'pre-wsi-sync/*' | wc -l
```

Before: `0`. After: `pin ok: pins/integration-<sha>`, no `FAIL:` line, and `13`.

- [ ] **Step 4: Fast-forward `petafab`**

```bash
git branch -f petafab upstream/petafab
git rev-parse petafab upstream/petafab
git rev-parse --abbrev-ref petafab@{upstream}
```

Before: `git rev-parse --short petafab` prints `0e1ef38`. After: two equal shas, and `origin/petafab`. The branch tracks the fork remote, and `branch -f` keeps that setting (measured 2026-12-13). `petafab` is checked out in no worktree, so `branch -f` is the fast-forward. Step 2 proved that it is one.

- [ ] **Step 5: Check that `petafab` holds both fixes of `upstream-test-fixes`**

```bash
git show petafab:tests/startup_failures_test.cpp | grep -c 'values\[index\] = {.specVersion = 1};'
git show petafab:tests/shader_install_test.py | grep -c 'CMAKE_LINK_DEPENDS_USE_LINKER'
git show 8807a01 --format= | grep -c '^+.*specVersion = 1'
git show cf3b931 --format= | grep -c '^+.*CMAKE_LINK_DEPENDS_USE_LINKER'
```

Expected: `1`, `1`, `1`, `1`. The first two lines read the new base, and the last two prove that the topic commits add the same lines. On the old base, `git show 0e1ef38:tests/startup_failures_test.cpp | grep -c 'specVersion = 1'` prints `0`.

- [ ] **Step 6: Run the two tests on the bare new `petafab`**

```bash
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX)
git worktree add -q --detach "$B/src" petafab
cmake -S "$B/src" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" > "$B/dbg.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(startup_failures|shader_install)$' --no-tests=error --timeout 300 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `cfg=ok`, `build=0`, two `Passed` lines, and `100% tests passed, 0 tests failed out of 2`. On the old base the same `test_startup_failures` run failed 2 checks (bead nga-col.45). A failure here means that A2 does not hold: stop and report, and keep `upstream-test-fixes` in the queue.

- [ ] **Step 7: Clean up and record**

```bash
git worktree remove --force "$B/src"
tmp-rm "$B"
git for-each-ref --format='%(refname:short) %(objectname:short)' refs/tags/pre-wsi-sync
```

Append to the bd task notes: the sha of `petafab`, the `pins/integration-*` tag, the tag list above, the outputs of steps 5 and 6, and these two drop reasons:
- `8807a01` (nga-col.45): `petafab` `ee7545d` sets `specVersion = 1` on the stub extensions itself.
- `cf3b931` (nga-col.46): `petafab` `ee7545d` sets `CMAKE_LINK_DEPENDS_USE_LINKER FALSE` in the install fixture itself.

`upstream-test-fixes` leaves the queue. Its branch and worktree stay until the section "Finish" removes them. No commit: this task creates refs only.

---

### Task 2: New topic `validation-forwarding`

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** A branch `validation-forwarding` on `petafab` in the worktree `.worktrees/validation-forwarding`, with `DeviceDesc::validation`, the forwarding of validation messages to the error callback, two tests, and one line of docs.

**Acceptance criteria:**
- `DeviceDesc` has `bool validation = true;` with the comment `// Enables the validation layer when installed. Builds with NDEBUG have no validation.`
- In a Debug build, `create_device({.validation = false})` creates a device with 0 enabled instance layers and a null `debug_messenger`.
- In a Debug build, a warning that reaches `debug_callback` calls the error callback once, with `fatal = false` and the text `NoGraphicsAPI validation: <message>`. A message below warning severity does not call it. The stderr print of upstream stays.
- `test_startup_failures` and `test_startup_failures_validation_forwarding` pass in a Debug build. The second exits 77 in a Release build.
- `docs/vulkan-support.md` names `DeviceDesc::validation` and the forwarding in the paragraph that says "Debug builds enable `VK_EXT_debug_utils`".
- `git rev-list --count petafab..validation-forwarding` prints 2.

**Files:**
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (`struct DeviceDesc`)
- Modify: `src/NoGraphicsAPI.cpp` (`debug_callback`, the `debug_utils_available` and `validation_available` lines of `create_device`)
- Modify: `docs/vulkan-support.md`
- Test: `tests/startup_failures_test.cpp`
- Test: `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `gpu::set_error_callback(ErrorCallback)` and `ErrorCallback = void (*)(const char* message, bool fatal) noexcept` (source: existing). `gpu::Device::debug_messenger` and `gpu::load_instance_proc<T>(VkInstance, const char*)` of `src/NoGraphicsAPI.cpp`, reached because the test includes that file (source: existing). Branch `petafab` (source: Task 1 Produces).
- Produces: branch `validation-forwarding` on `petafab`. `bool DeviceDesc::validation = true`. Validation messages of warning or error severity reach the error callback as `"NoGraphicsAPI validation: <message>"` with `fatal = false`. The CTest test `test_startup_failures_validation_forwarding`, which runs `test_startup_failures --validation-forwarding`.

**Assumptions:**
- A1: on `petafab`, `debug_callback` prints to stderr only, and `create_device` reads `const bool debug_utils_available = has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);` and `const bool validation_available = has_name({layers, layer_count}, "VK_LAYER_KHRONOS_validation");` inside `#if !defined(NDEBUG)` (source: `git show upstream/petafab:src/NoGraphicsAPI.cpp`, 2026-12-13).
- A2: `tests/startup_failures_test.cpp` of `petafab` declares `vkCreateInstance` with `TEST_CREATE(vkCreateInstance, ...)`, has `char diagnostic[2048]{};`, and has `int main()` with no arguments (source: same, 2026-12-13).
- A3: the content of old `linux-wsi` commits `1fb885a` and `bbe7ed7` is the behavior to port (source: spec, section "New topic `validation-forwarding`").
- A4: the Khronos validation layer is installed on this host (`/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json`, 2026-12-13).

- [ ] **Step 1: Create the topic worktree**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git rev-parse --verify -q refs/heads/validation-forwarding; echo "exists=$?"
git worktree add -q -b validation-forwarding .worktrees/validation-forwarding petafab
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/validation-forwarding
git -C "$W" rev-parse HEAD petafab
```

Expected: `exists=1` before, then two equal shas. Give the worktree its compile database as `CLAUDE.md` section "clangd" says.

- [ ] **Step 2: Record the instance layers in the test hook**

In `$W/tests/startup_failures_test.cpp`, replace these two lines:

```cpp
TEST_CREATE(vkCreateInstance, (const VkInstanceCreateInfo* info, const VkAllocationCallbacks* allocator, VkInstance* instance),
    (info, allocator, instance), instances)
```

with:

```cpp
VkResult VKAPI_CALL test_vkCreateInstance(const VkInstanceCreateInfo* info, const VkAllocationCallbacks* allocator, VkInstance* instance)
{
    instance_layers = info->enabledLayerCount;
    if (inject("vkCreateInstance")) return failure_result;
    const VkResult result = vkCreateInstance(info, allocator, instance);
    if (result == VK_SUCCESS) ++live.instances;
    return result;
}
```

In the same file, replace `char diagnostic[2048]{};` with:

```cpp
char diagnostic[2048]{};
uint32 instance_layers = 0;
```

- [ ] **Step 3: Write the two test cases**

In `$W/tests/startup_failures_test.cpp`, insert this block directly above the line `#if defined(_WIN32)` that opens `DWORD WINAPI callback_thread(void*) noexcept`:

```cpp
void validation_disabled() noexcept
{
    const NativeResources before = live;
    arm(nullptr);
    const gpu::DeviceInit init = gpu::create_device({.validation = false});
    check(init.device != nullptr, "device creation without validation succeeds");
    if (!init.device) return;
    check(!instance_layers && !init.device->debug_messenger, "validation = false enables no layer and no messenger");
    gpu::destroy_device(init.device);
    unchanged(before);
}

int validation_forwarding_case() noexcept
{
#if defined(NDEBUG)
    printf("SKIP: builds with NDEBUG have no validation.\n");
    return 77;
#else
    gpu::set_error_callback(receive_error);
    const gpu::DeviceInit init = gpu::create_device();
    if (init.error == gpu::Error::unsupported)
    {
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    if (!init.device) return 1;
    gpu::Device* device = init.device;
    if (!device->debug_messenger)
    {
        printf("SKIP: VK_EXT_debug_utils is unavailable.\n");
        gpu::destroy_device(device);
        return 77;
    }
    const PFN_vkSubmitDebugUtilsMessageEXT submit_message =
        gpu::load_instance_proc<PFN_vkSubmitDebugUtilsMessageEXT>(device->instance, "vkSubmitDebugUtilsMessageEXT");
    check(submit_message != nullptr, "vkSubmitDebugUtilsMessageEXT is available with VK_EXT_debug_utils");
    if (submit_message)
    {
        const VkDebugUtilsMessengerCallbackDataEXT info{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "info probe"};
        const VkDebugUtilsMessengerCallbackDataEXT warning{.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT, .pMessage = "warning probe"};
        arm(nullptr);
        submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &info);
        check(reports == 0, "messages below warning severity are not forwarded");
        submit_message(device->instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, &warning);
        check(reports == 1 && !reported_fatal && !strcmp(diagnostic, "NoGraphicsAPI validation: warning probe"),
            "a validation warning reaches the error callback as nonfatal");
    }
    gpu::destroy_device(device);
    gpu::set_error_callback(nullptr);
    printf("Validation forwarding: %u failures\n", failures);
    return failures ? 1 : 0;
#endif
}

```

Then replace the opening of `main`:

```cpp
int main()
{
    gpu::set_error_callback(receive_error);
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::out_of_memory, "instance allocation failure returns an error instead of terminating");
    reported("vkCreateInstance", {});
```

with:

```cpp
int main(int argc, char** argv)
{
    if (argc == 2 && !strcmp(argv[1], "--validation-forwarding")) return validation_forwarding_case();
    gpu::set_error_callback(receive_error);
    arm("vkCreateInstance", VK_ERROR_OUT_OF_HOST_MEMORY);
    gpu::DeviceInit init = gpu::create_device();
    check(!init.device && init.error == gpu::Error::out_of_memory, "instance allocation failure returns an error instead of terminating");
    reported("vkCreateInstance", {});
    validation_disabled();
```

- [ ] **Step 4: Register the forwarding test**

In `$W/tests/CMakeLists.txt`, replace:

```cmake
    add_test(NAME test_startup_failures COMMAND test_startup_failures)
    set_tests_properties(test_startup_failures PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
```

with:

```cmake
    add_test(NAME test_startup_failures COMMAND test_startup_failures)
    set_tests_properties(test_startup_failures PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    # The forwarded probe message prints the "NoGraphicsAPI validation:" prefix on purpose.
    add_test(NAME test_startup_failures_validation_forwarding COMMAND test_startup_failures --validation-forwarding)
    set_tests_properties(test_startup_failures_validation_forwarding PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error")
```

- [ ] **Step 5: Run the build to see it fail**

```bash
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_startup_failures > "$B/red.build" 2>&1; echo build=$?
grep -cE "designator 'validation' does not refer|no member named 'validation'" "$B/red.build"
```

Expected: `cfg=ok`, `build=1`, and a count of 1 or more. After step 6 the same grep over a new build log prints `0`. Keep `B` for the next steps.

- [ ] **Step 6: Add the field**

In `$W/include/NoGraphicsAPI/NoGraphicsAPI.hpp`, inside `struct DeviceDesc`, replace:

```cpp
    uint32 timestamp_query_count = 256; // Per command buffer; zero disables timestamps.
};
```

with:

```cpp
    uint32 timestamp_query_count = 256; // Per command buffer; zero disables timestamps.
    bool validation = true; // Enables the validation layer when installed. Builds with NDEBUG have no validation.
};
```

If that line is not the last member of `DeviceDesc` on `petafab`, put the new line after the last member instead, and say so in the commit message.

- [ ] **Step 7: Read the field and forward the messages**

In `$W/src/NoGraphicsAPI.cpp`, inside `debug_callback`, replace:

```cpp
        fputs("NoGraphicsAPI validation: ", stderr);
        fputs(callback_data->pMessage, stderr);
        fputc('\n', stderr);
    }
```

with:

```cpp
        fputs("NoGraphicsAPI validation: ", stderr);
        fputs(callback_data->pMessage, stderr);
        fputc('\n', stderr);
        if (error_callback)
        {
            char message[2048];
            snprintf(message, sizeof(message), "NoGraphicsAPI validation: %s", callback_data->pMessage);
            error_callback(message, false);
        }
    }
```

In `create_device`, replace:

```cpp
    const bool debug_utils_available = has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    const bool validation_available = has_name({layers, layer_count}, "VK_LAYER_KHRONOS_validation");
```

with:

```cpp
    const bool debug_utils_available = desc.validation && has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    const bool validation_available = desc.validation && has_name({layers, layer_count}, "VK_LAYER_KHRONOS_validation");
```

`error_callback` is the thread-local callback that `set_error_callback` sets. Check its name with `grep -n 'error_callback' "$W/src/NoGraphicsAPI.cpp" | head -3` before the edit. If it has another name on `petafab`, use that name.

- [ ] **Step 8: Run the tests to see them pass**

```bash
cmake --build "$B/dbg" --target test_startup_failures > "$B/green.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_startup_failures' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `build=0`, `test_startup_failures` and `test_startup_failures_validation_forwarding` both `Passed`, and `100% tests passed, 0 tests failed out of 2`. A `Not Run` or a skip of the forwarding test fails this step, because A4 says that the layer is installed.

- [ ] **Step 9: Prove that each new assertion can fail**

Run each call from `$W`, with a 600000 ms Bash timeout:

```bash
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures >/dev/null && $B/dbg/tests/test_startup_failures --validation-forwarding" \
    --expect '^FAIL: a validation warning reaches the error callback as nonfatal' \
    --edit src/NoGraphicsAPI.cpp $'char message[2048];\n            snprintf(message, sizeof(message), "NoGraphicsAPI validation: %s", callback_data->pMessage);\n            error_callback(message, false);' \
           $'char message[2048];\n            snprintf(message, sizeof(message), "NoGraphicsAPI validation: %s", callback_data->pMessage);'
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures >/dev/null && $B/dbg/tests/test_startup_failures" \
    --expect '^FAIL: validation = false enables no layer and no messenger' \
    --edit src/NoGraphicsAPI.cpp 'desc.validation && has_name({layers, layer_count}' 'has_name({layers, layer_count}'
```

Expected: the first line of each call is `KILLED`. The first mutant spans three lines, because `error_callback(message, false);` alone also occurs elsewhere in `src/NoGraphicsAPI.cpp`, and `mutate.sh` needs an old text that occurs exactly once. `char message[2048];` occurs only in `debug_callback`. If the test binary is not at `$B/dbg/tests/test_startup_failures`, find it with `find "$B/dbg" -name test_startup_failures -type f` and use that path in both calls.

- [ ] **Step 10: Check the Release skip**

```bash
cmake -S "$W" -B "$B/rel" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_startup_failures > "$B/rel.build" 2>&1; echo build=$?
ctest --test-dir "$B/rel" -R '^test_startup_failures' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `cfg=ok`, `build=0`, `test_startup_failures` `Passed`, and `test_startup_failures_validation_forwarding` `Not Run` with the skip code 77, which CTest prints as `***Skipped`.

- [ ] **Step 11: Commit the code and the tests**

```bash
cd "$W"
git add include/NoGraphicsAPI/NoGraphicsAPI.hpp src/NoGraphicsAPI.cpp tests/startup_failures_test.cpp tests/CMakeLists.txt
git commit -m "feat(validation): forward validation messages to the error callback (<task bead>)" -m "DeviceDesc::validation = false enables neither the validation layer nor its messenger. A warning or an error of the
validation layer also reaches the error callback as a nonfatal report, so an application sees it without reading
stderr. Ported from linux-wsi 1fb885a and bbe7ed7, which leave the queue with the WSI callbacks."
```

- [ ] **Step 12: Document the flag**

In `$W/docs/vulkan-support.md`, replace:

```markdown
Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available.
```

with:

```markdown
Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available.
`DeviceDesc::validation = false` enables neither the layer nor its messenger. Each validation warning or error
also reaches the error callback as a nonfatal report.
```

```bash
git add docs/vulkan-support.md
git commit -m "docs(validation): name DeviceDesc::validation and the forwarding (<task bead>)"
git rev-list --count petafab..validation-forwarding
```

Expected: `2`.

- [ ] **Step 13: Clean up and record**

```bash
tmp-rm "$B"
```

Append to the bd task notes: the outputs of steps 5, 8, 9 and 10, and the tip `git rev-parse validation-forwarding`.

---

### Task 3: Fresh topic `linux-wsi`

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branch `linux-wsi` starts again from `petafab` and holds 2 commits: the nga-col.50 fix in `swapchain_surface_configuration_changed`, and a window test of a zero drawable extent on Wayland.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab linux-wsi` exits 0, `git rev-list --count petafab..linux-wsi` prints 2, and the tag `pre-wsi-sync/linux-wsi` still holds `bfdbad3`.
- `git diff petafab linux-wsi -- include/` is empty. No callback name of the spec appears in the diff.
- In `swapchain_surface_configuration_changed`, the `UINT_MAX` test reads `capabilities.currentExtent`, and the size comparisons keep `drawable_extent()`. The commit message of the fix states the remaining symptom from the spec, and that no automated test covers it.
- A new window test executable links `NoGraphicsAPI_linux_window`, is registered inside `if(TARGET NoGraphicsAPI_linux_window)` with `SKIP_RETURN_CODE 77`, and checks: with `extent = {0, 0}`, `acquire` returns an empty `SwapchainFrame`; after a nonzero `extent`, the next `acquire` returns a frame of that size. It exits 77 on X11 and when no window opens.
- The window test passes on this machine under Wayland in a Debug and a Release build.
- The test does not repeat a check that upstream's `test_presentation` makes.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (`swapchain_surface_configuration_changed`)
- Create: `tests/zero_extent_linux_test.cpp`
- Modify: `tests/CMakeLists.txt` (the `if(TARGET NoGraphicsAPI_linux_window)` block)

**Interfaces:**
- Consumes: `LinuxWindow { void* display; void* wayland_surface; unsigned long x11_window; uint32x2 extent; }` and `DeviceDesc::window` (source: existing on `petafab`). `void* open_example_window(const char* title, uint32 width, uint32 height)` of `examples/common/example_window_linux.cpp`, built as the CMake target `NoGraphicsAPI_linux_window` (source: existing on `petafab`). `gpu::acquire(CommandBuffer*) -> SwapchainFrame` (source: existing). Branch `petafab` and tag `pre-wsi-sync/linux-wsi` (source: Task 1 Produces).
- Produces: branch `linux-wsi` on `petafab` with 2 commits. The CTest test of the zero extent, named by the specifier (the spec leaves the name to the builder). Task 10 names that test in the gate.

**Assumptions:**
- A1: on `petafab`, `swapchain_surface_configuration_changed` computes `const VkExtent2D extent = drawable_extent(*swapchain.state, capabilities);` and compares `extent.width == variable_extent`, so the `UINT_MAX` test never fires on Linux (source: `git show upstream/petafab:src/NoGraphicsAPI.cpp`, 2026-12-13, bead nga-col.50).
- A2: `drawable_extent()` returns `{}` for a zero `window->extent` when `currentExtent` is `UINT_MAX`, and `acquire` returns `{}` when the recreated swapchain has a zero size (source: same file, `drawable_extent` and `acquire`, 2026-12-13).
- A3: `open_example_window(nullptr, ...)` returns a `LinuxWindow*` with an unmapped surface, or null when neither Wayland nor X11 is reachable (source: `examples/common/example_window_linux.cpp` of `petafab`, 2026-12-13).
- A4: upstream's `tests/presentation_linux_test.cpp` has no zero-extent case (source: spec review of 2026-12-13).
- A5: the old `linux-wsi` worktree is clean, and the branch can move with `git switch -C linux-wsi petafab` after Task 1 tagged its tip.

The CTest test of this task is `test_zero_extent`, built from `tests/zero_extent_linux_test.cpp`. The name shares no prefix with `test_presentation`, so a gate regex `^test_(presentation|zero_extent)$` selects each one by name. Task 10 names it in the gate.

The zero-extent test is a characterization test: upstream's `acquire` already returns an empty frame at a zero extent, so no code change turns it green. Its RED value is the missing test (step 3), and the mutants of step 12 prove that each assertion can fail. The nga-col.50 fix has no automated test (spec, "New topic `linux-wsi`"): no driver gives `VK_SUBOPTIMAL_KHR` on demand, and the anti-goals forbid a test hook. Its check is the diff of step 5, and its commit message records the gap.

- [ ] **Step 1: Move the branch to `petafab`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/linux-wsi
git -C "$W" status --porcelain
git rev-parse 'pre-wsi-sync/linux-wsi^{commit}' linux-wsi
git rev-list --count petafab..linux-wsi
git -C "$W" switch -C linux-wsi petafab
git -C "$W" rev-parse HEAD petafab
git rev-list --count petafab..linux-wsi
git rev-parse --short 'pre-wsi-sync/linux-wsi^{commit}'
```

Expected: no status lines. Then two equal shas `bfdbad3d86f4e933e35f69b678be61caebb11c5b`, and the count `12` (before). Then `Reset branch 'linux-wsi'`, two equal shas `ee7545df613e9337c67088e2d2c7f3dd6c4f198e`, the count `0` (after), and `bfdbad3`: the tag still holds the old tip. When a status line prints, or the first two shas differ, stop and report: the old branch holds work that Task 1 did not tag.

- [ ] **Step 2: Give the worktree a fresh compile database**

The ignored `build-clangd/` of the old branch names files of the old tree. Configure it again, as `CLAUDE.md` section "clangd" says:

```bash
cd "$W"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > /tmp/nga-clangd.cfg 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
git -C "$W" status --porcelain
```

Expected: `clangd=0` and no status line. Step 9 adds a source file, so run the same two commands again after step 9.

- [ ] **Step 3: Build the base and prove that the zero-extent test is missing**

```bash
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
test -n "$DISPLAY" && echo "x11=$DISPLAY"
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_presentation > "$B/base.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_presentation$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
ctest --test-dir "$B/dbg" -R '^test_zero_extent$' --no-tests=error --timeout 120 > "$B/red.ctest" 2>&1; echo "red=$?"
grep -c 'No tests were found' "$B/red.ctest"
```

Expected: `wayland=<name>`, `x11=<display>`, `B=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, one `Passed` line of `test_presentation` and `100% tests passed, 0 tests failed out of 1`. Then `red=` with a nonzero value and the count `1`: this is the RED value of step 10. Without `wayland=`, stop: the Global Constraints require a session with `WAYLAND_DISPLAY`. Without `x11=`, steps 11 and 12 cannot reach X11: stop and report. A `test_presentation` that exits 77 here is a failure of the task (Global Constraints). When `build` is not 0 because the target `test_presentation` is unknown, the configure found neither Xlib nor Wayland: read `$B/dbg.cfg` and report. Keep `B` and `W` for the next steps.

- [ ] **Step 4: Fix nga-col.50**

In `$W/src/NoGraphicsAPI.cpp`, inside `swapchain_surface_configuration_changed`, replace:

```cpp
    return extent.width == variable_extent ||
           extent.height == variable_extent ||
```

with:

```cpp
    return capabilities.currentExtent.width == variable_extent ||
           capabilities.currentExtent.height == variable_extent ||
```

Keep every other line of the function. `const VkExtent2D extent = drawable_extent(*swapchain.state, capabilities);` stays, and the four size and mode comparisons below the edit keep reading `extent`. Both callers of the function (`acquire` and `submit_and_present`) call it only after `VK_SUBOPTIMAL_KHR`, so a surface without a fixed extent recreates its swapchain on a suboptimal result and on no other.

- [ ] **Step 5: Check the edit**

```bash
cd "$W"
grep -c 'return capabilities.currentExtent.width == variable_extent ||' src/NoGraphicsAPI.cpp
grep -c '^           capabilities.currentExtent.height == variable_extent ||' src/NoGraphicsAPI.cpp
grep -c 'return extent.width == variable_extent ||' src/NoGraphicsAPI.cpp
git diff --numstat
```

Before: `0`, `0`, `1`, and no numstat line. After: `1`, `1`, `0`, and the one line `2	2	src/NoGraphicsAPI.cpp`. The numstat proves that only the two `UINT_MAX` lines changed, so the size comparisons still read `drawable_extent()`.

- [ ] **Step 6: Build and run `test_presentation` on the fix**

```bash
cmake --build "$B/dbg" --target test_presentation > "$B/fix.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_presentation$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `build=0`, one `Passed` line of `test_presentation`, and `100% tests passed, 0 tests failed out of 1`. This is a regression check only: it does not reach the fixed condition.

- [ ] **Step 7: Commit the fix**

```bash
cd "$W"
git add src/NoGraphicsAPI.cpp
git commit -m "fix(wsi): recreate a suboptimal swapchain on a surface without a fixed extent (<task bead>)" \
  -m "swapchain_surface_configuration_changed tested the result of drawable_extent() for UINT_MAX. On Linux,
drawable_extent() returns window->extent when currentExtent is UINT_MAX, so its result is never UINT_MAX, and a
VK_SUBOPTIMAL_KHR on a Wayland surface never recreated the swapchain. The UINT_MAX test reads
capabilities.currentExtent again. The size comparisons keep drawable_extent(). Fixes nga-col.50." \
  -m "The symptom that remains without this fix: on Wayland with Mesa WSI, new dmabuf feedback (for example after a
change to fullscreen) makes each acquire and present return VK_SUBOPTIMAL_KHR with no change of size. The extent
compare in acquire does not fire, so the swapchain is never recreated and direct scanout stays lost. This is
reasoned from the code path, not reproduced. The NVIDIA driver of this machine does not show it." \
  -m "No automated test covers this fix. No driver gives VK_SUBOPTIMAL_KHR on demand, and the fork adds no test
hook to the surface code of upstream. The detector is review."
git rev-list --count petafab..linux-wsi
```

Add the attribution lines that your session carries as the last `-m` paragraph (Global Constraints). Expected: `1`. Before: `0`.

- [ ] **Step 8: Write the zero-extent test**

Create `$W/tests/zero_extent_linux_test.cpp` with this content:

```cpp
#include "example_support.hpp"
#include <stdio.h>

namespace
{
uint32 failures = 0;

void check(bool condition, const char* message) noexcept
{
    if (condition) return;
    fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
}
}

int main()
{
    void* window = open_example_window(nullptr, 256, 192);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    if (!native.wayland_surface)
    {
        printf("SKIP: an X11 window has a fixed extent, so the zero extent runs on Wayland only.\n");
        close_example_window(window);
        return 77;
    }
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    // Restore the first size after the zero extent, so that only the zero extent can make acquire rebuild the swapchain.
    const gpu::uint32x2 extents[]{{.x = 256, .y = 192}, {}, {}, {.x = 256, .y = 192}};
    for (uint32 i = 0; i < 4; ++i)
    {
        native.extent = extents[i];
        if (i) gpu::wait_timeline(done);
        gpu::reset_command_pool(pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        const gpu::SwapchainFrame frame = gpu::acquire(commands);
        if (!native.extent.x)
            check(!frame.render_view && !frame.extent.x && !frame.extent.y, "acquire returns an empty frame at a zero extent");
        else if (i)
            check(frame.render_view && frame.extent.x == native.extent.x && frame.extent.y == native.extent.y,
                "acquire after a zero extent returns a frame of the restored extent");
        gpu::end_commands(commands);
        ++done.value;
        if (frame.render_view)
            gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
        else
            gpu::submit(init.device, {.commands = {commands}, .completion = done});
    }
    gpu::wait_idle(init.device);
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(done.semaphore);
    gpu::destroy_device(init.device);
    close_example_window(window);
    printf("Zero extent on Wayland: %u failures\n", failures);
    return failures ? 1 : 0;
}
```

The first frame has no check: upstream's `test_presentation` already checks that an acquire returns a frame of the window extent. The FAIL lines go to stderr, which is unbuffered, so a crash after a failed check still shows the line.

- [ ] **Step 9: Register the test**

In `$W/tests/CMakeLists.txt`, replace:

```cmake
    add_test(NAME test_presentation COMMAND test_presentation)
    set_tests_properties(test_presentation PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
endif()
```

with:

```cmake
    add_test(NAME test_presentation COMMAND test_presentation)
    set_tests_properties(test_presentation PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    add_executable(test_zero_extent zero_extent_linux_test.cpp)
    NoGraphicsAPI_disable_exceptions(test_zero_extent)
    target_link_libraries(test_zero_extent PRIVATE NoGraphicsAPI_linux_window)
    add_test(NAME test_zero_extent COMMAND test_zero_extent)
    set_tests_properties(test_zero_extent PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
endif()
```

Then run the two commands of step 2 again, from `$W`. Expected: `clangd=0`.

- [ ] **Step 10: Run the test to see it pass**

```bash
cmake --build "$B/dbg" --target test_zero_extent test_presentation > "$B/green.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(presentation|zero_extent)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
test -x "$B/dbg/tests/test_zero_extent" && echo bin=ok
"$B/dbg/tests/test_zero_extent"; echo "rc=$?"
```

Before (step 3): `No tests were found` for `^test_zero_extent$`. After: `build=0`, `Passed` lines of `test_presentation` and `test_zero_extent`, `100% tests passed, 0 tests failed out of 2`, `bin=ok`, then `Zero extent on Wayland: 0 failures` and `rc=0`. A `Not Run` or a skip of `test_zero_extent` fails this step (Global Constraints). If `bin=ok` is missing, find the binary with `find "$B/dbg" -name test_zero_extent -type f`, and use that path here and in steps 11 and 12.

- [ ] **Step 11: Check the two skips**

```bash
env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET "$B/dbg/tests/test_zero_extent"; echo "x11=$?"
env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET -u DISPLAY "$B/dbg/tests/test_zero_extent"; echo "none=$?"
```

Expected: `SKIP: an X11 window has a fixed extent, so the zero extent runs on Wayland only.` and `x11=77`. Then `Cannot connect to a Wayland or X11 display.` and `none=77`. When the first call prints `Cannot connect` instead of the `SKIP:` line, X11 is not reachable from this session: stop and report, because the third mutant of step 12 needs it.

- [ ] **Step 12: Prove that each assertion can fail**

Run each call from `$W`, each in its own Bash call with a 600000 ms timeout:

```bash
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_zero_extent >/dev/null && $B/dbg/tests/test_zero_extent" \
    --expect '^FAIL: acquire returns an empty frame at a zero extent' \
    --edit src/NoGraphicsAPI.cpp 'swapchain->handle && swapchain->width != 0 && swapchain->height != 0' 'swapchain->handle != VK_NULL_HANDLE'
```

```bash
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_zero_extent >/dev/null && $B/dbg/tests/test_zero_extent" \
    --expect '^FAIL: acquire after a zero extent returns a frame of the restored extent' \
    --edit src/NoGraphicsAPI.cpp $'swapchain.height = 0;\n        swapchain.recreate_required = true;' \
           $'swapchain.height = 0;\n        swapchain.recreate_required = false;'
```

```bash
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_zero_extent >/dev/null || exit 1; env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET $B/dbg/tests/test_zero_extent; test \$? -eq 77" \
    --expect '^FAIL: acquire returns an empty frame at a zero extent' \
    --edit tests/zero_extent_linux_test.cpp 'if (!native.wayland_surface)' 'if (false)'
```

Expected: the first line of each call is `KILLED`.
- The first mutant lets `acquire` go on with the old swapchain at a zero extent, so the frame has a render view.
- The second mutant leaves `recreate_required` false after the zero extent. The restored extent equals the extent of the last swapchain, so `acquire` sees no change and returns the old swapchain with its zero width. The two-line old text is unique: `swapchain.recreate_required = true;` alone also occurs in `get_drawable_extent`.
- The third mutant removes the X11 skip. The X11 surface has a fixed extent of 256x192, so the zero extent gives a full frame. Its control run passes because the test exits 77 on X11.

`SURVIVED` or `WRONG REASON` is a finding: stop and report the output. A `SURVIVED` of the third call means that the X11 surface of this machine has no fixed extent.

- [ ] **Step 13: Run the test in a Release build**

```bash
cmake -S "$W" -B "$B/rel" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_zero_extent > "$B/rel.build" 2>&1; echo build=$?
ctest --test-dir "$B/rel" -R '^test_zero_extent$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `cfg=ok`, `build=0`, one `Passed` line of `test_zero_extent`, and `100% tests passed, 0 tests failed out of 1`.

- [ ] **Step 14: Commit the test**

```bash
cd "$W"
git status --porcelain
git add tests/zero_extent_linux_test.cpp tests/CMakeLists.txt
git commit -m "test(wsi): check acquire at a zero extent of a Wayland LinuxWindow (<task bead>)" \
  -m "test_zero_extent opens upstream's test window, sets LinuxWindow::extent to 0x0 twice and expects an empty
SwapchainFrame each time. It then restores the first extent and expects a frame of that size, so the swapchain must
be rebuilt although its size did not change. An X11 window has a fixed extent, so the test exits 77 on X11 and
when no window opens. Ported from linux-wsi bfdbad3 (nga-col.28), which tested the same case through the WSI callbacks."
git rev-list --count petafab..linux-wsi
```

Add the attribution lines of your session as the last `-m` paragraph. Expected: the status lists `?? tests/zero_extent_linux_test.cpp` and ` M tests/CMakeLists.txt` and nothing else, then the count `2`. Before: `1`.

- [ ] **Step 15: Check the acceptance criteria on the branch**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git merge-base --is-ancestor petafab linux-wsi; echo "anc=$?"
git rev-list --count petafab..linux-wsi
git rev-parse --short 'pre-wsi-sync/linux-wsi^{commit}'
git diff petafab linux-wsi -- include/ | wc -l
git diff -U0 petafab linux-wsi | grep -E '^[-+][^-+]' | grep -cE 'create_surface|drawable_extent|wsi_user|instance_extension'
git diff --stat petafab linux-wsi
git log --format=%s petafab..linux-wsi
```

Before, on the old tip (`pre-wsi-sync/linux-wsi` in place of `linux-wsi`): `anc=1`, `12`, `72` lines of header diff, and `77` callback lines. After: `anc=0`, `2`, `bfdbad3`, `0`, `0`, a stat of the three files of `Files` and nothing else, and the two subjects of steps 14 and 7, newest first.

- [ ] **Step 16: Clean up and record**

```bash
tmp-rm "$B"
git -C "$W" status --porcelain
git rev-parse linux-wsi
```

Expected: no status line and the tip sha. Append to the bd task notes: the outputs of steps 3, 5, 6, 10, 11, 12, 13 and 15, the tip sha, the CTest name `test_zero_extent` for the gate of Task 10, and this line for the close of nga-col.50: "fixed by the first `linux-wsi` commit of this task, no automated test, the detector is review". Record each retired commit of the old topic with the outcome that the table of the spec section "New topic `linux-wsi`" gives, so that Task 10 can copy them into its `CLAUDE.md` commit.

---

### Task 4: Replay `device-lost` and fold `presentation-device-lost` into it

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branch `device-lost` holds its commits on top of `petafab`, plus the present-fence cases of `presentation-device-lost` in a window test executable of the topic.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab device-lost` exits 0. The `range-diff` against `pre-wsi-sync/device-lost` shows each old commit replayed or dropped with its reason in the bd task notes.
- The cases of `4097c8a`, `ad10ced` and `ce23312` run in a window test executable that links `NoGraphicsAPI_linux_window` and uses upstream's test window. Their checks stay the same. Nothing in them uses `create_surface` or a headless surface.
- The test executable is registered inside `if(TARGET NoGraphicsAPI_linux_window)` with `SKIP_RETURN_CODE 77`.
- Every test that `pre-wsi-sync/device-lost` and `pre-wsi-sync/presentation-device-lost` ran passes on this machine, in a Debug build, with the window tests under Wayland. The window test also passes in a Release build. The cases that `ce23312` skips without swapchain maintenance keep that skip as a per-case skip, so the executable still reports `Passed` on this machine.
- `git diff petafab device-lost -- include/` holds no retired callback name.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (replay of `c8d5568` through the rebase)
- Modify: `tests/startup_failures_test.cpp` (replay of `c8d5568` and `06209e8` through the rebase. No step edits it by hand: the present-fence cases never were on `device-lost`, so nothing leaves this file.)
- Modify: `tests/CMakeLists.txt` (replay of `c8d5568` through the rebase, then the registration of step 7, after the `foreach` of the device-lost cases inside `if(NOT APPLE)`)
- Create: `tests/device_lost_present_linux_test.cpp`

**Interfaces:**
- Consumes: `LinuxWindow`, `open_example_window` and the target `NoGraphicsAPI_linux_window` (source: existing on `petafab`). The commits of `pre-wsi-sync/presentation-device-lost` that are not in `pre-wsi-sync/device-lost` or `pre-wsi-sync/linux-wsi` (source: Task 1 Produces). Branch `petafab` (source: Task 1 Produces).
- Produces: branch `device-lost` on `petafab`, which also holds the present-fence window test. The CTest name of that test, named by the specifier. Task 10 names it in the gate.

**Assumptions:**
- A1: the present-fence cases of `presentation-device-lost` need a presenting surface only, and no callback behavior (source: `git show 4097c8a ad10ced ce23312`, to read at dispatch).
  - absorbed: they need no callback behavior, but they need more than a surface. They replace `vkWaitForFences` and `vkGetFenceStatus` with a failing wrapper, and `ce23312` reads `Device::swapchain_maintenance`. Both need a test that includes `src/NoGraphicsAPI.cpp`, as `test_startup_failures` does. The new executable does that and also links `NoGraphicsAPI_linux_window`: the included source defines every `gpu::` symbol, so the linker takes no member of the static `NoGraphicsAPI` library (prototype build of 2026-12-13, no warning, no duplicate symbol). `ad10ced` ran each case once per surface as its own CTest entry. A lost device ends the process, so the new executable runs each case in a child process (`fork`), and a skip stays per case. The X11 resize of `4097c8a` used xcb; upstream's window is Xlib, so the test resizes as upstream's `test_presentation` does.
- A2: the worktree `.worktrees/device-lost` is clean and on `device-lost` (source: `git worktree list`, 2026-12-13).
- A3: the old joint resolution of `linux-wsi` × `device-lost` in `rr-cache` concerns the callbacks and does not apply (source: spec, "The other topics").

**What the trial showed** (detached scratch worktree, rerere off, 2026-12-13, against `petafab` `ee7545d`):
- `git rebase petafab` of `pre-wsi-sync/device-lost` replays both commits with no conflict, and the range-diff shows `=` for each. rerere has nothing to apply, so A3 holds.
- On the old tag `pre-wsi-sync/presentation-device-lost`, a Debug build ran the present-fence entries as follows on this machine: `..._vkWaitForFences_Wayland`, `..._vkWaitForFences_X11`, `..._vkGetFenceStatus_Wayland` and `..._vkGetFenceStatus_X11` passed. Both `..._headless` entries skipped: no GPU of this machine presents to a headless surface. `test_startup_failures` failed there (nga-col.45, fixed by `petafab`).
- The window test of step 6 passed 7 of 7 Debug runs with 4 cases passed, passed in a Release build, and passed with 2 per-case skips in a build with `NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION`. Each mutant of step 11 was `KILLED`. The full Debug suite passed, 64 of 64.
- `git merge-tree` of the trial result: against `linux-wsi` clean. Against `validation-forwarding` it conflicts in `tests/CMakeLists.txt` and `tests/startup_failures_test.cpp`, the same two files as without the fold: both topics add lines after `set_tests_properties(test_startup_failures ...)` and in `tests/startup_failures_test.cpp`. The registration of step 7 sits after the device-lost `foreach` and not at the end of the top `if(TARGET NoGraphicsAPI_linux_window)` block, so it adds no conflict with the window tests of `linux-wsi` and `pr/16-fixes`.

The CTest test of this task is `test_device_lost_present`, built from `tests/device_lost_present_linux_test.cpp`. It shares no prefix with `test_presentation` or `test_zero_extent`, and the old entries were named `test_startup_failures_device_lost_*`, so a gate regex `^test_(presentation|zero_extent|device_lost_present)$` selects it by name. Task 10 names it in the gate.

The replay is a rebase with no new code. The new test is a characterization test: `c8d5568` already reports a lost device at both fence calls, so no code change turns it green. Its RED value is the missing test (step 5), and the mutants of step 11 prove that each check can fail.

Each step sets its own variables, because the shell of one Bash call does not reach the next one. Step 5 writes the path of the scratch build directory to a file in the git dir of the worktree, and later steps read it back.

- [ ] **Step 1: Check the worktree and record the old state**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$M/.worktrees/device-lost
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$M" rev-parse 'pre-wsi-sync/device-lost^{commit}' device-lost 'pre-wsi-sync/presentation-device-lost^{commit}'
git -C "$M" merge-base --is-ancestor petafab device-lost; echo "anc=$?"
git -C "$M" rev-list --count petafab..device-lost
git -C "$M" rev-parse --short petafab
git -C "$M" diff petafab device-lost -- include/ | wc -l
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
test -n "$DISPLAY" && echo "x11=$DISPLAY"
```

Expected: no status line, then `device-lost`. Then three shas: `06209e89ae207f1573bcd6af04b3e4134661b877` twice, then `ce233128315770b5ab5e2a8518507d14904e9216`. Then `anc=1`, `2`, `ee7545d`, `39` (the header diff of the old base against `petafab`), `wayland=<name>` and `x11=<display>`. When a status line prints, the first two shas differ, or `petafab` is not `ee7545d`, stop and report: the trial of this task ran against that state. Without `wayland=`, stop: the Global Constraints require a session with `WAYLAND_DISPLAY`. Without `x11=`, the X11 cases of step 8 skip: stop and report.

- [ ] **Step 2: Rebase `device-lost`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
git rebase petafab 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"
git rerere status
git status --porcelain
```

Expected: one line that ends with `Successfully rebased and updated refs/heads/device-lost.` (the progress lines `Rebasing (1/2)` and `Rebasing (2/2)` come before it on the same line, joined by carriage returns), `rebase=0`, and no line from `git rerere status` or `git status --porcelain`. When the rebase stops on a conflict, stop and report the commit (`git rev-parse --short REBASE_HEAD`) and the file (`git diff --name-only --diff-filter=U`). The trial replayed both commits with no conflict, so a stop means the tree changed since then.

- [ ] **Step 3: Check the replay**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab device-lost; echo "anc=$?"
git -C "$M" rev-list --count petafab..device-lost
git -C "$M" range-diff --no-color petafab pre-wsi-sync/device-lost device-lost | grep -E '^[0-9]+: '
git -C "$M" range-diff --no-color petafab pre-wsi-sync/device-lost device-lost | grep -cE '^    [-+][-+]'
git -C "$M" diff --stat petafab device-lost
git -C "$M" diff petafab device-lost -- include/ | wc -l
git -C "$M" rev-parse 'pre-wsi-sync/device-lost^{commit}'
```

Expected: `anc=0` (step 1 printed `1`). `2`. The two range-diff lines, with the new shas in place of `<new>`:

```
1:  c8d5568 = 1:  <new> fix(vulkan): report a lost device from submit and the waits
2:  06209e8 = 2:  <new> test(vulkan): skip the timestamp device-lost case without timestamps
```

Then `0`: no added or removed line of either patch changed. Then the stat `src/NoGraphicsAPI.cpp | 20 ++++-----`, `tests/CMakeLists.txt | 5 +++++`, `tests/startup_failures_test.cpp | 91 ++++...` and `3 files changed, 104 insertions(+), 12 deletions(-)`. Then `0` (step 1 printed `39`): the topic changes no public header. Last, `06209e89ae207f1573bcd6af04b3e4134661b877`: the tag still holds the old tip. Both commits replayed with no conflict and keep their original messages (Global Constraints). Record in the bd task notes: no commit of `device-lost` is dropped.

- [ ] **Step 4: Give the worktree a fresh compile database**

`petafab` adds source files, so the ignored `build-clangd/` of the worktree names an old file list. Configure it again, as `CLAUDE.md` section "clangd" says:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > /tmp/nga-clangd.cfg 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
git status --porcelain
```

Expected: `clangd=0` and no status line. Step 7 adds a source file, so run the same block again after step 7.

- [ ] **Step 5: Build the replay, run its tests, and prove that the window test is missing**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
echo "$B" > "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/dbg" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_startup_failures test_presentation > "$B/base.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(presentation|startup_failures.*)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
ctest --test-dir "$B/dbg" -R '^test_device_lost_present$' --no-tests=error --timeout 120 > "$B/red.ctest" 2>&1; echo "red=$?"
grep -c 'No tests were found' "$B/red.ctest"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, then six `Passed` lines: `test_presentation`, `test_startup_failures`, and `test_startup_failures_device_lost_` with `vkQueueSubmit2`, `vkWaitSemaphores`, `vkGetQueryPoolResults` and `vkDeviceWaitIdle`, then `100% tests passed, 0 tests failed out of 6`. Then `red=` with a nonzero value and the count `1`: this is the RED value of step 8. A `Skipped` or `Failed` line fails the step: on the old tag `test_startup_failures` failed (nga-col.45), and `petafab` fixed that. When `build` is not 0 because the target `test_presentation` is unknown, the configure found neither Xlib nor Wayland: read `$B/dbg.cfg` and report.

- [ ] **Step 6: Write the window test**

Create `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost/tests/device_lost_present_linux_test.cpp` with this content:

```cpp
#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
const char* failure_operation = nullptr;

bool inject(const char* operation) noexcept
{
    if (!failure_operation || strcmp(failure_operation, operation)) return false;
    failure_operation = nullptr;
    return true;
}

VkResult VKAPI_CALL test_vkWaitForFences(VkDevice device, uint32 count, const VkFence* fences, VkBool32 wait_all, uint64 timeout)
{
    return inject("vkWaitForFences") ? VK_ERROR_DEVICE_LOST : vkWaitForFences(device, count, fences, wait_all, timeout);
}

VkResult VKAPI_CALL test_vkGetFenceStatus(VkDevice device, VkFence fence)
{
    return inject("vkGetFenceStatus") ? VK_ERROR_DEVICE_LOST : vkGetFenceStatus(device, fence);
}
}

#define vkWaitForFences test_vkWaitForFences
#define vkGetFenceStatus test_vkGetFenceStatus
#include "../src/NoGraphicsAPI.cpp"

#include "example_support.hpp"
#ifdef NOGRAPHICSAPI_X11
#include <X11/Xlib.h>
#endif

namespace
{
const char* lost_operation = nullptr;

void receive_device_lost(const char* message, bool fatal) noexcept
{
    if (!fatal) return;
    if (strstr(message, lost_operation) && strstr(message, "VK_ERROR_DEVICE_LOST"))
    {
        printf("PASS: %s reports a lost device as fatal\n", lost_operation);
        fflush(stdout);
        _Exit(0);
    }
    fprintf(stderr, "FAIL: unexpected fatal report: %s\n", message);
    _Exit(1);
}

void arm_lost(const char* site) noexcept
{
    if (!strcmp(lost_operation, site)) failure_operation = site;
}

bool lost_without_stop(const char* site) noexcept
{
    if (strcmp(lost_operation, site)) return false;
    if (failure_operation)
        fprintf(stderr, "FAIL: %s was never called\n", site);
    else
        fprintf(stderr, "FAIL: %s returned after a lost device without a fatal report\n", site);
    return true;
}

// get_drawable_extent marks the swapchain for recreation once it sees the new extent.
bool resize(gpu::Device* device, gpu::LinuxWindow& native, gpu::uint32x2 extent) noexcept
{
#ifdef NOGRAPHICSAPI_X11
    if (!native.wayland_surface)
    {
        Display* display = static_cast<Display*>(native.display);
        // Bypass the window manager so XSync covers the resize of this unmapped window.
        XSetWindowAttributes attributes{.override_redirect = True};
        XChangeWindowAttributes(display, native.x11_window, CWOverrideRedirect, &attributes);
        XResizeWindow(display, native.x11_window, extent.x, extent.y);
        XSync(display, False);
        // The driver sees an X11 resize some time after the server applies it.
        for (uint32 attempt = 0; attempt < 10000; ++attempt)
        {
            const gpu::uint32x2 current = gpu::get_drawable_extent(device);
            if (current.x == extent.x && current.y == extent.y) return true;
            usleep(100);
        }
        return false;
    }
#endif
    native.extent = extent;
    const gpu::uint32x2 current = gpu::get_drawable_extent(device);
    return current.x == extent.x && current.y == extent.y;
}

// A present fence stays pending until swapchain recreation polls it or wait_idle waits for it.
int lose_present_fence(const char* surface, gpu::Device* device, gpu::CommandPool* pool, gpu::LinuxWindow& native) noexcept
{
    printf("Losing the device on the %s surface.\n", surface);
    gpu::set_error_callback(receive_device_lost);
    arm_lost("vkGetFenceStatus");
    if (!strcmp(lost_operation, "vkGetFenceStatus"))
    {
        // Without swapchain maintenance, recreation waits for the queue and never polls a present fence.
        if (!device->swapchain_maintenance)
        {
            printf("SKIP: vkGetFenceStatus needs swapchain maintenance on the %s surface.\n", surface);
            return 77;
        }
        if (!resize(device, native, {.x = native.extent.x + 16, .y = native.extent.y + 16}))
        {
            fprintf(stderr, "FAIL: the drawable extent did not follow the window resize\n");
            return 1;
        }
        gpu::reset_command_pool(pool);
        (void)gpu::acquire(gpu::begin_commands(pool));
    }
    if (lost_without_stop("vkGetFenceStatus")) return 1;
    arm_lost("vkWaitForFences");
    gpu::wait_idle(device);
    if (lost_without_stop("vkWaitForFences")) return 1;
    fprintf(stderr, "FAIL: unknown present device-lost operation %s\n", lost_operation);
    return 1;
}

// Presents one frame on upstream's test window, then loses the device at the operation. Returns 77 when the surface does not present.
int present_fence_case(const char* operation, const char* surface) noexcept
{
    lost_operation = operation;
    if (!strcmp(surface, "X11"))
    {
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("WAYLAND_SOCKET");
    }
    void* window = open_example_window(nullptr, 256, 192);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    if (!strcmp(surface, "Wayland") && !native.wayland_surface)
    {
        printf("SKIP: the test window is not a Wayland surface.\n");
        close_example_window(window);
        return 77;
    }
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    const gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device), .value = 1};
    gpu::reset_command_pool(pool);
    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    const gpu::SwapchainFrame frame = gpu::acquire(commands);
    if (!frame.render_view)
    {
        fprintf(stderr, "FAIL: acquire returns no image on the %s surface\n", surface);
        return 1;
    }
    gpu::end_commands(commands);
    gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
    gpu::wait_timeline(done);
    return lose_present_fence(surface, init.device, pool, native);
}
}

// Each case loses the device, so each one runs in a child process. A case that skips does not fail the others.
int main()
{
    const char* const operations[]{"vkWaitForFences", "vkGetFenceStatus"};
    const char* const surfaces[]{"Wayland", "X11"};
    uint32 passed = 0;
    uint32 failed = 0;
    for (const char* operation : operations)
        for (const char* surface : surfaces)
        {
            fflush(stdout);
            const pid_t child = fork();
            if (child == 0)
            {
                const int result = present_fence_case(operation, surface);
                fflush(stdout);
                _Exit(result);
            }
            int status = 0;
            const bool exited = child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status);
            const int result = exited ? WEXITSTATUS(status) : 1;
            printf("%s on %s: %s\n", operation, surface, result == 0 ? "passed" : result == 77 ? "skipped" : "FAILED");
            if (result == 0) ++passed;
            else if (result != 77) ++failed;
        }
    printf("Present fence device-lost cases: %u passed, %u failed\n", passed, failed);
    return failed ? 1 : passed ? 0 : 77;
}
```

How the old cases map to this file:
- `4097c8a`: `lose_present_fence`, `resize`, `receive_device_lost`, `arm_lost` and `lost_without_stop` keep their checks and FAIL texts. The case still presents one frame first, and the old 5-frame loop ended on its first presented frame. The include of `src/NoGraphicsAPI.cpp` with the two `#define` lines replaces the `TEST_RESULT` wrappers of `test_startup_failures`, reduced to the two fence calls.
- `ad10ced`: one run per operation and surface, `Wayland` and `X11`, each in a child process, and the line `Losing the device on the <surface> surface.`. The X11 child unsets `WAYLAND_DISPLAY` and `WAYLAND_SOCKET`, so `open_example_window` opens an X11 window. The `headless` surface is gone (Global Constraints).
- `ce23312`: the skip of `vkGetFenceStatus` without swapchain maintenance. It now skips one case, and the executable exits 77 only when no case ran.

`resize` checks a precondition of the `vkGetFenceStatus` case, not presentation: without a recreation no present fence is polled. It is not the resize check of `test_presentation`, which compares the pumped `LinuxWindow::extent` and the acquired frame.

- [ ] **Step 7: Register the test**

In `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost/tests/CMakeLists.txt`, replace:

```cmake
        set_tests_properties(test_startup_failures_device_lost_${operation} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60
            FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endforeach()
endif()
```

with:

```cmake
        set_tests_properties(test_startup_failures_device_lost_${operation} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60
            FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endforeach()
    if(TARGET NoGraphicsAPI_linux_window)
        # The present fence waits run only with a presenting window.
        add_executable(test_device_lost_present device_lost_present_linux_test.cpp)
        NoGraphicsAPI_disable_exceptions(test_device_lost_present)
        target_link_libraries(test_device_lost_present PRIVATE NoGraphicsAPI_linux_window Vulkan::Vulkan)
        add_test(NAME test_device_lost_present COMMAND test_device_lost_present)
        set_tests_properties(test_device_lost_present PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60
            FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
    endif()
endif()
```

The old text occurs once: the `foreach` of the device-lost cases from `c8d5568`, at the end of the `if(NOT APPLE)` block. `NoGraphicsAPI_linux_window` carries `NoGraphicsAPI::NoGraphicsAPI` (include path, C++20), `X11::X11` and `NOGRAPHICSAPI_X11` when Xlib is found. `Vulkan::Vulkan` is named because the test calls the two fence functions itself. Then run the block of step 4 again. Expected: `clangd=0` and no status line except `?? tests/device_lost_present_linux_test.cpp` and ` M tests/CMakeLists.txt`.

- [ ] **Step 8: Run the test to see it pass**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"); echo "B=$B"
cmake --build "$B/dbg" --target test_device_lost_present test_startup_failures test_presentation > "$B/green.build" 2>&1; echo build=$?
grep -c 'warning:' "$B/green.build"
ctest --test-dir "$B/dbg" -R '^test_(presentation|startup_failures.*|device_lost_present)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
"$B/dbg/tests/test_device_lost_present" 2>&1 | grep -E 'on (Wayland|X11):|cases:'; echo "rc=${PIPESTATUS[0]}"
```

Before (step 5): `No tests were found` for `^test_device_lost_present$`. After: the `B=` line of step 5, `build=0`, `0` warnings, seven `Passed` lines (the six of step 5 and `test_device_lost_present`), `100% tests passed, 0 tests failed out of 7`, then:

```
vkWaitForFences on Wayland: passed
vkWaitForFences on X11: passed
vkGetFenceStatus on Wayland: passed
vkGetFenceStatus on X11: passed
Present fence device-lost cases: 4 passed, 0 failed
rc=0
```

A `skipped` line here fails the step (Global Constraints): this machine presents on both surfaces and has swapchain maintenance on both (trial of 2026-12-13). A `FAILED` line fails the step: run the binary again without the `grep` and report its `FAIL:` lines. If the binary is not at `$B/dbg/tests/test_device_lost_present`, find it with `find "$B/dbg" -name test_device_lost_present -type f` and use that path here and in steps 9 to 11.

- [ ] **Step 9: Check the per-case skips**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET "$B/dbg/tests/test_device_lost_present" 2>&1 | grep -E 'on (Wayland|X11):|cases:'; echo "x11only=${PIPESTATUS[0]}"
env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET -u DISPLAY "$B/dbg/tests/test_device_lost_present" 2>&1 | grep -E 'on (Wayland|X11):|cases:'; echo "none=${PIPESTATUS[0]}"
cmake -S "$W" -B "$B/legacy" -G Ninja -DCMAKE_CXX_COMPILER=clang++ "-DCMAKE_CXX_FLAGS=-stdlib=libc++ -DNOGRAPHICSAPI_TEST_LEGACY_PRESENTATION" \
    "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/legacy.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/legacy" --target test_device_lost_present > "$B/legacy.build" 2>&1; echo build=$?
"$B/legacy/tests/test_device_lost_present" 2>&1 | grep -E 'SKIP:|on (Wayland|X11):|cases:'; echo "legacy=${PIPESTATUS[0]}"
ctest --test-dir "$B/legacy" -R '^test_device_lost_present$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected, first run (no Wayland):

```
vkWaitForFences on Wayland: skipped
vkWaitForFences on X11: passed
vkGetFenceStatus on Wayland: skipped
vkGetFenceStatus on X11: passed
Present fence device-lost cases: 2 passed, 0 failed
x11only=0
```

Second run (no display): the four case lines end with `skipped`, then `Present fence device-lost cases: 0 passed, 0 failed` and `none=77`. Then `cfg=ok`, `build=0`, and for the build without swapchain maintenance (`NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION`, the define of `ce23312`):

```
vkWaitForFences on Wayland: passed
vkWaitForFences on X11: passed
SKIP: vkGetFenceStatus needs swapchain maintenance on the Wayland surface.
vkGetFenceStatus on Wayland: skipped
SKIP: vkGetFenceStatus needs swapchain maintenance on the X11 surface.
vkGetFenceStatus on X11: skipped
Present fence device-lost cases: 2 passed, 0 failed
legacy=0
```

and one `Passed` line of `test_device_lost_present` with `100% tests passed, 0 tests failed out of 1`. This is the per-case skip of the acceptance criteria: the skip of `ce23312` skips two cases, and CTest still reports `Passed`.

- [ ] **Step 10: Run the tests in a Release build**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake -S "$W" -B "$B/rel" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_startup_failures test_device_lost_present > "$B/rel.build" 2>&1; echo build=$?
ctest --test-dir "$B/rel" -R '^test_(startup_failures.*|device_lost_present)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `cfg=ok`, `build=0`, six `Passed` lines (`test_startup_failures`, the four `test_startup_failures_device_lost_*` entries and `test_device_lost_present`), and `100% tests passed, 0 tests failed out of 6`. The Release build matters: `assert_vk` is a no-op under `NDEBUG`, so only `require_vk` stops a lost device there.

- [ ] **Step 11: Prove that each check can fail**

Run each call in its own Bash call with a 600000 ms timeout. The first two mutants need the Release build of step 10: in a Debug build the `assert` of `assert_vk` aborts before the test can print its line.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/rel --target test_device_lost_present >/dev/null && $B/rel/tests/test_device_lost_present" \
    --expect '^FAIL: vkWaitForFences returned after a lost device without a fatal report' \
    --edit src/NoGraphicsAPI.cpp 'require_vk(vkWaitForFences(device, 1, &context.presented, VK_TRUE, ~uint64{0}), "vkWaitForFences");' \
           'assert_vk(vkWaitForFences(device, 1, &context.presented, VK_TRUE, ~uint64{0}));'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/rel --target test_device_lost_present >/dev/null && $B/rel/tests/test_device_lost_present" \
    --expect '^FAIL: vkGetFenceStatus returned after a lost device without a fatal report' \
    --edit src/NoGraphicsAPI.cpp 'require_vk(result, "vkGetFenceStatus");' 'assert_vk(result);'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_device_lost_present >/dev/null && $B/dbg/tests/test_device_lost_present" \
    --expect '^FAIL: vkGetFenceStatus was never called' \
    --edit src/NoGraphicsAPI.cpp 'device->poll_present_contexts();' ''
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_device_lost_present >/dev/null && $B/dbg/tests/test_device_lost_present" \
    --expect '^FAIL: the drawable extent did not follow the window resize' \
    --edit tests/device_lost_present_linux_test.cpp 'XResizeWindow(display, native.x11_window, extent.x, extent.y);' \
           'XResizeWindow(display, native.x11_window, extent.x - 16, extent.y - 16);'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_device_lost_present >/dev/null && $B/dbg/tests/test_device_lost_present" \
    --expect '^FAIL: unexpected fatal report: .*vkWaitForFence' \
    --edit src/NoGraphicsAPI.cpp 'VK_TRUE, ~uint64{0}), "vkWaitForFences");' 'VK_TRUE, ~uint64{0}), "vkWaitForFence");'
```

Expected: the first line of each call is `KILLED`.
- The first mutant puts back the `assert_vk` of the present fence wait that `c8d5568` replaced. The Release wait returns after the lost device, and both `vkWaitForFences` cases print the line.
- The second mutant does the same for the present fence poll. Both `vkGetFenceStatus` cases print the line.
- The third mutant removes the poll of the present fences from `retire_swapchain_handle`. The recreation after the resize then never calls `vkGetFenceStatus`, and the armed failure stays unused. Its old text occurs once: the definition reads `void Device::poll_present_contexts() noexcept`.
- The fourth mutant resizes the X11 window to its own size, so `get_drawable_extent` never reports the new extent. Only the `vkGetFenceStatus on X11` case fails, after about one second.
- The fifth mutant renames the operation in the fatal report of the fence wait, so `receive_device_lost` sees a report that does not name `vkWaitForFences`.

`SURVIVED` or `WRONG REASON` is a finding: stop and report the output. After the five calls, `git -C "$W" status --porcelain` prints the two lines of step 7 and nothing else.

- [ ] **Step 12: Run the full Debug suite**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake --build "$B/dbg" > "$B/full.build" 2>&1; echo build=$?
timeout -k 5 540 ctest --test-dir "$B/dbg" --timeout 120 > "$B/full.ctest" 2>&1; echo "suite=$?"
grep -E 'tests passed|Failed|\*\*\*' "$B/full.ctest"
grep -cE ' test_device_lost_present \.+ +Passed' "$B/full.ctest"
```

Expected: `build=0`, `suite=0`, `100% tests passed, 0 tests failed out of 64`, and `1`: the window test ran in the suite. A `***Skipped` line or another failure fails the step: report it. When `test_command_context` is the only failure ("Timestamp readback failed in batch 3"), it is the known flake (Global Constraints): record it in the bd task notes and run this step once more.

- [ ] **Step 13: Commit the window test**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
git status --porcelain
git add tests/device_lost_present_linux_test.cpp tests/CMakeLists.txt
git commit -m "test(vulkan): lose the device at the present fences on upstream's test window (<task bead>)" \
  -m "Folds the present-fence cases of presentation-device-lost (4097c8a, ad10ced, ce23312) into device-lost. They ran in
test_startup_failures on a surface from the WSI callbacks of the old linux-wsi, which petafab ee7545d replaced with
LinuxWindow. test_device_lost_present opens upstream's test window and presents one frame. It then injects
VK_ERROR_DEVICE_LOST at vkWaitForFences (wait_idle) or at vkGetFenceStatus (the swapchain recreation after a resize)
and expects a fatal report that names the operation. The checks and their FAIL texts stay the same." \
  -m "Each operation runs once on a Wayland window and once on an X11 window, each case in a child process, because a
lost device ends the process. A case skips where its window does not open or does not present. The vkGetFenceStatus
cases skip without swapchain maintenance (ce23312) as a per-case skip, so the executable still passes on the other
cases. The headless surface cases are gone: LinuxWindow takes a real Wayland or X11 window only. The X11 resize uses
Xlib, as upstream's test_presentation does." \
  -m "The test includes src/NoGraphicsAPI.cpp, as test_startup_failures does, to replace the two fence calls and to
read Device::swapchain_maintenance. Its registration sits next to the device-lost cases of test_startup_failures,
inside if(TARGET NoGraphicsAPI_linux_window), so it does not meet the window tests of other topics at a merge."
git rev-list --count petafab..device-lost
```

Add the attribution lines that your session carries as the last `-m` paragraph (Global Constraints). Expected: the status lists `?? tests/device_lost_present_linux_test.cpp` and ` M tests/CMakeLists.txt` and nothing else, then the count `3`. Before: `2`.

- [ ] **Step 14: Check the acceptance criteria on the branch**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab device-lost; echo "anc=$?"
git -C "$M" rev-list --count petafab..device-lost
git -C "$M" diff petafab device-lost -- include/ | wc -l
git -C "$M" show device-lost:tests/device_lost_present_linux_test.cpp | grep -cE 'create_surface|headless|wsi_user|instance_extension'
git -C "$M" show pre-wsi-sync/presentation-device-lost:tests/startup_failures_test.cpp | grep -cE 'create_surface|headless|wsi_user|instance_extension'
git -C "$M" show device-lost:tests/CMakeLists.txt | grep -B5 -A1 'add_test(NAME test_device_lost_present' | grep -cE 'if\(TARGET NoGraphicsAPI_linux_window\)|SKIP_RETURN_CODE 77'
git -C "$M" diff --stat petafab device-lost
git -C "$M" log --format=%s petafab..device-lost
git -C "$M" rev-parse 'pre-wsi-sync/device-lost^{commit}' 'pre-wsi-sync/presentation-device-lost^{commit}'
git -C "$M" merge-tree --write-tree --name-only device-lost linux-wsi | tail -n +2; echo "mt-wsi=${PIPESTATUS[0]}"
git -C "$M" merge-tree --write-tree --name-only device-lost validation-forwarding | tail -n +2; echo "mt-vf=${PIPESTATUS[0]}"
```

Expected:
- `anc=0` (step 1: `1`), `3` (step 1: `2`), `0` (step 1: `39`): no retired callback name, and no other line, in the header diff.
- `0` for the new test and `35` for the old test file of `pre-wsi-sync/presentation-device-lost`: the cases no longer use `create_surface`, a headless surface or the instance extension list.
- `2`: the registration has its `if(TARGET NoGraphicsAPI_linux_window)` line five lines above it and its `SKIP_RETURN_CODE 77` line below it. On `petafab` the same command prints `0`, because no such test exists.
- The stat `src/NoGraphicsAPI.cpp | 20`, `tests/CMakeLists.txt | 14`, `tests/device_lost_present_linux_test.cpp | 197`, `tests/startup_failures_test.cpp | 91` and `4 files changed, 310 insertions(+), 12 deletions(-)`.
- The subjects, newest first: the subject of step 13, `test(vulkan): skip the timestamp device-lost case without timestamps`, `fix(vulkan): report a lost device from submit and the waits`.
- `06209e89ae207f1573bcd6af04b3e4134661b877` and `ce233128315770b5ab5e2a8518507d14904e9216`: the tags still hold the old tips.
- For `linux-wsi`: only `mt-wsi=0`, because a clean merge prints the tree sha alone, and `tail` drops it. For `validation-forwarding`: `tests/CMakeLists.txt`, `tests/startup_failures_test.cpp`, an empty line, the `Auto-merging` and `CONFLICT (content)` lines of those two files and `Auto-merging src/NoGraphicsAPI.cpp`, then `mt-vf=1`. Do not resolve it here: Task 10 resolves it on a topic, as the Global Constraints require.

- [ ] **Step 15: Clean up and record**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/device-lost
G=$(git -C "$W" rev-parse --absolute-git-dir)
tmp-rm "$(cat "$G/nga-wsi-sync-build")"
rm "$G/nga-wsi-sync-build"
git -C "$W" status --porcelain
git -C "$W" rev-parse device-lost
```

Expected: no status line and the tip sha. Append to the bd task notes:
- The tip sha and the outputs of steps 3, 5, 8, 9, 10, 11, 12 and 14.
- The range-diff of step 3: `c8d5568` and `06209e8` replayed with no conflict and no change of code. No commit of `device-lost` is dropped.
- The fold: `4097c8a`, `ad10ced` and `ce23312` of `presentation-device-lost` are folded into the commit of step 13. `2bcf31e`, the merge of `device-lost` into `presentation-device-lost`, is not carried: the topic leaves the queue (Task 10).
- The old tests and where each one went:
  - `test_startup_failures` and `test_startup_failures_device_lost_` with `vkQueueSubmit2`, `vkWaitSemaphores`, `vkGetQueryPoolResults` and `vkDeviceWaitIdle`: replayed, Passed in Debug (steps 5, 12) and Release (step 10). On the old tags `test_startup_failures` failed (nga-col.45).
  - `test_startup_failures_device_lost_vkWaitForFences_Wayland`, `..._vkWaitForFences_X11`, `..._vkGetFenceStatus_Wayland` and `..._vkGetFenceStatus_X11`: the four cases of `test_device_lost_present`, each `passed` (step 8). On the old tag each Passed (trial of 2026-12-13).
  - `test_startup_failures_device_lost_vkWaitForFences_headless` and `..._vkGetFenceStatus_headless`: retired. A headless surface is not a `LinuxWindow` (Global Constraints). On this machine both skipped on the old tag: no GPU presents to a headless surface.
  - `test_startup_failures_present` and `test_startup_failures_validation_forwarding` of `pre-wsi-sync/presentation-device-lost` come from the old `linux-wsi` commits `3078512`, `100f706` and `bbe7ed7`. Task 3 records their outcome, and `validation-forwarding` (Task 2) carries the validation cases.
- For Task 10: the CTest name `test_device_lost_present`. The gate selects it with `^test_(presentation|zero_extent|device_lost_present)$` in the suite, and adds `device_lost_present` to the `-R` regex of the Release run. The merge of `device-lost` and `validation-forwarding` conflicts in `tests/CMakeLists.txt` and `tests/startup_failures_test.cpp` (step 14), as it did before the fold. The merge with `linux-wsi` is clean.

---

### Task 5: Replay `pr/16-fixes` and fold `presentation-pr/16` into it

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branch `pr/16-fixes` holds its commits on top of `petafab`, plus the case of `presentation-pr/16` (a driver that exposes only the EXT `swapchain_maintenance1`) in a window test executable of the topic.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab pr/16-fixes` exits 0. The `range-diff` against `pre-wsi-sync/pr-16-fixes` shows each old commit replayed or dropped with its reason in the bd task notes. The frozen branch `pr/16-device-diagnostics` is not an ancestor of the result.
- The cases of `18a1a40` and `12ce343` run in a window test executable that links `NoGraphicsAPI_linux_window` and uses upstream's test window, with the same checks, inside `if(TARGET NoGraphicsAPI_linux_window)` with `SKIP_RETURN_CODE 77`.
- Every test that `pre-wsi-sync/pr-16-fixes` and `pre-wsi-sync/presentation-pr-16` ran passes on this machine in a Debug build, the window test under Wayland. The window test also passes in a Release build.
- `git diff petafab pr/16-fixes -- include/` holds no retired callback name.

**Files:**
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (replay of `04ca85d`, conflict resolved in step 3)
- Modify: `src/NoGraphicsAPI.cpp` (replay of `04ca85d`, conflict resolved in step 3, and of `32e4633` with no conflict)
- Modify: `tests/api_test.cpp` (replay of `bc87646`, and of `674857d` with the conflict resolved in step 4)
- Modify: `examples/CMakeLists.txt`, `examples/cube/cube.cpp`, `examples/deferred_renderer/deferred_renderer.cpp`, `examples/triangle/triangle.cpp` (replay of `04ca85d` with no conflict)
- Create: `examples/device_info/CMakeLists.txt`, `examples/device_info/device_info.cpp` (replay of `04ca85d`, `7204251`, `674857d` and `30a7a19` with no conflict)
- Create: `tests/device_info_format_test.cpp`, `tests/device_info_test.cpp` (replay of `674857d` with no conflict)
- Modify: `tests/CMakeLists.txt` (replay of `674857d` with no conflict, then the registration of step 10, right after the device info tests)
- Create: `tests/swapchain_maintenance_ext_linux_test.cpp`

**Interfaces:**
- Consumes: `LinuxWindow`, `open_example_window` and the target `NoGraphicsAPI_linux_window` (source: existing on `petafab`). The commits of `pre-wsi-sync/presentation-pr-16` that are not in `pre-wsi-sync/pr-16-fixes` or `pre-wsi-sync/linux-wsi` (source: Task 1 Produces).
- Produces: branch `pr/16-fixes` on `petafab`, which also holds the EXT-only window test. The CTest name of that test, named by the specifier. Task 10 names it in the gate.

**Assumptions:**
- A1: `f45c288` changed swapchain code that `pr/16-fixes` touches, so the rebase conflicts there (source: spec, "The other topics").
  - absorbed: the rebase conflicts, but not in swapchain code. `ee7545d` adds `storage_root16` after `storage_push_constant16` in `DeviceCaps`, in the caps that `create_device` fills, and in the default-caps `static_assert` of `tests/api_test.cpp`. So `04ca85d` stops in `include/NoGraphicsAPI/NoGraphicsAPI.hpp` and `src/NoGraphicsAPI.cpp`, and `674857d` stops in `tests/api_test.cpp`. `32e4633`, the swapchain caps line, replays with no conflict. Steps 3 and 4 give each resolution.
- A2: the worktree `.worktrees/pr16-fixes` is clean and on `pr/16-fixes` (source: `git worktree list`, 2026-12-13).
- A3: the EXT-only case filters the device extension list through the wrapper of upstream's test hooks, as `12ce343` says (source: `git show 12ce343`, to read at dispatch).
  - absorbed: upstream's wrapper `test_vkEnumerateDeviceExtensionProperties` lives in `tests/startup_failures_test.cpp`, the source of another executable. The window test is its own executable: it includes `src/NoGraphicsAPI.cpp`, as `test_startup_failures` and Task 4's `test_device_lost_present` do, and carries one wrapper with the KHR filter in the form of `12ce343` (count the hidden name, then `continue`). `12ce343` merged two wrappers of one executable. No executable here has two, so its reason does not arise, and `tests/startup_failures_test.cpp` stays as `petafab` has it.

**What the trial showed** (detached scratch worktree, rerere off, 2026-12-13, against `petafab` `ee7545d`):
- `git rebase petafab` of `pre-wsi-sync/pr-16-fixes` stops twice, at `04ca85d` and at `674857d`. Each stop has one conflict block per file. With the resolutions of steps 3 and 4 the rest replays, and the result builds with no warning in the files of the topic.
- The range-diff shows `!` for `04ca85d`, `674857d` and `32e4633`, and `=` for the other three. `32e4633` differs only in a context line: `storage_root16` now stands where `.indirect_mesh_draw = true,` stood.
- On the old tag `pre-wsi-sync/presentation-pr-16`, `test_startup_failures_present_ext_swapchain_maintenance1` passed in a Debug build, on the Wayland and the X11 surface. No GPU of this machine presents to a headless surface.
- The window test of step 9 passed 3 of 3 Debug runs on both surfaces, passed in a Release build, and passed with a per-case skip without Wayland. Each mutant of step 14 was `KILLED`. The full Debug suite passed, 62 of 62. The examples built with no `FAILED:` line.
- `git merge-tree` of the trial result is clean against `linux-wsi`, `validation-forwarding`, `device-lost` (its two replayed commits), `clang-warnings` and `debug-utils`. The registration of step 10 sits right after the device info tests that the topic adds after `test_api`, so it meets neither the end of the top `if(TARGET NoGraphicsAPI_linux_window)` block, where `linux-wsi` adds `test_zero_extent`, nor the `if(NOT APPLE)` block, where `device-lost` adds `test_device_lost_present`.

The CTest test of this task is `test_swapchain_maintenance_ext`, built from `tests/swapchain_maintenance_ext_linux_test.cpp`. It shares no prefix with another test, so a gate regex `^test_(presentation|zero_extent|device_lost_present|swapchain_maintenance_ext)$` selects it by name. Task 10 names it in the gate.

The rebase runs with `-c rerere.enabled=false`. Both stops are conflicts with the new base, not joints between topics, and the `rr-cache` holds resolutions against the old base. With rerere off, nothing is replayed from it and nothing is recorded into it, so steps 3 and 4 see the conflict blocks that they check.

A commit made during a stopped rebase takes the committer as author. `04ca85d` is Tarmo's commit, so steps 3 and 4 pass `--author` and `--date` of the original commit.

The new test is a characterization test: `32e4633` already reports `swapchain_maintenance1` on an EXT-only driver, so no code change turns it green. Its RED value is the missing test (step 7), and the mutants of step 14 prove that each check can fail. The first mutant puts back the caps line that `32e4633` replaced.

Each step sets its own variables, because the shell of one Bash call does not reach the next one. Step 7 writes the path of the scratch build directory to a file in the git dir of the worktree, and later steps read it back.

- [ ] **Step 1: Check the worktree and record the old state**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$M/.worktrees/pr16-fixes
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$M" rev-parse 'pre-wsi-sync/pr-16-fixes^{commit}' pr/16-fixes 'pre-wsi-sync/presentation-pr-16^{commit}' pr/16-device-diagnostics
git -C "$M" merge-base --is-ancestor petafab pr/16-fixes; echo "anc=$?"
git -C "$M" merge-base --is-ancestor pr/16-device-diagnostics pr/16-fixes; echo "frozen=$?"
git -C "$M" rev-list --count petafab..pr/16-fixes
git -C "$M" rev-parse --short petafab
git -C "$M" diff petafab pr/16-fixes -- include/ | wc -l
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
test -n "$DISPLAY" && echo "x11=$DISPLAY"
```

Expected: no status line, then `pr/16-fixes`. Then four shas: `30a7a196764ce8dcd0c90bd781a759b50a068c8a` twice, `12ce343a82263f18f7264ce0b2ebb206052c2796` and `a48f70ec7090baaa503e58b2c5b5837f458125aa`. Then `anc=1`, `frozen=1`, `6`, `ee7545d`, `90` (the header diff of the old base against `petafab`), `wayland=<name>` and `x11=<display>`. When a status line prints, the first two shas differ, or `petafab` is not `ee7545d`, stop and report: the trial of this task ran against that state. Without `wayland=`, stop: the Global Constraints require a session with `WAYLAND_DISPLAY`. Without `x11=`, the X11 case of step 11 skips: stop and report.

- [ ] **Step 2: Start the rebase**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
git -c rerere.enabled=false rebase petafab 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
grep -cE '^(<<<<<<<|>>>>>>>) ' include/NoGraphicsAPI/NoGraphicsAPI.hpp src/NoGraphicsAPI.cpp
```

Expected: `Could not apply 04ca85d... # feat: add device information diagnostics`, `rebase=1`, `04ca85d`, then the two files `include/NoGraphicsAPI/NoGraphicsAPI.hpp` and `src/NoGraphicsAPI.cpp`, then `include/NoGraphicsAPI/NoGraphicsAPI.hpp:2` and `src/NoGraphicsAPI.cpp:2`: one conflict block in each. A stop at another commit, another file, or another count means the tree changed since the trial: stop and report, and leave the rebase as it is.

- [ ] **Step 3: Resolve `04ca85d` and continue**

`petafab` adds `storage_root16` after `storage_push_constant16`, in `DeviceCaps` and in the caps that `create_device` fills. `04ca85d` adds `unified_image_layouts` and `swapchain_maintenance1` at the same place. Keep `petafab`'s line and put the two lines of the commit after it. The script checks both sides of each block before it writes.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
python3 - <<'EOF'
import re


def resolve(path, ours, theirs, result):
    text = open(path).read()
    blocks = list(re.finditer(r'<<<<<<< [^\n]*\n(.*?)(?:\|\|\|\|\|\|\| [^\n]*\n.*?)?=======\n(.*?)>>>>>>> [^\n]*\n', text, re.S))
    assert len(blocks) == 1, f'{path}: {len(blocks)} conflict blocks, expected 1'
    block = blocks[0]
    assert block.group(1) == ours, f'{path}: unexpected petafab side:\n{block.group(1)}'
    assert block.group(2) == theirs, f'{path}: unexpected commit side:\n{block.group(2)}'
    open(path, 'w').write(text[:block.start()] + result + text[block.end():])
    print(f'resolved {path}')


root16 = '    bool storage_root16 = false; // GPU roots can contain 16-bit floating-point and integer members.\n'
fields = '    bool unified_image_layouts = false;\n    bool swapchain_maintenance1 = false;\n'
resolve('include/NoGraphicsAPI/NoGraphicsAPI.hpp', root16, fields, root16 + fields)
root16 = '        .storage_root16 = !selected.descriptor_heap || selected.uniform_buffer16,\n'
fields = '        .unified_image_layouts = selected.unified_image_layouts,\n        .swapchain_maintenance1 = selected.khr_swapchain_maintenance1,\n'
resolve('src/NoGraphicsAPI.cpp', root16, fields, root16 + fields)
EOF
grep -cE '^(<<<<<<<|>>>>>>>) ' include/NoGraphicsAPI/NoGraphicsAPI.hpp src/NoGraphicsAPI.cpp
```

Expected: `resolved include/NoGraphicsAPI/NoGraphicsAPI.hpp`, `resolved src/NoGraphicsAPI.cpp`, then `include/NoGraphicsAPI/NoGraphicsAPI.hpp:0` and `src/NoGraphicsAPI.cpp:0` (step 2: `2` each). An `AssertionError` names the side that differs from the trial: stop and report it. The caps line keeps `selected.khr_swapchain_maintenance1` here on purpose: `32e4633` replaces it two commits later, and the trial replayed that commit with no conflict.

Write the message: the original message plus one paragraph (Global Constraints). Replace `<task bead>` with the id of this task.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
G=$(git rev-parse --absolute-git-dir)
git log -1 --format=%B 04ca85d > "$G/nga-wsi-sync-msg"
cat >> "$G/nga-wsi-sync-msg" <<'EOF'
Replayed onto petafab ee7545d (<task bead>). Resolved
include/NoGraphicsAPI/NoGraphicsAPI.hpp and src/NoGraphicsAPI.cpp:
petafab adds storage_root16 after storage_push_constant16, in DeviceCaps
and in the caps that create_device fills. The resolution keeps petafab's
line and puts unified_image_layouts and swapchain_maintenance1 after it.
EOF
```

Then append the attribution lines that your session carries to `$G/nga-wsi-sync-msg` as its last paragraph, with one empty line before them (Global Constraints). Then commit and continue:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
G=$(git rev-parse --absolute-git-dir)
git add include/NoGraphicsAPI/NoGraphicsAPI.hpp src/NoGraphicsAPI.cpp
git -c rerere.enabled=false commit -q -F "$G/nga-wsi-sync-msg" --author="$(git log -1 --format='%an <%ae>' 04ca85d)" --date="$(git log -1 --format=%aI 04ca85d)"; echo "commit=$?"
git log -1 --format='%an|%aI|%s'
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
grep -cE '^(<<<<<<<|>>>>>>>) ' tests/api_test.cpp
```

Expected: `commit=0`, `Tarmo|2026-09-10T02:30:52+03:00|feat: add device information diagnostics`, then `Could not apply 674857d... # fix(examples): device_info unit boundaries and API major version`, `continue=1`, `674857d`, `tests/api_test.cpp` and `2`. `7204251` and `bc87646` replayed between the two stops with no conflict. Another stop means the tree changed since the trial: stop and report.

- [ ] **Step 4: Resolve `674857d` and finish the rebase**

`petafab` adds `!default_caps.storage_root16` to the default-caps `static_assert`. `674857d` adds the checks of `texture_compression_etc2`, `unified_image_layouts` and `swapchain_maintenance1`. Keep every check, in the field order of `DeviceCaps`.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
python3 - <<'EOF'
import re


def resolve(path, ours, theirs, result):
    text = open(path).read()
    blocks = list(re.finditer(r'<<<<<<< [^\n]*\n(.*?)(?:\|\|\|\|\|\|\| [^\n]*\n.*?)?=======\n(.*?)>>>>>>> [^\n]*\n', text, re.S))
    assert len(blocks) == 1, f'{path}: {len(blocks)} conflict blocks, expected 1'
    block = blocks[0]
    assert block.group(1) == ours, f'{path}: unexpected petafab side:\n{block.group(1)}'
    assert block.group(2) == theirs, f'{path}: unexpected commit side:\n{block.group(2)}'
    open(path, 'w').write(text[:block.start()] + result + text[block.end():])
    print(f'resolved {path}')


resolve('tests/api_test.cpp',
        '              !default_caps.texture_compression_astc && !default_caps.storage_input_output16 && !default_caps.indirect_mesh_draw &&\n'
        '              !default_caps.storage_push_constant16 && !default_caps.storage_root16);\n',
        '              !default_caps.texture_compression_astc && !default_caps.texture_compression_etc2 && !default_caps.storage_input_output16 &&\n'
        '              !default_caps.indirect_mesh_draw && !default_caps.storage_push_constant16 && !default_caps.unified_image_layouts &&\n'
        '              !default_caps.swapchain_maintenance1);\n',
        '              !default_caps.texture_compression_astc && !default_caps.texture_compression_etc2 && !default_caps.storage_input_output16 &&\n'
        '              !default_caps.indirect_mesh_draw && !default_caps.storage_push_constant16 && !default_caps.storage_root16 &&\n'
        '              !default_caps.unified_image_layouts && !default_caps.swapchain_maintenance1);\n')
EOF
grep -cE '^(<<<<<<<|>>>>>>>) ' tests/api_test.cpp
```

Expected: `resolved tests/api_test.cpp` and `0` (step 3: `2`). An `AssertionError` fails the step: stop and report it.

`674857d` ends with a trailer, so the new paragraph goes before it. The heredoc holds the original message unchanged, the new paragraph, and the original trailer. Replace `<task bead>` with the id of this task, and add the attribution lines that your session carries on the lines right below `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, in the same paragraph.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
G=$(git rev-parse --absolute-git-dir)
cat > "$G/nga-wsi-sync-msg" <<'EOF'
fix(examples): device_info unit boundaries and API major version

The PR #16 review (torus-fqx.5.10) found three gaps. print_bytes
printed 1024 bytes as "1024 bytes" because each unit test used > and
not >=. The API major version kept the variant bits because the decode
had no 0x7f mask. get_device_info and get_device_memory_info had no
runtime test, and the default-caps static_assert left out three fields
and the device_name check.

test_device_info_format includes the example with main renamed, the
same include seam that test_startup_failures uses. test_device_info
checks the info invariants on a real device and skips without one.

Replayed onto petafab (nga-col.43.5). Resolved tests/CMakeLists.txt:
petafab adds test_barrier_batch right after test_api. The resolution
puts the two device info tests first, right after test_api as on main,
and keeps petafab's block after them. Resolved tests/api_test.cpp:
petafab adds !default_caps.storage_push_constant16 to the default-caps
static_assert. The resolution keeps that check and adds the three
checks of this commit, in the field order of DeviceCaps.

Replayed onto petafab ee7545d (<task bead>). Resolved
tests/api_test.cpp: petafab adds !default_caps.storage_root16 to the
default-caps static_assert. The resolution keeps that check after
storage_push_constant16 and puts the unified_image_layouts and
swapchain_maintenance1 checks after it, in the field order of
DeviceCaps.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
EOF
diff <(git log -1 --format=%B 674857d | head -n 21) <(head -n 21 "$G/nga-wsi-sync-msg"); echo "same=$?"
```

Expected: `same=0`: the first 21 lines equal the original message up to its trailer. Then add the attribution lines as said above, and commit and finish:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
G=$(git rev-parse --absolute-git-dir)
git add tests/api_test.cpp
git -c rerere.enabled=false commit -q -F "$G/nga-wsi-sync-msg" --author="$(git log -1 --format='%an <%ae>' 674857d)" --date="$(git log -1 --format=%aI 674857d)"; echo "commit=$?"
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git status --porcelain
rm "$G/nga-wsi-sync-msg"
```

Expected: `commit=0`, then one line that ends with `Successfully rebased and updated refs/heads/pr/16-fixes.` (the progress lines `Rebasing (5/6)` and `Rebasing (6/6)` come before it on the same line, joined by carriage returns), `continue=0`, and no status line. `32e4633` and `30a7a19` replayed with no conflict and keep their original messages (Global Constraints).

- [ ] **Step 5: Check the replay**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab pr/16-fixes; echo "anc=$?"
git -C "$M" merge-base --is-ancestor pr/16-device-diagnostics pr/16-fixes; echo "frozen=$?"
git -C "$M" rev-list --count petafab..pr/16-fixes
git -C "$M" range-diff --no-color petafab pre-wsi-sync/pr-16-fixes pr/16-fixes | grep -E '^[0-9]+: '
git -C "$M" range-diff --no-color petafab pre-wsi-sync/pr-16-fixes pr/16-fixes | grep -cE '^    [-+][-+]'
git -C "$M" log --format='%an|%aI|%s' petafab..pr/16-fixes
git -C "$M" diff --stat petafab pr/16-fixes
git -C "$M" diff petafab pr/16-fixes -- include/ | wc -l
git -C "$M" show pr/16-fixes:src/NoGraphicsAPI.cpp | grep -c '\.swapchain_maintenance1 = state->swapchain_maintenance,'
git -C "$M" rev-parse 'pre-wsi-sync/pr-16-fixes^{commit}'
```

Expected: `anc=0` (step 1: `1`). `frozen=1`: the frozen branch is still not an ancestor. `6`. The six range-diff lines, with the new shas in place of `<new>`:

```
1:  04ca85d ! 1:  <new> feat: add device information diagnostics
2:  7204251 = 2:  <new> feat: refactor device info output functions for improved readability
3:  bc87646 = 3:  <new> tests: assert default device info and memory info
4:  674857d ! 4:  <new> fix(examples): device_info unit boundaries and API major version
5:  32e4633 ! 5:  <new> fix(vulkan): report swapchain_maintenance1 on EXT-only drivers
6:  30a7a19 = 6:  <new> fix(examples): name out_of_memory in the device_info error switch
```

Then `6`: the changed lines of the `674857d` patch, which are the `static_assert` resolution of step 4. The `!` of `04ca85d` adds the `storage_root16` context lines and the new message paragraph, and the `!` of `32e4633` is a context line only. None of these has a second `-` or `+`, so the count leaves them out. Then the authors, newest first:

```
hohounk|2026-10-20T14:17:22+03:00|fix(examples): name out_of_memory in the device_info error switch
hohounk|2026-10-16T21:14:10+03:00|fix(vulkan): report swapchain_maintenance1 on EXT-only drivers
hohounk|2026-10-16T21:11:26+03:00|fix(examples): device_info unit boundaries and API major version
Tarmo|2026-09-25T23:02:41+03:00|tests: assert default device info and memory info
Tarmo|2026-09-20T17:19:52+03:00|feat: refactor device info output functions for improved readability
Tarmo|2026-09-10T02:30:52+03:00|feat: add device information diagnostics
```

Then the stat: `examples/CMakeLists.txt | 1`, `examples/cube/cube.cpp | 2`, `examples/deferred_renderer/deferred_renderer.cpp | 2`, `examples/device_info/CMakeLists.txt | 3`, `examples/device_info/device_info.cpp | 103`, `examples/triangle/triangle.cpp | 2`, `include/NoGraphicsAPI/NoGraphicsAPI.hpp | 30`, `src/NoGraphicsAPI.cpp | 67`, `tests/CMakeLists.txt | 11`, `tests/api_test.cpp | 14`, `tests/device_info_format_test.cpp | 44`, `tests/device_info_test.cpp | 29` and `12 files changed, 303 insertions(+), 5 deletions(-)`. Then `63` (step 1: `90`), `1`: the caps line of `32e4633` is in place, and last `30a7a196764ce8dcd0c90bd781a759b50a068c8a`: the tag still holds the old tip. Record in the bd task notes: no commit of `pr/16-fixes` is dropped.

- [ ] **Step 6: Give the worktree a fresh compile database**

`petafab` adds source files, so the ignored `build-clangd/` of the worktree names an old file list. Configure it again, as `CLAUDE.md` section "clangd" says:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > /tmp/nga-clangd.cfg 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
git status --porcelain
```

Expected: `clangd=0` and no status line. Step 10 adds a source file, so run the same block again after step 10.

- [ ] **Step 7: Build the replay, run its tests, and prove that the window test is missing**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
echo "$B" > "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/dbg" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_api test_device_info test_device_info_format test_presentation > "$B/base.build" 2>&1; echo build=$?
grep -c 'warning:' "$B/base.build"
ctest --test-dir "$B/dbg" -R '^test_(presentation|api|device_info.*)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
ctest --test-dir "$B/dbg" -R '^test_swapchain_maintenance_ext$' --no-tests=error --timeout 120 > "$B/red.ctest" 2>&1; echo "red=$?"
grep -c 'No tests were found' "$B/red.ctest"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, `0` warnings, then four `Passed` lines: `test_presentation`, `test_api`, `test_device_info` and `test_device_info_format`, then `100% tests passed, 0 tests failed out of 4`. `test_api` holds the `static_assert` of step 4, so its build is the check of that resolution. Then `red=` with a nonzero value and the count `1`: this is the RED value of step 11. A `Skipped` or `Failed` line fails the step. When `build` is not 0 because the target `test_presentation` is unknown, the configure found neither Xlib nor Wayland: read `$B/dbg.cfg` and report.

- [ ] **Step 8: Build the examples of the replay**

`04ca85d` changes three examples and adds `example_device_info`. Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/ex" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/ex.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/ex" -- -k 0 > "$B/ex.build" 2>&1; echo build=$?
grep -c '^FAILED:' "$B/ex.build"
grep -c 'device_info.cpp.o' "$B/ex.build"
```

Expected: `cfg=ok`, `build=0`, `0` and `1`: every example builds, `example_device_info` included. On `petafab` the examples use upstream's Linux window, so no `example_window_win32.cpp.o` failure occurs here. A `FAILED:` line fails the step: report it.

- [ ] **Step 9: Write the window test**

Create `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes/tests/swapchain_maintenance_ext_linux_test.cpp` with this content:

```cpp
#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
uint32 hidden_extensions = 0;

// Simulates a driver that exposes only VK_EXT_swapchain_maintenance_1.
VkResult VKAPI_CALL test_vkEnumerateDeviceExtensionProperties(VkPhysicalDevice physical, const char* layer, uint32* count, VkExtensionProperties* values)
{
    const VkResult result = vkEnumerateDeviceExtensionProperties(physical, layer, count, values);
    if (!values || result != VK_SUCCESS) return result;
    uint32 written = 0;
    for (uint32 index = 0; index < *count; ++index)
    {
        if (!strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))
        {
            ++hidden_extensions;
            continue;
        }
        values[written++] = values[index];
    }
    *count = written;
    return result;
}
}

#define vkEnumerateDeviceExtensionProperties test_vkEnumerateDeviceExtensionProperties
#include "../src/NoGraphicsAPI.cpp"

#include "example_support.hpp"

namespace
{
uint32 failures = 0;
uint32 reports = 0;

void check(bool condition, const char* message) noexcept
{
    if (condition) return;
    fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
}

void receive_report(const char* message, bool) noexcept
{
    fprintf(stderr, "Report: %s\n", message);
    ++reports;
}

// Presents three frames on upstream's test window while the device sees only the EXT name. Returns 77 when the surface does not present.
int present_case(const char* surface) noexcept
{
    if (!strcmp(surface, "X11"))
    {
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("WAYLAND_SOCKET");
    }
    void* window = open_example_window(nullptr, 256, 192);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    if (!strcmp(surface, "Wayland") && !native.wayland_surface)
    {
        printf("SKIP: the test window is not a Wayland surface.\n");
        close_example_window(window);
        return 77;
    }
    gpu::set_error_callback(receive_report);
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    check(hidden_extensions != 0, "the KHR swapchain_maintenance1 name is hidden from the device");
    check(gpu::get_device_caps(init.device).swapchain_maintenance1, "caps report swapchain_maintenance1 on a presentation device");
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    for (uint32 i = 0; i < 3; ++i)
    {
        if (i) gpu::wait_timeline(done);
        gpu::reset_command_pool(pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        const gpu::SwapchainFrame frame = gpu::acquire(commands);
        check(frame.render_view != nullptr, "acquire returns an image on a device with the EXT name only");
        if (frame.render_view)
        {
            gpu::begin_render_pass(commands, {.colors = {{.render_view = frame.render_view, .load = gpu::LoadOp::clear}}});
            gpu::end_render_pass(commands);
        }
        gpu::end_commands(commands);
        ++done.value;
        if (frame.render_view)
            gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
        else
            gpu::submit(init.device, {.commands = {commands}, .completion = done});
    }
    gpu::wait_idle(init.device);
    check(reports == 0, "presentation reports no diagnostic");
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(done.semaphore);
    gpu::destroy_device(init.device);
    close_example_window(window);
    printf("EXT swapchain_maintenance1 on %s: %u failures\n", surface, failures);
    return failures ? 1 : 0;
}
}

// Each surface runs in a child process, so that the X11 case starts without the Wayland display. A case that skips does not fail the other.
int main()
{
    const char* const surfaces[]{"Wayland", "X11"};
    uint32 passed = 0;
    uint32 failed = 0;
    for (const char* surface : surfaces)
    {
        fflush(stdout);
        const pid_t child = fork();
        if (child == 0)
        {
            const int result = present_case(surface);
            fflush(stdout);
            _Exit(result);
        }
        int status = 0;
        const bool exited = child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status);
        const int result = exited ? WEXITSTATUS(status) : 1;
        printf("%s: %s\n", surface, result == 0 ? "passed" : result == 77 ? "skipped" : "FAILED");
        if (result == 0) ++passed;
        else if (result != 77) ++failed;
    }
    printf("EXT swapchain_maintenance1 cases: %u passed, %u failed\n", passed, failed);
    return failed ? 1 : passed ? 0 : 77;
}
```

How the old cases map to this file:
- `18a1a40`: the mode `--present-ext-swapchain-maintenance1` of `test_startup_failures` hid the KHR name and ran the present case. Its two checks keep their FAIL texts: `the KHR swapchain_maintenance1 name is hidden from the device` and `caps report swapchain_maintenance1 on a presentation device`. The present case also checked that presentation reports no diagnostic: `reports` counts each report of the error callback, as `receive_error` of `test_startup_failures` did. The old case presented 5 frames on each surface. Here each surface presents 3 frames, and acquire must return an image: a frame without one presents nothing. The extent and resize checks of the old present case are not repeated: `test_presentation` checks the acquired extent and the resize, and `test_zero_extent` of `linux-wsi` checks the zero extent (Global Constraints).
- `12ce343`: the filter counts the hidden name and continues, in the form that `12ce343` gave it inside upstream's wrapper. This executable has no other wrapper, so the filter is the whole wrapper (assumption A3).
- One run per surface, `Wayland` and `X11`, each in a child process, as the old present case ran each surface that presents. The X11 child unsets `WAYLAND_DISPLAY` and `WAYLAND_SOCKET`, so `open_example_window` opens an X11 window. The `headless` surface is gone (Global Constraints). On this machine it never presented.

- [ ] **Step 10: Register the test**

In `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes/tests/CMakeLists.txt`, replace:

```cmake
add_test(NAME test_device_info_format COMMAND test_device_info_format ${CMAKE_CURRENT_BINARY_DIR}/device_info_format.txt)
```

with:

```cmake
add_test(NAME test_device_info_format COMMAND test_device_info_format ${CMAKE_CURRENT_BINARY_DIR}/device_info_format.txt)

if(TARGET NoGraphicsAPI_linux_window)
    # The driver reports only VK_EXT_swapchain_maintenance_1: the test hides the KHR name.
    add_executable(test_swapchain_maintenance_ext swapchain_maintenance_ext_linux_test.cpp)
    NoGraphicsAPI_disable_exceptions(test_swapchain_maintenance_ext)
    target_link_libraries(test_swapchain_maintenance_ext PRIVATE NoGraphicsAPI_linux_window Vulkan::Vulkan)
    add_test(NAME test_swapchain_maintenance_ext COMMAND test_swapchain_maintenance_ext)
    set_tests_properties(test_swapchain_maintenance_ext PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60
        FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
endif()
```

The old text occurs once: the device info test that `674857d` adds after `test_api`. `NoGraphicsAPI_linux_window` carries `NoGraphicsAPI::NoGraphicsAPI` (include path, C++20), `X11::X11` and `NOGRAPHICSAPI_X11` when Xlib is found. The included `src/NoGraphicsAPI.cpp` defines every `gpu::` symbol, so the linker takes no member of the static `NoGraphicsAPI` library. `Vulkan::Vulkan` is named because the included source calls the loader itself. Then run the block of step 6 again. Expected: `clangd=0` and no status line except `?? tests/swapchain_maintenance_ext_linux_test.cpp` and ` M tests/CMakeLists.txt`.

- [ ] **Step 11: Run the test to see it pass**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"); echo "B=$B"
cmake --build "$B/dbg" --target test_swapchain_maintenance_ext test_api test_device_info test_device_info_format test_presentation > "$B/green.build" 2>&1; echo build=$?
grep -c 'warning:' "$B/green.build"
ctest --test-dir "$B/dbg" -R '^test_(presentation|api|device_info.*|swapchain_maintenance_ext)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
for run in 1 2 3; do "$B/dbg/tests/test_swapchain_maintenance_ext" 2>&1 | grep -E '^(Wayland|X11):|cases:'; echo "rc=${PIPESTATUS[0]}"; done
```

Before (step 7): `No tests were found` for `^test_swapchain_maintenance_ext$`. After: the `B=` line of step 7, `build=0`, `0` warnings, five `Passed` lines (the four of step 7 and `test_swapchain_maintenance_ext`), `100% tests passed, 0 tests failed out of 5`, then three times:

```
Wayland: passed
X11: passed
EXT swapchain_maintenance1 cases: 2 passed, 0 failed
rc=0
```

A `skipped` line here fails the step (Global Constraints): this machine presents on both surfaces and its driver exposes `VK_EXT_swapchain_maintenance1` (trial of 2026-12-13). A `FAILED` line fails the step: run the binary again without the `grep` and report its `FAIL:` and `Report:` lines. If the binary is not at `$B/dbg/tests/test_swapchain_maintenance_ext`, find it with `find "$B/dbg" -name test_swapchain_maintenance_ext -type f` and use that path here and in steps 12 to 14.

- [ ] **Step 12: Check the per-case skips**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET "$B/dbg/tests/test_swapchain_maintenance_ext" 2>&1 | grep -E 'SKIP:|^(Wayland|X11):|cases:'; echo "x11only=${PIPESTATUS[0]}"
env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET -u DISPLAY "$B/dbg/tests/test_swapchain_maintenance_ext" 2>&1 | grep -E 'SKIP:|^(Wayland|X11):|cases:'; echo "none=${PIPESTATUS[0]}"
```

Expected, first run (no Wayland):

```
SKIP: the test window is not a Wayland surface.
Wayland: skipped
X11: passed
EXT swapchain_maintenance1 cases: 1 passed, 0 failed
x11only=0
```

Second run (no display):

```
Wayland: skipped
X11: skipped
EXT swapchain_maintenance1 cases: 0 passed, 0 failed
none=77
```

A case that skips does not fail the other, and the executable exits 77 only when no case ran.

- [ ] **Step 13: Run the tests in a Release build**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake -S "$W" -B "$B/rel" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_api test_device_info test_device_info_format test_swapchain_maintenance_ext > "$B/rel.build" 2>&1; echo build=$?
grep -c 'warning:' "$B/rel.build"
ctest --test-dir "$B/rel" -R '^test_(api|device_info.*|swapchain_maintenance_ext)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed'
```

Expected: `cfg=ok`, `build=0`, `0` warnings, four `Passed` lines (`test_api`, `test_device_info`, `test_device_info_format` and `test_swapchain_maintenance_ext`) and `100% tests passed, 0 tests failed out of 4`.

- [ ] **Step 14: Prove that each check can fail**

Run each call in its own Bash call with a 600000 ms timeout.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_swapchain_maintenance_ext >/dev/null && $B/dbg/tests/test_swapchain_maintenance_ext" \
    --expect '^FAIL: caps report swapchain_maintenance1 on a presentation device' \
    --edit src/NoGraphicsAPI.cpp '.swapchain_maintenance1 = state->swapchain_maintenance,' '.swapchain_maintenance1 = selected.khr_swapchain_maintenance1,'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_swapchain_maintenance_ext >/dev/null && $B/dbg/tests/test_swapchain_maintenance_ext" \
    --expect '^FAIL: the KHR swapchain_maintenance1 name is hidden from the device' \
    --edit tests/swapchain_maintenance_ext_linux_test.cpp 'if (!strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))' \
           'if (!strcmp(values[index].extensionName, "VK_KHR_no_such_extension"))'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_swapchain_maintenance_ext >/dev/null && $B/dbg/tests/test_swapchain_maintenance_ext" \
    --expect '^FAIL: acquire returns an image on a device with the EXT name only' \
    --edit tests/swapchain_maintenance_ext_linux_test.cpp 'const gpu::SwapchainFrame frame = gpu::acquire(commands);' \
           'native.extent = {}; const gpu::SwapchainFrame frame = gpu::acquire(commands);'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_swapchain_maintenance_ext >/dev/null && $B/dbg/tests/test_swapchain_maintenance_ext" \
    --expect '^FAIL: presentation reports no diagnostic' \
    --edit src/NoGraphicsAPI.cpp 'device->next_present_context = (device->next_present_context + 1) % device->present_context_count;' \
           'device->next_present_context = (device->next_present_context + 1) % device->present_context_count; if (error_callback) error_callback("probe", false);'
```

Expected: the first line of each call is `KILLED`.
- The first mutant puts back the caps line that `32e4633` replaced. On a device that enabled only the EXT name, the caps then report `swapchain_maintenance1 = false`, and both surfaces print the line. This is the bug of torus-fqx.5.8.
- The second mutant makes the filter hide nothing, so the device sees the KHR name. Both surfaces print the line.
- The third mutant sets the extent of the window to zero before each acquire. On Wayland acquire then returns no image, and the `Wayland` case prints the line three times. The `X11` case passes: an X11 window has a fixed extent.
- The fourth mutant makes each present report a diagnostic, so `reports` is not zero after the frames. Its old text occurs once, in `submit_and_present`.

`SURVIVED` or `WRONG REASON` is a finding: stop and report the output. The last mutant leaves its build in `$B/dbg`, and step 15 rebuilds it. After the four calls, `git -C "$W" status --porcelain` prints the two lines of step 10 and nothing else.

- [ ] **Step 15: Run the full Debug suite**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake --build "$B/dbg" > "$B/full.build" 2>&1; echo build=$?
timeout -k 5 540 ctest --test-dir "$B/dbg" --timeout 120 > "$B/full.ctest" 2>&1; echo "suite=$?"
grep -E 'tests passed|Failed|\*\*\*' "$B/full.ctest"
grep -cE ' test_(swapchain_maintenance_ext|device_info|device_info_format) \.+ +Passed' "$B/full.ctest"
```

Expected: `build=0`, `suite=0`, `100% tests passed, 0 tests failed out of 62`, and `3`: the window test and both device info tests ran in the suite. A `***Skipped` line or another failure fails the step: report it. When `test_command_context` is the only failure ("Timestamp readback failed in batch 3"), it is the known flake (Global Constraints): record it in the bd task notes and run this step once more.

- [ ] **Step 16: Commit the window test**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
git status --porcelain
git add tests/swapchain_maintenance_ext_linux_test.cpp tests/CMakeLists.txt
git commit -m "test(vulkan): present with only the EXT swapchain_maintenance1 on upstream's test window (<task bead>)" \
  -m "Folds the case of presentation-pr/16 (18a1a40, 12ce343) into pr/16-fixes. It ran as the mode
--present-ext-swapchain-maintenance1 of test_startup_failures, on surfaces from the WSI callbacks of the old
linux-wsi, which petafab ee7545d replaced with LinuxWindow. test_swapchain_maintenance_ext hides the KHR name
from vkEnumerateDeviceExtensionProperties, opens upstream's test window and presents three frames. It checks
that the name was hidden, that the caps report swapchain_maintenance1 (32e4633, torus-fqx.5.8), that acquire
returns an image, and that presentation reports no diagnostic. The checks keep their FAIL texts." \
  -m "Each surface runs in a child process, Wayland and X11, and a case skips where its window does not open or
does not present. The headless surface case is gone: LinuxWindow takes a real Wayland or X11 window only. The
extent checks of the old present case are not repeated: test_presentation and test_zero_extent make them." \
  -m "The test includes src/NoGraphicsAPI.cpp, as test_startup_failures does, to replace the extension query.
Upstream's wrapper lives in test_startup_failures, so this executable carries its own, with the filter in the
form of 12ce343. The registration sits after the device info tests of this topic, inside
if(TARGET NoGraphicsAPI_linux_window), so it does not meet the window tests of other topics at a merge."
git rev-list --count petafab..pr/16-fixes
```

Add the attribution lines that your session carries as the last `-m` paragraph (Global Constraints). Expected: the status lists `?? tests/swapchain_maintenance_ext_linux_test.cpp` and ` M tests/CMakeLists.txt` and nothing else, then the count `7`. Before: `6`.

- [ ] **Step 17: Check the acceptance criteria on the branch**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab pr/16-fixes; echo "anc=$?"
git -C "$M" merge-base --is-ancestor pr/16-device-diagnostics pr/16-fixes; echo "frozen=$?"
git -C "$M" rev-list --count petafab..pr/16-fixes
git -C "$M" diff petafab pr/16-fixes -- include/ | grep -cE '^[-+].*(create_surface|drawable_extent|wsi_user|instance_extension)'
git -C "$M" show pr/16-fixes:tests/swapchain_maintenance_ext_linux_test.cpp | grep -cE 'create_surface|headless|wsi_user|instance_extension'
git -C "$M" show pre-wsi-sync/presentation-pr-16:tests/startup_failures_test.cpp | grep -cE 'create_surface|headless|wsi_user|instance_extension'
git -C "$M" show pr/16-fixes:tests/CMakeLists.txt | grep -B5 -A2 'add_test(NAME test_swapchain_maintenance_ext' | grep -cE 'if\(TARGET NoGraphicsAPI_linux_window\)|SKIP_RETURN_CODE 77'
git -C "$M" diff --stat petafab pr/16-fixes | tail -1
git -C "$M" log --format=%s petafab..pr/16-fixes
git -C "$M" rev-parse 'pre-wsi-sync/pr-16-fixes^{commit}' 'pre-wsi-sync/presentation-pr-16^{commit}'
for b in linux-wsi validation-forwarding device-lost clang-warnings debug-utils; do
    git -C "$M" merge-tree --write-tree --name-only pr/16-fixes "$b" | tail -n +2; echo "mt-$b=${PIPESTATUS[0]}"
done
```

Expected:
- `anc=0` (step 1: `1`), `frozen=1` (step 1: `1`, the acceptance criterion), `7` (step 1: `6`).
- `0`: no retired callback name in the header diff. This is a guard, not a RED/GREEN check: `pr/16-fixes` never carried a callback, and step 1's header diff also prints `0` with this command.
- `0` for the new test and `35` for the old test file of `pre-wsi-sync/presentation-pr-16`: the case no longer uses `create_surface`, a headless surface or the instance extension list.
- `2`: the registration has its `if(TARGET NoGraphicsAPI_linux_window)` line five lines above it and its `SKIP_RETURN_CODE 77` line below it. On `petafab` the same command prints `0`, because no such test exists.
- `13 files changed, 452 insertions(+), 5 deletions(-)`.
- The subjects, newest first: the subject of step 16, then the six subjects of step 5 in the same order.
- `30a7a196764ce8dcd0c90bd781a759b50a068c8a` and `12ce343a82263f18f7264ce0b2ebb206052c2796`: the tags still hold the old tips.
- `mt-linux-wsi=0`, `mt-validation-forwarding=0`, `mt-device-lost=0`, `mt-clang-warnings=0` and `mt-debug-utils=0`, each with no line before it: a clean merge prints the tree sha alone, and `tail` drops it. The trial measured `device-lost` with its two replayed commits. When Task 4 has committed its window test by now, `device-lost` holds three, and its registration sits in the `if(NOT APPLE)` block, away from the registration of step 10. A conflict here is not resolved in this task: report it, and Task 10 resolves it on a topic, as the Global Constraints require.

- [ ] **Step 18: Clean up and record**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
G=$(git -C "$W" rev-parse --absolute-git-dir)
tmp-rm "$(cat "$G/nga-wsi-sync-build")"
rm "$G/nga-wsi-sync-build"
git -C "$W" status --porcelain
git -C "$W" rev-parse pr/16-fixes
```

Expected: no status line and the tip sha. Append to the bd task notes:
- The tip sha and the outputs of steps 5, 7, 8, 11, 12, 13, 14, 15 and 17.
- The range-diff of step 5: `04ca85d` and `674857d` replayed with the resolutions of steps 3 and 4. `7204251`, `bc87646`, `32e4633` and `30a7a19` replayed with no conflict, `32e4633` with one changed context line. No commit of `pr/16-fixes` is dropped. `pr/16-device-diagnostics` is not an ancestor.
- The fold: `18a1a40` and `12ce343` of `presentation-pr/16` are folded into the commit of step 16. `4cb96f2`, the merge of `pr/16-fixes` into `presentation-pr/16`, is not carried: the topic leaves the queue (Task 10).
- The old tests and where each one went:
  - `test_device_info`, `test_device_info_format`, `test_api` and every upstream test of `pre-wsi-sync/pr-16-fixes`: replayed, Passed in Debug (steps 7, 15) and, for the first three, in Release (step 13).
  - `test_startup_failures_present_ext_swapchain_maintenance1` of `pre-wsi-sync/presentation-pr-16`: the two cases of `test_swapchain_maintenance_ext`, each `passed` (step 11). On the old tag it Passed on the Wayland and the X11 surface (trial of 2026-12-13). Its headless surface is retired: a headless surface is not a `LinuxWindow` (Global Constraints), and no GPU of this machine presents to one.
  - `test_startup_failures_present` and `test_startup_failures_validation_forwarding` of `pre-wsi-sync/presentation-pr-16` come from the old `linux-wsi` commits. Task 3 records their outcome, and `validation-forwarding` (Task 2) carries the validation cases.
- For Task 10: the CTest name `test_swapchain_maintenance_ext`. The gate selects it with `^test_(presentation|zero_extent|device_lost_present|swapchain_maintenance_ext)$` in the suite, and adds `swapchain_maintenance_ext` to the `-R` regex of the Release run. The merges of `pr/16-fixes` with `linux-wsi`, `validation-forwarding`, `device-lost`, `clang-warnings` and `debug-utils` are clean (step 17).

---

### Task 6: Replay `clang-warnings` and `debug-utils`

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branches `clang-warnings` and `debug-utils` hold their commits on top of `petafab`.

**Acceptance criteria:**
- For each branch, `git merge-base --is-ancestor petafab <branch>` exits 0, and the `range-diff` against its `pre-wsi-sync/` tag shows each old commit replayed or dropped with its reason in the bd task notes.
- A Release build of the target `NoGraphicsAPI` from `clang-warnings` prints none of the warnings that its commits fix, and the same build of `petafab` prints them, or the bd task notes say which ones upstream fixed.
- `test_debug_utils` passes in a Debug and a Release build of `debug-utils`.
- `git merge-tree --write-tree --name-only debug-utils validation-forwarding` reports no conflict. If it does, the bd task notes record the conflict for Task 10.

**Files:**
- Modify: `tests/multithreading_test.cpp` (replay of `dce2070` on `clang-warnings`)
- Modify: `tests/texture_upload_tiles_test.cpp` (replay of `dce2070` on `clang-warnings`)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (replay of `debug-utils`)
- Modify: `src/NoGraphicsAPI.cpp` (replay of `debug-utils`. The two `clang-warnings` commits on this file are dropped.)
- Modify: `src/NoGraphicsAPIMetal.mm` (replay of `debug-utils`, not compiled on this host)
- Modify: `tests/CMakeLists.txt` (replay of `debug-utils`)
- Create: `tests/debug_utils_test.cpp` (replay of `debug-utils`. The file is new against `petafab`, and the rebase writes it.)
- Modify: `docs/vulkan-support.md` (replay of `debug-utils`)

No step edits a file by hand. Each path above changes only through a `git rebase` in the worktree of its topic.

**Interfaces:**
- Consumes: branch `petafab` and the tags `pre-wsi-sync/clang-warnings` and `pre-wsi-sync/debug-utils` (source: Task 1 Produces). Branch `validation-forwarding` (source: Task 2 Produces).
- Produces: branches `clang-warnings` and `debug-utils` on `petafab`.

**Assumptions:**
- A1: `debug-utils` enables `VK_EXT_debug_utils` in every build for object names, independently of `debug_utils_available` (source: `CLAUDE.md` row of `debug-utils`).
- A2: `git merge-tree` of the old `linux-wsi` and `debug-utils` was clean on 2026-12-13, so the messenger block of `validation-forwarding` is expected to merge clean too.
  - absorbed: the messenger block merges clean: `src/NoGraphicsAPI.cpp`, `include/NoGraphicsAPI/NoGraphicsAPI.hpp` and `tests/CMakeLists.txt` auto-merge. `docs/vulkan-support.md` conflicts. `8586788` of `debug-utils` and `9258102` of `validation-forwarding` both rewrite the line `` Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available. `` (trial `git merge-tree` of a trial replay of `debug-utils` against `validation-forwarding` `9258102`, 2026-12-13). Step 10 records the conflict for Task 10, as the last acceptance criterion says.
- A3: the worktrees `.worktrees/clang-warnings` and `.worktrees/debug-utils` are clean (source: `git worktree list`, 2026-12-13).

**What the trial replay showed** (detached scratch worktrees, rerere off, 2026-12-13, against `petafab` `ee7545d`):
- `clang-warnings`: `dce2070` replays clean. `dd45bd1` and `fcf16d1` conflict in `src/NoGraphicsAPI.cpp`, and `petafab` already holds the fix of each one. Upstream commit `f45c288` writes the queue mask as `~VkQueueFlags(...)`, and it marks `max_instance_layers` and `has_valid_texture_usage_bits` `[[maybe_unused]]`. Both commits are dropped with `git rebase --skip`. The topic keeps 1 commit.
- A Release build of the target `NoGraphicsAPI` prints 3 warnings at the old base `0e1ef38`, the ones that `dd45bd1` and `fcf16d1` fix, and 0 warnings at `petafab`. The `-Wformat` warnings that `dce2070` fixes sit in two test sources, outside the target `NoGraphicsAPI`. On this host only a Debug build prints them, because an optimized build prints no `-Wformat` warning for these lines. Step 2 therefore also measures a Debug build of the two test targets.
- `debug-utils`: all 4 commits replay clean. `31b1e0a` shows `!` in the range-diff only because its context changed: `petafab` replaced `#if defined(_WIN32)` with `if (presentation)` next to the hunk. No added or removed line of the patch changed. `test_debug_utils` passed in a Debug and a Release build.

This task writes no new assertion, so it has no mutation step. The RED values are the state before each replay: `petafab` is not an ancestor of either branch (step 1), and the base builds print the warnings (step 2).

- [ ] **Step 1: Check the two worktrees and record the old state**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W1=$M/.worktrees/clang-warnings
W2=$M/.worktrees/debug-utils
git -C "$W1" status --porcelain; git -C "$W2" status --porcelain
git -C "$W1" rev-parse --abbrev-ref HEAD; git -C "$W2" rev-parse --abbrev-ref HEAD
git -C "$M" rev-parse 'pre-wsi-sync/clang-warnings^{commit}' clang-warnings 'pre-wsi-sync/debug-utils^{commit}' debug-utils
git -C "$M" merge-base --is-ancestor petafab clang-warnings; echo "cw-ancestor=$?"
git -C "$M" merge-base --is-ancestor petafab debug-utils; echo "du-ancestor=$?"
git -C "$M" rev-list --count petafab..clang-warnings petafab..debug-utils
git -C "$M" rev-list --count petafab..clang-warnings; git -C "$M" rev-list --count petafab..debug-utils
git -C "$M" rev-parse --short petafab
```

Expected: no status lines. `clang-warnings`, then `debug-utils`. Four shas in two equal pairs: `fcf16d1e1748956cd5518789cd76d68aebc4c4d5` twice, then `858678892ce21ed98708bd1dd4d6bc2b9187e90f` twice. `cw-ancestor=1` and `du-ancestor=1` (before; step 5 and step 8 print `0`). The combined count is `7`, then `3` and `4`. Last, `ee7545d`. When a status line prints, a branch sha differs from its tag, or `petafab` is not `ee7545d`, stop and report: the trial of this task ran against that state.

- [ ] **Step 2: Measure the warnings at the old base and at `petafab`**

Run with a 600000 ms Bash timeout:

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
git -C "$M" worktree add -q --detach "$B/old" 0e1ef38
git -C "$M" worktree add -q --detach "$B/base" petafab
cmake -S "$B/old" -B "$B/old-rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/old-rel.cfg" 2>&1 \
  && cmake --build "$B/old-rel" --target NoGraphicsAPI > "$B/old-rel.build" 2>&1; echo "old-rel=$?"
cmake -S "$B/base" -B "$B/base-rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/base-rel.cfg" 2>&1 \
  && cmake --build "$B/base-rel" --target NoGraphicsAPI > "$B/base-rel.build" 2>&1; echo "base-rel=$?"
cmake -S "$B/base" -B "$B/base-dbg" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/base-dbg.cfg" 2>&1 \
  && cmake --build "$B/base-dbg" --target test_multithreading test_texture_upload_tiles > "$B/base-dbg.build" 2>&1; echo "base-dbg=$?"
for l in old-rel base-rel base-dbg; do echo "$l warnings: $(grep -c 'warning:' "$B/$l.build")"; grep -o '[A-Za-z_]*/[A-Za-z_]*\.cpp:[0-9]*:[0-9]*: warning: .*' "$B/$l.build"; done
git -C "$M" worktree remove --force "$B/old"
git -C "$M" worktree remove --force "$B/base"
tmp-rm "$B"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `old-rel=0`, `base-rel=0`, `base-dbg=0`. Then, in any order inside each group:

```
old-rel warnings: 3
src/NoGraphicsAPI.cpp:1777:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]
src/NoGraphicsAPI.cpp:40:18: warning: unused variable 'max_instance_layers' [-Wunused-const-variable]
src/NoGraphicsAPI.cpp:361:6: warning: function 'has_valid_texture_usage_bits' is not needed and will not be emitted [-Wunneeded-internal-declaration]
base-rel warnings: 0
base-dbg warnings: 2
tests/texture_upload_tiles_test.cpp:36:135: warning: format specifies type 'unsigned long long' but the argument has type 'uint64' (aka 'unsigned long') [-Wformat]
tests/multithreading_test.cpp:271:107: warning: format specifies type 'unsigned long long' but the argument has type 'unsigned long' [-Wformat]
```

The first group is what `dd45bd1` and `fcf16d1` fix. `base-rel warnings: 0` says that `petafab` fixed them. The third group is what `dce2070` fixes, and `petafab` still prints it. Step 6 runs the same builds on the replayed `clang-warnings` and expects 0 in each. When `base-rel` prints a warning, or `base-dbg` prints other lines, stop and report: the drop decisions of steps 3 and 4 rest on these values.

- [ ] **Step 3: Rebase `clang-warnings` and drop `dd45bd1`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W1=$M/.worktrees/clang-warnings
cd "$W1"
git rebase petafab > /dev/null 2>&1; echo "rebase=$?"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
git show petafab:src/NoGraphicsAPI.cpp | grep -cF '!(flags & ~VkQueueFlags(VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT | VK_QUEUE_PROTECTED_BIT)))'
git show 0e1ef38:src/NoGraphicsAPI.cpp | grep -cF '!(flags & ~VkQueueFlags(VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT | VK_QUEUE_PROTECTED_BIT)))'
```

Expected: `rebase=1`, `dd45bd1`, `src/NoGraphicsAPI.cpp`, then `1` for `petafab` and `0` for the old base. The rebase stopped on `dd45bd1` with a conflict in the queue mask of `inspect_candidate`. `petafab` writes that mask as `~VkQueueFlags(...)`, which is unsigned, so it covers the commit. Do not resolve the conflict. Drop the commit:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/clang-warnings
GIT_EDITOR=true git rebase --skip > /dev/null 2>&1; echo "skip=$?"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
```

Expected: `skip=1`, `fcf16d1`, `src/NoGraphicsAPI.cpp`. Step 4 handles that stop. rerere is on in this clone, so it may print `Recorded preimage` or `Resolved ... using previous resolution` for this file. Neither matters: the skip drops the commit with whatever rerere wrote. When the rebase stops at another commit or names another file, stop and report.

- [ ] **Step 4: Drop `fcf16d1` and finish the rebase**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/clang-warnings
for r in petafab 0e1ef38; do
    echo "$r: $(git show $r:src/NoGraphicsAPI.cpp | grep -cF '[[maybe_unused]] constexpr uint32 max_instance_layers = 64;') $(git show $r:src/NoGraphicsAPI.cpp | grep -cF '[[maybe_unused]] bool has_valid_texture_usage_bits(TextureUsage usage) noexcept')"
done
GIT_EDITOR=true git rebase --skip 2>&1 | tail -1; echo "skip=${PIPESTATUS[0]}"
git rerere status
git status --porcelain
```

Expected: `petafab: 1 1` and `0e1ef38: 0 0`. `petafab` marks both declarations `[[maybe_unused]]`, which covers `fcf16d1`. The topic's own approach, which moves the constant into the `NDEBUG` block, conflicts with that choice, and the adaptation rule keeps `petafab`'s. Then `Successfully rebased and updated refs/heads/clang-warnings.`, `skip=0`, and no line from `git rerere status` or `git status --porcelain`.

- [ ] **Step 5: Check the replayed `clang-warnings`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab clang-warnings; echo "cw-ancestor=$?"
git -C "$M" rev-list --count petafab..clang-warnings
git -C "$M" range-diff --no-color petafab pre-wsi-sync/clang-warnings clang-warnings
git -C "$M" diff --stat petafab clang-warnings
git -C "$M" rev-parse 'pre-wsi-sync/clang-warnings^{commit}'
```

Expected: `cw-ancestor=0` (step 1 printed `1`). `1` (step 1 printed `3`). The range-diff, with the new sha in place of `<new>`:

```
1:  dce2070 = 1:  <new> fix(tests): match the %llu format to uint64 operands
2:  dd45bd1 < -:  ------- fix(vulkan): keep the transfer-queue mask unsigned
3:  fcf16d1 < -:  ------- fix(vulkan): keep assert-only declarations quiet in Release builds
```

Then `tests/multithreading_test.cpp | 2 +-`, `tests/texture_upload_tiles_test.cpp | 2 +-` and `2 files changed, 2 insertions(+), 2 deletions(-)`. Last, `fcf16d1e1748956cd5518789cd76d68aebc4c4d5`: the tag still holds the old tip. The replayed commit had no conflict, so it keeps its original message (Global Constraints).

- [ ] **Step 6: Build the replayed `clang-warnings` and check its warnings**

Run with a 600000 ms Bash timeout:

```bash
W1=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/clang-warnings
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W1" -B "$B/rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 \
  && cmake --build "$B/rel" --target NoGraphicsAPI > "$B/rel.build" 2>&1; echo "rel=$?"
cmake -S "$W1" -B "$B/dbg" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 \
  && cmake --build "$B/dbg" --target test_multithreading test_texture_upload_tiles > "$B/dbg.build" 2>&1; echo "dbg=$?"
for l in rel dbg; do echo "$l warnings: $(grep -c 'warning:' "$B/$l.build")"; grep -o '[A-Za-z_]*/[A-Za-z_]*\.cpp:[0-9]*:[0-9]*: warning: .*' "$B/$l.build"; done
grep -c 'Building CXX object CMakeFiles/NoGraphicsAPI.dir/src/NoGraphicsAPI.cpp.o' "$B/rel.build"
tmp-rm "$B"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `rel=0`, `dbg=0`, `rel warnings: 0`, `dbg warnings: 0`, no warning line, and `1`: the Release build compiled `src/NoGraphicsAPI.cpp`, so its 0 is a measurement. Step 2 printed `3` for the old base (Release) and `2` for `petafab` (Debug). A warning line here fails the step: report it and keep the branch as it is.

- [ ] **Step 7: Rebase `debug-utils`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W2=$M/.worktrees/debug-utils
cd "$W2"
git rebase petafab 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"
git rerere status
git status --porcelain
```

Expected: one line that ends with `Successfully rebased and updated refs/heads/debug-utils.` (the progress lines `Rebasing (1/4)` to `Rebasing (4/4)` come before it on the same line, joined by carriage returns), `rebase=0`, and no line from `git rerere status` or `git status --porcelain`. When the rebase stops on a conflict, stop and report the commit (`git rev-parse --short REBASE_HEAD`) and the file (`git diff --name-only --diff-filter=U`). The trial of this task replayed all 4 commits with no conflict, so a stop means the tree changed since then.

- [ ] **Step 8: Check the replayed `debug-utils`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab debug-utils; echo "du-ancestor=$?"
git -C "$M" rev-list --count petafab..debug-utils
git -C "$M" range-diff --no-color petafab pre-wsi-sync/debug-utils debug-utils | grep -E '^[0-9]+: '
git -C "$M" range-diff --no-color petafab pre-wsi-sync/debug-utils debug-utils | grep -cE '^    [-+][-+]'
git -C "$M" show debug-utils:src/NoGraphicsAPI.cpp | grep -cF 'const bool debug_utils = has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);'
git -C "$M" show petafab:src/NoGraphicsAPI.cpp | grep -cF 'const bool debug_utils = has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);'
git -C "$M" diff --stat petafab debug-utils | tail -1
git -C "$M" rev-parse 'pre-wsi-sync/debug-utils^{commit}'
```

Expected: `du-ancestor=0` (step 1 printed `1`). `4`. The four range-diff lines, with the new shas in place of `<new>`:

```
1:  31b1e0a ! 1:  <new> feat(vulkan): name heaps, textures, views and pipelines through VK_EXT_debug_utils (nga-col.6)
2:  92321b1 = 2:  <new> feat(vulkan): open and close named command regions through VK_EXT_debug_utils (nga-col.8)
3:  e67251d = 3:  <new> fix(vulkan): assert live handles in set_debug_name (nga-col.6)
4:  8586788 = 4:  <new> docs(vulkan): VK_EXT_debug_utils is on in every build (nga-col.6, nga-col.8)
```

Then `0`: no added or removed line of any patch changed. The `!` of `31b1e0a` is a context change only, because `petafab` replaced `#if defined(_WIN32)` with `if (presentation)` next to the hunk. A count above `0` means that the rebase changed the code of a commit: stop and report the range-diff. Then `1` on `debug-utils` and `0` on `petafab`: the extension is enabled outside `#if !defined(NDEBUG)`, in every build (assumption A1). Then `6 files changed, 372 insertions(+), 2 deletions(-)`. Last, `858678892ce21ed98708bd1dd4d6bc2b9187e90f`: the tag still holds the old tip. All 4 commits replayed with no conflict and keep their original messages.

- [ ] **Step 9: Run `test_debug_utils` in a Debug and a Release build**

Run with a 600000 ms Bash timeout:

```bash
W2=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/debug-utils
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W2" -B "$B/dbg" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 \
  && cmake --build "$B/dbg" --target test_debug_utils > "$B/dbg.build" 2>&1; echo "dbg=$?"
ctest --test-dir "$B/dbg" -R '^test_debug_utils$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|No tests'
cmake -S "$W2" -B "$B/rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 \
  && cmake --build "$B/rel" --target test_debug_utils > "$B/rel.build" 2>&1; echo "rel=$?"
ctest --test-dir "$B/rel" -R '^test_debug_utils$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|No tests'
tmp-rm "$B"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `dbg=0`, a line `test_debug_utils ... Passed` and `100% tests passed, 0 tests failed out of 1`, then `rel=0` and the same two lines for the Release build. On `petafab` the same `ctest` call prints `No tests were found!!!`, because the test exists only on the topic. A `Not Run`, `***Skipped` or `Failed` line fails the step: the test does not skip on this host (trial of 2026-12-13).

- [ ] **Step 10: Check the merge of `debug-utils` and `validation-forwarding`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-tree --write-tree --name-only debug-utils validation-forwarding; echo "mt=$?"
T=$(git -C "$M" merge-tree --write-tree debug-utils validation-forwarding | head -1)
git -C "$M" show "$T:docs/vulkan-support.md" | sed -n '/^<<<<<<< /,/^>>>>>>> /p'
```

Expected, with the tree sha in place of `<tree>`:

```
<tree>
docs/vulkan-support.md

Auto-merging docs/vulkan-support.md
CONFLICT (content): Merge conflict in docs/vulkan-support.md
Auto-merging include/NoGraphicsAPI/NoGraphicsAPI.hpp
Auto-merging src/NoGraphicsAPI.cpp
Auto-merging tests/CMakeLists.txt
mt=1
```

Then the conflict hunk of `docs/vulkan-support.md`, between `<<<<<<< debug-utils` and `>>>>>>> validation-forwarding`: the `debug-utils` side holds the four lines that start `` Every build enables `VK_EXT_debug_utils` when the instance offers it. ``, and the `validation-forwarding` side holds `` Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available. `` and the two lines about `DeviceDesc::validation = false`. The acceptance criterion allows this conflict and asks for a record. Do not resolve it here: Task 10 resolves it on a topic, as the Global Constraints require. When `mt=0`, the record of step 12 says "no conflict" instead. When another file conflicts, stop and report.

- [ ] **Step 11: Give both worktrees a fresh compile database**

`petafab` adds source files (`cmake/NoGraphicsAPILinuxWindow.cmake`, the Linux window sources, `tests/presentation_linux_test.cpp`), so the ignored `build-clangd/` of each worktree names an old file list. Configure it again, as `CLAUDE.md` section "clangd" says. Run with a 600000 ms Bash timeout:

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
L=$(mktemp -d /tmp/nga-wsi-sync.XXXX)
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
for t in clang-warnings debug-utils; do
    cd "$M/.worktrees/$t"
    cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$L/$t.cfg" 2>&1 \
      && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "$t clangd=$?"
    git status --porcelain
done
tmp-rm "$L"
```

Expected: `clang-warnings clangd=0` and `debug-utils clangd=0`, and no status line. When a configure fails, run the block again without its last line, read `$L/<topic>.cfg`, report, and remove `$L` with `tmp-rm`.

- [ ] **Step 12: Record**

No commit: the two rebases rewrote the branches, and every replayed commit keeps its original message. Append to the bd task notes:

- The tips: `git rev-parse clang-warnings debug-utils`.
- The outputs of steps 2, 5, 6, 8, 9 and 10.
- The drops of `clang-warnings`, each with its reason:
  - `dd45bd1` fix(vulkan): keep the transfer-queue mask unsigned. Dropped: `petafab` `ee7545d` (upstream commit `f45c288`) writes the mask as `~VkQueueFlags(VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT | VK_QUEUE_PROTECTED_BIT)`, which is unsigned. The Release build of `petafab` prints no `-Wsign-conversion` warning there, and the old base printed it at `src/NoGraphicsAPI.cpp:1777:28`.
  - `fcf16d1` fix(vulkan): keep assert-only declarations quiet in Release builds. Dropped: `f45c288` marks `max_instance_layers` and `has_valid_texture_usage_bits` `[[maybe_unused]]`. The Release build of `petafab` prints neither `-Wunused-const-variable` nor `-Wunneeded-internal-declaration`, and the old base printed both. The topic's own fix, the constant inside `#if !defined(NDEBUG)`, conflicts with that choice, and the adaptation rule keeps `petafab`'s.
- Which warnings upstream fixed: the three of `dd45bd1` and `fcf16d1` (step 2, `old-rel` against `base-rel`). The two `-Wformat` warnings of `dce2070` sit in `tests/multithreading_test.cpp` and `tests/texture_upload_tiles_test.cpp`, outside the target `NoGraphicsAPI`. Only a Debug build prints them on this host. `petafab` prints them and the replayed topic does not (steps 2 and 6).
- `debug-utils`: all 4 commits replayed with no conflict and no change of code. The Metal part of `31b1e0a` and `92321b1` (`src/NoGraphicsAPIMetal.mm`) replayed clean and was not compiled: this host has no Metal toolchain.
- For Task 10: `git merge-tree --write-tree --name-only debug-utils validation-forwarding` exits 1 with a content conflict in `docs/vulkan-support.md`. `8586788` of `debug-utils` and `9258102` of `validation-forwarding` both rewrite the line `` Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available. `` Quote the hunk of step 10. `src/NoGraphicsAPI.cpp`, `include/NoGraphicsAPI/NoGraphicsAPI.hpp` and `tests/CMakeLists.txt` auto-merge, so the messenger block itself merges clean.

---

### Task 7: Replay `surface-formats`

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branch `surface-formats` holds its commits on top of `petafab`, adapted to the swapchain code of `f45c288`.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab surface-formats` exits 0, and the `range-diff` against `pre-wsi-sync/surface-formats` shows each old commit replayed, adapted or dropped with its reason in the bd task notes.
- The swapchain setup queries the surface formats once, as nga-col.5 requires, on the code path of `LinuxWindow` and of Win32.
- Every test that `pre-wsi-sync/surface-formats` added passes in a Debug build, and a window test that the task adds also passes in a Release build. A test of that topic that needed the callbacks uses upstream's test window, inside `if(TARGET NoGraphicsAPI_linux_window)`, or is dropped with the reason.
- `test_presentation` of upstream passes in a Debug build of the topic under Wayland.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (replay of `d51bf6c` and `347f981`. The stop at `347f981` is resolved in step 3.)
- Modify: `tests/startup_failures_test.cpp` (replay of all three commits. Step 3 adapts the capacity case at the stop of `347f981`.)

No other file changes. `tests/CMakeLists.txt` stays as `petafab` has it: the task adds no window test (see below).

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-wsi-sync/surface-formats` (source: Task 1 Produces).
- Produces: branch `surface-formats` on `petafab`. When the task adds a window test, its CTest name, named by the specifier. Task 10 names it in the gate.

**Assumptions:**
- A1: `f45c288` changed swapchain code that `surface-formats` touches, so the rebase conflicts there (source: spec, "The other topics").
  - absorbed: the rebase stops once, at `347f981`, in the constants block of `src/NoGraphicsAPI.cpp`, and not in `recreate_swapchain`. `f45c288` raised `max_surface_formats` from 64 to 256 with a comment, and `347f981` adds `max_surface_format_queries` below the old line. The format query of `recreate_swapchain` on `petafab` is still the count-then-fill pair of the old base, so `d51bf6c` and `1b8c1b5` replay with no conflict (trial below). The raise to 256 also breaks one test case with no textual conflict: the case "more formats than the wrapper holds reject the surface" asks for 65 formats, which now fit. Step 3 adapts it to `gpu::max_surface_formats + 1` at the stop of `347f981`.
- A2: the worktree `.worktrees/surface-formats` is clean (source: `git worktree list`, 2026-12-13).

**What the trial showed** (detached scratch worktree, rerere off, 2026-12-13, against `petafab` `ee7545d`):
- `git rebase petafab` of `pre-wsi-sync/surface-formats` replays `d51bf6c` and `1b8c1b5` with no conflict and stops at `347f981` with one conflict block in `src/NoGraphicsAPI.cpp`: `petafab`'s `constexpr uint32 max_surface_formats = 256; // Wayland exposes many format and color space pairs.` against the commit's `max_surface_formats = 64;` plus `max_surface_format_queries = 3;`. The resolution keeps `petafab`'s line and adds `max_surface_format_queries` below it (adaptation rule).
- On `petafab` the test stub `test_vkGetPhysicalDeviceSurfaceFormatsKHR` of `d51bf6c` writes 65 entries into the 256-entry array and returns `VK_SUCCESS`, so the capacity case fails: `FAIL: more formats than the wrapper holds reject the surface []`, `1 failures`. The trial measured this at the replayed `d51bf6c` and at the replayed `1b8c1b5`. The adapted case asks for `gpu::max_surface_formats + 1`, as the test already reads `gpu::max_device_extensions`, so it follows the next change of the capacity. Those two replayed commits keep the case at 65 and stay red on it: a commit that the rebase applies with no stop cannot change without an interactive rebase (Repository notes). The message of the adapted commit says so.
- The result: `src/NoGraphicsAPI.cpp` holds one call of `vkGetPhysicalDeviceSurfaceFormatsKHR(`, in `recreate_swapchain`, outside any `#if` (`petafab`: two calls, count then fill). `test_startup_failures` passed in a Debug and a Release build with 0 warnings, and `test_presentation` passed in the Debug build under Wayland. Both mutants of step 6 were `KILLED`. `git merge-tree` of the result was clean against `validation-forwarding`, `linux-wsi`, `device-lost`, `pr/16-fixes`, `clang-warnings` and `debug-utils` as they stood on 2026-12-13.

**nga-col.5 on both paths.** `recreate_swapchain` is the one swapchain setup of the Vulkan backend. `create_device` creates the `VkSurfaceKHR` under `#if defined(_WIN32)` (`vkCreateWin32SurfaceKHR`) or `#elif defined(__linux__)` (`LinuxWindow`), and every later step goes through `recreate_swapchain`, which no `#if` encloses. So the one query covers the `LinuxWindow` path and the Win32 path. The Linux path is compiled and run here. The Win32 path is adapted by reading and is not compiled: this host has no Win32 toolchain. Step 4 checks the call count and the preprocessor nesting.

**No window test.** The topic's only test, `surface_format_failures` in `test_startup_failures`, stubs the format and capabilities queries on a headless device. It never used the callbacks, so it stays where it is. The real `LinuxWindow` swapchain setup is what `test_presentation` runs, and step 5 runs it. A fork window test would repeat that check, which the Global Constraints forbid. So this task produces no window test and no CTest name, `tests/CMakeLists.txt` is unchanged, and Task 10 names no fork window test of Task 7 in the gate.

The rebase runs with `-c rerere.enabled=false`, as in Task 5: the stop is a conflict with the new base, so nothing in the `rr-cache` applies, and step 3 checks the conflict block that it sees. A commit made during a stopped rebase takes the committer as author and date, so step 3 passes `--author` and `--date` of `347f981`.

This task writes one new assertion value, the adapted capacity case. Its RED value is the run with the old value 65, which the first mutant of step 6 restores. The second mutant proves that the query count check of nga-col.5 is live on the replayed code.

Each step sets its own variables, because the shell of one Bash call does not reach the next one. Step 5 writes the path of the scratch build directory to a file in the git dir of the worktree, and later steps read it back.

- [ ] **Step 1: Check the worktree and record the old state**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$M/.worktrees/surface-formats
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$M" rev-parse 'pre-wsi-sync/surface-formats^{commit}' surface-formats
git -C "$M" merge-base --is-ancestor petafab surface-formats; echo "anc=$?"
git -C "$M" rev-list --count 0e1ef38..surface-formats
git -C "$M" rev-parse --short petafab
git -C "$M" show petafab:src/NoGraphicsAPI.cpp | grep -c 'vkGetPhysicalDeviceSurfaceFormatsKHR('
git -C "$M" show petafab:tests/startup_failures_test.cpp | grep -c 'surface_format_failures('
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
```

Expected: no status line, then `surface-formats`. Then `347f9818051afdc9eaa35955598c218c8e8b2101` twice. `anc=1` (before; step 4 prints `0`). `3`. `ee7545d`. `2`: `petafab` counts the surface formats and then fills them (before; step 4 prints `1`). `0`: `petafab` has no surface format test. Last, `wayland=<name>`. When a status line prints, the two shas differ, or `petafab` is not `ee7545d`, stop and report: the trial of this task ran against that state. Without `wayland=`, stop: the Global Constraints require a session with `WAYLAND_DISPLAY`.

- [ ] **Step 2: Start the rebase**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
git -c rerere.enabled=false rebase petafab 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
grep -cE '^(<<<<<<<|>>>>>>>) ' src/NoGraphicsAPI.cpp
git diff --cached --name-only
```

Expected: `Could not apply 347f981... # fix(vulkan): query the surface formats again when the requested pair is absent`, `rebase=1`, `347f981`, `src/NoGraphicsAPI.cpp`, `2` (one conflict block), then `src/NoGraphicsAPI.cpp` and `tests/startup_failures_test.cpp`: the test part of `347f981` applied with no conflict and is staged. `d51bf6c` and `1b8c1b5` replayed before the stop with no conflict. A stop at another commit, another file, or another count means the tree changed since the trial: stop and report, and leave the rebase as it is.

- [ ] **Step 3: Resolve `347f981`, adapt the capacity case, and finish the rebase**

`petafab` raised `max_surface_formats` to 256 and gave it a comment. Keep `petafab`'s line and add `max_surface_format_queries` below it. Then the capacity case: with 256 entries, 65 formats fit, so the case asks for one more format than the wrapper holds. The script checks both sides of the block and the old case line before it writes.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
python3 - <<'EOF'
import re


def resolve(path, ours, theirs, result):
    text = open(path).read()
    blocks = list(re.finditer(r'<<<<<<< [^\n]*\n(.*?)(?:\|\|\|\|\|\|\| [^\n]*\n.*?)?=======\n(.*?)>>>>>>> [^\n]*\n', text, re.S))
    assert len(blocks) == 1, f'{path}: {len(blocks)} conflict blocks, expected 1'
    block = blocks[0]
    assert block.group(1) == ours, f'{path}: unexpected petafab side:\n{block.group(1)}'
    assert block.group(2) == theirs, f'{path}: unexpected commit side:\n{block.group(2)}'
    open(path, 'w').write(text[:block.start()] + result + text[block.end():])
    print(f'resolved {path}')


capacity = 'constexpr uint32 max_surface_formats = 256; // Wayland exposes many format and color space pairs.\n'
queries = 'constexpr uint32 max_surface_format_queries = 3;\n'
resolve('src/NoGraphicsAPI.cpp', capacity, 'constexpr uint32 max_surface_formats = 64;\n' + queries, capacity + queries)

path = 'tests/startup_failures_test.cpp'
text = open(path).read()
old = '        {.counts = {65, 65}, .error = gpu::Error::unsupported, .message = "more formats than the wrapper holds reject the surface"},\n'
new = ('        {.counts = {gpu::max_surface_formats + 1, gpu::max_surface_formats + 1}, .error = gpu::Error::unsupported,\n'
       '            .message = "more formats than the wrapper holds reject the surface"},\n')
assert text.count(old) == 1, f'{path}: {text.count(old)} capacity cases, expected 1'
open(path, 'w').write(text.replace(old, new))
print(f'adapted {path}')
EOF
grep -cE '^(<<<<<<<|>>>>>>>) ' src/NoGraphicsAPI.cpp
grep -cF '{.counts = {65, 65}' tests/startup_failures_test.cpp
grep -cF '{.counts = {gpu::max_surface_formats + 1, gpu::max_surface_formats + 1}' tests/startup_failures_test.cpp
```

Expected: `resolved src/NoGraphicsAPI.cpp` and `adapted tests/startup_failures_test.cpp`, then `0` (step 2: `2`), `0` (before: `1`) and `1` (before: `0`). An `AssertionError` names the part that differs from the trial: stop and report it.

Write the message: the original message plus one paragraph (Global Constraints). `347f981` ends with a `Bead:` trailer and an attribution paragraph, so the new paragraph goes before `Bead: nga-col.13`. Replace `<task bead>` in the command with the id of this task:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
G=$(git rev-parse --absolute-git-dir)
git log -1 --format=%B 347f981 > "$G/nga-wsi-sync-msg"
python3 - "$G/nga-wsi-sync-msg" '<task bead>' <<'EOF'
import sys

path, bead = sys.argv[1], sys.argv[2]
assert bead and '<' not in bead, 'pass the id of this task'
message = open(path).read().rstrip('\n') + '\n'
anchor = '\nBead: nga-col.13\n'
assert message.count(anchor) == 1, 'Bead trailer not found'
paragraph = (f'\nReplayed onto petafab ee7545d ({bead}). Resolved src/NoGraphicsAPI.cpp:\n'
             'upstream f45c288 raises max_surface_formats to 256 for Wayland, so the\n'
             'resolution keeps that line with its comment and adds\n'
             'max_surface_format_queries below it. Adapted\n'
             'tests/startup_failures_test.cpp: the case that overflows the capacity\n'
             'asked for 65 formats, which now fit, so it asks for\n'
             'gpu::max_surface_formats + 1. The two replayed commits before this one\n'
             'still ask for 65, and test_startup_failures fails that case there.\n')
open(path, 'w').write(message.replace(anchor, paragraph + anchor))
EOF
diff <(git log -1 --format=%B 347f981 | head -n 19) <(head -n 19 "$G/nga-wsi-sync-msg"); echo "same=$?"
grep -c '^Replayed onto petafab ee7545d (' "$G/nga-wsi-sync-msg"
tail -n 2 "$G/nga-wsi-sync-msg"
```

Expected: `same=0`: the first 19 lines equal the original message up to the empty line before its trailer. `1` (the original holds `0`). Then the last two lines of the original, `Co-Authored-By: Claude Fable 5.1 <noreply@anthropic.com>` and `Claude-Session: https://claude.ai/code/session_01LDdYKBwovNZdWHgvNYQa1a`. An `AssertionError` that asks for the id means that `<task bead>` was not replaced.

Then append the attribution lines that your session carries to the end of `$G/nga-wsi-sync-msg`, on the lines right below `Claude-Session: https://claude.ai/code/session_01LDdYKBwovNZdWHgvNYQa1a`, in the same paragraph. Then commit and finish:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
G=$(git rev-parse --absolute-git-dir)
git add src/NoGraphicsAPI.cpp tests/startup_failures_test.cpp
git -c rerere.enabled=false commit -q -F "$G/nga-wsi-sync-msg" --author="$(git log -1 --format='%an <%ae>' 347f981)" --date="$(git log -1 --format=%aI 347f981)"; echo "commit=$?"
git log -1 --format='%an|%aI|%s'
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git status --porcelain
rm "$G/nga-wsi-sync-msg"
```

Expected: `commit=0`, `hohounk|2026-10-26T10:53:16+02:00|fix(vulkan): query the surface formats again when the requested pair is absent`, then `Successfully rebased and updated refs/heads/surface-formats.`, `continue=0`, and no status line. The pre-commit hook rejects staged conflict markers: if it does, stop and report.

- [ ] **Step 4: Check the replayed `surface-formats`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab surface-formats; echo "anc=$?"
git -C "$M" rev-list --count petafab..surface-formats
git -C "$M" range-diff --no-color petafab pre-wsi-sync/surface-formats surface-formats | grep -E '^[0-9]+: '
git -C "$M" range-diff --no-color petafab pre-wsi-sync/surface-formats surface-formats | grep -cE '^    [-+][-+]'
git -C "$M" diff --stat petafab surface-formats
git -C "$M" show surface-formats:src/NoGraphicsAPI.cpp | grep -cF 'constexpr uint32 max_surface_formats = 256; // Wayland exposes many format and color space pairs.'
git -C "$M" show surface-formats:src/NoGraphicsAPI.cpp | grep -c 'max_surface_formats = 64;'
git -C "$M" show surface-formats:src/NoGraphicsAPI.cpp | python3 -c '
import re, sys
stack, calls = [], []
for number, line in enumerate(sys.stdin.read().split("\n"), 1):
    stripped = line.lstrip()
    if re.match(r"#\s*(if|ifdef|ifndef)\b", stripped): stack.append(stripped)
    elif re.match(r"#\s*endif\b", stripped): stack.pop()
    if line.startswith("Error recreate_swapchain(Swapchain& swapchain) noexcept") and not line.endswith(";"): start = number
    if "vkGetPhysicalDeviceSurfaceFormatsKHR(" in line: calls.append((number, list(stack)))
print(f"calls={len(calls)}")
for number, open_ifs in calls: print(f"in recreate_swapchain={number > start} open #if={open_ifs}")
'
git -C "$M" rev-parse 'pre-wsi-sync/surface-formats^{commit}'
```

Expected: `anc=0` (step 1 printed `1`). `3`. The three range-diff lines, with the new shas in place of `<new>`:

```
1:  d51bf6c = 1:  <new> fix(vulkan): query the surface formats with one call
2:  1b8c1b5 = 2:  <new> test(vulkan): move the surface format test next to the command failures
3:  347f981 ! 3:  <new> fix(vulkan): query the surface formats again when the requested pair is absent
```

Then `3`: the changed patch lines of `347f981` are the old case line at 65 and the two new lines of the adapted case. The constant line shows as a changed context line and is not counted. A count above `3` means that the rebase changed more code: stop and report the range-diff. Then `src/NoGraphicsAPI.cpp | 36`, `tests/startup_failures_test.cpp | 68` and `2 files changed, 85 insertions(+), 19 deletions(-)`. Then `1` and `0` (the old tag holds `0` and `1`): `petafab`'s capacity stays. Then `calls=1` (step 1 printed `2` for `petafab`) and `in recreate_swapchain=True open #if=[]`: the one query sits in the swapchain setup that the `LinuxWindow` and the Win32 path share. Last, `347f9818051afdc9eaa35955598c218c8e8b2101`: the tag still holds the old tip.

- [ ] **Step 5: Build the replay and run its tests under Wayland**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
echo "$B" > "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/dbg" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_startup_failures test_presentation > "$B/dbg.build" 2>&1; echo build=$?
grep -c 'warning:' "$B/dbg.build"
ctest --test-dir "$B/dbg" -R '^test_(presentation|startup_failures)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|Skipped'
"$B/dbg/tests/test_startup_failures" 2>&1 | grep -E '^FAIL|failures$'; echo "rc=${PIPESTATUS[0]}"
grep -c '^    surface_format_failures(device);' "$W/tests/startup_failures_test.cpp"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, `0` warnings, then two `Passed` lines, `test_presentation` and `test_startup_failures`, and `100% tests passed, 0 tests failed out of 2`. Then `Startup failure returns and cleanup: 0 failures` with no `FAIL:` line, and `rc=0`. Last, `1`: `main` calls the surface format test (step 1 printed `0` for `petafab`). A `***Skipped` or `Failed` line fails the step (Global Constraints): `test_presentation` presents on this machine under Wayland (trial of 2026-12-13). When `build` is not 0 because the target `test_presentation` is unknown, the configure found neither Xlib nor Wayland: read `$B/dbg.cfg` and report.

- [ ] **Step 6: Prove that the adapted case and the query count check can fail**

Run each call in its own Bash call with a 600000 ms timeout. The first mutant puts back the old value 65: it is the RED value of the adaptation of step 3. The second mutant lets the loop query three times when the first list already holds the pair, which nga-col.5 forbids.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures >/dev/null && $B/dbg/tests/test_startup_failures" \
    --expect '^FAIL: more formats than the wrapper holds reject the surface' \
    --edit tests/startup_failures_test.cpp '{.counts = {gpu::max_surface_formats + 1, gpu::max_surface_formats + 1}' '{.counts = {65, 65}'
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures >/dev/null && $B/dbg/tests/test_startup_failures" \
    --expect '^FAIL: the surface format query count matches the case' \
    --edit src/NoGraphicsAPI.cpp 'query < max_surface_format_queries && !format_supported;' 'query < max_surface_format_queries;'
```

Expected: the first line of each call is `KILLED`. The first prints `FAIL: more formats than the wrapper holds reject the surface []`, and the second prints `FAIL: the surface format query count matches the case []` three times, once per case that finds its pair before the last query. `SURVIVED` or `WRONG REASON` is a finding: stop and report. Any exit 2 verdict follows `writing-plans` § Remember: `CONTROL RED` means step 5 did not leave a green build, and `RUNNING` or `JOURNAL EXISTS` says what to do with the lock. After both calls, `git -C "$W" status --porcelain` prints nothing.

- [ ] **Step 7: Run `test_startup_failures` in a Release build**

The gate runs `test_startup_failures` in a Release build, where `assert_vk` is a no-op. Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"); echo "B=$B"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_startup_failures > "$B/rel.build" 2>&1; echo build=$?
grep -c 'warning:' "$B/rel.build"
ctest --test-dir "$B/rel" -R '^test_startup_failures$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|Skipped'
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, `0` warnings, one `Passed` line of `test_startup_failures` and `100% tests passed, 0 tests failed out of 1`.

- [ ] **Step 8: Check the merges with the replayed topics**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
for b in validation-forwarding linux-wsi device-lost pr/16-fixes clang-warnings debug-utils; do
    git -C "$M" merge-base --is-ancestor petafab "$b"; a=$?
    git -C "$M" merge-tree --write-tree --name-only surface-formats "$b" > /dev/null; echo "$b ancestor=$a mt=$?"
done
```

Expected: six lines, each with `ancestor=0 mt=0`: the replay merges clean with each topic that Tasks 2 to 6 replayed. This task adds no CMake registration, so it meets no registration of Tasks 3, 4 and 5. A line with `ancestor=1` names a topic that its own task has not replayed yet: record "not checked" for it, for Task 10. A line with `mt=1`: run `git -C "$M" merge-tree --write-tree --name-only surface-formats <branch>`, record the conflicting files and the hunks for Task 10, and do not resolve them here (Global Constraints).

- [ ] **Step 9: Give the worktree a fresh compile database**

`petafab` adds source files, so the ignored `build-clangd/` of the worktree names an old file list. Configure it again, as `CLAUDE.md` section "clangd" says. Run with a 600000 ms Bash timeout:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
L=$(mktemp -d /tmp/nga-wsi-sync.XXXX)
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$L/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
git status --porcelain
tmp-rm "$L"
```

Expected: `clangd=0` and no status line. When the configure fails, run the block again without its last line, read `$L/clangd.cfg`, report, and remove `$L` with `tmp-rm`.

- [ ] **Step 10: Clean up and record**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
G=$(git -C "$W" rev-parse --absolute-git-dir)
tmp-rm "$(cat "$G/nga-wsi-sync-build")"
rm "$G/nga-wsi-sync-build"
git -C "$W" status --porcelain
git -C "$W" rev-parse surface-formats
```

Expected: no status line, then the new tip. No commit beyond the rebase: the rebase rewrote the branch, and step 3 made the one adapted commit. Append to the bd task notes:

- The tip, and the outputs of steps 4, 5, 6, 7 and 8.
- Each old commit: `d51bf6c` and `1b8c1b5` replayed with no conflict and keep their messages. `347f981` adapted: `src/NoGraphicsAPI.cpp` resolved to keep `petafab`'s `max_surface_formats = 256` with its comment, plus `max_surface_format_queries`; `tests/startup_failures_test.cpp` asks for `gpu::max_surface_formats + 1` formats in the capacity case, because 65 now fit. No commit dropped.
- The replayed `d51bf6c` and `1b8c1b5` still ask for 65 in the capacity case, so `test_startup_failures` fails that one case at those two commits (trial of 2026-12-13, and the first mutant of step 6). The tip is green. A commit that the rebase applies with no stop cannot change without an interactive rebase.
- nga-col.5 on both paths: one `vkGetPhysicalDeviceSurfaceFormatsKHR(` call in `recreate_swapchain`, outside any `#if` (step 4). The `LinuxWindow` path is compiled and runs in `test_presentation` under Wayland (step 5). The Win32 path shares `recreate_swapchain` and was adapted by reading, not compiled: this host has no Win32 toolchain.
- For Task 10: Task 7 adds no window test and no CTest name, because the topic's test never used the callbacks and `test_presentation` already runs the real swapchain setup. The merge-tree results of step 8, with any conflict or "not checked" line.

---

### Task 8: Replay `calibrated-timestamps` and `feature/nga-col.57-fragment-barycentric`

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branch `calibrated-timestamps` holds its commits on top of `petafab`, and `feature/nga-col.57-fragment-barycentric` holds its commits on top of the replayed `calibrated-timestamps`.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab calibrated-timestamps` and `git merge-base --is-ancestor calibrated-timestamps feature/nga-col.57-fragment-barycentric` both exit 0.
- The `range-diff` of each branch against its `pre-wsi-sync/` tag shows each old commit replayed or dropped with its reason in the bd task notes.
- The tests that each topic added pass in a Debug build. The Metal part of `calibrate_timestamps` keeps its definition, adapted by reading, and the bd task notes say that it was not compiled.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (replay of `285e718`, `cf6d7d7`, `b4a2007` and `7c85204`. The stops at `285e718`, `cf6d7d7` and `b4a2007` are resolved in steps 4 to 6.)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (replay, no conflict)
- Modify: `src/NoGraphicsAPIMetal.mm` (replay, no conflict, adapted by reading)
- Modify: `docs/metal-support.md` (replay, no conflict)
- Modify: `docs/vulkan-support.md` (replay, no conflict)
- Modify: `README.md` (replay, no conflict)
- Modify: `tests/api_test.cpp` (replay, no conflict)
- Modify: `tests/CMakeLists.txt` (replay. The stop at `7c85204` is resolved in step 11.)
- Modify: `tests/startup_failures_test.cpp` (replay. The stop at `7c85204` is resolved in step 11.)
- Create: `tests/timestamp_calibration_test.cpp` (through the rebase, unchanged)
- Create: `tests/fragment_barycentric.slang` (through the rebase, unchanged)
- Create: `tests/fragment_barycentric_test.cpp` (through the rebase, unchanged)

No step writes a file of the topics by hand. The helper scripts of step 2 live in the scratch directory, outside both worktrees.

**Interfaces:**
- Consumes: branch `petafab` and the tags `pre-wsi-sync/calibrated-timestamps` and `pre-wsi-sync/feature-nga-col.57-fragment-barycentric` (source: Task 1 Produces).
- Produces: branches `calibrated-timestamps` on `petafab` and `feature/nga-col.57-fragment-barycentric` on `calibrated-timestamps`.

**Assumptions:**
- A1: `feature/nga-col.57-fragment-barycentric` is cut from `calibrated-timestamps`, because both change the size of `enabled_device_extensions` (source: `CLAUDE.md` row of that topic).
- A2: the worktrees `.worktrees/calibrated-timestamps` and `.worktrees/feature/nga-col.57-fragment-barycentric` are clean when the task starts. The second is the worktree of the session that wrote this plan, so check that no session still works in it (`worktree-owners`).
  - absorbed: both worktrees were clean on 2026-12-13, but `worktree-owners` lists the live, idle session `upstream-sync-check` with the second worktree as its cwd. The owner approved the rebase of that branch while the session stays. Step 1 lists the owners, and step 10 checks again that the worktree is clean right before the rebase moves the branch, and stops on any other owner.

A1 holds: `pre-wsi-sync/feature-nga-col.57-fragment-barycentric` is one commit, `7c85204`, on `pre-wsi-sync/calibrated-timestamps`. `calibrated-timestamps` grows `enabled_device_extensions` from 10 to 11 entries and `7c85204` grows it to 12. No other replayed topic changes the list: on 2026-12-13 each of them has the 10 entries of `petafab` (step 16 checks it again).

**What the trial showed** (detached scratch worktrees, rerere off, 2026-12-13, against `petafab` `ee7545d`):
- `git rebase petafab` of `pre-wsi-sync/calibrated-timestamps` stops three times, each time at one conflict block in `create_device` of `src/NoGraphicsAPI.cpp`, and nowhere else. The cause is one upstream change: `f45c288` presents on Linux and removes the `#if defined(_WIN32)` above `if (presentation)` in the extension list. Each topic commit carries that `#if` as context or as a line next to its own line.
  - `285e718`: `petafab`'s side is empty, the commit side is its `selected.calibrated_timestamps_extension` line plus `#if defined(_WIN32)`. The resolution keeps the line and drops the `#if`.
  - `cf6d7d7`: `petafab`'s side is the line of `285e718`, the commit side is its KHR-only `calibrated_timestamps` line plus the `#if`. The resolution takes the KHR-only line and drops the `#if`.
  - `b4a2007`: the commit moves that line up, below the descriptor heap or buffer choice, and that part applies. In the block, `petafab`'s side is the old line and the commit side is the `#if`. The resolution keeps neither.
  - `a663230` and `5600614` (Metal and its docs) replay with no conflict. `petafab` changed `src/NoGraphicsAPIMetal.mm` in one line only, `.storage_root16 = true,` at the end of the caps block.
- The result has the tree `2426e9dc8685bf2eb416e23c2696c8859526cfbe`. The changed patch lines in the range-diff are 0: every difference is a context line. `git diff --stat petafab <result>` is `8 files changed, 191 insertions(+), 1 deletion(-)`, as `git diff --stat 0e1ef38 pre-wsi-sync/calibrated-timestamps` is. The extension list holds 11 entries, 11 pushes and no preprocessor line.
- `git rebase --onto <result> pre-wsi-sync/calibrated-timestamps` of `pre-wsi-sync/feature-nga-col.57-fragment-barycentric` stops once, at `7c85204`, with one block in each of two files. `tests/CMakeLists.txt`: `ee7545d` adds `test_root_storage16` to `descriptor_buffer_tests` where the commit adds `test_fragment_barycentric`; both stay. `tests/startup_failures_test.cpp`: `ee7545d` resets `enabled_uniform_buffer16` in `test_vkCreateDevice` where the commit resets its barycentric state; both stay, the line of upstream first. The result has the tree `a1f199ad90b6f8878b6c091e802ef987766379cd`, and its range-diff shows 4 changed patch lines, all of the `descriptor_buffer_tests` line.
- In Debug builds with the gate flags, under Wayland, 0 warnings: `test_api`, `test_timestamp_calibration` and `test_presentation` passed on the first result. `test_api`, `test_timestamp_calibration`, `test_fragment_barycentric`, `test_fragment_barycentric_descriptor_buffer`, `test_root_storage16_descriptor_buffer`, `test_startup_failures` and `test_presentation` passed on the second. `test_startup_failures` and `test_timestamp_calibration` passed in a Release build of the second. Both mutants of steps 9 and 15 were `KILLED`. `git merge-tree` of each result was clean against `validation-forwarding`, `linux-wsi`, `device-lost`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats` and `imgui-backend` as they stood on 2026-12-13.

**A second `VK_KHR_calibrated_timestamps` on Linux.** With relative present, `petafab` enables `VK_KHR_calibrated_timestamps` in the presentation block, and the topic enables it on its own line too. On the old base only Windows had the presentation block, and the message of `285e718` recorded the repeated name there, with the reading that no valid usage rule of `VkDeviceCreateInfo` forbids it. Linux now has the block as well, and this machine offers `VK_EXT_present_timing`. `test_presentation` passed in the trial, with the validation failure pattern of its CTest registration. The task keeps the line as the topic has it, and the paragraph of step 4 records the new case. It adds no dedup: that would change the topic beyond the replay (Global Constraints).

**The Metal part.** `calibrate_timestamps` of `src/NoGraphicsAPIMetal.mm` and its `.calibrated_timestamps = true,` caps line replay with no conflict. The Metal backend is adapted by reading and not compiled: this host has no Metal toolchain, and the owner has no Mac. Step 7 reads the replayed file: one definition, one `sampleTimestamps` call, and the designators of the Metal caps block in the field order of `DeviceCaps` after `petafab` added `storage_root16`.

The rebases run with `-c rerere.enabled=false`, as in Tasks 5 and 7: each stop is a conflict with the new base, so nothing in the `rr-cache` applies, and nothing is recorded there. A commit made during a stopped rebase takes the committer as author and date, so each stop passes `--author` and `--date` of its original commit.

The task writes no new assertion: it replays tests and code. The two mutants prove that the replayed tests still read the resolved code. The first drops the calibrated extension line that steps 4 to 6 placed, and `test_timestamp_calibration` must stop on its skip line. The second drops the barycentric extension, and the check of `7c85204` in `test_startup_failures` must fail, which proves that the resolved `test_vkCreateDevice` still reads the extension list.

A mutant leaves a stale binary in its build directory: `mutate.sh` restores the source file, but the target is not built again. So each mutant step comes after the last test run of its build directory, and the Release build of step 14 uses a directory of its own.

Each step sets its own variables, because the shell of one Bash call does not reach the next one. Step 2 writes the path of the scratch directory to `.git/nga-wsi-sync-task8` of the main checkout, and later steps read it back.

- [ ] **Step 1: Check the worktrees and record the old state**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
C=$M/.worktrees/calibrated-timestamps
N=$M/.worktrees/feature/nga-col.57-fragment-barycentric
git -C "$C" status --porcelain
git -C "$C" rev-parse --abbrev-ref HEAD
git -C "$N" status --porcelain
git -C "$N" rev-parse --abbrev-ref HEAD
git -C "$M" rev-parse 'pre-wsi-sync/calibrated-timestamps^{commit}' calibrated-timestamps
git -C "$M" rev-parse 'pre-wsi-sync/feature-nga-col.57-fragment-barycentric^{commit}' feature/nga-col.57-fragment-barycentric
git -C "$M" merge-base --is-ancestor petafab calibrated-timestamps; echo "anc=$?"
git -C "$M" rev-list --count 0e1ef38..calibrated-timestamps
git -C "$M" rev-list --count calibrated-timestamps..feature/nga-col.57-fragment-barycentric
git -C "$M" rev-parse --short petafab
test -e "$M/.git/nga-wsi-sync-task8" && echo "LEFTOVER: $(cat "$M/.git/nga-wsi-sync-task8")"
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
worktree-owners --json "$M" | python3 -c '
import json, sys
for tree in json.load(sys.stdin)["worktrees"]:
    name = tree["path"].split("/.worktrees/", 1)[-1]
    if name in ("calibrated-timestamps", "feature/nga-col.57-fragment-barycentric"):
        owners = [owner["kind"] + ":" + str(owner.get("session_title")) + ":" + str(owner.get("description")) for owner in tree["owners"] if owner["state"] == "live"]
        print(name, "dirty=" + str(tree["dirty"]), "owners=" + ",".join(owners))
'
```

Expected: no status line, `calibrated-timestamps`, no status line, `feature/nga-col.57-fragment-barycentric`. Then `b4a2007e14f2f26aaad634cb24cec1a5a9afc2d0` twice and `7c852046953c4d694a2c9d95dd8d23461b3b6006` twice. `anc=1` (before; step 7 prints `0`). `5`, `1`, `ee7545d`. No `LEFTOVER:` line. `wayland=<name>`. Last, two owner lines: `calibrated-timestamps dirty=0 owners=` and `feature/nga-col.57-fragment-barycentric dirty=0 owners=session:upstream-sync-check:None`, or `owners=` when that session has ended. The owner approved the rebase while `upstream-sync-check` stays (A2). Stop and report when a status line prints, a sha differs, `petafab` is not `ee7545d`, a `LEFTOVER:` line prints (an earlier run did not finish: read it before you go on), `wayland=` is missing (Global Constraints), or an owner line names any other live session or subagent, apart from an entry of your own dispatch.

- [ ] **Step 2: Make the scratch directory and write the helper scripts**

`resolve.py` resolves one planned stop: it checks the commit at which the rebase stopped, the set of conflicted files and both sides of each block against the trial, writes the resolution, stages the file and writes the commit message. The message is the original message plus one paragraph, placed before the attribution paragraph of the original when it has one, and the attribution lines of your session go at the end of that paragraph (Global Constraints). `listcheck.py` reads the extension list of `create_device`. `metalcheck.py` reads the Metal part.

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "S=$S"
echo "$S" > "$M/.git/nga-wsi-sync-task8"
cat > "$S/resolve.py" <<'EOF'
#!/usr/bin/env python3
"""Resolve one stop of the Task 8 replay, stage it, and write its commit message.

Usage: python3 resolve.py <commit> <message file> <task bead> <attribution line>...
Run it from the root of the worktree that holds the stopped rebase.
"""
import re
import subprocess
import sys

CAL_SELECTED = ('    if (selected.calibrated_timestamps_extension) enabled_device_extensions[enabled_device_extension_count++] = '
                'selected.calibrated_timestamps_extension;\n')
CAL_KHR = '    if (calibrated_timestamps) enabled_device_extensions[enabled_device_extension_count++] = VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME;\n'
WIN32 = '#if defined(_WIN32)\n'
UNIFORM_RESET = '    enabled_uniform_buffer16 = VK_FALSE;\n'
BARYCENTRIC_RESET = ('    enabled_barycentric = VK_FALSE;\n'
                     '    enabled_geometry_shader = VK_FALSE;\n'
                     '    enabled_barycentric_extension = false;\n'
                     '    for (uint32 index = 0; index < info->enabledExtensionCount; ++index)\n'
                     '        enabled_barycentric_extension |= !strcmp(info->ppEnabledExtensionNames[index], '
                     'VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME);\n')
LIST = '    list(APPEND descriptor_buffer_tests test_texture_views {})\n'

# Each stop: the conflict blocks as (path, petafab side, commit side, result), and the paragraph of the message.
STOPS = {
    '285e718': (
        [('src/NoGraphicsAPI.cpp', '', CAL_SELECTED + WIN32, CAL_SELECTED)],
        'Replayed onto petafab ee7545d ({bead}). Resolved src/NoGraphicsAPI.cpp:\n'
        'upstream f45c288 presents on Linux and removes the #if defined(_WIN32)\n'
        'around the presentation extensions of create_device, so the resolution\n'
        'keeps the calibrated extension line of this commit without that #if.\n'
        'With relative present, petafab enables VK_KHR_calibrated_timestamps on\n'
        'Linux as well now, so the name can appear twice there too.\n'),
    'cf6d7d7': (
        [('src/NoGraphicsAPI.cpp', CAL_SELECTED, CAL_KHR + WIN32, CAL_KHR)],
        'Replayed onto petafab ee7545d ({bead}). Resolved src/NoGraphicsAPI.cpp:\n'
        'upstream f45c288 removes the #if defined(_WIN32) around the presentation\n'
        'extensions of create_device, so the resolution takes the KHR-only\n'
        'extension line of this commit without that #if.\n'),
    'b4a2007': (
        [('src/NoGraphicsAPI.cpp', CAL_KHR, WIN32, '')],
        'Replayed onto petafab ee7545d ({bead}). Resolved src/NoGraphicsAPI.cpp:\n'
        'this commit moves the calibrated extension line up, after the choice\n'
        'between the descriptor heap and the descriptor buffer extension, and\n'
        'upstream f45c288 removes the #if defined(_WIN32) below the old line, so\n'
        'the resolution keeps neither line.\n'),
    '7c85204': (
        [('tests/CMakeLists.txt', LIST.format('test_root_storage16'), LIST.format('test_fragment_barycentric'),
          LIST.format('test_root_storage16 test_fragment_barycentric')),
         ('tests/startup_failures_test.cpp', UNIFORM_RESET, BARYCENTRIC_RESET, UNIFORM_RESET + BARYCENTRIC_RESET)],
        'Replayed onto petafab ee7545d and the replayed calibrated-timestamps\n'
        '({bead}). Resolved tests/CMakeLists.txt: upstream ee7545d adds\n'
        'test_root_storage16 to descriptor_buffer_tests where this commit adds\n'
        'test_fragment_barycentric; both stay. Resolved\n'
        'tests/startup_failures_test.cpp: upstream ee7545d resets\n'
        'enabled_uniform_buffer16 in test_vkCreateDevice where this commit resets\n'
        'the barycentric state; both stay, the line of upstream first.\n'),
}


def git(*args):
    return subprocess.run(('git',) + args, check=True, capture_output=True, text=True).stdout


def resolve(path, ours, theirs, result):
    text = open(path).read()
    blocks = list(re.finditer(r'<<<<<<< [^\n]*\n(.*?)(?:\|\|\|\|\|\|\| [^\n]*\n.*?)?=======\n(.*?)>>>>>>> [^\n]*\n', text, re.S))
    assert len(blocks) == 1, f'{path}: {len(blocks)} conflict blocks, expected 1'
    block = blocks[0]
    assert block.group(1) == ours, f'{path}: unexpected petafab side:\n{block.group(1)}'
    assert block.group(2) == theirs, f'{path}: unexpected commit side:\n{block.group(2)}'
    open(path, 'w').write(text[:block.start()] + result + text[block.end():])
    git('add', path)
    print(f'resolved {path}')


def main():
    commit, message_path, bead, *attribution = sys.argv[1:]
    assert commit in STOPS, f'no stop is planned at {commit}'
    assert bead and '<' not in bead, 'pass the id of this task'
    assert attribution and all(line.startswith(('Co-Authored-By: ', 'Claude-Session: ')) for line in attribution), \
        'pass the attribution lines of your session'
    stopped = git('rev-parse', 'REBASE_HEAD').strip()
    assert stopped.startswith(commit), f'the rebase stopped at {stopped}, expected {commit}'
    blocks, paragraph = STOPS[commit]
    unmerged = sorted(git('diff', '--name-only', '--diff-filter=U').split())
    assert unmerged == sorted(block[0] for block in blocks), f'unmerged files: {unmerged}'
    for path, ours, theirs, result in blocks:
        resolve(path, ours, theirs, result)
    parts = git('log', '-1', '--format=%B', commit).rstrip('\n').split('\n\n')
    added = paragraph.format(bead=bead).rstrip('\n')
    if parts[-1].startswith('Co-Authored-By: '):
        trailer = parts[-1].split('\n')
        parts[-1:] = [added, '\n'.join(trailer + [line for line in attribution if line not in trailer])]
    else:
        parts += [added, '\n'.join(attribution)]
    open(message_path, 'w').write('\n\n'.join(parts) + '\n')
    print(f'message {message_path}')


main()
EOF
cat > "$S/listcheck.py" <<'EOF'
import re
import sys

lines = sys.stdin.read().split('\n')
start = [index for index, line in enumerate(lines) if line.startswith('    const char* enabled_device_extensions[')]
end = [index for index, line in enumerate(lines) if line.startswith('    const VkDeviceCreateInfo device_info{')]
assert len(start) == 1 and len(end) == 1, f'{len(start)} lists, {len(end)} create infos'
body = lines[start[0]:end[0]]
size = int(re.match(r'    const char\* enabled_device_extensions\[([0-9]+)\]\{\};', body[0]).group(1))
pushes = sum(line.count('enabled_device_extensions[enabled_device_extension_count++]') for line in body)
directives = sum(1 for line in body if line.lstrip().startswith('#'))
print(f'size={size} pushes={pushes} directives={directives}')
EOF
cat > "$S/metalcheck.py" <<'EOF'
import re
import subprocess
import sys

ref = sys.argv[1]


def show(path):
    return subprocess.run(['git', 'show', f'{ref}:{path}'], check=True, capture_output=True, text=True).stdout


header = show('include/NoGraphicsAPI/NoGraphicsAPI.hpp')
caps = header[header.index('struct DeviceCaps\n'):]
caps = caps[:caps.index('\n};\n')]
fields = re.findall(r'^    (?!//)[^=\n]*?([a-z0-9_]+) = ', caps, re.M)
metal = show('src/NoGraphicsAPIMetal.mm')
block = metal[metal.index('        device->caps = {\n'):]
block = block[:block.index('\n        };\n')]
used = re.findall(r'^            \.([a-z0-9_]+) = ', block, re.M)
positions = [fields.index(name) for name in used]
print(f'metal caps in DeviceCaps order={positions == sorted(positions)} calibrated after={used[used.index("calibrated_timestamps") - 1]}')
print(f'definitions={len(re.findall(r"^TimestampCalibration calibrate_timestamps[(]Device[*] device[)] noexcept$", metal, re.M))}')
print(f'sampleTimestamps={metal.count("[device->metal sampleTimestamps:&cpu gpuTimestamp:&gpu];")}')
EOF
ls "$S"
cd "$M" && git show petafab:src/NoGraphicsAPI.cpp | python3 "$S/listcheck.py"
cd "$M" && python3 "$S/metalcheck.py" pre-wsi-sync/calibrated-timestamps
```

Expected: `S=/tmp/nga-wsi-sync.<id>`, then `listcheck.py`, `metalcheck.py` and `resolve.py`, one per line. Then `size=10 pushes=10 directives=0` for `petafab`. Then, for the old topic, `metal caps in DeviceCaps order=True calibrated after=timestamp_period_ns`, `definitions=1` and `sampleTimestamps=1`. On `petafab` the same Metal check ends in `ValueError: list.index(x): x not in list`: `petafab` has no calibration.

- [ ] **Step 3: Start the rebase of `calibrated-timestamps`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
if [ -n "$(git status --porcelain)" ]; then echo "DIRTY: stop"; else git -c rerere.enabled=false rebase petafab 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"; fi
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
grep -cE '^(<<<<<<<|>>>>>>>) ' src/NoGraphicsAPI.cpp
```

Expected: `Could not apply 285e718... # feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)`, `rebase=1`, `285e718`, `src/NoGraphicsAPI.cpp` and `2` (one conflict block). A `DIRTY:` line, or a stop at another commit, another file or another count means that the tree changed since the trial: stop and report, and leave the rebase as it is.

- [ ] **Step 4: Resolve `285e718` and continue**

Replace `'<task bead>'` with the id of this task, and `'<Co-Authored-By line>'` and `'<Claude-Session line>'` with the two attribution lines that your session carries, each as one argument. Steps 5, 6 and 11 take the same three values.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
python3 "$S/resolve.py" 285e718 "$S/msg" '<task bead>' '<Co-Authored-By line>' '<Claude-Session line>' || { echo "STOP: resolve.py failed"; exit 1; }
grep -cE '^(<<<<<<<|>>>>>>>) ' src/NoGraphicsAPI.cpp
grep -c '^Replayed onto petafab ee7545d (' "$S/msg"
git -c rerere.enabled=false commit -q -F "$S/msg" --author="$(git log -1 --format='%an <%ae>' 285e718)" --date="$(git log -1 --format=%aI 285e718)"; echo "commit=$?"
git log -1 --format='%an|%aI|%s'
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
```

Expected: `resolved src/NoGraphicsAPI.cpp`, `message /tmp/nga-wsi-sync.<id>/msg`, `0` (step 3: `2`), `1` (the original message holds `0`), `commit=0`, `hohounk|2026-10-26T12:03:21+02:00|feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)`. Then `a663230` and `5600614` replay with no stop, and the rebase stops at the next planned commit: `Could not apply cf6d7d7... # refactor(vulkan): query the time domains once for the selected device, KHR only (nga-col.7)`, `continue=1`, `cf6d7d7` and `src/NoGraphicsAPI.cpp`. An `AssertionError` names the part that differs from the trial, or a placeholder that was not replaced, and `STOP: resolve.py failed` follows it: nothing is committed and the rebase stays stopped. Stop and report it. The pre-commit hook rejects staged conflict markers: if it does, stop and report.

- [ ] **Step 5: Resolve `cf6d7d7` and continue**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
python3 "$S/resolve.py" cf6d7d7 "$S/msg" '<task bead>' '<Co-Authored-By line>' '<Claude-Session line>' || { echo "STOP: resolve.py failed"; exit 1; }
grep -cE '^(<<<<<<<|>>>>>>>) ' src/NoGraphicsAPI.cpp
grep -c '^Replayed onto petafab ee7545d (' "$S/msg"
git -c rerere.enabled=false commit -q -F "$S/msg" --author="$(git log -1 --format='%an <%ae>' cf6d7d7)" --date="$(git log -1 --format=%aI cf6d7d7)"; echo "commit=$?"
git log -1 --format='%an|%aI|%s'
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
```

Expected: `resolved src/NoGraphicsAPI.cpp`, `message /tmp/nga-wsi-sync.<id>/msg`, `0`, `1`, `commit=0`, `hohounk|2026-10-26T12:31:26+02:00|refactor(vulkan): query the time domains once for the selected device, KHR only (nga-col.7)`. Then `Could not apply b4a2007... # refactor(vulkan): place the calibration members away from lines that other topics edit`, `continue=1`, `b4a2007` and `src/NoGraphicsAPI.cpp`. An `AssertionError` or another stop: stop and report.

- [ ] **Step 6: Resolve `b4a2007` and finish the rebase**

`b4a2007` has no attribution paragraph, so `resolve.py` adds the paragraph and then your attribution lines as a last paragraph of their own.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
python3 "$S/resolve.py" b4a2007 "$S/msg" '<task bead>' '<Co-Authored-By line>' '<Claude-Session line>' || { echo "STOP: resolve.py failed"; exit 1; }
grep -cE '^(<<<<<<<|>>>>>>>) ' src/NoGraphicsAPI.cpp
grep -c '^Replayed onto petafab ee7545d (' "$S/msg"
git -c rerere.enabled=false commit -q -F "$S/msg" --author="$(git log -1 --format='%an <%ae>' b4a2007)" --date="$(git log -1 --format=%aI b4a2007)"; echo "commit=$?"
git log -1 --format='%an|%aI|%s'
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git status --porcelain
rm "$S/msg"
```

Expected: `resolved src/NoGraphicsAPI.cpp`, `message /tmp/nga-wsi-sync.<id>/msg`, `0`, `1`, `commit=0`, `hohounk|2026-10-26T14:03:25+02:00|refactor(vulkan): place the calibration members away from lines that other topics edit`, then `Successfully rebased and updated refs/heads/calibrated-timestamps.`, `continue=0`, and no status line.

- [ ] **Step 7: Check the replayed `calibrated-timestamps`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task8")
cd "$M"
git merge-base --is-ancestor petafab calibrated-timestamps; echo "anc=$?"
git rev-list --count petafab..calibrated-timestamps
git range-diff --no-color petafab pre-wsi-sync/calibrated-timestamps calibrated-timestamps | grep -E '^[0-9]+: '
git range-diff --no-color petafab pre-wsi-sync/calibrated-timestamps calibrated-timestamps | grep -cE '^    [-+][-+]'
git rev-parse 'calibrated-timestamps^{tree}'
git diff --stat petafab calibrated-timestamps | tail -1
git diff --stat 0e1ef38 pre-wsi-sync/calibrated-timestamps | tail -1
git log --format=%B petafab..calibrated-timestamps | grep -c '^Replayed onto petafab ee7545d ('
git show calibrated-timestamps:src/NoGraphicsAPI.cpp | python3 "$S/listcheck.py"
git show pre-wsi-sync/calibrated-timestamps:src/NoGraphicsAPI.cpp | python3 "$S/listcheck.py"
git show calibrated-timestamps:src/NoGraphicsAPI.cpp | grep -c 'if (calibrated_timestamps) enabled_device_extensions\[enabled_device_extension_count++\] = VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME;'
python3 "$S/metalcheck.py" calibrated-timestamps
git rev-parse 'pre-wsi-sync/calibrated-timestamps^{commit}'
```

Expected: `anc=0` (step 1 printed `1`). `5`. The five range-diff lines, with the new shas in place of `<new>`:

```
1:  285e718 ! 1:  <new> feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)
2:  a663230 = 2:  <new> feat(metal): pair a GPU tick with the CPU clock through sampleTimestamps (nga-col.7)
3:  5600614 = 3:  <new> docs(api): name no clock behind the Metal CPU timestamp (nga-col.7)
4:  cf6d7d7 ! 4:  <new> refactor(vulkan): query the time domains once for the selected device, KHR only (nga-col.7)
5:  b4a2007 ! 5:  <new> refactor(vulkan): place the calibration members away from lines that other topics edit
```

Then `0`: no patch line of the topic changed, only context lines and the three messages. Then `2426e9dc8685bf2eb416e23c2696c8859526cfbe`, the tree of the trial. Then ` 8 files changed, 191 insertions(+), 1 deletion(-)` twice: the replay adds what the old topic added to its old base. `3` (before: `0`). `size=11 pushes=11 directives=0` for the replay, and `size=11 pushes=11 directives=2` for the old tag: the `#if` and `#endif` that `petafab` removed stay removed. `1`. `metal caps in DeviceCaps order=True calibrated after=timestamp_period_ns`, `definitions=1` and `sampleTimestamps=1`. Last, `b4a2007e14f2f26aaad634cb24cec1a5a9afc2d0`: the tag still holds the old tip. A tree other than the trial's means that a resolution differs: stop and report `git diff 2426e9dc8685bf2eb416e23c2696c8859526cfbe calibrated-timestamps`.

- [ ] **Step 8: Build `calibrated-timestamps` and run its tests under Wayland**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8); echo "S=$S"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$S/cal" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$S/cal.cfg" 2>&1 && echo cfg=ok
cmake --build "$S/cal" --target test_api test_timestamp_calibration test_presentation > "$S/cal.build" 2>&1; echo build=$?
grep -c 'warning:' "$S/cal.build"
ctest --test-dir "$S/cal" -R '^test_(api|timestamp_calibration|presentation)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|Skipped'
"$S/cal/tests/test_timestamp_calibration" 2>&1 | grep -E '^(FAILED|SKIP)|failures$'; echo "rc=${PIPESTATUS[0]}"
```

Expected: `S=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, `0` warnings, three `Passed` lines (`test_presentation`, `test_api`, `test_timestamp_calibration`) and `100% tests passed, 0 tests failed out of 3`. Then `Timestamp calibration: 0 failures` with no `FAILED:` or `SKIP:` line, and `rc=0`. A `***Skipped` or `Failed` line fails the step: this machine offers `VK_KHR_calibrated_timestamps` with both time domains, and `test_presentation` presents under Wayland (trial of 2026-12-13). When `build` is not 0 because the target `test_presentation` is unknown, the configure found neither Xlib nor Wayland: read `$S/cal.cfg` and report.

- [ ] **Step 9: Prove that the resolved extension line turns the calibration on**

Run with a 600000 ms Bash timeout. The mutant disables the calibrated extension line that steps 4 to 6 placed. The device then has no `vkGetCalibratedTimestampsKHR`, `DeviceCaps::calibrated_timestamps` is false, and the test exits 77 on its skip line.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $S/cal --target test_timestamp_calibration >/dev/null && $S/cal/tests/test_timestamp_calibration" \
    --expect '^SKIP: calibrated timestamps are unavailable on this device' \
    --edit src/NoGraphicsAPI.cpp 'if (calibrated_timestamps) enabled_device_extensions' 'if (false) enabled_device_extensions'
git status --porcelain
```

Expected: first line `KILLED`, then `exit 77` and the matched line `SKIP: calibrated timestamps are unavailable on this device.`, and no status line. `SURVIVED` or `WRONG REASON` is a finding: stop and report. Any exit 2 verdict follows `writing-plans` § Remember: `CONTROL RED` means step 8 did not leave a green build, and `RUNNING` or `JOURNAL EXISTS` says what to do with the lock. The binary in `$S/cal` is stale after this call, and no later step runs it.

- [ ] **Step 10: Check the `nga-col.57` worktree again and start its rebase**

The live session `upstream-sync-check` has this worktree as its cwd. The owner approved the rebase. The command checks that the worktree is clean right before the rebase moves the branch, and lists the owners again.

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
cd "$M/.worktrees/feature/nga-col.57-fragment-barycentric"
worktree-owners --json "$M" | python3 -c '
import json, sys
for tree in json.load(sys.stdin)["worktrees"]:
    if tree["path"].split("/.worktrees/", 1)[-1] == "feature/nga-col.57-fragment-barycentric":
        print("owners=" + ",".join(owner["kind"] + ":" + str(owner.get("session_title")) + ":" + str(owner.get("description")) for owner in tree["owners"] if owner["state"] == "live"))
'
git rev-parse HEAD
if [ -n "$(git status --porcelain)" ]; then echo "DIRTY: stop"; else git -c rerere.enabled=false rebase --onto calibrated-timestamps pre-wsi-sync/calibrated-timestamps 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"; fi
git rev-parse --short REBASE_HEAD
git diff --name-only --diff-filter=U
grep -cE '^(<<<<<<<|>>>>>>>) ' tests/CMakeLists.txt tests/startup_failures_test.cpp
```

Expected: `owners=session:upstream-sync-check:None` or `owners=`. Then `7c852046953c4d694a2c9d95dd8d23461b3b6006`. Then `Could not apply 7c85204... # feat(vulkan): require fragment shader barycentrics and geometryShader (nga-col.57)`, `rebase=1`, `7c85204`, the two files `tests/CMakeLists.txt` and `tests/startup_failures_test.cpp`, and `tests/CMakeLists.txt:2` and `tests/startup_failures_test.cpp:2` (one block each). Stop before the rebase and report when the owner line names any other live session or subagent, apart from an entry of your own dispatch, or when the sha differs. A `DIRTY:` line means that someone changed the worktree since step 1: the rebase did not start, so stop and report. Another stop, file or count: stop and report, and leave the rebase as it is.

- [ ] **Step 11: Resolve `7c85204` and finish the rebase**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/feature/nga-col.57-fragment-barycentric
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
python3 "$S/resolve.py" 7c85204 "$S/msg" '<task bead>' '<Co-Authored-By line>' '<Claude-Session line>' || { echo "STOP: resolve.py failed"; exit 1; }
grep -cE '^(<<<<<<<|>>>>>>>) ' tests/CMakeLists.txt tests/startup_failures_test.cpp
grep -c '^Replayed onto petafab ee7545d and the replayed calibrated-timestamps$' "$S/msg"
git -c rerere.enabled=false commit -q -F "$S/msg" --author="$(git log -1 --format='%an <%ae>' 7c85204)" --date="$(git log -1 --format=%aI 7c85204)"; echo "commit=$?"
git log -1 --format='%an|%aI|%s'
GIT_EDITOR=true git -c rerere.enabled=false rebase --continue 2>&1 | tail -1; echo "continue=${PIPESTATUS[0]}"
git status --porcelain
rm "$S/msg"
```

Expected: `resolved tests/CMakeLists.txt`, `resolved tests/startup_failures_test.cpp`, `message /tmp/nga-wsi-sync.<id>/msg`, `tests/CMakeLists.txt:0` and `tests/startup_failures_test.cpp:0` (step 10: `2` each), `1` (the original message holds `0`), `commit=0`, `hohounk|2026-12-13T08:09:17+02:00|feat(vulkan): require fragment shader barycentrics and geometryShader (nga-col.57)`, then `Successfully rebased and updated refs/heads/feature/nga-col.57-fragment-barycentric.`, `continue=0`, and no status line. An `AssertionError`: stop and report it.

- [ ] **Step 12: Check the replayed `feature/nga-col.57-fragment-barycentric`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task8")
cd "$M"
git merge-base --is-ancestor calibrated-timestamps feature/nga-col.57-fragment-barycentric; echo "anc=$?"
git merge-base --is-ancestor petafab feature/nga-col.57-fragment-barycentric; echo "petafab=$?"
git rev-list --count calibrated-timestamps..feature/nga-col.57-fragment-barycentric
git range-diff --no-color pre-wsi-sync/calibrated-timestamps..pre-wsi-sync/feature-nga-col.57-fragment-barycentric calibrated-timestamps..feature/nga-col.57-fragment-barycentric | grep -E '^[0-9]+: '
git range-diff --no-color pre-wsi-sync/calibrated-timestamps..pre-wsi-sync/feature-nga-col.57-fragment-barycentric calibrated-timestamps..feature/nga-col.57-fragment-barycentric | grep -E '^    [-+][-+]'
git rev-parse 'feature/nga-col.57-fragment-barycentric^{tree}'
git diff --stat calibrated-timestamps feature/nga-col.57-fragment-barycentric | tail -1
git diff --stat pre-wsi-sync/calibrated-timestamps pre-wsi-sync/feature-nga-col.57-fragment-barycentric | tail -1
git show feature/nga-col.57-fragment-barycentric:src/NoGraphicsAPI.cpp | python3 "$S/listcheck.py"
git rev-parse 'pre-wsi-sync/feature-nga-col.57-fragment-barycentric^{commit}'
```

Expected: `anc=0` and `petafab=0`. `1`. The range-diff line `1:  7c85204 ! 1:  <new> feat(vulkan): require fragment shader barycentrics and geometryShader (nga-col.57)`. Then the four changed patch lines, all of the `descriptor_buffer_tests` line:

```
    --    list(APPEND descriptor_buffer_tests test_texture_views)
    -+    list(APPEND descriptor_buffer_tests test_texture_views test_fragment_barycentric)
    +-    list(APPEND descriptor_buffer_tests test_texture_views test_root_storage16)
    ++    list(APPEND descriptor_buffer_tests test_texture_views test_root_storage16 test_fragment_barycentric)
```

Then `a1f199ad90b6f8878b6c091e802ef987766379cd`, the tree of the trial. ` 7 files changed, 176 insertions(+), 4 deletions(-)` twice. `size=12 pushes=12 directives=0` (step 7 printed `size=11` for `calibrated-timestamps`). Last, `7c852046953c4d694a2c9d95dd8d23461b3b6006`: the tag still holds the old tip. Another tree: stop and report `git diff a1f199ad90b6f8878b6c091e802ef987766379cd feature/nga-col.57-fragment-barycentric`.

- [ ] **Step 13: Build `feature/nga-col.57-fragment-barycentric` and run the tests of both topics under Wayland**

Run with a 600000 ms Bash timeout. The build holds both topics, so it runs the tests of `calibrated-timestamps` again next to those of `7c85204`, and the descriptor buffer variants that the resolved `tests/CMakeLists.txt` line registers.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/feature/nga-col.57-fragment-barycentric
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8); echo "S=$S"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$S/bary" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$S/bary.cfg" 2>&1 && echo cfg=ok
cmake --build "$S/bary" --target test_api test_timestamp_calibration test_fragment_barycentric test_fragment_barycentric_descriptor_buffer \
    test_root_storage16_descriptor_buffer test_startup_failures test_presentation > "$S/bary.build" 2>&1; echo build=$?
grep -c 'warning:' "$S/bary.build"
ctest --test-dir "$S/bary" -R '^test_(api|timestamp_calibration|fragment_barycentric|fragment_barycentric_descriptor_buffer|root_storage16_descriptor_buffer|startup_failures|presentation)$' \
    --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|Skipped'
"$S/bary/tests/test_startup_failures" 2>&1 | grep -E '^FAIL|failures$'; echo "rc=${PIPESTATUS[0]}"
```

Expected: `S=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, `0` warnings, seven `Passed` lines (`test_presentation`, `test_api`, `test_fragment_barycentric`, `test_timestamp_calibration`, `test_root_storage16_descriptor_buffer`, `test_fragment_barycentric_descriptor_buffer`, `test_startup_failures`) and `100% tests passed, 0 tests failed out of 7`. Then `Startup failure returns and cleanup: 0 failures` with no `FAIL:` line, and `rc=0`. A `***Skipped` or `Failed` line fails the step (Global Constraints). One failure of `test_command_context` is not in this selection. A `test_*_descriptor_buffer` target that is unknown means that the resolution of step 11 lost a name of `descriptor_buffer_tests`: stop and report.

- [ ] **Step 14: Run `test_startup_failures` and `test_timestamp_calibration` in a Release build**

The gate runs `test_startup_failures` in a Release build, where `assert_vk` is a no-op, and `7c85204` adds cases to it. Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/feature/nga-col.57-fragment-barycentric
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8); echo "S=$S"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$S/rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$S/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$S/rel" --target test_startup_failures test_timestamp_calibration > "$S/rel.build" 2>&1; echo build=$?
grep -c 'warning:' "$S/rel.build"
ctest --test-dir "$S/rel" -R '^test_(startup_failures|timestamp_calibration)$' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed|Failed|Skipped'
```

Expected: `S=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=0`, `0` warnings, two `Passed` lines and `100% tests passed, 0 tests failed out of 2`.

- [ ] **Step 15: Prove that the resolved `test_vkCreateDevice` still reads the extension list**

Run with a 600000 ms Bash timeout. The mutant drops the barycentric extension from the device extensions. The stub of `test_vkCreateDevice`, whose reset block step 11 resolved, scans `ppEnabledExtensionNames`, so the check of `7c85204` must fail.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/feature/nga-col.57-fragment-barycentric
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
cd "$W"
bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $S/bary --target test_startup_failures >/dev/null && $S/bary/tests/test_startup_failures" \
    --expect '^FAIL: the device enables fragmentShaderBarycentric, its extension, and geometryShader' \
    --edit src/NoGraphicsAPI.cpp 'enabled_device_extensions[enabled_device_extension_count++] = VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME;' '(void)0;'
git status --porcelain
```

Expected: first line `KILLED`, then `exit 1` and the matched line `FAIL: the device enables fragmentShaderBarycentric, its extension, and geometryShader []`, and no status line. `SURVIVED` or `WRONG REASON` is a finding: stop and report. Any exit 2 verdict follows `writing-plans` § Remember, as in step 9. The binary in `$S/bary` is stale after this call, and no later step runs it.

- [ ] **Step 16: Check the merges with the other replayed topics**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task8")
cd "$M"
for b in validation-forwarding linux-wsi device-lost pr/16-fixes clang-warnings debug-utils surface-formats imgui-backend; do
    git merge-base --is-ancestor petafab "$b"; a=$?
    git merge-tree --write-tree --name-only calibrated-timestamps "$b" > /dev/null; c=$?
    git merge-tree --write-tree --name-only feature/nga-col.57-fragment-barycentric "$b" > /dev/null; n=$?
    echo "$b ancestor=$a calibrated=$c nga-col.57=$n $(git show "$b":src/NoGraphicsAPI.cpp | python3 "$S/listcheck.py")"
done
```

Expected: eight lines, each `<branch> ancestor=0 calibrated=0 nga-col.57=0 size=10 pushes=10 directives=0`. Both replays merge clean with each topic that Tasks 2 to 7 and 9 replayed, and no other topic changes the extension list, so the 12 entries of the merged list stay enough at the `integration` merges of Task 10. A line with `ancestor=1` names a topic that its own task has not replayed yet: record "not checked" for it, for Task 10. A line with `1` in a merge column: run `git merge-tree --write-tree --name-only <replayed branch> <branch>`, record the conflicting files and the hunks for Task 10, and do not resolve them here (Global Constraints). A line with another `size` or `pushes` value: record it for Task 10, because the array of the merged result must hold every push of both topics.

- [ ] **Step 17: Give both worktrees a fresh compile database**

`.worktrees/calibrated-timestamps` has no compile database, and the `build-clangd/` of the `nga-col.57` worktree names the file list of the old base. Configure both, as `CLAUDE.md` section "clangd" says. Run with a 600000 ms Bash timeout:

```bash
S=$(cat /home/hoho/katsepolygon/forks/NoGraphicsAPI/.git/nga-wsi-sync-task8)
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
for w in calibrated-timestamps feature/nga-col.57-fragment-barycentric; do
    cd "/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/$w"
    cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$S/clangd.cfg" 2>&1 \
      && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "$w clangd=$?"
    git status --porcelain
done
```

Expected: `calibrated-timestamps clangd=0` and `feature/nga-col.57-fragment-barycentric clangd=0`, and no status line. When a configure fails, read `$S/clangd.cfg`, which holds the log of the last configure, and report.

- [ ] **Step 18: Clean up and record**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
tmp-rm "$(cat "$M/.git/nga-wsi-sync-task8")"
rm "$M/.git/nga-wsi-sync-task8"
git -C "$M/.worktrees/calibrated-timestamps" status --porcelain
git -C "$M/.worktrees/feature/nga-col.57-fragment-barycentric" status --porcelain
git -C "$M" rev-parse calibrated-timestamps feature/nga-col.57-fragment-barycentric
git -C "$M" rerere status
```

Expected: no status line, then the two new tips, and no `rerere` line. No commit beyond the rebases: they rewrote the branches, and steps 4 to 6 and 11 made the four adapted commits. Append to the bd task notes:

- The two tips, and the outputs of steps 7, 8, 9, 12, 13, 14, 15 and 16.
- Each old commit of `calibrated-timestamps`: `a663230` and `5600614` replayed with no conflict and keep their messages. `285e718`, `cf6d7d7` and `b4a2007` adapted in `src/NoGraphicsAPI.cpp`, each because `petafab` `f45c288` removed the `#if defined(_WIN32)` above `if (presentation)` in the extension list of `create_device`: `285e718` and `cf6d7d7` keep their extension line without the `#if`, and `b4a2007` keeps neither line of the block. No commit dropped.
- `7c85204` of `feature/nga-col.57-fragment-barycentric` adapted: `tests/CMakeLists.txt` keeps `test_root_storage16` of `ee7545d` next to `test_fragment_barycentric`, and `tests/startup_failures_test.cpp` keeps the `enabled_uniform_buffer16` reset of `ee7545d` before the barycentric resets. No commit dropped.
- The Metal part: `calibrate_timestamps` and `.calibrated_timestamps = true,` of `src/NoGraphicsAPIMetal.mm` replayed with no conflict. They were adapted by reading and not compiled: this host has no Metal toolchain, and the owner has no Mac. Step 7 read one definition, one `sampleTimestamps` call, and the Metal caps designators in the field order of `DeviceCaps`.
- `VK_KHR_calibrated_timestamps` can now appear twice in the device extensions on Linux too, with relative present. The message of the replayed `285e718` records it. `test_presentation` passed with its validation failure pattern (step 8).
- For Task 10: Task 8 adds no window test and no CTest name. The merge-tree and list results of step 16, with any conflict or "not checked" line.

---

### Task 9: Replay `imgui-backend` and fold `presentation-imgui` into it

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** The branch `imgui-backend` holds its commits on top of `petafab`, plus the SDL3 ImGui example of `presentation-imgui`, which now fills a `LinuxWindow` from SDL3 window properties and has no validation counter.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab imgui-backend` exits 0. The `range-diff` against `pre-wsi-sync/imgui-backend` and the replay of the own commits of `pre-wsi-sync/presentation-imgui` show each old commit replayed, adapted or dropped with its reason in the bd task notes.
- The example fills one `LinuxWindow` from `SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER`, `SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER`, `SDL_PROP_WINDOW_X11_DISPLAY_POINTER` and `SDL_PROP_WINDOW_X11_WINDOW_NUMBER`, passes its address in `DeviceDesc::window`, keeps it alive until after `destroy_device`, and writes `extent` from `SDL_GetWindowSizeInPixels` before each `acquire`.
- The example has no count of `NoGraphicsAPI validation:` messages and no exit status that depends on one. Nothing in it uses `create_surface`, `SDL_Vulkan_CreateSurface`, `instance_extensions` or `drawable_extent`.
- The examples build with `NOGRAPHICSAPI_BUILD_EXAMPLES=ON` and `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON` prints no `FAILED:` line, and the tests of `imgui-backend` pass in a Debug build.
- The owner runs the example on KDE Wayland, resizes it by hand and with `SDL_SetWindowSize(900, 600)`, and confirms that the swapchain follows the window size and the image does not stretch. The bd task notes record the answer.
- `2026-10-28-imgui-backend.md` on branch `plans` no longer names the merge of `linux-wsi` and `imgui-backend`, `create_surface`, `SDL_Vulkan_CreateSurface` or the other callbacks as the APIs of the example. Its assumption A3 names no `linux-wsi` forwarding. The edit is one commit on `plans`.

**Files:**
- Modify: `CMakeLists.txt`, `README.md`, `docs/slang.md`, `include/NoGraphicsAPI/NoGraphicsAPI.hpp`, `tests/CMakeLists.txt`, `tests/api_test.cpp`, `tools/check_root_layouts.py`, `utility/CMakeLists.txt` (replay of the 31 `imgui-backend` commits, no conflict)
- Create: `cmake/NoGraphicsAPI_imgui.cmake`, `cmake/NoGraphicsAPI_slang_flags.cmake`, `docs/imgui.md`, `examples/NoGraphicsAPI_slang_flags.txt`, `tests/golden/imgui_backend.rgba`, `tests/imgui_backend_test.cpp`, `tools/write_imgui_spirv.py`, `tools/write_imgui_spirv_test.py`, `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`, `utility/src/imgui_impl_nographicsapi.cpp`, `utility/src/imgui_impl_nographicsapi.slang`, `utility/src/imgui_impl_nographicsapi_shared.h`, `utility/src/imgui_impl_nographicsapi_spirv.h` (same replay)
- Modify: `examples/CMakeLists.txt` (replay of `b0cd1f0` and `1e2fdd0`, then the Linux condition of step 6)
- Create: `examples/imgui/CMakeLists.txt` (replay of `b0cd1f0`. No change after it: it finds SDL3 itself.)
- Create: `examples/imgui/imgui_example.cpp` (replay of the five commits of `presentation-imgui`, then rewritten in step 6 and extended in step 9)
- Modify: `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans/2026-10-28-imgui-backend.md` (step 13, one commit on `plans`)

**Interfaces:**
- Consumes: `LinuxWindow` and `DeviceDesc::window` (source: existing on `petafab`). The SDL3 properties named above and `SDL_GetWindowSizeInPixels` (source: `/usr/include/SDL3/SDL_video.h`). The own commits of `pre-wsi-sync/presentation-imgui` (source: Task 1 Produces).
- Produces: branch `imgui-backend` on `petafab`, which also holds the SDL3 ImGui example. The example is the reference code for the torus-engine migration bead of the section "Finish".

**Assumptions:**
- A1: the example today creates its surface with `SDL_Vulkan_CreateSurface` through `create_surface` and counts validation messages through the error callback (source: `examples/imgui/imgui_example.cpp` on `integration`, lines 22 and 29-69, read 2026-12-13).
- A2: the example CMake finds SDL3 itself and does not depend on the SDL3 adapter that `903f80d` removed (source: spec, "The other topics").
- A3: the worktree `.worktrees/imgui-backend` is clean (source: `git worktree list`, 2026-12-13).

**What the trial showed** (detached scratch worktree, rerere off, 2026-12-13, against `petafab` `ee7545d`):
- `git rebase petafab` of `pre-wsi-sync/imgui-backend` replays all 31 commits with no stop. The `range-diff` shows 30 commits `=` and one `!`: `c9af529`, whose patch is unchanged and whose context in `tests/CMakeLists.txt` now holds `petafab`'s `if(TARGET NoGraphicsAPI_linux_window)` block. No commit is dropped.
- `git cherry-pick 264ca38..pre-wsi-sync/presentation-imgui` replays the five own commits of `presentation-imgui` (`b0cd1f0`, `013a7fc`, `e1f4751`, `1e2fdd0`, `fc31545`) with no stop, each `=` in its `range-diff`. The merge `264ca38` and the `linux-wsi` commits behind it stay out.
- After the fold, `example_imgui` does not compile: five errors `field designator '<name>' does not refer to any field in type 'const DeviceDesc'`, for `instance_extensions`, `instance_extension_count`, `create_surface`, `drawable_extent` and `wsi_user`. That is the RED of this task. The rewrite of step 6 compiles with 0 warnings. It ran 5 seconds on Wayland (286 frames) and 5 seconds under X11 (284 frames), each with exit 0 and an empty stderr, with the validation layer on (no `CMAKE_BUILD_TYPE`, so no `NDEBUG`).
- The examples build with the backend ON has no `FAILED:` line and builds `example_triangle`, `example_cube`, `example_deferred_renderer` and `example_imgui`. The Debug run of the 16 tests of the topic passed, with `test_imgui_spirv_embedded` skipped by its own version check (`skip: the header records slangc 2026.18.3, this host has 2026.22.1`). The topic header was written with slangc 2026.18.3, so the same skip happens on `pre-wsi-sync/imgui-backend` on this host: it is inherited and not a finding.
- `git merge-tree` of the result was clean against `validation-forwarding`, `linux-wsi`, `device-lost`, `pr/16-fixes`, `clang-warnings`, `debug-utils` and `surface-formats` as they stood on 2026-12-13. `calibrated-timestamps` and `feature/nga-col.57-fragment-barycentric` were not replayed yet.

**The example on `LinuxWindow`.** The example fills one `gpu::LinuxWindow` named `native` in `main` from the four SDL3 window properties, in the order of the SDL3 adapter that upstream `903f80d` removed: the Wayland surface first, and the X11 display and window when SDL3 runs on X11. It passes `&native` in `DeviceDesc::window`. The device keeps that pointer and reads `extent` at each `acquire`, so `native` is not a copy, lives in `main`, and outlives `destroy_device`. The frame loop writes `native.extent` from `SDL_GetWindowSizeInPixels` before each `acquire`. On Linux, `acquire` of `petafab` compares that extent with the extent of the swapchain and recreates the swapchain when they differ, so the `get_drawable_extent` call that `013a7fc` added to force a recreation goes away. The zero-size skip now reads the SDL3 size that the loop already has.

The example keeps an error callback that prints each diagnostic, and skips a message that starts with `NoGraphicsAPI validation:`. Without `validation-forwarding` no such message reaches the callback. On `integration`, `validation-forwarding` forwards each validation message that the device has already printed to stderr, so the skip prints it once. There is no count and no exit status that depends on one: the exit status is 0 when ImGui initialized.

`LinuxWindow` exists only under `__linux__`, so `examples/CMakeLists.txt` adds the example on Linux only, with the same `CMAKE_SYSTEM_NAME STREQUAL "Linux"` test that upstream uses there for its Linux window. `examples/imgui/CMakeLists.txt` stays as `b0cd1f0` wrote it: it finds SDL3 itself with `find_package(SDL3 REQUIRED CONFIG)`.

**The size window for the owner check.** The owner check resizes the window with `SDL_SetWindowSize(900, 600)`, and the example had no way to call it. Step 9 adds a small ImGui window "Window size" that shows the window size and the swapchain size in pixels, and a button that calls `SDL_SetWindowSize(window, 900, 600)`. It is its own commit, so a reviewer can reject it apart from the adaptation.

**Commits.** The rebase and the cherry-pick keep the original messages (Global Constraints). The five replayed commits of `presentation-imgui` still use the retired callbacks, so `example_imgui` builds only from the adaptation commit of step 8 on. The message of that commit says so. The test builds are not affected: no test compiles the example.

This task writes no test and no assertion, so it has no mutation step. Its RED is the failed compile of step 5 and the counts that step 5 prints before the rewrite. Its GREEN is the build, the counts and the two runs of step 7.

Each step sets its own variables, because the shell of one Bash call does not reach the next one. Step 5 writes the path of the scratch build directory to a file in the git dir of the worktree, and later steps read it back.

- [ ] **Step 1: Check the worktree and record the old state**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$M/.worktrees/imgui-backend
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$M" rev-parse 'pre-wsi-sync/imgui-backend^{commit}' imgui-backend 'pre-wsi-sync/presentation-imgui^{commit}'
git -C "$M" rev-parse --short petafab
git -C "$M" merge-base --is-ancestor petafab imgui-backend; echo "anc=$?"
git -C "$M" rev-list --count petafab..imgui-backend
git -C "$M" rev-list --reverse 264ca387934bf1e28a01b2877f864cee543b4ee9..pre-wsi-sync/presentation-imgui
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
test -n "$DISPLAY" && echo "x11=$DISPLAY"
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
```

Expected: no status line, then `imgui-backend`. Then `68d6baf0248312118e4d44e05fabf8a38b149710` twice and `fc315451f36a6c8ed21f6880e165a3c5625de8ab`. `ee7545d`. `anc=1` (before; step 3 prints `0`). `31`. The five shas, oldest first:

```
b0cd1f002ca7d13bad8fcac7ca05dc463d59c6bc
013a7fcb8f6da37535366320f36cb39da2bd4874
e1f4751dcff3c1e1852aae74baf4e049ec9d9186
1e2fdd06328034f03d3ad32878572761005a2a91
fc315451f36a6c8ed21f6880e165a3c5625de8ab
```

Then `wayland=<name>`, `x11=<display>` and `b916186e66aa3c02b72c6ca17455516512ed8049`. When a status line prints, the first two shas differ, `petafab` is not `ee7545d`, or the list of five differs, stop and report: the trial of this task ran against that state. Without `wayland=` or `x11=`, stop: step 7 runs the example on both.

- [ ] **Step 2: Rebase `imgui-backend` onto `petafab`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
git -c rerere.enabled=false rebase petafab 2>&1 | tail -1; echo "rebase=${PIPESTATUS[0]}"
git status --porcelain
git rev-list --count petafab..HEAD
```

Expected: one line that ends with `Successfully rebased and updated refs/heads/imgui-backend.` (the progress lines `Rebasing (1/31)` and on come before it on the same line, joined by carriage returns), `rebase=0`, no status line, and `31`. The trial replayed every commit with no stop. When the rebase stops, run `git rebase --abort`, then stop and report the commit and the files of the stop: the tree changed since the trial.

- [ ] **Step 3: Check the replayed commits**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" merge-base --is-ancestor petafab imgui-backend; echo "anc=$?"
git -C "$M" range-diff --no-color petafab pre-wsi-sync/imgui-backend imgui-backend | grep -E '^ *[0-9-]+: ' | awk '{print $3}' | sort | uniq -c
git -C "$M" range-diff --no-color petafab pre-wsi-sync/imgui-backend imgui-backend | grep -E '^ *[0-9-]+: ' | grep -v ' = '
git -C "$M" range-diff --no-color petafab pre-wsi-sync/imgui-backend imgui-backend | grep -cE '^    [-+][-+]'
git -C "$M" diff --stat petafab imgui-backend | tail -1
```

Expected: `anc=0` (step 1 printed `1`). Then `1 !` and `30 =`. Then the one line, with the new sha in place of `<new>`:

```
29:  c9af529 ! 29:  <new> build(imgui): read the Slang flag file in cmake/NoGraphicsAPI_slang_flags.cmake (nga-col.43.9)
```

Then `0`: no added or removed line of any patch changed. The `!` of `c9af529` is a context line of `tests/CMakeLists.txt`, where `petafab` has `if(TARGET NoGraphicsAPI_linux_window)`. Last, `22 files changed, 2111 insertions(+), 7 deletions(-)`. Another `!` line, or a count above `0`, means that the replay changed code: stop and report the range-diff.

- [ ] **Step 4: Fold the own commits of `presentation-imgui` into the topic**

`264ca38` is the merge of `imgui-backend` into `presentation-imgui`. The range after it holds the five own commits and nothing of `linux-wsi`.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
git -c rerere.enabled=false cherry-pick 264ca387934bf1e28a01b2877f864cee543b4ee9..fc315451f36a6c8ed21f6880e165a3c5625de8ab > /dev/null 2>&1; echo "pick=$?"
git status --porcelain
git rev-list --count petafab..HEAD
git range-diff --no-color 264ca387934bf1e28a01b2877f864cee543b4ee9..fc315451f36a6c8ed21f6880e165a3c5625de8ab HEAD~5..HEAD | grep -E '^ *[0-9-]+: '
git diff --stat HEAD~5 HEAD
```

Expected: `pick=0`, no status line, `36`. Then five lines, with the new shas in place of `<new>`:

```
1:  b0cd1f0 = 1:  <new> feat(imgui): show the ImGui demo window in an SDL3 example (nga-col.16)
2:  013a7fc = 2:  <new> fix(imgui): recreate the example swapchain after a window resize (nga-col.16)
3:  e1f4751 = 3:  <new> refactor(imgui): create the example frame resources in loops (nga-col.16)
4:  1e2fdd0 = 4:  <new> refactor(imgui): place the example subdirectory away from lines that other topics edit (nga-col.16)
5:  fc31545 = 5:  <new> fix(imgui): pass the device root alignment in the SDL3 example (nga-col.43.12)
```

Then `examples/CMakeLists.txt | 3 +`, `examples/imgui/CMakeLists.txt | 12 +++`, `examples/imgui/imgui_example.cpp | 160 +++...` and `3 files changed, 175 insertions(+)`. When `pick` is not 0, run `git cherry-pick --abort`, then stop and report the output of `git status`: the trial picked all five with no stop.

- [ ] **Step 5: See the example fail to compile on `petafab`**

Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=$(mktemp -d /tmp/nga-wsi-sync.XXXX); echo "B=$B"
echo "$B" > "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build"
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/ex" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/ex.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/ex" --target example_imgui > "$B/ex.red" 2>&1; echo "build=$?"
grep '^FAILED:' "$B/ex.red"
grep -oE "error: field designator '[a-z_]+' does not refer to any field in type 'const DeviceDesc'" "$B/ex.red"
grep -cE 'create_surface|SDL_Vulkan_CreateSurface|instance_extensions|drawable_extent|validation_messages' "$W/examples/imgui/imgui_example.cpp"
grep -cE 'SDL_PROP_WINDOW_(WAYLAND_DISPLAY|WAYLAND_SURFACE|X11_DISPLAY)_POINTER|SDL_PROP_WINDOW_X11_WINDOW_NUMBER' "$W/examples/imgui/imgui_example.cpp"
grep -cF 'if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND AND CMAKE_SYSTEM_NAME STREQUAL "Linux")' "$W/examples/CMakeLists.txt"
```

Expected: `B=/tmp/nga-wsi-sync.<id>`, `cfg=ok`, `build=1`, one line `FAILED: [code=1] examples/imgui/CMakeFiles/example_imgui.dir/imgui_example.cpp.o`, then five errors in this order: `instance_extensions`, `instance_extension_count`, `create_surface`, `drawable_extent`, `wsi_user`. Then the RED counts: `12` (step 7: `0`), `0` (step 7: `4`) and `0` (step 7: `1`). When `cfg=ok` is missing, read `$B/ex.cfg` and report: the configure needs SDL3 with its CMake package, and Xlib or Wayland.

- [ ] **Step 6: Fill a `LinuxWindow` from the SDL3 window**

Replace the whole content of `examples/imgui/imgui_example.cpp` in the worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend` with:

```cpp
#include <NoGraphicsAPIUtility/imgui_impl_nographicsapi.h>
#include <imgui_impl_sdl3.h>

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>

namespace
{

constexpr gpu::Format swapchain_format = gpu::Format::bgra8_srgb;
constexpr uint32 frames_in_flight = 2;
constexpr uint64 bump_bytes = 16ull << 20; // The vertices, indices and roots of one frame, and a new font atlas.

// A device that forwards validation messages to this callback has printed them to stderr already.
void report_error(const char* message, bool) noexcept
{
    if (strncmp(message, "NoGraphicsAPI validation:", 25) != 0) fprintf(stderr, "%s\n", message);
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
    if (!window)
    {
        fprintf(stderr, "SDL window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // The device keeps this pointer and reads extent at each acquire, so native outlives the device.
    const SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    gpu::LinuxWindow native{
        .display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr),
        .wayland_surface = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr),
    };
    if (!native.wayland_surface)
    {
        native = {
            .display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr),
            .x11_window = static_cast<unsigned long>(SDL_GetNumberProperty(properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0)),
        };
    }
    if (!native.display || (!native.wayland_surface && !native.x11_window))
    {
        fprintf(stderr, "The SDL video driver %s has no Wayland or X11 window\n", SDL_GetCurrentVideoDriver());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    gpu::set_error_callback(report_error);
    gpu::Device* device = gpu::create_device({
        .window = &native,
        .swapchain_format = swapchain_format,
    }).device;
    if (!device)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    printf("Using %s\n", gpu::get_device_caps(device).device_name);

    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    gpu::CommandPool* pools[frames_in_flight] = {};
    gpu::GpuHeap staging[frames_in_flight] = {};
    for (uint32 index = 0; index < frames_in_flight; ++index)
    {
        pools[index] = gpu::create_command_pool(device);
        staging[index] = gpu::create_gpu_heap(device, bump_bytes);
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui_ImplSDL3_InitForVulkan(window);
    const ImGui_ImplNoGraphicsAPI_InitInfo init_info{.device = device, .colorFormat = swapchain_format, .framesInFlight = frames_in_flight};
    const bool initialized = ImGui_ImplNoGraphicsAPI_Init(&init_info);

    // frame counts the submitted frames. Frame value v uses pools[(v - 1) % frames_in_flight] and staging[(v - 1) % frames_in_flight].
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
        int width = 0;
        int height = 0;
        SDL_GetWindowSizeInPixels(window, &width, &height);
        native.extent = {.x = uint32(width), .y = uint32(height)};
        if (!width || !height || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
        {
            SDL_Delay(10);
            continue;
        }

        const uint32 slot = uint32(frame % frames_in_flight);
        if (frame >= frames_in_flight) gpu::wait_timeline({.semaphore = timeline, .value = frame + 1 - frames_in_flight});
        gpu::reset_command_pool(pools[slot]);
        gpu::BumpAllocator bump(staging[slot].range, gpu::get_device_caps(device).root_alignment);
        gpu::CommandBuffer* commands = gpu::begin_commands(pools[slot]);
        const gpu::SwapchainFrame swapchain = gpu::acquire(commands);
        if (!swapchain.render_view) continue;

        ImGui_ImplNoGraphicsAPI_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGui::ShowDemoWindow();
        ImGui::Render();
        ImDrawData* draw_data = ImGui::GetDrawData();

        ImGui_ImplNoGraphicsAPI_UpdateTextures(draw_data, commands, bump);
        gpu::begin_render_pass(commands, {
            .colors = {{.render_view = swapchain.render_view, .load = gpu::LoadOp::clear, .clear = {.x = 0.05f, .y = 0.05f, .z = 0.05f}}},
        });
        ImGui_ImplNoGraphicsAPI_RenderDrawData(draw_data, commands, bump);
        gpu::end_render_pass(commands);
        gpu::end_commands(commands);
        ++frame;
        gpu::submit_and_present(device, {.commands = {&commands, 1}, .completion = {.semaphore = timeline, .value = frame}});
    }

    gpu::wait_idle(device);
    if (initialized) ImGui_ImplNoGraphicsAPI_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    for (uint32 index = 0; index < frames_in_flight; ++index)
    {
        gpu::destroy_gpu_heap(staging[index]);
        gpu::destroy_command_pool(pools[index]);
    }
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(device);
    SDL_DestroyWindow(window);
    SDL_Quit();

    printf("%u frames\n", uint32(frame));
    return initialized ? 0 : 1;
}
```

Then add the example on Linux only:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
python3 - <<'EOF'
path = 'examples/CMakeLists.txt'
text = open(path).read()
old = 'if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)\n    add_subdirectory(imgui)\nendif()\n'
new = 'if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND AND CMAKE_SYSTEM_NAME STREQUAL "Linux")\n    add_subdirectory(imgui)\nendif()\n'
assert text.count(old) == 1, f'{path}: {text.count(old)} imgui blocks, expected 1'
open(path, 'w').write(text.replace(old, new))
print(f'edited {path}')
EOF
git status --porcelain
```

Expected: `edited examples/CMakeLists.txt`, then ` M examples/CMakeLists.txt` and ` M examples/imgui/imgui_example.cpp`. An `AssertionError` means that the block that `1e2fdd0` placed differs from the trial: stop and report.

- [ ] **Step 7: Build the example and run it on Wayland and X11**

The window opens on the owner's desktop for 5 seconds, twice. Run with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake --build "$B/ex" --target example_imgui > "$B/ex.green" 2>&1; echo "build=$?"
grep -c 'warning:' "$B/ex.green"
grep -cE 'create_surface|SDL_Vulkan_CreateSurface|instance_extensions|drawable_extent|validation_messages' "$W/examples/imgui/imgui_example.cpp"
grep -cE 'SDL_PROP_WINDOW_(WAYLAND_DISPLAY|WAYLAND_SURFACE|X11_DISPLAY)_POINTER|SDL_PROP_WINDOW_X11_WINDOW_NUMBER' "$W/examples/imgui/imgui_example.cpp"
grep -cF 'if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND AND CMAKE_SYSTEM_NAME STREQUAL "Linux")' "$W/examples/CMakeLists.txt"
grep -nF -e 'gpu::LinuxWindow native{' -e '.window = &native,' -e 'native.extent = ' -e 'gpu::acquire(commands)' -e 'gpu::destroy_device(device);' "$W/examples/imgui/imgui_example.cpp" | cut -d: -f1 | tr '\n' ' '; echo
SDL_VIDEO_DRIVER=wayland timeout --preserve-status -k 5 -s TERM 5 "$B/ex/examples/imgui/example_imgui" > "$B/wl.out" 2> "$B/wl.err"; echo "wayland_run=$?"
cat "$B/wl.out"; wc -l < "$B/wl.err"
SDL_VIDEO_DRIVER=x11 timeout --preserve-status -k 5 -s TERM 5 "$B/ex/examples/imgui/example_imgui" > "$B/x11.out" 2> "$B/x11.err"; echo "x11_run=$?"
cat "$B/x11.out"; wc -l < "$B/x11.err"
```

Expected: `build=0`, `0` warnings. The GREEN counts: `0` (step 5: `12`), `4` (step 5: `0`) and `1` (step 5: `0`). Then `41 62 107 119 150`: `native` is declared in `main` (41), its address goes to the device (62), the loop writes its extent (107) before `acquire` (119), and `native` is still in scope at `destroy_device` (150). Then `wayland_run=0`, `Using <the GPU name>`, `<N> frames` with N well above 0 (the trial had 286), and `0` stderr lines. Then the same for X11: `x11_run=0`, `Using <the GPU name>`, `<N> frames` (the trial had 284), `0`. A stderr line is a validation message or a diagnostic of the device: stop and report it with the `.err` file. `wayland_run=137` or `x11_run=137` means the example ignored SIGTERM and was killed: report it.

- [ ] **Step 8: Commit the adaptation**

Write the message. Replace `<task bead>` in the command with the id of this task:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
G=$(git rev-parse --absolute-git-dir)
python3 - "$G/nga-wsi-sync-msg" '<task bead>' <<'EOF'
import sys

path, bead = sys.argv[1], sys.argv[2]
assert bead and '<' not in bead, 'pass the id of this task'
open(path, 'w').write(f'''fix(imgui): fill a LinuxWindow from SDL3 window properties in the example ({bead})

petafab ee7545d has no WSI callbacks in DeviceDesc, so the example that
presentation-imgui folded into this topic no longer compiled. It now fills
one gpu::LinuxWindow from the SDL3 properties of its Wayland or X11 window
and passes the address in DeviceDesc::window. The device reads extent from
it at each acquire, so the LinuxWindow lives in main until after
destroy_device, and the frame loop writes extent from
SDL_GetWindowSizeInPixels before each acquire. On Linux, acquire recreates
the swapchain when that extent changes, so the get_drawable_extent call of
013a7fc goes.

The count of NoGraphicsAPI validation: messages and the exit status that
depended on it go. The count needed validation-forwarding, and the device
prints each validation message to stderr itself. The error callback still
skips those messages, so a device that forwards them prints each one once.

LinuxWindow exists on Linux only, so examples/CMakeLists.txt adds the
example on Linux only. The five replayed commits of presentation-imgui
before this one still use the callbacks: example_imgui builds from this
commit on.
''')
EOF
head -n 1 "$G/nga-wsi-sync-msg"
```

Expected: the subject with the id of this task. An `AssertionError` that asks for the id means that `<task bead>` was not replaced. Then append the attribution lines that your session carries to the end of `$G/nga-wsi-sync-msg`, as a last paragraph after one empty line. Then commit:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
G=$(git rev-parse --absolute-git-dir)
git add examples/CMakeLists.txt examples/imgui/imgui_example.cpp
git status --porcelain
git commit -q -F "$G/nga-wsi-sync-msg"; echo "commit=$?"
git log -1 --format=%s
git diff --stat HEAD~1 HEAD | tail -1
rm "$G/nga-wsi-sync-msg"
```

Expected: `M  examples/CMakeLists.txt` and `M  examples/imgui/imgui_example.cpp`, `commit=0`, the subject, and `2 files changed, 33 insertions(+), 37 deletions(-)`. The pre-commit hook rejects staged conflict markers: if it does, stop and report.

- [ ] **Step 9: Add the size window for the owner check**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
grep -cF 'SDL_SetWindowSize(window, 900, 600)' examples/imgui/imgui_example.cpp
python3 - <<'EOF'
path = 'examples/imgui/imgui_example.cpp'
text = open(path).read()
old = '        ImGui::ShowDemoWindow();\n        ImGui::Render();\n'
new = ('        ImGui::ShowDemoWindow();\n'
       '        ImGui::Begin("Window size");\n'
       '        ImGui::Text("Window %d x %d pixels, swapchain %u x %u", width, height, swapchain.extent.x, swapchain.extent.y);\n'
       '        if (ImGui::Button("SDL_SetWindowSize(900, 600)")) SDL_SetWindowSize(window, 900, 600);\n'
       '        ImGui::End();\n'
       '        ImGui::Render();\n')
assert text.count(old) == 1, f'{path}: {text.count(old)} frame ends, expected 1'
open(path, 'w').write(text.replace(old, new))
print(f'edited {path}')
EOF
grep -cF 'SDL_SetWindowSize(window, 900, 600)' examples/imgui/imgui_example.cpp
```

Expected: `0` (before), `edited examples/imgui/imgui_example.cpp`, `1` (after). Then build and run it on Wayland, with a 600000 ms Bash timeout:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake --build "$B/ex" --target example_imgui > "$B/ex.size" 2>&1; echo "build=$?"
grep -c 'warning:' "$B/ex.size"
SDL_VIDEO_DRIVER=wayland timeout --preserve-status -k 5 -s TERM 5 "$B/ex/examples/imgui/example_imgui" > "$B/size.out" 2> "$B/size.err"; echo "wayland_run=$?"
cat "$B/size.out"; wc -l < "$B/size.err"
```

Expected: `build=0`, `0`, `wayland_run=0`, `Using <the GPU name>`, `<N> frames` with N well above 0, and `0`. Write the message, replacing `<task bead>` with the id of this task:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
G=$(git rev-parse --absolute-git-dir)
python3 - "$G/nga-wsi-sync-msg" '<task bead>' <<'EOF'
import sys

path, bead = sys.argv[1], sys.argv[2]
assert bead and '<' not in bead, 'pass the id of this task'
open(path, 'w').write(f'''feat(imgui): show the window and swapchain size in the example, with a 900x600 resize ({bead})

The owner check of the petafab WSI sync resizes the window by hand and
with SDL_SetWindowSize(900, 600), and compares the swapchain size with the
window size. A small ImGui window shows both sizes in pixels and has a
button that calls SDL_SetWindowSize(window, 900, 600).
''')
EOF
head -n 1 "$G/nga-wsi-sync-msg"
```

Append the attribution lines that your session carries as a last paragraph, as in step 8. Then commit:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
G=$(git rev-parse --absolute-git-dir)
git add examples/imgui/imgui_example.cpp
git status --porcelain
git commit -q -F "$G/nga-wsi-sync-msg"; echo "commit=$?"
git log -1 --format=%s
git diff --stat HEAD~1 HEAD | tail -1
rm "$G/nga-wsi-sync-msg"
```

Expected: `M  examples/imgui/imgui_example.cpp`, `commit=0`, the subject, and `1 file changed, 4 insertions(+)`.

- [ ] **Step 10: Build every example and run the tests of the topic**

Run each block in its own Bash call with a 600000 ms timeout. First the examples:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
cmake --build "$B/ex" -- -k 0 > "$B/ex.build" 2>&1; echo "build=$?"
grep '^FAILED:' "$B/ex.build"; echo "failed_lines=$?"
grep -c 'warning:' "$B/ex.build"
ls "$B/ex/examples"/*/example_* | sed 's|.*/||'
```

Expected: `build=0`, `failed_lines=1` (grep found no `FAILED:` line), `0`, and the four executables `example_cube`, `example_deferred_renderer`, `example_imgui`, `example_triangle`. Then the Debug build and the tests of the topic:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=$(cat "$(git -C "$W" rev-parse --absolute-git-dir)/nga-wsi-sync-build")
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S "$W" -B "$B/dbg" "${F[@]}" -DCMAKE_BUILD_TYPE=Debug -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
  -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" > "$B/dbg.build" 2>&1; echo "build=$?"
grep 'warning:' "$B/dbg.build" | grep -cvE 'tests/(texture_upload_tiles|multithreading)_test\.cpp:'
timeout -k 5 540 ctest --test-dir "$B/dbg" -R '^test_(imgui|root_layouts)' --no-tests=error --timeout 120 > "$B/dbg.ctest" 2>&1; echo "ctest=$?"
grep -E 'Test +#|tests passed|Failed' "$B/dbg.ctest"
ctest --test-dir "$B/dbg" -R '^test_imgui_spirv_embedded$' -V 2>&1 | grep -oE 'skip: .*'
```

Expected: `cfg=ok`, `build=0`, and `0`: no warning outside the two upstream test files that print 4 `-Wformat` warnings on `petafab` too. Then `ctest=0` and 16 test lines: `test_root_layouts`, the 13 cases `test_imgui_backend_init`, `_lifecycle`, `_shutdown_pending`, `_one_frame`, `_golden`, `_scissor`, `_srgb`, `_scale`, `_empty_callback`, `_sampler`, `_user_texture`, `_dense_update`, `_record_time`, and `test_imgui_spirv_check`, each `Passed`, and `test_imgui_spirv_embedded` `***Skipped`. Then `100% tests passed, 0 tests failed out of 16`, and `skip: the header records slangc 2026.18.3, this host has 2026.22.1`. That skip is the version check of the test itself and happens on `pre-wsi-sync/imgui-backend` on this host too: record it, it is not a finding. Another `***Skipped` line, or a `Failed` line, fails the step. A lone failure of `test_imgui_backend_record_time` is a wall-time measurement: run the `ctest` line once more and record both results.

- [ ] **Step 11: Check the merges with the replayed topics**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
for b in validation-forwarding linux-wsi device-lost pr/16-fixes clang-warnings debug-utils surface-formats calibrated-timestamps feature/nga-col.57-fragment-barycentric; do
    if git -C "$M" merge-base --is-ancestor petafab "$b"; then
        git -C "$M" merge-tree --write-tree --name-only imgui-backend "$b" > /dev/null; echo "$b ancestor=0 mt=$?"
    else
        echo "$b ancestor=1 not checked"
    fi
done
```

Expected: `ancestor=0 mt=0` for the seven topics that Tasks 2 to 7 replayed. `calibrated-timestamps` and `feature/nga-col.57-fragment-barycentric` print `ancestor=0 mt=0` when Task 8 has replayed them, and `ancestor=1 not checked` when it has not: record either for Task 10. A line with `mt=1`: run `git -C "$M" merge-tree --write-tree --name-only imgui-backend <branch>`, record the conflicting files and the hunks for Task 10, and do not resolve them here (Global Constraints).

- [ ] **Step 12: Give the worktree a fresh compile database**

`petafab` and the fold add source files, so the ignored `build-clangd/` of the worktree names an old file list. Configure it again, as `CLAUDE.md` section "clangd" says, with the backend ON as before. Run with a 600000 ms Bash timeout:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
grep -c '"file": ".*/examples/imgui/imgui_example.cpp"' build-clangd/compile_commands.json
L=$(mktemp -d /tmp/nga-wsi-sync.XXXX)
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON \
  -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$L/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
grep -c '"file": ".*/examples/imgui/imgui_example.cpp"' build-clangd/compile_commands.json
clangd --check=examples/imgui/imgui_example.cpp 2>&1 | grep -E '^E\[[^]]*\] \['
git status --porcelain
tmp-rm "$L"
```

Expected: `0` (before), `clangd=0`, `1` (after), nothing from `clangd --check`, and no status line. When the configure fails, run the block again without its last line, read `$L/clangd.cfg`, report, and remove `$L` with `tmp-rm`.

- [ ] **Step 13: Update `2026-10-28-imgui-backend.md` on `plans`**

That plan still names the merge of `linux-wsi` and `imgui-backend`, the callbacks as the APIs of the example, and `linux-wsi` as the source of the forwarding in assumption A3 of its Task 5. The script swaps each such line, and replaces the old example code of its Task 5 step 4 with a pointer to the tag. It edits nothing else. Other sessions use the worktree of `plans`, so the commit names its one path.

```bash
P=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans
grep -c 'linux-wsi' "$P/2026-10-28-imgui-backend.md"
grep -cE 'create_surface|SDL_Vulkan_CreateSurface|SDL_Vulkan_GetInstanceExtensions|instance_extension|wsi_user|drawable_extent' "$P/2026-10-28-imgui-backend.md"
git -C "$P" status --porcelain -- 2026-10-28-imgui-backend.md
python3 - "$P/2026-10-28-imgui-backend.md" <<'EOF'
import sys
from pathlib import Path

path = Path(sys.argv[1])
s = path.read_text()

def swap(old, new):
    global s
    assert s.count(old) == 1, old[:80]
    s = s.replace(old, new)

swap("Task 5 runs on the topic `presentation-imgui`, in the worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui`, which Task 5 creates by merging `linux-wsi` and `imgui-backend`.",
     "Task 5 ran on the topic `presentation-imgui`, in the worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui`. The petafab WSI sync (`2026-12-13-petafab-wsi-sync.md`, Task 9) folded that topic into `imgui-backend`. The tag `pre-wsi-sync/presentation-imgui` keeps its old history.")
swap("live on the `debug-utils` topic, and `create_surface` lives on `linux-wsi`. Tasks 1 to 4 must not use them.",
     "live on the `debug-utils` topic. Tasks 1 to 4 must not use them.")
swap("**Deliverable:** On a new topic `presentation-imgui` (merge of `linux-wsi` and `imgui-backend`), `examples/imgui/`",
     "**Deliverable:** On the topic `presentation-imgui`, which the petafab WSI sync folded into `imgui-backend`, `examples/imgui/`")
swap("- The topic is created in the worktree `.worktrees/presentation-imgui` from `linux-wsi` by `git merge --no-ff imgui-backend`. The merge has no conflict, or its resolution is recorded in the merge message.",
     "- The example lives on `imgui-backend` since the petafab WSI sync (`2026-12-13-petafab-wsi-sync.md`, Task 9). The tag `pre-wsi-sync/presentation-imgui` keeps the topic as this task built it.")
swap("- The device is created with `create_surface` through `SDL_Vulkan_CreateSurface`, `instance_extensions` from `SDL_Vulkan_GetInstanceExtensions`, `drawable_extent` from `SDL_GetWindowSizeInPixels`, and `swapchain_format` `bgra8_srgb`.",
     "- The device is created with `DeviceDesc::window` pointing at one `gpu::LinuxWindow`, filled from the SDL3 window properties `SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER`, `SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER`, `SDL_PROP_WINDOW_X11_DISPLAY_POINTER` and `SDL_PROP_WINDOW_X11_WINDOW_NUMBER`, with `extent` written from `SDL_GetWindowSizeInPixels` before each acquire, and `swapchain_format` `bgra8_srgb`.")
swap("`DeviceDesc::create_surface`, `instance_extensions`, `instance_extension_count`, `drawable_extent`, `wsi_user` (source: existing on `linux-wsi`).",
     "`gpu::LinuxWindow` and `DeviceDesc::window` (source: existing on `petafab` since the petafab WSI sync).")
swap("- A2: `linux-wsi` and `imgui-backend` touch no common line (source: to check at dispatch with the merge itself).",
     "- A2: The example needs no second topic: `LinuxWindow` and `DeviceDesc::window` are on `petafab` (source: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` on `petafab` `ee7545d`).")
swap("- A3: The example needs no validation-forwarding hook: `linux-wsi` forwards validation messages to the error callback (source: commit `d98db9d` on `linux-wsi`).",
     "- A3: The example counts no validation messages. The device prints each one to stderr as `NoGraphicsAPI validation: ...` (source: `debug_callback` in `src/NoGraphicsAPI.cpp` on `petafab` `ee7545d`).")
swap("The first acceptance criterion is met already: the orchestrator created the worktree from `linux-wsi` and merged `imgui-backend` with no conflict (commit `910f4a4`). The steps start after that merge.",
     "The steps below ran on the old topic, before the petafab WSI sync. The current example is `examples/imgui/imgui_example.cpp` on `imgui-backend`.")
start = "Create `examples/imgui/imgui_example.cpp` with this content:\n\n```cpp\n"
end = "    return initialized && !validation_messages ? 0 : 1;\n}\n```\n"
assert s.count(start) == 1 and s.count(end) == 1 and s.index(start) < s.index(end)
s = s[:s.index(start)] + ("The first version of `examples/imgui/imgui_example.cpp` is in the tag `pre-wsi-sync/presentation-imgui`. "
                          "The petafab WSI sync rewrote its device setup for `gpu::LinuxWindow`, and the current file is on `imgui-backend`.\n") + s[s.index(end) + len(end):]
swap("The merge `910f4a4` combined the test registrations of `linux-wsi` and `imgui-backend` in `tests/CMakeLists.txt`.",
     "Before the petafab WSI sync, the topic held the test registrations of both of its parents in `tests/CMakeLists.txt`.")
swap("and on `presentation-imgui` against `linux-wsi`.",
     "and on `presentation-imgui` against its first parent.")
swap("`presentation-imgui` (recreate by merging `linux-wsi` and `imgui-backend`, then replay its own commits)",
     "`presentation-imgui` (a joint topic, until the petafab WSI sync folded it into `imgui-backend`)")
path.write_text(s)
print("edited")
EOF
grep -c 'linux-wsi' "$P/2026-10-28-imgui-backend.md"
grep -cE 'create_surface|SDL_Vulkan_CreateSurface|SDL_Vulkan_GetInstanceExtensions|instance_extension|wsi_user|drawable_extent' "$P/2026-10-28-imgui-backend.md"
grep -c '^- A3: The example counts no validation messages' "$P/2026-10-28-imgui-backend.md"
git -C "$P" diff --stat -- 2026-10-28-imgui-backend.md | tail -1
```

Expected: `11` and `13` (before), no status line, `edited`, then `0` and `0` (after), `1`, and `1 file changed, 13 insertions(+), 170 deletions(-)`. A status line before the edit means that another session changed the file: stop and report. An `AssertionError` names the line that differs from the trial: stop and report, and leave the file as the script left it (the script writes nothing when an assertion fails).

Commit only that path, with the id of this task in place of `<task bead>`, and the attribution lines that your session carries as a last paragraph after one empty line:

```bash
P=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans
git -C "$P" commit -q -m "docs(plan): name LinuxWindow, not the WSI callbacks, in the imgui-backend plan (<task bead>)" \
  -m "The petafab WSI sync retired DeviceDesc::create_surface and the other callbacks, and folded presentation-imgui into imgui-backend. Task 5 of this plan now names LinuxWindow and DeviceDesc::window as the APIs of the example, its assumption A3 names the stderr print of petafab instead of the forwarding of the old linux-wsi, and its step 4 points to the tag pre-wsi-sync/presentation-imgui for the first version of the example." \
  -m "<the attribution lines of your session>" -- 2026-10-28-imgui-backend.md; echo "commit=$?"
git -C "$P" log -1 --format=%s
git -C "$P" show --stat --format= HEAD | tail -1
```

Expected: `commit=0`, the subject, and `1 file changed, 13 insertions(+), 170 deletions(-)`: the commit holds only that file.

- [ ] **Step 14: Clean up and record**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
G=$(git -C "$W" rev-parse --absolute-git-dir)
tmp-rm "$(cat "$G/nga-wsi-sync-build")"
rm "$G/nga-wsi-sync-build"
git -C "$W" status --porcelain
git -C "$W" rev-list --count petafab..imgui-backend
git -C "$W" rev-parse imgui-backend
git -C "$W" rev-parse 'pre-wsi-sync/imgui-backend^{commit}' 'pre-wsi-sync/presentation-imgui^{commit}'
```

Expected: no status line, `38` (31 replayed, 5 folded, 2 new), the new tip, then `68d6baf0248312118e4d44e05fabf8a38b149710` and `fc315451f36a6c8ed21f6880e165a3c5625de8ab`: the tags still hold the old tips. Append to the bd task notes:

- The tip, and the outputs of steps 3, 4, 5, 7, 10 and 11, and the sha of the `plans` commit of step 13.
- Each old commit of `pre-wsi-sync/imgui-backend`: 30 replayed unchanged, `c9af529` replayed with a changed context line in `tests/CMakeLists.txt` and no changed patch line. No commit dropped.
- Each own commit of `pre-wsi-sync/presentation-imgui`: `b0cd1f0`, `013a7fc`, `e1f4751`, `1e2fdd0` and `fc31545` replayed unchanged, then adapted by the commit of step 8: the `LinuxWindow` from the four SDL3 properties replaces the callbacks, the `get_drawable_extent` call of `013a7fc` goes because `acquire` follows `LinuxWindow::extent` on Linux, and the count of `NoGraphicsAPI validation:` messages goes with its exit status. No commit dropped. `example_imgui` does not compile at the five replayed commits, only from step 8 on.
- The skip of `test_imgui_spirv_embedded` (slangc version), inherited.
- For Task 10: the topic `presentation-imgui` left the queue; its commits are on `imgui-backend`. The merge-tree results of step 11, with any conflict or "not checked" line. The example builds on Linux only.
- The owner check of step 15 is open.

- [ ] **Step 15: Ask for the owner check, then stop**

One acceptance criterion needs the owner: a resize by hand and with `SDL_SetWindowSize(900, 600)` on KDE Wayland, and a look at the image. You cannot show a window to the owner. This step runs nothing. End your report with the block below, as written, and stop. Do not close the task: the orchestrator asks the owner, records the answer in the bd task notes, and closes the task only on a yes. A no is a finding of this task.

> **Owner check of the SDL3 ImGui example on KDE Wayland.** Run:
>
> ```bash
> cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
> B=$(mktemp -d /tmp/nga-wsi-sync.XXXX)
> cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
>   -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > /dev/null \
>   && cmake --build "$B" --target example_imgui > /dev/null && SDL_VIDEO_DRIVER=wayland "$B/examples/imgui/example_imgui"; echo "exit=$?"; tmp-rm "$B"
> ```
>
> 1. Resize the window by hand: drag an edge or a corner, larger and then smaller.
> 2. In the ImGui window "Window size", click `SDL_SetWindowSize(900, 600)`. If KWin has the window maximized or tiled, restore it first: a compositor may ignore a size request for a maximized window.
> 3. After each resize, the window "Window size" shows the same pixel size for the window and the swapchain, and the ImGui text keeps its size and sharpness: the image does not stretch.
> 4. Close the window. The last lines are `<N> frames` and `exit=0`.
>
> Does the swapchain follow the window size after each resize, with no stretched image? Answer yes, or no with what you saw.

---

### Task 10: Rebuild `integration`, update `CLAUDE.md`, run the gate and the epic review

**Status:** specified
**Spec-base:** ee7545df613e9337c67088e2d2c7f3dd6c4f198e

**Deliverable:** `integration` is rebuilt from the new `petafab` with `--no-ff` merges of the new queue and the `CLAUDE.md` commits, the new gate passes on it, and one `review-branch` run reviews the whole fork diff.

**Acceptance criteria:**
- The first parent chain of `integration` starts at `petafab`, then holds one `--no-ff` merge per topic in this order: `device-lost`, `validation-forwarding`, `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`, `calibrated-timestamps`, `feature/nga-col.57-fragment-barycentric`, `imgui-backend`, plus `CLAUDE.md` commits. `git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'` prints nothing.
- Each merge message lists the drops of its topic from the bd task notes, and each conflict between two topics that the merge met, with the file, the topic that holds the resolution and the reason. The `CLAUDE.md` commit lists the topics that left the queue (`upstream-test-fixes`, `presentation-device-lost`, `presentation-pr/16`, `presentation-imgui`) and the retired `linux-wsi` commits, each with its reason.
- `CLAUDE.md` names `petafab` `ee7545d` or newer as the base, holds the new rows `validation-forwarding` and `linux-wsi`, has no row of the four topics that left, has the new replay order, and has the gate of the spec section "Gate change". The rerere text about the `linux-wsi` × `device-lost` joint and the `presentation-device-lost` merge is gone. The sentence about the nga-col.33 joint in `tests/startup_failures_test.cpp` is kept with its new commit if that joint still exists after the merges, and removed if it does not.
- The gate passes: `suite=0`, `release=0`, no `FAILED:` line in the examples build and at least one example executable built by it, a `Passed` line for `test_presentation` and for each fork window test of Tasks 3, 4, 5 and 7, and `--no-tests=error` on each `ctest` call. It runs with `WAYLAND_DISPLAY` set. The Release run builds and runs the fork window tests next to `test_startup_failures` and `test_debug_utils`, and its log holds a `Passed` line for each of them.
- `git diff petafab integration -- include/` holds none of `create_surface`, `drawable_extent)(`, `wsi_user`, `instance_extensions =` or `instance_extension_count`.
- `git rerere status` prints nothing after each merge. Each rerere-resolved file was compared with `git diff petafab -- <file>`.
- `review-branch --base petafab` over `integration` ran once in the main checkout. Each finding is fixed on its topic and merged again, filed as a bead under nga-col, or rejected with evidence, and the epic notes hold the list.

**Files:**
- Modify: `tests/CMakeLists.txt` (on `validation-forwarding`, in `.worktrees/validation-forwarding`. Step 4 moves the registration of `test_startup_failures_validation_forwarding` above `add_test(NAME test_startup_failures ...)`.)
- Modify: `tests/startup_failures_test.cpp` (on `validation-forwarding`. Step 4 moves `validation_disabled` and `validation_forwarding_case` above `optional_capabilities`, and the `--validation-forwarding` line of `main()` below `gpu::set_error_callback(receive_error);`.)
- Modify: `docs/vulkan-support.md` (on `validation-forwarding`. Step 7 gives the two sentences of the topic a paragraph of their own.)
- Modify: `CLAUDE.md` (on `integration`, in the main checkout. Step 13 carries it over, step 14 edits it.)

The helper scripts live in the scratch directory of step 2, outside every checkout.

**Interfaces:**
- Consumes: branch `petafab` and tag `pins/integration-<sha>` (source: Task 1 Produces). Branches `validation-forwarding` (Task 2), `linux-wsi` (Task 3), `device-lost` (Task 4), `pr/16-fixes` (Task 5), `clang-warnings` and `debug-utils` (Task 6), `surface-formats` (Task 7), `calibrated-timestamps` and `feature/nga-col.57-fragment-barycentric` (Task 8), `imgui-backend` (Task 9). The CTest names of the window tests (Tasks 3, 4, 5 and 7 Produces).
- Produces: branch `integration` at a new sha, with the gate output in the bd task notes. The section "Finish" reads that sha.

**Assumptions:**
- A1: the main checkout is on `integration` and clean, and `integration` can move with `git switch -C integration petafab` in it after Task 1 tagged the old tip (source: `CLAUDE.md` "Upstream sync" step 4).
- A2: the gate command of `CLAUDE.md` section "Gate" is the base that the spec section "Gate change" amends (source: `CLAUDE.md`, 2026-12-13).
- A3: `review-branch` accepts `--base <ref>` and reviews the repository of its working directory (source: the review-branch skill).

All three hold on 2026-12-13: the main checkout is clean on `integration` `4afbe3f`, which `pins/integration-4afbe3f` tags. The gate of `CLAUDE.md` is the block of section "Gate" at `4afbe3f`. Writing-plans Execution Handoff step 9 runs `review-branch` with `--base`. An implementer cannot invoke a skill, so step 18 stops and the orchestrator runs steps 19 and 20.

**What the trial showed** (detached scratch worktrees, rerere off, 2026-12-13, every topic at its tip after Tasks 1 to 9, `calibrated-timestamps` `8fef24f` and `feature/nga-col.57-fragment-barycentric` `9c6e350` from Task 8):
- `git merge-tree` of the 45 pairs of the 10 topics conflicts in two pairs only. `device-lost` × `validation-forwarding` conflicts in `tests/CMakeLists.txt` and `tests/startup_failures_test.cpp`. `validation-forwarding` × `debug-utils` conflicts in `docs/vulkan-support.md`. The adjacent additions in `if(TARGET NoGraphicsAPI_linux_window)` that Task 3 expected do not conflict: `linux-wsi` adds to the block of `test_presentation`, and the window tests of `device-lost` and `pr/16-fixes` sit in blocks of their own.
- `device-lost` × `validation-forwarding`: both topics add lines at the same three places. In `tests/CMakeLists.txt` they add after `set_tests_properties(test_startup_failures ...)`. In `tests/startup_failures_test.cpp` they add after the closing brace of `optional_capabilities`, and as the first line of `main()`. Both also change `int main()` to `int main(int argc, char** argv)`, and git merges that identical change.
- `debug-utils` × `validation-forwarding`: `debug-utils` rewrites the line "Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available.", and `validation-forwarding` adds its two sentences right below that line.
- **The mechanism.** `validation-forwarding`, the topic that both conflicts share, moves its own lines so that at least one unchanged line separates them from the lines of the other topic. git then merges both pairs with no conflict. Every merge into `integration` is clean, no resolution exists on `integration` alone, and no topic needs another. `b4a2007` of `calibrated-timestamps` ("place the calibration members away from lines that other topics edit") is the precedent. Two alternatives are rejected. A merge of `device-lost` into `validation-forwarding` brings back a joint topic, which the spec retires. rerere plus a merge message keeps the resolution on `integration` only, which the Global Constraints forbid (nga-col.33).
- With the moved lines, the 10 merges in the order of the acceptance criteria exit 0 and give the tree `6b7c932207c5f9627d9cb2d15f3e446ef35f8b16`. The two topic commits give the trees `617255315cbd3890ea4383d21ba2901e02bc5175` (tests) and `33d71b6d7c667bf328382b2a5f8187307a7bdb4e` (docs). `test_startup_failures` and `test_startup_failures_validation_forwarding` passed on the moved topic in a Debug build with 0 warnings. `main()` of the merged file reads the `--device-lost` line, then `gpu::set_error_callback(receive_error);`, then the `--validation-forwarding` line.
- For each merge, `git merge-tree --write-tree <merge>^1 <merge>^2` gives the tree of the merge. So no file holds a combination that only `integration` carries, and the nga-col.33 joint in `main()` of `tests/startup_failures_test.cpp` no longer exists. `CLAUDE.md` loses that sentence. On the old `integration`, 3 of its 13 merges differ from that tree: `linux-wsi`, `presentation-device-lost` and `presentation-pr/16`.
- The new gate, extracted from the edited `CLAUDE.md`, passed on the trial tree in 41 s: `suite=0` (89 tests, `test_imgui_spirv_embedded` skipped, as Task 9 recorded), `release=0` (10 tests, `test_startup_failures_validation_forwarding` skipped under `NDEBUG`, as Task 2 recorded), `examples=0`, no `FAILED:` line, 5 example executables, no `MISSING:` line.
- `git diff petafab <trial> -- include/` holds 0 lines with a retired callback name. The old `integration` against the old `petafab` holds 6.

The merges of step 11 run in the main checkout, where `rerere.enabled` is on and the rr-cache holds 28 entries of the old joints. rerere acts only on a conflict, and every merge of step 11 is clean. Steps 3, 8 and 9 read with `git merge-tree` or run with `-c rerere.enabled=false`, so nothing is recorded there.

Each step sets its own variables, because the shell of one Bash call does not reach the next one. Step 2 writes the path of the scratch directory to `.git/nga-wsi-sync-task10` of the main checkout, and later steps read it back.

- [ ] **Step 1: Check the state before the rebuild**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
V=$M/.worktrees/validation-forwarding
cd "$M"
git status --porcelain
git rev-parse --abbrev-ref HEAD
git rev-parse --short=7 integration 'pins/integration-4afbe3f^{commit}' petafab
git merge-base --is-ancestor petafab integration; echo "anc=$?"
for i in 8 9; do bd show nga-col.59.$i --json | python3 -c 'import json, sys; d = json.load(sys.stdin); d = d[0] if isinstance(d, list) else d; print(d["id"], d["status"])'; done
for b in device-lost validation-forwarding linux-wsi pr/16-fixes clang-warnings debug-utils surface-formats calibrated-timestamps \
         feature/nga-col.57-fragment-barycentric imgui-backend; do
    git merge-base --is-ancestor petafab "$b"; a=$?
    echo "$b $(git rev-parse --short=7 "$b^{tree}") anc=$a"
done
git merge-base --is-ancestor calibrated-timestamps feature/nga-col.57-fragment-barycentric; echo "cut=$?"
git -C "$V" status --porcelain
git -C "$V" rev-parse --abbrev-ref HEAD
git rerere status
git -C /tmp/imgui-ref/src rev-parse HEAD
test -n "$WAYLAND_DISPLAY" && echo "wayland=$WAYLAND_DISPLAY"
test -e "$M/.git/nga-wsi-sync-task10" && echo "LEFTOVER: $(cat "$M/.git/nga-wsi-sync-task10")"
worktree-owners --json "$M" | python3 -c '
import json, sys
for tree in json.load(sys.stdin)["worktrees"]:
    if tree["path"].endswith("/.worktrees/validation-forwarding"):
        owners = [owner["kind"] + ":" + str(owner.get("session_title")) for owner in tree["owners"] if owner["state"] == "live"]
        print("validation-forwarding", "dirty=" + str(tree["dirty"]), "owners=" + ",".join(owners))
'
```

Expected, in this order:
- no status line, then `integration`.
- `4afbe3f`, `4afbe3f`, `ee7545d`, then `anc=1` (step 12 prints `anc=0`).
- `nga-col.59.8 closed` and `nga-col.59.9 closed`.
- ten topic lines:
  ```
  device-lost 0fca0e2 anc=0
  validation-forwarding d9dde71 anc=0
  linux-wsi 037e57c anc=0
  pr/16-fixes 0326d71 anc=0
  clang-warnings ef60e31 anc=0
  debug-utils f8da466 anc=0
  surface-formats 6bd2e2a anc=0
  calibrated-timestamps 2426e9d anc=0
  feature/nga-col.57-fragment-barycentric a1f199a anc=0
  imgui-backend a6de3b4 anc=0
  ```
- `cut=0`, no status line of the topic worktree, `validation-forwarding`, no `git rerere status` line.
- `b916186e66aa3c02b72c6ca17455516512ed8049`, then `wayland=<name>`, and no `LEFTOVER:` line.
- `validation-forwarding dirty=0 owners=`.

Stop and report on any other output. A tree that differs means that its topic moved after the trial of this task. A missing `/tmp/imgui-ref/src` takes the clone command of the Global Constraints first, then this step again. A missing `wayland=` line breaks the Global Constraints. A `LEFTOVER:` line means that an earlier run did not finish: read that directory before you go on. An owner of the topic worktree other than an entry of your own dispatch means that another session works there.

- [ ] **Step 2: Make the scratch directory, the attribution file and the pair check**

Replace the two placeholder lines of the `printf` with the two attribution lines that your session carries (Global Constraints, last bullet). Every commit message of this task takes them from `$S/attribution`.

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(mktemp -d /tmp/nga-wsi-sync.XXXX)
printf '%s\n' "$S" > "$M/.git/nga-wsi-sync-task10"
printf '%s\n' '<Co-Authored-By line>' '<Claude-Session line>' > "$S/attribution"
cat > "$S/pairs.py" <<'PYEOF'
#!/usr/bin/env python3
"""Run git merge-tree on each pair of queue topics and print each conflicting pair with its files."""
import subprocess
import sys

main_checkout = sys.argv[1]
TOPICS = ["device-lost", "validation-forwarding", "linux-wsi", "pr/16-fixes", "clang-warnings", "debug-utils", "surface-formats",
          "calibrated-timestamps", "feature/nga-col.57-fragment-barycentric", "imgui-backend"]
pairs = conflicts = 0
for i, first in enumerate(TOPICS):
    for second in TOPICS[i + 1:]:
        result = subprocess.run(["git", "-C", main_checkout, "merge-tree", "--write-tree", "--name-only", first, second], capture_output=True, text=True)
        pairs += 1
        if result.returncode == 0:
            continue
        assert result.returncode == 1, result.stderr
        files = result.stdout.split("\n\n", 1)[0].splitlines()[1:]
        conflicts += 1
        print("CONFLICT %s x %s: %s" % (first, second, " ".join(files)))
print("pairs=%d conflicts=%d" % (pairs, conflicts))
PYEOF
echo "$S"
cat "$S/attribution"
```

Expected: the scratch path `/tmp/nga-wsi-sync.<4 chars>`, then the two attribution lines, the first starting `Co-Authored-By: ` and the second `Claude-Session: `.

- [ ] **Step 3: See the two conflicting pairs**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
python3 "$S/pairs.py" "$M"
```

Expected (before):

```
CONFLICT device-lost x validation-forwarding: tests/CMakeLists.txt tests/startup_failures_test.cpp
CONFLICT validation-forwarding x debug-utils: docs/vulkan-support.md
pairs=45 conflicts=2
```

Step 8 prints `pairs=45 conflicts=0`. Stop and report on any other conflicting pair: this task has no resolution for it.

- [ ] **Step 4: Move the test lines of `validation-forwarding`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
V=$M/.worktrees/validation-forwarding
S=$(cat "$M/.git/nga-wsi-sync-task10")
cat > "$S/place_tests.py" <<'PYEOF'
#!/usr/bin/env python3
"""Move the validation-forwarding test lines away from the lines that device-lost adds (nga-col.59.10)."""
import pathlib
import sys

root = pathlib.Path(sys.argv[1])


def edit(rel, pairs):
    path = root / rel
    text = path.read_text()
    for old, new in pairs:
        assert text.count(old) == 1, (rel, old[:60], text.count(old))
        text = text.replace(old, new)
    path.write_text(text)
    print("edited", rel)


test = (root / "tests/startup_failures_test.cpp").read_text()
start = test.index("void validation_disabled() noexcept\n")
end = test.index("#if defined(_WIN32)\nDWORD WINAPI callback_thread(void*) noexcept\n")
block = test[start:end]
assert block.endswith("#endif\n}\n\n") and block.count("\nint validation_forwarding_case() noexcept\n") == 1, block[-40:]
edit("tests/startup_failures_test.cpp", [
    (block, ""),
    ("void optional_capabilities(gpu::Device* device) noexcept\n", block + "void optional_capabilities(gpu::Device* device) noexcept\n"),
    ("int main(int argc, char** argv)\n{\n"
     "    if (argc == 2 && !strcmp(argv[1], \"--validation-forwarding\")) return validation_forwarding_case();\n"
     "    gpu::set_error_callback(receive_error);\n",
     "int main(int argc, char** argv)\n{\n"
     "    gpu::set_error_callback(receive_error);\n"
     "    if (argc == 2 && !strcmp(argv[1], \"--validation-forwarding\")) return validation_forwarding_case();\n"),
])

forwarding = (
    "    # The forwarded probe message prints the \"NoGraphicsAPI validation:\" prefix on purpose.\n"
    "    add_test(NAME test_startup_failures_validation_forwarding COMMAND test_startup_failures --validation-forwarding)\n"
    "    set_tests_properties(test_startup_failures_validation_forwarding PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION \"Validation Error\")\n")
edit("tests/CMakeLists.txt", [
    (forwarding, ""),
    ("    add_test(NAME test_startup_failures COMMAND test_startup_failures)\n",
     forwarding + "    add_test(NAME test_startup_failures COMMAND test_startup_failures)\n"),
])
PYEOF
python3 "$S/place_tests.py" "$V"
git -C "$V" diff --stat
```

Expected:

```
edited tests/startup_failures_test.cpp
edited tests/CMakeLists.txt
 tests/CMakeLists.txt            |   4 +-
 tests/startup_failures_test.cpp | 110 ++++++++++++++++++++--------------------
 2 files changed, 57 insertions(+), 57 deletions(-)
```

An `AssertionError` means that the text of the topic differs from `9258102`: stop and report. The script moves text and changes none. `validation_forwarding_case` sets the same error callback itself, so the line in `main()` behaves the same after `gpu::set_error_callback(receive_error);`.

- [ ] **Step 5: Build the topic and run its tests**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
V=$M/.worktrees/validation-forwarding
S=$(cat "$M/.git/nga-wsi-sync-task10")
cmake -S "$V" -B "$S/vf" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$S/vf.cfg" 2>&1 && echo cfg=ok
cmake --build "$S/vf" --target test_startup_failures > "$S/vf.build" 2>&1; echo "build=$?"
grep -c 'warning:' "$S/vf.build"
ctest --test-dir "$S/vf" -R '^test_startup_failures' --no-tests=error --timeout 120 2>&1 | grep -E 'Test +#|tests passed'
```

Expected: `cfg=ok`, `build=0`, `0`, a `Passed` line for `test_startup_failures_validation_forwarding` and one for `test_startup_failures`, then `100% tests passed, 0 tests failed out of 2`. The test numbers can differ. Task 2 measured the same two results at `9258102`. A failure here means that the move broke the topic: stop and report.

- [ ] **Step 6: Commit the moved test lines on `validation-forwarding`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
V=$M/.worktrees/validation-forwarding
S=$(cat "$M/.git/nga-wsi-sync-task10")
cat > "$S/vf-tests.msg" <<'EOF'
test(validation): place the forwarding cases away from the lines of device-lost (nga-col.59.10)

device-lost and this topic added their lines at the same three places of
the startup failure test: after the registration of test_startup_failures
in tests/CMakeLists.txt, after optional_capabilities, and as the first
line of main(). Their merge into integration conflicted there, and a
resolution that exists only on integration is lost at the next sync
(nga-col.33). This topic now registers its test before
test_startup_failures, places validation_disabled and
validation_forwarding_case before optional_capabilities, and reads
--validation-forwarding in main() after the error callback is set. An
unchanged line now separates each place from the lines of device-lost,
and both topics merge with no conflict. No behavior changes:
validation_forwarding_case sets the same error callback itself.

EOF
cat "$S/attribution" >> "$S/vf-tests.msg"
git -C "$V" add tests/CMakeLists.txt tests/startup_failures_test.cpp
git -C "$V" commit -q --cleanup=whitespace -F "$S/vf-tests.msg"
git -C "$V" log -1 --format=%s
git -C "$V" rev-parse 'HEAD^{tree}'
git -C "$V" status --porcelain
```

Expected: the subject `test(validation): place the forwarding cases away from the lines of device-lost (nga-col.59.10)`, the tree `617255315cbd3890ea4383d21ba2901e02bc5175`, and no status line. Another tree means that the edit differs from the trial: stop and report.

- [ ] **Step 7: Give the validation sentences a paragraph of their own, and commit**

Edit `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/validation-forwarding/docs/vulkan-support.md` with the Edit tool.

old_string:

```
Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available.
`DeviceDesc::validation = false` enables neither the layer nor its messenger. Each validation warning or error
```

new_string:

```
Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available.

`DeviceDesc::validation = false` enables neither the layer nor its messenger. Each validation warning or error
```

Then commit:

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
V=$M/.worktrees/validation-forwarding
S=$(cat "$M/.git/nga-wsi-sync-task10")
cat > "$S/vf-docs.msg" <<'EOF'
docs(validation): give the validation flag a paragraph of its own (nga-col.59.10)

debug-utils rewrites the line "Debug builds enable VK_EXT_debug_utils and
the Khronos validation layer when available.", and the two sentences of
this topic sat right below it, so the merge of both topics into
integration conflicted. The sentences are now a paragraph of their own,
one blank line below, and they read the same after the debug-utils text.

EOF
cat "$S/attribution" >> "$S/vf-docs.msg"
git -C "$V" add docs/vulkan-support.md
git -C "$V" commit -q --cleanup=whitespace -F "$S/vf-docs.msg"
git -C "$V" log -1 --format=%s
git -C "$V" diff --stat HEAD~1 HEAD
git -C "$V" rev-parse 'HEAD^{tree}'
git -C "$V" status --porcelain
git -C "$M" rev-list --count petafab..validation-forwarding
```

Expected: the subject `docs(validation): give the validation flag a paragraph of its own (nga-col.59.10)`, `1 file changed, 1 insertion(+)`, the tree `33d71b6d7c667bf328382b2a5f8187307a7bdb4e`, no status line, and `4` (before: `2`).

- [ ] **Step 8: Check that no pair conflicts**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
python3 "$S/pairs.py" "$M"
```

Before (step 3): two `CONFLICT` lines and `pairs=45 conflicts=2`. After: only `pairs=45 conflicts=0`.

- [ ] **Step 9: Trial the merge sequence in a scratch worktree**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
git -c rerere.enabled=false worktree add -q --detach "$S/trial" petafab
for t in device-lost validation-forwarding linux-wsi pr/16-fixes clang-warnings debug-utils surface-formats calibrated-timestamps \
         feature/nga-col.57-fragment-barycentric imgui-backend; do
    git -c rerere.enabled=false -C "$S/trial" merge --no-ff -q -m trial "$t" > "$S/trial-merge.log" 2>&1; r=$?
    echo "$t $r"
    test $r -eq 0 || break
done
git -C "$S/trial" rev-parse 'HEAD^{tree}'
git -C "$S/trial" status --porcelain
git worktree remove --force "$S/trial"
```

Expected: ten lines `<topic> 0` in the order above, the tree `6b7c932207c5f9627d9cb2d15f3e446ef35f8b16`, and no status line. A line that ends in `1` names the topic whose merge conflicts: read `$S/trial-merge.log`, then stop and report. The worktree is removed either way.

- [ ] **Step 10: Check the drops of Tasks 8 and 9, and write the commit messages**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
for i in 8 9; do bd show nga-col.59.$i --json | python3 -c '
import json, re, sys
d = json.load(sys.stdin)
d = d[0] if isinstance(d, list) else d
print(d["id"], "no-drops=" + str("No drops." in d["notes"]))
for sentence in re.split(r"(?<=[.;]) ", d["notes"]):
    if "drop" in sentence.lower():
        print("  " + sentence.strip())
'; done
cat > "$S/messages.py" <<'PYEOF'
#!/usr/bin/env python3
"""Write the commit messages of the integration rebuild (nga-col.59.10) into <scratch>/msg/."""
import pathlib
import subprocess
import sys

scratch, main_checkout = pathlib.Path(sys.argv[1]), sys.argv[2]
attribution = (scratch / "attribution").read_text().strip()
assert attribution.startswith("Co-Authored-By: ") and "\nClaude-Session: " in attribution, "attribution file is malformed"


def git(*args):
    return subprocess.run(["git", "-C", main_checkout, *args], check=True, capture_output=True, text=True).stdout.strip()


def count(rev_range):
    return int(git("rev-list", "--count", rev_range))


EXPECTED = {
    "petafab..device-lost": 3,
    "petafab..validation-forwarding": 4,
    "petafab..linux-wsi": 2,
    "petafab..pr/16-fixes": 8,
    "petafab..clang-warnings": 1,
    "petafab..debug-utils": 4,
    "petafab..surface-formats": 3,
    "petafab..calibrated-timestamps": 5,
    "calibrated-timestamps..feature/nga-col.57-fragment-barycentric": 1,
    "petafab..imgui-backend": 38,
}
for rev_range, expected in EXPECTED.items():
    actual = count(rev_range)
    assert actual == expected, "%s has %d commits, the plan expects %d: report the drift" % (rev_range, actual, expected)
assert git("rev-parse", "--short=7", "petafab") == "ee7545d", "petafab moved"

placement_test = git("rev-parse", "--short=7", "validation-forwarding~1")
placement_docs = git("rev-parse", "--short=7", "validation-forwarding")
assert git("log", "-1", "--format=%s", placement_test).startswith("test(validation): place the forwarding cases away from the lines of device-lost")
assert git("log", "-1", "--format=%s", placement_docs).startswith("docs(validation): give the validation flag a paragraph of its own")
calibrated = " ".join(git("log", "--reverse", "--format=%h", "--abbrev=7", "petafab..calibrated-timestamps").split())
barycentric = git("rev-parse", "--short=7", "feature/nga-col.57-fragment-barycentric")

REBUILD = "Rebuild of integration on petafab ee7545d (nga-col.59)."
MESSAGES = {
    "01-device-lost": f"""merge: device-lost into integration (nga-col.59.10)

{REBUILD}
device-lost was replayed onto petafab in nga-col.59.4: 6a4c0e3
(c8d5568) and fdf8ad0 (06209e8). Dropped commits: none (bd notes of
nga-col.59.4).

The topic presentation-device-lost left the queue and folds into
ed47dbf: its cases 4097c8a, ad10ced and ce23312 lose the device at the
present fences in the window test test_device_lost_present, on upstream's
test window. Its headless cases are retired: they needed the
create_surface callback, and they skipped on this machine. Its merge
2bcf31e is not carried.
""",
    "02-validation-forwarding": f"""merge: validation-forwarding into integration (nga-col.59.10)

{REBUILD}
validation-forwarding is a new topic from petafab (nga-col.59.2).
4e8851a and 9258102 port the validation forwarding of the old linux-wsi
commits 1fb885a and bbe7ed7, and the validation cases of 3078512:
DeviceDesc::validation, and each validation warning or error reaches the
error callback as a nonfatal report. It was not replayed, so it dropped
no commit.

Conflict with device-lost in tests/CMakeLists.txt and
tests/startup_failures_test.cpp. Both topics added their lines at the
same three places: after the registration of test_startup_failures,
after optional_capabilities, and as the first line of main().
validation-forwarding holds the resolution in {placement_test}: it registers its
test before test_startup_failures, places its two cases before
optional_capabilities, and reads its argument in main() after the error
callback is set. The merge is clean, and no resolution exists only on
integration (nga-col.33).
""",
    "03-linux-wsi": f"""merge: linux-wsi into integration (nga-col.59.10)

{REBUILD}
linux-wsi is a fresh topic from petafab (nga-col.59.3). 45d9ce3
takes the UINT_MAX test of swapchain_surface_configuration_changed from
currentExtent again (nga-col.50), and 1d34f60 adds the window test
test_zero_extent (nga-col.28). The 12 commits of the old topic,
pre-wsi-sync/linux-wsi bfdbad3, are not replayed: upstream's LinuxWindow
replaces the WSI callbacks, and the validation forwarding moved to
validation-forwarding. The CLAUDE.md commit of this rebuild lists each
of them with its reason.
""",
    "04-pr-16-fixes": f"""merge: pr/16-fixes into integration (nga-col.59.10)

{REBUILD}
pr/16-fixes was replayed onto petafab in nga-col.59.5. Dropped
commits: none (bd notes of nga-col.59.5). Adapted, not dropped: 39640f1
(04ca85d) and 0bdb765 (674857d) keep petafab's storage_root16 next to the
fields of the topic.

The topic presentation-pr/16 left the queue and folds into cd581f1 and
55b1ddd: its cases 18a1a40 and 12ce343 present with only the EXT
swapchain_maintenance1 name in the window test
test_swapchain_maintenance_ext, on upstream's test window. Their check
that drawable_extent is asked only when the surface has no fixed extent
is retired with the callback. Its merge 4cb96f2 is not carried.
""",
    "05-clang-warnings": f"""merge: clang-warnings into integration (nga-col.59.10)

{REBUILD}
clang-warnings was replayed onto petafab in nga-col.59.6:
2f4d3e3 (dce2070). Dropped commits (bd notes of nga-col.59.6):
- dd45bd1: petafab f45c288 already writes the queue mask as
  ~VkQueueFlags(...), and petafab has no -Wsign-conversion warning in
  Release.
- fcf16d1: petafab f45c288 marks max_instance_layers and
  has_valid_texture_usage_bits [[maybe_unused]]. The #if !NDEBUG approach
  of the commit conflicts with it, and the adaptation rule keeps
  petafab's.
""",
    "06-debug-utils": f"""merge: debug-utils into integration (nga-col.59.10)

{REBUILD}
debug-utils was replayed onto petafab in nga-col.59.6: d33675e,
75a36e0, 3448ffd and 9311d94, with no change of a patch line. Dropped
commits: none (bd notes of nga-col.59.6).

Conflict with validation-forwarding in docs/vulkan-support.md.
debug-utils rewrites the line "Debug builds enable VK_EXT_debug_utils and
the Khronos validation layer when available.", and validation-forwarding
added its two sentences right below that line. validation-forwarding
holds the resolution in {placement_docs}: its sentences are a paragraph of their
own, one blank line below. The merge is clean.
""",
    "07-surface-formats": f"""merge: surface-formats into integration (nga-col.59.10)

{REBUILD}
surface-formats was replayed onto petafab in nga-col.59.7:
fe6ed80 (d51bf6c), 980b039 (1b8c1b5) and 2d8edc9 (347f981). Dropped
commits: none (bd notes of nga-col.59.7). Adapted, not dropped: 2d8edc9
keeps petafab's max_surface_formats of 256, adds
max_surface_format_queries, and its capacity case asks for
max_surface_formats + 1 formats. fe6ed80 and 980b039 alone fail that one
case of test_startup_failures. The tip passes it.
""",
    "08-calibrated-timestamps": f"""merge: calibrated-timestamps into integration (nga-col.59.10)

{REBUILD}
calibrated-timestamps was replayed onto petafab in nga-col.59.8:
{calibrated}. Dropped commits: none (bd notes of nga-col.59.8).
The replays of 285e718, cf6d7d7 and b4a2007 each stopped at one block in
create_device, because petafab f45c288 removed the #if defined(_WIN32)
above if (presentation): each resolution drops that #if. The topic keeps
its own VK_KHR_calibrated_timestamps line, which now repeats the name
that the presentation block of petafab enables on Linux with relative
present. The Metal part was adapted by reading and not compiled.
""",
    "09-fragment-barycentric": f"""merge: feature/nga-col.57-fragment-barycentric into integration (nga-col.59.10)

{REBUILD}
feature/nga-col.57-fragment-barycentric was replayed onto the
replayed calibrated-timestamps in nga-col.59.8: {barycentric} (7c85204). Dropped
commits: none (bd notes of nga-col.59.8). The replay kept both sides of
one block in tests/CMakeLists.txt (petafab's test_root_storage16 and
test_fragment_barycentric) and of one block in test_vkCreateDevice of
tests/startup_failures_test.cpp (petafab's enabled_uniform_buffer16
reset first).
""",
    "10-imgui-backend": f"""merge: imgui-backend into integration (nga-col.59.10)

{REBUILD}
imgui-backend was replayed onto petafab in nga-col.59.9: 31
commits, with changed context lines only in c9af529. Dropped commits:
none (bd notes of nga-col.59.9).

The topic presentation-imgui left the queue and folds into imgui-backend:
its own commits b0cd1f0, 013a7fc, e1f4751, 1e2fdd0 and fc31545 replay as
65fc9c8, e8ca5a6, 20cd144, 921589d and ca14bf0, and its merge commits are
not carried. 64cbaa6 fills one LinuxWindow from the SDL3 window
properties in place of the WSI callbacks, and f844488 adds the window
size panel of the owner check. The count of NoGraphicsAPI validation:
messages and its exit status are dropped: the count needed the
forwarding, and the device prints each validation message to stderr.
""",
    "11-carry-claude-md": """docs: carry CLAUDE.md over from pins/integration-4afbe3f (nga-col.59.10)

petafab holds no CLAUDE.md. This commit carries the file of the old
integration unchanged, so that the next commit shows the edits of this
sync alone.
""",
    "12-claude-md": """docs: base the queue on petafab ee7545d and retire the joint topics (nga-col.59.10)

petafab ee7545d presents on Linux through upstream's LinuxWindow
(nga-col.59). The queue gains validation-forwarding, and linux-wsi starts
again from petafab with the nga-col.50 fix and test_zero_extent. The
replay order is device-lost, validation-forwarding, linux-wsi,
pr/16-fixes, clang-warnings, debug-utils, surface-formats,
calibrated-timestamps, feature/nga-col.57-fragment-barycentric,
imgui-backend. The gate runs under Wayland, needs a Passed line of
test_presentation and of each fork window test, runs the fork window
tests in Release too, fails a ctest call that selects no test, and
expects no FAILED: line in the examples build. Sync step 4 says how the
later topic of a pair holds a conflict between two topics. The rerere
joints of linux-wsi, device-lost and presentation-device-lost are gone,
and so is the nga-col.33 joint in main() of
tests/startup_failures_test.cpp: no merge of this rebuild conflicts.

Topics that left the queue:
- upstream-test-fixes: petafab ee7545d holds both fixes. 8807a01
  (nga-col.45): petafab sets specVersion = 1 on the stub extensions
  itself. cf3b931 (nga-col.46): petafab sets
  CMAKE_LINK_DEPENDS_USE_LINKER FALSE in the install fixture itself.
- presentation-device-lost: its cases fold into device-lost ed47dbf
  (test_device_lost_present), and its headless cases are retired. Its
  merge 2bcf31e is not carried.
- presentation-pr/16: its cases fold into pr/16-fixes cd581f1 and
  55b1ddd (test_swapchain_maintenance_ext). Its merge 4cb96f2 is not
  carried.
- presentation-imgui: its five commits fold into imgui-backend, adapted
  to LinuxWindow by 64cbaa6. Its merge commits are not carried.

Commits of the old linux-wsi (pre-wsi-sync/linux-wsi bfdbad3):
- 1228cf7 Linux WSI callbacks and surface extent: retired, upstream's
  LinuxWindow replaces them.
- 1fb885a, bbe7ed7 validation forwarding: moved to validation-forwarding.
- 1a9bff5, 4cf4f08 the missing create_surface report and its test:
  retired, the callback no longer exists.
- 1762221 Win32 surface extension name as a string: retired, the check
  for callback_surface that it changed no longer exists.
- ec88fe9 instance extension names once (nga-col.11): retired, no
  application extension list is left.
- 171c7a2 Wayland resize in acquire (nga-col.22): retired, upstream
  compares window->extent in acquire.
- 3078512, 100f706 presentation tests: the validation cases moved to
  validation-forwarding, and upstream's test_presentation covers the
  presentation cases.
- 717763f docs of the callbacks (nga-col.27): retired, upstream's docs
  describe Linux presentation.
- bfdbad3 zero-extent test (nga-col.28): ported as 1d34f60.
""",
}

out = scratch / "msg"
out.mkdir(exist_ok=True)
for name, body in MESSAGES.items():
    (out / name).write_text(body + "\n" + attribution + "\n")
print("messages: %d" % len(MESSAGES))
PYEOF
python3 "$S/messages.py" "$S" "$M"
ls "$S/msg"
```

Expected: `nga-col.59.8 no-drops=True` and `nga-col.59.9 no-drops=True`, each followed by the one sentence `No drops.`. Then `messages: 12` and the twelve names `01-device-lost` to `12-claude-md`. Messages 08, 09 and 10 say "Dropped commits: none". When a notes line names a dropped commit, or the script stops on an `AssertionError`, a topic changed after its task: stop and report. Do not edit a message by hand.

The drops of Tasks 1 to 7 are copied into messages 01 to 07 and 12 from the bd notes of nga-col.59.1 to nga-col.59.7: `8807a01` and `cf3b931` (Task 1), the 12 retired `linux-wsi` commits (Task 3), the folds of the three joint topics (Tasks 4, 5 and 9), `dd45bd1` and `fcf16d1` (Task 6). Task 7 dropped none.

- [ ] **Step 11: Rebuild `integration` from `petafab`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
git status --porcelain
git switch -q -C integration petafab
git rev-parse --short=7 HEAD
for entry in 01-device-lost:device-lost 02-validation-forwarding:validation-forwarding 03-linux-wsi:linux-wsi 04-pr-16-fixes:pr/16-fixes \
             05-clang-warnings:clang-warnings 06-debug-utils:debug-utils 07-surface-formats:surface-formats \
             08-calibrated-timestamps:calibrated-timestamps 09-fragment-barycentric:feature/nga-col.57-fragment-barycentric 10-imgui-backend:imgui-backend; do
    msg=${entry%%:*}
    topic=${entry#*:}
    if ! git merge --no-ff --cleanup=whitespace -F "$S/msg/$msg" "$topic" > "$S/merge-$msg.log" 2>&1; then
        echo "CONFLICT: $topic"
        cat "$S/merge-$msg.log"
        break
    fi
    echo "$topic rerere=[$(git rerere status)]"
done
git status --porcelain
```

Expected: no status line, then `ee7545d`, then ten lines from `device-lost rerere=[]` to `imgui-backend rerere=[]` in the order above, and no status line. On a `CONFLICT:` line, run `git merge --abort`, leave `integration` where it is, and stop and report the topic and the log. Never resolve a conflict on `integration` (nga-col.33, Global Constraints).

- [ ] **Step 12: Check the merged `integration`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
cd "$M"
git rev-parse 'HEAD^{tree}'
git log --first-parent --reverse --format=%s petafab..integration
git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'
git merge-base --is-ancestor petafab integration; echo "anc=$?"
for c in $(git rev-list --first-parent --merges --reverse petafab..integration); do
    test "$(git merge-tree --write-tree "$c^1" "$c^2" | head -1)" = "$(git rev-parse "$c^{tree}")" && echo same || echo "DIFF $(git log -1 --format=%s "$c")"
done | sort | uniq -c
git diff petafab integration -- include/ | grep -cE 'create_surface|drawable_extent\)\(|wsi_user|instance_extensions =|instance_extension_count'
```

Expected:
- the tree `6b7c932207c5f9627d9cb2d15f3e446ef35f8b16`, as in step 9.
- ten subjects, `merge: device-lost into integration (nga-col.59.10)` to `merge: imgui-backend into integration (nga-col.59.10)`, in the order of the acceptance criteria.
- no line from the branch check, then `anc=0` (step 1: `anc=1`).
- `10 same`. On the old `integration` the same loop over `0e1ef38..pins/integration-4afbe3f` prints `3 DIFF` lines and `10 same`. `same` means that git alone made the tree of the merge, so no rerere or hand resolution exists on `integration`, and the nga-col.33 joint is gone.
- `0`. Before: `git diff 0e1ef38 pins/integration-4afbe3f -- include/` with the same `grep` prints `6`.

- [ ] **Step 13: Carry `CLAUDE.md` over from the old `integration`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
git show 'pins/integration-4afbe3f:CLAUDE.md' > CLAUDE.md
git add CLAUDE.md
git commit -q --cleanup=whitespace -F "$S/msg/11-carry-claude-md"
git diff pins/integration-4afbe3f HEAD -- CLAUDE.md | wc -l
git log -1 --format=%s
git status --porcelain
```

Expected: `0`, the subject `docs: carry CLAUDE.md over from pins/integration-4afbe3f (nga-col.59.10)`, and no status line. `petafab` holds no `CLAUDE.md`, so the next commit shows the edits of this sync alone.

- [ ] **Step 14: Edit `CLAUDE.md`**

````bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
cat > "$S/claude_md.py" <<'PYEOF'
#!/usr/bin/env python3
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
text = path.read_text()

EDITS = [
    (
        "| `petafab` | Mirror of `upstream/petafab`. Base of the queue. | Fast-forward only. No fork commits. |\n"
        "| `upstream-test-fixes` | Fixes of upstream tests that fail on `petafab` (nga-col.45), and of `test_shader_install` under the linker dependency file of CMake (nga-col.46) | Replay its commits onto `petafab`. Drop a commit that upstream has fixed in the meantime. |\n"
        "| `linux-wsi` | Linux WSI callbacks, validation forwarding | Replay its code commits onto `petafab`. |\n"
        "| `device-lost` | Lost-device reports from submit and the waits | Replay its commits onto `petafab`. |\n"
        "| `presentation-device-lost` | Tests that need both `linux-wsi` and `device-lost` | Recreate by merging those two replayed topics, then replay its own commits. |\n"
        "| `pr/16-device-diagnostics` | Upstream PR #16, frozen at `a48f70e` | Does not move. Not a queue entry. Moves only when the owner takes a newer PR head. |\n"
        "| `pr/16-fixes` | The PR #16 carry and the local fixes to it | Replay the PR's code commits and the local fixes onto `petafab`. The frozen branch is not an ancestor of the result. |\n"
        "| `presentation-pr/16` | Tests that need both `linux-wsi` and `pr/16-fixes` | Recreate by merging those two replayed topics, then replay its own commits. |\n",
        "| `petafab` | Mirror of `upstream/petafab`, at `ee7545d` or newer: Linux presents through upstream's `LinuxWindow`. Base of the queue. | Fast-forward only. No fork commits. |\n"
        "| `device-lost` | Lost-device reports from submit, the waits and the present fences, with the window test `test_device_lost_present` | Replay its commits onto `petafab`. |\n"
        "| `validation-forwarding` | `DeviceDesc::validation`, and validation messages forwarded to the error callback | Replay its commits onto `petafab`. |\n"
        "| `linux-wsi` | The nga-col.50 fix in the swapchain code, and the zero-extent window test `test_zero_extent` on `LinuxWindow` (nga-col.28) | Replay its commits onto `petafab`. |\n"
        "| `pr/16-device-diagnostics` | Upstream PR #16, frozen at `a48f70e` | Does not move. Not a queue entry. Moves only when the owner takes a newer PR head. |\n"
        "| `pr/16-fixes` | The PR #16 carry and the local fixes to it, with the window test `test_swapchain_maintenance_ext` | Replay the PR's code commits and the local fixes onto `petafab`. The frozen branch is not an ancestor of the result. |\n",
    ),
    (
        "| `imgui-backend` | Dear ImGui renderer backend `NoGraphicsAPI::ImGuiBackend` behind `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND`, Vulkan only (nga-col.16) | Replay its commits onto `petafab`. |\n"
        "| `presentation-imgui` | The SDL3 ImGui example, which needs both `linux-wsi` and `imgui-backend` (nga-col.16) | Recreate by merging those two replayed topics, then replay its own commits. |\n",
        "| `imgui-backend` | Dear ImGui renderer backend `NoGraphicsAPI::ImGuiBackend` behind `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND`, Vulkan only, and the SDL3 ImGui example on a `LinuxWindow` (nga-col.16) | Replay its commits onto `petafab`. |\n",
    ),
    (
        "Run after each merge into `integration` and at every sync, from the root of\n"
        "this checkout:\n"
        "\n"
        "```bash\n"
        "B=$(mktemp -d /tmp/nga-gate.XXXX)\n"
        "F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ \"-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi\")\n"
        "cmake -S . -B \"$B/suite\" \"${F[@]}\" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > \"$B/suite.cfg\" 2>&1 \\\n"
        "  && cmake --build \"$B/suite\" > \"$B/suite.build\" 2>&1 \\\n"
        "  && timeout -k 5 540 ctest --test-dir \"$B/suite\" --timeout 120 > \"$B/suite.ctest\" 2>&1; echo \"suite=$?\"\n"
        "cmake -S . -B \"$B/rel\" \"${F[@]}\" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > \"$B/rel.cfg\" 2>&1 \\\n"
        "  && cmake --build \"$B/rel\" --target test_startup_failures test_debug_utils > \"$B/rel.build\" 2>&1 \\\n"
        "  && timeout -k 5 300 ctest --test-dir \"$B/rel\" -R '^test_(startup_failures|debug_utils)' --timeout 120 > \"$B/rel.ctest\" 2>&1; echo \"release=$?\"\n"
        "cmake -S . -B \"$B/ex\" \"${F[@]}\" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > \"$B/ex.cfg\" 2>&1\n"
        "cmake --build \"$B/ex\" -- -k 0 > \"$B/ex.build\" 2>&1; grep '^FAILED:' \"$B/ex.build\"\n"
        "grep -E 'tests passed|Failed|\\*\\*\\*' \"$B/suite.ctest\" \"$B/rel.ctest\"\n"
        "tmp-rm \"$B\"\n"
        "```\n"
        "\n"
        "The gate passes when `suite=0`, `release=0`, and the only `FAILED:` line\n"
        "names `example_window_win32.cpp.o`. The examples use a Win32 window on every\n"
        "platform except Apple, so on Linux only that file fails, and every other\n"
        "example source still compiles. Any other `FAILED:` line fails the gate. On\n"
        "Linux a missing `FAILED:` line also fails the gate: it means that the\n"
        "examples step did not build at all.\n",
        "Run after each merge into `integration` and at every sync, from the root of\n"
        "this checkout, in a session with `WAYLAND_DISPLAY` set:\n"
        "\n"
        "```bash\n"
        "test -n \"$WAYLAND_DISPLAY\" || echo \"NO WAYLAND_DISPLAY: the window tests skip, and the gate fails\"\n"
        "B=$(mktemp -d /tmp/nga-gate.XXXX)\n"
        "F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ \"-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi\")\n"
        "W=(test_zero_extent test_device_lost_present test_swapchain_maintenance_ext)\n"
        "R=(test_startup_failures test_debug_utils \"${W[@]}\")\n"
        "cmake -S . -B \"$B/suite\" \"${F[@]}\" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > \"$B/suite.cfg\" 2>&1 \\\n"
        "  && cmake --build \"$B/suite\" > \"$B/suite.build\" 2>&1 \\\n"
        "  && timeout -k 5 540 ctest --test-dir \"$B/suite\" --timeout 120 --no-tests=error > \"$B/suite.ctest\" 2>&1; echo \"suite=$?\"\n"
        "cmake -S . -B \"$B/rel\" \"${F[@]}\" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > \"$B/rel.cfg\" 2>&1 \\\n"
        "  && cmake --build \"$B/rel\" --target \"${R[@]}\" > \"$B/rel.build\" 2>&1 \\\n"
        "  && timeout -k 5 300 ctest --test-dir \"$B/rel\" -R \"^($(IFS='|'; echo \"${R[*]}\"))\" --timeout 120 --no-tests=error > \"$B/rel.ctest\" 2>&1; echo \"release=$?\"\n"
        "cmake -S . -B \"$B/ex\" \"${F[@]}\" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > \"$B/ex.cfg\" 2>&1\n"
        "cmake --build \"$B/ex\" -- -k 0 > \"$B/ex.build\" 2>&1; echo \"examples=$?\"; grep '^FAILED:' \"$B/ex.build\"\n"
        "echo \"example executables: $(find \"$B/ex/examples\" -type f -perm -u+x -name 'example_*' | wc -l)\"\n"
        "for t in test_presentation \"${W[@]}\"; do grep -Eq \"Test +#[0-9]+: $t \\.+ +Passed\" \"$B/suite.ctest\" || echo \"MISSING: $t in the suite\"; done\n"
        "for t in \"${R[@]}\"; do grep -Eq \"Test +#[0-9]+: $t \\.+ +Passed\" \"$B/rel.ctest\" || echo \"MISSING: $t in Release\"; done\n"
        "grep -E 'tests passed|Failed|\\*\\*\\*' \"$B/suite.ctest\" \"$B/rel.ctest\"\n"
        "tmp-rm \"$B\"\n"
        "```\n"
        "\n"
        "The gate passes when `suite=0`, `release=0` and `examples=0`, with no\n"
        "`FAILED:` line, at least one example executable, and no `MISSING:` line.\n"
        "`W` names the window tests of the fork, and a topic that adds one adds its\n"
        "name there. A window test that skips prints no `Passed` line, so it fails\n"
        "the gate: `test_zero_extent` runs on Wayland only, and the window tests\n"
        "exist only when the configure finds Xlib, or wayland-client with\n"
        "wayland-scanner and wayland-protocols (`cmake/NoGraphicsAPILinuxWindow.cmake`).\n"
        "Without them, `NoGraphicsAPI_linux_window` and every window test vanish with\n"
        "no error. `--no-tests=error` fails a `ctest` call that selects no test. The\n"
        "examples build on Linux with `example_window_linux.cpp`, so no example\n"
        "source fails.\n",
    ),
    (
        "first build has no `CMAKE_BUILD_TYPE`. `test_debug_utils` runs there too,\n"
        "because `VK_EXT_debug_utils` must stay on in builds with `NDEBUG`.\n",
        "first build has no `CMAKE_BUILD_TYPE`, so the window tests of `W` run there\n"
        "too. `test_debug_utils` runs there, because `VK_EXT_debug_utils` must stay\n"
        "on in builds with `NDEBUG`.\n",
    ),
    (
        "3. Replay the queue onto the new `petafab`, in this order: `upstream-test-fixes`, `device-lost`,\n"
        "   `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`, `calibrated-timestamps`, `feature/nga-col.57-fragment-barycentric`, `imgui-backend`, then recreate\n"
        "   `presentation-device-lost`, `presentation-pr/16` and `presentation-imgui`. Replay code commits. Drop a commit whose tree change\n",
        "3. Replay the queue onto the new `petafab`, in this order: `device-lost`,\n"
        "   `validation-forwarding`, `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`,\n"
        "   `calibrated-timestamps`, `feature/nga-col.57-fragment-barycentric`, `imgui-backend`. Replay code commits. Drop a commit whose tree change\n",
    ),
    (
        "4. Replace `integration` with the new `petafab`. Merge the queue branches with\n"
        "   `--no-ff` in the same order. Run the gate.\n"
        "   This clone has `rerere.enabled`, and `gc.rerereResolved` is 3650 days. git\n"
        "   replays a recorded resolution of a joint between two topics. The merge of\n"
        "   `linux-wsi` conflicts with `device-lost` and takes the resolution of the\n"
        "   merge in `presentation-device-lost`. The merge of\n"
        "   `presentation-device-lost` conflicts in the lines that its own commits\n"
        "   change. Its result equals `git merge-tree --merge-base=<the topic's merge\n"
        "   of device-lost into linux-wsi> HEAD presentation-device-lost`. Do not take\n"
        "   the topic side with `--theirs`: that drops a line that another topic on\n"
        "   `integration` changed in the same block. `main()` of\n"
        "   `tests/startup_failures_test.cpp` from ffe55ac is a joint that no single\n"
        "   topic holds (nga-col.33). After each merge,\n"
        "   `git rerere status` must print nothing. Check the replayed file against the\n"
        "   merge message of the previous joint before the commit. The `rr-cache` is\n"
        "   local to this clone and has no backup. When it is lost, the merge message\n"
        "   holds the resolution.\n",
        "4. Replace `integration` with the new `petafab`. Merge the queue branches with\n"
        "   `--no-ff` in the same order. Run the gate.\n"
        "   No topic holds the code of another, apart from the branch that is cut from\n"
        "   a topic, so two topics can conflict only in the merge into `integration`.\n"
        "   Before the merges, run `git merge-tree --write-tree --name-only <a> <b>` for\n"
        "   each pair of topics: it exits 1 on a conflict and names the files. Resolve\n"
        "   such a conflict on the later topic of the pair, in its worktree: a commit\n"
        "   there moves its lines away from the lines of the earlier topic, as\n"
        "   `validation-forwarding` does for `device-lost` and `debug-utils`. When the\n"
        "   two changes cannot be moved apart, cut the later topic from the earlier one,\n"
        "   as `feature/nga-col.57-fragment-barycentric` is cut from\n"
        "   `calibrated-timestamps`. Each merge message names each such conflict, the\n"
        "   commit that holds its resolution and the reason. A merge into `integration`\n"
        "   that still conflicts is aborted with `git merge --abort`, never resolved\n"
        "   there (nga-col.33).\n"
        "   This clone has `rerere.enabled`, and `gc.rerereResolved` is 3650 days. git\n"
        "   replays a recorded resolution of an earlier replay. Check each file that\n"
        "   rerere resolved against `git diff petafab -- <file>` before the commit. A\n"
        "   resolution that brings back an API that `petafab` removed is wrong: run\n"
        "   `git rerere forget <file>` and resolve by hand. After each merge and each\n"
        "   replayed commit, `git rerere status` must print nothing.\n",
    ),
]

for old, new in EDITS:
    assert text.count(old) == 1, ("old text not found exactly once", old[:80], text.count(old))
    text = text.replace(old, new)
path.write_text(text)
print("CLAUDE.md: %d edits" % len(EDITS))
PYEOF
python3 "$S/claude_md.py" CLAUDE.md
for p in '^| `presentation-' '^| `upstream-test-fixes`' '^| `validation-forwarding`' 'ffe55ac' 'presentation-' '--no-tests=error' 'example_window_win32' 'ee7545d' 'MISSING:'; do
    printf '%s before=%s after=%s\n' "$p" "$(git show HEAD:CLAUDE.md | grep -c -- "$p")" "$(grep -c -- "$p" CLAUDE.md)"
done
git diff --stat
````

Expected: `CLAUDE.md: 6 edits`, then:

```
^| `presentation- before=3 after=0
^| `upstream-test-fixes` before=1 after=0
^| `validation-forwarding` before=0 after=1
ffe55ac before=1 after=0
presentation- before=7 after=0
--no-tests=error before=0 after=3
example_window_win32 before=1 after=0
ee7545d before=0 after=1
MISSING: before=0 after=3
```

and `1 file changed, 52 insertions(+), 39 deletions(-)`. An `AssertionError` names an old text that `CLAUDE.md` no longer holds: stop and report.

The script makes these changes. The `petafab` row names `ee7545d` as the base. The rows `validation-forwarding` and the new `linux-wsi` replace `upstream-test-fixes`, the old `linux-wsi` and the three `presentation-*` rows. The rows of `device-lost`, `pr/16-fixes` and `imgui-backend` name what they took from the joint topics. The gate of spec section "Gate change" replaces the old one. Sync step 3 has the new replay order. Sync step 4 says how the later topic of a pair holds a conflict between two topics, with `validation-forwarding` as the example. It loses the rerere text of the `linux-wsi` × `device-lost` joint, of the `presentation-device-lost` merge and of the nga-col.33 joint from `ffe55ac`, because step 12 proved that no joint is left.

- [ ] **Step 15: Commit `CLAUDE.md`**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
git add CLAUDE.md
git commit -q --cleanup=whitespace -F "$S/msg/12-claude-md"
git log --first-parent --format=%s -2
git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'
git rev-list --first-parent --count petafab..integration
git status --porcelain
```

Expected: `docs: base the queue on petafab ee7545d and retire the joint topics (nga-col.59.10)` and the subject of step 13, no line from the branch check, `12`, and no status line.

- [ ] **Step 16: Run the gate from the committed `CLAUDE.md`**

The gate runs from the text that step 15 committed, so this step also tests that text. `gate.py` adds the offline imgui source of the Global Constraints to `F`. Give the Bash call a 600000 ms timeout. The trial ran it in 41 s.

````bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
cat > "$S/gate.py" <<'PYEOF'
#!/usr/bin/env python3
import pathlib
import sys

claude_md, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
text = claude_md.read_text()
section = text[text.index("\n## Gate\n"):text.index("\n## When a check fails\n")]
block = section[section.index("```bash\n") + len("```bash\n"):]
block = block[:block.index("```\n")]
flags = 'F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")\n'
assert block.count(flags) == 1, "the F line of the gate changed"
block = block.replace(flags, flags[:-2] + " -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src)\n")
out.write_text(block)
print("gate: %d lines" % block.count("\n"))
PYEOF
python3 "$S/gate.py" CLAUDE.md "$S/gate.sh"
bash "$S/gate.sh" > "$S/gate.out" 2>&1
cat "$S/gate.out"
````

Expected: `gate: 18 lines`, then:

```
suite=0
release=0
examples=0
example executables: 5
/tmp/nga-gate.<4 chars>/suite.ctest:88/89 Test #88: test_imgui_spirv_embedded .................................***Skipped   0.20 sec
/tmp/nga-gate.<4 chars>/suite.ctest:100% tests passed, 0 tests failed out of 89
/tmp/nga-gate.<4 chars>/rel.ctest: 4/10 Test #68: test_startup_failures_validation_forwarding ...............***Skipped   0.00 sec
/tmp/nga-gate.<4 chars>/rel.ctest:100% tests passed, 0 tests failed out of 10
```

The times can differ. No `FAILED:` line and no `MISSING:` line. The two `Skipped` lines are inherited: Task 9 recorded the first (the slangc of this host differs from the header version), and Task 2 recorded the second (builds with `NDEBUG` have no validation). Before: the old gate rule of `CLAUDE.md` needed one `FAILED:` line for `example_window_win32.cpp.o`, and this tree prints none, so the old rule fails it.

When `test_command_context` is the only failure, run the two commands that start with `bash` and `cat` again, and record the flake in the bd task notes (Global Constraints). A second failure in a row, or any other failure, fails the gate: stop and report. Fix nothing on `integration`.

- [ ] **Step 17: Record the result and remove the scratch directory**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
S=$(cat "$M/.git/nga-wsi-sync-task10")
cd "$M"
git status --porcelain
git rerere status
N=$(cat <<EOF
Implementer: integration rebuilt = $(git rev-parse integration) on petafab ee7545d, 10 merges + 2 CLAUDE.md commits. validation-forwarding $(git rev-parse --short=7 validation-forwarding~1) (tests) and $(git rev-parse --short=7 validation-forwarding) (docs) hold the conflicts with device-lost and debug-utils. Every merge clean, merge-tree equal 10/10, rerere status empty, nga-col.33 joint gone, header grep 0. Gate: $(grep -E '^(suite|release|examples)=|^example executables|^MISSING|tests passed' "$S/gate.out" | sed 's|^/tmp/nga-gate\.[^/]*/||' | tr '\n' ' ')
EOF
)
printf '%s\n' "$N"
bd update nga-col.59.10 --append-notes "$N"
tmp-rm "$S"
rm "$M/.git/nga-wsi-sync-task10"
git worktree list | grep -c nga-wsi-sync
```

Expected: no status line, no `git rerere status` line, then the notes line, which holds `suite=0 release=0 examples=0 example executables: 5`, no `MISSING`, and two `100% tests passed` parts. Then `0` from the last `grep -c`.

- [ ] **Step 18: STOP — the orchestrator runs `review-branch`**

The implementer ends its report here. Report the `integration` sha, the two `validation-forwarding` commits, and the output of steps 12 and 16. An implementer cannot invoke a skill, so steps 19 and 20 belong to the orchestrator.

- [ ] **Step 19 (orchestrator): Review the whole fork diff and triage it**

Run in the main checkout `/home/hoho/katsepolygon/forks/NoGraphicsAPI`, on `integration` (plan header, "Repository notes"):

1. Invoke the skill `review-branch` with `--base petafab --scope-only`, and read `gateAction` and `gateReason`. When it refuses the run as too large and names `review-large`, invoke `review-large` with `--base petafab` instead, for the preview and for the billed run.
2. Invoke the billed run with `--base petafab`, once.
3. Before the first fix commit, record the tip: `bd update nga-col.59 --append-notes "FIXBASE: $(git -C /home/hoho/katsepolygon/forks/NoGraphicsAPI rev-parse integration)"`.
4. Triage each finding by writing-plans Execution Handoff step 9. Each one ends in one of three states:
   - **Fixed.** Fix it on its topic, in its worktree under `.worktrees/`, with a test where one can fail, and run the tests of that topic. In the main checkout, run `git merge --no-ff --cleanup=whitespace -m "merge: <topic> into integration again: <finding title> (nga-col.59.10)" <topic>`. The merge must exit 0. On a conflict, run `git merge --abort` and resolve it on the later topic, as step 4 of "Upstream sync" in `CLAUDE.md` says. Then run steps 12 and 16 of this task again: the branch check prints nothing, the `merge-tree` loop prints only `same`, and the gate passes.
   - **Filed.** File it with `bd-file` under nga-col, with `--labels discovered`.
   - **Rejected.** Reject it with evidence: a file and a symbol, or a recorded decision.
   Record each filed or rejected finding with `bd-finding record`, and each kept finding with `bd-rework record`, as step 9 says.
5. Append the list to the epic notes, one line per finding with its file, its title, its decision and its commit, bead or evidence: `bd update nga-col.59 --append-notes "Review (review-branch --base petafab): ..."`.
6. When a fix landed, re-review the fix commits with `review-branch --base <FIXBASE> --rerun`, as step 9 says. Do not re-run until a report comes back clean.

- [ ] **Step 20 (orchestrator): Record the final tip**

```bash
M=/home/hoho/katsepolygon/forks/NoGraphicsAPI
git -C "$M" log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'
git -C "$M" status --porcelain
bd update nga-col.59.10 --append-notes "LAST: integration=$(git -C "$M" rev-parse integration)"
```

Expected: no line from the branch check and no status line. The section "Finish" reads that sha.

---

## Finish

This section replaces Execution Handoff step 10. Run it after Task 10 closes.

1. Report to the owner: the new `integration` sha, the range-diff summary of each topic, each dropped or retired commit with its reason, each Metal adaptation, the gate output, and the triage list of the `review-branch` run.
2. Rollback before a push, when the owner asks for it: reset each queue branch to its `pre-wsi-sync/` tag with `git switch -C <branch> <tag>` in its worktree, `git branch -f petafab 0e1ef38`, and `git switch -C integration pins/integration-<sha>` in the main checkout. Delete the branch `validation-forwarding` and its worktree. Ask the owner before any push. On a yes, push the tags first, in their own `git push origin <tags>`: `pins/integration-<sha>` and the `pre-wsi-sync/*` tags. Then push the new branch `validation-forwarding`, then `--force-with-lease` each rewritten topic, `petafab` and `integration`. The owner decides whether the remote branches of the four topics that left the queue are deleted.
3. File one bead in torus-engine (`~/katsepolygon/torus-engine`, under its project epic for the NoGraphicsAPI fork, or its triage epic): move from the WSI callbacks to a `LinuxWindow` from SDL3 window properties, with `extent` written before each acquire, then move the pin to the new `integration` sha. The bead names the files of the spec section "Follow-ups filed by the plan": `src/Gpu/Device.cpp`, `src/Gpu/Device.hpp` (`WsiCallbacks`), `src/App`, `tests/Unit/App/WindowTests.cpp`, `tests/Gpu/DeviceTests.cpp`, `tests/Gpu/DeviceWindowTests.cpp`, `tests/Gpu/OverlayWindowTests.cpp` and `tests/Gpu/TerrainPassWindowTests.cpp`. It names the SDL3 ImGui example of `imgui-backend` as the reference code, and the tag `pre-wsi-sync/linux-wsi` as the old design.
4. Close nga-col.50 with a note: fixed by the `linux-wsi` commit of Task 3, no automated test, the detector is review. Close nga-col.51 as obsolete: no application extension list is left.
5. After the push, remove the worktrees of the four topics that left the queue (`.worktrees/upstream-test-fixes`, `.worktrees/presentation-device-lost`, `.worktrees/presentation-pr16`, `.worktrees/presentation-imgui`). For each one, `git -C <worktree> status --porcelain` must print nothing, then run `git worktree remove <worktree>`. Delete the local branches only when the owner says so. The `pre-wsi-sync/*` tags keep their commits.
6. Tell the owner that nga-col.50 can be offered upstream. Per `CLAUDE.md`, the owner does that, not an agent.
7. `bd close` the epic after the push, or leave it open with the state in its notes when the owner holds the push.
