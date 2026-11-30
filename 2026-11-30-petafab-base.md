---
plan-review:
  reviewers: [code-reality, conformance]
  missing: []
  kept: 6
  rejected: 0
  deferred: []
---

# Petafab Base Implementation Plan

> **For agentic workers:** Execution is tracked in bd (beads), not by checkbox state: convert this plan's tasks to a bd epic with child tasks (`bd create --parent`, `bd dep add` for ordering), then work it via `bd ready` / `bd update <id> --claim` / `bd close`. Every task goes through Execution Handoff step 6. A stale task gets a fresh `task-specifier` first. Every dispatched task then gets a fresh `implementer` (Agent tool). The checkbox (`- [ ]`) syntax below is for human readability.

**Goal:** Move the fork patch queue and `integration` from `upstream/main` onto `upstream/petafab`, so that torus-engine and the other local projects get Sebastian Aaltonen's development line with its newer features, while the fork keeps its sync procedure and its gate.

**Rejected alternatives:**
- Point `main` at `upstream/petafab`: the name `main` would no longer mean upstream `main`, and each note and tool that says `main` would be wrong.
- Keep `integration` on `main` and add `integration-petafab`: every topic needs two replays, two gates and two conflict resolutions at each sync.
- Cherry-pick single `petafab` features as topics: the owner wants the whole development line.
- Patch upstream's `cmake/NoGraphicsAPIShaders.cmake` or its packaging script to read the fork flag file: every later sync would conflict in the newest upstream shader code.
- Drop a fork Metal definition on conflict: the header declares the API for every backend, so the Apple link breaks, and nobody here builds Apple.

**Architecture:** A new branch `petafab` mirrors `upstream/petafab` and becomes the base of the queue. Each topic is rebased onto it in its existing worktree, with each conflict resolved by the adaptation rule. The three `presentation-*` topics are recreated from their replayed parents. `integration` is rebuilt from `petafab` with `--no-ff` merges and the `CLAUDE.md` commits, and the gate runs on it.

**Tech Stack:** git (rebase, merge, rerere, range-diff), CMake, Ninja, clang with libc++, CTest, Slang and SPIRV-Tools, Python 3.

**Spec:** `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans/2026-11-30-petafab-base-design.md` (branch `plans`, commit `a6598f9`).

**Detail horizon:** Tasks 1 and 2 carry full depth. Tasks 3 to 13 are tapered to their frozen contracts and get specified at dispatch. A conflict resolution depends on the code at dispatch time, so a step written now would be stale.

No `Suite:` is declared. The repository has no test runner. Each task builds and runs the tests it names in a scratch build directory, and Task 13 runs the gate of `CLAUDE.md`. Self-Review item 7 (rehearsal) is skipped for that reason. Self-Review item 8 (lane trailers) is skipped: the main checkout holds no `projects.toml`.

**Repository notes (this fork, overrides the skill defaults):**
- This plan and its spec live on the orphan branch `plans`, in `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/plans`. Execution Handoff step 2 commits them there with plain `git commit`, not with `main-checkout-commit`, because `main` takes no fork commits. `Spec-base` of a task is the tip of the branch whose tree the task reads: `upstream/petafab` for Task 1 and the commit of branch `petafab` for Task 2.
- No epic branch is cut, and Execution Handoff step 5 (`bead-start`) does not run. Each task works in the worktree that it names. The topic worktrees exist already under `.worktrees/`. The main checkout stays on `integration`.
- Execution Handoff steps 8 and 9 (`/simplify`, `review-branch`) do not run: the epic writes no new code of its own beyond conflict resolutions, which each task review reads. Step 10 does not merge into `main` or `master`. The section "Finish" at the end of this plan replaces it.
- A rebase stops at each conflict. Continue it with `GIT_EDITOR=true git rebase --continue`, so that no editor opens. An interactive rebase (`-i`) is not available here.

## Global Constraints

- The adaptation rule of `CLAUDE.md`: when a replay conflicts, keep `petafab`'s API and edit the patch to match. Never put back an API, a field, a file or a signature that `petafab` removed. Named cases: `DeviceCaps::storage_input_output16`, `examples/NoGraphicsAPI_slang.cmake`.
- Drop a topic commit that `petafab` already covers. A dropped commit has no commit of its own: record each drop with its reason in the bd task notes. Task 13 copies every drop into the message of the `integration` merge of that topic, or, for a topic that came out empty, into the message of its `CLAUDE.md` commit, so that git history keeps it.
- Commit messages during a replay. A commit that replays with no conflict keeps its original message. At a commit where the rebase stops on a conflict, resolve it, `git add` the files, and run `git commit -F <file>` with the original message plus one paragraph that names each resolved file and the reason. Then run `GIT_EDITOR=true git rebase --continue`, which goes on to the next commit. The bead id at the end of the subject applies to new commits only: a fix commit that a task adds on top of the replayed topic, a merge commit and a `CLAUDE.md` commit. A replayed commit keeps its original subject.
- Fix the replay, add no feature. A task does not extend a topic to cover a new `petafab` feature (Non-goals of the spec). A gap that it finds becomes a bead under nga-col.
- A rerere resolution is checked, not trusted. After each merge that rerere resolved, compare each such file with `git diff petafab -- <file>` and with the merge message of the old joint in the `pre-petafab/*` history, before the merge commit. `git rerere status` printing nothing does not show that a replayed resolution fits `petafab`.
- Metal: a conflict in upstream Metal code takes upstream's side. A fork API with a Metal definition, such as `calibrate_timestamps` in `src/NoGraphicsAPIMetal.mm`, keeps that definition, adapted to `petafab` by reading. If the adaptation is not clear, the definition becomes a stub that returns zeros and sets its cap to `false`. Never drop it. The commit that adapts or stubs it says in its message that the Metal part is not compiled. A Metal hunk that applies with no conflict is not adapted: the bd task notes say that it applied unchanged and was not compiled.
- No fork commit on `petafab` or `main`. Both are fast-forward mirrors.
- No resolution that exists only on `integration` (nga-col.33). A conflict in a merge into `integration` is resolved on the topic, and the merge is repeated.
- No `git push`. The section "Finish" asks the owner.
- No `git stash`, no `git reset --hard` (denied on this host), no `rm -rf` (use `tmp-rm`). A worktree that must move a branch uses `git switch -C` or `git rebase`.
- `.git/hooks/pre-commit` rejects staged conflict markers. Never pass `--no-verify`.
- Build flags of every scratch build: `-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi"`. A scratch build directory comes from `mktemp -d /tmp/nga-petafab.XXXX` and is removed with `tmp-rm` at the end of the task.
- A build with `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON` adds `-DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src`. When that directory is missing, first run `git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src` and check that `git -C /tmp/imgui-ref/src rev-parse HEAD` prints `b916186e66aa3c02b72c6ca17455516512ed8049`.
- The upstream test `test_command_context` is a known flake ("Timestamp readback failed in batch 3"). One failure of it alone is not a finding. Record it in the bd task notes.
- AGENTS.md rules apply to every line of C++ that a resolution writes: no C++ standard library headers, our own integer types, no `auto` for locals, designated initializers, no lambdas, 160-column lines, `Span`/`ByteSpan`/`GpuRange` by value.
- Commit messages: conventional commits, with the bead id of the task at the end of the subject. End with the attribution lines that the session carries.

---

### Task 1: The `petafab` base branch and the safety tags

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** A local branch `petafab` equal to `upstream/petafab`, a tag `pins/integration-<sha>` on the current `integration` tip, a tag `pre-petafab/<topic>` on the tip of each of the 11 topics, and a detached worktree `.worktrees/pre-petafab-integration` of that `pins/integration-<sha>` tag.

**Acceptance criteria:**
- `git rev-parse petafab` equals `git rev-parse upstream/petafab`, and `petafab` tracks `upstream/petafab`.
- The tag `pins/integration-<short sha of integration>` points at the `integration` tip.
- 11 tags `pre-petafab/<topic>` exist, each equal to the tip of its topic.
- `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pre-petafab-integration` is a detached worktree at the `pins/integration-<sha>` commit. `experiments/path-trace-triangle` builds from it with `-DNOGRAPHICSAPI_DIR=<that path>` while the switch moves the main checkout.
- The main checkout has no uncommitted change, or the task stopped and the owner was asked.

**Files:**
- none. The task creates refs only.

**Interfaces:**
- Consumes: the remote-tracking branch `upstream/petafab` (source: existing). The 11 topic branches of `CLAUDE.md` (source: existing).
- Produces: branch `petafab`. Tag `pins/integration-<sha>`. Worktree `.worktrees/pre-petafab-integration` (detached, at that tag). Tags `pre-petafab/device-lost`, `pre-petafab/linux-wsi`, `pre-petafab/pr/16-fixes`, `pre-petafab/clang-warnings`, `pre-petafab/debug-utils`, `pre-petafab/surface-formats`, `pre-petafab/calibrated-timestamps`, `pre-petafab/imgui-backend`, `pre-petafab/presentation-device-lost`, `pre-petafab/presentation-pr/16`, `pre-petafab/presentation-imgui`.

**Assumptions:**
- A1: the main checkout at `/home/hoho/katsepolygon/forks/NoGraphicsAPI` is on `integration` (source: `git worktree list`, 2026-11-30).
- A2: no branch `petafab` and no tag `pre-petafab/*` exists (source: `git branch`, `git tag -l`, 2026-11-30).

- [ ] **Step 1: Check the main checkout for uncommitted work**

Run: `git -C /home/hoho/katsepolygon/forks/NoGraphicsAPI status --porcelain`
Before (2026-11-30): ` M examples/CMakeLists.txt` and `?? examples/triangle_single/`. After the owner acted: nothing.

When the command prints anything, stop the task and ask the owner. The spec gives two choices: move the work to a scratch branch with a WIP commit, or discard it. Do not choose for the owner. Continue only when the command prints nothing.

- [ ] **Step 2: Fetch upstream and check the refs that do not exist yet**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git fetch upstream
git rev-parse --verify -q refs/heads/petafab; echo "petafab=$?"
git tag -l 'pre-petafab/*' | wc -l
```

Expected: `petafab=1` and `0`. If `petafab=0` or the count is not 0, stop and report: an earlier run left refs.

- [ ] **Step 3: Create `petafab`**

```bash
git branch --track petafab upstream/petafab
git rev-parse petafab upstream/petafab
git rev-parse --abbrev-ref petafab@{upstream}
```

Expected: the two shas are equal, and the last line prints `upstream/petafab`. Before step 3: `git rev-parse petafab` fails.

- [ ] **Step 4: Tag the `integration` tip**

```bash
T="pins/integration-$(git rev-parse --short=7 integration)"
git rev-parse --verify -q "refs/tags/$T" || git tag "$T" integration
test "$(git rev-parse "$T^{commit}")" = "$(git rev-parse integration)" && echo "tag ok: $T"
```

Expected: `tag ok: pins/integration-<sha>`. The tag can exist already from an earlier rebuild. Then the `test` line still checks that it points at the tip.

- [ ] **Step 5: Tag each topic tip**

```bash
for t in device-lost linux-wsi pr/16-fixes clang-warnings debug-utils surface-formats calibrated-timestamps imgui-backend \
         presentation-device-lost presentation-pr/16 presentation-imgui; do
    git tag "pre-petafab/$t" "$t" || echo "FAIL: tag $t"
done
git tag -l 'pre-petafab/*' | wc -l
for t in $(git tag -l 'pre-petafab/*'); do
    b="${t#pre-petafab/}"
    test "$(git rev-parse "$t^{commit}")" = "$(git rev-parse "refs/heads/$b")" || echo "FAIL: $t differs from $b"
done
```

Before: `0`. After: `11`, and no `FAIL:` line.

- [ ] **Step 6: Add the frozen copy of the old `integration`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
test -e .worktrees/pre-petafab-integration && echo "exists" || git worktree add -q --detach .worktrees/pre-petafab-integration "$T"
test "$(git -C .worktrees/pre-petafab-integration rev-parse HEAD)" = "$(git rev-parse "$T^{commit}")" && echo "frozen ok"
git -C .worktrees/pre-petafab-integration ls-files --error-unmatch examples/NoGraphicsAPI_slang.cmake
```

Before: `git worktree list | grep -c pre-petafab-integration` prints `0`. After: `frozen ok`, and the last command prints `examples/NoGraphicsAPI_slang.cmake`, the file that `path-trace-triangle` includes. `T` is the tag name of step 4. If step 6 prints `exists`, check that the `test` line still prints `frozen ok`.

- [ ] **Step 7: Record the refs**

Append to the bd task notes the sha of `petafab`, the name of the `pins/integration-*` tag, the path of the frozen worktree, and the output of `git for-each-ref --format='%(refname:short) %(objectname:short)' refs/tags/pre-petafab`. No commit: this task creates refs only.

---

### Task 2: Replay `clang-warnings` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `clang-warnings` holds its 3 commits on top of `petafab`, and a Release build of `petafab` plus this topic prints none of the 3 warnings that the topic fixes.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab clang-warnings` exits 0, and `git rev-list --count petafab..clang-warnings` prints 3, or fewer with each dropped commit and its reason in the bd task notes.
- A Release build of the target `NoGraphicsAPI` prints 0 warnings from `src/NoGraphicsAPI.cpp` of the kinds `-Wsign-conversion` (the transfer-queue mask), `-Wunneeded-internal-declaration` (`has_valid_texture_usage_bits`) and `-Wunused-const-variable` (`max_instance_layers`). The same build of `petafab` alone prints 3 (measured 2026-11-30).
- `ctest -R '^test_(multithreading|texture_upload_tiles)$'` passes in a Debug build of the topic.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (through the rebase)
- Modify: `tests/multithreading_test.cpp` (through the rebase)
- Modify: `tests/texture_upload_tiles_test.cpp` (through the rebase)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/clang-warnings` (source: Task 1 Produces).
- Produces: branch `clang-warnings` based on `petafab`.

**Assumptions:**
- A1: `git merge-tree --write-tree --name-only upstream/petafab clang-warnings` reports no conflict (source: probe of 2026-11-30, recorded in the spec).
- A2: `petafab` still holds the three warned lines: `has_valid_texture_usage_bits` without `[[maybe_unused]]` near `src/NoGraphicsAPI.cpp` line 361, `max_instance_layers` at line 40 with its only uses inside `#if !defined(NDEBUG)`, and `flags & ~(VK_QUEUE_TRANSFER_BIT | ...)` near line 1777 (source: `git show upstream/petafab:src/NoGraphicsAPI.cpp`, 2026-11-30).
- A3: the worktree `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/clang-warnings` is on `clang-warnings` at `704ff0d` and clean (source: `git worktree list`, 2026-11-30).

- [ ] **Step 1: Check the worktree**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/clang-warnings
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse clang-warnings pre-petafab/clang-warnings
```

Expected: no status lines, `clang-warnings`, and two equal shas. Otherwise stop and report.

- [ ] **Step 2: Measure the RED value on `petafab`**

```bash
B=$(mktemp -d /tmp/nga-petafab.XXXX)
git -C /home/hoho/katsepolygon/forks/NoGraphicsAPI worktree add -q --detach "$B/src" petafab
cmake -S "$B/src" -B "$B/red" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/red.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/red" --target NoGraphicsAPI > "$B/red.build" 2>&1; echo build=$?
grep -cE 'NoGraphicsAPI\.cpp:[0-9]+:[0-9]+: warning: .*(Wsign-conversion|Wunneeded-internal-declaration|Wunused-const-variable)' "$B/red.build"
echo "B=$B"
```

Expected: `cfg=ok`, `build=0`, and `3`. Keep `B` for step 5.

- [ ] **Step 3: Rebase the topic**

```bash
GIT_EDITOR=true git -C "$W" rebase --onto petafab main clang-warnings
git -C "$W" log --oneline petafab..clang-warnings
```

Expected: `Successfully rebased and updated refs/heads/clang-warnings.`, then 3 lines with the subjects `fix(vulkan): keep assert-only declarations quiet in Release builds`, `fix(vulkan): keep the transfer-queue mask unsigned` and `fix(tests): match the %llu format to uint64 operands`.

If the rebase stops at a conflict, run `git -C "$W" rebase --abort`, then stop and report the conflict. A1 said that none exists, so a conflict means `petafab` moved.

- [ ] **Step 4: Compare the replayed commits with the old ones**

```bash
git -C "$W" range-diff main..pre-petafab/clang-warnings petafab..clang-warnings
```

Expected: 3 pairs, each marked `=` or `!`. A `!` pair may differ only in diff context lines (`@@` hunks of unchanged code). A changed `+` or `-` line means that the rebase changed the fix itself. Then stop and report.

- [ ] **Step 5: Measure the GREEN value**

```bash
cmake -S "$W" -B "$B/green" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/green.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/green" --target NoGraphicsAPI > "$B/green.build" 2>&1; echo build=$?
grep -cE 'NoGraphicsAPI\.cpp:[0-9]+:[0-9]+: warning: .*(Wsign-conversion|Wunneeded-internal-declaration|Wunused-const-variable)' "$B/green.build"
```

Before (step 2): `3`. After: `0`, with `cfg=ok` and `build=0`.

- [ ] **Step 6: Run the two tests that the topic touches**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_multithreading test_texture_upload_tiles > "$B/dbg.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(multithreading|texture_upload_tiles)$' --timeout 120 2>&1 | grep -E 'tests passed|Failed|\*\*\*'
```

Expected: `cfg=ok`, `build=0`, and `100% tests passed, 0 tests failed out of 2`.

- [ ] **Step 7: Clean up and record**

```bash
git -C /home/hoho/katsepolygon/forks/NoGraphicsAPI worktree remove --force "$B/src"
tmp-rm "$B"
```

Append to the bd task notes: the output of step 4, the counts of steps 2 and 5, and the new tip `git rev-parse clang-warnings`. No commit: the rebase wrote the commits.

---

### Task 3: Replay `device-lost` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `device-lost` holds its commits on top of `petafab`, with its conflicts in `src/NoGraphicsAPI.cpp` and `tests/startup_failures_test.cpp` resolved by the adaptation rule.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab device-lost` exits 0. `git range-diff main..pre-petafab/device-lost petafab..device-lost` is in the bd task notes, with the reason for each changed or dropped commit.
- In a Debug build of the topic, `ctest -R '^test_startup_failures'` passes.
- The topic diff `git diff petafab device-lost` holds no `storage_input_output16` and no file `examples/NoGraphicsAPI_slang.cmake`.
- Where `petafab`'s startup reporting (`1d734a6`) already reports a case that a topic commit added, that commit is dropped or narrowed, with the reason recorded.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/startup_failures_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/device-lost` (source: Task 1 Produces).
- Produces: branch `device-lost` based on `petafab`. Its lost-device reports from submit and the waits keep the behavior that `test_startup_failures_device_lost_*` checks.

**Assumptions:**
- A1: the worktree for this topic is `.worktrees/queue-device-lost` (detached) or none: no worktree holds the branch `device-lost` (source: `git worktree list`, 2026-11-30). The task creates `.worktrees/device-lost` with `git worktree add` when none holds it.
- A2: the topic has 2 commits on `main` (source: `git rev-list --count main..device-lost`, 2026-11-30).

---

### Task 4: Replay `linux-wsi` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `linux-wsi` holds its commits on top of `petafab`, with its conflicts in `docs/vulkan-support.md`, `src/NoGraphicsAPI.cpp` and `tests/startup_failures_test.cpp` resolved.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab linux-wsi` exits 0. The range-diff against `pre-petafab/linux-wsi` is in the bd task notes, with the reason for each changed or dropped commit.
- In a Debug build of the topic, `ctest -R '^test_startup_failures'` passes, `test_startup_failures_present` and `test_startup_failures_validation_forwarding` included.
- Each topic commit is compared with `petafab`'s startup reporting (`1d734a6`) and vsync (`8b810da`). A commit that they make redundant is dropped, with its reason recorded. Where the Linux surface path does not honor `DeviceDesc::vsync`, the task files a bead under nga-col and adds no code for it.
- The topic diff holds no `storage_input_output16` and no file `examples/NoGraphicsAPI_slang.cmake`.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp`
- Modify: `docs/vulkan-support.md`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/startup_failures_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/linux-wsi` (source: Task 1 Produces). `DeviceDesc::vsync`, `set_swapchain_vsync` (source: existing on `petafab`, `8b810da`).
- Produces: branch `linux-wsi` based on `petafab`. The Linux WSI callback API of the topic, unchanged in name and signature unless `petafab` forces a change, recorded in the commit message.

**Assumptions:**
- A1: the worktree `.worktrees/linux-wsi` holds `linux-wsi` (source: `git worktree list`, 2026-11-30).
- A2: the topic has 12 commits on `main` (source: `git rev-list --count main..linux-wsi`, 2026-11-30).

---

### Task 5: Replay `pr/16-fixes` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `pr/16-fixes` holds the PR #16 code commits and the local fixes on top of `petafab`, with every use of `storage_input_output16` removed, `examples/device_info/device_info.cpp` included.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab pr/16-fixes` exits 0. The range-diff against `pre-petafab/pr/16-fixes` is in the bd task notes.
- `git grep -n storage_input_output16 pr/16-fixes` prints nothing. Before (on `pre-petafab/pr/16-fixes`): at least the lines in `include/NoGraphicsAPI/NoGraphicsAPI.hpp`, `tests/api_test.cpp` and `examples/device_info/device_info.cpp`.
- The device diagnostics report no capability that `petafab` removed.
- In a Debug build of the topic, `ctest -R '^test_(device_info|device_info_format|api)$'` passes.
- An examples build of the topic compiles `examples/device_info/device_info.cpp`.

**Files (expected):**
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp`
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `examples/device_info/device_info.cpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/api_test.cpp`
- Modify: `tests/device_info_test.cpp`
- Modify: `tests/device_info_format_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/pr/16-fixes` (source: Task 1 Produces).
- Produces: branch `pr/16-fixes` based on `petafab`. The device diagnostics API of PR #16, with its capability list matched to `petafab`'s `DeviceCaps`.

**Assumptions:**
- A1: the worktree `.worktrees/pr16-fixes` holds `pr/16-fixes` (source: `git worktree list`, 2026-11-30).
- A2: `main` is an ancestor of `pr/16-fixes`, and the topic has 6 commits on `main` (source: `git merge-base --is-ancestor`, `git rev-list --count`, 2026-11-30).
- A3: the frozen branch `pr/16-device-diagnostics` does not move (source: `CLAUDE.md`).

---

### Task 6: Replay `debug-utils` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `debug-utils` holds its commits on top of `petafab`, with its conflicts in `docs/vulkan-support.md` and `src/NoGraphicsAPI.cpp` resolved, and object names and command labels still on in builds with `NDEBUG`.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab debug-utils` exits 0. The range-diff against `pre-petafab/debug-utils` is in the bd task notes.
- `ctest -R '^test_debug_utils$'` passes in a Debug build and in a Release build of the topic.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp`
- Modify: `docs/vulkan-support.md`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/debug_utils_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/debug-utils` (source: Task 1 Produces).
- Produces: branch `debug-utils` based on `petafab`. `set_debug_name` and `begin_debug_label` with their current signatures.

**Assumptions:**
- A1: the worktree `.worktrees/debug-utils` holds `debug-utils` (source: `git worktree list`, 2026-11-30).
- A2: on `petafab`, the instance-layer code near `max_instance_layers` is still inside `#if !defined(NDEBUG)` (source: `git show upstream/petafab:src/NoGraphicsAPI.cpp`, 2026-11-30). The topic moves debug utils out of that guard.

---

### Task 7: Replay `surface-formats` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `surface-formats` holds its commits on top of `petafab`, with its conflict in `tests/startup_failures_test.cpp` resolved, or is reduced to the commits that `petafab` does not cover.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab surface-formats` exits 0. The range-diff against `pre-petafab/surface-formats` is in the bd task notes.
- `petafab`'s swapchain setup, with `set_swapchain_format` and `set_swapchain_vsync`, queries the surface formats once, or the topic makes it do so. A short driver list does not fail the setup.
- In a Debug build of the topic, `ctest -R '^test_startup_failures'` passes.
- When `petafab` already covers every commit of the topic, the branch equals `petafab`, the bd task notes say so, and Task 13 records the empty topic in the `CLAUDE.md` table.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `tests/startup_failures_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/surface-formats` (source: Task 1 Produces).
- Produces: branch `surface-formats` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/surface-formats` holds `surface-formats` (source: `git worktree list`, 2026-11-30).
- A2: the topic has 3 commits on `main` (source: `git rev-list --count main..surface-formats`, 2026-11-30).

---

### Task 8: Replay `calibrated-timestamps` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `calibrated-timestamps` holds its commits on top of `petafab`, with its conflicts in `src/NoGraphicsAPI.cpp` and `tests/CMakeLists.txt` resolved, and with its Metal definition of `calibrate_timestamps` kept under the Metal rule of the Global Constraints.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab calibrated-timestamps` exits 0. The range-diff against `pre-petafab/calibrated-timestamps` is in the bd task notes.
- In a Debug build of the topic, `ctest -R '^test_(timestamp_calibration|api)$'` passes.
- `git grep -n 'calibrate_timestamps(' calibrated-timestamps -- src/NoGraphicsAPIMetal.mm` prints one definition. The Metal record follows the Metal rule of the Global Constraints: a commit message when the definition was adapted or stubbed, the bd task notes when it applied unchanged.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `src/NoGraphicsAPIMetal.mm`
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/api_test.cpp`
- Modify: `tests/timestamp_calibration_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/calibrated-timestamps` (source: Task 1 Produces).
- Produces: branch `calibrated-timestamps` based on `petafab`. `[[nodiscard]] TimestampCalibration calibrate_timestamps(Device* device) noexcept` and `DeviceCaps::calibrated_timestamps`, unchanged.

**Assumptions:**
- A1: the worktree `.worktrees/calibrated-timestamps` holds `calibrated-timestamps` (source: `git worktree list`, 2026-11-30).
- A2: the spec of the topic is `2026-10-26-calibrated-timestamps-design.md` on branch `plans`, section "Metal backend".

---

### Task 9: Replay `imgui-backend` onto `petafab`

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `imgui-backend` holds its commits on top of `petafab`. Its Slang build moves to a fork file `cmake/NoGraphicsAPI_slang_flags.cmake` that includes upstream's `cmake/NoGraphicsAPIShaders.cmake`, and its roots honor `DeviceCaps::root_alignment`.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab imgui-backend` exits 0. The range-diff against `pre-petafab/imgui-backend` is in the bd task notes.
- `git ls-tree imgui-backend examples/NoGraphicsAPI_slang.cmake` prints nothing.
- `git diff petafab imgui-backend -- cmake/NoGraphicsAPIShaders.cmake tools/compile_shader.py` prints nothing: the topic does not edit upstream's file or its packaging script.
- `cmake/NoGraphicsAPI_slang_flags.cmake` includes upstream's file, reads `examples/NoGraphicsAPI_slang_flags.txt` and exports `NOGRAPHICSAPI_SLANG_FLAGS_spirv`, `NOGRAPHICSAPI_SLANG_FLAGS_common` and `NOGRAPHICSAPI_SLANG_FLAGS_spirv_val` with the values that they have on `pre-petafab/imgui-backend`. `tests/CMakeLists.txt` and `examples/CMakeLists.txt` include it. `docs/imgui.md` names it.
- `tools/write_imgui_spirv.py` and `tools/check_root_layouts.py` are unchanged against `pre-petafab/imgui-backend`, except comments that name `NoGraphicsAPI_slang.cmake`. Those comments, and the first line of `examples/NoGraphicsAPI_slang_flags.txt`, name `cmake/NoGraphicsAPI_slang_flags.cmake` instead.
- The commit message that adds the fork file lists each difference between upstream's Slang flags and the flag file, or says that none exists.
- `utility/src/imgui_impl_nographicsapi.cpp` allocates each root with `BumpAllocator::allocate_root`, and the backend's `BumpAllocator` gets `DeviceCaps::root_alignment`.
- With `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON`, `ctest -R '^test_(imgui_|root_layouts)'` passes in a Debug build of the topic.

**Files (expected):**
- Create: `cmake/NoGraphicsAPI_slang_flags.cmake`
- Modify: `tests/CMakeLists.txt`
- Modify: `examples/CMakeLists.txt`
- Modify: `utility/src/imgui_impl_nographicsapi.cpp`
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`
- Modify: `docs/imgui.md`
- Modify: `tests/imgui_backend_test.cpp`
- Modify: `tools/write_imgui_spirv.py` (comments only)
- Modify: `tools/check_root_layouts.py` (comments only)
- Modify: `examples/NoGraphicsAPI_slang_flags.txt` (first line only)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/imgui-backend` (source: Task 1 Produces). `NoGraphicsAPI_compile_slang`, `NOGRAPHICSAPI_SLANGC`, `NOGRAPHICSAPI_SPIRV_VAL` from `cmake/NoGraphicsAPIShaders.cmake` (source: existing on `petafab`, `2075d4a`). `BumpAllocator(GpuCpuRange<byte> storage, uint64 root_alignment = 256)`, `GpuCpuRange<byte> BumpAllocator::allocate_root(uint64 byte_size)`, `DeviceCaps::root_alignment` (source: existing on `petafab`, `d6e671b`).
- Produces: branch `imgui-backend` based on `petafab`. The CMake file `cmake/NoGraphicsAPI_slang_flags.cmake` with the three exported variables above. The backend API `ImGui_ImplNoGraphicsAPI_*`, unchanged in name and signature.

**Assumptions:**
- A1: the worktree `.worktrees/imgui-backend` holds `imgui-backend` (source: `git worktree list`, 2026-11-30).
- A2: the backend writes its roots with `bump.allocate<ImGuiNgaRoot>()` in `utility/src/imgui_impl_nographicsapi.cpp` (source: code-reality review of the spec, 2026-11-30).
- A3: on `pre-petafab/imgui-backend`, `examples/NoGraphicsAPI_slang.cmake` reads `examples/NoGraphicsAPI_slang_flags.txt` and sets the three `NOGRAPHICSAPI_SLANG_FLAGS_*` variables (source: zoom-out review of the spec, 2026-11-30).

---

### Task 10: Recreate `presentation-device-lost` on the replayed parents

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `presentation-device-lost` is a merge of the replayed `linux-wsi` and `device-lost`, plus its own commits replayed on top.

**Acceptance criteria:**
- `linux-wsi` and `device-lost` are both ancestors of `presentation-device-lost`, and `pre-petafab/linux-wsi` is not.
- The own commits are `git rev-list --reverse --no-merges pre-petafab/presentation-device-lost --not pre-petafab/linux-wsi pre-petafab/device-lost` (2 commits on 2026-11-30). Each is replayed or dropped with its reason in the bd task notes.
- `git rerere status` prints nothing after the merge, and each file that rerere resolved passed the rerere check of the Global Constraints.
- In a Debug build, `ctest -R '^test_startup_failures'` passes.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `tests/startup_failures_test.cpp`
- Modify: `docs/vulkan-support.md`

**Interfaces:**
- Consumes: branches `linux-wsi` (Task 4 Produces) and `device-lost` (Task 3 Produces). Tag `pre-petafab/presentation-device-lost` (Task 1 Produces).
- Produces: branch `presentation-device-lost` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/presentation-device-lost` holds the branch (source: `git worktree list`, 2026-11-30).
- A2: the branch was built as a merge of `device-lost` into a `linux-wsi` base (source: `git log --merges`, first merge `0f7bbcd merge: device-lost into presentation-device-lost`).

---

### Task 11: Recreate `presentation-pr/16` on the replayed parents

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `presentation-pr/16` is a merge of the replayed `linux-wsi` and `pr/16-fixes`, plus its own commits replayed on top.

**Acceptance criteria:**
- `linux-wsi` and `pr/16-fixes` are both ancestors of `presentation-pr/16`, and neither `pre-petafab/linux-wsi` nor `pre-petafab/pr/16-fixes` is.
- The own commits are `git rev-list --reverse --no-merges pre-petafab/presentation-pr/16 --not pre-petafab/linux-wsi pre-petafab/pr/16-fixes` (2 commits on 2026-11-30). Each is replayed or dropped with its reason in the bd task notes.
- `git rerere status` prints nothing after the merge, and each file that rerere resolved passed the rerere check of the Global Constraints. The file that holds the joint `present_case` (nga-col.33) is checked against the merge message of `65cf2ad`, whether or not rerere touched it.
- In a Debug build, `ctest -R '^test_(startup_failures|device_info)'` passes, `test_startup_failures_present_ext_swapchain_maintenance1` included.

**Files (expected):**
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/api_test.cpp`
- Modify: `tests/startup_failures_test.cpp`
- Modify: `docs/vulkan-support.md`

**Interfaces:**
- Consumes: branches `linux-wsi` (Task 4 Produces) and `pr/16-fixes` (Task 5 Produces). Tag `pre-petafab/presentation-pr/16` (Task 1 Produces).
- Produces: branch `presentation-pr/16` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/presentation-pr16` holds the branch (source: `git worktree list`, 2026-11-30).
- A2: the first merge is `36031e8 merge: pr/16-fixes into presentation-pr/16` (source: `git log --merges`, 2026-11-30).

---

### Task 12: Recreate `presentation-imgui` on the replayed parents

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** The branch `presentation-imgui` is a merge of the replayed `linux-wsi` and `imgui-backend`, plus its own commits replayed on top, with the SDL3 example built through `cmake/NoGraphicsAPI_slang_flags.cmake`.

**Acceptance criteria:**
- `linux-wsi` and `imgui-backend` are both ancestors of `presentation-imgui`, and neither old tag is.
- The own commits are `git rev-list --reverse --no-merges pre-petafab/presentation-imgui --not pre-petafab/linux-wsi pre-petafab/imgui-backend` (4 commits on 2026-11-30). Each is replayed or dropped with its reason in the bd task notes.
- `git ls-tree presentation-imgui examples/NoGraphicsAPI_slang.cmake` prints nothing.
- `git rerere status` prints nothing after the merge, and each file that rerere resolved passed the rerere check of the Global Constraints.
- With `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON`, `ctest -R '^test_(imgui_|startup_failures)'` passes, and an examples build compiles the target `example_imgui`.

**Files (expected):**
- Modify: `examples/CMakeLists.txt`
- Modify: `src/NoGraphicsAPI.cpp`
- Modify: `tests/startup_failures_test.cpp`
- Modify: `docs/vulkan-support.md`

**Interfaces:**
- Consumes: branches `linux-wsi` (Task 4 Produces) and `imgui-backend` (Task 9 Produces). `cmake/NoGraphicsAPI_slang_flags.cmake` (Task 9 Produces). Tag `pre-petafab/presentation-imgui` (Task 1 Produces).
- Produces: branch `presentation-imgui` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/presentation-imgui` holds the branch (source: `git worktree list`, 2026-11-30).
- A2: the first merge is `910f4a4 merge: imgui-backend into presentation-imgui` (source: `git log --merges`, 2026-11-30).

---

### Task 13: Rebuild `integration` on `petafab`, update `CLAUDE.md`, run the gate

**Status:** tapered — specify at dispatch
**Spec-base:** —

**Deliverable:** `integration` is `petafab` plus `--no-ff` merges of the replayed topics in the sync order (a topic that came out empty in its task gets no merge), plus the `CLAUDE.md` commits, and `CLAUDE.md` names `petafab` as the base of the queue. The gate passes.

**Acceptance criteria:**
- The first parent chain of `integration` starts at `petafab`. `git log --reverse --first-parent --oneline petafab..integration` lists merges in this order: `device-lost`, `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`, `calibrated-timestamps`, `imgui-backend`, `presentation-device-lost`, `presentation-pr/16`, `presentation-imgui`, then the `CLAUDE.md` commits. A topic whose branch equals `petafab` (its task notes say so) is left out of the merges.
- `CLAUDE.md` is carried over in one commit with its content at `pins/integration-<sha>`, and the edits of this plan come in a later commit.
- `git rerere status` printed nothing after each merge, and each file that rerere resolved passed the rerere check of the Global Constraints. A merge conflict was resolved on its topic, and the merge was repeated.
- The message of each topic merge lists each commit that the replay of that topic dropped, with its reason, from the bd notes of the topic's task. For a topic that came out empty, the `CLAUDE.md` commit message lists its drops, and its row in the `CLAUDE.md` table says that `petafab` covers it.
- `CLAUDE.md` has a row for `petafab` ("Mirror of `upstream/petafab`. Base of the queue. Fast-forward only. No fork commits."), each "onto `main`" of the table and the rules reads "onto `petafab`", a new topic starts from `petafab`, the branch check reads `git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'`, and the sync step 1 fast-forwards both `main` and `petafab` and stops on a non-fast-forward of `petafab`. Step 3 replays onto `petafab`, and step 4 replaces `integration` with `petafab`. The sync section says that the base can move back to `main` once `upstream/main` contains the `petafab` tip. The gate section names `petafab` wherever it names the base.
- The branch check prints nothing.
- `git diff petafab integration` holds no `storage_input_output16` and no `examples/NoGraphicsAPI_slang.cmake`.
- The gate of `CLAUDE.md` passes: `suite=0`, `release=0`, and the only `FAILED:` line names `example_window_win32.cpp.o`. If the examples step fails in another file, that is a gate failure: fix it on its topic, or record the new exception in `CLAUDE.md` with its reason and ask the owner.
- `git status --porcelain` in the main checkout prints nothing at the end.

**Files (expected):**
- Modify: `CLAUDE.md`

**Interfaces:**
- Consumes: branch `petafab` and tag `pins/integration-<sha>` (Task 1 Produces). The 11 replayed topic branches (Tasks 2 to 12 Produce).
- Produces: branch `integration` based on `petafab`, ready for the owner's push decision.

**Assumptions:**
- A1: the main checkout is clean (source: Task 1 step 1).
- A2: `CLAUDE.md` exists on no topic and not on `petafab` (source: `git cat-file -e <branch>:CLAUDE.md`, 2026-11-30).
- A3: `git reset --hard` is denied on this host. `git switch -C integration petafab` in the main checkout moves the branch.

---

## Finish

This section replaces Execution Handoff step 10. Run it after Task 13 closes.

1. Report to the owner: the new `integration` sha, the range-diff summary of each topic, each dropped commit with its reason, each Metal stub, and the gate output.
2. Ask the owner before any push. On a yes, push the tags first, in their own `git push origin <tags>`: `pins/integration-<sha>` and the `pre-petafab/*` tags. Then push the new branch `petafab`, then `--force-with-lease` each rewritten topic and `integration`.
3. File one bead in torus-engine (`~/katsepolygon/torus-engine`, under its project epic for the NoGraphicsAPI fork, or its triage epic): move `TORUS_NGA_TAG` in `cmake/NoGraphicsApi.cmake` to the new `integration` sha, and allocate each bound root through `BumpAllocator::allocate_root` or to `DeviceCaps::root_alignment` (`src/Gpu/FrameRing.cpp` builds the `BumpAllocator`). Name the torus-engine spec `docs/superpowers/specs/2026-10-16-nographicsapi-integration-branch-design.md` as superseded on the rewrite model by the fork's `CLAUDE.md`.
4. Tell the owner that `experiments/path-trace-triangle` stops configuring from this checkout once Task 13 moves `integration`. Until its fix lands, it builds from the frozen copy: configure it with `-DNOGRAPHICSAPI_DIR=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pre-petafab-integration`. Its fix is one line: include `cmake/NoGraphicsAPI_slang_flags.cmake` in place of `examples/NoGraphicsAPI_slang.cmake`. The fix session sets `NOGRAPHICSAPI_DIR` back to this checkout, or uses a fresh build directory, because the `-D` value stays in the CMake cache. File a bead there if that project has a bd. Otherwise give the owner the line. After the fix configures against this checkout, this fork removes the frozen worktree with `git worktree remove .worktrees/pre-petafab-integration`. The tag stays. Until then, the epic stays open with that removal in its notes.
5. If the owner kept the `examples/` work of Task 1 step 1 on a scratch branch, file a bead under nga-col for a new topic. It starts from `petafab` and joins the queue, the order lists and the `CLAUDE.md` table.
6. `bd close` the epic after the push, or leave it open with the state in its notes when the owner holds the push.
