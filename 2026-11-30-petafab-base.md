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

- The adaptation rule of `CLAUDE.md`: when a replay conflicts, keep `petafab`'s API and edit the patch to match. Never put back an API, a field, a file or a signature that `petafab` removed. Named case: `examples/NoGraphicsAPI_slang.cmake`. `petafab` keeps `DeviceCaps::storage_input_output16` (amended 2026-12-01, owner decision).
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
- Inherited failure (bug nga-col.45, amended 2026-12-01, owner decision): on `petafab`, `test_startup_failures` fails 2 checks, `available and optional extensions are omitted from the diagnostic` and `all missing required extensions are listed`, because its stub extensions have `specVersion` 0. A topic task that runs `test_startup_failures` passes when its only `FAIL:` lines are these 2. The topic `upstream-test-fixes` (Task 14) fixes them, and Task 13's gate passes without this exception.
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

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `device-lost` holds its commits on top of `petafab`, with its conflicts in `src/NoGraphicsAPI.cpp` and `tests/startup_failures_test.cpp` resolved by the adaptation rule.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab device-lost` exits 0. `git range-diff main..pre-petafab/device-lost petafab..device-lost` is in the bd task notes, with the reason for each changed or dropped commit.
- In a Debug build of the topic, `ctest -R '^test_startup_failures'` passes. The 2 inherited checks of bug nga-col.45 do not count (Global Constraints, "Inherited failure").
- The topic diff `git diff petafab device-lost` holds no `storage_input_output16` and no file `examples/NoGraphicsAPI_slang.cmake`.
- Where `petafab`'s startup reporting (`1d734a6`) already reports a case that a topic commit added, that commit is dropped or narrowed, with the reason recorded.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (through the rebase; conflict in `715bbbd`, in `submit_commands`)
- Modify: `tests/CMakeLists.txt` (through the rebase; applies with no conflict)
- Modify: `tests/startup_failures_test.cpp` (through the rebase; conflict in `715bbbd`; `937c2d4` applies with no conflict)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/device-lost` (source: Task 1 Produces).
- Produces: branch `device-lost` based on `petafab`. Its lost-device reports from submit and the waits keep the behavior that `test_startup_failures_device_lost_*` checks.

**Assumptions:**
- A1: the worktree for this topic is `.worktrees/queue-device-lost` (detached) or none: no worktree holds the branch `device-lost` (source: `git worktree list`, 2026-11-30). The task creates `.worktrees/device-lost` with `git worktree add` when none holds it.
- A2: the topic has 2 commits on `main` (source: `git rev-list --count main..device-lost`, 2026-11-30).
- A3: the rebase stops only at `715bbbd`, with one conflict block in `src/NoGraphicsAPI.cpp` and one in `tests/startup_failures_test.cpp`. `tests/CMakeLists.txt` and `937c2d4` apply with no conflict (source: trial rebase of `937c2d4` onto `0e1ef38` with rerere off, 2026-12-01).
- A4: `petafab` reports a lost device at none of the 7 sites that `715bbbd` moves to `require_vk`, and `1d734a6` changes only the startup report of missing extensions (source: `git grep` of the 7 `require_vk` calls on `petafab`, `git show 1d734a6`, 2026-12-01).

- [ ] **Step 1: Check the refs and make the scratch directory**

```bash
R=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$R/.worktrees/device-lost
git -C "$R" rev-parse device-lost pre-petafab/device-lost petafab
git -C "$R" rev-list --count main..device-lost
git -C "$R" merge-base --is-ancestor petafab device-lost; echo "based=$?"
git -C "$R" worktree list --porcelain | grep -cx 'branch refs/heads/device-lost'
test -e "$W" && echo "exists: $W" || echo "absent"
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: `937c2d442f579ba7299357f82d634e072330b93a` twice, then `0e1ef38dc43bfed5015d9828d85096121b128630`, then `2`, `based=1`, `0`, `absent`, and the `B=` line. Otherwise stop and report. `based=1` is the RED value of the first acceptance criterion. Every later step uses `R`, `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Create the worktree of the topic**

```bash
git -C "$R" worktree add -q "$W" device-lost
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" status --porcelain
```

Before (step 1): `absent`. After: `device-lost`, and no status lines.

- [ ] **Step 3: Measure the RED values of the third acceptance criterion**

```bash
git -C "$W" diff petafab device-lost | grep -c storage_input_output16
git -C "$W" diff --name-only petafab device-lost | grep -cx 'examples/NoGraphicsAPI_slang.cmake'
```

Expected: `12` and `1`. The topic still sits on `main`, so its diff against `petafab` carries every difference between `main` and `petafab`. Step 10 measures the same two commands after the rebase.

- [ ] **Step 4: Start the rebase**

```bash
GIT_EDITOR=true git -C "$W" rebase --onto petafab main device-lost
git -C "$W" status --porcelain
```

Expected: the rebase stops at `Rebasing (1/2)` with `CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp`, `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp` and `error: could not apply 715bbbd... fix(vulkan): report a lost device from submit and the waits`. `tests/CMakeLists.txt` auto-merges. This clone has `rerere.enabled`, so git also prints `Recorded preimage for '<file>'` for each of the two files, or `Resolved '<file>' using previous resolution.` Either is fine: step 7 checks the result. The status prints exactly these 3 lines:

```
UU src/NoGraphicsAPI.cpp
M  tests/CMakeLists.txt
UU tests/startup_failures_test.cpp
```

If another file is conflicted, run `git -C "$W" rebase --abort`, then stop and report: `petafab` moved since this step was written.

- [ ] **Step 5: Resolve `src/NoGraphicsAPI.cpp` in commit `715bbbd`**

The conflict is the `vkQueueSubmit2` call at the end of `submit_commands`. `petafab` (`2075d4a`) gave `submit_commands` a parameter `VkFence fence = VK_NULL_HANDLE` and passes it to `vkQueueSubmit2`. The present path passes its present fence there when the device has no swapchain maintenance. The topic replaces `assert_vk` with `require_vk` on the same call. The resolution keeps `petafab`'s `fence` argument and the topic's `require_vk`.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
python3 - "$W/src/NoGraphicsAPI.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 7')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 715bbbd ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 715bbbd ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
assert ours == '    assert_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence));\n', 'the petafab side is not the one this step was written for'
assert theirs == '    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, VK_NULL_HANDLE), "vkQueueSubmit2");\n', 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + '    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence), "vkQueueSubmit2");\n' + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
```

Before: `3`. Then `resolved`. After: `0`. If an `AssertionError` prints, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0` and the script prints `no conflict markers`. Then go on: step 7 checks that resolution.

- [ ] **Step 6: Resolve `tests/startup_failures_test.cpp` in commit `715bbbd`**

`petafab` adds the function `optional_capabilities` after `pipeline_failures`. The topic adds its device-lost case at the same place: `lost_operation`, `receive_device_lost`, `arm_lost`, `lost_without_stop` and `device_lost_case`. git pairs the closing braces of the two last functions, so the block holds each side without its final `}`. The resolution keeps both: `petafab`'s function first, closed by `}` and one blank line, then the topic's functions, which the shared `}` after the block closes.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 7')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 715bbbd ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 715bbbd ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
assert s[:start].endswith('    unchanged(before);\n}\n\n'), 'the line before the block is not the end of pipeline_failures'
assert s[end_line:].startswith('}\n\n#if defined(_WIN32)\n'), 'the line after the block is not the shared closing brace'
assert ours.startswith('void optional_capabilities(gpu::Device* device) noexcept\n{\n') and ours.endswith('    hide_optional_features = false;\n'), 'the petafab side is not the one this step was written for'
assert theirs.startswith('const char* lost_operation = nullptr;\n') and theirs.endswith('    fprintf(stderr, "FAIL: unknown device-lost operation %s\\n", operation);\n    return 1;\n'), 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + ours + '}\n\n' + theirs + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
```

Before: `3`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 7 checks it.

- [ ] **Step 7: Check both resolutions against the old commit**

```bash
git -C "$W" add src/NoGraphicsAPI.cpp tests/startup_failures_test.cpp
git -C "$W" status --porcelain
diff --old-line-format='< %L' --new-line-format='> %L' --unchanged-line-format='' \
     <(git -C "$W" show --format= 715bbbd | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ')
```

Before the `git add`, the index holds the two files as unmerged, and the comparison prints far more lines. After: the status prints `M  src/NoGraphicsAPI.cpp`, `M  tests/CMakeLists.txt` and `M  tests/startup_failures_test.cpp`, and the comparison prints exactly these 4 lines, the old ones marked `<` and the replayed ones `>`:

```
< -    assert_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, VK_NULL_HANDLE));
< +    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, VK_NULL_HANDLE), "vkQueueSubmit2");
> -    assert_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence));
> +    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence), "vkQueueSubmit2");
```

Every other added and removed line of the replayed commit equals one of `715bbbd`, in all three files. The only change to the fix is `petafab`'s `fence` argument. If the comparison prints anything else, do not commit: run `git -C "$W" rebase --abort`, then stop and report the output.

- [ ] **Step 8: Commit the resolved commit and finish the rebase**

```bash
cat > "$B/msg1" <<'EOF'
fix(vulkan): report a lost device from submit and the waits

submit, wait_timeline, read_timestamps, wait_idle and the presentation
fence and semaphore waits used assert_vk. That never calls the error
callback, aborts in debug builds and ignores the failure under NDEBUG,
so a release build kept running on a lost device. require_vk reports
the failure as fatal and stops in every build, as the acquire and
present paths already do.

test_startup_failures --device-lost <vkFunction> injects
VK_ERROR_DEVICE_LOST at the headless sites.

Replayed onto petafab (nga-col.43.3). Resolved src/NoGraphicsAPI.cpp:
petafab gives submit_commands a VkFence fence parameter and passes it
to vkQueueSubmit2 in place of VK_NULL_HANDLE. The resolution keeps
petafab's fence argument and reports the result through require_vk.
Resolved tests/startup_failures_test.cpp: petafab adds
optional_capabilities after pipeline_failures, where this commit adds
the device-lost case. The resolution keeps both, petafab's function
first.

Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01XFn3qXaiFmpUoC3GCLW95y
EOF
git -C "$W" commit -F "$B/msg1"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

The message is the original message of `715bbbd` with one paragraph added before its trailers. Expected: the commit prints `[detached HEAD <sha>] fix(vulkan): report a lost device from submit and the waits`. The rebase applies `(2/2)` with no conflict and prints `Successfully rebased and updated refs/heads/device-lost.` Then no status lines, and `device-lost`. A conflict at `(2/2)`: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 9: Compare the replayed commits with the old ones**

```bash
git -C "$W" merge-base --is-ancestor petafab device-lost; echo "based=$?"
git -C "$W" log --oneline petafab..device-lost
git -C "$W" range-diff main..pre-petafab/device-lost petafab..device-lost > "$B/range-diff.txt"
grep -E '^[0-9-]+: ' "$B/range-diff.txt"
pm() { git -C "$W" show --format= "$1" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
diff --old-line-format='< %L' --new-line-format='> %L' --unchanged-line-format='' <(pm 715bbbd) <(pm device-lost~1) > "$B/pair1.diff"; echo "pair1=$?"
cat "$B/pair1.diff"
if diff <(pm 937c2d4) <(pm device-lost) > /dev/null; then echo "same 937c2d4"; else echo "FAIL: 937c2d4 changed"; fi > "$B/pair2.txt"
cat "$B/pair2.txt"
git -C "$W" diff --stat petafab device-lost | tail -1
git -C "$W" diff --stat main pre-petafab/device-lost | tail -1
```

Before (step 1): `based=1`. After: `based=0`. The log prints 2 lines, newest first: `test(vulkan): skip the timestamp device-lost case without timestamps` and `fix(vulkan): report a lost device from submit and the waits`. The range-diff pairs both commits: `1:  715bbbd ! 1:  <sha> fix(vulkan): report a lost device from submit and the waits` and `2:  937c2d4 = 2:  <sha> test(vulkan): skip the timestamp device-lost case without timestamps`. The `!` comes from the `fence` argument, from moved context and from the paragraph added to the message. `pair1=1`, and `$B/pair1.diff` holds the same 4 lines as step 7. Then `same 937c2d4`. The two `--stat` lines are equal: `3 files changed, 104 insertions(+), 12 deletions(-)`. Any other pair diff, a `FAIL:` line or two different `--stat` lines mean that the replay changed the fix: stop and report.

- [ ] **Step 10: Check the third and the fourth acceptance criteria**

```bash
git -C "$W" diff petafab device-lost | grep -c storage_input_output16
git -C "$W" diff --name-only petafab device-lost | grep -cx 'examples/NoGraphicsAPI_slang.cmake'
git -C "$W" diff --name-only petafab device-lost
P='require_vk\(vk(QueueSubmit2|WaitSemaphores|GetQueryPoolResults|DeviceWaitIdle|WaitForFences)\(|require_vk\(result, "vkGetFenceStatus"\)'
git -C "$W" grep -cE "$P" petafab -- src/NoGraphicsAPI.cpp; echo "petafab_sites=$?"
git -C "$W" grep -cE "$P" device-lost -- src/NoGraphicsAPI.cpp
git -C "$W" grep -n 'assert_vk(vkQueueWaitIdle' device-lost -- src/NoGraphicsAPI.cpp | tee "$B/gap.txt"
```

Before (step 3): `12` and `1`. After: `0` and `0`. Then the 3 names `src/NoGraphicsAPI.cpp`, `tests/CMakeLists.txt`, `tests/startup_failures_test.cpp`. The `petafab` grep prints nothing and `petafab_sites=1`, and the `device-lost` grep prints `device-lost:src/NoGraphicsAPI.cpp:7`. So `petafab`, `1d734a6` included, reports a lost device at none of the 7 sites of `715bbbd`, and no commit is dropped or narrowed. The last command prints one line, `device-lost:src/NoGraphicsAPI.cpp:<line>:        assert_vk(vkQueueWaitIdle(device->queues[0].queue));`. That is `petafab`'s `retire_swapchain_handle` (`fc868bb`), a wait that the topic does not cover. By the Global Constraint "Fix the replay, add no feature", this task does not fix it: step 15 records it for a bead.

- [ ] **Step 11: Run `test_startup_failures` in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target NoGraphicsAPI test_startup_failures > "$B/dbg.build" 2>&1; echo build=$?
timeout -k 5 400 ctest --test-dir "$B/dbg" -R '^test_startup_failures' --timeout 120 -V > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'Test +#[0-9]+: ' "$B/dbg.ctest"
grep -E '^[0-9]+: FAIL: ' "$B/dbg.ctest" | grep -cvE '^[0-9]+: FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \['
grep -cE '^[0-9]+: FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' "$B/dbg.ctest"
grep -E '^[0-9]+: (PASS|SKIP): |Startup failure returns and cleanup:|tests passed' "$B/dbg.ctest"
```

Before: `petafab` has no device-lost test (`git -C "$W" grep -c test_startup_failures_device_lost_ petafab -- tests/CMakeLists.txt` prints nothing), so on `petafab` the same `ctest -R` selects only `test_startup_failures`. After: `cfg=ok`, `build=0`, and `ctest=8`, because `test_startup_failures` fails on the 2 inherited checks of nga-col.45. The test list prints 5 lines, each with its own `<i>/5 Test #<n>:` prefix: `test_startup_failures` with `***Failed`, then `test_startup_failures_device_lost_vkQueueSubmit2`, `_vkWaitSemaphores`, `_vkGetQueryPoolResults` and `_vkDeviceWaitIdle`, each `Passed`. The count of other `FAIL:` lines is `0`, and the count of the 2 inherited ones is `2`. The last grep prints `<n>: Startup failure returns and cleanup: 2 failures`, the 4 lines `<n>: PASS: <operation> reports a lost device as fatal`, `The following tests passed:` and `80% tests passed, 1 tests failed out of 5`. By the Global Constraint "Inherited failure", this is a pass. A third `FAIL:` line, a device-lost test that did not pass, or a `SKIP:` line: stop and report it.

- [ ] **Step 12: Run the four device-lost cases in a Release build**

`require_vk` matters most where `assert_vk` is a no-op, so the cases run under `NDEBUG` too.

```bash
cmake -S "$W" -B "$B/rel" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_startup_failures > "$B/rel.build" 2>&1; echo build=$?
for op in vkQueueSubmit2 vkWaitSemaphores vkGetQueryPoolResults vkDeviceWaitIdle; do "$B/rel/tests/test_startup_failures" --device-lost "$op"; echo "$op=$?"; done > "$B/rel.cases" 2>&1
cat "$B/rel.cases"
```

Expected: `cfg=ok`, `build=0`, then 8 lines: `PASS: vkQueueSubmit2 reports a lost device as fatal`, `vkQueueSubmit2=0`, and the same pair for `vkWaitSemaphores`, `vkGetQueryPoolResults` and `vkDeviceWaitIdle`. A `FAIL:` line or an exit status other than 0: stop and report it.

- [ ] **Step 13: Prove that the Release case sees the resolved submit line**

The mutant puts `petafab`'s `assert_vk` back on the `vkQueueSubmit2` call that step 5 resolved. Under `NDEBUG` the call then ignores the lost device, and the case reports that `submit` returned. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/rel --target test_startup_failures > /dev/null && $B/rel/tests/test_startup_failures --device-lost vkQueueSubmit2" \
    --expect '^FAIL: vkQueueSubmit2 returned after a lost device without a fatal report$' \
    --edit src/NoGraphicsAPI.cpp '    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence), "vkQueueSubmit2");' \
    '    assert_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence));' ) > "$B/mutate.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate.txt` is `KILLED`, the lines that match `--expect` include `FAIL: vkQueueSubmit2 returned after a lost device without a fatal report`, and the status prints nothing, because `mutate.sh` put the file back. The mutant run built the last binary in `$B/rel`, so no later step uses that build. `SURVIVED` or `WRONG REASON` means that the Release case does not see the submit line: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 14: Give the new worktree its compile database**

`CLAUDE.md`, "clangd": a new worktree gets its own `compile_commands.json`.

```bash
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
( cd "$W" && cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json ); echo "clangd=$?"
test -s "$W/compile_commands.json" && echo "db=ok"
git -C "$W" status --porcelain
```

Before: the new worktree has no `compile_commands.json`. After: `clangd=0`, `db=ok`, and no status lines, because `.gitignore` ignores `/build*/` and `/compile_commands.json`.

- [ ] **Step 15: Record the task in the bd notes**

```bash
{
    echo "Task 3: device-lost replayed onto petafab. New tip: $(git -C "$W" rev-parse device-lost). New worktree: $W, with its compile database."
    echo "Conflicts: 715bbbd only. src/NoGraphicsAPI.cpp: petafab (2075d4a) gives submit_commands a VkFence fence parameter and passes it to vkQueueSubmit2; the resolution keeps the fence and reports the result through require_vk. tests/startup_failures_test.cpp: petafab's optional_capabilities and the topic's device-lost case both insert after pipeline_failures; both kept, petafab's first. tests/CMakeLists.txt and 937c2d4 applied with no conflict."
    echo "Changed: 715bbbd, by petafab's fence argument of vkQueueSubmit2 only (pair diff below). 937c2d4 is unchanged."
    echo "Dropped or narrowed: none. petafab, 1d734a6 included, reports a lost device at none of the 7 sites of 715bbbd: git grep of the 7 require_vk calls prints nothing on petafab and 7 on device-lost. 1d734a6 changes only the startup report of missing extensions."
    echo "Topic diff against petafab: 0 lines with storage_input_output16 (before the rebase 12), no examples/NoGraphicsAPI_slang.cmake (before 1)."
    echo "GAP, for a bead under nga-col (Global Constraint 'Fix the replay, add no feature'; not fixed here): petafab's retire_swapchain_handle (fc868bb) waits with assert_vk(vkQueueWaitIdle(device->queues[0].queue)) when the device has no swapchain maintenance. vkQueueWaitIdle can return VK_ERROR_DEVICE_LOST, and assert_vk aborts in debug builds and ignores it under NDEBUG. main has no such call, so the topic does not cover it. Site: $(cat "$B/gap.txt")"
    echo "range-diff main..pre-petafab/device-lost petafab..device-lost:"
    cat "$B/range-diff.txt"
    echo "Added and removed lines, 715bbbd against its replay:"
    cat "$B/pair1.diff"
    cat "$B/pair2.txt"
    echo "Debug ctest -R '^test_startup_failures' (the 2 FAIL lines are the inherited checks of nga-col.45):"
    grep -E 'Test +#[0-9]+: |^[0-9]+: (FAIL|PASS): |tests passed' "$B/dbg.ctest"
    echo "Release, the four --device-lost cases:"
    cat "$B/rel.cases"
    echo "Release mutant, assert_vk back on vkQueueSubmit2: $(head -1 "$B/mutate.txt")"
} > "$B/note.txt"
( cd "$R" && bd note nga-col.43.3 --file "$B/note.txt" )
```

Expected: `bd note` exits 0. `bd show nga-col.43.3` then shows the note with the range-diff, the 4-line pair diff, `same 937c2d4`, the GAP line and `KILLED`. Name the GAP line in the final report of the task, so that the orchestrator files the bead. No commit: the rebase wrote the commits.

- [ ] **Step 16: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

Expected: `clean`, no status lines, and `device-lost`. The worktree `.worktrees/device-lost` stays: it is the topic's worktree from now on.

---

### Task 4: Replay `linux-wsi` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `linux-wsi` holds its commits on top of `petafab`, with its conflicts in `docs/vulkan-support.md`, `src/NoGraphicsAPI.cpp` and `tests/startup_failures_test.cpp` resolved.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab linux-wsi` exits 0. The range-diff against `pre-petafab/linux-wsi` is in the bd task notes, with the reason for each changed or dropped commit.
- In a Debug build of the topic, `ctest -R '^test_startup_failures'` passes, `test_startup_failures_present` and `test_startup_failures_validation_forwarding` included. The 2 inherited checks of bug nga-col.45 do not count (Global Constraints, "Inherited failure").
- Each topic commit is compared with `petafab`'s startup reporting (`1d734a6`) and vsync (`8b810da`). A commit that they make redundant is dropped, with its reason recorded. Where the Linux surface path does not honor `DeviceDesc::vsync`, the task files a bead under nga-col and adds no code for it.
- The topic diff holds no `storage_input_output16` and no file `examples/NoGraphicsAPI_slang.cmake`.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (through the rebase; conflicts in `89f15d7` and `3b09f06`)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (through the rebase)
- Modify: `docs/vulkan-support.md` (through the rebase; conflicts in `4d74e49` and `7fd2ff9`)
- Modify: `README.md` (through the rebase; `7fd2ff9`, no conflict)
- Modify: `docs/building.md` (through the rebase; `7fd2ff9`, no conflict)
- Modify: `tests/CMakeLists.txt` (through the rebase)
- Modify: `tests/startup_failures_test.cpp` (through the rebase; conflict in `6b67f4f`)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/linux-wsi` (source: Task 1 Produces). `DeviceDesc::vsync`, `set_swapchain_vsync` (source: existing on `petafab`, `8b810da`).
- Produces: branch `linux-wsi` based on `petafab`. The Linux WSI callback API of the topic, unchanged in name and signature unless `petafab` forces a change, recorded in the commit message.

**Assumptions:**
- A1: the worktree `.worktrees/linux-wsi` holds `linux-wsi` (source: `git worktree list`, 2026-11-30).
- A2: the topic has 12 commits on `main` (source: `git rev-list --count main..linux-wsi`, 2026-11-30).
- A3: the replay onto `petafab` `0e1ef38` stops on 5 commits: `89f15d7` and `3b09f06` in `src/NoGraphicsAPI.cpp`, `6b67f4f` in `tests/startup_failures_test.cpp`, `4d74e49` and `7fd2ff9` in `docs/vulkan-support.md`. The other 7 apply with no conflict (source: trial rebase in a detached scratch worktree with rerere off, 2026-12-01).
- A4: the rerere cache of this clone holds no resolution of these 5 conflicts. Its entries that name this topic's code belong to the `presentation-pr/16` joint, and the entries written on 2026-12-01 hold conflicts of other topics (source: the conflict hunks of the 9 preimages under `.git/rr-cache`, 2026-12-01). Other tasks of this epic add entries while it runs. Steps 4, 7, 10, 13 and 16 check a replayed resolution all the same.
- A5: in a Debug build of the replayed topic, `test_startup_failures` fails only the 2 inherited checks of nga-col.45, and `test_startup_failures_present` and `test_startup_failures_validation_forwarding` pass (source: Debug build of the trial replay, 2026-12-01).

- [ ] **Step 1: Check the worktree, measure the RED values and make the scratch directory**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/linux-wsi
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse linux-wsi pre-petafab/linux-wsi
git -C "$W" rev-list --count main..linux-wsi
git -C "$W" rev-parse petafab
git -C "$W" merge-base --is-ancestor petafab linux-wsi; echo "based=$?"
git -C "$W" show petafab:tests/CMakeLists.txt | grep -c 'add_test(NAME test_startup_failures_present '
git -C "$W" diff petafab linux-wsi | grep -c storage_input_output16
git -C "$W" diff --name-only petafab linux-wsi -- examples/NoGraphicsAPI_slang.cmake | wc -l
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: no status lines, `linux-wsi`, two equal shas `a30e42b3f0168f65ee624b0a2a3b0719514052f5`, `12`, `0e1ef38dc43bfed5015d9828d85096121b128630`, `based=1`, `0`, `12`, `1`, and the `B=` line. Otherwise stop and report. `based=1` is the RED value of the first acceptance criterion. The `0` says that `petafab` registers no `test_startup_failures_present`. `12` and `1` are the RED values of the fourth criterion: before the replay, the topic diff against `petafab` undoes `petafab`'s own changes. Every later step uses `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Start the rebase**

```bash
GIT_EDITOR=true git -C "$W" rebase --onto petafab main linux-wsi
git -C "$W" status --porcelain
```

Expected: the rebase stops at `Rebasing (1/12)` with `CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp` and `error: could not apply 89f15d7... feat(wsi): Linux WSI callbacks and surface extent`. This clone has `rerere.enabled`, so git also prints `Recorded preimage for 'src/NoGraphicsAPI.cpp'`, or `Resolved 'src/NoGraphicsAPI.cpp' using previous resolution.` Either is fine: step 4 checks the result. The status prints exactly these 2 lines:

```
M  include/NoGraphicsAPI/NoGraphicsAPI.hpp
UU src/NoGraphicsAPI.cpp
```

If another file is conflicted, run `git -C "$W" rebase --abort`, then stop and report: `petafab` moved since this step was written.

- [ ] **Step 3: Resolve `src/NoGraphicsAPI.cpp` in commit `89f15d7`**

The conflict is in the presentation check of `create_device`. `petafab` (`2075d4a`) made surface maintenance optional and removed the line that reported `VK_KHR_surface_maintenance1 or VK_EXT_surface_maintenance1` as missing. The topic adds a `VK_KHR_win32_surface` check for a device without a `create_surface` callback right above that line, which was context on `main`. The `petafab` side of the block is empty. The resolution keeps the topic side minus its last 2 lines, the maintenance requirement.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
python3 - "$W/src/NoGraphicsAPI.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 4')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 89f15d7 ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 89f15d7 ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
keep = ('        if (!callback_surface && !has_name({instance_extensions, instance_extension_count}, VK_KHR_WIN32_SURFACE_EXTENSION_NAME))\n'
        '            missing_extensions[missing_extension_count++] = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;\n')
drop = ('        if (!khr_surface_maintenance1 && !ext_surface_maintenance1)\n'
        '            missing_extensions[missing_extension_count++] = "VK_KHR_surface_maintenance1 or VK_EXT_surface_maintenance1";\n')
assert ours == '', 'the petafab side is not the one this step was written for'
assert theirs == keep + drop, 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + keep + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
```

Before: `3`. Then `resolved`. After: `0`. If an `AssertionError` prints, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0` and the script prints `no conflict markers`. Then go on to step 4, which checks that resolution.

- [ ] **Step 4: Check the resolution against the old commit**

```bash
git -C "$W" add src/NoGraphicsAPI.cpp
diff <(git -C "$W" show --format= 89f15d7 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`, the comparison prints the lines of `src/NoGraphicsAPI.cpp` and no `same`. After: only `same`. The maintenance lines were context of `89f15d7`, not added lines, so leaving them out changes no added or removed line. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 5: Commit the resolved commit and continue**

```bash
cat > "$B/msg1" <<'EOF'
feat(wsi): Linux WSI callbacks and surface extent

DeviceDesc gains instance_extensions, instance_extension_count,
create_surface, drawable_extent and wsi_user. A non-null create_surface
replaces the Win32 window path, so a Linux consumer (Wayland, X11) creates
the VkSurfaceKHR itself and the device owns it. surface_extent asks
drawable_extent when the surface reports UINT_MAX (Wayland). Null callbacks
keep the Win32 path unchanged.

Split from torus-engine third_party/patches/0001-linux-wsi-callbacks.patch.
This commit builds without the validation commit, so it can go upstream
alone.

Replayed onto petafab (nga-col.43.4). Resolved src/NoGraphicsAPI.cpp:
petafab (2075d4a) makes surface maintenance optional and no longer
reports "VK_KHR_surface_maintenance1 or VK_EXT_surface_maintenance1" as
a missing instance extension. The resolution keeps the VK_KHR_win32_surface
check of this commit for a device without a create_surface callback and
leaves the maintenance requirement out. On main that requirement was
context of this commit, not part of it.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01GoJ5vHqfweLRDiAkcHiej9
EOF
git -C "$W" commit -F "$B/msg1"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `89f15d7` with one paragraph added before its trailers. Expected: the commit prints `[detached HEAD <sha>] feat(wsi): Linux WSI callbacks and surface extent`. The rebase applies `(2/12)` to `(4/12)` with no conflict, then stops at `Rebasing (5/12)` with `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp` and `error: could not apply 6b67f4f... test(wsi): cover Linux presentation, validation=false and forwarding`. The status prints exactly these 2 lines:

```
M  tests/CMakeLists.txt
UU tests/startup_failures_test.cpp
```

A conflict at `(2/12)` to `(4/12)`, or in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 6: Resolve `tests/startup_failures_test.cpp` in commit `6b67f4f`**

The file holds 2 conflict blocks. Block 1: the topic replaces `petafab`'s `TEST_CREATE(vkCreateInstance, ...)` with its own `test_vkCreateInstance`, which records the enabled layers and whether `VK_EXT_debug_utils` is on, and it carries the `TEST_CREATE(vkCreateDevice, ...)` lines of `main`. `petafab` (`8a6e30a`) removed those lines: it defines its own `test_vkCreateDevice` below the macros, which injects the failure and counts the device. The resolution keeps the topic's `test_vkCreateInstance` and its blank line, and drops the topic's 2 `TEST_CREATE(vkCreateDevice, ...)` lines. Block 2: `petafab` (`e71b805`) adds `optional_capabilities` where the topic adds the Linux presentation and validation forwarding cases. Both sides share the closing brace after the block. The resolution keeps both, `petafab`'s function first, closed by its own brace and a blank line.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 7')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n>>>>>>> 6b67f4f ') == 2, 'expected exactly two conflict blocks'
out = []
pos = 0
for block in (1, 2):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 6b67f4f ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    out.append(s[pos:start])
    if block == 1:
        create_device = ('TEST_CREATE(vkCreateDevice, (VkPhysicalDevice physical, const VkDeviceCreateInfo* info, const VkAllocationCallbacks* allocator, VkDevice* device),\n'
                         '    (physical, info, allocator, device), devices)\n')
        assert ours.startswith('TEST_CREATE(vkCreateInstance, ') and len(ours.splitlines()) == 2, 'block 1: the petafab side is not the one this step was written for'
        assert theirs.startswith('VkResult VKAPI_CALL test_vkCreateInstance(') and theirs.endswith('}\n\n' + create_device), 'block 1: the topic side is not the one this step was written for'
        assert 'VkResult VKAPI_CALL test_vkCreateDevice(' in s, 'block 1: petafab no longer defines its own test_vkCreateDevice'
        out.append(theirs[:-len(create_device)])
    else:
        assert ours.startswith('void optional_capabilities(gpu::Device* device) noexcept\n') and ours.endswith('    hide_optional_features = false;\n'), 'block 2: the petafab side is not the one this step was written for'
        assert theirs.startswith('const char* const headless_extensions[]{') and theirs.endswith('    printf("Validation forwarding: %u failures\\n", failures);\n    return failures ? 1 : 0;\n#endif\n'), 'block 2: the topic side is not the one this step was written for'
        assert s[end_line:].startswith('}\n\n#if defined(_WIN32)\n'), 'block 2: the line after the block is not the closing brace this step was written for'
        out.append(ours + '}\n\n' + theirs)
    pos = end_line
out.append(s[pos:])
open(path, 'w').write(''.join(out))
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
```

Before: `6`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 7 checks it.

- [ ] **Step 7: Check the resolution against the old commit**

```bash
git -C "$W" add tests/startup_failures_test.cpp
diff <(git -C "$W" show --format= 6b67f4f | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`: the lines of `tests/startup_failures_test.cpp` and no `same`. After: only `same`. The `TEST_CREATE(vkCreateDevice, ...)` lines were context of `6b67f4f`, so dropping them changes no added or removed line. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 8: Commit the resolved commit and continue**

```bash
cat > "$B/msg5" <<'EOF'
test(wsi): cover Linux presentation, validation=false and forwarding

No Linux test reached the create_surface, drawable_extent and
instance_extensions callbacks, the null-surface failure, the
validation flag, or the forwarding of validation messages.

The present case uses VK_EXT_headless_surface first. When no GPU
presents to it, it uses an unmapped X11 window through libxcb. On
the owner's host, NVIDIA refuses headless presentation and RADV
lacks the required extensions, so only the X11 path presents there.
The case skips with 77 when neither surface works.

The forwarding case submits a probe through vkSubmitDebugUtilsMessageEXT
and skips under NDEBUG. Its ctest entry drops the "NoGraphicsAPI
validation:" failure pattern because the probe prints that prefix.

Replayed onto petafab (nga-col.43.4). Resolved
tests/startup_failures_test.cpp in two places. petafab (8a6e30a) defines
its own test_vkCreateDevice, which injects the failure and counts the
device, so the resolution keeps the test_vkCreateInstance of this commit
and drops the TEST_CREATE(vkCreateDevice, ...) lines that this commit
carried from main. petafab (e71b805) adds optional_capabilities where
this commit adds the Linux presentation and validation forwarding cases.
The resolution keeps both, petafab's function first.

Refs: torus-fqx.5.9

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
EOF
git -C "$W" commit -F "$B/msg5"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `6b67f4f` with one paragraph added before its `Refs:` and `Co-Authored-By:` lines. Expected: the commit prints `[detached HEAD <sha>] test(wsi): cover Linux presentation, validation=false and forwarding`. The rebase stops at `Rebasing (6/12)` with `CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp` and `error: could not apply 3b09f06... fix(wsi): name the Win32 surface extension with a string`. The status prints only `UU src/NoGraphicsAPI.cpp`. A conflict in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 9: Resolve `src/NoGraphicsAPI.cpp` in commit `3b09f06`**

The same place as step 3. The `petafab` side now holds the 2 lines that step 3 kept. The topic side writes them with the string `"VK_KHR_win32_surface"` and carries the maintenance requirement of `main` after them. The resolution keeps the topic side minus its last 2 lines, the maintenance requirement, as in step 3.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
python3 - "$W/src/NoGraphicsAPI.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 10')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 3b09f06 ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 3b09f06 ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
keep = ('        if (!callback_surface && !has_name({instance_extensions, instance_extension_count}, "VK_KHR_win32_surface"))\n'
        '            missing_extensions[missing_extension_count++] = "VK_KHR_win32_surface";\n')
drop = ('        if (!khr_surface_maintenance1 && !ext_surface_maintenance1)\n'
        '            missing_extensions[missing_extension_count++] = "VK_KHR_surface_maintenance1 or VK_EXT_surface_maintenance1";\n')
assert ours == ('        if (!callback_surface && !has_name({instance_extensions, instance_extension_count}, VK_KHR_WIN32_SURFACE_EXTENSION_NAME))\n'
                '            missing_extensions[missing_extension_count++] = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;\n'), 'the petafab side is not the one this step was written for'
assert theirs == keep + drop, 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + keep + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
```

Before: `3`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 10 checks it.

- [ ] **Step 10: Check the resolution against the old commit**

```bash
git -C "$W" add src/NoGraphicsAPI.cpp
diff <(git -C "$W" show --format= 3b09f06 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`: the lines of `src/NoGraphicsAPI.cpp` and no `same`. After: only `same`. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 11: Commit the resolved commit and continue**

```bash
cat > "$B/msg6" <<'EOF'
fix(wsi): name the Win32 surface extension with a string

VK_KHR_WIN32_SURFACE_EXTENSION_NAME is declared only by the Win32 platform
header, and this file includes that header only on Windows. The Linux
callback-surface path still has to compile the check. The enable site
already uses this same string, which is what the macro expands to.

Replayed onto petafab (nga-col.43.4). Resolved src/NoGraphicsAPI.cpp as
in 89f15d7: petafab (2075d4a) no longer requires surface maintenance, so
the resolution keeps the string form of the VK_KHR_win32_surface check
and leaves the maintenance requirement out.
EOF
git -C "$W" commit -F "$B/msg6"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `3b09f06`, which has no trailers, with one paragraph added at its end. Expected: the commit prints `[detached HEAD <sha>] fix(wsi): name the Win32 surface extension with a string`. The rebase applies `(7/12)` and `(8/12)` with no conflict, then stops at `Rebasing (9/12)` with `CONFLICT (content): Merge conflict in docs/vulkan-support.md` and `error: could not apply 4d74e49... fix(wsi): recreate the swapchain on a Wayland resize in acquire (nga-col.22)`. The status prints exactly these 5 lines:

```
UU docs/vulkan-support.md
M  include/NoGraphicsAPI/NoGraphicsAPI.hpp
M  src/NoGraphicsAPI.cpp
M  tests/CMakeLists.txt
M  tests/startup_failures_test.cpp
```

A conflict at `(7/12)` or `(8/12)`, or in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 12: Resolve `docs/vulkan-support.md` in commit `4d74e49`**

`petafab` (`fc868bb`) adds 2 lines on the color-attachment stages of the acquired view after the paragraph on `submit_and_present`. The topic adds its 3 lines on resize and `drawable_extent` at the same place. The resolution keeps both, `petafab`'s lines first.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/docs/vulkan-support.md"
python3 - "$W/docs/vulkan-support.md" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 13')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 4d74e49 ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 4d74e49 ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
assert ours.startswith('The acquired view is a color attachment: ') and len(ours.splitlines()) == 2, 'the petafab side is not the one this step was written for'
assert theirs == ('After a window resize on a surface with a fixed extent, call `get_drawable_extent()` before acquire. It marks the swapchain\n'
                  'for recreation. On a surface without a fixed extent, such as Wayland, each acquire asks `DeviceDesc::drawable_extent` and\n'
                  'recreates the swapchain when the extent changed.\n'), 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + ours + theirs + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/docs/vulkan-support.md"
```

Before: `3`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 13 checks it.

- [ ] **Step 13: Check the resolution against the old commit**

```bash
git -C "$W" add docs/vulkan-support.md
diff <(git -C "$W" show --format= 4d74e49 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`: the lines of `docs/vulkan-support.md` and no `same`. After: only `same`. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 14: Commit the resolved commit and continue**

```bash
cat > "$B/msg9" <<'EOF'
fix(wsi): recreate the swapchain on a Wayland resize in acquire (nga-col.22)

A surface without a fixed extent, as on Wayland, reports no resize
through acquire or present. Only get_drawable_extent compared the
drawable_extent callback with the swapchain, so an app that read its
window size directly kept the first swapchain size and stretched.

recreate_swapchain now records whether the surface has a fixed extent.
On a surface without one, acquire asks drawable_extent once per frame
and recreates the swapchain when the extent changed. Fixed-extent
surfaces pay one bool test and no extra Vulkan query.

get_drawable_extent keeps its upstream side effect: it marks the
swapchain for recreation. Win32 and X11 drivers need not return
OUT_OF_DATE after a resize, so that side effect stays the resize
signal there. The owner chose to keep it.

The --present test gets a Wayland path through a wl_surface without a
role, between the headless and X11 paths. It changes the window extent
before frame 3 and calls only acquire.

Replayed onto petafab (nga-col.43.4). Resolved docs/vulkan-support.md:
petafab (fc868bb) adds two lines on the color-attachment stages of the
acquired view where this commit adds its three lines on resize. The
resolution keeps both, petafab's lines first.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97Re5m9kbnoX1kHALjm
EOF
git -C "$W" commit -F "$B/msg9"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `4d74e49` with one paragraph added before its trailers. Expected: the commit prints `[detached HEAD <sha>] fix(wsi): recreate the swapchain on a Wayland resize in acquire (nga-col.22)`. The rebase applies `(10/12)` with no conflict, then stops at `Rebasing (11/12)` with `CONFLICT (content): Merge conflict in docs/vulkan-support.md` and `error: could not apply 7fd2ff9... docs(wsi): describe Linux presentation through the DeviceDesc WSI callbacks (nga-col.27)`. The status prints exactly these 3 lines:

```
M  README.md
M  docs/building.md
UU docs/vulkan-support.md
```

`README.md` and `docs/building.md` merge with no conflict. A conflict at `(10/12)`, or in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 15: Resolve `docs/vulkan-support.md` in commit `7fd2ff9`**

The file holds 2 conflict blocks. Block 1: `petafab` (`2075d4a`) rewrote 3 rows of the requirements table: Shader and layout features, Texture features, and Win32 WSI, which now names `VK_KHR_get_surface_capabilities2` and no longer requires the maintenance extensions. The topic carries the Shader and Texture rows of `main` and replaces the Win32 WSI row with a WSI row for both platforms. The resolution keeps `petafab`'s Shader and Texture rows and writes the topic's WSI row adapted to `petafab`'s requirements: `VK_KHR_surface`, `VK_KHR_get_surface_capabilities2` and `VK_KHR_swapchain`, then the Win32 and Linux additions of the topic. Block 2: `petafab` (`e71b805`) adds the paragraphs on the optional 16-bit capabilities and formatless storage where the topic adds its section `### Linux presentation`. The resolution keeps both, `petafab`'s paragraphs first, with one blank line between them.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/docs/vulkan-support.md"
python3 - "$W/docs/vulkan-support.md" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 16')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n>>>>>>> 7fd2ff9 ') == 2, 'expected exactly two conflict blocks'
petafab_rows = ('| Shader and layout features | Scalar layout, float16, 16-bit storage access, draw parameters, and independent blending. |\n'
                '| Texture features | Compression is reported through `DeviceCaps`; exact format and usage support is queried with `supports_texture_format`. |\n')
petafab_wsi = '| Win32 WSI | `VK_KHR_surface`, `VK_KHR_win32_surface`, `VK_KHR_get_surface_capabilities2`, and `VK_KHR_swapchain`. |\n'
topic_wsi = ('| WSI | `VK_KHR_surface`, `VK_KHR_swapchain`, and the maintenance extensions listed below. '
             'Win32 adds `VK_KHR_win32_surface`; Linux adds the app\'s `instance_extensions`. |\n')
adapted_wsi = ('| WSI | `VK_KHR_surface`, `VK_KHR_get_surface_capabilities2`, and `VK_KHR_swapchain`. '
               'Win32 adds `VK_KHR_win32_surface`; Linux adds the app\'s `instance_extensions`. |\n')
linux = ('### Linux presentation\n'
         '\n'
         'The app owns the window and supplies three `DeviceDesc` WSI fields. `instance_extensions` names the surface extensions,\n'
         'such as `VK_KHR_wayland_surface` or `VK_KHR_xcb_surface`. `create_surface` returns the surface, and the device owns\n'
         'and destroys it. `drawable_extent` returns the window extent. On a surface without a fixed extent, such as Wayland,\n'
         'each acquire asks it. Both callbacks get `wsi_user`. Null callbacks keep the Win32 path.\n')
out = []
pos = 0
for block in (1, 2):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 7fd2ff9 ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    out.append(s[pos:start])
    if block == 1:
        assert ours == petafab_rows + petafab_wsi, 'block 1: the petafab side is not the one this step was written for'
        assert theirs.startswith('| Shader and layout features | ') and theirs.endswith(topic_wsi) and len(theirs.splitlines()) == 3, 'block 1: the topic side is not the one this step was written for'
        out.append(petafab_rows + adapted_wsi)
    else:
        assert ours.startswith('`DeviceCaps::storage_input_output16` and `storage_push_constant16` reflect ') and ours.endswith('must check their asset formats before using them.\n'), 'block 2: the petafab side is not the one this step was written for'
        assert theirs == linux, 'block 2: the topic side is not the one this step was written for'
        assert s[end_line:].startswith('\n## GPU heaps and application-side allocation\n'), 'block 2: the text after the block is not the one this step was written for'
        out.append(ours + '\n' + theirs)
    pos = end_line
out.append(s[pos:])
open(path, 'w').write(''.join(out))
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/docs/vulkan-support.md"
```

Before: `6`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 16 checks it.

- [ ] **Step 16: Check the resolution against the old commit**

This commit is the one replayed commit whose added and removed lines change: the WSI row is adapted. The check compares the change with the expected 4 lines.

```bash
git -C "$W" add docs/vulkan-support.md
diff <(git -C "$W" show --format= 7fd2ff9 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') > "$B/d7fd2ff9.txt"
cat > "$B/d7fd2ff9.expected" <<'EOF'
6,7c6,7
< -| Win32 WSI | `VK_KHR_surface`, `VK_KHR_win32_surface`, `VK_KHR_swapchain`, and the maintenance extensions listed below. |
< +| WSI | `VK_KHR_surface`, `VK_KHR_swapchain`, and the maintenance extensions listed below. Win32 adds `VK_KHR_win32_surface`; Linux adds the app's `instance_extensions`. |
---
> -| Win32 WSI | `VK_KHR_surface`, `VK_KHR_win32_surface`, `VK_KHR_get_surface_capabilities2`, and `VK_KHR_swapchain`. |
> +| WSI | `VK_KHR_surface`, `VK_KHR_get_surface_capabilities2`, and `VK_KHR_swapchain`. Win32 adds `VK_KHR_win32_surface`; Linux adds the app's `instance_extensions`. |
EOF
cmp -s "$B/d7fd2ff9.expected" "$B/d7fd2ff9.txt" && echo "only the WSI row differs"
```

Before the `git add`: no `only the WSI row differs`, because `git diff --cached` holds none of this commit's lines yet. After: `only the WSI row differs`. The old commit replaced `main`'s Win32 WSI row, and the new one replaces `petafab`'s. Every other added and removed line, the `### Linux presentation` section included, is the one of `7fd2ff9`. If the line does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report `$B/d7fd2ff9.txt`.

- [ ] **Step 17: Commit the resolved commit and finish the rebase**

```bash
cat > "$B/msg11" <<'EOF'
docs(wsi): describe Linux presentation through the DeviceDesc WSI callbacks (nga-col.27)

README.md and docs/building.md said that Linux supports headless use only.
linux-wsi presents through app-supplied Wayland or X11 surfaces.

Replayed onto petafab (nga-col.43.4). Resolved docs/vulkan-support.md in
two places. petafab (2075d4a) rewrites the Shader and layout, Texture
and Win32 WSI rows of the requirements table. The resolution keeps
petafab's Shader and Texture rows and adapts the WSI row of this commit
to petafab's requirements: VK_KHR_get_surface_capabilities2 is named,
and the maintenance extensions are no longer required. petafab (e71b805)
adds the paragraphs on the optional 16-bit capabilities and formatless
storage where this commit adds the section on Linux presentation. The
resolution keeps both, petafab's paragraphs first.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97T7giaovZhLHn9mSwn
EOF
git -C "$W" commit -F "$B/msg11"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

The message is the original message of `7fd2ff9` with one paragraph added before its trailers. Expected: the commit line `[detached HEAD <sha>] docs(wsi): describe Linux presentation through the DeviceDesc WSI callbacks (nga-col.27)`, then `Rebasing (12/12)` with no conflict, `Successfully rebased and updated refs/heads/linux-wsi.`, no status lines, and `linux-wsi`. A conflict at `(12/12)`: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 18: Compare the replayed commits with the old ones**

```bash
git -C "$W" merge-base --is-ancestor petafab linux-wsi; echo "based=$?"
git -C "$W" rev-list --count petafab..linux-wsi
git -C "$W" range-diff --creation-factor=100 main..pre-petafab/linux-wsi petafab..linux-wsi > "$B/range-diff.txt"
grep -E '^ *[0-9]+: +[0-9a-f]+ [=!<>] ' "$B/range-diff.txt" | sed -E 's/^ *[0-9]+: +([0-9a-f]+) ([=!<>]) .*/\1 \2/' | tr '\n' ' '; echo
pm() { git -C "$W" show --format= "$1" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
set -- $(git -C "$W" rev-list --reverse main..pre-petafab/linux-wsi)
for n in $(git -C "$W" rev-list --reverse petafab..linux-wsi); do
    diff <(pm "$1") <(pm "$n") > /dev/null && echo "same $(git -C "$W" rev-parse --short=7 "$1")" || echo "differs $(git -C "$W" rev-parse --short=7 "$1")"
    shift
done | tee "$B/pairs.txt"
git -C "$W" diff --stat petafab linux-wsi | tail -1
git -C "$W" diff --stat main pre-petafab/linux-wsi | tail -1
hd() { git -C "$W" diff "$1" "$2" -- include | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
diff <(hd main pre-petafab/linux-wsi) <(hd petafab linux-wsi) && echo "api same"
git -C "$W" diff petafab linux-wsi | grep -c storage_input_output16
git -C "$W" diff --name-only petafab linux-wsi -- examples/NoGraphicsAPI_slang.cmake | wc -l
```

Before (step 1): `based=1`, `12` for `storage_input_output16` and `1` for the cmake file. After:

- `based=0` and `12`.
- The pair line `89f15d7 ! d98db9d = 9383648 = 645aab5 = 6b67f4f ! 3b09f06 ! 8e6efc5 = c835c44 ! 4d74e49 ! 0641f89 = 7fd2ff9 ! a30e42b = `. A `!` comes from the paragraph added to the messages of the 5 resolved commits and from moved context: `c835c44` applied with no conflict, and its hunk header moved because `petafab`'s `has_name` gained a parameter.
- The loop prints `same` for 11 commits and `differs 7fd2ff9`, in commit order: `same 89f15d7`, `same d98db9d`, `same 9383648`, `same 645aab5`, `same 6b67f4f`, `same 3b09f06`, `same 8e6efc5`, `same c835c44`, `same 4d74e49`, `same 0641f89`, `differs 7fd2ff9`, `same a30e42b`. `7fd2ff9` differs only by the WSI row that step 16 checked.
- The two `--stat` lines are equal: ` 7 files changed, 416 insertions(+), 27 deletions(-)`.
- `api same`: the public header change of the topic, the Linux WSI callback API, is unchanged in name and signature.
- `0` and `0`: the topic diff holds no `storage_input_output16` and no `examples/NoGraphicsAPI_slang.cmake`.

Any other `differs` line, two different `--stat` lines, a missing `api same`, or a count that is not `0` means that the replay changed the topic: stop and report.

- [ ] **Step 19: Compare the topic with `petafab`'s startup reporting and vsync**

The first script counts, for each topic commit that adds library code, one line that only that commit adds, in `petafab` and in the replayed topic. A count of `0` in `petafab` shows that `petafab`, its startup reporting of `1d734a6` included, does not hold that change, so the commit is not redundant. The second script prints the preprocessor conditions around the present-mode choice of `DeviceDesc::vsync` (`8b810da`), `set_swapchain_vsync`, `recreate_swapchain` and the `create_surface` call of the topic.

```bash
python3 - /home/hoho/katsepolygon/forks/NoGraphicsAPI > "$B/probe.txt" <<'EOF'
import subprocess, sys
repo = sys.argv[1]
probes = [
    ('89f15d7', 'include/NoGraphicsAPI/NoGraphicsAPI.hpp', 'VkSurfaceKHR_T* (*create_surface)(VkInstance_T* instance, void* user) = nullptr;'),
    ('d98db9d', 'src/NoGraphicsAPI.cpp', 'snprintf(message, sizeof(message), "NoGraphicsAPI validation: %s", callback_data->pMessage);'),
    ('9383648', 'src/NoGraphicsAPI.cpp', '"Presentation outside Windows requires a DeviceDesc::create_surface callback."'),
    ('3b09f06', 'src/NoGraphicsAPI.cpp', '!has_name({instance_extensions, instance_extension_count}, "VK_KHR_win32_surface")'),
    ('c835c44', 'src/NoGraphicsAPI.cpp', 'if (!has_name({enabled_instance_extensions, enabled_instance_extension_count}, desc.instance_extensions[index]))'),
    ('4d74e49', 'src/NoGraphicsAPI.cpp', 'swapchain.variable_extent = capabilities.currentExtent.width == UINT_MAX;'),
]
for commit, path, text in probes:
    counts = [subprocess.run(['git', '-C', repo, 'show', f'{ref}:{path}'], capture_output=True, text=True, check=True).stdout.count(text)
              for ref in ('petafab', 'linux-wsi')]
    print(f'{commit} petafab={counts[0]} linux-wsi={counts[1]}')
EOF
cat "$B/probe.txt"
python3 - "$W/src/NoGraphicsAPI.cpp" > "$B/guards.txt" <<'EOF'
import sys
lines = open(sys.argv[1]).read().split('\n')
anchors = ['state->swapchain->present_mode = desc.vsync ? VK_PRESENT_MODE_FIFO_KHR : VK_PRESENT_MODE_IMMEDIATE_KHR;',
           'Error set_swapchain_vsync(Device* device, bool enabled) noexcept',
           'Error recreate_swapchain(Swapchain& swapchain) noexcept',
           'state->surface = desc.create_surface(state->instance, desc.wsi_user);']
seen = {a: 0 for a in anchors}
stack = []
for number, line in enumerate(lines, 1):
    t = line.strip()
    if t.startswith('#if'):
        stack.append(t)
    elif t.startswith('#elif'):
        stack[-1] = t
    elif t.startswith('#else'):
        stack[-1] = 'not(' + stack[-1] + ')'
    elif t.startswith('#endif'):
        stack.pop()
    for a in anchors:
        if t == a:
            seen[a] += 1
            print(f'{a[:48]} | guards: {" && ".join(stack) if stack else "none"}')
assert all(seen[a] == 1 for a in anchors), f'each anchor must occur once: {seen}'
EOF
echo "guards=$?"
cat "$B/guards.txt"
```

Expected: 6 lines `<sha> petafab=0 linux-wsi=1`, for `89f15d7`, `d98db9d`, `9383648`, `3b09f06`, `c835c44` and `4d74e49`. The other 6 commits only test or document these. Then `guards=0` and 4 lines that each end `| guards: none`. Before: on `petafab` the second script stops with an `AssertionError` that counts `create_surface` 0 times, because `petafab` has no callback surface. Measured 2026-12-01 on a trial replay at `0e1ef38`.

So no commit is dropped, and the Linux surface path honors `DeviceDesc::vsync`: the present mode is chosen in code that every platform compiles, and the swapchain that `create_surface` feeds is the one that `set_swapchain_vsync` recreates. No bead is filed. A `petafab=` count other than `0`, or a guard other than `none`, means that `petafab` moved since this step was written: stop and report it with `$B/probe.txt` and `$B/guards.txt`. The orchestrator then decides the drop, or files the vsync bead under nga-col that the third acceptance criterion names.

- [ ] **Step 20: Build and run the startup failure tests in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
ctest --test-dir "$B/dbg" -N -R '^test_startup_failures' | grep -E 'Total Tests'
cmake --build "$B/dbg" --target test_startup_failures > "$B/dbg.build" 2>&1; echo build=$?
grep -E ': warning: ' "$B/dbg.build"
ctest --test-dir "$B/dbg" -R '^test_startup_failures' --timeout 120 --output-on-failure > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'Test +#[0-9]+: test_startup_failures|tests passed' "$B/dbg.ctest"
grep -E '^FAIL: ' "$B/dbg.ctest" | sed -E 's/ \[.*$//' > "$B/fails.txt"
printf '%s\n' 'FAIL: available and optional extensions are omitted from the diagnostic' 'FAIL: all missing required extensions are listed' | diff - "$B/fails.txt" && echo "only the 2 inherited checks fail"
"$B/dbg/tests/test_startup_failures" --present > "$B/present.txt" 2>&1; echo present=$?
grep -E '^Linux presentation' "$B/present.txt"
```

Expected: `cfg=ok`, `Total Tests: 3`, `build=0`, and exactly one warning line, `<W>/src/NoGraphicsAPI.cpp:<line>:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]`, on `petafab`'s transfer-queue mask, which the `clang-warnings` topic fixes and this topic does not touch. Then `ctest=8`, and the three lines `test_startup_failures ...***Failed`, `test_startup_failures_present ... Passed` and `test_startup_failures_validation_forwarding ... Passed`, then `67% tests passed, 1 tests failed out of 3`. Then `only the 2 inherited checks fail`: by the Global Constraint "Inherited failure" (bug nga-col.45), these 2 `FAIL:` lines are the inherited ones, and `test_startup_failures` passes for this task. Then `present=0` and one line per surface that presents on this host, each ending `: 0 failures`. Measured 2026-12-01 on a trial replay: `Linux presentation, headless surface: 0 failures`, `Linux presentation, Wayland surface: 0 failures`, `Linux presentation, X11 surface: 0 failures`. Before (step 1): `petafab` registers no `test_startup_failures_present`, and its `ctest -R '^test_startup_failures'` selects 1 test.

Stop and report when the `diff` prints a line: a `FAIL:` line other than the 2 inherited ones is a failure of this task. Stop and report a `***Skipped` line for `_present` or `_validation_forwarding`, or a `present=` other than `0`: a skip exits 77 and is not a pass.

- [ ] **Step 21: Record the task in the bd notes**

```bash
{
    echo "Task 4: linux-wsi replayed onto petafab $(git -C "$W" rev-parse --short petafab). New tip: $(git -C "$W" rev-parse linux-wsi). Old tip: pre-petafab/linux-wsi $(git -C "$W" rev-parse --short pre-petafab/linux-wsi)."
    echo "Conflicts, each resolution named in its commit message: 89f15d7 and 3b09f06 in src/NoGraphicsAPI.cpp, where petafab 2075d4a made surface maintenance optional, so the maintenance requirement that was context on main is left out and the topic's VK_KHR_win32_surface check stays. 6b67f4f in tests/startup_failures_test.cpp: petafab 8a6e30a defines its own test_vkCreateDevice, so the topic's TEST_CREATE(vkCreateDevice) lines are dropped and its test_vkCreateInstance stays; petafab e71b805 optional_capabilities is kept before the topic's present and forwarding cases. 4d74e49 in docs/vulkan-support.md: both kept, petafab fc868bb first. 7fd2ff9 in docs/vulkan-support.md: petafab's Shader and Texture rows, the topic's WSI row adapted to petafab's requirements, and the Linux presentation section after petafab e71b805 paragraphs. The other 7 commits applied with no conflict. README.md and docs/building.md (7fd2ff9) merged with no conflict."
    echo "Dropped: none. For each code commit, a line that only it adds is absent from petafab (1d734a6 startup reporting included) and present on the replayed topic:"
    cat "$B/probe.txt"
    echo "Vsync (8b810da): the Linux surface path honors DeviceDesc::vsync. No preprocessor guard covers the present-mode choice, set_swapchain_vsync, recreate_swapchain or the create_surface call. No bead filed."
    cat "$B/guards.txt"
    echo "Metal: the topic touches no Metal file."
    echo "range-diff --creation-factor=100 main..pre-petafab/linux-wsi petafab..linux-wsi:"
    cat "$B/range-diff.txt"
    echo "Added and removed lines per pair (7fd2ff9 differs only by the adapted WSI row):"
    cat "$B/pairs.txt"
    echo "Debug build, ctest -R '^test_startup_failures'. The FAIL lines are the 2 inherited checks of nga-col.45:"
    grep -E 'Test +#[0-9]+: test_startup_failures|tests passed' "$B/dbg.ctest"
    cat "$B/fails.txt"
    grep -E '^Linux presentation' "$B/present.txt"
} > "$B/note.txt"
( cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd note nga-col.43.4 --file "$B/note.txt" ); echo "note=$?"
```

Expected: `note=0`. `bd show nga-col.43.4` then shows the note with the range-diff, 11 `same` lines, `differs 7fd2ff9` and the 2 inherited `FAIL:` lines. No commit: the rebase wrote the commits.

- [ ] **Step 22: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
```

Expected: `clean`, and no status lines.

---

### Task 5: Replay `pr/16-fixes` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `pr/16-fixes` holds the PR #16 code commits and the local fixes on top of `petafab`. Each use of `storage_input_output16` reads `petafab`'s `DeviceCaps` field (amended 2026-12-01, owner decision: `petafab` keeps the field).

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab pr/16-fixes` exits 0. The range-diff against `pre-petafab/pr/16-fixes` is in the bd task notes.
- `git diff petafab pr/16-fixes` declares no `storage_input_output16` field. Each of its `storage_input_output16` lines uses `petafab`'s `DeviceCaps::storage_input_output16`, such as the print in `examples/device_info/device_info.cpp`.
- The device diagnostics report no capability that `petafab` removed.
- In a Debug build of the topic, `ctest -R '^test_(device_info|device_info_format|api)$'` passes.
- An examples build of the topic compiles `examples/device_info/device_info.cpp`.

**Files:**
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (through the rebase; conflict in `3282682`)
- Modify: `src/NoGraphicsAPI.cpp` (through the rebase; conflicts in `3282682` and `967853d`)
- Modify: `examples/device_info/device_info.cpp` (through the rebase; new against `petafab`, unchanged against the topic)
- Modify: `tests/CMakeLists.txt` (through the rebase; conflict in `88dbf2a`)
- Modify: `tests/api_test.cpp` (through the rebase; conflict in `88dbf2a`)
- Modify: `tests/device_info_test.cpp` (through the rebase; new against `petafab`, unchanged against the topic)
- Modify: `tests/device_info_format_test.cpp` (through the rebase; new against `petafab`, unchanged against the topic)
- Modify: `examples/device_info/CMakeLists.txt` (through the rebase; new against `petafab`, unchanged against the topic)
- Modify: `examples/CMakeLists.txt` (through the rebase)
- Modify: `examples/cube/cube.cpp` (through the rebase)
- Modify: `examples/deferred_renderer/deferred_renderer.cpp` (through the rebase)
- Modify: `examples/triangle/triangle.cpp` (through the rebase)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/pr/16-fixes` (source: Task 1 Produces).
- Produces: branch `pr/16-fixes` based on `petafab`. The device diagnostics API of PR #16, with its capability list matched to `petafab`'s `DeviceCaps`.

**Assumptions:**
- A1: the worktree `.worktrees/pr16-fixes` holds `pr/16-fixes` (source: `git worktree list`, 2026-11-30).
- A2: `main` is an ancestor of `pr/16-fixes`, and the topic has 6 commits on `main` (source: `git merge-base --is-ancestor`, `git rev-list --count`, 2026-11-30).
- A3: the frozen branch `pr/16-device-diagnostics` does not move (source: `CLAUDE.md`).

- [ ] **Step 1: Check the worktree, measure the RED values and make the scratch directory**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pr16-fixes
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse pr/16-fixes pre-petafab/pr/16-fixes
git -C "$W" merge-base --is-ancestor main pr/16-fixes; echo "on-main=$?"
git -C "$W" rev-list --count main..pr/16-fixes
git -C "$W" rev-parse pr/16-device-diagnostics
git -C "$W" merge-base --is-ancestor petafab pr/16-fixes; echo "based=$?"
git -C "$W" cat-file -e petafab:tests/device_info_test.cpp; echo "petafab-test=$?"
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: no status lines, `pr/16-fixes`, two equal shas `abcf94a3523a3746c12a2e2bb7e3c8f8fe73b7a7`, `on-main=0`, `6`, `a48f70ec7090baaa503e58b2c5b5837f458125aa`, `based=1`, `petafab-test=128` (after a `fatal:` line), and the `B=` line. Otherwise stop and report. `based=1` is the RED value of the first acceptance criterion, and `petafab-test=128` shows that `petafab` has no device info test. Every later step uses `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Start the rebase**

```bash
GIT_EDITOR=true git -C "$W" rebase --onto petafab main pr/16-fixes
git -C "$W" status --porcelain
```

Expected: the rebase stops at `Rebasing (1/6)` with `CONFLICT (content): Merge conflict in include/NoGraphicsAPI/NoGraphicsAPI.hpp`, `CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp` and `error: could not apply 3282682... feat: add device information diagnostics`. This clone has `rerere.enabled`, so git also prints `Recorded preimage for '<file>'` for each of the two files, or `Resolved '<file>' using previous resolution.` Either is fine: step 5 checks the result. The status prints exactly these 8 lines:

```
M  examples/CMakeLists.txt
M  examples/cube/cube.cpp
M  examples/deferred_renderer/deferred_renderer.cpp
A  examples/device_info/CMakeLists.txt
A  examples/device_info/device_info.cpp
M  examples/triangle/triangle.cpp
UU include/NoGraphicsAPI/NoGraphicsAPI.hpp
UU src/NoGraphicsAPI.cpp
```

If another file is conflicted, run `git -C "$W" rebase --abort`, then stop and report: `petafab` moved since this step was written.

- [ ] **Step 3: Resolve `include/NoGraphicsAPI/NoGraphicsAPI.hpp` in commit `3282682`**

The conflict is at the end of `struct DeviceCaps`. `petafab` gives `storage_input_output16` a comment and adds `storage_push_constant16` after `indirect_mesh_draw`. The topic adds `texture_compression_etc2` before `storage_input_output16`, and `unified_image_layouts` and `swapchain_maintenance1` after `indirect_mesh_draw`. The resolution keeps `petafab`'s three lines unchanged, so the topic declares no `storage_input_output16` of its own, and puts the topic's three new fields around them.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/include/NoGraphicsAPI/NoGraphicsAPI.hpp"
python3 - "$W/include/NoGraphicsAPI/NoGraphicsAPI.hpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 5')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 3282682 ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 3282682 ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
assert ours == ('    bool storage_input_output16 = false; // 16-bit shader stage inputs/outputs; enabled on Vulkan only when advertised.\n'
                '    bool indirect_mesh_draw = false;\n'
                '    bool storage_push_constant16 = false; // Vulkan-only capability; not needed for 16-bit members of GPU roots.\n'), 'the petafab side is not the one this step was written for'
assert theirs == ('    bool texture_compression_etc2 = false;\n'
                  '    bool storage_input_output16 = false;\n'
                  '    bool indirect_mesh_draw = false;\n'
                  '    bool unified_image_layouts = false;\n'
                  '    bool swapchain_maintenance1 = false;\n'), 'the topic side is not the one this step was written for'
resolved = ('    bool texture_compression_etc2 = false;\n'
            + ours
            + '    bool unified_image_layouts = false;\n'
              '    bool swapchain_maintenance1 = false;\n')
open(path, 'w').write(s[:start] + resolved + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/include/NoGraphicsAPI/NoGraphicsAPI.hpp"
```

Before: `3`. Then `resolved`. After: `0`. If an `AssertionError` prints, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0` and the script prints `no conflict markers`. Then go on: step 5 checks that resolution.

- [ ] **Step 4: Resolve `src/NoGraphicsAPI.cpp` in commit `3282682`**

Three conflicts, each between one `petafab` line and the topic's line at the same place. `struct Candidate`: `petafab` adds `rejection_reason`, the topic adds `driver_properties`. `inspect_candidate`: `petafab` links `descriptor_properties` to `vulkan12_properties` for the descriptor-buffer path, the topic links `vulkan12_properties` to `driver_properties`. The caps of `create_device`: `petafab` sets `storage_push_constant16`, the topic sets `unified_image_layouts` and `swapchain_maintenance1`. Each resolution keeps the `petafab` line and puts the topic's lines after it. Both property chains of `petafab` end in `vulkan12_properties`, so the driver properties are read on the descriptor-heap path and on the descriptor-buffer path. The caps follow the field order of step 3.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
python3 - "$W/src/NoGraphicsAPI.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 5')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 3 and s.count('\n=======\n') == 3 and s.count('\n>>>>>>> 3282682 ') == 3, 'expected exactly three conflict blocks'
blocks = [
    ('    char rejection_reason[1536]{};\n',
     '    VkPhysicalDeviceDriverProperties driver_properties{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};\n'),
    ('    result.descriptor_properties.pNext = &result.vulkan12_properties;\n',
     '    result.vulkan12_properties.pNext = &result.driver_properties;\n'),
    ('        .storage_push_constant16 = selected.storage_push_constant16,\n',
     '        .unified_image_layouts = selected.unified_image_layouts,\n'
     '        .swapchain_maintenance1 = selected.khr_swapchain_maintenance1,\n'),
]
for expected_ours, expected_theirs in blocks:
    start = s.index('<<<<<<< HEAD\n')
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 3282682 ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    assert ours == expected_ours, 'the petafab side is not the one this step was written for: ' + ours
    assert theirs == expected_theirs, 'the topic side is not the one this step was written for: ' + theirs
    s = s[:start] + ours + theirs + s[end_line:]
open(path, 'w').write(s)
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
```

Before: `9`. Then `resolved`. After: `0`. The script writes the file only after all three blocks passed their checks. On an `AssertionError`, run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 5 checks it. `.swapchain_maintenance1` still reads `khr_swapchain_maintenance1` here, as in `3282682`: step 10 adapts it in the commit that fixes that field.

- [ ] **Step 5: Check the resolution against the old commit**

```bash
git -C "$W" add include/NoGraphicsAPI/NoGraphicsAPI.hpp src/NoGraphicsAPI.cpp
diff <(git -C "$W" show --format= 3282682 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`, the comparison prints the lines of the two conflicted files and no `same`. After: only `same`. Every added and removed line of the replayed commit equals one of `3282682`, so the commit is unchanged and only its context moved. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 6: Commit the resolved commit and continue**

```bash
cat > "$B/msg1" <<'EOF'
feat: add device information diagnostics

Replayed onto petafab (nga-col.43.5). Resolved
include/NoGraphicsAPI/NoGraphicsAPI.hpp: petafab comments
storage_input_output16 and adds storage_push_constant16 after
indirect_mesh_draw. The resolution keeps petafab's three lines unchanged
and puts texture_compression_etc2 before them and unified_image_layouts
and swapchain_maintenance1 after them. Resolved src/NoGraphicsAPI.cpp:
petafab adds rejection_reason to Candidate, links descriptor_properties
to vulkan12_properties for the descriptor-buffer path, and sets
storage_push_constant16 in the caps. The resolution keeps each petafab
line and puts this commit's line after it. Both property chains end in
vulkan12_properties, so the driver properties are read on both
descriptor paths.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" commit -F "$B/msg1"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `3282682`, which is its subject alone, with one paragraph and the attribution lines added. Expected: the commit prints `[detached HEAD <sha>] feat: add device information diagnostics`. The rebase applies `(2/6)` and `(3/6)` with no conflict, then stops at `Rebasing (4/6)` with `CONFLICT (content): Merge conflict in tests/CMakeLists.txt`, `CONFLICT (content): Merge conflict in tests/api_test.cpp` and `error: could not apply 88dbf2a... fix(examples): device_info unit boundaries and API major version`. The status prints exactly these 5 lines:

```
M  examples/device_info/device_info.cpp
UU tests/CMakeLists.txt
UU tests/api_test.cpp
A  tests/device_info_format_test.cpp
A  tests/device_info_test.cpp
```

A conflict at `(2/6)` or `(3/6)`, or in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 7: Resolve `tests/CMakeLists.txt` and `tests/api_test.cpp` in commit `88dbf2a`**

`tests/CMakeLists.txt`: `petafab` adds `test_barrier_batch` right after `test_api`, where the topic adds `test_device_info` and `test_device_info_format`. The resolution puts the two device info tests first, right after `test_api` as on `main`, then a blank line, then `petafab`'s block unchanged. `tests/api_test.cpp`: `petafab` adds `!default_caps.storage_push_constant16` to the default-caps `static_assert`, and the topic adds `texture_compression_etc2`, `unified_image_layouts` and `swapchain_maintenance1` to the same lines. The resolution keeps every check of both sides, in the field order of `DeviceCaps`, on three lines under 160 columns.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/CMakeLists.txt" "$W/tests/api_test.cpp"
python3 - "$W/tests/CMakeLists.txt" "$W/tests/api_test.cpp" <<'EOF'
import sys
cmake_path, api_path = sys.argv[1], sys.argv[2]

def resolve(path, expected_ours, expected_theirs, make_resolution):
    s = open(path).read()
    if '<<<<<<< ' not in s:
        print('no conflict markers in ' + path + ': rerere replayed a resolution, check it in step 8')
        return
    assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 88dbf2a ') == 1, 'expected exactly one conflict block in ' + path
    start = s.index('<<<<<<< HEAD\n')
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 88dbf2a ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    assert ours == expected_ours, 'the petafab side is not the one this step was written for: ' + ours
    assert theirs == expected_theirs, 'the topic side is not the one this step was written for: ' + theirs
    open(path, 'w').write(s[:start] + make_resolution(ours, theirs) + s[end_line:])
    print('resolved ' + path)

barrier_batch = ('set(barrier_batch_code ${CMAKE_CURRENT_BINARY_DIR}/shaders/barrier_batch.comp.${NOGRAPHICSAPI_SHADER_EXTENSION})\n'
                 'NoGraphicsAPI_compile_slang(${barrier_batch_code} ${CMAKE_CURRENT_SOURCE_DIR}/barrier_batch.slang computeMain compute\n'
                 '    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/barrier_batch_shared.h)\n'
                 'add_executable(test_barrier_batch barrier_batch_test.cpp ${barrier_batch_code})\n'
                 'NoGraphicsAPI_disable_exceptions(test_barrier_batch)\n'
                 'target_link_libraries(test_barrier_batch PRIVATE NoGraphicsAPI::NoGraphicsAPI NoGraphicsAPIUtility::types)\n'
                 'target_compile_definitions(test_barrier_batch PRIVATE NOGRAPHICSAPI_BARRIER_BATCH_PATH="${barrier_batch_code}")\n'
                 'add_test(NAME test_barrier_batch COMMAND test_barrier_batch)\n'
                 'set_tests_properties(test_barrier_batch PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")\n')
device_info = ('add_executable(test_device_info device_info_test.cpp)\n'
               'NoGraphicsAPI_disable_exceptions(test_device_info)\n'
               'target_link_libraries(test_device_info PRIVATE NoGraphicsAPI::NoGraphicsAPI)\n'
               'add_test(NAME test_device_info COMMAND test_device_info)\n'
               'set_tests_properties(test_device_info PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")\n'
               '\n'
               'add_executable(test_device_info_format device_info_format_test.cpp)\n'
               'NoGraphicsAPI_disable_exceptions(test_device_info_format)\n'
               'target_link_libraries(test_device_info_format PRIVATE NoGraphicsAPI::NoGraphicsAPI)\n'
               'add_test(NAME test_device_info_format COMMAND test_device_info_format ${CMAKE_CURRENT_BINARY_DIR}/device_info_format.txt)\n')
resolve(cmake_path, barrier_batch, device_info, lambda ours, theirs: theirs + '\n' + ours)

pad = '              '
resolve(api_path,
        pad + '!default_caps.texture_compression_astc && !default_caps.storage_input_output16 && !default_caps.indirect_mesh_draw &&\n'
        + pad + '!default_caps.storage_push_constant16);\n',
        pad + '!default_caps.texture_compression_astc && !default_caps.texture_compression_etc2 && !default_caps.storage_input_output16 &&\n'
        + pad + '!default_caps.indirect_mesh_draw && !default_caps.unified_image_layouts && !default_caps.swapchain_maintenance1);\n',
        lambda ours, theirs: (pad + '!default_caps.texture_compression_astc && !default_caps.texture_compression_etc2 && !default_caps.storage_input_output16 &&\n'
                              + pad + '!default_caps.indirect_mesh_draw && !default_caps.storage_push_constant16 && !default_caps.unified_image_layouts &&\n'
                              + pad + '!default_caps.swapchain_maintenance1);\n'))
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/CMakeLists.txt" "$W/tests/api_test.cpp"
```

Before: `<W>/tests/CMakeLists.txt:3` and `<W>/tests/api_test.cpp:3`. Then `resolved <W>/tests/CMakeLists.txt` and `resolved <W>/tests/api_test.cpp`. After: both counts `0`. The script is scratch tooling outside the project, so the AGENTS.md rule against lambdas does not bind it. On an `AssertionError`, run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution of a file, its first count is `0` and the script prints `no conflict markers in` that file. Step 8 checks it.

- [ ] **Step 8: Check the resolution against the old commit**

```bash
git -C "$W" add tests/CMakeLists.txt tests/api_test.cpp
pm() { grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
diff <(git -C "$W" show --format= 88dbf2a -- . ':!tests/api_test.cpp' | pm) <(git -C "$W" diff --cached HEAD -- . ':!tests/api_test.cpp' | pm) && echo same
git -C "$W" diff --cached HEAD -- tests/api_test.cpp | pm
```

Before the `git add`, the comparison prints the lines of `tests/CMakeLists.txt` and no `same`. After: `same`, then exactly these 5 lines:

```
-              !default_caps.texture_compression_astc && !default_caps.storage_input_output16 && !default_caps.indirect_mesh_draw &&
-              !default_caps.storage_push_constant16);
+              !default_caps.texture_compression_astc && !default_caps.texture_compression_etc2 && !default_caps.storage_input_output16 &&
+              !default_caps.indirect_mesh_draw && !default_caps.storage_push_constant16 && !default_caps.unified_image_layouts &&
+              !default_caps.swapchain_maintenance1);
```

`same` shows that the four other files of `88dbf2a`, `tests/CMakeLists.txt` among them, add and remove exactly the lines of the old commit. The 5 lines show that `tests/api_test.cpp` keeps `petafab`'s check of `storage_push_constant16` and adds the three checks of `88dbf2a`. If `same` does not print, or the lines differ, do not commit: run `git -C "$W" rebase --abort`, then stop and report the output.

- [ ] **Step 9: Commit the resolved commit and continue**

```bash
cat > "$B/msg4" <<'EOF'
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

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" commit -F "$B/msg4"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `88dbf2a` with one paragraph added before its trailer. Expected: the commit line `[detached HEAD <sha>] fix(examples): device_info unit boundaries and API major version`. The rebase then stops at `Rebasing (5/6)` with `CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp` and `error: could not apply 967853d... fix(vulkan): report swapchain_maintenance1 on EXT-only drivers`. The status prints only `UU src/NoGraphicsAPI.cpp`. A conflict in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 10: Resolve `src/NoGraphicsAPI.cpp` in commit `967853d`**

On `main`, swapchain maintenance was required for a windowed device, and `967853d` stores the EXT flag in `Candidate` so that the cap is true on an EXT-only driver. `petafab` makes swapchain maintenance optional. Its `Candidate::swapchain_maintenance` and `Device::swapchain_maintenance` are true when the device enables `VK_KHR_` or `VK_EXT_swapchain_maintenance1` together with its feature, and false when it falls back to core presentation. Both conflicts are between `petafab`'s new `Candidate` lines and the topic's `ext_swapchain_maintenance1` flag. The resolution keeps `petafab`'s side of both, drops the flag, and sets the cap from `state->swapchain_maintenance`, the field that decides whether the device uses the extension. The cap so keeps the purpose of `967853d`, true on an EXT-only driver, and it does not report a KHR extension whose feature the device did not enable.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
python3 - "$W/src/NoGraphicsAPI.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 11')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n>>>>>>> 967853d ') == 2, 'expected exactly two conflict blocks'
blocks = [
    ('    bool swapchain_maintenance = false;\n'
     '    bool relative_present = false;\n'
     '    bool descriptor_heap = false;\n',
     '    bool ext_swapchain_maintenance1 = false;\n'),
    ('    result.relative_present = features.present_timing.presentAtRelativeTime == VK_TRUE;\n'
     '    result.swapchain_maintenance = surface && features.swapchain_maintenance1.swapchainMaintenance1 == VK_TRUE;\n'
     '#if defined(NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION)\n'
     '    result.swapchain_maintenance = false;\n'
     '#endif\n'
     '    result.descriptor_heap = native_heap;\n',
     '    result.ext_swapchain_maintenance1 = ext_swapchain_maintenance1;\n'),
]
for expected_ours, expected_theirs in blocks:
    start = s.index('<<<<<<< HEAD\n')
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 967853d ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    assert ours == expected_ours, 'the petafab side is not the one this step was written for: ' + ours
    assert theirs == expected_theirs, 'the topic side is not the one this step was written for: ' + theirs
    s = s[:start] + ours + s[end_line:]
old = '        .swapchain_maintenance1 = selected.khr_swapchain_maintenance1 || selected.ext_swapchain_maintenance1,\n'
new = '        .swapchain_maintenance1 = state->swapchain_maintenance,\n'
assert s.count(old) == 1, 'the merged caps line is not the one this step was written for'
s = s.replace(old, new)
assert 'ext_swapchain_maintenance1 = ext_swapchain_maintenance1' not in s and 'selected.ext_swapchain_maintenance1' not in s
open(path, 'w').write(s)
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
```

Before: `6`. Then `resolved`. After: `0`. git merged the caps line of `967853d` with no conflict, to `selected.khr_swapchain_maintenance1 || selected.ext_swapchain_maintenance1`, and the script replaces that line too. On an `AssertionError`, run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 11 checks it.

- [ ] **Step 11: Check the resolution**

```bash
git -C "$W" add src/NoGraphicsAPI.cpp
git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '
git -C "$W" grep -c 'ext_swapchain_maintenance1' -- src/NoGraphicsAPI.cpp
```

Before the `git add`, the first command prints the lines of the merge, conflict markers included. After: exactly these 2 lines, then `src/NoGraphicsAPI.cpp:2`:

```
-        .swapchain_maintenance1 = selected.khr_swapchain_maintenance1,
+        .swapchain_maintenance1 = state->swapchain_maintenance,
```

The 2 lines are `petafab`'s own: the local `ext_swapchain_maintenance1` of `inspect_candidate` and its use in `QueriedFeatures features(...)`. Before step 10, the conflicted file holds 5 such lines: these 2, the topic's `Candidate` field and assignment, and the merged caps line. Any other output: do not commit, run `git -C "$W" rebase --abort`, then stop and report it.

- [ ] **Step 12: Commit the resolved commit and finish the rebase**

```bash
cat > "$B/msg5" <<'EOF'
fix(vulkan): report swapchain_maintenance1 on EXT-only drivers

inspect_candidate computed ext_swapchain_maintenance1 and accepted a
device on it, and create_device enabled the EXT extension and the
feature. But Candidate stored only the KHR flag, so on a driver that
exposes only VK_EXT_swapchain_maintenance_1, get_device_caps reported
swapchain_maintenance1 = false on a device that had the feature.

Candidate now stores the EXT flag too, and the caps field is the OR
of both. The test is test_startup_failures_present_ext_swapchain_maintenance1
on the presentation-pr/16 topic, because Linux presentation comes
from linux-wsi.

Replayed onto petafab (nga-col.43.5). Resolved src/NoGraphicsAPI.cpp:
petafab makes swapchain maintenance optional. Candidate and Device
carry swapchain_maintenance, true when the device enables the KHR or
the EXT extension with its feature, and false when it falls back to
core presentation. The resolution keeps petafab's Candidate fields,
drops the EXT flag of the paragraph above, and sets the caps field
from state->swapchain_maintenance. The cap stays true on an EXT-only
driver, and it is false when the device did not enable the feature.

Refs: torus-fqx.5.8

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" commit -F "$B/msg5"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

The message is the original message of `967853d` with one paragraph added before its trailers. Expected: the commit line `[detached HEAD <sha>] fix(vulkan): report swapchain_maintenance1 on EXT-only drivers`, then `(6/6)` applies with no conflict, `Successfully rebased and updated refs/heads/pr/16-fixes.`, no status lines, and `pr/16-fixes`. A conflict at `(6/6)`: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 13: Compare the replayed commits with the old ones**

```bash
git -C "$W" merge-base --is-ancestor petafab pr/16-fixes; echo "based=$?"
git -C "$W" log --oneline petafab..pr/16-fixes
git -C "$W" range-diff --creation-factor=100 main..pre-petafab/pr/16-fixes petafab..pr/16-fixes > "$B/range-diff.txt"
grep -E '^[0-9-]+: ' "$B/range-diff.txt"
pm() { git -C "$W" show --format= "$1" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
set -- $(git -C "$W" rev-list --reverse main..pre-petafab/pr/16-fixes)
for n in $(git -C "$W" rev-list --reverse petafab..pr/16-fixes); do
    diff <(pm "$1") <(pm "$n") > /dev/null && echo "same $(git -C "$W" rev-parse --short=7 "$1")" || echo "changed $(git -C "$W" rev-parse --short=7 "$1")"
    shift
done | tee "$B/pairs.txt"
git -C "$W" diff --stat petafab pr/16-fixes | tail -1
git -C "$W" diff --stat main pre-petafab/pr/16-fixes | tail -1
```

Before (step 1): `based=1`. After: `based=0`. The log prints 6 lines, newest first: `fix(examples): name out_of_memory in the device_info error switch`, `fix(vulkan): report swapchain_maintenance1 on EXT-only drivers`, `fix(examples): device_info unit boundaries and API major version`, `tests: assert default device info and memory info`, `feat: refactor device info output functions for improved readability`, `feat: add device information diagnostics`. The range-diff pairs all 6 commits: `1:  3282682 !`, `2:  aaebec7 =`, `3:  49aafe2 =`, `4:  88dbf2a !`, `5:  967853d !`, `6:  abcf94a =`. A `!` comes from moved context and from the paragraph added to the message. `--creation-factor=100` makes git pair `967853d`, whose diff changed. If git still prints it as a `5:  967853d <` row and a `-:  ------- >` row, that is no finding: the loop below pairs the commits by position. The loop prints exactly `same 3282682`, `same aaebec7`, `same 49aafe2`, `changed 88dbf2a`, `changed 967853d`, `same abcf94a`. Steps 8 and 11 checked the two changed commits line by line. The `--stat` lines are `12 files changed, 303 insertions(+), 5 deletions(-)` for the replay and `12 files changed, 304 insertions(+), 4 deletions(-)` for the old topic: `tests/api_test.cpp` gains one line and loses one more (step 8), and `src/NoGraphicsAPI.cpp` loses the two lines of the EXT flag (step 11). Any other pairing, a `changed` line for another commit, or other `--stat` numbers: stop and report.

- [ ] **Step 14: Check that the topic declares no `storage_input_output16`**

```bash
git -C "$W" diff petafab pr/16-fixes | grep -E '^[-+].*storage_input_output16'
git -C "$W" diff petafab pr/16-fixes | grep -cE '^[-+].*bool storage_input_output16'
git -C "$W" grep -c 'bool storage_input_output16' -- include/NoGraphicsAPI/NoGraphicsAPI.hpp
```

Expected: exactly these 3 lines, then `0`, then `include/NoGraphicsAPI/NoGraphicsAPI.hpp:1`:

```
+    print_line("16-bit storage in/out", "%s", caps.storage_input_output16 ? "yes" : "no");
-              !default_caps.texture_compression_astc && !default_caps.storage_input_output16 && !default_caps.indirect_mesh_draw &&
+              !default_caps.texture_compression_astc && !default_caps.texture_compression_etc2 && !default_caps.storage_input_output16 &&
```

Each line reads `petafab`'s `DeviceCaps::storage_input_output16`: the print of `examples/device_info/device_info.cpp` and the default-caps check of `tests/api_test.cpp`. The `0` and the `:1` show that the header holds only `petafab`'s declaration. A step 3 that had taken the topic side of the header block would print `2` for the second command, a removed and an added declaration.

- [ ] **Step 15: Build and run the three tests in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target NoGraphicsAPI NoGraphicsAPI_descriptor_buffer test_api test_device_info test_device_info_format > "$B/dbg.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(device_info|device_info_format|api)$' --timeout 120 -V > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'FAIL:|Test +#|tests passed|Failed|\*\*\*' "$B/dbg.ctest"
```

Before: `petafab` has no `test_device_info` and no `test_device_info_format` (step 1, `petafab-test=128`). After: `cfg=ok`, `build=0`, `ctest=0`, three `Passed` lines for `test_api`, `test_device_info` and `test_device_info_format`, and `100% tests passed, 0 tests failed out of 3`. A `***Skipped` line for `test_device_info` means that the device lacks a required feature: stop and report. A line that holds `FAIL:` names the check that failed: stop and report it. `NoGraphicsAPI_descriptor_buffer` is built here for step 17.

- [ ] **Step 16: Compile the example sources of the topic**

```bash
cmake -S "$W" -B "$B/ex" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/ex.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/ex" --target examples/device_info/CMakeFiles/example_device_info.dir/device_info.cpp.o > "$B/ex.build" 2>&1; echo build=$?
grep -E 'Building CXX object|warning:|error:' "$B/ex.build"
for o in triangle/CMakeFiles/example_triangle.dir/triangle.cpp.o cube/CMakeFiles/example_cube.dir/cube.cpp.o \
         deferred_renderer/CMakeFiles/example_deferred_renderer.dir/deferred_renderer.cpp.o; do
    ( cd "$B/ex" && sh -c "$(ninja -t commands -s "examples/$o")" ) > "$B/ex_obj.txt" 2>&1 && echo "compiled $o" || { echo "FAIL: $o"; cat "$B/ex_obj.txt"; }
done
```

Before: on `petafab` the object target `examples/device_info/CMakeFiles/example_device_info.dir/device_info.cpp.o` does not exist, and ninja prints `unknown target`. After: `cfg=ok`, `build=0`, the one line `[1/1] Building CXX object examples/device_info/CMakeFiles/example_device_info.dir/device_info.cpp.o` with no `warning:` or `error:` line, then `compiled triangle/...`, `compiled cube/...` and `compiled deferred_renderer/...`. The step builds object files only: on Linux, `examples/common/example_window_win32.cpp` fails to compile and every example executable links it (`CLAUDE.md`, Gate). The objects of `triangle`, `cube` and `deferred_renderer` wait on that target in ninja, so the loop runs their compile commands alone. These three sources hold the topic's `get_device_info(device).device_name` lines. A `FAIL:` line: stop and report it.

- [ ] **Step 17: Check the device diagnostics on both descriptor paths**

`petafab` (`2075d4a`) runs a device without `VK_EXT_descriptor_heap` on `VK_EXT_descriptor_buffer`. `tests/libNoGraphicsAPI_descriptor_buffer.a` is the library compiled with `NOGRAPHICSAPI_TEST_DESCRIPTOR_BUFFER`, which takes that path on any device. The step links the topic's `examples/device_info/device_info.cpp` against each library and compares the two outputs on the same GPU. It writes nothing into the topic.

```bash
for v in heap:"$B/dbg/libNoGraphicsAPI.a" buffer:"$B/dbg/tests/libNoGraphicsAPI_descriptor_buffer.a"; do
    clang++ -std=c++20 -stdlib=libc++ -fno-exceptions -fno-rtti -I"$W/include" "$W/examples/device_info/device_info.cpp" "${v#*:}" -lvulkan -lc++abi \
        -o "$B/probe_${v%%:*}" && echo "linked ${v%%:*}"
done
"$B/probe_heap" > "$B/probe_heap.txt" 2>&1; echo heap=$?
"$B/probe_buffer" > "$B/probe_buffer.txt" 2>&1; echo buffer=$?
diff "$B/probe_heap.txt" "$B/probe_buffer.txt" | tee "$B/probe.diff"
grep -cE '^driver {26}[^ ]' "$B/probe_heap.txt" "$B/probe_buffer.txt"
```

Expected: `linked heap`, `linked buffer`, `heap=0`, `buffer=0`, and a diff of exactly one hunk, `14,19c14,19`. Its 6 lines on the `<` side are `image descriptor align`, `sampler descriptor align`, `resource heap alignment`, `sampler heap alignment`, `min resource heap range` and `min sampler heap range`, each nonzero (measured 2026-12-01: 32, 32, 64, 32, 96768 and 512 bytes). Its 6 lines on the `>` side are the same labels with `0 bytes`. The last command prints `<B>/probe_heap.txt:1` and `<B>/probe_buffer.txt:1`: the `driver` line holds a driver name on both paths, because `driver_properties` hangs off `vulkan12_properties` on both property chains (step 4). Without that link the name is empty and the count is `0`. The device name, the ids and the API version are outside the diff, so they are equal on both paths.

Every other cap reads a field that `petafab` fills on both paths: the memory sizes, `max_push_data_size`, `texture_heap_alignment`, the compression flags, `storage_input_output16`, `unified_image_layouts`, and `swapchain_maintenance1` from step 10. No diagnostic reads a capability that `petafab` removed. The six alignment fields copy `VkPhysicalDeviceDescriptorHeapPropertiesEXT`, which `petafab` queries only on the descriptor-heap path, so they read 0 on the buffer path. That is a gap, not a replay error: step 18 files it, by the Global Constraint "Fix the replay, add no feature".

If the `<` side shows `0 bytes` too, the GPU has no native descriptor heap: record that, and step 18 still files the bead. If the diff shows any other line, a diagnostic differs between the paths: stop and report it.

- [ ] **Step 18: File the gap as a bead under nga-col**

```bash
{
cat <<'EOF'
The six descriptor-heap fields that PR #16 adds to DeviceCaps read 0 on a device that petafab runs on the VK_EXT_descriptor_buffer path. The replay of pr/16-fixes onto petafab (nga-col.43.5) found this gap and did not fix it, by the plan's Global Constraint "Fix the replay, add no feature".

image_descriptor_alignment, sampler_descriptor_alignment, resource_heap_alignment, sampler_heap_alignment, min_resource_heap_reserved_range and min_sampler_heap_reserved_range copy from Device::heap_properties, a VkPhysicalDeviceDescriptorHeapPropertiesEXT, in create_device of src/NoGraphicsAPI.cpp. Since petafab 2075d4a, inspect_candidate chains that struct into vkGetPhysicalDeviceProperties2 only when the device has VK_EXT_descriptor_heap and VK_KHR_shader_untyped_pointers. On the descriptor-buffer path it chains VkPhysicalDeviceDescriptorBufferPropertiesEXT instead, and create_descriptor_bindings fills only imageDescriptorSize and samplerDescriptorSize of heap_properties. example_device_info then prints "0 bytes" for the six fields, and the header does not say what a zero means.

EVIDENCE: examples/device_info/device_info.cpp of the replayed pr/16-fixes, linked against libNoGraphicsAPI.a and against tests/libNoGraphicsAPI_descriptor_buffer.a (NOGRAPHICSAPI_TEST_DESCRIPTOR_BUFFER) of one Debug build and run on the same GPU, differs in exactly these lines (diff of the heap output against the buffer output):

EOF
sed 's/^/    /' "$B/probe.diff"
cat <<'EOF'

## Steps to Reproduce

1. Configure the topic pr/16-fixes with -DNOGRAPHICSAPI_BUILD_TESTS=ON and build the targets NoGraphicsAPI and NoGraphicsAPI_descriptor_buffer.
2. Link examples/device_info/device_info.cpp against each of the two libraries with -lvulkan, and run both on a GPU with VK_EXT_descriptor_heap.
3. Compare the outputs: the six alignment lines are nonzero for libNoGraphicsAPI.a and "0 bytes" for libNoGraphicsAPI_descriptor_buffer.a.

## Acceptance Criteria

- The owner decided what the six fields report on the descriptor-buffer path: the matching VkPhysicalDeviceDescriptorBufferPropertiesEXT values, a documented zero, or no such fields in DeviceCaps.
- On the descriptor-buffer path, example_device_info prints no value for these fields that the decision does not define.

## Detector

test_device_info added to descriptor_buffer_tests in tests/CMakeLists.txt, with a check of the six fields against the decision. The variant links NoGraphicsAPI_descriptor_buffer, so it runs the buffer path on any GPU.
EOF
} > "$B/bead.md"
id="$(cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd-file --title "DeviceCaps descriptor-heap alignment fields read 0 on the descriptor-buffer path" \
    --type task --body-file "$B/bead.md" --parent nga-col --labels discovered \
    --search "descriptor buffer" --search "image_descriptor_alignment" --search "heap_properties")"
echo "file=$? id=$id"
echo "$id" > "$B/bead-id.txt"
```

Expected: `file=0` and `id=nga-col.<n>`. Exit 1 means that the bead exists and `bd lint` found something: run `cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd lint "$id"`, fix what it prints with `bd update`, and go on. Exit 3 means that `bd-file` found an open bead that may be the same: nothing was created. Stop and report the matches that it printed on stderr. Exit 2: stop and report the message.

- [ ] **Step 19: Record the task in the bd notes**

```bash
{
    echo "Task 5: pr/16-fixes replayed onto petafab. New tip: $(git -C "$W" rev-parse pr/16-fixes)."
    echo "Conflicts: 3282682 in include/NoGraphicsAPI/NoGraphicsAPI.hpp (end of DeviceCaps: petafab's storage_input_output16, indirect_mesh_draw and storage_push_constant16 lines kept unchanged; texture_compression_etc2 before them, unified_image_layouts and swapchain_maintenance1 after them) and src/NoGraphicsAPI.cpp (three blocks, each petafab line kept and the topic line put after it: Candidate::driver_properties after rejection_reason, the driver_properties link after the descriptor_properties link, the two caps after storage_push_constant16). 88dbf2a in tests/CMakeLists.txt (device info tests right after test_api, petafab's test_barrier_batch after them) and tests/api_test.cpp (default-caps static_assert keeps storage_push_constant16 and adds the three checks of the commit). 967853d in src/NoGraphicsAPI.cpp: petafab makes swapchain maintenance optional and stores swapchain_maintenance; the EXT flag of the commit is dropped and the cap reads state->swapchain_maintenance. aaebec7, 49aafe2 and abcf94a applied with no conflict."
    echo "Dropped: none. petafab has no device info, memory info or driver properties of its own (git grep -nE 'DeviceInfo|driverName|DRIVER_PROPERTIES' petafab -- include src prints nothing). 967853d is kept, adapted: petafab covers the EXT detection, and the commit now reads it."
    echo "storage_input_output16: petafab keeps DeviceCaps::storage_input_output16 (owner decision 2026-12-01). The topic declares no such field; its two uses read petafab's field (step 14)."
    echo "Metal: the topic has no Metal hunk. src/NoGraphicsAPIMetal.mm defines no get_device_info or get_device_memory_info, on pre-petafab/pr/16-fixes as after the replay."
    echo "range-diff --creation-factor=100 main..pre-petafab/pr/16-fixes petafab..pr/16-fixes:"
    cat "$B/range-diff.txt"
    echo "Added and removed lines per pair:"
    cat "$B/pairs.txt"
    echo "Debug build:"
    grep -E 'Test +#|tests passed' "$B/dbg.ctest"
    echo "Examples: device_info.cpp, triangle.cpp, cube.cpp and deferred_renderer.cpp compile (object files only; example_window_win32.cpp fails on Linux)."
    echo "Criterion 3, device_info on the descriptor-heap path against the descriptor-buffer path, same GPU:"
    cat "$B/probe.diff"
    echo "Only the six VK_EXT_descriptor_heap alignment fields differ; they read 0 on the buffer path. Gap filed as $(cat "$B/bead-id.txt")."
} > "$B/note.txt"
( cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd note nga-col.43.5 --file "$B/note.txt" )
```

Expected: `bd note` exits 0. `bd show nga-col.43.5` then shows the note with the range-diff, the 6 pair lines, `100% tests passed` and the id of the bead of step 18. No commit: the rebase wrote the commits.

- [ ] **Step 20: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
```

Expected: `clean`, and no status lines.

---

### Task 6: Replay `debug-utils` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `debug-utils` holds its commits on top of `petafab`, with its conflicts in `docs/vulkan-support.md` and `src/NoGraphicsAPI.cpp` resolved, and object names and command labels still on in builds with `NDEBUG`.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab debug-utils` exits 0. The range-diff against `pre-petafab/debug-utils` is in the bd task notes.
- `ctest -R '^test_debug_utils$'` passes in a Debug build and in a Release build of the topic.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (through the rebase; conflict in `8c1d2b2`)
- Modify: `src/NoGraphicsAPIMetal.mm` (through the rebase; applies unchanged, not compiled)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (through the rebase)
- Modify: `docs/vulkan-support.md` (through the rebase; conflict in `118529e`)
- Modify: `tests/CMakeLists.txt` (through the rebase)
- Modify: `tests/debug_utils_test.cpp` (through the rebase; new against `petafab`, unchanged against the topic)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/debug-utils` (source: Task 1 Produces).
- Produces: branch `debug-utils` based on `petafab`. `set_debug_name` and `begin_debug_label` with their current signatures.

**Assumptions:**
- A1: the worktree `.worktrees/debug-utils` holds `debug-utils` (source: `git worktree list`, 2026-11-30).
- A2: on `petafab`, the instance-layer code near `max_instance_layers` is still inside `#if !defined(NDEBUG)` (source: `git show upstream/petafab:src/NoGraphicsAPI.cpp`, 2026-11-30). The topic moves debug utils out of that guard.

- [ ] **Step 1: Check the worktree and make the scratch directory**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/debug-utils
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse debug-utils pre-petafab/debug-utils
git -C "$W" rev-list --count main..debug-utils
git -C "$W" merge-base --is-ancestor petafab debug-utils; echo "based=$?"
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: no status lines, `debug-utils`, two equal shas `118529e56e698fa77722873421661d43cc6101ee`, `4`, `based=1`, and the `B=` line. Otherwise stop and report. `based=1` is the RED value of the first acceptance criterion. Every later step uses `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Start the rebase**

```bash
GIT_EDITOR=true git -C "$W" rebase --onto petafab main debug-utils
git -C "$W" status --porcelain
```

Expected: the rebase stops at `Rebasing (1/4)` with `CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp` and `error: could not apply 8c1d2b2... feat(vulkan): name heaps, textures, views and pipelines through VK_EXT_debug_utils (nga-col.6)`. This clone has `rerere.enabled`, so git also prints `Recorded preimage for 'src/NoGraphicsAPI.cpp'`, or `Resolved 'src/NoGraphicsAPI.cpp' using previous resolution.` Either is fine: step 4 checks the result. The status prints exactly these 5 lines:

```
M  include/NoGraphicsAPI/NoGraphicsAPI.hpp
UU src/NoGraphicsAPI.cpp
M  src/NoGraphicsAPIMetal.mm
M  tests/CMakeLists.txt
A  tests/debug_utils_test.cpp
```

If another file is conflicted, run `git -C "$W" rebase --abort`, then stop and report: `petafab` moved since this step was written. The Metal file merged with no conflict: by the Metal rule of the Global Constraints it is not adapted, and step 13 records that.

- [ ] **Step 3: Resolve `src/NoGraphicsAPI.cpp` in commit `8c1d2b2`**

The conflict is in `create_device`. `petafab` split the descriptor entry points into a descriptor-heap branch and a descriptor-buffer branch, and added the `vkCmdDrawMeshTasksEXT` check and `create_descriptor_bindings` after them. The topic adds two lines that load `vkSetDebugUtilsObjectNameEXT` before the address-command loads. The resolution keeps `petafab`'s side whole and puts the topic's two lines after it.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
python3 - "$W/src/NoGraphicsAPI.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 4')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 8c1d2b2 ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 8c1d2b2 ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
assert ours.endswith('    if (error != Error::none) return fail_device_creation(state, error);\n'), 'the petafab side is not the one this step was written for'
assert theirs == ('    if (debug_utils)\n'
                  '        state->fn.set_debug_utils_object_name = load_device_proc<PFN_vkSetDebugUtilsObjectNameEXT>(state->device, "vkSetDebugUtilsObjectNameEXT");\n'), 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + ours + theirs + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/src/NoGraphicsAPI.cpp"
```

Before: `3`. Then `resolved`. After: `0`. If an `AssertionError` prints, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0` and the script prints `no conflict markers`. Then go on to step 4, which checks that resolution.

- [ ] **Step 4: Check the resolution against the old commit**

```bash
git -C "$W" add src/NoGraphicsAPI.cpp
diff <(git -C "$W" show --format= 8c1d2b2 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`, the comparison prints the lines of `src/NoGraphicsAPI.cpp` and no `same`. After: only `same`. Every added and removed line of the replayed commit equals one of `8c1d2b2`, so the fix itself is unchanged and only its context moved. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 5: Commit the resolved commit and continue**

```bash
cat > "$B/msg1" <<'EOF'
feat(vulkan): name heaps, textures, views and pipelines through VK_EXT_debug_utils (nga-col.6)

A frame capture showed every object as <type>_<uid>, and a consumer
cannot name objects itself because the header exposes no native handle.
set_debug_name overloads now name GPU heaps, texture heaps, textures,
render views, texture and sampler descriptor heaps and PSOs.

The instance enables VK_EXT_debug_utils in every build when it is
offered. Before, only builds without NDEBUG enabled it, so a capture of
a release build could not show names. The messenger and the validation
layer stay debug-only. The new enable line sits between unchanged lines,
so the merge with the linux-wsi edit of debug_utils_available is clean.

Without the extension the calls do nothing. Metal ignores the names.
test_debug_utils records the calls that reach
vkSetDebugUtilsObjectNameEXT and checks the no-op path with the
extension hidden.

Replayed onto petafab (nga-col.43.6). Resolved src/NoGraphicsAPI.cpp:
petafab splits the descriptor entry points of create_device into a
descriptor-heap branch and a descriptor-buffer branch, and adds the
vkCmdDrawMeshTasksEXT check and create_descriptor_bindings after them.
The resolution keeps petafab's block whole and loads
vkSetDebugUtilsObjectNameEXT after it, before the address-command loads,
the same place the load had on main.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01P3tRgezKNVMkM2ynZVbDDf
EOF
git -C "$W" commit -F "$B/msg1"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `8c1d2b2` with one paragraph added before its trailers. Expected: the commit prints `[detached HEAD <sha>] feat(vulkan): name heaps, textures, views and pipelines through VK_EXT_debug_utils (nga-col.6)`. The rebase applies `(2/4)` and `(3/4)` with no conflict, then stops at `Rebasing (4/4)` with `CONFLICT (content): Merge conflict in docs/vulkan-support.md` and `error: could not apply 118529e... docs(vulkan): VK_EXT_debug_utils is on in every build (nga-col.6, nga-col.8)`. The status prints only `UU docs/vulkan-support.md`. A conflict at `(2/4)` or `(3/4)`, or in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 6: Resolve `docs/vulkan-support.md` in commit `118529e`**

`petafab` rewrote the paragraph on windowed devices: the maintenance extensions are used when available, and core presentation is the fallback. The topic replaces the last sentence of that paragraph, the one on `VK_EXT_debug_utils`, with four lines. The resolution keeps `petafab`'s paragraph and replaces only that sentence.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/docs/vulkan-support.md"
python3 - "$W/docs/vulkan-support.md" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 7')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 118529e ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 118529e ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
old = 'Debug builds enable `VK_EXT_debug_utils` and the Khronos validation layer when available.\n'
new = ('Every build enables `VK_EXT_debug_utils` when the instance offers it. `set_debug_name` and the\n'
       '`begin_debug_label`/`end_debug_label` pair use it, so frame captures of release builds show object\n'
       'names and command regions. Without the extension these calls do nothing. Debug builds also enable\n'
       'the Khronos validation layer and a debug messenger when available.\n')
assert ours.endswith(old) and ours.count(old) == 1, 'the petafab side is not the one this step was written for'
assert theirs.endswith(new), 'the topic side is not the one this step was written for'
open(path, 'w').write(s[:start] + ours.replace(old, new) + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/docs/vulkan-support.md"
```

Before: `3`. Then `resolved`. After: `0`. On an `AssertionError`, run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 7 checks it.

- [ ] **Step 7: Check the resolution against the old commit**

```bash
git -C "$W" add docs/vulkan-support.md
diff <(git -C "$W" show --format= 118529e | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`: the lines of `docs/vulkan-support.md` and no `same`. After: only `same`. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 8: Commit the resolved commit and finish the rebase**

```bash
cat > "$B/msg4" <<'EOF'
docs(vulkan): VK_EXT_debug_utils is on in every build (nga-col.6, nga-col.8)

Replayed onto petafab (nga-col.43.6). Resolved docs/vulkan-support.md:
petafab rewrites the paragraph on windowed devices, which now use the
maintenance extensions when available and fall back to core presentation.
The resolution keeps petafab's paragraph and replaces only its last
sentence, the one on VK_EXT_debug_utils, with the four lines of this
commit.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01P3tRgezKNVMkM2ynZVbDDf
EOF
git -C "$W" commit -F "$B/msg4"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

The message is the original message of `118529e` with one paragraph added before its trailers. Expected: the commit line `[detached HEAD <sha>] docs(vulkan): VK_EXT_debug_utils is on in every build (nga-col.6, nga-col.8)`, then `Successfully rebased and updated refs/heads/debug-utils.`, no status lines, and `debug-utils`.

- [ ] **Step 9: Compare the replayed commits with the old ones**

```bash
git -C "$W" merge-base --is-ancestor petafab debug-utils; echo "based=$?"
git -C "$W" log --oneline petafab..debug-utils
git -C "$W" range-diff --creation-factor=100 main..pre-petafab/debug-utils petafab..debug-utils > "$B/range-diff.txt"
grep -E '^[0-9-]+: ' "$B/range-diff.txt"
pm() { git -C "$W" show --format= "$1" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
set -- $(git -C "$W" rev-list --reverse main..pre-petafab/debug-utils)
for n in $(git -C "$W" rev-list --reverse petafab..debug-utils); do
    diff <(pm "$1") <(pm "$n") > /dev/null && echo "same $(git -C "$W" rev-parse --short=7 "$1")" || echo "FAIL: $(git -C "$W" rev-parse --short=7 "$1") changed"
    shift
done | tee "$B/pairs.txt"
git -C "$W" diff --stat petafab debug-utils | tail -1
git -C "$W" diff --stat main pre-petafab/debug-utils | tail -1
```

Before (step 1): `based=1`. After: `based=0`. The log prints 4 lines, newest first: `docs(vulkan): VK_EXT_debug_utils is on in every build (nga-col.6, nga-col.8)`, `fix(vulkan): assert live handles in set_debug_name (nga-col.6)`, `feat(vulkan): open and close named command regions through VK_EXT_debug_utils (nga-col.8)`, `feat(vulkan): name heaps, textures, views and pipelines through VK_EXT_debug_utils (nga-col.6)`. The range-diff pairs all 4 commits: `1:  8c1d2b2 !`, `2:  c629a88 !`, `3:  769126f =`, `4:  118529e !`. A `!` comes from moved context and from the paragraph added to the messages of `8c1d2b2` and `118529e`. `--creation-factor=100` makes git pair `118529e`, whose context changed more than its 4 lines. The loop prints `same 8c1d2b2`, `same c629a88`, `same 769126f`, `same 118529e` and no `FAIL:` line. The two `--stat` lines are equal: `6 files changed, 372 insertions(+), 2 deletions(-)`. A `FAIL:` line or two different `--stat` lines mean that the replay changed the fix: stop and report.

- [ ] **Step 10: Run `test_debug_utils` in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target NoGraphicsAPI test_debug_utils > "$B/dbg.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_debug_utils$' --timeout 120 -V > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'Debug utils:|tests passed|Failed|\*\*\*' "$B/dbg.ctest"
```

Before: `petafab` has no `tests/debug_utils_test.cpp` (`git -C "$W" cat-file -e petafab:tests/debug_utils_test.cpp` exits 128), so no such test exists there. After: `cfg=ok`, `build=0`, `ctest=0`, a line that ends `Debug utils: 0 failures`, and `100% tests passed, 0 tests failed out of 1`. A `***Skipped` line means that the device lacks a required feature: stop and report. A `FAILED:` line in `$B/dbg.ctest` names the check that failed: stop and report it.

- [ ] **Step 11: Run `test_debug_utils` in a Release build**

```bash
cmake -S "$W" -B "$B/rel" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/rel" --target test_debug_utils > "$B/rel.build" 2>&1; echo build=$?
ctest --test-dir "$B/rel" -R '^test_debug_utils$' --timeout 120 -V > "$B/rel.ctest" 2>&1; echo ctest=$?
grep -E 'Debug utils:|tests passed|Failed|\*\*\*' "$B/rel.ctest"
```

Expected: `cfg=ok`, `build=0`, `ctest=0`, a line that ends `Debug utils: 0 failures`, and `100% tests passed, 0 tests failed out of 1`. This build defines `NDEBUG`, so a pass shows that names and labels reach the driver with `NDEBUG`. Step 12 shows that the test would see it if they did not.

- [ ] **Step 12: Prove that the Release test sees names turned off under `NDEBUG`**

The mutant puts `debug_utils` back behind `NDEBUG`, as `petafab` has it, so a Release build enables no `VK_EXT_debug_utils`. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/rel --target test_debug_utils > /dev/null && $B/rel/tests/test_debug_utils" \
    --expect '^FAILED: GPU heap buffer is named$' \
    --edit src/NoGraphicsAPI.cpp '    const bool debug_utils = has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);' \
    $'#if defined(NDEBUG)\n    const bool debug_utils = false;\n#else\n    const bool debug_utils = has_name({instance_extensions, instance_extension_count}, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);\n#endif' ) > "$B/mutate.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate.txt` is `KILLED`, the lines that match `--expect` include `FAILED: GPU heap buffer is named`, and the status prints nothing, because `mutate.sh` put the file back. `SURVIVED` or `WRONG REASON` means that the Release test does not see the `NDEBUG` path: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 13: Record the task in the bd notes**

```bash
{
    echo "Task 6: debug-utils replayed onto petafab. New tip: $(git -C "$W" rev-parse debug-utils)."
    echo "Conflicts: 8c1d2b2 in src/NoGraphicsAPI.cpp. petafab splits the descriptor entry points of create_device into heap and buffer branches; the vkSetDebugUtilsObjectNameEXT load goes after petafab's block, before the address-command loads. 118529e in docs/vulkan-support.md. petafab rewrote the windowed-device paragraph; only its last sentence, on VK_EXT_debug_utils, is replaced by the topic's four lines. c629a88 and 769126f applied with no conflict."
    echo "Dropped: none. petafab has no object names or command labels of its own (git grep -n -i 'debug_name|debug_label|ObjectName' petafab -- src include prints nothing)."
    echo "Metal: the hunks of 8c1d2b2 (seven set_debug_name stubs) and c629a88 (begin_debug_label and end_debug_label stubs) in src/NoGraphicsAPIMetal.mm applied with no conflict and unchanged. They were not compiled."
    echo "range-diff --creation-factor=100 main..pre-petafab/debug-utils petafab..debug-utils:"
    cat "$B/range-diff.txt"
    echo "Added and removed lines per pair:"
    cat "$B/pairs.txt"
    echo "Debug build:"
    grep -E 'Debug utils:|tests passed' "$B/dbg.ctest"
    echo "Release build:"
    grep -E 'Debug utils:|tests passed' "$B/rel.ctest"
    echo "Release mutant, debug_utils false under NDEBUG: $(head -1 "$B/mutate.txt")"
} > "$B/note.txt"
( cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd note nga-col.43.6 --file "$B/note.txt" )
```

Expected: `bd note` exits 0. `bd show nga-col.43.6` then shows the note with the range-diff, 4 `same` lines and `KILLED`. No commit: the rebase wrote the commits.

- [ ] **Step 14: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
```

Expected: `clean`, and no status lines.

---

### Task 7: Replay `surface-formats` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `surface-formats` holds its commits on top of `petafab`, with its conflict in `tests/startup_failures_test.cpp` resolved, or is reduced to the commits that `petafab` does not cover.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab surface-formats` exits 0. The range-diff against `pre-petafab/surface-formats` is in the bd task notes.
- `petafab`'s swapchain setup, with `set_swapchain_format` and `set_swapchain_vsync`, queries the surface formats once, or the topic makes it do so. A short driver list does not fail the setup.
- In a Debug build of the topic, `ctest -R '^test_startup_failures'` passes. The 2 inherited checks of bug nga-col.45 do not count (Global Constraints, "Inherited failure").
- When `petafab` already covers every commit of the topic, the branch equals `petafab`, the bd task notes say so, and Task 13 records the empty topic in the `CLAUDE.md` table.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (through the rebase; `087810a` and `f1b48bd` apply with no conflict)
- Modify: `tests/startup_failures_test.cpp` (through the rebase; conflicts in `087810a` and `64d72a6`)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/surface-formats` (source: Task 1 Produces).
- Produces: branch `surface-formats` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/surface-formats` holds `surface-formats` (source: `git worktree list`, 2026-11-30).
- A2: the topic has 3 commits on `main` (source: `git rev-list --count main..surface-formats`, 2026-11-30).
- A3: `petafab` covers no commit of the topic. Its `recreate_swapchain` still counts the surface formats and then fills them, in two calls to `vkGetPhysicalDeviceSurfaceFormatsKHR`, and it has no repeated query (source: `git show petafab:src/NoGraphicsAPI.cpp`, 2026-12-01). The last acceptance criterion therefore does not apply.
- A4: the replay conflicts only in `tests/startup_failures_test.cpp`: two blocks in `087810a` (the list of `#define` stubs, and the function after `pipeline_failures`, where `petafab` adds `optional_capabilities`) and one block in `64d72a6`. `src/NoGraphicsAPI.cpp` merges with no conflict, and `f1b48bd` applies cleanly (source: trial rebase on `0e1ef38` with `rerere.enabled=false`, 2026-12-01). `.git/rr-cache` holds no resolution of these blocks, so rerere records new preimages.

- [ ] **Step 1: Check the worktree and make the scratch directory**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/surface-formats
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse surface-formats pre-petafab/surface-formats
git -C "$W" rev-list --count main..surface-formats
git -C "$W" merge-base --is-ancestor petafab surface-formats; echo "based=$?"
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: no status lines, `surface-formats`, two equal shas `f1b48bd954bc0398214d8d9909b51b3de1c4d31b`, `3`, `based=1`, and the `B=` line. Otherwise stop and report. `based=1` is the RED value of the first acceptance criterion. Every later step uses `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Measure the RED values on `petafab`**

```bash
git -C "$W" show petafab:src/NoGraphicsAPI.cpp | grep -c 'vkGetPhysicalDeviceSurfaceFormatsKHR('
git -C "$W" show petafab:tests/startup_failures_test.cpp | grep -c '^void surface_format_failures('
git -C "$W" show petafab:tests/startup_failures_test.cpp | grep -c '^    surface_format_failures(device);$'
```

Expected: `2`, `0`, `0`. `petafab` counts the surface formats and fills them in a second call, which is the bug the topic fixes, so no commit of the topic is dropped. Step 10 measures the same three counts on the topic. If the first count is not `2`, `petafab` moved: stop and report.

- [ ] **Step 3: Start the rebase**

```bash
GIT_EDITOR=true git -C "$W" rebase --onto petafab main surface-formats
git -C "$W" status --porcelain
```

Expected: the rebase stops at the first commit with `Auto-merging src/NoGraphicsAPI.cpp`, `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp` and `error: could not apply 087810a... fix(vulkan): query the surface formats with one call`. This clone has `rerere.enabled`, so git also prints `Recorded preimage for 'tests/startup_failures_test.cpp'`, or `Resolved 'tests/startup_failures_test.cpp' using previous resolution.` Either is fine: step 5 checks the result. The status prints exactly these 2 lines:

```
M  src/NoGraphicsAPI.cpp
UU tests/startup_failures_test.cpp
```

If another file is conflicted, run `git -C "$W" rebase --abort`, then stop and report: `petafab` moved since this step was written.

- [ ] **Step 4: Resolve `tests/startup_failures_test.cpp` in commit `087810a`**

The file has two conflict blocks. In the list of `#define` stubs, `petafab` adds the stubs of `vkGetPhysicalDeviceFeatures2`, `vkGetPhysicalDeviceProperties2` and `vkGetDescriptorSetLayoutSupport`, and the topic adds the stubs of `vkGetPhysicalDeviceSurfaceFormatsKHR` and `vkGetPhysicalDeviceSurfaceCapabilities2KHR` at the same place. After `pipeline_failures`, `petafab` adds `optional_capabilities`, and the topic adds `surface_format_failures`. Both blocks take `petafab`'s side, then the topic's side. In the second block the function closing brace of `optional_capabilities` and a blank line go between the two, because git left only one closing `}` after the block. The stub functions and the call `surface_format_failures(device);` in `main` merged with no conflict.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 5')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n>>>>>>> 087810a ') == 2, 'expected exactly two conflict blocks'
blocks = []
pos = 0
for _ in range(2):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 087810a ', mid)
    end_line = s.index('\n', end) + 1
    blocks.append((start, s[start + len('<<<<<<< HEAD\n'):mid], s[mid + len('=======\n'):end], end_line))
    pos = end_line
(start1, ours1, theirs1, end1), (start2, ours2, theirs2, end2) = blocks
assert ours1 == ('#define vkGetPhysicalDeviceFeatures2 test_vkGetPhysicalDeviceFeatures2\n'
                 '#define vkGetPhysicalDeviceProperties2 test_vkGetPhysicalDeviceProperties2\n'
                 '#define vkGetDescriptorSetLayoutSupport test_vkGetDescriptorSetLayoutSupport\n'), 'the petafab side of the define list is not the one this step was written for'
assert theirs1 == ('#define vkGetPhysicalDeviceSurfaceFormatsKHR test_vkGetPhysicalDeviceSurfaceFormatsKHR\n'
                   '#define vkGetPhysicalDeviceSurfaceCapabilities2KHR test_vkGetPhysicalDeviceSurfaceCapabilities2KHR\n'), 'the topic side of the define list is not the one this step was written for'
assert ours2.startswith('void optional_capabilities(gpu::Device* device) noexcept\n{\n') and ours2.endswith('    hide_optional_features = false;\n'), 'the petafab side after pipeline_failures is not the one this step was written for'
assert theirs2.startswith('void surface_format_failures(gpu::Device* device) noexcept\n{\n') and theirs2.endswith('        surface_format_counts = {};\n    }\n'), 'the topic side after pipeline_failures is not the one this step was written for'
assert s[end2:].startswith('}\n\n'), 'the line after the second block is not the closing brace'
open(path, 'w').write(s[:start1] + ours1 + theirs1 + s[end1:start2] + ours2 + '}\n\n' + theirs2 + s[end2:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
```

Before: `6`. Then `resolved`. After: `0`. If an `AssertionError` prints, the file is unchanged: run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0` and the script prints `no conflict markers`. Then go on to step 5, which checks that resolution.

- [ ] **Step 5: Check the resolution against the old commit**

```bash
git -C "$W" add tests/startup_failures_test.cpp
diff <(git -C "$W" show --format= 087810a | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`, the comparison prints the lines of `tests/startup_failures_test.cpp` and no `same`. After: only `same`. Every added and removed line of the replayed commit, in both files, equals one of `087810a`, so the fix itself is unchanged and only its context moved. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 6: Commit the resolved commit and continue**

```bash
cat > "$B/msg1" <<'EOF'
fix(vulkan): query the surface formats with one call

The swapchain setup counted the surface formats and then filled them in
a second call. The NVIDIA 615.78.08 Wayland driver returns a short list
for one query under parallel window load. A short count followed by a
full fill then returned VK_INCOMPLETE, and error_from_vk reported it as
a driver error, so device creation failed.

Query once with the full capacity, as the extension enumerations do.
VK_INCOMPLETE now means more than max_surface_formats formats and maps
to Error::unsupported. A short list still holds the SRGB_NONLINEAR
entries. An extended color space can still meet a short list. That
case is a separate bead.

The test stubs the format and capabilities queries and calls
recreate_swapchain on a headless device, because main has no Linux
presentation path.

Replayed onto petafab (nga-col.43.7). Resolved
tests/startup_failures_test.cpp in two places. In the list of injected
entry points, petafab adds the stubs of vkGetPhysicalDeviceFeatures2,
vkGetPhysicalDeviceProperties2 and vkGetDescriptorSetLayoutSupport, and
the two surface stubs of this commit follow them. After
pipeline_failures, petafab adds optional_capabilities, and
surface_format_failures follows it. src/NoGraphicsAPI.cpp merged with
no conflict: petafab's recreate_swapchain still counts the surface
formats and then fills them in a second call.

Refs: nga-col.5

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_0153XfARmbjXdLCTbFNfbeCJ
EOF
diff <(git -C "$W" log -1 --format=%B 087810a | grep -v '^$') <(grep -v '^$' "$B/msg1") | grep -c '^<'
git -C "$W" commit -F "$B/msg1"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
```

The message is the original message of `087810a` with one paragraph added before its `Refs:` line. The `diff` count is `0`: no non-blank line of the original message is lost. Any other count: do not commit, fix `$B/msg1` against `git -C "$W" log -1 --format=%B 087810a`, and run the step again. Expected after that: the commit prints `[detached HEAD <sha>] fix(vulkan): query the surface formats with one call`. The rebase then stops at `Rebasing (2/3)` with `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp` and `error: could not apply 64d72a6... test(vulkan): move the surface format test next to the command failures`. The status prints only `UU tests/startup_failures_test.cpp`. A conflict in another file: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 7: Resolve `tests/startup_failures_test.cpp` in commit `64d72a6`**

The commit moves `surface_format_failures` from after `pipeline_failures` to after `command_failures`. The move to after `command_failures` applied with no conflict. The removal conflicts, because the old copy now follows `petafab`'s `optional_capabilities`. The topic side of the block is empty. `petafab`'s side holds `optional_capabilities`, a blank line and the old copy of `surface_format_failures`. The resolution keeps that side up to the start of `void surface_format_failures(` and drops the old copy.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 8')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> 64d72a6 ') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> 64d72a6 ', mid)
end_line = s.index('\n', end) + 1
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
assert theirs == '', 'the topic side is not empty'
assert ours.startswith('void optional_capabilities(gpu::Device* device) noexcept\n{\n') and ours.count('void surface_format_failures(') == 1, 'the petafab side is not the one this step was written for'
keep = ours[:ours.index('void surface_format_failures(')]
assert keep.endswith('    hide_optional_features = false;\n}\n\n'), 'optional_capabilities does not end where this step expects'
assert s.count('void surface_format_failures(') == 2, 'expected the moved copy and the old copy of surface_format_failures'
open(path, 'w').write(s[:start] + keep + s[end_line:])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
grep -c '^void surface_format_failures(' "$W/tests/startup_failures_test.cpp"
```

Before: `3`. Then `resolved`. After: `0` and `1`. On an `AssertionError`, run `git -C "$W" rebase --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 8 checks it.

- [ ] **Step 8: Check the resolution against the old commit**

```bash
git -C "$W" add tests/startup_failures_test.cpp
diff <(git -C "$W" show --format= 64d72a6 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
```

Before the `git add`: the lines of `tests/startup_failures_test.cpp` and no `same`. After: only `same`. If `same` does not print, do not commit: run `git -C "$W" rebase --abort`, then stop and report the diff.

- [ ] **Step 9: Commit the resolved commit and finish the rebase**

```bash
cat > "$B/msg2" <<'EOF'
test(vulkan): move the surface format test next to the command failures

The linux-wsi and presentation topics add their tests after
pipeline_failures. The surface format test there conflicted with them
in the merge into integration.

Replayed onto petafab (nga-col.43.7). Resolved
tests/startup_failures_test.cpp: petafab adds optional_capabilities
after pipeline_failures, so the old copy of surface_format_failures,
which this commit removes, follows optional_capabilities. The
resolution keeps optional_capabilities whole and removes only the old
copy. The move to after command_failures applied with no conflict.

Refs: nga-col.5

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_0153XfARmbjXdLCTbFNfbeCJ
EOF
diff <(git -C "$W" log -1 --format=%B 64d72a6 | grep -v '^$') <(grep -v '^$' "$B/msg2") | grep -c '^<'
git -C "$W" commit -F "$B/msg2"
GIT_EDITOR=true git -C "$W" rebase --continue
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

The message is the original message of `64d72a6` with one paragraph added before its `Refs:` line. The `diff` count is `0`; any other count: do not commit, fix `$B/msg2` against the original, and run the step again. Expected after that: the commit line `[detached HEAD <sha>] test(vulkan): move the surface format test next to the command failures`, then `Rebasing (3/3)` with no conflict, `Successfully rebased and updated refs/heads/surface-formats.`, no status lines, and `surface-formats`. A conflict at `(3/3)`: run `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 10: Compare the replayed commits with the old ones**

```bash
git -C "$W" merge-base --is-ancestor petafab surface-formats; echo "based=$?"
git -C "$W" log --oneline petafab..surface-formats
git -C "$W" range-diff --creation-factor=100 main..pre-petafab/surface-formats petafab..surface-formats > "$B/range-diff.txt"
grep -E '^[0-9-]+: ' "$B/range-diff.txt"
pm() { git -C "$W" show --format= "$1" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
set -- $(git -C "$W" rev-list --reverse main..pre-petafab/surface-formats)
for n in $(git -C "$W" rev-list --reverse petafab..surface-formats); do
    diff <(pm "$1") <(pm "$n") > /dev/null && echo "same $(git -C "$W" rev-parse --short=7 "$1")" || echo "FAIL: $(git -C "$W" rev-parse --short=7 "$1") changed"
    shift
done | tee "$B/pairs.txt"
git -C "$W" diff --stat petafab surface-formats | tail -1
git -C "$W" diff --stat main pre-petafab/surface-formats | tail -1
grep -c 'vkGetPhysicalDeviceSurfaceFormatsKHR(' "$W/src/NoGraphicsAPI.cpp"
grep -c '^void surface_format_failures(' "$W/tests/startup_failures_test.cpp"
grep -c '^    surface_format_failures(device);$' "$W/tests/startup_failures_test.cpp"
```

Before (step 1): `based=1`. After: `based=0`. The log prints 3 lines, newest first: `fix(vulkan): query the surface formats again when the requested pair is absent`, `test(vulkan): move the surface format test next to the command failures`, `fix(vulkan): query the surface formats with one call`. The range-diff pairs all 3 commits: `1:  087810a !`, `2:  64d72a6 !`, `3:  f1b48bd !`. A `!` comes from moved context, and for `087810a` and `64d72a6` also from the paragraph added to the message. The loop prints `same 087810a`, `same 64d72a6`, `same f1b48bd` and no `FAIL:` line. The two `--stat` lines are equal: `2 files changed, 84 insertions(+), 19 deletions(-)`. A `FAIL:` line or two different `--stat` lines mean that the replay changed the fix: stop and report. The three counts: before (step 2) `2`, `0`, `0`; after `1`, `1`, `1`. The one call of `vkGetPhysicalDeviceSurfaceFormatsKHR` sits in the bounded query loop of `f1b48bd`, so `recreate_swapchain`, which `set_swapchain_format` and `set_swapchain_vsync` call, no longer counts before it fills.

- [ ] **Step 11: Run `test_startup_failures` in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target NoGraphicsAPI test_startup_failures > "$B/dbg.build" 2>&1; echo build=$?
grep -E ': warning: ' "$B/dbg.build"
ctest --test-dir "$B/dbg" -R '^test_startup_failures' --timeout 120 -V > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -oE 'FAIL: .*' "$B/dbg.ctest" | tee "$B/fails.txt"
grep -cvE '^FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' "$B/fails.txt"
grep -E 'Startup failure returns and cleanup:|tests passed|\*\*\*' "$B/dbg.ctest"
```

Expected: `cfg=ok`, `build=0`, and exactly one warning line, `<W>/src/NoGraphicsAPI.cpp:<line>:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]`, on `petafab`'s transfer-queue mask, which the `clang-warnings` topic fixes and this topic does not touch. Then `ctest=8`, and exactly the 2 inherited `FAIL:` lines of bug nga-col.45:

```
FAIL: available and optional extensions are omitted from the diagnostic [No compatible GPU found.
FAIL: all missing required extensions are listed [No compatible GPU found.
```

The count of other `FAIL:` lines is `0`. The last grep prints a line that ends `Startup failure returns and cleanup: 2 failures`, `0% tests passed, 1 tests failed out of 1` and the `***Failed` line of the test. By the Global Constraint "Inherited failure" this is a pass. Any other `FAIL:` line, or a count other than `2 failures`, is a finding: stop and report it. A `***Skipped` line means that the device lacks a required feature: stop and report. Steps 12 to 14 show that the surface format checks run and can fail on this base.

- [ ] **Step 12: Prove that the test sees a count query before the fill**

The mutant puts a count query back in front of the fill, as `petafab` has it: a list that grows between the two queries then returns `VK_INCOMPLETE`. The `--run` command drops the 2 inherited `FAIL:` lines and keeps the summary line, so the control run is green, and a run that dies before its summary prints nothing and is red. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures > /dev/null && { $B/dbg/tests/test_startup_failures 2>&1; true; } | grep -vE '^FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' | grep -E '^(FAIL: |Startup failure returns and cleanup: )'" \
    --expect '^FAIL: a format list that grows after the first query keeps the swapchain setup \[' \
    --edit src/NoGraphicsAPI.cpp 'uint32 surface_format_count = max_surface_formats;' \
    'uint32 surface_format_count = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(device.physical_device, device.surface, &surface_format_count, nullptr); if (surface_format_count > max_surface_formats) surface_format_count = max_surface_formats;' ) > "$B/mutate-count.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate-count.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate-count.txt` is `KILLED`, the lines that match `--expect` include `FAIL: a format list that grows after the first query keeps the swapchain setup []`, and the status prints nothing, because `mutate.sh` put the file back. `SURVIVED` or `WRONG REASON` means that the test does not see the count query: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 13: Prove that the test sees a single query when the pair is absent**

The mutant bounds the query loop of `f1b48bd` to one query, so a short first list that lacks the extended color space fails the setup. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures > /dev/null && { $B/dbg/tests/test_startup_failures 2>&1; true; } | grep -vE '^FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' | grep -E '^(FAIL: |Startup failure returns and cleanup: )'" \
    --expect '^FAIL: a color space missing from a short first list is found by a second query \[' \
    --edit src/NoGraphicsAPI.cpp 'query < max_surface_format_queries && !format_supported' 'query < 1 && !format_supported' ) > "$B/mutate-loop.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate-loop.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line `KILLED`, the matched line `FAIL: a color space missing from a short first list is found by a second query []`, and no status lines. `SURVIVED` or `WRONG REASON`: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 14: Prove that the test sees a truncated list taken as complete**

The mutant maps `VK_INCOMPLETE` to `Error::none`, so a surface with more formats than `max_surface_formats` passes on its first 64 entries. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures > /dev/null && { $B/dbg/tests/test_startup_failures 2>&1; true; } | grep -vE '^FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' | grep -E '^(FAIL: |Startup failure returns and cleanup: )'" \
    --expect '^FAIL: more formats than the wrapper holds reject the surface \[' \
    --edit src/NoGraphicsAPI.cpp 'format_result == VK_INCOMPLETE ? Error::unsupported : ' 'format_result == VK_INCOMPLETE ? Error::none : ' ) > "$B/mutate-incomplete.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate-incomplete.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line `KILLED`, the matched line `FAIL: more formats than the wrapper holds reject the surface []`, and no status lines. `SURVIVED` or `WRONG REASON`: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 15: Record the task in the bd notes**

```bash
{
    echo "Task 7: surface-formats replayed onto petafab. New tip: $(git -C "$W" rev-parse surface-formats)."
    echo "Conflicts: 087810a in tests/startup_failures_test.cpp, two blocks. The #define stub list takes petafab's 3 stubs (vkGetPhysicalDeviceFeatures2, vkGetPhysicalDeviceProperties2, vkGetDescriptorSetLayoutSupport), then the topic's 2 surface stubs. After pipeline_failures, petafab's optional_capabilities comes first, then surface_format_failures. src/NoGraphicsAPI.cpp auto-merged. 64d72a6 in tests/startup_failures_test.cpp, one block: the topic side is empty; petafab's side is kept up to the start of the old copy of surface_format_failures, which the commit removes. f1b48bd applied with no conflict."
    echo "Dropped: none. petafab's recreate_swapchain counts and then fills the surface formats in two calls (git show petafab:src/NoGraphicsAPI.cpp | grep -c 'vkGetPhysicalDeviceSurfaceFormatsKHR(' prints 2; the topic prints 1)."
    echo "Metal: the topic has no Metal hunk."
    echo "range-diff --creation-factor=100 main..pre-petafab/surface-formats petafab..surface-formats:"
    cat "$B/range-diff.txt"
    echo "Added and removed lines per pair:"
    cat "$B/pairs.txt"
    echo "Debug build, ctest -R '^test_startup_failures': only the 2 inherited FAIL lines of nga-col.45 (Global Constraints, Inherited failure):"
    cat "$B/fails.txt"
    grep -E 'Startup failure returns and cleanup:' "$B/dbg.ctest"
    echo "Mutant, count query before the fill: $(head -1 "$B/mutate-count.txt")"
    echo "Mutant, one query in the loop: $(head -1 "$B/mutate-loop.txt")"
    echo "Mutant, VK_INCOMPLETE as Error::none: $(head -1 "$B/mutate-incomplete.txt")"
} > "$B/note.txt"
( cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd note nga-col.43.7 --file "$B/note.txt" )
```

Expected: `bd note` exits 0. `bd show nga-col.43.7` then shows the note with the range-diff, 3 `same` lines, the 2 inherited `FAIL:` lines and 3 `KILLED`. No commit: the rebase wrote the commits.

- [ ] **Step 16: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
```

Expected: `clean`, and no status lines.

---

### Task 8: Replay `calibrated-timestamps` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** The branch `calibrated-timestamps` holds its commits on top of `petafab`, with its conflicts in `src/NoGraphicsAPI.cpp` and `tests/CMakeLists.txt` resolved, and with its Metal definition of `calibrate_timestamps` kept under the Metal rule of the Global Constraints.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab calibrated-timestamps` exits 0. The range-diff against `pre-petafab/calibrated-timestamps` is in the bd task notes.
- In a Debug build of the topic, `ctest -R '^test_(timestamp_calibration|api)$'` passes.
- `git grep -n 'calibrate_timestamps(' calibrated-timestamps -- src/NoGraphicsAPIMetal.mm` prints one definition. The Metal record follows the Metal rule of the Global Constraints: a commit message when the definition was adapted or stubbed, the bd task notes when it applied unchanged.

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (conflicts resolved in steps 4, 7 and 10)
- Modify: `tests/CMakeLists.txt` (conflict resolved in step 4)
- Modify: `src/NoGraphicsAPIMetal.mm` (through the rebase, no conflict)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (through the rebase, no conflict)
- Modify: `tests/api_test.cpp` (through the rebase, no conflict)
- Modify: `docs/vulkan-support.md` (through the rebase, no conflict)
- Modify: `docs/metal-support.md` (through the rebase, no conflict)
- Create: `tests/timestamp_calibration_test.cpp` (through the rebase, no conflict; the file is absent on `petafab`)

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/calibrated-timestamps` (source: Task 1 Produces).
- Produces: branch `calibrated-timestamps` based on `petafab`. `[[nodiscard]] TimestampCalibration calibrate_timestamps(Device* device) noexcept` and `DeviceCaps::calibrated_timestamps`, unchanged.

**Assumptions:**
- A1: the worktree `.worktrees/calibrated-timestamps` holds `calibrated-timestamps` (source: `git worktree list`, 2026-11-30).
  - checked 2026-12-01: holds. The worktree is clean, on `calibrated-timestamps` at `7d1fc5b`, equal to `pre-petafab/calibrated-timestamps`.
- A2: the spec of the topic is `2026-10-26-calibrated-timestamps-design.md` on branch `plans`, section "Metal backend".
  - checked 2026-12-01: holds. The section is `## Metal backend (`src/NoGraphicsAPIMetal.mm`)`.
- A3 (added by the specifier, 2026-12-01): a trial rebase of `pre-petafab/calibrated-timestamps` onto `petafab` (`0e1ef38`) in a scratch worktree, with rerere off, stops three times: at `14041d3` (`src/NoGraphicsAPI.cpp` 2 blocks, `tests/CMakeLists.txt` 1 block), at `aa1eab4` (`src/NoGraphicsAPI.cpp` 4 blocks) and at `7d1fc5b` (`src/NoGraphicsAPI.cpp` 3 blocks). `5463da2` (Metal) and `7586088` (docs) apply with no conflict. With the resolutions of steps 4, 7 and 10, the topic diff against `petafab` equals the old topic diff against `main` except the size of `enabled_device_extensions` (old 7 to 8, new 10 to 11), and `test_timestamp_calibration` and `test_api` pass in a Debug build.
- A4 (added by the specifier, 2026-12-01): `petafab` already enables `VK_KHR_calibrated_timestamps` itself, inside `#if defined(_WIN32)` when `presentation` and `selected.relative_present` hold (`git show petafab:src/NoGraphicsAPI.cpp`, the `enabled_device_extensions` block of `create_device`). The topic pushes the name too when `calibrated_timestamps` holds, so on that Windows path the name appears twice. `/usr/share/vulkan/registry/validusage.json` holds no `VkDeviceCreateInfo` rule against a repeated name. The resolution sizes the array for the worst case (11) and does not edit petafab's line, which `linux-wsi` also edits. The commit message of step 5 records this.

- [ ] **Step 1: Check the worktree**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse calibrated-timestamps pre-petafab/calibrated-timestamps
git -C "$W" rev-parse petafab
git -C "$W" log --oneline main..calibrated-timestamps
```

Expected: no status lines, `calibrated-timestamps`, two equal shas (`7d1fc5be37a9f4a6d2740797633e74798d8adfe4`), `0e1ef38dc43bfed5015d9828d85096121b128630`, and 5 lines:

```
7d1fc5b refactor(vulkan): place the calibration members away from lines that other topics edit
aa1eab4 refactor(vulkan): query the time domains once for the selected device, KHR only (nga-col.7)
7586088 docs(api): name no clock behind the Metal CPU timestamp (nga-col.7)
5463da2 feat(metal): pair a GPU tick with the CPU clock through sampleTimestamps (nga-col.7)
14041d3 feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)
```

Otherwise stop and report: the resolutions below were written against these exact commits.

- [ ] **Step 2: Record the RED values**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
git -C "$W" merge-base --is-ancestor petafab calibrated-timestamps; echo "ancestor=$?"
git -C "$W" grep -n 'calibrate_timestamps(' petafab -- src/NoGraphicsAPIMetal.mm; echo "metal=$?"
git -C "$W" grep -n 'add_test(NAME test_timestamp_calibration ' petafab -- tests/CMakeLists.txt; echo "test=$?"
```

Expected: `ancestor=1`, `metal=1` with no line before it, `test=1` with no line before it. `petafab` holds neither the Metal definition nor the test.

- [ ] **Step 3: Start the rebase**

The rebase runs with rerere off. Steps 4, 7 and 10 assert the exact text of each conflict, and a resolution that rerere replayed from an older joint would replace that text before the assert sees it.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
GIT_EDITOR=true git -C "$W" -c rerere.enabled=false rebase --onto petafab main calibrated-timestamps 2>&1 | grep -E '^(CONFLICT|error: could not apply)'
git -C "$W" diff --name-only --diff-filter=U
```

Expected: the rebase stops at the first commit:

```
CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp
CONFLICT (content): Merge conflict in tests/CMakeLists.txt
error: could not apply 14041d3... feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)
src/NoGraphicsAPI.cpp
tests/CMakeLists.txt
```

If the rebase stops at another commit or names other files, run `git -C "$W" rebase --abort`, then stop and report: `petafab` or the topic moved since the Spec-base.

- [ ] **Step 4: Resolve `14041d3`**

`petafab` adds three `Candidate` members and `test_texture_views` at the lines where this commit adds its own; both sides stay. `petafab` grows `enabled_device_extensions` to 10 entries, and this commit adds one, so the array holds 11 (the worst case is 6 always-on or conditional entries, 1 swapchain, 3 present timing and 1 swapchain maintenance on Windows, plus the calibrated one).

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
W="$W" python3 - <<'EOF'
import os
import re
from pathlib import Path

BLOCK = re.compile(r"<<<<<<< [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n", re.S)


def resolve(path, table):
    p = Path(os.environ["W"], path)
    s = p.read_text()
    blocks = BLOCK.findall(s)
    assert len(blocks) == len(table), f"{path}: {len(blocks)} conflict blocks, expected {len(table)}"
    for index, ((ours, theirs), (want_ours, want_theirs, _)) in enumerate(zip(blocks, table)):
        assert ours == want_ours, f"{path} block {index}: petafab side differs:\n{ours}"
        assert theirs == want_theirs, f"{path} block {index}: topic side differs:\n{theirs}"
    rows = iter(table)
    s = BLOCK.sub(lambda match: next(rows)[2], s)
    assert "<<<<<<<" not in s and "=======\n" not in s and ">>>>>>>" not in s
    p.write_text(s)
    print(f"resolved {len(table)} block(s) in {path}")


resolve("src/NoGraphicsAPI.cpp", [
    ("""    bool swapchain_maintenance = false;
    bool relative_present = false;
    bool descriptor_heap = false;
""", """    const char* calibrated_timestamps_extension = nullptr; // Enabled when the device and host time domains are both available.
""", """    bool swapchain_maintenance = false;
    bool relative_present = false;
    bool descriptor_heap = false;
    const char* calibrated_timestamps_extension = nullptr; // Enabled when the device and host time domains are both available.
"""),
    ("""    const char* enabled_device_extensions[10]{};
""", """    const char* enabled_device_extensions[8]{};
""", """    const char* enabled_device_extensions[11]{};
"""),
])
resolve("tests/CMakeLists.txt", [
    ("""add_executable(test_texture_views texture_views_test.cpp)
NoGraphicsAPI_disable_exceptions(test_texture_views)
target_link_libraries(test_texture_views PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_texture_views COMMAND test_texture_views)
set_tests_properties(test_texture_views PROPERTIES
""", """add_executable(test_timestamp_calibration timestamp_calibration_test.cpp)
NoGraphicsAPI_disable_exceptions(test_timestamp_calibration)
target_link_libraries(test_timestamp_calibration PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_timestamp_calibration COMMAND test_timestamp_calibration)
set_tests_properties(test_timestamp_calibration PROPERTIES
""", """add_executable(test_texture_views texture_views_test.cpp)
NoGraphicsAPI_disable_exceptions(test_texture_views)
target_link_libraries(test_texture_views PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_texture_views COMMAND test_texture_views)
set_tests_properties(test_texture_views PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_timestamp_calibration timestamp_calibration_test.cpp)
NoGraphicsAPI_disable_exceptions(test_timestamp_calibration)
target_link_libraries(test_timestamp_calibration PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_timestamp_calibration COMMAND test_timestamp_calibration)
set_tests_properties(test_timestamp_calibration PROPERTIES
"""),
])
EOF
grep -c '^<<<<<<< ' "$W/src/NoGraphicsAPI.cpp"
grep -c '^<<<<<<< ' "$W/tests/CMakeLists.txt"
```

Expected: `resolved 2 block(s) in src/NoGraphicsAPI.cpp`, `resolved 1 block(s) in tests/CMakeLists.txt`, then `0` and `0`. Before this step the two counts are `2` and `1`.

If an assert fails, run `git -C "$W" rebase --abort`, then stop and report the assert message.

- [ ] **Step 5: Commit `14041d3` with its resolution paragraph**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
git -C "$W" add src/NoGraphicsAPI.cpp tests/CMakeLists.txt
git -C "$W" diff --name-only --diff-filter=U; echo "unmerged-listed"
D=$(mktemp -d /tmp/nga-petafab.XXXX)
W="$W" D="$D" python3 - <<'EOF'
import os
import re
import subprocess
import textwrap
from pathlib import Path

original = "14041d3"
paragraph = ("Replay onto petafab (nga-col.43.8). src/NoGraphicsAPI.cpp: petafab adds swapchain_maintenance, relative_present and "
             "descriptor_heap to Candidate where this commit adds calibrated_timestamps_extension; both stay. petafab grows "
             "enabled_device_extensions to 10 entries for the descriptor buffer path and the Windows present timing extensions, "
             "and this commit adds one entry, so the array holds 11. On Windows with relative present, petafab enables "
             "VK_KHR_calibrated_timestamps as well, so the name can appear twice; no valid usage rule of VkDeviceCreateInfo "
             "forbids a repeated name. tests/CMakeLists.txt: petafab adds test_texture_views where this commit adds "
             "test_timestamp_calibration; both stay.")
message = subprocess.run(["git", "-C", os.environ["W"], "log", "-1", "--format=%B", original],
                         check=True, capture_output=True, text=True).stdout.strip()
paragraphs = message.split("\n\n")
wrapped = textwrap.fill(paragraph, width=80)
if len(paragraphs) > 1 and all(re.match(r"[A-Za-z][A-Za-z-]*: \S", line) for line in paragraphs[-1].splitlines()):
    paragraphs.insert(len(paragraphs) - 1, wrapped)
else:
    paragraphs.append(wrapped)
Path(os.environ["D"], "msg").write_text("\n\n".join(paragraphs) + "\n")
print("\n\n".join(paragraphs))
EOF
git -C "$W" commit -q -F "$D/msg" --date="$(git -C "$W" log -1 --format=%aI 14041d3)"; echo "commit=$?"
tmp-rm "$D"
git -C "$W" log -1 --format='%s%n%ad'
```

Expected: `unmerged-listed` with no file line before it, the message printed with the new paragraph between the body and the `Co-Authored-By:` / `Claude-Session:` trailers, `commit=0`, then the subject `feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)` and the author date `Mon Oct 26 12:03:21 2026 +0200`. The pre-commit hook rejects staged conflict markers; if it fires, stop and report.

- [ ] **Step 6: Continue to the second stop**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
GIT_EDITOR=true git -C "$W" -c rerere.enabled=false rebase --continue 2>&1 | grep -E '^(CONFLICT|error: could not apply)'
git -C "$W" diff --name-only --diff-filter=U
git -C "$W" log --oneline petafab..HEAD
```

Expected: `5463da2` and `7586088` apply with no conflict, and the rebase stops at `aa1eab4`:

```
CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp
error: could not apply aa1eab4... refactor(vulkan): query the time domains once for the selected device, KHR only (nga-col.7)
src/NoGraphicsAPI.cpp
```

followed by 3 commit lines with the subjects `docs(api): name no clock behind the Metal CPU timestamp (nga-col.7)`, `feat(metal): pair a GPU tick with the CPU clock through sampleTimestamps (nga-col.7)` and `feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)`. Any other stop: `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 7: Resolve `aa1eab4`**

`petafab` adds `descriptor_stages` after `format_count`, where this commit adds the time-domain constants; both stay. The `Candidate` member and its assignment in `inspect_candidate` become `bool calibrated_timestamps` after `petafab`'s `descriptor_heap` lines. The time-domain query goes before `enabled_device_extensions`, which keeps 11 entries.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
W="$W" python3 - <<'EOF'
import os
import re
from pathlib import Path

BLOCK = re.compile(r"<<<<<<< [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n", re.S)


def resolve(path, table):
    p = Path(os.environ["W"], path)
    s = p.read_text()
    blocks = BLOCK.findall(s)
    assert len(blocks) == len(table), f"{path}: {len(blocks)} conflict blocks, expected {len(table)}"
    for index, ((ours, theirs), (want_ours, want_theirs, _)) in enumerate(zip(blocks, table)):
        assert ours == want_ours, f"{path} block {index}: petafab side differs:\n{ours}"
        assert theirs == want_theirs, f"{path} block {index}: topic side differs:\n{theirs}"
    rows = iter(table)
    s = BLOCK.sub(lambda match: next(rows)[2], s)
    assert "<<<<<<<" not in s and "=======\n" not in s and ">>>>>>>" not in s
    p.write_text(s)
    print(f"resolved {len(table)} block(s) in {path}")


TIME_DOMAIN_QUERY = """    bool calibrated_timestamps = false;
    if (selected.calibrated_timestamps)
    {
        const PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR get_time_domains =
            load_instance_proc<PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR>(state->instance, "vkGetPhysicalDeviceCalibrateableTimeDomainsKHR");
        VkTimeDomainKHR domains[max_time_domains]{};
        uint32 domain_count = max_time_domains;
        bool device_domain = false;
        bool host_domain = false;
        if (get_time_domains && get_time_domains(state->physical_device, &domain_count, domains) == VK_SUCCESS)
        {
            for (uint32 index = 0; index < domain_count; ++index)
            {
                device_domain |= domains[index] == VK_TIME_DOMAIN_DEVICE_KHR;
                host_domain |= domains[index] == host_time_domain;
            }
        }
        calibrated_timestamps = device_domain && host_domain;
    }
"""
DESCRIPTOR_STAGES = """constexpr VkShaderStageFlags descriptor_stages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_TASK_BIT_EXT |
    VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT;
"""
TIME_DOMAIN_CONSTANTS = """constexpr uint32 max_time_domains = 8; // The Vulkan specification defines four.
#if defined(_WIN32)
constexpr VkTimeDomainKHR host_time_domain = VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR;
#else
constexpr VkTimeDomainKHR host_time_domain = VK_TIME_DOMAIN_CLOCK_MONOTONIC_KHR;
#endif
constexpr VkCalibratedTimestampInfoKHR calibration_infos[2]{
    {.sType = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, .timeDomain = VK_TIME_DOMAIN_DEVICE_KHR},
    {.sType = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, .timeDomain = host_time_domain},
};
"""
PETAFAB_ASSIGNMENTS = """    result.relative_present = features.present_timing.presentAtRelativeTime == VK_TRUE;
    result.swapchain_maintenance = surface && features.swapchain_maintenance1.swapchainMaintenance1 == VK_TRUE;
#if defined(NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION)
    result.swapchain_maintenance = false;
#endif
    result.descriptor_heap = native_heap;
"""
CALIBRATED_ASSIGNMENT = """    result.calibrated_timestamps = has_name({extensions, extension_count}, VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME);
"""

resolve("src/NoGraphicsAPI.cpp", [
    (DESCRIPTOR_STAGES, TIME_DOMAIN_CONSTANTS, DESCRIPTOR_STAGES + TIME_DOMAIN_CONSTANTS),
    ("""    bool swapchain_maintenance = false;
    bool relative_present = false;
    bool descriptor_heap = false;
    const char* calibrated_timestamps_extension = nullptr; // Enabled when the device and host time domains are both available.
""", """    bool calibrated_timestamps = false;
""", """    bool swapchain_maintenance = false;
    bool relative_present = false;
    bool descriptor_heap = false;
    bool calibrated_timestamps = false;
"""),
    (PETAFAB_ASSIGNMENTS, CALIBRATED_ASSIGNMENT, PETAFAB_ASSIGNMENTS + CALIBRATED_ASSIGNMENT),
    ("""    const char* enabled_device_extensions[11]{};
""", TIME_DOMAIN_QUERY + """    const char* enabled_device_extensions[8]{};
""", TIME_DOMAIN_QUERY + """    const char* enabled_device_extensions[11]{};
"""),
])
EOF
grep -c 'calibrated_timestamps_extension' "$W/src/NoGraphicsAPI.cpp"
grep -c 'const char\* enabled_device_extensions\[11\]{};' "$W/src/NoGraphicsAPI.cpp"
grep -c 'const char\* enabled_device_extensions\[[0-9]*\]{};' "$W/src/NoGraphicsAPI.cpp"
```

Expected: `resolved 4 block(s) in src/NoGraphicsAPI.cpp`, then `0`, `1` and `1`. Before this step: `1`, `1` and `2`. This commit removes every use of `calibrated_timestamps_extension`, and the file keeps one `enabled_device_extensions` array, of 11 entries (before, the conflict holds the `[11]` of step 4 and the `[8]` of the topic).

If an assert fails, run `git -C "$W" rebase --abort`, then stop and report the assert message.

- [ ] **Step 8: Commit `aa1eab4` with its resolution paragraph**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
git -C "$W" add src/NoGraphicsAPI.cpp
git -C "$W" diff --name-only --diff-filter=U; echo "unmerged-listed"
D=$(mktemp -d /tmp/nga-petafab.XXXX)
W="$W" D="$D" python3 - <<'EOF'
import os
import re
import subprocess
import textwrap
from pathlib import Path

original = "aa1eab4"
paragraph = ("Replay onto petafab (nga-col.43.8). src/NoGraphicsAPI.cpp: petafab adds descriptor_stages after format_count, "
             "where this commit adds the time domain constants; both stay. The Candidate member and its assignment in "
             "inspect_candidate become bool calibrated_timestamps after the swapchain_maintenance, relative_present and "
             "descriptor_heap lines that petafab adds. The time domain query goes before enabled_device_extensions, which "
             "keeps 11 entries on petafab.")
message = subprocess.run(["git", "-C", os.environ["W"], "log", "-1", "--format=%B", original],
                         check=True, capture_output=True, text=True).stdout.strip()
paragraphs = message.split("\n\n")
wrapped = textwrap.fill(paragraph, width=80)
if len(paragraphs) > 1 and all(re.match(r"[A-Za-z][A-Za-z-]*: \S", line) for line in paragraphs[-1].splitlines()):
    paragraphs.insert(len(paragraphs) - 1, wrapped)
else:
    paragraphs.append(wrapped)
Path(os.environ["D"], "msg").write_text("\n\n".join(paragraphs) + "\n")
print("\n\n".join(paragraphs))
EOF
git -C "$W" commit -q -F "$D/msg" --date="$(git -C "$W" log -1 --format=%aI aa1eab4)"; echo "commit=$?"
tmp-rm "$D"
git -C "$W" log -1 --format='%s%n%ad'
```

Expected: `unmerged-listed` with no file line before it, the message printed with the new paragraph between the body and the trailers, `commit=0`, then the subject `refactor(vulkan): query the time domains once for the selected device, KHR only (nga-col.7)` and the author date `Mon Oct 26 12:31:26 2026 +0200`.

- [ ] **Step 9: Continue to the third stop**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
GIT_EDITOR=true git -C "$W" -c rerere.enabled=false rebase --continue 2>&1 | grep -E '^(CONFLICT|error: could not apply)'
git -C "$W" diff --name-only --diff-filter=U
```

Expected:

```
CONFLICT (content): Merge conflict in src/NoGraphicsAPI.cpp
error: could not apply 7d1fc5b... refactor(vulkan): place the calibration members away from lines that other topics edit
src/NoGraphicsAPI.cpp
```

Any other stop: `git -C "$W" rebase --abort`, then stop and report.

- [ ] **Step 10: Resolve `7d1fc5b`**

This commit moves the `Candidate` member and its `inspect_candidate` assignment after `texture_compression_etc2` (that part applies by itself), and moves the extension push next to the descriptor extension. The resolution removes the two old lines from after `petafab`'s `descriptor_heap` lines and puts the push after `petafab`'s descriptor heap or descriptor buffer choice.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
W="$W" python3 - <<'EOF'
import os
import re
from pathlib import Path

BLOCK = re.compile(r"<<<<<<< [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n", re.S)


def resolve(path, table):
    p = Path(os.environ["W"], path)
    s = p.read_text()
    blocks = BLOCK.findall(s)
    assert len(blocks) == len(table), f"{path}: {len(blocks)} conflict blocks, expected {len(table)}"
    for index, ((ours, theirs), (want_ours, want_theirs, _)) in enumerate(zip(blocks, table)):
        assert ours == want_ours, f"{path} block {index}: petafab side differs:\n{ours}"
        assert theirs == want_theirs, f"{path} block {index}: topic side differs:\n{theirs}"
    rows = iter(table)
    s = BLOCK.sub(lambda match: next(rows)[2], s)
    assert "<<<<<<<" not in s and "=======\n" not in s and ">>>>>>>" not in s
    p.write_text(s)
    print(f"resolved {len(table)} block(s) in {path}")


PETAFAB_MEMBERS = """    bool swapchain_maintenance = false;
    bool relative_present = false;
    bool descriptor_heap = false;
"""
PETAFAB_ASSIGNMENTS = """    result.relative_present = features.present_timing.presentAtRelativeTime == VK_TRUE;
    result.swapchain_maintenance = surface && features.swapchain_maintenance1.swapchainMaintenance1 == VK_TRUE;
#if defined(NOGRAPHICSAPI_TEST_LEGACY_PRESENTATION)
    result.swapchain_maintenance = false;
#endif
    result.descriptor_heap = native_heap;
"""
PETAFAB_DESCRIPTOR_EXTENSION = """    enabled_device_extensions[enabled_device_extension_count++] = state->descriptor_heap
        ? VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME : VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME;
"""
CALIBRATED_PUSH = """    if (calibrated_timestamps) enabled_device_extensions[enabled_device_extension_count++] = VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME;
"""

resolve("src/NoGraphicsAPI.cpp", [
    (PETAFAB_MEMBERS + """    bool calibrated_timestamps = false;
""", "", PETAFAB_MEMBERS),
    (PETAFAB_ASSIGNMENTS + """    result.calibrated_timestamps = has_name({extensions, extension_count}, VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME);
""", "", PETAFAB_ASSIGNMENTS),
    (PETAFAB_DESCRIPTOR_EXTENSION, """    enabled_device_extensions[enabled_device_extension_count++] = VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME;
""" + CALIBRATED_PUSH, PETAFAB_DESCRIPTOR_EXTENSION + CALIBRATED_PUSH),
])
EOF
grep -c '^    bool calibrated_timestamps = false;' "$W/src/NoGraphicsAPI.cpp"
grep -c 'result.calibrated_timestamps = has_name(' "$W/src/NoGraphicsAPI.cpp"
grep -A1 -F '? VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME : VK_EXT_DESCRIPTOR_BUFFER_EXTENSION_NAME;' "$W/src/NoGraphicsAPI.cpp" | tail -1
```

Expected: `resolved 3 block(s) in src/NoGraphicsAPI.cpp`, then `2`, `1`, and the line `    if (calibrated_timestamps) enabled_device_extensions[enabled_device_extension_count++] = VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME;`. Before this step: `3`, `2` and `=======`. Each moved line sits both at its old place, inside the conflict, and at its new place, applied with no conflict. After: the `Candidate` member once and the local `bool calibrated_timestamps` of `create_device` once, one assignment, and the push right after the descriptor extension choice of `petafab`.

If an assert fails, run `git -C "$W" rebase --abort`, then stop and report the assert message.

- [ ] **Step 11: Commit `7d1fc5b` and finish the rebase**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
git -C "$W" add src/NoGraphicsAPI.cpp
git -C "$W" diff --name-only --diff-filter=U; echo "unmerged-listed"
D=$(mktemp -d /tmp/nga-petafab.XXXX)
W="$W" D="$D" python3 - <<'EOF'
import os
import re
import subprocess
import textwrap
from pathlib import Path

original = "7d1fc5b"
paragraph = ("Replay onto petafab (nga-col.43.8). src/NoGraphicsAPI.cpp: the moved Candidate member and inspect_candidate "
             "assignment leave the lines that petafab adds after khr_swapchain_maintenance1 as petafab has them. The "
             "calibrated extension follows the choice that petafab makes between the descriptor heap and the descriptor "
             "buffer extension.")
message = subprocess.run(["git", "-C", os.environ["W"], "log", "-1", "--format=%B", original],
                         check=True, capture_output=True, text=True).stdout.strip()
paragraphs = message.split("\n\n")
wrapped = textwrap.fill(paragraph, width=80)
if len(paragraphs) > 1 and all(re.match(r"[A-Za-z][A-Za-z-]*: \S", line) for line in paragraphs[-1].splitlines()):
    paragraphs.insert(len(paragraphs) - 1, wrapped)
else:
    paragraphs.append(wrapped)
Path(os.environ["D"], "msg").write_text("\n\n".join(paragraphs) + "\n")
print("\n\n".join(paragraphs))
EOF
git -C "$W" commit -q -F "$D/msg" --date="$(git -C "$W" log -1 --format=%aI 7d1fc5b)"; echo "commit=$?"
tmp-rm "$D"
GIT_EDITOR=true git -C "$W" -c rerere.enabled=false rebase --continue 2>&1 | tail -1
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" log --oneline petafab..calibrated-timestamps
```

Expected: `unmerged-listed` with no file line before it, the message printed with the new paragraph appended (this commit has no trailers), `commit=0` (author date `Mon Oct 26 14:03:25 2026 +0200`), `Successfully rebased and updated refs/heads/calibrated-timestamps.`, `calibrated-timestamps`, and 5 lines with the subjects of step 1 in the same order.

- [ ] **Step 12: Check the GREEN values and the range-diff**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
git -C "$W" merge-base --is-ancestor petafab calibrated-timestamps; echo "ancestor=$?"
git -C "$W" grep -n 'calibrate_timestamps(' calibrated-timestamps -- src/NoGraphicsAPIMetal.mm; echo "metal=$?"
git -C "$W" grep -n 'add_test(NAME test_timestamp_calibration ' calibrated-timestamps -- tests/CMakeLists.txt; echo "test=$?"
git -C "$W" range-diff --no-color main..pre-petafab/calibrated-timestamps petafab..calibrated-timestamps | grep -E '^[0-9]+: '
git -C "$W" range-diff --no-color main..pre-petafab/calibrated-timestamps petafab..calibrated-timestamps | grep -E '^    [-+][-+]'
```

Before (step 2): `ancestor=1`, `metal=1`, `test=1`, each with no line. After:

```
ancestor=0
calibrated-timestamps:src/NoGraphicsAPIMetal.mm:1753:TimestampCalibration calibrate_timestamps(Device* device) noexcept
metal=0
calibrated-timestamps:tests/CMakeLists.txt:198:add_test(NAME test_timestamp_calibration COMMAND test_timestamp_calibration)
test=0
```

then 5 pairs: `1: 14041d3 ! 1: <sha>`, `2: 5463da2 = 2: <sha>`, `3: 7586088 = 3: <sha>`, `4: aa1eab4 ! 4: <sha>`, `5: 7d1fc5b ! 5: <sha>`, and exactly these 4 changed code lines, all in pair 1:

```
    --    const char* enabled_device_extensions[7]{};
    -+    const char* enabled_device_extensions[8]{};
    +-    const char* enabled_device_extensions[10]{};
    ++    const char* enabled_device_extensions[11]{};
```

Pairs 4 and 5 differ only in the commit message and in diff context lines. Any other changed `+` or `-` code line means a resolution changed the fix itself: stop and report.

- [ ] **Step 13: Compare the whole topic diff with the old one**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
diff <(git -C "$W" diff main pre-petafab/calibrated-timestamps | grep '^[-+]' | grep -v '^+++\|^---') \
     <(git -C "$W" diff petafab calibrated-timestamps | grep '^[-+]' | grep -v '^+++\|^---'); echo "diff=$?"
git -C "$W" diff --stat petafab calibrated-timestamps | tail -1
```

Expected:

```
32c32
< -    const char* enabled_device_extensions[7]{};
---
> -    const char* enabled_device_extensions[10]{};
52c52
< +    const char* enabled_device_extensions[8]{};
---
> +    const char* enabled_device_extensions[11]{};
diff=1
 8 files changed, 191 insertions(+), 1 deletion(-)
```

The two topic diffs add and remove the same lines except the array size. Before step 3, the right-hand side was `git diff petafab` of the old topic, thousands of lines that undo `petafab`.

- [ ] **Step 14: Build and run the two tests**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(mktemp -d /tmp/nga-petafab.XXXX)
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_timestamp_calibration test_api > "$B/dbg.build" 2>&1; echo build=$?
grep -E ': warning: ' "$B/dbg.build"
ctest --test-dir "$B/dbg" -R '^test_(timestamp_calibration|api)$' --timeout 120 --output-on-failure > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'Test +#|tests passed|Failed|\*\*\*' "$B/dbg.ctest"
"$B/dbg/tests/test_timestamp_calibration" | tail -1
tmp-rm "$B"
```

Expected: `cfg=ok`, `build=0`, exactly one warning line, `<W>/src/NoGraphicsAPI.cpp:<line>:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]` on `petafab`'s transfer-queue mask (`flags & ~(VK_QUEUE_TRANSFER_BIT | ...)`), which the `clang-warnings` topic fixes and this topic does not touch. Then `ctest=0`, the two lines `test_api ... Passed` and `test_timestamp_calibration ... Passed`, `100% tests passed, 0 tests failed out of 2`, and `Timestamp calibration: 0 failures`. Before (step 2): `petafab` holds no `test_timestamp_calibration`, so `ctest -R` there selects only `test_api`.

A `***Skipped` line for `test_timestamp_calibration`, or a last line that starts with `SKIP:`, means that the test exited 77: no device, or the GPU here reports `DeviceCaps::calibrated_timestamps` false. That is not a pass: stop and report it.

- [ ] **Step 15: Record**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
D=$(mktemp -d /tmp/nga-petafab.XXXX)
{
    echo "Task 8 replay of calibrated-timestamps onto petafab $(git -C "$W" rev-parse --short petafab)."
    echo "New tip: $(git -C "$W" rev-parse calibrated-timestamps). Old tip: pre-petafab/calibrated-timestamps $(git -C "$W" rev-parse --short pre-petafab/calibrated-timestamps)."
    echo "No commit dropped: petafab enables VK_KHR_calibrated_timestamps only for Windows present timing and has no calibrate_timestamps."
    echo "Metal: 5463da2 (feat(metal) sampleTimestamps) and 7586088 (docs) applied unchanged, range-diff '='. The Metal definition of calibrate_timestamps was not adapted and was not compiled (no Mac here)."
    echo "Resolutions: 14041d3, aa1eab4 and 7d1fc5b, each named in its commit message. enabled_device_extensions holds 11 (petafab 10 plus 1)."
    echo "Known: on Windows with presentation and relative present, VK_KHR_calibrated_timestamps is in ppEnabledExtensionNames twice (petafab's present-timing push and the topic's). No VkDeviceCreateInfo VUID forbids it; not compiled or run here."
    echo "range-diff main..pre-petafab/calibrated-timestamps petafab..calibrated-timestamps:"
    git -C "$W" range-diff --no-color main..pre-petafab/calibrated-timestamps petafab..calibrated-timestamps
} > "$D/note"
bd note nga-col.43.8 --file "$D/note"; echo "note=$?"
tmp-rm "$D"
git -C "$W" status --porcelain
```

Expected: `note=0` and no status lines. Add the ctest lines of step 14 with a second `bd note nga-col.43.8 "<the lines>"` call. No commit: the rebase wrote the commits.

---

### Task 9: Replay `imgui-backend` onto `petafab`

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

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

**Files:**
- Modify: `tests/CMakeLists.txt` (the conflict of `845de84` in the rebase, then the include line)
- Modify: `examples/NoGraphicsAPI_slang.cmake` (stays deleted: the conflict of `932ed24` in the rebase)
- Create: `cmake/NoGraphicsAPI_slang_flags.cmake`
- Modify: `examples/CMakeLists.txt`
- Modify: `examples/NoGraphicsAPI_slang_flags.txt` (first line only)
- Modify: `tools/write_imgui_spirv.py` (comment only)
- Modify: `tools/write_imgui_spirv_test.py`
- Modify: `docs/imgui.md`
- Modify: `utility/src/imgui_impl_nographicsapi.cpp`
- Modify: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h`
- Modify: `tests/imgui_backend_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` and tag `pre-petafab/imgui-backend` (source: Task 1 Produces). `NoGraphicsAPI_compile_slang`, `NOGRAPHICSAPI_SLANGC`, `NOGRAPHICSAPI_SPIRV_VAL` from `cmake/NoGraphicsAPIShaders.cmake` (source: existing on `petafab`, `2075d4a`). `BumpAllocator(GpuCpuRange<byte> storage, uint64 root_alignment = 256)`, `GpuCpuRange<byte> BumpAllocator::allocate_root(uint64 byte_size)`, `DeviceCaps::root_alignment` (source: existing on `petafab`, `d6e671b`).
- Produces: branch `imgui-backend` based on `petafab`. The CMake file `cmake/NoGraphicsAPI_slang_flags.cmake` with the three exported variables above. The backend API `ImGui_ImplNoGraphicsAPI_*`, unchanged in name and signature.

**Assumptions:**
- A1: the worktree `.worktrees/imgui-backend` holds `imgui-backend` (source: `git worktree list`, 2026-11-30).
- A2: the backend writes its roots with `bump.allocate<ImGuiNgaRoot>()` in `utility/src/imgui_impl_nographicsapi.cpp` (source: code-reality review of the spec, 2026-11-30).
- A3: on `pre-petafab/imgui-backend`, `examples/NoGraphicsAPI_slang.cmake` reads `examples/NoGraphicsAPI_slang_flags.txt` and sets the three `NOGRAPHICSAPI_SLANG_FLAGS_*` variables (source: zoom-out review of the spec, 2026-11-30).
- A4: the topic has 28 commits on `main`, and `git cherry -v petafab pre-petafab/imgui-backend` lists none as covered. A trial rebase onto `0e1ef38` with `rerere.enabled=false` stops twice: at `845de84` in `tests/CMakeLists.txt`, where `petafab` and the topic each add a block at the end of the file, and at `932ed24` on `examples/NoGraphicsAPI_slang.cmake` (modify/delete). The other 26 commits replay as `=` pairs of the range-diff (source: task specifier, trial rebase, 2026-12-01).
- A5: `FlagsFileTest.test_no_tool_holds_a_copy_of_a_flag` of `tools/write_imgui_spirv_test.py` scans every `tools/*.py`. On `petafab` that includes upstream's `tools/compile_shader.py`, which holds flag literals such as `'-fvk-use-c-layout'`, so `test_imgui_spirv_check` fails after the rebase. The acceptance criteria do not freeze `tools/write_imgui_spirv_test.py`, so the task exempts `compile_shader.py` there (source: task specifier, trial run, 2026-12-01).
- A6: upstream's `cmake/NoGraphicsAPIShaders.cmake` runs `find_program` for `NOGRAPHICSAPI_SLANGC` and `NOGRAPHICSAPI_SPIRV_VAL` only inside `NoGraphicsAPI_compile_slang`. `experiments/path-trace-triangle/CMakeLists.txt` reads both variables at configure time and calls no `NoGraphicsAPI_compile_slang`, so the fork file runs the same two `find_program` calls when it is included (source: `git show 0e1ef38:cmake/NoGraphicsAPIShaders.cmake`, task specifier, 2026-12-01).
- A7: on `0e1ef38`, `emit_root_pointer` in `src/NoGraphicsAPI.cpp` asserts that each root address is a multiple of `DeviceCaps::root_alignment`. The RTX 3090 of this host reports `minUniformBufferOffsetAlignment` 64. In a trial Debug build of the replayed topic, 9 of the 13 `test_imgui_backend_*` cases abort on that assert before the fix (source: task specifier, trial run, 2026-12-01).
- A8: the `BumpAllocator` of the backend belongs to the caller: `UpdateTextures` and `RenderDrawData` take `gpu::BumpAllocator& bump`. So `DeviceCaps::root_alignment` goes to the three constructions in `tests/imgui_backend_test.cpp`, and the header comment and `docs/imgui.md` tell the caller to pass it (source: `utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` on `pre-petafab/imgui-backend`).
- A9: `tools/check_root_layouts.py` holds no comment that names `NoGraphicsAPI_slang.cmake` (source: `git grep -n NoGraphicsAPI_slang pre-petafab/imgui-backend -- tools/`, which prints lines of `tools/write_imgui_spirv.py` only). The task leaves it unchanged.

Each bash block that uses `W` sets it. Each bash block after step 2 that uses `B` sets it to the path that step 2 printed: the line `B=${B:?...}` stops the step when `B` is empty. Give each step that builds or runs tests a 600000 ms timeout.

- [ ] **Step 1: Check the worktree and the refs**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse imgui-backend pre-petafab/imgui-backend petafab
git -C "$W" rev-list --count main..imgui-backend
git -C "$W" merge-base --is-ancestor petafab imgui-backend; echo "ancestor=$?"
git -C "$W" diff --stat 0e1ef38dc43bfed5015d9828d85096121b128630 petafab -- cmake/NoGraphicsAPIShaders.cmake tools/compile_shader.py src/NoGraphicsAPI.cpp utility/
```

Expected: no status lines, `imgui-backend`, then `7aa21ac30042942616f46a151074de28e3326ecf` twice and `0e1ef38dc43bfed5015d9828d85096121b128630`, then `28`, `ancestor=1`, and no diff stat line. Otherwise stop and report: the topic or `petafab` moved, and the conflicts of steps 3 to 5 and the flag list of step 11 were measured on these shas.

- [ ] **Step 2: Make the scratch directory and record the flag values of the old file**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=$(mktemp -d /tmp/nga-petafab.XXXX)
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
mkdir -p "$B/old/examples" "$B/probe"
for f in NoGraphicsAPI_slang.cmake NoGraphicsAPI_slang_flags.txt; do
    git -C "$W" show "pre-petafab/imgui-backend:examples/$f" > "$B/old/examples/$f"
done
cat > "$B/probe/CMakeLists.txt" <<'EOF'
cmake_minimum_required(VERSION 3.25)
project(nga_flags_probe NONE)
include(${NGA_FLAGS_FILE})
foreach(flag_name IN ITEMS common spirv spirv_val)
    message(STATUS "probe ${flag_name}=${NOGRAPHICSAPI_SLANG_FLAGS_${flag_name}}")
endforeach()
message(STATUS "probe slangc=${NOGRAPHICSAPI_SLANGC} spirv-val=${NOGRAPHICSAPI_SPIRV_VAL}")
EOF
cmake -S "$B/probe" -B "$B/probe-old" "-DNGA_FLAGS_FILE=$B/old/examples/NoGraphicsAPI_slang.cmake" > "$B/probe-old.log" 2>&1; echo "cfg=$?"
grep -- '-- probe ' "$B/probe-old.log" | tee "$B/flags-old.txt"
echo "B=$B"
```

Expected: `b916186e66aa3c02b72c6ca17455516512ed8049`, `cfg=0`, then these 4 lines:

```
-- probe common=-fvk-use-c-layout;-matrix-layout-row-major
-- probe spirv=-target;spirv;-profile;spirv_1_5;-emit-spirv-directly;-fvk-use-entrypoint-name;-capability;spvDescriptorHeapEXT
-- probe spirv_val=--target-env;vulkan1.4;--scalar-block-layout
-- probe slangc=/usr/bin/slangc spirv-val=/usr/bin/spirv-val
```

These are the values of the three variables on `pre-petafab/imgui-backend`. Keep `B` for every later step.

- [ ] **Step 3: Start the rebase**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
cd "$W"
GIT_EDITOR=true git rebase --onto petafab main imgui-backend
git diff --name-only --diff-filter=U
```

Expected: the rebase stops at commit 1 of 28, with `CONFLICT (content): Merge conflict in tests/CMakeLists.txt` and `Could not apply 845de84... # feat(imgui): ImGui backend target, shader and Init/Shutdown (nga-col.16)`. The last command prints `tests/CMakeLists.txt`.

If the rebase stops at another commit or on another file, run `git -C "$W" rebase --abort`, then stop and report the commit and the files.

- [ ] **Step 4: Resolve `845de84`: keep both blocks, `petafab`'s first**

`petafab` adds a loop at the end of `tests/CMakeLists.txt` that gives each shared test shader one build target. The commit adds the `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND` block at the same place. The resolution keeps the loop, one empty line, then the ImGui block. When rerere replayed a resolution and the file has no markers, the script only checks that shape.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cd "$W"
grep -cE '^(<<<<<<< |=======$|>>>>>>> )' tests/CMakeLists.txt
python3 - tests/CMakeLists.txt <<'EOF'
import sys
from pathlib import Path

path = Path(sys.argv[1])
text = path.read_text()
lines = text.split("\n")
starts = [i for i, line in enumerate(lines) if line.startswith("<<<<<<< ")]
bases = [i for i, line in enumerate(lines) if line.startswith("||||||| ")]
middles = [i for i, line in enumerate(lines) if line == "======="]
ends = [i for i, line in enumerate(lines) if line.startswith(">>>>>>> ")]
if starts or middles or ends or bases:
    assert len(starts) == len(middles) == len(ends) == 1 and not bases, (starts, bases, middles, ends)
    assert starts[0] < middles[0] < ends[0]
    assert lines[starts[0] + 1].startswith("# Shared shader outputs need one build owner"), lines[starts[0] + 1]
    assert lines[middles[0] + 1] == "if(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)", lines[middles[0] + 1]
    lines[middles[0]] = ""
    del lines[ends[0]]
    del lines[starts[0]]
    text = "\n".join(lines)
    path.write_text(text)
    print("resolved by hand")
else:
    print("no markers: rerere replayed a resolution")
assert text.count("    endforeach()\nendforeach()\n\nif(NOGRAPHICSAPI_BUILD_IMGUI_BACKEND)\n") == 1, "petafab's loop is not followed by the ImGui block"
assert text.endswith("    set_tests_properties(test_imgui_spirv_embedded PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60)\nendif()\n"), text[-200:]
print("shape ok")
EOF
grep -cE '^(<<<<<<< |=======$|>>>>>>> )' tests/CMakeLists.txt
git add tests/CMakeLists.txt
python3 - 845de84 "$B/msg-845de84.txt" <<'EOF'
import subprocess
import sys

sha, out = sys.argv[1], sys.argv[2]
message = subprocess.run(["git", "log", "-1", "--format=%B", sha], check=True, capture_output=True, text=True).stdout.rstrip("\n")
body, separator, trailers = message.rpartition("\n\n")
assert separator and trailers.startswith("Co-Authored-By: "), trailers
paragraph = ("Replay onto petafab (nga-col.43.9): tests/CMakeLists.txt conflicted at\n"
             "its end, where petafab adds the loop that gives each shared test shader\n"
             "one build target. The resolution keeps both blocks: petafab's loop\n"
             "first, then the ImGui test block.")
with open(out, "w") as stream:
    stream.write(body + "\n\n" + paragraph + "\n\n" + trailers + "\n")
print("message written")
EOF
git commit -q -F "$B/msg-845de84.txt"
GIT_EDITOR=true git rebase --continue
git diff --name-only --diff-filter=U
```

Before the script: `3`. Then `resolved by hand` (or `no markers: rerere replayed a resolution`, with the first count `0`), `shape ok`, and after the script: `0`. Then `message written`. The rebase goes on and stops at commit 19 of 28, with `CONFLICT (modify/delete): examples/NoGraphicsAPI_slang.cmake deleted in HEAD and modified in 932ed24` and `Could not apply 932ed24... # build(imgui): one Slang flag file for CMake and write_imgui_spirv.py (nga-col.21)`. The last command prints `examples/NoGraphicsAPI_slang.cmake`.

If an assert of the script fires, the conflict is not the one that the trial met: run `git rebase --abort`, then stop and report the assert. If the rebase stops anywhere else, run `git rebase --abort`, then stop and report.

- [ ] **Step 5: Resolve `932ed24`: the file stays deleted**

`petafab` deletes `examples/NoGraphicsAPI_slang.cmake` (`2075d4a`), and the adaptation rule forbids putting it back. The commit keeps its other changes. The flag parsing that it added to the deleted file comes back in the fork file of step 8, committed in step 11.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cd "$W"
git status --porcelain examples/NoGraphicsAPI_slang.cmake
git rm -q examples/NoGraphicsAPI_slang.cmake
git diff --cached --name-only
python3 - 932ed24 "$B/msg-932ed24.txt" <<'EOF'
import subprocess
import sys

sha, out = sys.argv[1], sys.argv[2]
message = subprocess.run(["git", "log", "-1", "--format=%B", sha], check=True, capture_output=True, text=True).stdout.rstrip("\n")
body, separator, trailers = message.rpartition("\n\n")
assert separator and trailers.startswith("Co-Authored-By: "), trailers
paragraph = ("Replay onto petafab (nga-col.43.9): petafab deletes\n"
             "examples/NoGraphicsAPI_slang.cmake (2075d4a), which this commit\n"
             "modified. The file stays deleted. The flag parsing that this commit\n"
             "added to it moves to cmake/NoGraphicsAPI_slang_flags.cmake in a later\n"
             "commit of this replay, and NoGraphicsAPI_compile_slang keeps upstream's\n"
             "flags.")
with open(out, "w") as stream:
    stream.write(body + "\n\n" + paragraph + "\n\n" + trailers + "\n")
print("message written")
EOF
git commit -q -F "$B/msg-932ed24.txt"
GIT_EDITOR=true git rebase --continue
git log --oneline petafab..imgui-backend | wc -l
git ls-files examples/NoGraphicsAPI_slang.cmake | wc -l
```

Expected: `DU examples/NoGraphicsAPI_slang.cmake`, then these 5 staged files:

```
docs/imgui.md
examples/NoGraphicsAPI_slang_flags.txt
tests/CMakeLists.txt
tools/write_imgui_spirv.py
tools/write_imgui_spirv_test.py
```

Then `message written`, `Successfully rebased and updated refs/heads/imgui-backend.`, `28` and `0`. If the rebase stops again, run `git rebase --abort`, then stop and report the commit and the files.

- [ ] **Step 6: Compare the replayed commits with the old ones**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
git -C "$W" range-diff main..pre-petafab/imgui-backend petafab..imgui-backend > "$B/range-diff-replay.txt"
grep -cE '^ *[0-9]+: +[0-9a-f]+ = ' "$B/range-diff-replay.txt"
grep -E '^ *[0-9]+: +[0-9a-f]+ ! ' "$B/range-diff-replay.txt"
git -C "$W" rerere status
git -C "$W" diff petafab imgui-backend -- src/NoGraphicsAPIMetal.mm | wc -l
```

Expected: `26`, then two lines, pair `1:  845de84 !` and pair `19:  932ed24 !`. Pair 1 differs in the context of its `tests/CMakeLists.txt` hunk and in the new message paragraph. Pair 19 loses its hunks of `examples/NoGraphicsAPI_slang.cmake` and gains the paragraph. Read both pairs in `$B/range-diff-replay.txt`: any other changed `+` or `-` line means that the replay changed the topic. Then stop and report. `git rerere status` prints nothing. The last command prints `0`: the two Metal commits `61130df` and `fcdac47` (nga-col.31) replayed with no conflict and cancel each other.

- [ ] **Step 7: Measure the RED values on the replayed topic**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
    -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_imgui_backend > "$B/dbg.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(imgui_|root_layouts)' --timeout 120 --output-on-failure > "$B/red.ctest" 2>&1
grep -E 'tests passed|\*\*\*' "$B/red.ctest"
grep -c 'caps.root_alignment == 0' "$B/red.ctest"
cmake -S "$B/probe" -B "$B/probe-red" "-DNGA_FLAGS_FILE=$W/cmake/NoGraphicsAPI_slang_flags.cmake" > "$B/probe-red.log" 2>&1; echo "cfg=$?"
grep -- '-- probe ' "$B/probe-red.log" | diff -q "$B/flags-old.txt" - > /dev/null; echo "differs=$?"
```

Expected: `cfg=ok` and `build=0`. The ctest lines show `Subprocess aborted***Exception` for the 9 cases `test_imgui_backend_golden`, `_scissor`, `_srgb`, `_scale`, `_empty_callback`, `_sampler`, `_user_texture`, `_dense_update` and `_record_time`, `***Skipped` for `test_imgui_spirv_embedded` (the header records slangc 2026.18.3), `***Failed` for `test_imgui_spirv_check`, and `38% tests passed, 10 tests failed out of 16`. The count of the root assert is `9`. The probe prints `cfg=1` and `differs=1`: the fork file does not exist yet.

If the count of the root assert is `0` and the 9 cases pass, the selected device has `root_alignment` 16. Record that in the notes of step 17 and go on: steps 13 to 15 still apply.

- [ ] **Step 8: Create the fork file `cmake/NoGraphicsAPI_slang_flags.cmake`**

Write this exact content to `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend/cmake/NoGraphicsAPI_slang_flags.cmake` with the Write tool:

```cmake
# The fork's Slang flags, for shader rules outside NoGraphicsAPI_compile_slang, which keeps upstream's flags.
# It reads examples/NoGraphicsAPI_slang_flags.txt, which tools/write_imgui_spirv.py and tools/check_root_layouts.py also read,
# into NOGRAPHICSAPI_SLANG_FLAGS_common, NOGRAPHICSAPI_SLANG_FLAGS_spirv and NOGRAPHICSAPI_SLANG_FLAGS_spirv_val.
include(${CMAKE_CURRENT_LIST_DIR}/NoGraphicsAPIShaders.cmake)

find_program(NOGRAPHICSAPI_SLANGC NAMES slangc REQUIRED)
if(NOT APPLE)
    find_program(NOGRAPHICSAPI_SPIRV_VAL NAMES spirv-val REQUIRED)
endif()

set(NOGRAPHICSAPI_SLANG_FLAGS_FILE ${CMAKE_CURRENT_LIST_DIR}/../examples/NoGraphicsAPI_slang_flags.txt)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NOGRAPHICSAPI_SLANG_FLAGS_FILE})
file(STRINGS ${NOGRAPHICSAPI_SLANG_FLAGS_FILE} flag_lines REGEX "^[a-z-]+ ")
foreach(flag_line IN LISTS flag_lines)
    string(REGEX MATCH "^([a-z-]+) (.*)$" flag_match "${flag_line}")
    string(REPLACE "-" "_" flag_name "${CMAKE_MATCH_1}")
    separate_arguments(NOGRAPHICSAPI_SLANG_FLAGS_${flag_name} UNIX_COMMAND "${CMAKE_MATCH_2}")
endforeach()
foreach(flag_name IN ITEMS common spirv spirv_val)
    if(NOT NOGRAPHICSAPI_SLANG_FLAGS_${flag_name})
        message(FATAL_ERROR "${NOGRAPHICSAPI_SLANG_FLAGS_FILE} has no flag list '${flag_name}'")
    endif()
endforeach()
```

The file has no `include_guard`: `tests/` and `examples/` are sibling directories, and each needs its own copy of the variables. Upstream's file carries `include_guard(GLOBAL)`, so the second `include` of it does nothing.

- [ ] **Step 9: Point the build, the comments, the flag test and the docs at the fork file**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
cd "$W"
python3 - <<'EOF'
from pathlib import Path


def replace_once(path, old, new):
    file = Path(path)
    text = file.read_text()
    assert text.count(old) == 1, (path, text.count(old))
    file.write_text(text.replace(old, new))


include = "include(${PROJECT_SOURCE_DIR}/cmake/NoGraphicsAPI_slang_flags.cmake)\n\n"
for path, first in (("tests/CMakeLists.txt", "find_package(Threads REQUIRED)\n"),
                    ("examples/CMakeLists.txt", "function(NoGraphicsAPI_add_example target)\n")):
    file = Path(path)
    text = file.read_text()
    assert text.startswith(first), (path, text[:80])
    file.write_text(include + text)
replace_once("examples/NoGraphicsAPI_slang_flags.txt",
             "# Slang flags of NoGraphicsAPI_compile_slang (NoGraphicsAPI_slang.cmake), tools/write_imgui_spirv.py and tools/check_root_layouts.py.\n",
             "# Slang flags of cmake/NoGraphicsAPI_slang_flags.cmake, tools/write_imgui_spirv.py and tools/check_root_layouts.py.\n")
replace_once("tools/write_imgui_spirv.py",
             "    # shlex splits as separate_arguments(UNIX_COMMAND) of NoGraphicsAPI_slang.cmake does.\n",
             "    # shlex splits as separate_arguments(UNIX_COMMAND) of cmake/NoGraphicsAPI_slang_flags.cmake does.\n")
replace_once("tools/write_imgui_spirv_test.py",
             '        for path in sorted(Path(__file__).resolve().parent.glob("*.py")):\n'
             '            if path == Path(__file__).resolve():\n',
             "        # compile_shader.py is upstream's shader packager, which keeps upstream's flags.\n"
             '        for path in sorted(Path(__file__).resolve().parent.glob("*.py")):\n'
             '            if path == Path(__file__).resolve() or path.name == "compile_shader.py":\n')
replace_once("docs/imgui.md",
             "It takes the flags from [`examples/NoGraphicsAPI_slang_flags.txt`](../examples/NoGraphicsAPI_slang_flags.txt),\n"
             "the same file that `NoGraphicsAPI_compile_slang` reads, so the backend shader and the example shaders compile with the same flags.\n",
             "It takes the flags from [`examples/NoGraphicsAPI_slang_flags.txt`](../examples/NoGraphicsAPI_slang_flags.txt).\n"
             "[`cmake/NoGraphicsAPI_slang_flags.cmake`](../cmake/NoGraphicsAPI_slang_flags.cmake) reads the same file into the CMake variables\n"
             "`NOGRAPHICSAPI_SLANG_FLAGS_common`, `NOGRAPHICSAPI_SLANG_FLAGS_spirv` and `NOGRAPHICSAPI_SLANG_FLAGS_spirv_val`, for shader rules of your own.\n"
             "`NoGraphicsAPI_compile_slang` of `cmake/NoGraphicsAPIShaders.cmake` keeps upstream's flags, so the example shaders do not use the file.\n")
replace_once("docs/imgui.md",
             "the SPIR-V magic check and the flags of each command. It also fails when a script in `tools/` holds a copy of a flag of the flags file.\n",
             "the SPIR-V magic check and the flags of each command. It also fails when a script in `tools/` holds a copy of a flag of the flags file.\n"
             "Upstream's `tools/compile_shader.py` is exempt, because it holds upstream's flags.\n")
print("fork file edits applied")
EOF
git status --porcelain
awk 'length > 160 {print FILENAME ":" FNR}' cmake/NoGraphicsAPI_slang_flags.cmake docs/imgui.md tools/write_imgui_spirv_test.py examples/NoGraphicsAPI_slang_flags.txt
```

Expected: `fork file edits applied`, then 7 status lines: ` M docs/imgui.md`, ` M examples/CMakeLists.txt`, ` M examples/NoGraphicsAPI_slang_flags.txt`, ` M tests/CMakeLists.txt`, ` M tools/write_imgui_spirv.py`, ` M tools/write_imgui_spirv_test.py` and `?? cmake/NoGraphicsAPI_slang_flags.cmake`. The `awk` prints nothing.

- [ ] **Step 10: Check the fork file and the flag test**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cmake -S "$B/probe" -B "$B/probe-new" "-DNGA_FLAGS_FILE=$W/cmake/NoGraphicsAPI_slang_flags.cmake" > "$B/probe-new.log" 2>&1; echo "cfg=$?"
grep -- '-- probe ' "$B/probe-new.log" | diff "$B/flags-old.txt" -; echo "differs=$?"
cd "$W" && python3 tools/write_imgui_spirv_test.py 2>&1 | tail -1
cmake --build "$B/dbg" --target test_imgui_backend > "$B/dbg.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_(imgui_|root_layouts)' --timeout 120 --output-on-failure > "$B/a.ctest" 2>&1
grep -E 'tests passed' "$B/a.ctest"
grep -E 'test_imgui_spirv_check|test_root_layouts' "$B/a.ctest" | grep -E 'Passed|Failed'
grep -c 'caps.root_alignment == 0' "$B/a.ctest"
```

Before (step 7): `cfg=1`, `differs=1`, and the flag test ends `FAILED (failures=1)`. After: `cfg=0`, no diff line, `differs=0`, and `OK`. `build=0`: the build reruns CMake, because `tests/CMakeLists.txt` changed. Then `44% tests passed, 9 tests failed out of 16`, the lines of `test_root_layouts` and `test_imgui_spirv_check` both end in `Passed`, and the count of the root assert is still `9` (the count of step 7).

- [ ] **Step 11: Commit the fork file**

Write `$B/msg-flags.txt` with this text, then add the attribution lines that your session carries as its last paragraph, after one empty line (Global Constraints, commit messages):

```bash
B=${B:?set B to the path that step 2 printed}
cat > "$B/msg-flags.txt" <<'EOF'
build(imgui): read the Slang flag file in cmake/NoGraphicsAPI_slang_flags.cmake (nga-col.43.9)

petafab deletes examples/NoGraphicsAPI_slang.cmake (2075d4a). That file
read examples/NoGraphicsAPI_slang_flags.txt into the
NOGRAPHICSAPI_SLANG_FLAGS_* variables. The fork file
cmake/NoGraphicsAPI_slang_flags.cmake includes upstream's
cmake/NoGraphicsAPIShaders.cmake, finds slangc and spirv-val, and
exports NOGRAPHICSAPI_SLANG_FLAGS_common, NOGRAPHICSAPI_SLANG_FLAGS_spirv
and NOGRAPHICSAPI_SLANG_FLAGS_spirv_val with the values that they had.
tests/CMakeLists.txt and examples/CMakeLists.txt include it. Upstream's
file and tools/compile_shader.py stay unedited, so that later syncs do
not conflict in upstream's shader code.

NoGraphicsAPI_compile_slang now compiles with upstream's flags, through
tools/compile_shader.py. They differ from the flag file:
- Upstream adds -O3 and -g0.
- Upstream compiles each entry twice and packages both modules into one
  .shader file: a descriptor-heap module with
  -capability spvDescriptorHeapEXT, and a descriptor-buffer module with
  -DNOGRAPHICSAPI_DESCRIPTOR_BUFFER and no heap capability. The flag
  file describes the descriptor-heap module only, written as raw SPIR-V.
- Upstream passes -profile spirv_1_5 only when the options name no
  -profile. The flag file always passes it.
- Upstream runs spirv-opt with the passes of --opt-config when that
  option is given. The flag file has no optimizer step.
- Upstream adds -capability spvMeshShadingEXT for the mesh and
  amplification stages. The flag file has no stage rule: the deleted
  NoGraphicsAPI_compile_slang added that capability itself.
The other flags are the same: -target spirv, -fvk-use-c-layout,
-matrix-layout-row-major, -emit-spirv-directly, -fvk-use-entrypoint-name,
and spirv-val --target-env vulkan1.4 --scalar-block-layout. Upstream's
Metal compile passes the two flags of the common list.

test_imgui_spirv_check failed on petafab: its check that no script in
tools/ copies a flag of the flag file found the flags of
tools/compile_shader.py, which is upstream's. The check now skips that
script. The comments of tools/write_imgui_spirv.py and of the flag file,
and docs/imgui.md, name the new file.
EOF
```

Then add the attribution paragraph with the Edit tool, and commit:

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cd "$W"
git add cmake/NoGraphicsAPI_slang_flags.cmake tests/CMakeLists.txt examples/CMakeLists.txt examples/NoGraphicsAPI_slang_flags.txt \
    tools/write_imgui_spirv.py tools/write_imgui_spirv_test.py docs/imgui.md
git diff --cached --stat | tail -1
git commit -q -F "$B/msg-flags.txt"
git status --porcelain
git log --oneline -1
```

Expected: `7 files changed`, no status line, and the subject `build(imgui): read the Slang flag file in cmake/NoGraphicsAPI_slang_flags.cmake (nga-col.43.9)`.

- [ ] **Step 12: Prove that the narrowed flag check still fires**

The exemption of step 9 narrows `test_no_tool_holds_a_copy_of_a_flag`. The mutant copies a flag into `tools/write_imgui_spirv.py`, which the check still scans. Run it with a 600000 ms timeout:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend && bash ~/.claude/skills/writing-plans/mutate.sh --run 'python3 tools/write_imgui_spirv_test.py' \
    --expect '^FAIL: test_no_tool_holds_a_copy_of_a_flag' \
    --edit tools/write_imgui_spirv.py 'VERSION_PREFIX = "// slangc "' 'VERSION_PREFIX = "// slangc "; COPY = "-fvk-use-c-layout"'
git -C /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend status --porcelain
```

Expected: the first line is `KILLED` (exit 0), and a matched line `FAIL: test_no_tool_holds_a_copy_of_a_flag (__main__.FlagsFileTest.test_no_tool_holds_a_copy_of_a_flag)`. The status prints nothing. `SURVIVED` or `WRONG REASON` means that the exemption hides more than `compile_shader.py`: stop and report.

- [ ] **Step 13: Allocate each root with `allocate_root`, and pass `root_alignment`**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
cd "$W"
python3 - <<'EOF'
from pathlib import Path


def replace(path, old, new, count=1):
    file = Path(path)
    text = file.read_text()
    assert text.count(old) == count, (path, text.count(old))
    file.write_text(text.replace(old, new))


replace("utility/src/imgui_impl_nographicsapi.cpp",
        "const gpu::GpuCpuRange<ImGuiNgaRoot> allocation = bump.allocate<ImGuiNgaRoot>();",
        "const gpu::GpuCpuRange<ImGuiNgaRoot> allocation = bump.allocate_root<ImGuiNgaRoot>();")
replace("utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h",
        "// for each root, each allocation rounded up to 16 bytes. A new root starts when the texture, the vertex pointer or the sampler changes.\n",
        "// for each root, each allocation rounded up to 16 bytes. Each root starts at the root alignment of bump, so construct bump with\n"
        "// DeviceCaps::root_alignment. A new root starts when the texture, the vertex pointer or the sampler changes.\n")
replace("tests/imgui_backend_test.cpp",
        "gpu::BumpAllocator bump(fixture.staging.range);",
        "gpu::BumpAllocator bump(fixture.staging.range, gpu::get_device_caps(fixture.device).root_alignment);", 3)
replace("docs/imgui.md",
        "Both record calls take their bytes from your [`gpu::BumpAllocator`](../utility/include/NoGraphicsAPIUtility/bump_allocator.hpp).\n",
        "Both record calls take their bytes from your [`gpu::BumpAllocator`](../utility/include/NoGraphicsAPIUtility/bump_allocator.hpp).\n"
        "Construct it with `gpu::get_device_caps(device).root_alignment`: `RenderDrawData` allocates each root with `allocate_root`.\n")
replace("docs/imgui.md",
        "| `RenderDrawData` | `TotalVtxCount * 20` of vertices, `TotalIdxCount * sizeof(ImDrawIdx)` of indices, and 40 for each root |\n",
        "| `RenderDrawData` | `TotalVtxCount * 20` of vertices, `TotalIdxCount * sizeof(ImDrawIdx)` of indices, and 40 for each root plus its padding |\n")
replace("docs/imgui.md",
        "Each allocation rounds up to 16 bytes. The largest single need is a new font atlas.\n",
        "Each allocation rounds up to 16 bytes, and each root starts at a multiple of `root_alignment`. The largest single need is a new font atlas.\n")
print("root edits applied")
EOF
git status --porcelain
awk 'length > 160 {print FILENAME ":" FNR}' docs/imgui.md tests/imgui_backend_test.cpp utility/src/imgui_impl_nographicsapi.cpp utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h
```

Expected: `root edits applied`, then 4 status lines: ` M docs/imgui.md`, ` M tests/imgui_backend_test.cpp`, ` M utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h` and ` M utility/src/imgui_impl_nographicsapi.cpp`. The `awk` prints nothing.

- [ ] **Step 14: Measure the GREEN values**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cmake --build "$B/dbg" --target test_imgui_backend > "$B/dbg.build" 2>&1; echo build=$?
grep -E 'imgui.*(warning|error):' "$B/dbg.build"
ctest --test-dir "$B/dbg" -R '^test_(imgui_|root_layouts)' --timeout 120 --output-on-failure > "$B/green.ctest" 2>&1; echo ctest=$?
grep -E 'tests passed|\*\*\*' "$B/green.ctest"
grep -c 'caps.root_alignment == 0' "$B/green.ctest"
```

Before (steps 7 and 10): `38%` then `44% tests passed`, with 9 root asserts. After: `build=0`, no warning or error line of the ImGui sources, `ctest=0`, `***Skipped` for `test_imgui_spirv_embedded` only, `100% tests passed, 0 tests failed out of 16`, and `0`.

- [ ] **Step 15: Commit the root fix**

Write `$B/msg-roots.txt` with this text. If the count of step 7 was not 9, write the measured count in place of `9`. Then add the attribution lines that your session carries as its last paragraph, after one empty line, with the Edit tool:

```bash
B=${B:?set B to the path that step 2 printed}
cat > "$B/msg-roots.txt" <<'EOF'
fix(imgui): allocate each root with BumpAllocator::allocate_root (nga-col.43.9)

petafab aligns each root to DeviceCaps::root_alignment and asserts the
alignment in emit_root_pointer (d6e671b). With a descriptor heap, the
Vulkan value is minUniformBufferOffsetAlignment when that exceeds 16,
which is 64 on the RTX 3090 of this host. The backend took each root
from BumpAllocator::allocate, which aligns to 16, so 9 of the 13
test_imgui_backend cases aborted on that assert in a Debug build.

RenderDrawData now takes each root from allocate_root. The tests
construct their BumpAllocator with DeviceCaps::root_alignment, and the
header and docs/imgui.md tell the caller to do the same and to count
the padding of each root.
EOF
```

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cd "$W"
git add utility/src/imgui_impl_nographicsapi.cpp utility/include/NoGraphicsAPIUtility/imgui_impl_nographicsapi.h tests/imgui_backend_test.cpp docs/imgui.md
git diff --cached --stat | tail -1
git commit -q -F "$B/msg-roots.txt"
git status --porcelain
git log --oneline -1
```

Expected: `4 files changed`, no status line, and the subject `fix(imgui): allocate each root with BumpAllocator::allocate_root (nga-col.43.9)`.

- [ ] **Step 16: Check the acceptance criteria**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git merge-base --is-ancestor petafab imgui-backend; echo "ancestor=$?"
git rev-list --count petafab..imgui-backend
git ls-tree imgui-backend examples/NoGraphicsAPI_slang.cmake | wc -l
git diff petafab imgui-backend -- cmake/NoGraphicsAPIShaders.cmake tools/compile_shader.py | wc -l
git diff pre-petafab/imgui-backend imgui-backend -- tools/write_imgui_spirv.py tools/check_root_layouts.py | grep -E '^[-+][^-+]'
git grep -n 'NoGraphicsAPI_slang_flags\.cmake' imgui-backend -- tests/CMakeLists.txt examples/CMakeLists.txt docs/imgui.md examples/NoGraphicsAPI_slang_flags.txt
git grep -n 'NoGraphicsAPI_slang\.cmake' imgui-backend | wc -l
git grep -n 'bump\.allocate.*<ImGuiNgaRoot>' imgui-backend -- utility/src/imgui_impl_nographicsapi.cpp
git grep -c 'get_device_caps(fixture.device).root_alignment' imgui-backend -- tests/imgui_backend_test.cpp
git -C .worktrees/imgui-backend rerere status
```

Expected, with the value of `pre-petafab/imgui-backend` before each arrow where it differs:

- `ancestor=1` -> `ancestor=0`
- `30`: the 28 replayed commits and the 2 commits of steps 11 and 15
- `1` -> `0`
- `0`
- exactly two lines: `-    # shlex splits as separate_arguments(UNIX_COMMAND) of NoGraphicsAPI_slang.cmake does.` and `+    # shlex splits as separate_arguments(UNIX_COMMAND) of cmake/NoGraphicsAPI_slang_flags.cmake does.`
- four lines: `imgui-backend:docs/imgui.md:111:`, `imgui-backend:examples/CMakeLists.txt:1:`, `imgui-backend:examples/NoGraphicsAPI_slang_flags.txt:1:` and `imgui-backend:tests/CMakeLists.txt:1:`
- `0` (before: `4`, one line each in `examples/CMakeLists.txt`, `examples/NoGraphicsAPI_slang_flags.txt`, `tests/CMakeLists.txt` and `tools/write_imgui_spirv.py`)
- one line with `bump.allocate_root<ImGuiNgaRoot>()` (before: `bump.allocate<ImGuiNgaRoot>()`)
- `3` (before: `0`)
- `git rerere status` prints nothing.

The value `0` of the fourth command and the `KILLED` of step 12 cover the criteria on upstream's files and on the flag check. Any other value: stop and report.

- [ ] **Step 17: Record and clean up**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/imgui-backend
B=${B:?set B to the path that step 2 printed}
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
{
    echo "Replay of imgui-backend onto petafab $(git rev-parse --short petafab): 28 commits replayed, none dropped (git cherry -v petafab pre-petafab/imgui-backend lists no '-' line)."
    echo "Conflicts: 845de84 tests/CMakeLists.txt, both blocks kept, petafab's shader target loop first. 932ed24 examples/NoGraphicsAPI_slang.cmake (modify/delete), stays deleted."
    echo "Metal: 61130df and fcdac47 (nga-col.31) touch src/NoGraphicsAPIMetal.mm. They applied with no conflict and unchanged, and were not compiled. They cancel: git diff petafab imgui-backend -- src/NoGraphicsAPIMetal.mm is empty."
    echo "New commits: $(git log --format='%h %s' -2 imgui-backend | tr '\n' ';')"
    echo "test_imgui_spirv_check exempts upstream's tools/compile_shader.py (mutant of step 12: KILLED)."
    echo "RED (replayed topic, Debug): $(grep -E 'tests passed' "$B/red.ctest"), root asserts $(grep -c 'caps.root_alignment == 0' "$B/red.ctest")."
    echo "After the fork file: $(grep -E 'tests passed' "$B/a.ctest")."
    echo "GREEN: $(grep -E 'tests passed' "$B/green.ctest"), test_imgui_spirv_embedded skipped (header records slangc 2026.18.3)."
    echo "New tip: $(git rev-parse imgui-backend)"
    echo "Range-diff main..pre-petafab/imgui-backend petafab..imgui-backend:"
    git range-diff main..pre-petafab/imgui-backend petafab..imgui-backend --no-patch
} > "$B/notes.txt"
cat "$B/notes.txt"
bd note nga-col.43.9 --file "$B/notes.txt"
tmp-rm "$B"
```

Expected: the notes text, which ends with 30 range-diff lines: 26 `=`, 2 `!` (pairs 1 and 19) and 2 `-:  ------- >` lines for the commits of steps 11 and 15. Then `bd note` confirms the update. No commit: steps 4, 5, 11 and 15 wrote the commits.

---

### Task 10: Recreate `presentation-device-lost` on the replayed parents

**Status:** specified
**Spec-base:** bfdbad3d86f4e933e35f69b678be61caebb11c5b

**Deliverable:** The branch `presentation-device-lost` is a merge of the replayed `linux-wsi` and `device-lost`, plus its own commits replayed on top.

**Acceptance criteria:**
- `linux-wsi` and `device-lost` are both ancestors of `presentation-device-lost`, and `pre-petafab/linux-wsi` is not.
- The own commits are `git rev-list --reverse --no-merges pre-petafab/presentation-device-lost --not pre-petafab/linux-wsi pre-petafab/device-lost` (2 commits on 2026-11-30). Each is replayed or dropped with its reason in the bd task notes.
- `git rerere status` prints nothing after the merge, and each file that rerere resolved passed the rerere check of the Global Constraints.
- In a Debug build, `ctest -R '^test_startup_failures'` passes. The 2 inherited checks of bug nga-col.45 do not count (Global Constraints, "Inherited failure").

**Files:**
- Modify: `tests/CMakeLists.txt` (through the merge of `device-lost`, conflict; `89358e0` and `c8f0ce8` apply with no conflict)
- Modify: `tests/startup_failures_test.cpp` (through the merge of `device-lost`, 3 conflict blocks; conflict in `89358e0`; `c8f0ce8` applies with no conflict)
- Modify: `src/NoGraphicsAPI.cpp` (through the merge of `device-lost`, no conflict)

**Interfaces:**
- Consumes: branches `linux-wsi` (Task 4 Produces) and `device-lost` (Task 3 Produces). Tag `pre-petafab/presentation-device-lost` (Task 1 Produces).
- Produces: branch `presentation-device-lost` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/presentation-device-lost` holds the branch (source: `git worktree list`, 2026-11-30).
- A2: the branch was built as a merge of `device-lost` into a `linux-wsi` base (source: `git log --merges`, first merge `0f7bbcd merge: device-lost into presentation-device-lost`).
- A3: from `linux-wsi` `bfdbad3`, `git merge --no-ff device-lost` (`06209e8`) stops with 1 conflict block in `tests/CMakeLists.txt` and 3 in `tests/startup_failures_test.cpp`, and `src/NoGraphicsAPI.cpp` merges with no conflict. On that merge, `git cherry-pick 89358e0` stops with 2 conflict blocks in `tests/startup_failures_test.cpp`, and `c8f0ce8` then applies with no conflict (source: trial in a detached scratch worktree with rerere off, 2026-12-01).
- A4: the rerere cache of this clone holds no resolution of these conflicts. Of its 19 preimages, the 2 whose conflict hunks name the test's present or device-lost code hold the replay conflicts of `6b67f4f` (Task 4, 2 blocks) and of `715bbbd` (Task 3, 1 block) (source: the conflict hunks of each preimage under `.git/rr-cache`, 2026-12-01). Other tasks add entries while the epic runs. Steps 5 and 9 check a replayed resolution all the same.
- A5: the presentation layer that the recreation puts on top of `linux-wsi` holds the same added and removed lines as the old branch on top of `pre-petafab/linux-wsi`, except for the submit line that Task 3 resolved to `petafab`'s `fence`, and one blank line. In a Debug build, `ctest -R '^test_startup_failures'` selects 13 tests, and only the 2 inherited checks of nga-col.45 fail (source: trial recreation, 2026-12-01).

- [ ] **Step 1: Check the worktree, measure the RED values and make the scratch directory**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-device-lost
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse presentation-device-lost pre-petafab/presentation-device-lost
git -C "$W" rev-parse linux-wsi device-lost petafab
git -C "$W" merge-base --is-ancestor petafab linux-wsi; echo "wsi-based=$?"
git -C "$W" merge-base --is-ancestor petafab device-lost; echo "lost-based=$?"
git -C "$W" merge-base --is-ancestor petafab presentation-device-lost; echo "based=$?"
git -C "$W" merge-base --is-ancestor linux-wsi presentation-device-lost; echo "has-wsi=$?"
git -C "$W" merge-base --is-ancestor device-lost presentation-device-lost; echo "has-lost=$?"
git -C "$W" rev-list presentation-device-lost | grep -cFf <(git -C "$W" rev-list main..pre-petafab/linux-wsi main..pre-petafab/device-lost)
git -C "$W" rev-list --reverse --no-merges pre-petafab/presentation-device-lost --not pre-petafab/linux-wsi pre-petafab/device-lost
git -C "$W" rerere status
grep -c '"file":' "$W/compile_commands.json"
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: no status lines, `presentation-device-lost`, two equal shas `c8f0ce824f5c96c2879cecd5ae71aa0648e865ca`, then `bfdbad3d86f4e933e35f69b678be61caebb11c5b`, `06209e89ae207f1573bcd6af04b3e4134661b877` and `0e1ef38dc43bfed5015d9828d85096121b128630`. Then `wsi-based=0`, `lost-based=0`, `based=1`, `has-wsi=1`, `has-lost=1`, `12`, the 2 own commits `89358e0d0eb0c09a8884706c77295f3573573996` and `c8f0ce824f5c96c2879cecd5ae71aa0648e865ca` in that order, no `rerere status` line, `46`, and the `B=` line. Otherwise stop and report: a `linux-wsi` other than `bfdbad3` means that its review moved it since this task was specified. `based=1`, `has-wsi=1`, `has-lost=1` and `12` are the RED values of the first acceptance criterion: the old branch holds 10 commits of the old `linux-wsi` and the 2 of the old `device-lost`. `46` is the entry count of the compile database of the old tree. Every later step uses `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Detach at `linux-wsi` and start the merge of `device-lost`**

The work runs on a detached `HEAD`. The branch `presentation-device-lost` moves only in step 12, after the checks, so an abort at any step before it leaves the branch at the old tip. The merge gets its subject with `-m` here, because git writes it as the first line of `MERGE_MSG`: the host's commit-msg hook `open-merge-guard` refuses a merge commit whose first line differs from that line (step 6).

```bash
git -C "$W" switch --detach linux-wsi
git -C "$W" rev-parse HEAD
git -C "$W" merge --no-ff --no-commit -m "merge: device-lost into presentation-device-lost (nga-col.43.10)" device-lost; echo "merge=$?"
git -C "$W" status --porcelain
```

Expected: `HEAD is now at bfdbad3 test(wsi): check acquire at a zero drawable extent on a surface without a fixed extent (nga-col.28)`, the sha `bfdbad3d86f4e933e35f69b678be61caebb11c5b`, then `Auto-merging src/NoGraphicsAPI.cpp`, `Auto-merging tests/CMakeLists.txt`, `CONFLICT (content): Merge conflict in tests/CMakeLists.txt`, `Auto-merging tests/startup_failures_test.cpp`, `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp`, `Automatic merge failed; fix conflicts and then commit the result.` and `merge=1`. This clone has `rerere.enabled`, so git also prints `Recorded preimage for '<file>'` or `Resolved '<file>' using previous resolution.` for each conflicted file. Either is fine: step 5 checks the result. The status prints exactly these 3 lines:

```
M  src/NoGraphicsAPI.cpp
UU tests/CMakeLists.txt
UU tests/startup_failures_test.cpp
```

If another file is conflicted, run `git -C "$W" merge --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report.

- [ ] **Step 3: Resolve `tests/CMakeLists.txt` in the merge**

`linux-wsi` adds the Linux present entries (Wayland and X11 detection, `test_startup_failures_present`) and the validation forwarding entry after `test_startup_failures`. `device-lost` adds the `foreach` of its 4 device-lost operations at the same place. The resolution keeps both, the `device-lost` `foreach` first, in the order of the old joint `0f7bbcd`. `89358e0` and `c8f0ce8` edit that `foreach` and add their own after it, so they apply to this order with no conflict.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/CMakeLists.txt"
python3 - "$W/tests/CMakeLists.txt" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 5')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 1 and s.count('\n=======\n') == 1 and s.count('\n>>>>>>> device-lost\n') == 1, 'expected exactly one conflict block'
start = s.index('<<<<<<< HEAD\n')
mid = s.index('\n=======\n', start) + 1
end = s.index('>>>>>>> device-lost\n', mid)
ours = s[start + len('<<<<<<< HEAD\n'):mid]
theirs = s[mid + len('=======\n'):end]
lost = ('    foreach(operation vkQueueSubmit2 vkWaitSemaphores vkGetQueryPoolResults vkDeviceWaitIdle)\n'
        '        add_test(NAME test_startup_failures_device_lost_${operation} COMMAND test_startup_failures --device-lost ${operation})\n'
        '        set_tests_properties(test_startup_failures_device_lost_${operation} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60\n'
        '            FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")\n'
        '    endforeach()\n')
assert theirs == lost, 'the device-lost side is not the one this step was written for'
assert ours.startswith('    if(NOT WIN32)\n') and ours.endswith('    set_tests_properties(test_startup_failures_validation_forwarding PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60 '
                                                       'FAIL_REGULAR_EXPRESSION "Validation Error")\n'), 'the linux-wsi side is not the one this step was written for'
assert s[:start].endswith('FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")\n') and s[end + len('>>>>>>> device-lost\n'):].startswith('endif()\n'), \
    'the lines around the block are not the ones this step was written for'
open(path, 'w').write(s[:start] + theirs + ours + s[end + len('>>>>>>> device-lost\n'):])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/CMakeLists.txt"
```

Before: `3`. Then `resolved`. After: `0`. If an `AssertionError` prints, the file is unchanged: run `git -C "$W" merge --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report it. When rerere replayed a resolution, the first count is `0` and the script prints `no conflict markers`. Then go on: step 5 checks that resolution.

- [ ] **Step 4: Resolve `tests/startup_failures_test.cpp` in the merge**

The file holds 3 conflict blocks. Blocks 1 and 2 are one place: after `optional_capabilities`, `linux-wsi` adds its present helpers, `present_case` and `validation_forwarding_case`, and `device-lost` adds `lost_operation`, its helpers and `device_lost_case`. git aligns the two new functions on their shared `if (init.error == gpu::Error::unsupported)` block, which it leaves between the 2 blocks. As in the old joint `0f7bbcd`, the resolution keeps the `linux-wsi` functions first and the `device-lost` functions after them, and the unsupported check stays inside each case. Block 3: `main()` dispatches `--present` and `--validation-forwarding` of `linux-wsi`, then `--device-lost`.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 5')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 3 and s.count('\n=======\n') == 3 and s.count('\n>>>>>>> device-lost\n') == 3, 'expected exactly three conflict blocks'
unsupported = ('    if (init.error == gpu::Error::unsupported)\n'
               '    {\n'
               '        printf("SKIP: required Vulkan device features are unavailable.\\n");\n'
               '        return 77;\n'
               '    }\n')
sides = []
between = []
pos = 0
for block in range(3):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> device-lost\n', mid)
    between.append(s[pos:start])
    sides.append((s[start + len('<<<<<<< HEAD\n'):mid], s[mid + len('=======\n'):end]))
    pos = end + len('>>>>>>> device-lost\n')
tail = s[pos:]
(wsi1, lost1), (wsi2, lost2), (wsi3, lost3) = sides
assert wsi1.startswith('const char* const headless_extensions[]{') and wsi1.endswith('int validation_forwarding_case() noexcept\n{\n#if defined(NDEBUG)\n'
       '    printf("SKIP: builds with NDEBUG have no validation.\\n");\n    return 77;\n#else\n    gpu::set_error_callback(receive_error);\n'
       '    const gpu::DeviceInit init = gpu::create_device();\n'), 'block 1: the linux-wsi side is not the one this step was written for'
assert lost1.startswith('const char* lost_operation = nullptr;\n') and lost1.endswith('int device_lost_case(const char* operation) noexcept\n{\n'
       '    const gpu::DeviceInit init = gpu::create_device({.timestamp_query_count = 8});\n'), 'block 1: the device-lost side is not the one this step was written for'
assert between[1] == unsupported, 'the lines between blocks 1 and 2 are not the shared unsupported check'
assert wsi2.startswith('    if (!init.device) return 1;\n') and wsi2.endswith('    return failures ? 1 : 0;\n#endif\n'), 'block 2: the linux-wsi side is not the one this step was written for'
assert lost2.startswith('    if (!init.device)\n    {\n') and lost2.endswith('    fprintf(stderr, "FAIL: unknown device-lost operation %s\\n", operation);\n    return 1;\n'), \
    'block 2: the device-lost side is not the one this step was written for'
assert between[2].startswith('}\n\n#if defined(_WIN32)\n') and between[2].endswith('int main(int argc, char** argv)\n{\n'), 'the lines between blocks 2 and 3 are not the ones this step was written for'
assert wsi3 == ('    if (argc == 2 && !strcmp(argv[1], "--present")) return present_case();\n'
                '    if (argc == 2 && !strcmp(argv[1], "--validation-forwarding")) return validation_forwarding_case();\n'), 'block 3: the linux-wsi side is not the one this step was written for'
assert lost3 == '    if (argc == 3 && !strcmp(argv[1], "--device-lost")) return device_lost_case(argv[2]);\n', 'block 3: the device-lost side is not the one this step was written for'
open(path, 'w').write(between[0] + wsi1 + unsupported + wsi2 + '}\n\n' + lost1 + unsupported + lost2 + between[2] + wsi3 + lost3 + tail)
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
```

Before: `9`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" merge --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 5 checks it.

- [ ] **Step 5: Check the merge against both parents and the old joint**

The check is the rerere check of the Global Constraints, run whether or not rerere touched a file. For each of the 3 files, it compares the added and removed lines of `git diff petafab` of the merge result with those of `linux-wsi` and of `device-lost` together, as sorted lists. A merge that keeps both sides holds each line of each side once.

```bash
git -C "$W" add tests/CMakeLists.txt tests/startup_failures_test.cpp
pm() { git -C "$W" diff "$@" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
for f in src/NoGraphicsAPI.cpp tests/CMakeLists.txt tests/startup_failures_test.cpp; do
    diff <( (pm petafab linux-wsi -- "$f"; pm petafab device-lost -- "$f") | sort) <(pm --cached petafab -- "$f" | sort) | grep -E '^[<>]' > "$B/merge-${f##*/}.txt"
    echo "$f: $(wc -l < "$B/merge-${f##*/}.txt")"
done
cat "$B/merge-startup_failures_test.cpp.txt"
grep -c '^    if (init.error == gpu::Error::unsupported)$' "$W/tests/startup_failures_test.cpp"
git -C "$W" log -1 --format=%B 0f7bbcd | sed -n 3p
"$HOME/.local/bin/open-merge-guard" --check-staged "$W"; echo "guard=$?"
git -C "$W" rerere status
```

Before the `git add`, the index holds the 3 conflict stages of the 2 test files, and their counts are not `0`. After:

```
src/NoGraphicsAPI.cpp: 0
tests/CMakeLists.txt: 0
tests/startup_failures_test.cpp: 2
< -int main()
< +int main(int argc, char** argv)
```

Both parents change `int main()` to `int main(int argc, char** argv)`, and the merge holds that change once, so the 2 lines of the parents appear once in the merge. Then `3`: the check of `petafab`'s own case, one in `validation_forwarding_case` and one in `device_lost_case`. Each parent alone holds `2`. Then the old joint's resolution paragraph: `Both topics add startup-failure cases. The test file and CMakeLists keep the device-lost cases and the Linux present and validation-forwarding cases. The shared "unsupported device" check stays inside each case instead of being shared across them.` The resolution follows it. Then `guard=0` with no other output: outside the 2 conflicted files, the index equals the automatic merge of git, so nothing else is staged. `git rerere status` prints at most `tests/CMakeLists.txt` and `tests/startup_failures_test.cpp`, the files whose preimages rerere recorded; step 6 commits them. Any other count or line: do not commit, run `git -C "$W" merge --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report the files `$B/merge-*.txt`.

- [ ] **Step 6: Commit the merge**

```bash
cat > "$B/msg-merge" <<'EOF'
merge: device-lost into presentation-device-lost (nga-col.43.10)

Recreates presentation-device-lost on the petafab replays of linux-wsi
and device-lost (nga-col.43). Both topics add startup-failure cases.
Resolved tests/CMakeLists.txt and tests/startup_failures_test.cpp as the
old joint 0f7bbcd did. CMakeLists keeps the foreach of the device-lost
operations before the Linux present and validation-forwarding entries.
The test file keeps the present and validation-forwarding cases of
linux-wsi, then the device-lost helpers and device_lost_case, and main()
dispatches --present, --validation-forwarding, then --device-lost. The
shared "unsupported device" check stays inside each case instead of
being shared across them. src/NoGraphicsAPI.cpp merged with no conflict.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" commit -F "$B/msg-merge"
git -C "$W" log -1 --format='%P'
git -C "$W" rerere status
git -C "$W" status --porcelain
```

Expected: the commit prints `[detached HEAD <sha>] merge: device-lost into presentation-device-lost (nga-col.43.10)`, then the parents `bfdbad3d86f4e933e35f69b678be61caebb11c5b 06209e89ae207f1573bcd6af04b3e4134661b877`, no `rerere status` line, and no status lines. When rerere recorded preimages, the commit also prints `Recorded resolution for '<file>'.` The first line of the message is the subject that step 2 gave with `-m`, so the commit-msg hook `open-merge-guard` accepts the commit. If the hook prints `open-merge-guard: another session holds an open merge in this checkout.`, no commit was made: stop and report.

- [ ] **Step 7: Cherry-pick the own commit `89358e0`**

```bash
git -C "$W" cherry-pick 89358e0; echo "pick=$?"
git -C "$W" status --porcelain
```

Expected: `Auto-merging tests/CMakeLists.txt`, `Auto-merging tests/startup_failures_test.cpp`, `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp`, `error: could not apply 89358e0... test(vulkan): lose the device at the present fence wait and poll`, git's hints, and `pick=1`. rerere prints a `Recorded preimage` or a `Resolved ... using previous resolution.` line, as in step 2. The status prints exactly these 2 lines:

```
M  tests/CMakeLists.txt
UU tests/startup_failures_test.cpp
```

If another file is conflicted, run `git -C "$W" cherry-pick --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report.

- [ ] **Step 8: Resolve `tests/startup_failures_test.cpp` in commit `89358e0`**

`89358e0` was written on a `linux-wsi` before nga-col.22. The old joint `69762dc` adapted it when it merged nga-col.22, and its message names the resolution. `linux-wsi` now carries nga-col.22, so the cherry-pick meets the same conflict, in 2 blocks. Block 1: `89358e0` adds `lost_operation`, the forward declarations, `resize` and `lose_present_fence` before `present_frames`, and its context is the old signature `int present_frames(const char* const* extensions, ...)`, which nga-col.22 changed to `bool present_frames(const char* name, ...)`. The resolution keeps the added functions and the `linux-wsi` signature, and gives `resize` the 2-line comment of `69762dc`, which says that acquire compares `drawable_extent` on a surface without a fixed extent. Block 2: `present_case` keeps `if (!lost_operation) unchanged({});` of `89358e0` and the `presented` flag of `linux-wsi`. Outside the blocks, git merges `89358e0`'s `return lose_present_fence(device, pool, window);` into the `bool` function `present_frames`, where the failure `1` would turn into `true`. As in `69762dc`, the resolution writes `_Exit(lose_present_fence(device, pool, window));` with the comment of `69762dc` above it.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 9')
    sys.exit(0)
tag = '>>>>>>> 89358e0 (test(vulkan): lose the device at the present fence wait and poll)\n'
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n' + tag) == 2, 'expected exactly two conflict blocks'
old_comment = '// get_drawable_extent marks the swapchain for recreation once it sees the new extent.\n'
new_comment = ('// get_drawable_extent marks the swapchain for recreation once it sees the new extent. On a surface without a fixed extent,\n'
               '// acquire also compares drawable_extent with the swapchain.\n')
old_signature = ('// Returns 77 when no GPU presents to the surface.\n'
                 'int present_frames(const char* const* extensions, VkSurfaceKHR_T* (*create_surface)(VkInstance_T*, void*), TestWindow& window, bool fixed_extent) noexcept\n')
wsi_signature = ('// Returns false when no GPU presents to the surface.\n'
                 'bool present_frames(const char* name, const char* const* extensions, VkSurfaceKHR_T* (*create_surface)(VkInstance_T*, void*), TestWindow& window,\n'
                 '    bool fixed_extent) noexcept\n')
out = []
pos = 0
for block in (1, 2):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index(tag, mid)
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    out.append(s[pos:start])
    if block == 1:
        assert ours == wsi_signature, 'block 1: the HEAD side is not the one this step was written for'
        assert theirs.startswith('const char* lost_operation = nullptr;\n') and theirs.endswith(old_signature) and theirs.count(old_comment) == 1, \
            'block 1: the 89358e0 side is not the one this step was written for'
        out.append(theirs[:-len(old_signature)].replace(old_comment, new_comment) + ours)
    else:
        assert ours == '    unchanged({});\n    if (!presented)\n', 'block 2: the HEAD side is not the one this step was written for'
        assert theirs == '    if (!lost_operation) unchanged({});\n    if (result == 77)\n', 'block 2: the 89358e0 side is not the one this step was written for'
        out.append('    if (!lost_operation) unchanged({});\n    if (!presented)\n')
    pos = end + len(tag)
out.append(s[pos:])
s = ''.join(out)
old_call = '        if (lost_operation && acquired.render_view) return lose_present_fence(device, pool, window);\n'
assert s.count(old_call) == 1, 'the merged lose_present_fence call is not the one this step was written for'
s = s.replace(old_call, '        // A device-lost run ends on its first presenting surface, as receive_device_lost ends a passing run.\n'
                        '        if (lost_operation && acquired.render_view) _Exit(lose_present_fence(device, pool, window));\n')
open(path, 'w').write(s)
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
```

Before: `6`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" cherry-pick --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 9 checks it.

- [ ] **Step 9: Check the resolution against the old commit and the old joint**

The first check compares the added and removed lines of the resolved commit with those of `89358e0`. The second checks that each adapted line is the one of the old joint `69762dc`.

```bash
git -C "$W" add tests/startup_failures_test.cpp
diff <(git -C "$W" show --format= 89358e0 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') | grep -E '^[<>]' > "$B/d89358e0.txt"
cat > "$B/d89358e0.expected" <<'EOF'
< +// get_drawable_extent marks the swapchain for recreation once it sees the new extent.
> +// get_drawable_extent marks the swapchain for recreation once it sees the new extent. On a surface without a fixed extent,
> +// acquire also compares drawable_extent with the swapchain.
< +        if (lost_operation && acquired.render_view) return lose_present_fence(device, pool, window);
> +        // A device-lost run ends on its first presenting surface, as receive_device_lost ends a passing run.
> +        if (lost_operation && acquired.render_view) _Exit(lose_present_fence(device, pool, window));
EOF
diff "$B/d89358e0.expected" "$B/d89358e0.txt" && echo "only the 2 adapted places differ"
for t in '// get_drawable_extent marks the swapchain for recreation once it sees the new extent. On a surface without a fixed extent,' \
         '// acquire also compares drawable_extent with the swapchain.' \
         '        // A device-lost run ends on its first presenting surface, as receive_device_lost ends a passing run.' \
         '        if (lost_operation && acquired.render_view) _Exit(lose_present_fence(device, pool, window));'; do
    echo "69762dc=$(git -C "$W" show 69762dc:tests/startup_failures_test.cpp | grep -cxF -- "$t") new=$(grep -cxF -- "$t" "$W/tests/startup_failures_test.cpp")"
done
```

Before the `git add`, the cached diff holds only the `tests/CMakeLists.txt` lines of the commit, so `diff` prints the test-file lines of `89358e0` and no `only the 2 adapted places differ`. After: `only the 2 adapted places differ`, then 4 lines `69762dc=1 new=1`. Every other added and removed line is the one of `89358e0`. If the line does not print or a count is not `1`, do not commit: run `git -C "$W" cherry-pick --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report `$B/d89358e0.txt`.

- [ ] **Step 10: Commit the resolved commit with its author date**

```bash
cat > "$B/msg-89358e0" <<'EOF'
test(vulkan): lose the device at the present fence wait and poll

The device-lost matrix did not reach the require_vk calls around
vkWaitForFences and vkGetFenceStatus. On Linux those run only with a
present context, so this topic merges device-lost and linux-wsi.

Both cases present one frame through the present case's surface and
skip with it. wait_idle waits for the pending fence. A window resize
makes acquire recreate the swapchain, which polls the fence. The
driver sees an X11 resize some time after the server applies it, so
the test polls get_drawable_extent for up to one second. Without that
wait, 14 of 20 runs never reached vkGetFenceStatus.

Replayed onto the petafab merge of linux-wsi and device-lost
(nga-col.43.10). Resolved tests/startup_failures_test.cpp as the old
joint 69762dc did: linux-wsi (nga-col.22) gives present_frames a surface
name and a bool result, so the helpers of this commit stay before the
linux-wsi signature, present_case keeps "if (!lost_operation)
unchanged({})" with the presented flag, and the merged "return
lose_present_fence(...)" becomes "_Exit(lose_present_fence(...))",
because a bool function would turn the failure 1 into true. A comment
above that call says that a device-lost run ends on its first presenting
surface. The resize() comment also says that acquire compares
drawable_extent on a surface without a fixed extent.

Refs: torus-fqx.5.9

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
EOF
GIT_AUTHOR_DATE='2026-10-16T20:30:09+03:00' git -C "$W" commit -F "$B/msg-89358e0"
git -C "$W" log -1 --format='%aI %an %s'
git -C "$W" status --porcelain
```

The message is the original message of `89358e0` with one paragraph added before its `Refs:` and `Co-Authored-By:` lines. Expected: the commit prints `[detached HEAD <sha>] test(vulkan): lose the device at the present fence wait and poll`, ` Date: Fri Oct 16 20:30:09 2026 +0300` and ` 2 files changed, 69 insertions(+), 5 deletions(-)`, then `2026-10-16T20:30:09+03:00 hohounk test(vulkan): lose the device at the present fence wait and poll`, and no status lines. `2026-10-16T20:30:09+03:00` is the author date of `89358e0`.

- [ ] **Step 11: Cherry-pick the own commit `c8f0ce8` and compare it with the old one**

```bash
git -C "$W" cherry-pick c8f0ce8; echo "pick=$?"
git -C "$W" status --porcelain
diff <(git -C "$W" show --format= c8f0ce8 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" show --format= HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
git -C "$W" log -1 --format='%aI %s'
```

Expected: `Auto-merging tests/CMakeLists.txt`, `Auto-merging tests/startup_failures_test.cpp`, `[detached HEAD <sha>] test(vulkan): run the present-fence device-lost cases on each surface (nga-col.32)`, ` Date: Wed Oct 28 18:20:57 2026 +0200`, ` 2 files changed, 24 insertions(+), 13 deletions(-)`, `pick=0`, no status lines, `same`, and `2026-10-28T18:20:57+02:00 test(vulkan): run the present-fence device-lost cases on each surface (nga-col.32)`. The commit applies with no conflict, so it keeps its original message and author date (Global Constraints). It applies because step 8 wrote the comment line of `69762dc` above the `_Exit` call: in a trial without that line, this cherry-pick stopped with a conflict there, since `c8f0ce8` changes the call to `_Exit(lose_present_fence(name, device, pool, window));` below that comment. A conflict here: run `git -C "$W" cherry-pick --abort` and `git -C "$W" switch presentation-device-lost`, then stop and report.

- [ ] **Step 12: Move the branch and check the first and third acceptance criteria**

```bash
git -C "$W" switch -C presentation-device-lost
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" merge-base --is-ancestor petafab presentation-device-lost; echo "based=$?"
git -C "$W" merge-base --is-ancestor linux-wsi presentation-device-lost; echo "has-wsi=$?"
git -C "$W" merge-base --is-ancestor device-lost presentation-device-lost; echo "has-lost=$?"
git -C "$W" merge-base --is-ancestor pre-petafab/linux-wsi presentation-device-lost; echo "has-old-wsi=$?"
git -C "$W" rev-list presentation-device-lost | grep -cFf <(git -C "$W" rev-list main..pre-petafab/linux-wsi main..pre-petafab/device-lost)
git -C "$W" rev-list --count petafab..presentation-device-lost
git -C "$W" log --format='%aI %s' -2 presentation-device-lost
git -C "$W" log -1 --format='%P %s' presentation-device-lost~2
git -C "$W" rerere status
git -C "$W" status --porcelain
```

Before (step 1): `based=1`, `has-wsi=1`, `has-lost=1` and `12`. After: `Switched to and reset branch 'presentation-device-lost'`, `presentation-device-lost`, `based=0`, `has-wsi=0`, `has-lost=0`, `has-old-wsi=1`, `0`, `17`, then `2026-10-28T18:20:57+02:00 test(vulkan): run the present-fence device-lost cases on each surface (nga-col.32)` and `2026-10-16T20:30:09+03:00 test(vulkan): lose the device at the present fence wait and poll`, then `bfdbad3d86f4e933e35f69b678be61caebb11c5b 06209e89ae207f1573bcd6af04b3e4134661b877 merge: device-lost into presentation-device-lost (nga-col.43.10)`, no `rerere status` line and no status lines. `has-old-wsi=1` is the literal check of the first criterion; it was `1` before too, because the old branch never merged `a30e42b`, the tip of `pre-petafab/linux-wsi`. The count `0`, down from `12`, shows that no commit of the old `linux-wsi` or `device-lost` is reachable. `17` is the 12 commits of `linux-wsi`, the 2 of `device-lost`, the merge and the 2 own commits. Any other value: stop and report. The tag `pre-petafab/presentation-device-lost` keeps the old tip.

- [ ] **Step 13: Compare the recreated branch with the old one**

`X` is the old branch merged with the final old `linux-wsi`, whose last 2 commits (`7fd2ff9`, `a30e42b`) the old branch never merged. The comparison takes the added and removed lines of the presentation layer on top of `linux-wsi`, in the old history and in the new one. The probes show that `petafab` and the replayed parents hold none of the code of the own commits, so neither commit is dropped.

```bash
X=$(git -C "$W" merge-tree --write-tree pre-petafab/presentation-device-lost pre-petafab/linux-wsi); echo "mt=$? $X"
pm() { git -C "$W" diff "$1" "$2" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
diff <(pm pre-petafab/linux-wsi "$X") <(pm linux-wsi presentation-device-lost) | grep -E '^[<>]' > "$B/layer.txt"
cat "$B/layer.txt"
for r in petafab linux-wsi device-lost presentation-device-lost; do
    echo "$r $(git -C "$W" show "$r:tests/startup_failures_test.cpp" | grep -c 'lose_present_fence(') $(git -C "$W" show "$r:tests/startup_failures_test.cpp" | grep -c '^TEST_RESULT(vkWaitForFences, ') $(git -C "$W" show "$r:tests/CMakeLists.txt" | grep -c 'foreach(surface headless Wayland X11)')"
done | tee "$B/probe.txt"
echo "metal=$(git -C "$W" diff --name-only petafab presentation-device-lost | grep -ci metal)"
```

Expected: `mt=0 6c1bd214657bd4928a043bb0cf414211a4318262`, then exactly these 5 lines:

```
< -    assert_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, VK_NULL_HANDLE));
< +    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, VK_NULL_HANDLE), "vkQueueSubmit2");
> -    assert_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence));
> +    require_vk(vkQueueSubmit2(queue->queue, 1, &submit_info, fence), "vkQueueSubmit2");
< +
```

The first 4 are the submit line of `device-lost`, which Task 3 resolved to `petafab`'s `fence`. The last is a second blank line that the old branch had before `headless_extensions`. Then the probe lines `petafab 0 0 0`, `linux-wsi 0 0 0`, `device-lost 0 0 0` and `presentation-device-lost 2 1 1`, and `metal=0`: the branch diff touches no Metal file. Measured 2026-12-01 on a trial recreation. Before (step 1), `presentation-device-lost` is the old branch, and `pm linux-wsi presentation-device-lost` holds the reversal of every `petafab` change. Any other line: stop and report `$B/layer.txt` and `$B/probe.txt`.

- [ ] **Step 14: Build and run the startup failure tests in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
ctest --test-dir "$B/dbg" -N -R '^test_startup_failures' | grep -E 'Total Tests'
cmake --build "$B/dbg" --target test_startup_failures > "$B/dbg.build" 2>&1; echo build=$?
grep -E ': warning: ' "$B/dbg.build"
ctest --test-dir "$B/dbg" -R '^test_startup_failures' --timeout 120 --output-on-failure > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'Test +#[0-9]+: test_startup_failures|tests passed' "$B/dbg.ctest"
grep -E '^FAIL: ' "$B/dbg.ctest" | sed -E 's/ \[.*$//' > "$B/fails.txt"
printf '%s\n' 'FAIL: available and optional extensions are omitted from the diagnostic' 'FAIL: all missing required extensions are listed' | diff - "$B/fails.txt" && echo "only the 2 inherited checks fail"
for s in headless Wayland X11; do
    for op in vkWaitForFences vkGetFenceStatus; do
        "$B/dbg/tests/test_startup_failures" --device-lost "$op" "$s" > "$B/lost.txt" 2>&1
        echo "$op $s rc=$? $(grep -E '^(Losing|PASS|SKIP|FAIL)' "$B/lost.txt" | tr '\n' ' ')"
    done
done | tee "$B/surfaces.txt"
"$B/dbg/tests/test_startup_failures" --present > "$B/present.txt" 2>&1; echo present=$?
grep -E '^Linux presentation' "$B/present.txt"
```

Expected: `cfg=ok`, `Total Tests: 13`, `build=0`, and exactly one warning line, `<W>/src/NoGraphicsAPI.cpp:<line>:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]`, on `petafab`'s transfer-queue mask, which the `clang-warnings` topic fixes and this topic does not touch. Then `ctest=8` and 13 test lines: `test_startup_failures ...***Failed`, then `Passed` for `test_startup_failures_device_lost_` `vkQueueSubmit2`, `vkWaitSemaphores`, `vkGetQueryPoolResults`, `vkDeviceWaitIdle`, `vkWaitForFences_headless`, `vkWaitForFences_Wayland`, `vkWaitForFences_X11`, `vkGetFenceStatus_headless`, `vkGetFenceStatus_Wayland` and `vkGetFenceStatus_X11`, and for `test_startup_failures_present` and `test_startup_failures_validation_forwarding`, then `92% tests passed, 1 tests failed out of 13`. Then `only the 2 inherited checks fail`: by the Global Constraint "Inherited failure" (bug nga-col.45), these 2 `FAIL:` lines are the inherited ones, and `test_startup_failures` passes for this task. Then 6 lines, each `rc=0` with `Losing the device on the <surface> surface.` and `PASS: <operation> reports a lost device as fatal`, for the surfaces headless, Wayland and X11. Then `present=0` and `Linux presentation, headless surface: 0 failures`, `Linux presentation, Wayland surface: 0 failures`, `Linux presentation, X11 surface: 0 failures`. Measured 2026-12-01 on a trial recreation. Before: `linux-wsi` alone registers 3 tests that `-R '^test_startup_failures'` selects (Task 4), `device-lost` alone 5, and no replayed branch registers the 6 present-fence entries.

Stop and report when the `diff` prints a line: a `FAIL:` line other than the 2 inherited ones is a failure of this task. Stop and report a `***Skipped` line, a line of the loop with an `rc=` other than `0` or without `PASS:`, or a `present=` other than `0`: a skip exits 77 and is not a pass.

- [ ] **Step 15: Refresh the compile database of the worktree**

`CLAUDE.md`, "clangd": the worktree's `compile_commands.json` names the source files of the old tree, and `petafab` adds source files.

```bash
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
( cd "$W" && cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json ); echo "clangd=$?"
grep -c '"file":' "$W/compile_commands.json"
git -C "$W" status --porcelain
```

Before (step 1): `46`. After: `clangd=0`, `65`, and no status lines, because `.gitignore` ignores `/build*/` and `/compile_commands.json`. Measured 2026-12-01 in a fresh build directory of the trial recreation.

- [ ] **Step 16: Record the task in the bd notes**

```bash
{
    echo "Task 10: presentation-device-lost recreated on petafab $(git -C "$W" rev-parse --short petafab). New tip: $(git -C "$W" rev-parse presentation-device-lost). Old tip: pre-petafab/presentation-device-lost $(git -C "$W" rev-parse --short pre-petafab/presentation-device-lost)."
    echo "Merge $(git -C "$W" rev-parse --short presentation-device-lost~2): device-lost $(git -C "$W" rev-parse --short device-lost) into linux-wsi $(git -C "$W" rev-parse --short linux-wsi), as the old joint 0f7bbcd. Conflicts in tests/CMakeLists.txt (device-lost foreach first) and tests/startup_failures_test.cpp (linux-wsi cases first, the unsupported check inside each case, main dispatches --present, --validation-forwarding, --device-lost). src/NoGraphicsAPI.cpp merged with no conflict. Each file's added and removed lines against petafab are those of the two parents; the one shared line pair is the main(argc, argv) signature that both parents add."
    echo "Own commits: git rev-list --reverse --no-merges pre-petafab/presentation-device-lost --not pre-petafab/linux-wsi pre-petafab/device-lost gives 89358e0 and c8f0ce8. Both replayed, none dropped: petafab, linux-wsi and device-lost hold none of their code (lose_present_fence( count, TEST_RESULT(vkWaitForFences count, per-surface foreach count):"
    cat "$B/probe.txt"
    echo "89358e0: conflict in tests/startup_failures_test.cpp, resolved as the old joint 69762dc (linux-wsi present_frames signature, presented flag, _Exit(lose_present_fence(...)), the 2-line resize comment). Author date 2026-10-16T20:30:09+03:00 kept. Differs from 89358e0 only at those 2 places:"
    cat "$B/d89358e0.txt"
    echo "c8f0ce8: applied with no conflict, same added and removed lines, original message and author date."
    echo "rerere: git rerere status printed nothing after the merge commit (step 6) and after the last own commit (step 12). Steps 5 and 9 checked each conflicted file whether or not rerere resolved it."
    echo "Layer comparison: the added and removed lines on top of linux-wsi equal those of the old branch merged with pre-petafab/linux-wsi, except the Task 3 submit line (petafab's fence) and one doubled blank line of the old branch:"
    cat "$B/layer.txt"
    echo "Metal: the topic touches no Metal file."
    echo "Debug build, ctest -R '^test_startup_failures'. The FAIL lines are the 2 inherited checks of nga-col.45:"
    grep -E 'Test +#[0-9]+: test_startup_failures|tests passed' "$B/dbg.ctest"
    cat "$B/fails.txt"
    cat "$B/surfaces.txt"
    grep -E '^Linux presentation' "$B/present.txt"
} > "$B/note.txt"
( cd /home/hoho/katsepolygon/forks/NoGraphicsAPI && bd note nga-col.43.10 --file "$B/note.txt" ); echo "note=$?"
```

Expected: `note=0`. `bd show nga-col.43.10` then shows the note with the 2 own commits, the probe lines, the 6 lines of the `89358e0` comparison, the 5 layer lines and the 2 inherited `FAIL:` lines. No commit: steps 6, 10 and 11 wrote the commits.

- [ ] **Step 17: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
```

Expected: `clean`, no status lines, and `presentation-device-lost`.

---

### Task 11: Recreate `presentation-pr/16` on the replayed parents

**Status:** specified
**Spec-base:** 30a7a196764ce8dcd0c90bd781a759b50a068c8a

**Deliverable:** The branch `presentation-pr/16` is a merge of the replayed `linux-wsi` and `pr/16-fixes`, plus its own commits replayed on top.

**Acceptance criteria:**
- `linux-wsi` and `pr/16-fixes` are both ancestors of `presentation-pr/16`, and neither `pre-petafab/linux-wsi` nor `pre-petafab/pr/16-fixes` is.
- The own commits are `git rev-list --reverse --no-merges pre-petafab/presentation-pr/16 --not pre-petafab/linux-wsi pre-petafab/pr/16-fixes` (2 commits on 2026-11-30). Each is replayed or dropped with its reason in the bd task notes.
- `git rerere status` prints nothing after the merge, and each file that rerere resolved passed the rerere check of the Global Constraints. The file that holds the joint `present_case` (nga-col.33) is checked against the merge message of `65cf2ad`, whether or not rerere touched it.
- In a Debug build, `ctest -R '^test_(startup_failures|device_info)'` passes, `test_startup_failures_present_ext_swapchain_maintenance1` included. The 2 inherited checks of bug nga-col.45 do not count (Global Constraints, "Inherited failure").

**Files:**
- Modify: `tests/startup_failures_test.cpp` (through the cherry-picks; conflicts in `4b3e984` and `f38d637`)
- Modify: `tests/CMakeLists.txt` (through the merge of `pr/16-fixes` and the cherry-pick of `4b3e984`, no conflict)
- Modify: `src/NoGraphicsAPI.cpp` (through the merge of `pr/16-fixes`, no conflict)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (through the merge, no conflict)
- Modify: `tests/api_test.cpp` (through the merge, no conflict)
- Modify: `examples/CMakeLists.txt` (through the merge, no conflict)
- Modify: `examples/cube/cube.cpp` (through the merge, no conflict)
- Modify: `examples/deferred_renderer/deferred_renderer.cpp` (through the merge, no conflict)
- Modify: `examples/triangle/triangle.cpp` (through the merge, no conflict)
- Create: `examples/device_info/CMakeLists.txt` (through the merge)
- Create: `examples/device_info/device_info.cpp` (through the merge)
- Create: `tests/device_info_test.cpp` (through the merge)
- Create: `tests/device_info_format_test.cpp` (through the merge)

**Interfaces:**
- Consumes: branches `linux-wsi` (Task 4 Produces) and `pr/16-fixes` (Task 5 Produces). Tag `pre-petafab/presentation-pr/16` (Task 1 Produces).
- Produces: branch `presentation-pr/16` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/presentation-pr16` holds the branch (source: `git worktree list`, 2026-11-30).
- A2: the first merge is `36031e8 merge: pr/16-fixes into presentation-pr/16` (source: `git log --merges`, 2026-11-30).
- A3: the old branch has `linux-wsi` `6b67f4f` as its base, merges `pr/16-fixes` `967853d` into it (`36031e8`), and then interleaves its 2 own commits with 4 merges of `linux-wsi` (`3c3dceb`, `0afcabe`, `ed72349`, `561375a`). The recreation takes the same shape in one pass: `linux-wsi` as the base, one `--no-ff` merge of `pr/16-fixes`, then the 2 own commits by `git cherry-pick` (source: `git log --graph pre-petafab/presentation-pr/16 --not main`, 2026-12-01).
- A4: on `linux-wsi` `bfdbad3` and `pr/16-fixes` `30a7a19`, the merge has no conflict. The cherry-pick of `4b3e984` stops on 2 conflict blocks in `tests/startup_failures_test.cpp`: the globals after `instance_layers`, and the end of `present_case`. The cherry-pick of `f38d637` stops on 2 conflict blocks in the same file: the condition and the loop body of `petafab`'s `test_vkEnumerateDeviceExtensionProperties`. `tests/CMakeLists.txt` merges with no conflict (source: trial in a detached scratch worktree with rerere off, 2026-12-01).
- A5: after the resolutions of steps 5 and 9, a Debug build selects 6 tests with `ctest -R '^test_(startup_failures|device_info)'`, and only `test_startup_failures` fails, on the 2 inherited checks of nga-col.45. Both present cases print 3 surfaces with 0 failures on this host. `present_case` equals that of `561375a`, and its last 4 lines equal those of `65cf2ad` (source: Debug build of the trial, 2026-12-01).
- A6: `create_device` on `pr/16-fixes` sets `DeviceCaps::swapchain_maintenance1` from `state->swapchain_maintenance` (Task 5 deviation, `32e4633`). On this host the EXT-only mode enables `VK_EXT_swapchain_maintenance1`, so the cap is true. With the cap set from `selected.khr_swapchain_maintenance1` instead, `test_startup_failures --present-ext-swapchain-maintenance1` prints `FAIL: caps report swapchain_maintenance1 on a presentation device` (source: `mutate.sh` on the trial, `KILLED`, 2026-12-01).

- [ ] **Step 1: Check the refs and the worktree, measure the RED values and make the scratch directory**

```bash
R=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$R/.worktrees/presentation-pr16
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse presentation-pr/16 pre-petafab/presentation-pr/16 linux-wsi pr/16-fixes petafab
git -C "$W" rev-list --reverse --no-merges pre-petafab/presentation-pr/16 --not pre-petafab/linux-wsi pre-petafab/pr/16-fixes
for r in linux-wsi pr/16-fixes pre-petafab/linux-wsi pre-petafab/pr/16-fixes; do git -C "$W" merge-base --is-ancestor "$r" presentation-pr/16; echo "$r=$?"; done
git -C "$W" rerere status
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: no status lines, `presentation-pr/16`, then the shas `561375aed6e88b54eb96aa05cb12958823bc6bbd` twice, `bfdbad3d86f4e933e35f69b678be61caebb11c5b`, `30a7a196764ce8dcd0c90bd781a759b50a068c8a` and `0e1ef38dc43bfed5015d9828d85096121b128630`. Then the 2 own commits, `4b3e9841d1640fad5ec6e19e9f0ebbe16143c245` and `f38d63718e723ea693d3f45749db34dcc13033d0`. Then `linux-wsi=1`, `pr/16-fixes=1`, `pre-petafab/linux-wsi=1`, `pre-petafab/pr/16-fixes=1`, nothing from `rerere status`, and the `B=` line. `linux-wsi=1` and `pr/16-fixes=1` are the RED values of the first acceptance criterion. The old branch holds neither old tag either: it never merged `linux-wsi`'s last two commits nor `pr/16-fixes`' last one. A `linux-wsi` or `pr/16-fixes` sha other than the one above means that a review changed the parent after this task was specified: stop and report, so that the task is specified again. Any other difference: stop and report. Every later step uses `R`, `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Put the branch on the replayed `linux-wsi`**

The old tip stays reachable through the tag `pre-petafab/presentation-pr/16`.

```bash
git -C "$W" switch -C presentation-pr/16 linux-wsi
git -C "$W" rev-parse HEAD
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" status --porcelain
```

Before (step 1): `HEAD` is `561375a...`. After: `Reset branch 'presentation-pr/16'`, then `bfdbad3d86f4e933e35f69b678be61caebb11c5b`, `presentation-pr/16`, and no status lines.

- [ ] **Step 3: Merge the replayed `pr/16-fixes`**

```bash
cat > "$B/msg-merge" <<'EOF'
merge: pr/16-fixes into presentation-pr/16 (nga-col.43.11)

Recreates presentation-pr/16 on the replayed parents, on petafab. As
before (36031e8), linux-wsi is the base and pr/16-fixes merges into it.
git merges the three files that both change, src/NoGraphicsAPI.cpp,
include/NoGraphicsAPI/NoGraphicsAPI.hpp and tests/CMakeLists.txt, with
no conflict. The own commits 4b3e984 and f38d637 replay on top. The old
tip is the tag pre-petafab/presentation-pr/16 (561375a).

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" merge --no-ff -F "$B/msg-merge" pr/16-fixes; echo "merge=$?"
git -C "$W" rerere status
git -C "$W" status --porcelain
git -C "$W" rev-parse HEAD^1 HEAD^2
```

Expected: `Auto-merging include/NoGraphicsAPI/NoGraphicsAPI.hpp`, `Auto-merging src/NoGraphicsAPI.cpp`, `Auto-merging tests/CMakeLists.txt`, `Merge made by the 'ort' strategy.`, and the stat line ` 12 files changed, 303 insertions(+), 5 deletions(-)`. Then `merge=0`, nothing from `rerere status` (no file conflicted, so rerere resolved none), no status lines, and the two parents `bfdbad3d86f4e933e35f69b678be61caebb11c5b` and `30a7a196764ce8dcd0c90bd781a759b50a068c8a`. A conflict: run `git -C "$W" merge --abort`, then stop and report.

- [ ] **Step 4: Start the cherry-pick of `4b3e984`**

```bash
git -C "$W" cherry-pick 4b3e984; echo "pick=$?"
git -C "$W" status --porcelain
```

Expected: `Auto-merging tests/CMakeLists.txt`, `Auto-merging tests/startup_failures_test.cpp`, `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp` and `error: could not apply 4b3e984... test(wsi): present on a driver that exposes only the EXT swapchain_maintenance1`, then `pick=1`. This clone has `rerere.enabled`, so git also prints `Recorded preimage for 'tests/startup_failures_test.cpp'`, or `Resolved 'tests/startup_failures_test.cpp' using previous resolution.` Either is fine: step 6 checks the result. The status prints exactly these 2 lines:

```
M  tests/CMakeLists.txt
UU tests/startup_failures_test.cpp
```

If another file is conflicted, run `git -C "$W" cherry-pick --abort`, then stop and report: a parent moved since this step was written. The branch then holds the merge of step 3 and the old tip keeps its tag.

- [ ] **Step 5: Resolve `tests/startup_failures_test.cpp` in commit `4b3e984`**

The file holds 2 conflict blocks, both joints that the old merges resolved. Block 1, after `instance_layers`: `linux-wsi` adds `instance_extension_names` and `instance_extension_count` (nga-col.11) and has no `instance_debug_utils`. The topic side carries `instance_debug_utils` as context and adds `hide_khr_swapchain_maintenance1` and `hidden_extensions`. The resolution keeps the topic's 2 globals, then `linux-wsi`'s 2, and drops `instance_debug_utils`, as `0afcabe` and `ed72349` did. Block 2, the end of `present_case`: `present_frames` on `linux-wsi` prints one line for each surface, and the case returns `failures ? 1 : 0`. The topic side adds the `hidden_extensions` check before the old summary `printf` and `return failures ? 1 : result;`. The resolution keeps the check after the skip and `linux-wsi`'s return, as `561375a` did.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
grep -c 'instance_debug_utils' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 6')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n>>>>>>> 4b3e984 ') == 2, 'expected exactly two conflict blocks'
globals_ours = 'char instance_extension_names[16][VK_MAX_EXTENSION_NAME_SIZE]{};\nuint32 instance_extension_count = 0;\n'
debug_utils = 'bool instance_debug_utils = false;\n'
globals_theirs = debug_utils + 'bool hide_khr_swapchain_maintenance1 = false;\nuint32 hidden_extensions = 0;\n'
hidden_check = '    if (hide_khr_swapchain_maintenance1) check(hidden_extensions != 0, "the KHR swapchain_maintenance1 name is hidden from the device");\n'
end_ours = '    return failures ? 1 : 0;\n'
end_theirs = hidden_check + '    printf("Linux presentation, %s surface: %u failures\\n", surface, failures);\n    return failures ? 1 : result;\n'
out = []
pos = 0
for block in (1, 2):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> 4b3e984 ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    out.append(s[pos:start])
    if block == 1:
        assert s[:start].endswith('uint32 instance_layers = 0;\n'), 'block 1: the line before the block is not instance_layers'
        assert ours == globals_ours, 'block 1: the linux-wsi side is not the one this step was written for'
        assert theirs == globals_theirs, 'block 1: the topic side is not the one this step was written for'
        out.append(globals_theirs[len(debug_utils):] + globals_ours)
    else:
        assert s[:start].endswith('        return 77;\n    }\n'), 'block 2: the block does not follow the skip of present_case'
        assert s[end_line:].startswith('}\n'), 'block 2: the line after the block is not the end of present_case'
        assert ours == end_ours, 'block 2: the linux-wsi side is not the one this step was written for'
        assert theirs == end_theirs, 'block 2: the topic side is not the one this step was written for'
        out.append(hidden_check + end_ours)
    pos = end_line
out.append(s[pos:])
open(path, 'w').write(''.join(out))
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
grep -c 'instance_debug_utils' "$W/tests/startup_failures_test.cpp"
```

Before: `6` and `1`. Then `resolved`. After: `0` and `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" cherry-pick --abort`, then stop and report it. When rerere replayed a resolution, the first two counts are `0` and `0`, the script prints `no conflict markers`, and step 6 checks that resolution.

- [ ] **Step 6: Check the resolution against the old commit and the old joints**

```bash
git -C "$W" add tests/startup_failures_test.cpp
git -C "$W" status --porcelain
diff <(git -C "$W" show --format= 4b3e984 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') && echo same
pc() { awk '/^int present_case\(\) noexcept/{f=1} f{print} f&&/^}$/{exit}'; }
diff <(git -C "$W" show pre-petafab/presentation-pr/16:tests/startup_failures_test.cpp | pc) <(pc < "$W/tests/startup_failures_test.cpp") && echo "present_case as in 561375a"
diff <(git -C "$W" show 65cf2ad:tests/startup_failures_test.cpp | pc | tail -4) <(pc < "$W/tests/startup_failures_test.cpp" | tail -4) && echo "present_case end as in 65cf2ad"
pc < "$W/tests/startup_failures_test.cpp" | tail -4
```

Before the `git add`, the index holds the file as unmerged, and the first comparison prints the lines of the file and no `same`. After: the status prints `M  tests/CMakeLists.txt` and `M  tests/startup_failures_test.cpp`. Then `same`: the added and removed lines of the replayed commit equal those of `4b3e984` in both files, because `instance_debug_utils`, the summary `printf` and the old return were context of `4b3e984`. Then `present_case as in 561375a`, `present_case end as in 65cf2ad`, and these 4 lines:

```
    }
    if (hide_khr_swapchain_maintenance1) check(hidden_extensions != 0, "the KHR swapchain_maintenance1 name is hidden from the device");
    return failures ? 1 : 0;
}
```

That is the joint of nga-col.33: the merge message of `65cf2ad` keeps "the pr/16 check and the device-lost return", and this branch carries no `device-lost`, so its return is `linux-wsi`'s `return failures ? 1 : 0;`, the same line. If any of the three `echo` lines does not print, do not commit: run `git -C "$W" cherry-pick --abort`, then stop and report the output.

- [ ] **Step 7: Commit the resolved commit**

```bash
cat > "$B/msg1" <<'EOF'
test(wsi): present on a driver that exposes only the EXT swapchain_maintenance1

No test reached the VK_EXT_swapchain_maintenance_1 path, so the caps
field read false there without a failure (torus-fqx.5.8). The new mode
--present-ext-swapchain-maintenance1 hides the KHR name from
vkEnumerateDeviceExtensionProperties through the include seam of
test_startup_failures and runs the present case. The present case now
also checks caps.swapchain_maintenance1, and the new mode checks that
the hide took effect.

Before the fix on pr/16-fixes (db46f92) this mode failed with "caps
report swapchain_maintenance1 on a presentation device". After it, the
mode passes.

Replayed onto petafab (nga-col.43.11). Resolved
tests/startup_failures_test.cpp in two places, as the old merges
0afcabe, ed72349 and 561375a did. linux-wsi has no instance_debug_utils
and adds instance_extension_names and instance_extension_count; the
resolution keeps the two globals of this commit before them. At the end
of present_case, present_frames on linux-wsi prints one line for each
surface and the case returns failures ? 1 : 0; the resolution keeps the
hidden_extensions check after the skip and drops the old summary
printf. The test_vkEnumerateDeviceExtensionProperties of this commit
duplicates petafab's wrapper, as it duplicated main's; f38d637 merges
the two.

Refs: torus-fqx.5.8

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
EOF
GIT_AUTHOR_NAME=hohounk GIT_AUTHOR_EMAIL=4471281+hohounk@users.noreply.github.com GIT_AUTHOR_DATE='1792174484 +0300' git -C "$W" commit -F "$B/msg1"
git -C "$W" status --porcelain
git -C "$W" rev-parse -q --verify CHERRY_PICK_HEAD; echo "picking=$?"
git -C "$W" rerere status
git -C "$W" log -1 --format='%an <%ae> %ad' --date=raw 4b3e984
git -C "$W" log -1 --format='%an <%ae> %ad' --date=raw HEAD
diff <(git -C "$W" log -1 --format=%B 4b3e984) <(git -C "$W" log -1 --format=%B HEAD) | grep -c '^<'
```

The message is the original message of `4b3e984` with one paragraph added before its `Refs:` and `Co-Authored-By:` lines. Expected: the commit prints `[presentation-pr/16 <sha>] test(wsi): present on a driver that exposes only the EXT swapchain_maintenance1` (git may add a ` Date:` line, because the author date is the original one). Then no status lines, `picking=1` (the commit ended the cherry-pick), nothing from `rerere status`, two equal lines `hohounk <4471281+hohounk@users.noreply.github.com> 1792174484 +0300`, and `0`: no line of the original message is missing. Before the commit, `picking=0`.

- [ ] **Step 8: Start the cherry-pick of `f38d637`**

```bash
git -C "$W" cherry-pick f38d637; echo "pick=$?"
git -C "$W" status --porcelain
```

Expected: `Auto-merging tests/startup_failures_test.cpp`, `CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp` and `error: could not apply f38d637... fix(tests): merge the EXT-only extension filter into the upstream wrapper`, then `pick=1`, and git may print a rerere line as in step 4. The status prints only `UU tests/startup_failures_test.cpp`. A conflict in another file: run `git -C "$W" cherry-pick --abort`, then stop and report.

- [ ] **Step 9: Resolve `tests/startup_failures_test.cpp` in commit `f38d637`**

`f38d637` merged the EXT-only filter into the wrapper of `main`. `petafab`'s wrapper also hides `VK_EXT_descriptor_heap` for `force_descriptor_buffer` and `descriptor_layout_limit`, and it skips each hidden name with `continue`. Block 1 is the condition of the filter, block 2 the loop body. The resolution keeps `petafab`'s condition with `|| hide_khr_swapchain_maintenance1` added, keeps `petafab`'s two `continue` lines, and adds the `swapchain_maintenance1` filter in their form: it counts `hidden_extensions` and continues. The rest of `f38d637`, the removal of the second wrapper and of its `#define`, applies with no conflict.

```bash
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, check it in step 10')
    sys.exit(0)
assert s.count('<<<<<<< HEAD\n') == 2 and s.count('\n=======\n') == 2 and s.count('\n>>>>>>> f38d637 ') == 2, 'expected exactly two conflict blocks'
cond_ours = '    if ((hide_address_commands || force_descriptor_buffer || descriptor_layout_limit) && values && result == VK_SUCCESS)\n'
cond_theirs = '    if (values && result == VK_SUCCESS && (hide_address_commands || hide_khr_swapchain_maintenance1))\n'
cond = '    if ((hide_address_commands || force_descriptor_buffer || descriptor_layout_limit || hide_khr_swapchain_maintenance1) && values && result == VK_SUCCESS)\n'
keep = '            values[written++] = values[index];\n'
loop_ours = ('            if (hide_address_commands && !strcmp(values[index].extensionName, VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME)) continue;\n'
             '            if ((force_descriptor_buffer || descriptor_layout_limit) && !strcmp(values[index].extensionName, VK_EXT_DESCRIPTOR_HEAP_EXTENSION_NAME)) continue;\n'
             + keep)
loop_theirs = ('            const bool drop_address = hide_address_commands &&\n'
               '                !strcmp(values[index].extensionName, VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME);\n'
               '            const bool drop_maintenance = hide_khr_swapchain_maintenance1 &&\n'
               '                !strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME);\n'
               '            if (drop_maintenance) ++hidden_extensions;\n'
               '            if (!drop_address && !drop_maintenance) values[written++] = values[index];\n')
hide = ('            if (hide_khr_swapchain_maintenance1 && !strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))\n'
        '            {\n'
        '                ++hidden_extensions;\n'
        '                continue;\n'
        '            }\n')
out = []
pos = 0
for block in (1, 2):
    start = s.index('<<<<<<< HEAD\n', pos)
    mid = s.index('\n=======\n', start) + 1
    end = s.index('>>>>>>> f38d637 ', mid)
    end_line = s.index('\n', end) + 1
    ours = s[start + len('<<<<<<< HEAD\n'):mid]
    theirs = s[mid + len('=======\n'):end]
    out.append(s[pos:start])
    if block == 1:
        assert s[:start].endswith('    const VkResult result = vkEnumerateDeviceExtensionProperties(physical, layer, count, values);\n'), 'block 1: the block does not follow the driver call of the wrapper'
        assert ours == cond_ours, 'block 1: the petafab side is not the one this step was written for'
        assert theirs == cond_theirs, 'block 1: the topic side is not the one this step was written for'
        out.append(cond)
    else:
        assert ours == loop_ours, 'block 2: the petafab side is not the one this step was written for'
        assert theirs == loop_theirs, 'block 2: the topic side is not the one this step was written for'
        out.append(loop_ours[:-len(keep)] + hide + keep)
    pos = end_line
out.append(s[pos:])
open(path, 'w').write(''.join(out))
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' "$W/tests/startup_failures_test.cpp"
```

Before: `6`. Then `resolved`. After: `0`. On an `AssertionError`, the file is unchanged: run `git -C "$W" cherry-pick --abort`, then stop and report it. When rerere replayed a resolution, the first count is `0`, and step 10 checks it.

- [ ] **Step 10: Check the resolution against the old commit**

```bash
git -C "$W" show HEAD:tests/startup_failures_test.cpp | grep -c 'VkResult VKAPI_CALL test_vkEnumerateDeviceExtensionProperties('
grep -c 'VkResult VKAPI_CALL test_vkEnumerateDeviceExtensionProperties(' "$W/tests/startup_failures_test.cpp"
git -C "$W" show HEAD:tests/startup_failures_test.cpp | grep -c '^#define vkEnumerateDeviceExtensionProperties '
grep -c '^#define vkEnumerateDeviceExtensionProperties ' "$W/tests/startup_failures_test.cpp"
git -C "$W" add tests/startup_failures_test.cpp
git -C "$W" status --porcelain
git -C "$W" diff --cached HEAD | grep -E '^\+' | grep -vE '^\+\+\+ ' | awk 'length > 161' | wc -l
diff --old-line-format='< %L' --new-line-format='> %L' --unchanged-line-format='' \
     <(git -C "$W" show --format= f38d637 | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') \
     <(git -C "$W" diff --cached HEAD | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ') > "$B/pair2.diff"; echo "pair2=$?"
diff "$B/pair2.diff" - <<'EOF' && echo "pair2 as expected"
< -    if (hide_address_commands && values && result == VK_SUCCESS)
< +    if (values && result == VK_SUCCESS && (hide_address_commands || hide_khr_swapchain_maintenance1))
< -            if (strcmp(values[index].extensionName, VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME)) values[written++] = values[index];
< +        {
< +            const bool drop_address = hide_address_commands &&
< +                !strcmp(values[index].extensionName, VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME);
< +            const bool drop_maintenance = hide_khr_swapchain_maintenance1 &&
< +                !strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME);
< +            if (drop_maintenance) ++hidden_extensions;
< +            if (!drop_address && !drop_maintenance) values[written++] = values[index];
< +        }
> -    if ((hide_address_commands || force_descriptor_buffer || descriptor_layout_limit) && values && result == VK_SUCCESS)
> +    if ((hide_address_commands || force_descriptor_buffer || descriptor_layout_limit || hide_khr_swapchain_maintenance1) && values && result == VK_SUCCESS)
> +            if (hide_khr_swapchain_maintenance1 && !strcmp(values[index].extensionName, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))
> +            {
> +                ++hidden_extensions;
> +                continue;
> +            }
EOF
```

Before (the commit of step 7, which duplicates the wrapper as `4b3e984` did): `2` definitions and `2` defines. After: `1` and `1`, because the removal hunks of `f38d637` applied. The status prints only `M  tests/startup_failures_test.cpp`. The line-length count is `0`: no added line is longer than 160 columns (the `+` adds one). Then `pair2=1` and `pair2 as expected`. The `<` lines are `f38d637`'s changes to `main`'s wrapper, the `>` lines the changes of the replay to `petafab`'s wrapper. The removed second wrapper and its `#define` are equal on both sides and print nothing. If `pair2 as expected` does not print, do not commit: run `git -C "$W" cherry-pick --abort`, then stop and report `$B/pair2.diff`.

- [ ] **Step 11: Commit the resolved commit**

```bash
cat > "$B/msg2" <<'EOF'
fix(tests): merge the EXT-only extension filter into the upstream wrapper

Commit 4b3e984 added a second test_vkEnumerateDeviceExtensionProperties next
to the wrapper that main already has. The topic did not compile on its own,
and the combined form lived only in the integration merge 07deabb. An upstream
sync replays the topics and drops that resolution. The topic now holds the
combined wrapper, with the address-command filter and the swapchain_maintenance1
filter in one loop, and the duplicate define before the source include is gone.

Replayed onto petafab (nga-col.43.11). Resolved
tests/startup_failures_test.cpp: petafab's wrapper also hides
VK_EXT_descriptor_heap for force_descriptor_buffer and
descriptor_layout_limit, and it skips each hidden name with continue.
The resolution keeps petafab's condition and loop, adds
hide_khr_swapchain_maintenance1 to the condition, and adds the
swapchain_maintenance1 filter in petafab's form: it counts
hidden_extensions and continues.

Bead: nga-col.10

Co-Authored-By: Claude Fable 5.1 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Ss8amKb2E26gYzGaLT4mQb
EOF
GIT_AUTHOR_NAME=hohounk GIT_AUTHOR_EMAIL=4471281+hohounk@users.noreply.github.com GIT_AUTHOR_DATE='1793004711 +0200' git -C "$W" commit -F "$B/msg2"
git -C "$W" status --porcelain
git -C "$W" rev-parse -q --verify CHERRY_PICK_HEAD; echo "picking=$?"
git -C "$W" rerere status
git -C "$W" log -1 --format='%an <%ae> %ad' --date=raw f38d637
git -C "$W" log -1 --format='%an <%ae> %ad' --date=raw HEAD
diff <(git -C "$W" log -1 --format=%B f38d637) <(git -C "$W" log -1 --format=%B HEAD) | grep -c '^<'
```

The message is the original message of `f38d637` with one paragraph added before its `Bead:` line and trailers. Expected: `[presentation-pr/16 <sha>] fix(tests): merge the EXT-only extension filter into the upstream wrapper` (maybe with a ` Date:` line), no status lines, `picking=1`, nothing from `rerere status`, two equal lines `hohounk <4471281+hohounk@users.noreply.github.com> 1793004711 +0200`, and `0`.

- [ ] **Step 12: Check the first two acceptance criteria and the shape of the branch**

```bash
for r in linux-wsi pr/16-fixes pre-petafab/linux-wsi pre-petafab/pr/16-fixes; do git -C "$W" merge-base --is-ancestor "$r" presentation-pr/16; echo "$r=$?"; done
git -C "$W" merge-base --is-ancestor petafab presentation-pr/16; echo "petafab=$?"
git -C "$W" log --first-parent --format='%an | %s' linux-wsi..presentation-pr/16
git -C "$W" rev-list --count petafab..presentation-pr/16
git -C "$W" grep -c hide_khr_swapchain_maintenance1 petafab -- tests; echo "petafab_hide=$?"
git -C "$W" diff --numstat linux-wsi presentation-pr/16
git -C "$W" diff --name-only pr/16-fixes presentation-pr/16 | wc -l
```

Before (step 1): all four `=1`. After: `linux-wsi=0`, `pr/16-fixes=0`, `pre-petafab/linux-wsi=1`, `pre-petafab/pr/16-fixes=1`, and `petafab=0`. The first-parent log prints 3 lines, newest first: `hohounk | fix(tests): merge the EXT-only extension filter into the upstream wrapper`, `hohounk | test(wsi): present on a driver that exposes only the EXT swapchain_maintenance1` and `hohounk | merge: pr/16-fixes into presentation-pr/16 (nga-col.43.11)`. The count is `21`: 12 commits of `linux-wsi`, 6 of `pr/16-fixes`, the merge and the 2 own commits. The `petafab` grep prints nothing and `petafab_hide=1`: `petafab` does not cover the EXT-only case, so neither own commit is dropped. The `numstat` prints these 13 lines, the 12 files of the merge and the 2 own commits on top:

```
1	0	examples/CMakeLists.txt
1	1	examples/cube/cube.cpp
1	1	examples/deferred_renderer/deferred_renderer.cpp
3	0	examples/device_info/CMakeLists.txt
103	0	examples/device_info/device_info.cpp
1	1	examples/triangle/triangle.cpp
30	0	include/NoGraphicsAPI/NoGraphicsAPI.hpp
67	0	src/NoGraphicsAPI.cpp
14	1	tests/CMakeLists.txt
12	2	tests/api_test.cpp
44	0	tests/device_info_format_test.cpp
29	0	tests/device_info_test.cpp
15	1	tests/startup_failures_test.cpp
```

The last command prints `7`: the 7 files that `linux-wsi` changes against `petafab`. The own commits touch 2 of them and no other file. Any other value: stop and report it.

- [ ] **Step 13: Run the tests of the fourth acceptance criterion in a Debug build**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
ctest --test-dir "$B/dbg" -N -R '^test_(startup_failures|device_info)' | grep -E 'Total Tests'
cmake --build "$B/dbg" --target test_startup_failures test_device_info test_device_info_format > "$B/dbg.build" 2>&1; echo build=$?
grep -E ': warning: |: error: ' "$B/dbg.build"
timeout -k 5 500 ctest --test-dir "$B/dbg" -R '^test_(startup_failures|device_info)' --timeout 120 -V > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'Test +#[0-9]+: |tests passed' "$B/dbg.ctest"
grep -E '^[0-9]+: FAIL: ' "$B/dbg.ctest" | grep -cvE '^[0-9]+: FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \['
grep -cE '^[0-9]+: FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' "$B/dbg.ctest"
grep -cE '^[0-9]+: SKIP: ' "$B/dbg.ctest"
grep -E '^[0-9]+: Linux presentation' "$B/dbg.ctest"
```

Before: on `petafab` the same `ctest -N -R` selects 1 test, `test_startup_failures`. After: `cfg=ok`, `Total Tests: 6`, `build=0`, and exactly one warning line, `<W>/src/NoGraphicsAPI.cpp:<line>:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]`, on `petafab`'s transfer-queue mask, which the `clang-warnings` topic fixes. Then `ctest=8`, and 6 test lines, each with its `<i>/6 Test #<n>:` prefix: `test_device_info` and `test_device_info_format` `Passed`, `test_startup_failures` `***Failed`, then `test_startup_failures_present`, `test_startup_failures_present_ext_swapchain_maintenance1` and `test_startup_failures_validation_forwarding` `Passed`, then `The following tests passed:` and `83% tests passed, 1 tests failed out of 6`. The count of other `FAIL:` lines is `0`, the count of the 2 inherited ones is `2`, and the count of `SKIP:` lines is `0`. By the Global Constraint "Inherited failure" (bug nga-col.45), this is a pass. The last grep prints one line per surface that presents, for each of the two present cases, each ending `: 0 failures`. Measured 2026-12-01 on the trial: `headless`, `Wayland` and `X11` for each case, 6 lines. A third `FAIL:` line, a `SKIP:` line, or a `***Skipped` or `***Failed` line for any other test: stop and report it. A skip exits 77 and is not a pass.

- [ ] **Step 14: Prove that the EXT-only case reads the new caps field**

`pr/16-fixes` now sets `DeviceCaps::swapchain_maintenance1` from `state->swapchain_maintenance` (Task 5, `32e4633`). The mutant puts back the KHR flag alone, the state before the fix of `967853d`. The EXT-only case then sees a device that enabled `VK_EXT_swapchain_maintenance1` but reports the cap false. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures > /dev/null && $B/dbg/tests/test_startup_failures --present-ext-swapchain-maintenance1" \
    --expect '^FAIL: caps report swapchain_maintenance1 on a presentation device \[' \
    --edit src/NoGraphicsAPI.cpp '        .swapchain_maintenance1 = state->swapchain_maintenance,' \
    '        .swapchain_maintenance1 = selected.khr_swapchain_maintenance1,' ) > "$B/mutate1.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate1.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate1.txt` is `KILLED`, the lines that match `--expect` are `FAIL: caps report swapchain_maintenance1 on a presentation device []`, once for each surface that presents (3 on the trial), and the status prints nothing, because `mutate.sh` put the file back. `SURVIVED` or `WRONG REASON` means that the case does not see the field: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 15: Prove that the resolved filter of step 9 hides the KHR name**

The mutant takes `petafab`'s side of block 1 of step 9: the condition without `hide_khr_swapchain_maintenance1`. The loop then never runs in the EXT-only mode, and the hide check fails. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures > /dev/null && $B/dbg/tests/test_startup_failures --present-ext-swapchain-maintenance1" \
    --expect '^FAIL: the KHR swapchain_maintenance1 name is hidden from the device \[' \
    --edit tests/startup_failures_test.cpp \
    '    if ((hide_address_commands || force_descriptor_buffer || descriptor_layout_limit || hide_khr_swapchain_maintenance1) && values && result == VK_SUCCESS)' \
    '    if ((hide_address_commands || force_descriptor_buffer || descriptor_layout_limit) && values && result == VK_SUCCESS)' ) > "$B/mutate2.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate2.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate2.txt` is `KILLED`, the one line that matches `--expect` is `FAIL: the KHR swapchain_maintenance1 name is hidden from the device []`, and no status lines. `SURVIVED` or `WRONG REASON`: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember. The mutant runs built the last binary in `$B/dbg`, so no later step uses that build.

- [ ] **Step 16: Refresh the compile database of the worktree**

`CLAUDE.md`, "clangd": the switch of step 2 changed `tests/CMakeLists.txt` and the source list, so the configure runs again.

```bash
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
( cd "$W" && cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json ); echo "clangd=$?"
grep -c '"file": ".*/tests/barrier_batch_test.cpp"' "$W/build-clangd/compile_commands.json"
git -C "$W" status --porcelain
```

Before: the database of the old branch names no `tests/barrier_batch_test.cpp`, a test of `petafab`, and the `grep -c` prints `0`. After: `clangd=0`, `1`, and no status lines, because `.gitignore` ignores `/build*/` and `/compile_commands.json`.

- [ ] **Step 17: Record the task in the bd notes**

```bash
{
    echo "Task 11: presentation-pr/16 recreated on petafab $(git -C "$W" rev-parse --short petafab). New tip: $(git -C "$W" rev-parse presentation-pr/16). Old tip: pre-petafab/presentation-pr/16 $(git -C "$W" rev-parse --short pre-petafab/presentation-pr/16)."
    echo "Shape: linux-wsi $(git -C "$W" rev-parse --short linux-wsi) as the base, as the old branch had linux-wsi 6b67f4f; one --no-ff merge of pr/16-fixes $(git -C "$W" rev-parse --short pr/16-fixes), with no conflict and no rerere resolution; then the own commits 4b3e984 and f38d637 by cherry-pick, each with its original author and author date. The 4 old merges of linux-wsi (3c3dceb, 0afcabe, ed72349, 561375a) are not repeated: the base already holds the whole replayed linux-wsi."
    echo "Replayed: 4b3e984, its added and removed lines unchanged. Conflicts in tests/startup_failures_test.cpp at the globals (linux-wsi has no instance_debug_utils and adds instance_extension_names/count; both blocks kept, as 0afcabe and ed72349 did) and at the end of present_case (the hidden_extensions check after the skip, linux-wsi's return failures ? 1 : 0, as 561375a did)."
    echo "Replayed, adapted: f38d637. petafab's wrapper also hides VK_EXT_descriptor_heap and skips with continue; the resolution keeps petafab's loop and adds the swapchain_maintenance1 filter in that form. Pair diff below."
    echo "Dropped: none. petafab has no EXT-only test: git grep hide_khr_swapchain_maintenance1 petafab -- tests prints nothing."
    echo "Joint present_case (nga-col.33): present_case equals that of 561375a, and its last 4 lines equal those of 65cf2ad, whose message keeps the pr/16 check and the device-lost return; this branch has no device-lost, and its return is the same line."
    echo "Added and removed lines, f38d637 against its replay:"
    cat "$B/pair2.diff"
    echo "Debug ctest -R '^test_(startup_failures|device_info)' (the 2 FAIL lines are the inherited checks of nga-col.45):"
    grep -E 'Test +#[0-9]+: |^[0-9]+: FAIL: |^[0-9]+: Linux presentation|tests passed' "$B/dbg.ctest"
    echo "Mutant, caps field from selected.khr_swapchain_maintenance1 (pr/16-fixes 32e4633 reverted): $(head -1 "$B/mutate1.txt")"
    echo "Mutant, petafab's filter condition without hide_khr_swapchain_maintenance1: $(head -1 "$B/mutate2.txt")"
    echo "GAP, for a bead under nga-col (design issue; Global Constraint 'Fix the replay, add no feature'; not fixed here): present_frames checks get_device_caps(device).swapchain_maintenance1 on every presentation device (4b3e984). Since petafab 2075d4a, a device without VK_KHR_ or VK_EXT_swapchain_maintenance1 presents through core and the cap reads false (pr/16-fixes 32e4633), so --present and --present-ext-swapchain-maintenance1 fail on such a driver where they should pass. Not reproduced here: every GPU that presents on this host enables swapchain maintenance."
} > "$B/note.txt"
( cd "$R" && bd note nga-col.43.11 --file "$B/note.txt" ); echo "note=$?"
```

Expected: `note=0`. `bd show nga-col.43.11` then shows the note with the pair diff, the 6 test lines, `83% tests passed`, two `KILLED` and the GAP line. Name the GAP line in the final report of the task, so that the orchestrator files the bead. No commit: the merge and the cherry-picks wrote the commits.

- [ ] **Step 18: Clean up**

```bash
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rerere status
```

Expected: `clean`, no status lines, `presentation-pr/16`, and nothing from `rerere status`. The worktree `.worktrees/presentation-pr16` stays on the branch. `.worktrees/queue-presentation-pr16` is not touched.

---

### Task 12: Recreate `presentation-imgui` on the replayed parents

**Status:** specified
**Spec-base:** bfdbad3d86f4e933e35f69b678be61caebb11c5b

**Deliverable:** The branch `presentation-imgui` is a merge of the replayed `linux-wsi` and `imgui-backend`, plus its own commits replayed on top, with the SDL3 example built through `cmake/NoGraphicsAPI_slang_flags.cmake`.

**Acceptance criteria:**
- `linux-wsi` and `imgui-backend` are both ancestors of `presentation-imgui`, and neither old tag is.
- The own commits are `git rev-list --reverse --no-merges pre-petafab/presentation-imgui --not pre-petafab/linux-wsi pre-petafab/imgui-backend` (4 commits on 2026-11-30). Each is replayed or dropped with its reason in the bd task notes.
- `git ls-tree presentation-imgui examples/NoGraphicsAPI_slang.cmake` prints nothing.
- `git rerere status` prints nothing after the merge, and each file that rerere resolved passed the rerere check of the Global Constraints.
- With `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON`, `ctest -R '^test_(imgui_|startup_failures)'` passes, and an examples build compiles the target `example_imgui`. The 2 inherited checks of bug nga-col.45 do not count (Global Constraints, "Inherited failure").

**Files:**
- Modify: `src/NoGraphicsAPI.cpp` (through `git switch -C` onto `linux-wsi`)
- Modify: `tests/startup_failures_test.cpp` (through `git switch -C` onto `linux-wsi`)
- Modify: `docs/vulkan-support.md` (through `git switch -C` onto `linux-wsi`)
- Modify: `docs/building.md` (through `git switch -C` onto `linux-wsi`)
- Modify: `README.md` (through `git switch -C` and the merge of `imgui-backend`; both parents edit it, no conflict)
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (through `git switch -C` and the merge; both parents edit it, no conflict)
- Modify: `tests/CMakeLists.txt` (through `git switch -C` and the merge; both parents edit it, no conflict)
- Modify: `examples/CMakeLists.txt` (through the merge, which brings the include of `cmake/NoGraphicsAPI_slang_flags.cmake`, and the cherry-picks of `a15f330` and `e1a4ca3`)
- Create: `examples/imgui/CMakeLists.txt` (through the cherry-pick of `a15f330`)
- Create: `examples/imgui/imgui_example.cpp` (through the cherry-picks of `a15f330`, `1e8b1f7` and `81f9ebd`)

**Interfaces:**
- Consumes: branches `linux-wsi` (Task 4 Produces) and `imgui-backend` (Task 9 Produces). `cmake/NoGraphicsAPI_slang_flags.cmake` (Task 9 Produces). Tag `pre-petafab/presentation-imgui` (Task 1 Produces).
- Produces: branch `presentation-imgui` based on `petafab`.

**Assumptions:**
- A1: the worktree `.worktrees/presentation-imgui` holds the branch (source: `git worktree list`, 2026-11-30).
- A2: the first merge is `910f4a4 merge: imgui-backend into presentation-imgui` (source: `git log --merges`, 2026-11-30).
- A3: the old branch starts at `c835c44` of the pre-petafab `linux-wsi`. It merged `imgui-backend` five times (`910f4a4`, `29e7f34`, `7ac760e`, `6f131e4`, `018156b`) and `linux-wsi` once (`79665f4`). Only `910f4a4` resolved a conflict, in `tests/CMakeLists.txt` (source: `git show --cc` of each merge, task specifier, 2026-12-01). The recreation makes one merge: the replayed `linux-wsi` is the first parent, as `c835c44` was, and the replayed `imgui-backend` the second.
- A4: `git merge-tree --write-tree linux-wsi imgui-backend` on `bfdbad3` and `68d6baf` exits 0 with the tree `f74cff744a683926740af74286c6829b4ba3b792`: the merge has no conflict, so rerere replays nothing. In a trial in a detached scratch worktree with `rerere.enabled=false`, the 4 own commits cherry-pick with no conflict onto that merge, to the tree `6f7fe5bc121d956d357753536984c8bfa805aaeb`, and each keeps its patch id, its author, its author date and its message (source: task specifier, trial, 2026-12-01).
- A5: in a Debug build of the trial result, `ctest -R '^test_(imgui_|startup_failures)'` runs 18 tests: `test_startup_failures` fails with only the 2 inherited `FAIL:` lines of nga-col.45, `test_imgui_spirv_embedded` skips, and the other 16 pass. An examples build compiles `example_imgui`, with one warning, `-Wsign-conversion` in `src/NoGraphicsAPI.cpp` on an upstream line of `9b4e419` (source: task specifier, trial, 2026-12-01).
- A6: `examples/CMakeLists.txt` of `imgui-backend` (Task 9) includes `cmake/NoGraphicsAPI_slang_flags.cmake` on its first line, and `examples/imgui/CMakeLists.txt` of the own commits names no Slang file. So the merge alone puts `example_imgui` under the fork file, and no own commit needs an edit (source: `git grep -n NoGraphicsAPI_slang` on `imgui-backend` and on the trial result, 2026-12-01).
- A7: the 4 own commits have author and committer dates of 2026-10-28. The date 2026-11-30 in the second acceptance criterion is the day of the count, and the count `4` holds (source: `git log --format='%ad %cd'`, 2026-12-01).

Each bash block that uses `W` sets it. Each bash block after step 1 that uses `B` sets it to the path that step 1 printed: the line `B=${B:?...}` stops the step when `B` is empty. Give each step that builds or runs tests a 600000 ms timeout.

- [ ] **Step 1: Check the worktree and the refs, measure the RED values and make the scratch directory**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
git -C "$W" status --porcelain
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-parse presentation-imgui pre-petafab/presentation-imgui linux-wsi imgui-backend petafab
git -C "$W" merge-base --is-ancestor petafab linux-wsi; echo "linux-wsi-based=$?"
git -C "$W" merge-base --is-ancestor petafab imgui-backend; echo "imgui-backend-based=$?"
git -C "$W" rev-list --reverse --no-merges pre-petafab/presentation-imgui --not pre-petafab/linux-wsi pre-petafab/imgui-backend
git -C "$W" merge-tree --write-tree linux-wsi imgui-backend; echo "merge-tree=$?"
for r in linux-wsi imgui-backend petafab c835c44; do git -C "$W" merge-base --is-ancestor "$r" presentation-imgui; echo "$r=$?"; done
git -C "$W" rev-list --count --merges petafab..presentation-imgui
git -C "$W" ls-tree presentation-imgui examples/NoGraphicsAPI_slang.cmake | wc -l
git -C "$W" grep -n 'NoGraphicsAPI_slang\.cmake' presentation-imgui | wc -l
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
```

Expected, in order:

- no status line, then `presentation-imgui`
- `018156b367f66a6b3662c07a49f04a2b986bb7c8` twice, `bfdbad3d86f4e933e35f69b678be61caebb11c5b`, `68d6baf0248312118e4d44e05fabf8a38b149710` and `0e1ef38dc43bfed5015d9828d85096121b128630`
- `linux-wsi-based=0` and `imgui-backend-based=0`
- the 4 own commits, oldest first: `a15f330f0f3a324f93575d0e07a5339cb74f2296`, `1e8b1f7a3ef974f12b68a77b64bfa0fef3d8fa91`, `81f9ebd2eb4af97dbfa837e2e5531580bf08dc8c` and `e1a4ca30a61aeb263e9f54b277d2795ed1e84761`
- `f74cff744a683926740af74286c6829b4ba3b792` and `merge-tree=0`
- the RED values of the old branch: `linux-wsi=1`, `imgui-backend=1`, `petafab=1` and `c835c44=0`
- `6` merges since `petafab`, then `1` for the old Slang file, then `4` lines that name `NoGraphicsAPI_slang.cmake`
- the `B=` line, then `b916186e66aa3c02b72c6ca17455516512ed8049`

Any other sha, a status line, or `merge-tree=1`: stop and report. A parent moved after the steps were measured (Task 4 is in review), and the trees of steps 4 and 5 no longer apply.

- [ ] **Step 2: Move the branch to the replayed `linux-wsi`**

The tag `pre-petafab/presentation-imgui` keeps the old tip (Task 1).

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
git -C "$W" switch -C presentation-imgui linux-wsi
git -C "$W" rev-parse HEAD pre-petafab/presentation-imgui
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" status --porcelain
```

Expected: git reports that it switched to and reset the branch `presentation-imgui`. Then `bfdbad3d86f4e933e35f69b678be61caebb11c5b` and `018156b367f66a6b3662c07a49f04a2b986bb7c8`, then `presentation-imgui`, and no status line.

- [ ] **Step 3: Write the merge message**

```bash
B=${B:?set B to the path that step 1 printed}
cat > "$B/msg-merge.txt" <<'EOF'
merge: imgui-backend into presentation-imgui (nga-col.43.12)

Recreate presentation-imgui on petafab. The replayed linux-wsi is the
first parent and the replayed imgui-backend the second, as in the first
merge 910f4a4 of pre-petafab/presentation-imgui. The old branch merged
imgui-backend five times and linux-wsi once. This one merge of the two
replayed topics replaces those six merges.

Both topics edit README.md, include/NoGraphicsAPI/NoGraphicsAPI.hpp and
tests/CMakeLists.txt, in places apart from each other, so the merge has
no conflict and rerere replays no resolution. examples/CMakeLists.txt of
imgui-backend includes cmake/NoGraphicsAPI_slang_flags.cmake, so the
SDL3 example of the own commits builds under the fork flag file.
EOF
echo written
```

Expected: `written`. Then add the attribution lines that your session carries to the end of `$B/msg-merge.txt` with the Edit tool, as its last paragraph after one empty line (Global Constraints, commit messages).

- [ ] **Step 4: Merge `imgui-backend` with `--no-ff`**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
B=${B:?set B to the path that step 1 printed}
cd "$W"
git merge --no-ff -F "$B/msg-merge.txt" imgui-backend > "$B/merge.log" 2>&1; echo "merge=$?"
grep -cE 'CONFLICT|previous resolution' "$B/merge.log"
grep -E '^Merge made by' "$B/merge.log"
git rerere status
git rev-parse HEAD^{tree}
git log -1 --format='%P%n%s'
git status --porcelain
```

Expected: `merge=0`, `0`, `Merge made by the 'ort' strategy.`, nothing from `git rerere status`, the tree `f74cff744a683926740af74286c6829b4ba3b792` that step 1 measured, the parents `bfdbad3d86f4e933e35f69b678be61caebb11c5b 68d6baf0248312118e4d44e05fabf8a38b149710`, the subject `merge: imgui-backend into presentation-imgui (nga-col.43.12)`, and no status line. No file was resolved, by hand or by rerere, so the rerere check of the Global Constraints has no file to compare.

If `merge=1`, run `git diff --name-only --diff-filter=U` and `cat "$B/merge.log"`, then `git merge --abort`, then stop and report both outputs: step 1 measured no conflict.

- [ ] **Step 5: Replay the 4 own commits**

`git cherry-pick` keeps the author, the author date and the message of each commit.

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
B=${B:?set B to the path that step 1 printed}
cd "$W"
git cherry-pick a15f330f0f3a324f93575d0e07a5339cb74f2296 1e8b1f7a3ef974f12b68a77b64bfa0fef3d8fa91 \
    81f9ebd2eb4af97dbfa837e2e5531580bf08dc8c e1a4ca30a61aeb263e9f54b277d2795ed1e84761 > "$B/cherry-pick.log" 2>&1; echo "cherry-pick=$?"
grep -cE 'CONFLICT|previous resolution' "$B/cherry-pick.log"
git status --porcelain
git rerere status
git rev-parse HEAD^{tree}
git log --format='%ad %s' --date=iso-strict -4
```

Expected: `cherry-pick=0`, `0`, no status line, nothing from `git rerere status`, the tree `6f7fe5bc121d956d357753536984c8bfa805aaeb`, then these 4 lines:

```
2026-10-28T16:54:06+02:00 refactor(imgui): place the example subdirectory away from lines that other topics edit (nga-col.16)
2026-10-28T16:29:59+02:00 refactor(imgui): create the example frame resources in loops (nga-col.16)
2026-10-28T16:23:53+02:00 fix(imgui): recreate the example swapchain after a window resize (nga-col.16)
2026-10-28T16:18:10+02:00 feat(imgui): show the ImGui demo window in an SDL3 example (nga-col.16)
```

If `cherry-pick=1`, run `cat "$B/cherry-pick.log"` and `git diff --name-only --diff-filter=U`, then `git cherry-pick --abort`, then stop and report both outputs: the trial replayed all 4 with no conflict.

- [ ] **Step 6: Compare the replayed commits with the old ones**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
B=${B:?set B to the path that step 1 printed}
cd "$W"
python3 - <<'EOF' | tee "$B/pairs.txt"
import subprocess


def run(*args, stdin=None):
    return subprocess.run(args, check=True, capture_output=True, text=True, input=stdin).stdout


old = run("git", "rev-list", "--reverse", "--no-merges", "pre-petafab/presentation-imgui", "--not", "pre-petafab/linux-wsi", "pre-petafab/imgui-backend").split()
new = run("git", "rev-list", "--reverse", "--no-merges", "presentation-imgui", "--not", "linux-wsi", "imgui-backend").split()
assert len(old) == len(new) == 4, (old, new)
meta = "--format=%an <%ae>%n%ad%n%B"
for o, n in zip(old, new):
    patch_old = run("git", "patch-id", "--stable", stdin=run("git", "show", o)).split()[0]
    patch_new = run("git", "patch-id", "--stable", stdin=run("git", "show", n)).split()[0]
    meta_old = run("git", "log", "-1", "--date=raw", meta, o)
    meta_new = run("git", "log", "-1", "--date=raw", meta, n)
    print(o[:7], "->", n[:7], "patch", "same" if patch_old == patch_new else "differs",
          "author-and-message", "same" if meta_old == meta_new else "differs")
EOF
```

Expected: 4 lines, `a15f330 -> <new>`, `1e8b1f7 -> <new>`, `81f9ebd -> <new>` and `e1a4ca3 -> <new>`, each ending `patch same author-and-message same`. Any `differs`: stop and report the line.

- [ ] **Step 7: Build and run the ImGui and startup tests in a Debug build**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
B=${B:?set B to the path that step 1 printed}
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
    -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_imgui_backend test_startup_failures > "$B/dbg.build" 2>&1; echo build=$?
timeout -k 5 540 ctest --test-dir "$B/dbg" -R '^test_(imgui_|startup_failures)' --timeout 120 --output-on-failure > "$B/dbg.ctest" 2>&1; echo ctest=$?
grep -E 'tests passed|\*\*\*' "$B/dbg.ctest"
grep -E '^FAIL:' "$B/dbg.ctest" | cut -d'[' -f1
```

Expected: `cfg=ok`, `build=0`, `ctest=8`, then three lines: `test_startup_failures` ends `***Failed`, `test_imgui_spirv_embedded` ends `***Skipped` (its header records another slangc version), and `94% tests passed, 1 tests failed out of 18`. Then exactly the 2 inherited lines of bug nga-col.45, each with one trailing space:

```
FAIL: available and optional extensions are omitted from the diagnostic 
FAIL: all missing required extensions are listed 
```

With only these 2 `FAIL:` lines the criterion passes (Global Constraints, "Inherited failure"). `test_startup_failures_present`, `test_startup_failures_validation_forwarding` and the 13 `test_imgui_backend_*` cases pass. No petafab build of this branch existed before step 4, so this run has no earlier value: steps 1 and 9 carry the RED values. Any other `FAIL:` line, another `***` line, or another count: stop and report.

- [ ] **Step 8: Build the target `example_imgui`**

```bash
W=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/presentation-imgui
B=${B:?set B to the path that step 1 printed}
cmake -S "$W" -B "$B/ex" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON \
    -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src > "$B/ex.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/ex" --target example_imgui > "$B/ex.build" 2>&1; echo build=$?
grep -E '(warning|error):' "$B/ex.build"
test -x "$B/ex/examples/imgui/example_imgui" && echo exe=ok
```

Expected: `cfg=ok`, `build=0`, one warning line, `<W>/src/NoGraphicsAPI.cpp:1796:28: warning: implicit conversion changes signedness: 'int' to 'VkQueueFlags' (aka 'unsigned int') [-Wsign-conversion]`, then `exe=ok`. The warning is on an upstream line of `9b4e419` and is not this task's to fix. A warning or error line in a file under `examples/imgui/` or `utility/`: stop and report it. When the configure fails on `find_package(SDL3 REQUIRED CONFIG)`, stop and report: the examples build needs SDL3 with its CMake config package.

- [ ] **Step 9: Check the acceptance criteria**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
for r in linux-wsi imgui-backend pre-petafab/linux-wsi pre-petafab/imgui-backend c835c44 petafab; do git merge-base --is-ancestor "$r" presentation-imgui; echo "$r=$?"; done
git rev-list --count petafab..presentation-imgui
git rev-list --count --merges petafab..presentation-imgui
git rev-list --count --no-merges presentation-imgui --not linux-wsi imgui-backend
git ls-tree presentation-imgui examples/NoGraphicsAPI_slang.cmake | wc -l
git grep -n 'NoGraphicsAPI_slang_flags\.cmake' presentation-imgui -- examples/CMakeLists.txt
git grep -n 'NoGraphicsAPI_slang\.cmake' presentation-imgui | wc -l
git diff --name-only imgui-backend presentation-imgui
git -C .worktrees/presentation-imgui rerere status
git -C .worktrees/presentation-imgui status --porcelain
```

Expected, with the value of step 1 before each arrow where it differs:

- `linux-wsi=1` -> `linux-wsi=0` and `imgui-backend=1` -> `imgui-backend=0`: both replayed parents are ancestors
- `pre-petafab/linux-wsi=1` and `pre-petafab/imgui-backend=1`: neither old tag is an ancestor. The old branch did not hold either tip either, so `c835c44=0` -> `c835c44=1` is the line that tells the old base from the new one: `c835c44` is a commit of the pre-petafab `linux-wsi`, and the old branch started there
- `petafab=1` -> `petafab=0`
- `43` -> `48`: the 12 commits of `linux-wsi`, the 31 of `imgui-backend`, the merge of step 4 and the 4 commits of step 5
- `6` -> `1` merges since `petafab`
- `37` -> `4`: the own commits. Before, the old branch holds the pre-petafab commits of both parents
- `1` -> `0`
- one line, `presentation-imgui:examples/CMakeLists.txt:1:include(${PROJECT_SOURCE_DIR}/cmake/NoGraphicsAPI_slang_flags.cmake)`
- `4` -> `0`
- these 10 files, the topic diff of `linux-wsi` and the 3 files of the own commits:

```
README.md
docs/building.md
docs/vulkan-support.md
examples/CMakeLists.txt
examples/imgui/CMakeLists.txt
examples/imgui/imgui_example.cpp
include/NoGraphicsAPI/NoGraphicsAPI.hpp
src/NoGraphicsAPI.cpp
tests/CMakeLists.txt
tests/startup_failures_test.cpp
```

- nothing from `git rerere status`, and no status line.

Any other value: stop and report.

- [ ] **Step 10: Record and clean up**

```bash
B=${B:?set B to the path that step 1 printed}
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
{
    echo "Recreation of presentation-imgui on petafab $(git rev-parse --short petafab): first parent linux-wsi $(git rev-parse --short linux-wsi), then one --no-ff merge of imgui-backend $(git rev-parse --short imgui-backend)."
    echo "The merge had no conflict, and rerere replayed no resolution: no file to check against the old joint 910f4a4."
    echo "The 6 old merges 910f4a4, 29e7f34, 7ac760e, 6f131e4, 79665f4 and 018156b are replaced by this one merge."
    echo "Own commits: 4 replayed with git cherry-pick and no conflict, none dropped. Old -> new (patch id, author, author date and message compared):"
    cat "$B/pairs.txt"
    echo "Debug, NOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON, ctest -R '^test_(imgui_|startup_failures)': $(grep -E 'tests passed' "$B/dbg.ctest"). test_startup_failures fails only the 2 inherited checks of nga-col.45; test_imgui_spirv_embedded skipped."
    echo "Examples build: example_imgui compiled. One warning, -Wsign-conversion in src/NoGraphicsAPI.cpp, on an upstream line of 9b4e419."
    echo "examples/CMakeLists.txt includes cmake/NoGraphicsAPI_slang_flags.cmake (from imgui-backend); examples/NoGraphicsAPI_slang.cmake is absent."
    echo "New tip: $(git rev-parse presentation-imgui)"
} > "$B/notes.txt"
cat "$B/notes.txt"
bd note nga-col.43.12 --file "$B/notes.txt"
tmp-rm "$B"
```

Expected: the notes text, with the 4 lines of step 6, then `bd note` confirms the update. No commit: steps 4 and 5 wrote the commits.

---

### Task 13: Rebuild `integration` on `petafab`, update `CLAUDE.md`, run the gate

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** `integration` is `petafab` plus `--no-ff` merges of the replayed topics in the sync order (a topic that came out empty in its task gets no merge), plus the `CLAUDE.md` commits, and `CLAUDE.md` names `petafab` as the base of the queue. The gate passes.

**Acceptance criteria:**
- The first parent chain of `integration` starts at `petafab`. `git log --reverse --first-parent --oneline petafab..integration` lists merges in this order: `upstream-test-fixes`, `device-lost`, `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`, `calibrated-timestamps`, `imgui-backend`, `presentation-device-lost`, `presentation-pr/16`, `presentation-imgui`, then the `CLAUDE.md` commits. A topic whose branch equals `petafab` (its task notes say so) is left out of the merges.
- `CLAUDE.md` is carried over in one commit with its content at `pins/integration-<sha>`, and the edits of this plan come in a later commit.
- `git rerere status` printed nothing after each merge, and each file that rerere resolved passed the rerere check of the Global Constraints. A merge conflict was resolved on its topic, and the merge was repeated.
- The message of each topic merge lists each commit that the replay of that topic dropped, with its reason, from the bd notes of the topic's task. For a topic that came out empty, the `CLAUDE.md` commit message lists its drops, and its row in the `CLAUDE.md` table says that `petafab` covers it.
- `CLAUDE.md` has a row for `petafab` ("Mirror of `upstream/petafab`. Base of the queue. Fast-forward only. No fork commits."), each "onto `main`" of the table and the rules reads "onto `petafab`", a new topic starts from `petafab`, the branch check reads `git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'`, and the sync step 1 fast-forwards both `main` and `petafab` and stops on a non-fast-forward of `petafab`. Step 3 replays onto `petafab`, and step 4 replaces `integration` with `petafab`. The sync section says that the base can move back to `main` once `upstream/main` contains the `petafab` tip. The gate section names `petafab` wherever it names the base. The table has a row for `upstream-test-fixes` ("Fixes of upstream tests that fail on `petafab` (nga-col.45)", on a sync: replay its commits onto `petafab`, drop a commit that upstream has fixed), and the sync order of step 3 starts with it.
- The branch check prints nothing.
- `git diff petafab integration` declares no `storage_input_output16` field and holds no `examples/NoGraphicsAPI_slang.cmake`.
- The gate of `CLAUDE.md` passes: `suite=0`, `release=0`, and the only `FAILED:` line names `example_window_win32.cpp.o`. If the examples step fails in another file, that is a gate failure: fix it on its topic, or record the new exception in `CLAUDE.md` with its reason and ask the owner.
- `git status --porcelain` in the main checkout prints nothing at the end.

**Files:**
- Modify: `CLAUDE.md` (removed by `git switch -C integration petafab`, carried over in step 18, edited in step 19)
- Modify: `tests/CMakeLists.txt` (conflicts in the merges of `linux-wsi` and `presentation-device-lost`)
- Modify: `tests/startup_failures_test.cpp` (conflicts in the merges of `linux-wsi`, `presentation-device-lost` and `presentation-pr/16`)

**Interfaces:**
- Consumes: branch `petafab` and tag `pins/integration-<sha>` (Task 1 Produces). The 11 replayed topic branches (Tasks 2 to 12 Produce). Branch `upstream-test-fixes` (Task 14 and Task 15 Produce).
- Produces: branch `integration` based on `petafab`, ready for the owner's push decision.

**Assumptions:**
- A1: the main checkout is clean (source: Task 1 step 1).
- A2: `CLAUDE.md` exists on no topic and not on `petafab` (source: `git cat-file -e <branch>:CLAUDE.md`, 2026-11-30).
- A3: `git reset --hard` is denied on this host. `git switch -C integration petafab` in the main checkout moves the branch.
- A4: the topic tips that the steps were measured against, each a descendant of `petafab`: `upstream-test-fixes` `cf3b931`, `device-lost` `06209e8`, `linux-wsi` `bfdbad3`, `pr/16-fixes` `30a7a19`, `clang-warnings` `fcf16d1`, `debug-utils` `8586788`, `surface-formats` `347f981`, `calibrated-timestamps` `b4a2007`, `imgui-backend` `68d6baf`, `presentation-device-lost` `ce23312`, `presentation-pr/16` `12ce343`, `presentation-imgui` `fc31545`. Step 1 holds the full shas and stops on any other tip (source: `git rev-parse`, task specifier, 2026-12-01).
- A5: no replay dropped a commit. The bd notes of nga-col.43.2 to .12 each say "Dropped: none" or "none dropped". nga-col.43.14 and .15 made the new topic `upstream-test-fixes`, which had nothing to drop. No topic equals `petafab`, so all 12 merge (source: `bd show nga-col.43.<N>`, `git rev-list --count petafab..<topic>`, 2026-12-01).
- A6: the merge chain, measured with `git merge-tree --write-tree` over the queue, then repeated with real merges in a throwaway clone that had a copy of this clone's `rr-cache` and `rerere.enabled`: 9 merges are clean. 3 conflict, each only in `tests/CMakeLists.txt` and/or `tests/startup_failures_test.cpp`. (a) `linux-wsi` conflicts with `device-lost`, as in the old merge `93eef27`. rerere replays the resolution that Task 10 recorded for `2bcf31e`, and the result equals `git merge-tree --write-tree HEAD 2bcf31e`. (b) `presentation-device-lost` conflicts in 4 blocks of the test file and 1 of `tests/CMakeLists.txt`: integration and the topic have the two merge bases `linux-wsi` and `device-lost`, whose virtual base holds their conflict. Each block is a place that the own commits of the topic change on top of `2bcf31e`. rerere holds no resolution. The topic side in each block equals the merge with `--merge-base=2bcf31e`. (c) `presentation-pr/16` conflicts in 1 block at the start of `main()` of the test file, the joint of `ffe55ac` (nga-col.33), and rerere replays that resolution. The end of `present_case` merges with no conflict and equals that of `pins/integration-34b2be9` (source: task specifier, trial, 2026-12-01).
- A7: the third acceptance criterion says that a conflict was resolved on its topic and the merge repeated. Absorbed reading: conflict (a) is resolved on the topic `presentation-device-lost` (merge `2bcf31e`), and the merge into integration takes those files. Conflict (b) is resolved by the topic's own side. Conflict (c) is a joint that no topic holds, and `CLAUDE.md` "Upstream sync" step 4 carries it through rerere and the merge message of `ffe55ac`. The Global Constraint on rerere and the same criterion's rerere check expect such resolutions. Step 7, step 11 and step 14 compare each resolution with its source before the commit (source: task specifier, 2026-12-01).
- A8: the gate of `CLAUDE.md`, run on the trial tree of step 16: `suite=0` with `100% tests passed, 0 tests failed out of 89` (only `test_imgui_spirv_embedded` skips), `release=0` with `100% tests passed, 0 tests failed out of 15`, and one `FAILED:` line, for `example_window_win32.cpp.o`. `example_imgui` links. SDL3 3.4.18 and `/tmp/imgui-ref/src` at `b916186` are present (source: task specifier, trial, 2026-12-01).
- A9: host hooks. `open-merge-guard` passes a merge commit whose first line equals the first line of `MERGE_MSG`, which `git merge -F` writes. `git commit --no-edit` after a conflict keeps the `# Conflicts:` lines of `MERGE_MSG` in the message (seen in `65cf2ad`), so the steps commit with `--cleanup=strip`. `merge-subject-guard` checks only the default branch `main`. `git switch -C integration petafab` keeps the tracking of `origin/integration` (source: the docstrings of both guards, trial, 2026-12-01).

Every step runs in the main checkout `/home/hoho/katsepolygon/forks/NoGraphicsAPI`. Each bash block starts with `cd` to it. Each bash block after step 1 that uses `B` sets it to the path that step 1 printed: the line `B=${B:?...}` stops the step when `B` is empty. Give each step that builds or runs tests a 600000 ms timeout. No `git push`, no `git reset --hard`, no `git stash`, no `--no-verify`. When a step says "stop", report its output and leave the open merge, if any, for the owner after `git merge --abort`.

- [ ] **Step 1: Check the checkout, the measured tips and the tools, and make the scratch directory**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git status --porcelain
git rev-parse --abbrev-ref HEAD
test -e "$(git rev-parse --git-path MERGE_HEAD)" && echo "merge open" || echo "no merge open"
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
cat > "$B/tips.expected" <<'EOF'
integration 34b2be944598950a25e13cbbe5f8a73eec27c111
pins/integration-34b2be9 34b2be944598950a25e13cbbe5f8a73eec27c111
petafab 0e1ef38dc43bfed5015d9828d85096121b128630
upstream-test-fixes cf3b9315019faaf716063c5f2b435e58d6d827aa
device-lost 06209e89ae207f1573bcd6af04b3e4134661b877
linux-wsi bfdbad3d86f4e933e35f69b678be61caebb11c5b
pr/16-fixes 30a7a196764ce8dcd0c90bd781a759b50a068c8a
clang-warnings fcf16d1e1748956cd5518789cd76d68aebc4c4d5
debug-utils 858678892ce21ed98708bd1dd4d6bc2b9187e90f
surface-formats 347f9818051afdc9eaa35955598c218c8e8b2101
calibrated-timestamps b4a2007e14f2f26aaad634cb24cec1a5a9afc2d0
imgui-backend 68d6baf0248312118e4d44e05fabf8a38b149710
presentation-device-lost ce233128315770b5ab5e2a8518507d14904e9216
presentation-pr/16 12ce343a82263f18f7264ce0b2ebb206052c2796
presentation-imgui fc315451f36a6c8ed21f6880e165a3c5625de8ab
EOF
while read -r r want; do echo "$r $(git rev-parse "$r^{commit}")"; done < "$B/tips.expected" | diff "$B/tips.expected" - && echo "tips ok"
sed -n '4,15p' "$B/tips.expected" | while read -r t want; do git merge-base --is-ancestor petafab "$t" || echo "NOT BASED: $t"; done
sed -n '3,15p' "$B/tips.expected" | while read -r t want; do git cat-file -e "$t:CLAUDE.md" 2>/dev/null && echo "HAS CLAUDE.md: $t"; done
git log -1 --format='%P' 2bcf31eee60469f5951ee9918a7a81bab030728f
git merge-base --is-ancestor 2bcf31eee60469f5951ee9918a7a81bab030728f presentation-device-lost; echo "pdl-has-2bcf31e=$?"
git rev-parse pins/integration-34b2be9:CLAUDE.md
git hash-object CLAUDE.md
git merge-base --is-ancestor petafab integration; echo "based=$?"
git config --get rerere.enabled
git rerere status
test -x .git/hooks/pre-commit && echo "pre-commit hook ok"
test -x "$HOME/.local/bin/open-merge-guard" && echo "open-merge-guard ok"
test -d /tmp/imgui-ref/src || git clone -q --depth 1 --branch v1.93.0-docking https://github.com/ocornut/imgui.git /tmp/imgui-ref/src
git -C /tmp/imgui-ref/src rev-parse HEAD
test -f /usr/lib64/cmake/SDL3/SDL3Config.cmake && echo "sdl3 ok"
grep -c '"file":' compile_commands.json
```

Expected, in order: no status line, `integration`, `no merge open`, the `B=` line, `tips ok`, no `NOT BASED:` line, no `HAS CLAUDE.md:` line, `bfdbad3d86f4e933e35f69b678be61caebb11c5b 06209e89ae207f1573bcd6af04b3e4134661b877`, `pdl-has-2bcf31e=0`, `546eb901e5cfc4783e0636886e5cefb989056f20` twice, `based=1` (the RED value of the first acceptance criterion: the old `integration` is not built on `petafab`), `true`, nothing from `git rerere status`, `pre-commit hook ok`, `open-merge-guard ok`, `b916186e66aa3c02b72c6ca17455516512ed8049`, `sdl3 ok`, and `50`.

A status line, an open merge, or a `diff` line before `tips ok`: stop and report. A tip that differs from `tips.expected` moved after these steps were measured, so the trees of steps 5 to 16 no longer apply: the task goes back to a specifier.

- [ ] **Step 2: Write the 14 commit messages**

The messages go into `$B` before any ref moves, so a stop here leaves `integration` unchanged.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
cat > "$B/msg-01" <<'EOF'
merge: upstream-test-fixes into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). upstream-test-fixes is a
new topic from petafab 0e1ef38: 8807a01 gives the stub extensions of
test_startup_failures specVersion 1 (nga-col.45, nga-col.43.14), and
cf3b931 keeps test_shader_install off the linker dependency file of
CMake (nga-col.46, nga-col.43.15). It was not replayed, so it dropped no
commit.
EOF
cat > "$B/msg-02" <<'EOF'
merge: device-lost into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). device-lost was replayed
onto petafab in nga-col.43.3. Dropped commits: none (bd notes of
nga-col.43.3). Adapted, not dropped: 715bbbd keeps petafab's fence
argument of vkQueueSubmit2 and reports its result through require_vk.
EOF
cat > "$B/msg-03" <<'EOF'
merge: linux-wsi into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). linux-wsi was replayed
onto petafab in nga-col.43.4. Dropped commits: none (bd notes of
nga-col.43.4). Left out in its conflict resolutions, no commit dropped:
the surface maintenance requirement, which petafab 2075d4a made
optional, and the TEST_CREATE(vkCreateDevice) lines, because petafab
8a6e30a defines test_vkCreateDevice.

Conflict with device-lost in tests/CMakeLists.txt and
tests/startup_failures_test.cpp. The topic presentation-device-lost
holds the resolution in its merge 2bcf31e (nga-col.43.10), as the old
joint 0f7bbcd and the old integration merge 93eef27 did: the device-lost
foreach before the Linux present and validation-forwarding entries, the
linux-wsi cases before the device-lost cases, and the shared
"unsupported device" check inside each case. Both files equal those of
a merge of 2bcf31e into integration.
EOF
cat > "$B/msg-04" <<'EOF'
merge: pr/16-fixes into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). pr/16-fixes was replayed
onto petafab in nga-col.43.5. Dropped commits: none (bd notes of
nga-col.43.5). Adapted, not dropped: 967853d reads petafab's
swapchain_maintenance in place of the EXT flag. petafab keeps
DeviceCaps::storage_input_output16 (owner decision, 2026-12-01), and the
topic declares no such field.
EOF
cat > "$B/msg-05" <<'EOF'
merge: clang-warnings into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). clang-warnings was
replayed onto petafab in nga-col.43.2 with no conflict. Dropped commits:
none (bd notes of nga-col.43.2).
EOF
cat > "$B/msg-06" <<'EOF'
merge: debug-utils into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). debug-utils was replayed
onto petafab in nga-col.43.6. Dropped commits: none (bd notes of
nga-col.43.6). The Metal stubs of 8c1d2b2 and c629a88 applied unchanged
and were not compiled.
EOF
cat > "$B/msg-07" <<'EOF'
merge: surface-formats into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). surface-formats was
replayed onto petafab in nga-col.43.7. Dropped commits: none (bd notes
of nga-col.43.7).
EOF
cat > "$B/msg-08" <<'EOF'
merge: calibrated-timestamps into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). calibrated-timestamps
was replayed onto petafab in nga-col.43.8. Dropped commits: none (bd
notes of nga-col.43.8). The Metal definition of calibrate_timestamps
applied unchanged and was not compiled.
EOF
cat > "$B/msg-09" <<'EOF'
merge: imgui-backend into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). imgui-backend was
replayed onto petafab in nga-col.43.9. Dropped commits: none (bd notes
of nga-col.43.9). Added in the replay: c9af529 reads the Slang flags
from cmake/NoGraphicsAPI_slang_flags.cmake, 3fa5789 allocates each root
with BumpAllocator::allocate_root, and 68d6baf corrects two doc points
(nga-col.47). examples/NoGraphicsAPI_slang.cmake stays deleted.
EOF
cat > "$B/msg-10" <<'EOF'
merge: presentation-device-lost into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). presentation-device-lost
was recreated in nga-col.43.10: the merge 2bcf31e of device-lost into
linux-wsi, the own commits 89358e0 and c8f0ce8 replayed as 4097c8a and
ad10ced, and the fix ce23312. Dropped commits: none (bd notes of
nga-col.43.10).

Conflict in tests/CMakeLists.txt and tests/startup_failures_test.cpp.
integration and the topic have two merge bases, linux-wsi and
device-lost, and their virtual base holds the conflict of those two
topics. Each conflicted place is one that the own commits change on top
of 2bcf31e, so the resolution takes the side of the topic: both files
equal a merge with 2bcf31e as its base, and the merge adds the lines of
2bcf31e..ce23312.
EOF
cat > "$B/msg-11" <<'EOF'
merge: presentation-pr/16 into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). presentation-pr/16 was
recreated in nga-col.43.11. Dropped commits: none (bd notes of
nga-col.43.11).

Conflict at the start of main() in tests/startup_failures_test.cpp, the
joint of pr/16-fixes and device-lost that no single topic holds
(nga-col.33). As in ffe55ac, the resolution keeps both entries and
passes nullptr (every surface) to present_case in each: the --present
entry of presentation-device-lost and the
--present-ext-swapchain-maintenance1 entry of presentation-pr/16. The
end of present_case merged with no conflict and equals that of
pins/integration-34b2be9.
EOF
cat > "$B/msg-12" <<'EOF'
merge: presentation-imgui into integration (nga-col.43.13)

Rebuild of integration on petafab (nga-col.43). presentation-imgui was
recreated in nga-col.43.12 from one merge of imgui-backend into
linux-wsi and its 4 own commits. The fix fc31545 gives the example's
BumpAllocator the root_alignment of the device. Dropped commits: none
(bd notes of nga-col.43.12).
EOF
cat > "$B/msg-claude-1" <<'EOF'
docs: carry CLAUDE.md over from pins/integration-34b2be9 (nga-col.43.13)

petafab holds no CLAUDE.md. This commit carries the file of the old
integration unchanged, so that the next commit shows the edits of the
petafab base alone.
EOF
cat > "$B/msg-claude-2" <<'EOF'
docs: base the queue on petafab, add the upstream-test-fixes topic (nga-col.43.13)

The patch queue and integration now rest on petafab, a fast-forward
mirror of upstream/petafab (nga-col.43). The table gains the rows of
petafab and upstream-test-fixes, and each topic replays onto petafab.
The branch check, the adaptation rule and a new topic name petafab as
the base. Sync step 1 fast-forwards main and petafab and stops when
petafab does not fast-forward. Step 3 replays onto petafab, starting
with upstream-test-fixes. Step 4 replaces integration with petafab and
names the joints that rerere replays. A closing paragraph says when the
base can move back to main.

No topic came out empty, and no replay dropped a commit.
EOF
ls "$B" | grep -c '^msg-'
```

Expected: `14`. Before: `0`, the directory is new.

- [ ] **Step 3: Add the attribution lines to each message**

Write the attribution lines that your session carries, and nothing else, to the file `$B/attribution` with the Write tool (Global Constraints, commit messages). Then run:

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
test -s "$B/attribution" || echo "MISSING: $B/attribution"
for f in "$B"/msg-*; do printf '\n' >> "$f"; cat "$B/attribution" >> "$f"; done
grep -L -F -f <(head -1 "$B/attribution") "$B"/msg-* | wc -l
grep -c '^#' "$B"/msg-* | grep -vc ':0$'
```

Expected: no `MISSING:` line, then `0` (every message holds the first attribution line; before the loop the count is `14`), then `0`: no message line starts with `#`, so `--cleanup=strip` in steps 8, 12 and 15 removes only the `# Conflicts:` lines that git adds.

- [ ] **Step 4: Move `integration` to `petafab`**

The tag `pins/integration-34b2be9` keeps the old tip (Task 1). `petafab` holds no `CLAUDE.md`, so the switch removes the file from the working tree. Steps 18 and 19 bring it back.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git switch -C integration petafab
git rev-parse HEAD
git rev-parse --abbrev-ref HEAD integration@{upstream}
test -e CLAUDE.md && echo "CLAUDE.md present" || echo "CLAUDE.md absent"
git status --porcelain
```

Expected: git prints `Reset branch 'integration'` and a line that the branch and `origin/integration` have diverged. Then `0e1ef38dc43bfed5015d9828d85096121b128630`, `integration` and `origin/integration`, `CLAUDE.md absent`, and no status line.

- [ ] **Step 5: Merge `upstream-test-fixes` and `device-lost`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
while read -r n t want; do
    git merge --no-ff -F "$B/msg-$n" "$t" > "$B/merge-$n.log" 2>&1; rc=$?
    got=$(git rev-parse HEAD^{tree})
    echo "$n $t merge=$rc conflicts=$(grep -c CONFLICT "$B/merge-$n.log") rerere=[$(git rerere status | tr '\n' ' ')] tree-ok=$(test "$got" = "$want" && echo yes || echo "no $got")"
    if [ "$rc" != 0 ] || [ "$got" != "$want" ]; then echo "STOP at $t"; break; fi
done <<'EOF'
01 upstream-test-fixes f0bde9f3672f12da19a7fe78ad3696689ad5c0df
02 device-lost 6fc3b9e516410c7d93852d7edc1b2c5c72f73586
EOF
git status --porcelain
```

Expected, two lines and no status line:

```
01 upstream-test-fixes merge=0 conflicts=0 rerere=[] tree-ok=yes
02 device-lost merge=0 conflicts=0 rerere=[] tree-ok=yes
```

A `STOP at` line: when the merge stopped on a conflict (`merge=1`), run `git merge --abort`. Then stop and report `$B/merge-*.log`. The trees were measured with `git merge-tree --write-tree` chained over the tips of step 1.

- [ ] **Step 6: Start the merge of `linux-wsi`**

The merge stops on the conflict with `device-lost` that A6 (a) names. `-F` writes the subject as the first line of `MERGE_MSG`, so the commit-msg hook `open-merge-guard` accepts the commit of step 8.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
git merge --no-ff --no-commit -F "$B/msg-03" linux-wsi > "$B/merge-03.log" 2>&1; echo "merge=$?"
cat "$B/merge-03.log"
git status --porcelain | grep -v '^M  '
```

Expected: `merge=1`, then the log:

```
Auto-merging src/NoGraphicsAPI.cpp
Auto-merging tests/CMakeLists.txt
CONFLICT (content): Merge conflict in tests/CMakeLists.txt
Auto-merging tests/startup_failures_test.cpp
CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp
Resolved 'tests/CMakeLists.txt' using previous resolution.
Resolved 'tests/startup_failures_test.cpp' using previous resolution.
Automatic merge failed; fix conflicts and then commit the result.
```

Then exactly `UU tests/CMakeLists.txt` and `UU tests/startup_failures_test.cpp`. When the `rr-cache` lost the resolution of Task 10, git prints `Recorded preimage for '<file>'` in place of each `Resolved` line, and step 7 writes the files. Another conflicted file: run `git merge --abort`, then stop and report.

- [ ] **Step 7: Take the resolution of `2bcf31e` and check it**

The resolution is the one of the topic `presentation-device-lost`: its merge `2bcf31e` joins `linux-wsi` and `device-lost`. Merged into the current `HEAD`, it gives the two files with the `upstream-test-fixes` change. This is the rerere check of the Global Constraints: the files equal the topic's resolution, their added and removed lines against `petafab` are those of the three merged topics, and the old integration merge `93eef27` names the same resolution.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
RT=$(git merge-tree --write-tree HEAD 2bcf31eee60469f5951ee9918a7a81bab030728f); echo "mt=$? RT=$RT"
for f in tests/CMakeLists.txt tests/startup_failures_test.cpp; do
    if [ "$(git hash-object "$f")" = "$(git rev-parse "$RT:$f")" ]; then echo "$f: rerere replayed the resolution of 2bcf31e"
    else git show "$RT:$f" > "$f"; echo "$f: written from the merge of 2bcf31e"; fi
done
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' tests/CMakeLists.txt tests/startup_failures_test.cpp
git add tests/CMakeLists.txt tests/startup_failures_test.cpp
git write-tree
pm() { git diff "$@" | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) '; }
for f in src/NoGraphicsAPI.cpp tests/CMakeLists.txt tests/startup_failures_test.cpp; do
    diff <( (pm petafab linux-wsi -- "$f"; pm petafab device-lost -- "$f"; pm petafab upstream-test-fixes -- "$f") | sort) <(pm --cached petafab -- "$f" | sort) | grep -E '^[<>]' > "$B/check03-${f##*/}.txt"
    echo "$f: $(wc -l < "$B/check03-${f##*/}.txt")"
done
cat "$B/check03-startup_failures_test.cpp.txt"
git log -1 --format=%B 93eef27 | sed -n 3p
"$HOME/.local/bin/open-merge-guard" --check-staged /home/hoho/katsepolygon/forks/NoGraphicsAPI; echo "guard=$?"
```

Expected: `mt=0 RT=0314844718c5585711741728e6460931aad37634`. Then, for each file, `rerere replayed the resolution of 2bcf31e` (or `written from the merge of 2bcf31e` when step 6 printed `Recorded preimage`). Then `tests/CMakeLists.txt:0` and `tests/startup_failures_test.cpp:0`, then the tree `0314844718c5585711741728e6460931aad37634`. Then:

```
src/NoGraphicsAPI.cpp: 0
tests/CMakeLists.txt: 0
tests/startup_failures_test.cpp: 2
< -int main()
< +int main(int argc, char** argv)
```

Both `linux-wsi` and `device-lost` change `int main()` to `int main(int argc, char** argv)`, and the merge holds that change once. Then the line of `93eef27`: `tests/CMakeLists.txt and tests/startup_failures_test.cpp both gained startup cases. Kept the device-lost cases and the Linux present and validation-forwarding cases. The shared "unsupported device" check stays inside each case.`, then `guard=0` with no other output. Before the `git add`, the index holds the conflict stages of both files. Any other value: run `git merge --abort`, then stop and report `$B/check03-*.txt`.

- [ ] **Step 8: Commit the merge of `linux-wsi`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git commit --no-edit --cleanup=strip
git log -1 --format='%P%n%s'
git log -1 --format=%B | grep -c '^#'
git rerere status
git status --porcelain
```

Expected: `[integration <sha>] merge: linux-wsi into integration (nga-col.43.13)`, then the parents `<sha of step 5's second merge> bfdbad3d86f4e933e35f69b678be61caebb11c5b`, the subject `merge: linux-wsi into integration (nga-col.43.13)`, `0` (no `# Conflicts:` line in the message; a `git commit --no-edit` without `--cleanup=strip` keeps 3 such lines), nothing from `git rerere status`, and no status line. If the hook prints `open-merge-guard: another session holds an open merge in this checkout.`, no commit was made: stop and report.

- [ ] **Step 9: Merge `pr/16-fixes` to `imgui-backend`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
while read -r n t want; do
    git merge --no-ff -F "$B/msg-$n" "$t" > "$B/merge-$n.log" 2>&1; rc=$?
    got=$(git rev-parse HEAD^{tree})
    echo "$n $t merge=$rc conflicts=$(grep -c CONFLICT "$B/merge-$n.log") rerere=[$(git rerere status | tr '\n' ' ')] tree-ok=$(test "$got" = "$want" && echo yes || echo "no $got")"
    if [ "$rc" != 0 ] || [ "$got" != "$want" ]; then echo "STOP at $t"; break; fi
done <<'EOF'
04 pr/16-fixes 8bd4b508772b181239c9ce1f08df18ded6c06967
05 clang-warnings 6963c3c9a7df8dbe70f34dd2e06e82f8e803ce65
06 debug-utils 7db3da45c1ba6f710858a0995f57fa4e8c44f9aa
07 surface-formats ce02d644f4dca57a19b8b194a9c03a435d422f2b
08 calibrated-timestamps aa82705163c84576c0f0e24130ad063f6451a282
09 imgui-backend 4fc59dea49712a6cc878c2dc8051e48731a7f045
EOF
git status --porcelain
```

Expected, six lines and no status line:

```
04 pr/16-fixes merge=0 conflicts=0 rerere=[] tree-ok=yes
05 clang-warnings merge=0 conflicts=0 rerere=[] tree-ok=yes
06 debug-utils merge=0 conflicts=0 rerere=[] tree-ok=yes
07 surface-formats merge=0 conflicts=0 rerere=[] tree-ok=yes
08 calibrated-timestamps merge=0 conflicts=0 rerere=[] tree-ok=yes
09 imgui-backend merge=0 conflicts=0 rerere=[] tree-ok=yes
```

A `STOP at` line: when `merge=1`, run `git merge --abort`. Then stop and report `$B/merge-*.log`.

- [ ] **Step 10: Start the merge of `presentation-device-lost`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
git merge --no-ff --no-commit -F "$B/msg-10" presentation-device-lost > "$B/merge-10.log" 2>&1; echo "merge=$?"
cat "$B/merge-10.log"
git status --porcelain | grep -v '^M  '
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' tests/CMakeLists.txt tests/startup_failures_test.cpp
```

Expected: `merge=1`, then the log:

```
Auto-merging tests/CMakeLists.txt
CONFLICT (content): Merge conflict in tests/CMakeLists.txt
Auto-merging tests/startup_failures_test.cpp
CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp
Recorded preimage for 'tests/CMakeLists.txt'
Recorded preimage for 'tests/startup_failures_test.cpp'
Automatic merge failed; fix conflicts and then commit the result.
```

Then `UU tests/CMakeLists.txt` and `UU tests/startup_failures_test.cpp`, then `tests/CMakeLists.txt:3` and `tests/startup_failures_test.cpp:12` (1 block and 4 blocks). If rerere prints `Resolved ... using previous resolution.`, the counts are `0`, and step 11 checks the replayed files. Another conflicted file: run `git merge --abort`, then stop and report.

- [ ] **Step 11: Take the side of the topic and check it**

A6 (b): the conflict comes from the virtual merge base of `linux-wsi` and `device-lost`. With the topic's own merge `2bcf31e` as the base, git merges the two sides with no conflict, and that result is the topic's side in each conflict block. The check compares the lines that the merge adds with the lines of the own commits `2bcf31e..ce23312`.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
RT=$(git merge-tree --write-tree --merge-base=2bcf31eee60469f5951ee9918a7a81bab030728f HEAD presentation-device-lost); echo "mt=$? RT=$RT"
for f in tests/CMakeLists.txt tests/startup_failures_test.cpp; do
    if [ "$(git hash-object "$f")" = "$(git rev-parse "$RT:$f")" ]; then echo "$f: rerere replayed the topic side"
    else git show "$RT:$f" > "$f"; echo "$f: written from the topic side"; fi
done
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' tests/CMakeLists.txt tests/startup_failures_test.cpp
git add tests/CMakeLists.txt tests/startup_failures_test.cpp
git write-tree
diff <(git diff 2bcf31eee60469f5951ee9918a7a81bab030728f presentation-device-lost | grep -E '^[-+]') <(git diff --cached HEAD | grep -E '^[-+]') > "$B/check10.txt" && echo "the merge adds the lines of 2bcf31e..ce23312"
"$HOME/.local/bin/open-merge-guard" --check-staged /home/hoho/katsepolygon/forks/NoGraphicsAPI; echo "guard=$?"
```

Expected: `mt=0 RT=654f00356cf7a74416f8fec3afddeb0536661825`, then `written from the topic side` for both files, then `tests/CMakeLists.txt:0` and `tests/startup_failures_test.cpp:0`, the tree `654f00356cf7a74416f8fec3afddeb0536661825`, `the merge adds the lines of 2bcf31e..ce23312`, and `guard=0` with no other output. Before the `git add`, the cached diff holds no line of the two files, and `diff` prints the lines of the own commits. Any other value: run `git merge --abort`, then stop and report `$B/check10.txt`.

- [ ] **Step 12: Commit the merge of `presentation-device-lost`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git commit --no-edit --cleanup=strip
git log -1 --format='%P%n%s'
git log -1 --format=%B | grep -c '^#'
git rerere status
git status --porcelain
```

Expected: `Recorded resolution for 'tests/CMakeLists.txt'.`, `Recorded resolution for 'tests/startup_failures_test.cpp'.` (rerere keeps the resolution for the next sync), `[integration <sha>] merge: presentation-device-lost into integration (nga-col.43.13)`, then the parents `<sha of step 9's last merge> ce233128315770b5ab5e2a8518507d14904e9216`, the subject, `0`, nothing from `git rerere status`, and no status line.

- [ ] **Step 13: Start the merge of `presentation-pr/16`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
git merge --no-ff --no-commit -F "$B/msg-11" presentation-pr/16 > "$B/merge-11.log" 2>&1; echo "merge=$?"
cat "$B/merge-11.log"
git status --porcelain | grep -v '^M  '
```

Expected: `merge=1`, then the log:

```
Auto-merging tests/CMakeLists.txt
Auto-merging tests/startup_failures_test.cpp
CONFLICT (content): Merge conflict in tests/startup_failures_test.cpp
Resolved 'tests/startup_failures_test.cpp' using previous resolution.
Automatic merge failed; fix conflicts and then commit the result.
```

Then exactly `UU tests/startup_failures_test.cpp`. `Recorded preimage for 'tests/startup_failures_test.cpp'` in place of the `Resolved` line means that the `rr-cache` lost the resolution of `ffe55ac`, and step 14 writes it. Another conflicted file: run `git merge --abort`, then stop and report.

- [ ] **Step 14: Resolve the `main()` joint as `ffe55ac` did, and check it**

The block is the start of `main()`. `HEAD` holds `present_case(nullptr)` of `presentation-device-lost`, and `presentation-pr/16` holds `present_case()` with its `--present-ext-swapchain-maintenance1` entry. The resolution keeps the pr/16 entry and passes `nullptr` in both calls, as the message of `ffe55ac` says. The script exits with no change when rerere already replayed it.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' tests/startup_failures_test.cpp
python3 - tests/startup_failures_test.cpp <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
if '<<<<<<< ' not in s:
    print('no conflict markers: rerere replayed a resolution, the checks below compare it')
    sys.exit(0)
tag = '>>>>>>> presentation-pr/16\n'
assert s.count('\n<<<<<<< ') == 1 and s.count('\n=======\n') == 1 and s.count('\n' + tag) == 1, 'expected exactly one conflict block'
start = s.index('\n<<<<<<< ') + 1
mid = s.index('\n=======\n', start) + 1
end = s.index(tag, mid)
ours = s[s.index('\n', start) + 1:mid]
theirs = s[mid + len('=======\n'):end]
assert ours == '    if (argc == 2 && !strcmp(argv[1], "--present")) return present_case(nullptr);\n', 'the integration side is not the one this step was written for'
assert theirs == ('    if (argc == 2 && !strcmp(argv[1], "--present")) return present_case();\n'
                  '    if (argc == 2 && !strcmp(argv[1], "--present-ext-swapchain-maintenance1"))\n'
                  '    {\n'
                  '        hide_khr_swapchain_maintenance1 = true;\n'
                  '        return present_case();\n'
                  '    }\n'), 'the presentation-pr/16 side is not the one this step was written for'
assert s[:start].endswith('int main(int argc, char** argv)\n{\n'), 'the block is not at the start of main()'
open(path, 'w').write(s[:start] + theirs.replace('present_case()', 'present_case(nullptr)') + s[end + len(tag):])
print('resolved')
EOF
grep -cE '^(<<<<<<<|=======|>>>>>>>)( |$)' tests/startup_failures_test.cpp
git hash-object tests/startup_failures_test.cpp
diff <(git show pins/integration-34b2be9:tests/startup_failures_test.cpp | sed -n '/^int present_case(/,/^}/p') <(sed -n '/^int present_case(/,/^}/p' tests/startup_failures_test.cpp) && echo "present_case equals the old integration"
diff <(git show pins/integration-34b2be9:tests/startup_failures_test.cpp | sed -n '/^int main(int argc/,+10p') <(sed -n '/^int main(int argc/,+10p' tests/startup_failures_test.cpp) && echo "the start of main() equals the old integration"
git log -1 --format=%B ffe55ac | sed -n '3,8p'
git add tests/startup_failures_test.cpp
git write-tree
"$HOME/.local/bin/open-merge-guard" --check-staged /home/hoho/katsepolygon/forks/NoGraphicsAPI; echo "guard=$?"
```

Expected: `0` and `no conflict markers: rerere replayed a resolution, the checks below compare it` when step 13 printed `Resolved`, or `3` and `resolved` when it printed `Recorded preimage`. Then `0`, the blob `3c90c779419cb263f13367021b14b57178755abb`, `present_case equals the old integration`, `the start of main() equals the old integration`, the 6 lines of `ffe55ac` that start `Conflict in main() of tests/startup_failures_test.cpp, a second joint of` and end `git rerere records it for the next sync.`, the tree `dd0f68d5496b90a6b218189f1449bddeb56167e3`, and `guard=0` with no other output. An `AssertionError`, another blob or a `diff` line: run `git merge --abort`, then stop and report.

- [ ] **Step 15: Commit the merge of `presentation-pr/16`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
git commit --no-edit --cleanup=strip
git log -1 --format='%P%n%s'
git log -1 --format=%B | grep -c '^#'
git rerere status
git status --porcelain
```

Expected: `[integration <sha>] merge: presentation-pr/16 into integration (nga-col.43.13)` (rerere may print `Recorded resolution for 'tests/startup_failures_test.cpp'.` when step 14 resolved the block itself), then the parents `<sha of step 12's merge> 12ce343a82263f18f7264ce0b2ebb206052c2796`, the subject, `0`, nothing from `git rerere status`, and no status line.

- [ ] **Step 16: Merge `presentation-imgui` and check the merge order**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
git merge --no-ff -F "$B/msg-12" presentation-imgui > "$B/merge-12.log" 2>&1; echo "merge=$?"
grep -c CONFLICT "$B/merge-12.log"
git rev-parse HEAD^{tree}
git rerere status
git status --porcelain
git merge-base --is-ancestor petafab integration; echo "based=$?"
git rev-parse "$(git rev-list --first-parent --reverse petafab..integration | head -1)^1"
git log --reverse --first-parent --format=%s petafab..integration
git log --reverse --first-parent --format=%P petafab..integration | cut -d' ' -f2 | diff <(sed -n '4,15p' "$B/tips.expected" | cut -d' ' -f2) - && echo "each merge brings its measured tip"
```

Expected: `merge=0`, `0`, the tree `e4794ab3d581d32eb1bf08e777402a5431c7daae`, nothing from `git rerere status`, no status line, `based=0` (step 1: `based=1`), `0e1ef38dc43bfed5015d9828d85096121b128630`, then these 12 subjects:

```
merge: upstream-test-fixes into integration (nga-col.43.13)
merge: device-lost into integration (nga-col.43.13)
merge: linux-wsi into integration (nga-col.43.13)
merge: pr/16-fixes into integration (nga-col.43.13)
merge: clang-warnings into integration (nga-col.43.13)
merge: debug-utils into integration (nga-col.43.13)
merge: surface-formats into integration (nga-col.43.13)
merge: calibrated-timestamps into integration (nga-col.43.13)
merge: imgui-backend into integration (nga-col.43.13)
merge: presentation-device-lost into integration (nga-col.43.13)
merge: presentation-pr/16 into integration (nga-col.43.13)
merge: presentation-imgui into integration (nga-col.43.13)
```

and `each merge brings its measured tip`. When `merge=1`, run `git merge --abort`, then stop and report `$B/merge-12.log`.

- [ ] **Step 17: Check the fork diff before the `CLAUDE.md` commits**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
for r in pins/integration-34b2be9 integration; do
    echo "$r decl=$(git diff petafab "$r" -- include | grep -cE '^[-+][[:space:]]*bool storage_input_output16') slang=$(git diff --name-only petafab "$r" | grep -cx 'examples/NoGraphicsAPI_slang.cmake')"
done
git ls-tree integration examples/NoGraphicsAPI_slang.cmake | wc -l
git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md' | wc -l
```

Expected: `pins/integration-34b2be9 decl=2 slang=1` (the RED values: the old fork diff changes the declaration of `petafab`'s field and holds the old Slang file), then `integration decl=0 slang=0`, then `0` and `0`. The last command is the branch check of the new `CLAUDE.md`. It is a guard: every commit of steps 5 to 16 is a merge, so it prints nothing before and after; a direct commit on `integration` outside `CLAUDE.md` would print. Any other value: stop and report.

- [ ] **Step 18: Commit `CLAUDE.md` as it was at `pins/integration-34b2be9`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
git show pins/integration-34b2be9:CLAUDE.md > CLAUDE.md
git hash-object CLAUDE.md
git add CLAUDE.md
git commit -F "$B/msg-claude-1"
git rev-parse HEAD^{tree}
git status --porcelain
```

Expected: `546eb901e5cfc4783e0636886e5cefb989056f20`, then `[integration <sha>] docs: carry CLAUDE.md over from pins/integration-34b2be9 (nga-col.43.13)` ` 1 file changed, 224 insertions(+)` and ` create mode 100644 CLAUDE.md`, the tree `f990989876a857a5855c1e41db346b99dc369244`, and no status line.

- [ ] **Step 19: Edit `CLAUDE.md` for the `petafab` base**

Each edit replaces exactly one known text, so the script stops on an `AssertionError` before it writes when the file differs from step 18.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
c() { grep -cF -- "$1" CLAUDE.md; }
echo "before: rows=$(sed -n '/^## Branches/,/^## Gate/p' CLAUDE.md | grep -c 'onto `main`') petafab-row=$(c '| `petafab` | Mirror of `upstream/petafab`. Base of the queue. | Fast-forward only. No fork commits. |') utf-row=$(c 'Fixes of upstream tests that fail on `petafab` (nga-col.45)') check=$(c "git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'") new-topic=$(c 'A new topic starts from `petafab`') step1=$(c '`petafab` to `upstream/petafab`. If `petafab` does not fast-forward') step3=$(c 'in this order: `upstream-test-fixes`, `device-lost`') step4=$(c 'Replace `integration` with the new `petafab`') back=$(c 'base can move back to `main`') gate-main=$(sed -n '/^## Gate/,/^## When a check fails/p' CLAUDE.md | grep -c '`main`')"
python3 - CLAUDE.md <<'EOF'
import sys

path = sys.argv[1]
s = open(path).read()


def once(old, new):
    global s
    assert s.count(old) == 1, 'expected exactly one copy of: ' + old[:80]
    s = s.replace(old, new)


once('`main` is a fast-forward mirror of `upstream/main`. Every other branch except\n'
     '`pr/16-device-diagnostics` is a patch queue on `main`. An upstream sync\n'
     'replays that queue onto the new `main` and rebuilds `integration` from the\n'
     'result. Between syncs, a topic gains new commits only.\n',
     '`main` is a fast-forward mirror of `upstream/main`, and `petafab` one of\n'
     '`upstream/petafab`. Every other branch except `pr/16-device-diagnostics` is a\n'
     'patch queue on `petafab`. An upstream sync replays that queue onto the new\n'
     '`petafab` and rebuilds `integration` from the result. Between syncs, a topic\n'
     'gains new commits only.\n')
once('| `main` | Mirror of `upstream/main` | Fast-forward only. No fork commits. |\n',
     '| `main` | Mirror of `upstream/main` | Fast-forward only. No fork commits. |\n'
     '| `petafab` | Mirror of `upstream/petafab`. Base of the queue. | Fast-forward only. No fork commits. |\n'
     '| `upstream-test-fixes` | Fixes of upstream tests that fail on `petafab` (nga-col.45), and of `test_shader_install` under the linker '
     'dependency file of CMake (nga-col.46) | Replay its commits onto `petafab`. Drop a commit that upstream has fixed in the meantime. |\n')
assert s.count('onto `main`') == 8, 'expected 8 rows that replay onto main'
s = s.replace('onto `main`', 'onto `petafab`')
once('| Rebuild from the new `main` by `--no-ff` merges of the queue,', '| Rebuild from the new `petafab` by `--no-ff` merges of the queue,')
once("  git log --first-parent --no-merges main..integration -- . ':!CLAUDE.md'\n",
     "  git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'\n")
once('  Do not put back an API, a field, or a signature that the new `main` removed.\n'
     '  Before the rebuilt `integration` is committed, `git diff main integration`\n',
     '  Do not put back an API, a field, or a signature that the new `petafab` removed.\n'
     '  Before the rebuilt `integration` is committed, `git diff petafab integration`\n')
once('- A new topic starts from `main`, gets its own branch, and joins the queue.\n',
     '- A new topic starts from `petafab`, gets its own branch, and joins the queue.\n')
once('1. `git fetch upstream`, then fast-forward `main` to `upstream/main`.\n',
     '1. `git fetch upstream`, then fast-forward `main` to `upstream/main` and\n'
     '   `petafab` to `upstream/petafab`. If `petafab` does not fast-forward,\n'
     '   upstream rewrote it: stop and ask the owner.\n')
once('3. Replay the queue onto the new `main`, in this order: `device-lost`,\n',
     '3. Replay the queue onto the new `petafab`, in this order: `upstream-test-fixes`, `device-lost`,\n')
once('4. Replace `integration` with the new `main`. Merge the queue branches with\n',
     '4. Replace `integration` with the new `petafab`. Merge the queue branches with\n')
once('   replays a recorded resolution of a joint that no single topic holds, such\n'
     '   as the end of `present_case` from 65cf2ad (nga-col.33). After each merge,\n',
     '   replays a recorded resolution of a joint between two topics. The merge of\n'
     '   `linux-wsi` conflicts with `device-lost` and takes the resolution of the\n'
     '   merge in `presentation-device-lost`. The merge of\n'
     '   `presentation-device-lost` conflicts in the lines that its own commits\n'
     '   change and takes the side of the topic. `main()` of\n'
     '   `tests/startup_failures_test.cpp` from ffe55ac is a joint that no single\n'
     '   topic holds (nga-col.33). After each merge,\n')
once('5. Consumers move their pin to the new `integration` SHA.\n',
     '5. Consumers move their pin to the new `integration` SHA.\n'
     '\n'
     'The base is `petafab` while `upstream/main` lacks its tip. Once\n'
     '`git merge-base --is-ancestor upstream/petafab upstream/main` exits 0, the\n'
     'base can move back to `main`: replay the queue onto `main`, and name `main`\n'
     'as the base in this file again.\n')
open(path, 'w').write(s)
print('edited')
EOF
echo "after: rows=$(sed -n '/^## Branches/,/^## Gate/p' CLAUDE.md | grep -c 'onto `main`') petafab-row=$(c '| `petafab` | Mirror of `upstream/petafab`. Base of the queue. | Fast-forward only. No fork commits. |') utf-row=$(c 'Fixes of upstream tests that fail on `petafab` (nga-col.45)') check=$(c "git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md'") new-topic=$(c 'A new topic starts from `petafab`') step1=$(c '`petafab` to `upstream/petafab`. If `petafab` does not fast-forward') step3=$(c 'in this order: `upstream-test-fixes`, `device-lost`') step4=$(c 'Replace `integration` with the new `petafab`') back=$(c 'base can move back to `main`') gate-main=$(sed -n '/^## Gate/,/^## When a check fails/p' CLAUDE.md | grep -c '`main`')"
git hash-object CLAUDE.md
git diff --stat
```

Expected:

```
before: rows=8 petafab-row=0 utf-row=0 check=0 new-topic=0 step1=0 step3=0 step4=0 back=0 gate-main=0
edited
after: rows=0 petafab-row=1 utf-row=1 check=1 new-topic=1 step1=1 step3=1 step4=1 back=1 gate-main=0
```

then the blob `6406ba9c1f20825a9961d42de186070696fa3ffd` and ` CLAUDE.md | 59 ++++++++++++++++++++++++++++++++++++++++++++++++-----------------` with ` 1 file changed, 37 insertions(+), 22 deletions(-)` (git scales the bar to the terminal width). `gate-main=0` before and after: the Gate section names no base, so nothing there changes (fifth acceptance criterion). On an `AssertionError`, the file is unchanged: stop and report it.

- [ ] **Step 20: Commit the edits of `CLAUDE.md`**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
git add CLAUDE.md
git commit -F "$B/msg-claude-2"
git rev-parse HEAD^{tree}
git log --reverse --first-parent --format=%s petafab..integration | tail -2
git log --first-parent --no-merges petafab..integration -- . ':!CLAUDE.md' | wc -l
git status --porcelain
```

Expected: `[integration <sha>] docs: base the queue on petafab, add the upstream-test-fixes topic (nga-col.43.13)`, the tree `fa741062e7d6ae62a000a7320d575d79a969fe97`, the two `docs:` subjects of steps 18 and 20 in that order, `0` (the branch check of the new `CLAUDE.md` prints nothing), and no status line.

- [ ] **Step 21: Gate, suite build**

The gate of `CLAUDE.md`, split into steps 21 to 24 so that each Bash call stays under its timeout. `F` adds `-DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src` for an offline gate.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src)
cmake -S . -B "$B/suite" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > "$B/suite.cfg" 2>&1 \
  && cmake --build "$B/suite" > "$B/suite.build" 2>&1; echo "suite-build=$?"
grep -c ': warning: ' "$B/suite.build"
```

Expected: `suite-build=0` and `0`. Measured 2026-12-01 on the trial tree: 143 build steps, no warning. A build failure fails the gate: stop and report `$B/suite.build`.

- [ ] **Step 22: Gate, suite tests**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
timeout -k 5 540 ctest --test-dir "$B/suite" --timeout 120 > "$B/suite.ctest" 2>&1; echo "suite=$?"
grep -E 'tests passed|Failed|\*\*\*' "$B/suite.ctest"
```

Expected: `suite=0`, then `88/89 Test #88: test_imgui_spirv_embedded .....................................***Skipped` with its time, and `100% tests passed, 0 tests failed out of 89`. Before Tasks 14 and 15, `test_startup_failures` and `test_shader_install` failed here; no exception applies now (Global Constraints, "Inherited failure"). If `test_command_context` is the only failed test, run this step once more and record the flake in the bd note of step 26. A second `test_command_context` failure in a row, or any other failed test, fails the gate: stop and report `$B/suite.ctest`.

- [ ] **Step 23: Gate, Release run**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src)
cmake -S . -B "$B/rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 \
  && cmake --build "$B/rel" --target test_startup_failures test_debug_utils > "$B/rel.build" 2>&1 \
  && timeout -k 5 300 ctest --test-dir "$B/rel" -R '^test_(startup_failures|debug_utils)' --timeout 120 > "$B/rel.ctest" 2>&1; echo "release=$?"
grep -E 'tests passed|Failed|\*\*\*' "$B/rel.ctest"
```

Expected: `release=0`, then `15/15 Test #74: test_startup_failures_validation_forwarding ...................***Skipped` with its time (builds with `NDEBUG` have no validation), and `100% tests passed, 0 tests failed out of 15`. Any failed test fails the gate: stop and report `$B/rel.ctest`.

- [ ] **Step 24: Gate, examples build**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DFETCHCONTENT_SOURCE_DIR_IMGUI=/tmp/imgui-ref/src)
cmake -S . -B "$B/ex" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > "$B/ex.cfg" 2>&1; echo "ex-cfg=$?"
cmake --build "$B/ex" -- -k 0 > "$B/ex.build" 2>&1; echo "ex-build=$?"
grep '^FAILED:' "$B/ex.build"
grep -c 'Linking CXX executable examples/imgui/example_imgui' "$B/ex.build"
```

Expected: `ex-cfg=0`, `ex-build=1`, exactly one `FAILED:` line, `FAILED: [code=1] examples/CMakeFiles/NoGraphicsAPI_example_support.dir/common/example_window_win32.cpp.o` (ninja ends it with one space), and `1`: the SDL3 example links. The gate passes with `suite=0`, `release=0` and that one `FAILED:` line (`CLAUDE.md`, "Gate"). Another `FAILED:` line, or none, fails the gate: fix it on its topic and merge again, or record the new exception in `CLAUDE.md` with its reason and ask the owner (eighth acceptance criterion). Stop and report `$B/ex.build` in either case.

- [ ] **Step 25: Refresh the compile database of the main checkout**

`CLAUDE.md`, "clangd": the database names the source files of the old tree, and `petafab` and the replayed topics add source files.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
grep -c '"file":' compile_commands.json
git status --porcelain
```

Expected: `clangd=0`, `70` (step 1: `50`), and no status line: `.gitignore` of `petafab` ignores `/build*/` and `/compile_commands.json`. Measured 2026-12-01 in a fresh build directory of the trial tree; an existing `build-clangd` cache gives the same count.

- [ ] **Step 26: Record the task in the bd notes**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
{
    echo "Task 13: integration rebuilt on petafab $(git rev-parse --short petafab). New tip: $(git rev-parse integration). Old tip: pins/integration-34b2be9."
    echo "Merges, in order, each with the measured topic tip as second parent:"
    git log --reverse --first-parent --format='%h %s' petafab..integration
    echo "Conflicts: linux-wsi (with device-lost) took the files of the presentation-device-lost merge 2bcf31e; presentation-device-lost took the topic side (a merge with base 2bcf31e, the same lines as 2bcf31e..ce23312); presentation-pr/16 took the ffe55ac main() joint (nga-col.33), present_case equal to pins/integration-34b2be9. git rerere status printed nothing after each merge commit."
    for n in 03 10 11; do echo "merge-$n log:"; cat "$B/merge-$n.log"; done
    echo "Dropped commits: none in any topic (bd notes of nga-col.43.2 to .12, .14, .15). Each merge message says so."
    echo "Fork diff: decl of storage_input_output16 0 (old 2), examples/NoGraphicsAPI_slang.cmake 0 (old 1). Branch check: empty."
    echo "Gate:"
    grep -E 'tests passed|Failed|\*\*\*' "$B/suite.ctest" "$B/rel.ctest"
    grep '^FAILED:' "$B/ex.build"
    echo "compile_commands.json entries: $(grep -c '"file":' compile_commands.json)"
} > "$B/note.txt"
bd note nga-col.43.13 --file "$B/note.txt"; echo "note=$?"
```

Expected: `note=0`. Add a line on a `test_command_context` rerun of step 22 to `$B/note.txt` before this step when one happened. No commit: steps 5 to 20 wrote the commits.

- [ ] **Step 27: Clean up and check the main checkout**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI
B=${B:?set B to the path that step 1 printed}
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git status --porcelain
git rev-parse --abbrev-ref HEAD
git rerere status
test -e "$(git rev-parse --git-path MERGE_HEAD)" && echo "merge open" || echo "no merge open"
```

Expected: `clean`, no status line (last acceptance criterion), `integration`, nothing from `git rerere status`, and `no merge open`. Do not push: the section "Finish" asks the owner.

---

### Task 14: New topic `upstream-test-fixes` with the `test_startup_failures` stub fix (nga-col.45)

Added 2026-12-01 by owner decision. It runs before Task 13, which merges it first.

**Status:** specified
**Spec-base:** 0e1ef38dc43bfed5015d9828d85096121b128630

**Deliverable:** A branch `upstream-test-fixes` from `petafab` holds one commit that gives each extension that the stub `enumerate_extensions` of `tests/startup_failures_test.cpp` injects a `specVersion` of 1, so that `test_startup_failures` passes on it.

**Acceptance criteria:**
- `git merge-base --is-ancestor petafab upstream-test-fixes` exits 0, and `git rev-list --count petafab..upstream-test-fixes` prints 1.
- `git diff --name-only petafab upstream-test-fixes` prints only `tests/startup_failures_test.cpp`. `src/NoGraphicsAPI.cpp` and its `has_name` stay as `petafab` has them.
- In a Debug build of the branch, `ctest -R '^test_startup_failures$'` passes. Before (on `petafab`): it fails with the 2 checks of nga-col.45.
- The worktree `.worktrees/upstream-test-fixes` holds the branch, with its own compile database (`CLAUDE.md`, "clangd").
- The notes of bug nga-col.45 name the commit sha.

**Files:**
- Modify: `tests/startup_failures_test.cpp`

**Interfaces:**
- Consumes: branch `petafab` (source: Task 1 Produces).
- Produces: branch `upstream-test-fixes` based on `petafab`, one commit with a subject that ends with `(nga-col.45)`.

**Assumptions:**
- A1: on `petafab`, `enumerate_extensions` writes `values[index] = {};`, and `has_name` requires `specVersion >= minimum_revision` with default 1 since `772f063` (source: `git show petafab:tests/startup_failures_test.cpp`, `git show petafab:src/NoGraphicsAPI.cpp`, 2026-12-01).
- A2: no branch `upstream-test-fixes` and no worktree `.worktrees/upstream-test-fixes` exist (source: `git branch`, 2026-12-01).
- A3 (added at specification, verified 2026-12-01): `test_startup_failures` is the only test that `ctest -R '^test_startup_failures$'` selects on `petafab`, and no topic of the queue changes the line `values[index] = {};` of the stub (source: `git show petafab:tests/CMakeLists.txt`, `git show <topic>:tests/startup_failures_test.cpp` for the 11 topics). A trial in a detached worktree of `petafab` measured: 2 failures before, 0 failures after `values[index] = {.specVersion = 1};`, and `KILLED` for the revert-the-fix mutant.

- [ ] **Step 1: Check that the branch and the worktree do not exist yet, and make the scratch directory**

```bash
R=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$R/.worktrees/upstream-test-fixes
git -C "$R" rev-parse --verify -q refs/heads/upstream-test-fixes; echo "branch=$?"
test -e "$W" && echo "exists: $W" || echo "no worktree"
git -C "$R" rev-parse petafab
git -C "$R" cat-file -p petafab:tests/startup_failures_test.cpp | grep -c '^        values\[index\] = {};$'
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: `branch=1`, `no worktree`, `0e1ef38dc43bfed5015d9828d85096121b128630`, `1`, and the `B=` line. Otherwise stop and report: `branch=0` or `exists:` means that an earlier run left the branch or the worktree (A2), and another sha means that `petafab` moved since this task was specified. Every later step uses `R`, `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Create the branch, its worktree and its compile database**

```bash
git -C "$R" worktree add -q -b upstream-test-fixes "$W" petafab && echo wt=ok
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$W" rev-list --count petafab..upstream-test-fixes
( cd "$W" && cmake -S . -B build-clangd -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > "$B/clangd.cfg" 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json ); echo "clangd=$?"
readlink "$W/compile_commands.json"
grep -c "\"file\": \"$W/tests/startup_failures_test.cpp\"" "$W/build-clangd/compile_commands.json"
( cd "$W" && clangd --check=tests/startup_failures_test.cpp 2>&1 | grep -E '^E\[[^]]*\] \[' )
git -C "$W" status --porcelain
```

Before (step 1): no worktree. After: `wt=ok`, `upstream-test-fixes`, `0`, `clangd=0`, `build-clangd/compile_commands.json`, `1`, then nothing from the `clangd --check` line and no status lines. The configure step of `CLAUDE.md`, section "clangd", is enough: no build. Upstream's `.gitignore` ignores `/build*/` and `/compile_commands.json`, so the status stays empty. `clangd --check` itself exits non-zero for failed refactoring tweaks; only an `E[...] [` line is a finding. If one prints, stop and report it.

- [ ] **Step 3: Run `test_startup_failures` on the unchanged branch to watch it fail**

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" --target test_startup_failures > "$B/red.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_startup_failures$' --timeout 120 -V > "$B/red.ctest" 2>&1; echo ctest=$?
grep -E 'FAIL:|Startup failure|tests passed|Failed|\*\*\*' "$B/red.ctest"
```

Expected: `cfg=ok`, `build=0`, `ctest=8`, and 6 lines. `-V` puts the ctest number of the test and `: ` in front of each output line of the test. The lines, in this order:

```
<n>: FAIL: available and optional extensions are omitted from the diagnostic [No compatible GPU found.
<n>: FAIL: all missing required extensions are listed [No compatible GPU found.
<n>: Startup failure returns and cleanup: 2 failures
1/1 Test #<n>: test_startup_failures ............***Failed    <time> sec
0% tests passed, 1 tests failed out of 1
	 <n> - test_startup_failures (Failed)
```

These are the 2 checks of nga-col.45 (Global Constraints, "Inherited failure"). The diagnostic after each `[` lists `VK_KHR_shader_untyped_pointers` as missing for each GPU, although the stub injects it: its `specVersion` is 0. A `***Skipped` line means that the host has no device the test can use: stop and report. Any other `FAIL:` line: stop and report it.

- [ ] **Step 4: Give each injected extension `specVersion` 1**

```bash
python3 - "$W/tests/startup_failures_test.cpp" <<'EOF'
import sys
path = sys.argv[1]
s = open(path).read()
old = ('        values[index] = {};\n'
       '        snprintf(values[index].extensionName, sizeof(values[index].extensionName), "%s", names.data[index]);\n')
new = ('        values[index] = {.specVersion = 1};\n'
       '        snprintf(values[index].extensionName, sizeof(values[index].extensionName), "%s", names.data[index]);\n')
assert s.count(old) == 1, 'the stub enumerate_extensions is not the one this step was written for'
open(path, 'w').write(s.replace(old, new))
print('fixed')
EOF
grep -c '^        values\[index\] = {.specVersion = 1};$' "$W/tests/startup_failures_test.cpp"
grep -c '^        values\[index\] = {};$' "$W/tests/startup_failures_test.cpp"
git -C "$W" diff --stat
```

Before: `0` and `1`. Then `fixed`. After: `1` and `0`, and `1 file changed, 1 insertion(+), 1 deletion(-)` for `tests/startup_failures_test.cpp`. On an `AssertionError` the file is unchanged: stop and report it. `has_name` in `src/NoGraphicsAPI.cpp` requires `specVersion >= minimum_revision`, default 1, so each injected extension now counts as present. `VkExtensionProperties` holds `extensionName` and `specVersion`, and the designated initializer zeroes `extensionName` before the `snprintf` writes it, as `{}` did. `src/NoGraphicsAPI.cpp` does not change.

- [ ] **Step 5: Run `test_startup_failures` to watch it pass**

```bash
cmake --build "$B/dbg" --target test_startup_failures > "$B/green.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_startup_failures$' --timeout 120 -V > "$B/green.ctest" 2>&1; echo ctest=$?
grep -E 'FAIL:|Startup failure|tests passed|Failed|\*\*\*' "$B/green.ctest"
```

Before (step 3): `ctest=8` and `2 failures`. After: `build=0`, `ctest=0`, and 3 lines: `<n>: Startup failure returns and cleanup: 0 failures`, `The following tests passed:` and `100% tests passed, 0 tests failed out of 1`. No `FAIL:` line.

- [ ] **Step 6: Prove that the test sees the fix reverted**

The mutant puts back the copy of `tests/startup_failures_test.cpp` at HEAD, which is `petafab`'s `values[index] = {};`. Run it before the commit of step 7: after the commit, HEAD holds the fix and the mutant changes nothing. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg --target test_startup_failures > /dev/null && $B/dbg/tests/test_startup_failures" \
    --expect '^FAIL: (available and optional extensions are omitted from the diagnostic|all missing required extensions are listed) \[' \
    --head tests/startup_failures_test.cpp ) > "$B/mutate.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate.txt` is `KILLED`, and the lines that match `--expect` are `FAIL: available and optional extensions are omitted from the diagnostic [No compatible GPU found.` and `FAIL: all missing required extensions are listed [No compatible GPU found.`. The status prints only ` M tests/startup_failures_test.cpp`, because `mutate.sh` put the fixed file back. `SURVIVED` or `WRONG REASON` means that the test does not see the stub `specVersion`: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 7: Commit**

```bash
cat > "$B/msg" <<'EOF'
fix(tests): give the stub extensions of test_startup_failures specVersion 1 (nga-col.45)

Since 772f063, has_name in src/NoGraphicsAPI.cpp finds an extension
only when its specVersion is at least minimum_revision, which defaults
to 1. The stub enumerate_extensions of test_startup_failures zeroed each
VkExtensionProperties it injects, so every injected extension had
specVersion 0 and create_device treated it as missing. Two checks then
failed on petafab: "available and optional extensions are omitted from
the diagnostic" and "all missing required extensions are listed",
because the diagnostic named VK_KHR_shader_untyped_pointers, which the
stub offers.

The stub now gives each injected extension specVersion 1. has_name and
create_device stay as upstream has them.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" add tests/startup_failures_test.cpp
git -C "$W" commit -F "$B/msg"
git -C "$W" status --porcelain
```

Expected: `[upstream-test-fixes <sha>] fix(tests): give the stub extensions of test_startup_failures specVersion 1 (nga-col.45)`, then `1 file changed, 1 insertion(+), 1 deletion(-)`, and no status lines.

- [ ] **Step 8: Check the branch against the acceptance criteria**

```bash
git -C "$R" merge-base --is-ancestor petafab upstream-test-fixes; echo "based=$?"
git -C "$R" rev-list --count petafab..upstream-test-fixes
git -C "$R" diff --name-only petafab upstream-test-fixes
git -C "$R" diff petafab upstream-test-fixes -- src/NoGraphicsAPI.cpp | wc -l
git -C "$R" log -1 --format=%s upstream-test-fixes
git -C "$R" worktree list | grep -c '/.worktrees/upstream-test-fixes  *[0-9a-f]* \[upstream-test-fixes\]$'
```

Before (step 2): count `0` and no `--name-only` line. After: `based=0`, `1`, `tests/startup_failures_test.cpp` as the only path, `0`, the subject of step 7, which ends `(nga-col.45)`, and `1`.

- [ ] **Step 9: Record the commit in the bd notes and clean up**

```bash
{
    echo "Fixed on branch upstream-test-fixes (from petafab 0e1ef38), worktree .worktrees/upstream-test-fixes. Commit: $(git -C "$R" rev-parse upstream-test-fixes)."
    echo "tests/startup_failures_test.cpp: the stub enumerate_extensions writes values[index] = {.specVersion = 1}; in place of {}. src/NoGraphicsAPI.cpp and has_name unchanged."
    echo "Before (petafab):"
    grep -E 'FAIL:|Startup failure|tests passed' "$B/red.ctest"
    echo "After:"
    grep -E 'Startup failure|tests passed' "$B/green.ctest"
    echo "Revert-the-fix mutant (mutate.sh --head tests/startup_failures_test.cpp): $(head -1 "$B/mutate.txt")"
} > "$B/note.txt"
( cd "$R" && bd note nga-col.45 --file "$B/note.txt" ) && echo note45=ok
( cd "$R" && bd note nga-col.43.14 --file "$B/note.txt" ) && echo note14=ok
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
```

Expected: `note45=ok`, `note14=ok`, `clean`, and no status lines. `bd show nga-col.45` then shows the commit sha, the 2 `FAIL:` lines before, `0 failures` after, and `KILLED`. The worktree and its `build-clangd` stay: Task 13 merges the branch, and the next sync replays it. No further commit.

---

### Task 15: `upstream-test-fixes`: keep `test_shader_install` free of the linker dependency file (nga-col.46)

Added 2026-12-01 by owner decision. It runs after Task 14 on the same branch and before Task 13.

**Status:** specified
**Spec-base:** 8807a0163aa877502c6f3300d26343132d7d5488

**Deliverable:** The branch `upstream-test-fixes` holds a second commit that makes the consumer project of `tests/shader_install_test.py` build without the GNU ld `--dependency-file`, so that `test_shader_install` passes while its consumer path keeps its spaces.

**Acceptance criteria:**
- `git rev-list --count petafab..upstream-test-fixes` prints 2, and the second commit changes only `tests/shader_install_test.py`.
- The consumer `CMakeLists.txt` that the test writes sets `CMAKE_LINK_DEPENDS_USE_LINKER` to `OFF`. The temporary directory prefix `shader consumer \u00e4 ` stays as `petafab` has it.
- In a Debug build of the branch with CMake 4.3 and GNU ld 2.45, `ctest -R '^test_shader_install$'` passes. Before (on `petafab` and after Task 14): it fails with `ninja: error: dependency cycle: consumer -> consumer`.
- `ctest -R '^test_startup_failures$'` still passes on the branch.
- The notes of bug nga-col.46 name the commit sha.

**Files:**
- Modify: `tests/shader_install_test.py`

**Interfaces:**
- Consumes: branch `upstream-test-fixes` with the Task 14 commit, and its worktree `.worktrees/upstream-test-fixes` (source: Task 14 Produces).
- Produces: branch `upstream-test-fixes` with 2 commits on `petafab`; the second has a subject that ends with `(nga-col.46)`.

**Assumptions:**
- A1: CMake 4.3.4 with Ninja and GNU ld 2.45.1 writes `-Wl,--dependency-file` with unescaped spaces, and a consumer configured with `-DCMAKE_LINK_DEPENDS_USE_LINKER=OFF` builds twice with no cycle (source: orchestrator repro of 2026-12-01, bug nga-col.46).
- A2: the test writes the consumer `CMakeLists.txt` from a Python string literal in `tests/shader_install_test.py` (source: `git show petafab:tests/shader_install_test.py`).
- A3 (added at specification, verified 2026-12-01): the host has CMake 4.3.4, GNU ld 2.45.1 and Ninja 1.13.2. `upstream-test-fixes` is `8807a01` with 1 commit on `petafab`, and `tests/shader_install_test.py` is the same as on `petafab`. `/usr/share/cmake/Modules/Linker/GNU.cmake` turns `CMAKE_CXX_LINK_DEPENDS_USE_LINKER` on when ld offers `--dependency-file`; the generic variable `CMAKE_LINK_DEPENDS_USE_LINKER`, set in the consumer `CMakeLists.txt` after `project()`, turns it off. No topic of the queue changes `tests/shader_install_test.py` (`git log <merge-base>..<topic> -- tests/shader_install_test.py` for the 11 topics), and no file of `petafab` names `LINK_DEPENDS_USE_LINKER` (`git grep`). A trial in a detached worktree of `upstream-test-fixes` measured: with `-DCMAKE_BUILD_TYPE=Debug`, a full build takes seconds; `test_shader_install` fails with the cycle before; after the line `set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)` below `project(InstalledConsumer LANGUAGES CXX)`, it passes, and `test_startup_failures` passes; the same fix passes with no `CMAKE_BUILD_TYPE` (the gate build); the revert-the-fix mutant gives `KILLED`.

- [ ] **Step 1: Check the branch and the worktree, and make the scratch directory**

```bash
R=/home/hoho/katsepolygon/forks/NoGraphicsAPI
W=$R/.worktrees/upstream-test-fixes
git -C "$W" rev-parse --abbrev-ref HEAD
git -C "$R" rev-parse upstream-test-fixes
git -C "$R" rev-list --count petafab..upstream-test-fixes
git -C "$R" diff --name-only petafab upstream-test-fixes -- tests/shader_install_test.py | wc -l
grep -c '^project(InstalledConsumer LANGUAGES CXX)$' "$W/tests/shader_install_test.py"
grep -c '^set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)$' "$W/tests/shader_install_test.py"
git -C "$W" status --porcelain
B=$(mktemp -d /tmp/nga-petafab.XXXX); echo "B=$B"
```

Expected: `upstream-test-fixes`, `8807a0163aa877502c6f3300d26343132d7d5488`, `1`, `0`, `1`, `0`, no status lines, and the `B=` line. Otherwise stop and report: another sha or count means that the branch moved since this task was specified, and a status line means that the worktree holds an edit that is not this task's. Every later step uses `R`, `W` and `B`: set them again to the same values when the shell did not keep them.

- [ ] **Step 2: Build the branch and run `test_shader_install` to watch it fail**

The test installs the build directory with `cmake --install`, so build every target first, not only a test target. Give each Bash call of this step a 600000 ms timeout.

```bash
cmake -S "$W" -B "$B/dbg" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" \
    -DCMAKE_BUILD_TYPE=Debug -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/dbg.cfg" 2>&1 && echo cfg=ok
cmake --build "$B/dbg" > "$B/red.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_shader_install$' --timeout 120 --output-on-failure > "$B/red.ctest" 2>&1; echo ctest=$?
grep -E 'dependency cycle|tests passed|Failed|\*\*\*' "$B/red.ctest"
```

Expected: `cfg=ok`, `build=0`, `ctest=8`, and 4 lines, in this order:

```
1/1 Test #<n>: test_shader_install ..............***Failed    <time> sec
RuntimeError: ninja: error: dependency cycle: consumer -> consumer
0% tests passed, 1 tests failed out of 1
	 <n> - test_shader_install (Failed)
```

The traceback above the `RuntimeError` line names line 62 of the test, the second build of the consumer: the first build links and writes the dependency file of GNU ld, whose unescaped spaces in the path `shader consumer ä <random>` make `consumer` depend on itself. A `***Skipped` line means that the host has no device the test can use: stop and report. Any other failure: stop and report it.

- [ ] **Step 3: Turn the linker dependency file off in the consumer `CMakeLists.txt`**

```bash
python3 - "$W/tests/shader_install_test.py" <<'EOF'
import sys
path = sys.argv[1]
s = open(path, encoding='utf-8').read()
old = ("        (source / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.24)\n"
       "project(InstalledConsumer LANGUAGES CXX)\n")
new = ("        (source / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.24)\n"
       "project(InstalledConsumer LANGUAGES CXX)\n"
       "set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)\n")
assert s.count(old) == 1, 'the consumer CMakeLists.txt is not the one this step was written for'
open(path, 'w', encoding='utf-8').write(s.replace(old, new))
print('fixed')
EOF
grep -c '^set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)$' "$W/tests/shader_install_test.py"
grep -cF "prefix='shader consumer \u00e4 ', dir=api_build" "$W/tests/shader_install_test.py"
git -C "$W" diff --numstat
```

Before: `0` (step 1) for the `set(` line. Then `fixed`. After: `1`, then `1` for the unchanged prefix line (a preservation check: it prints `1` before the edit too), and the one numstat line `1	0	tests/shader_install_test.py`. On an `AssertionError` the file is unchanged: stop and report it. The `set()` sits in the consumer `CMakeLists.txt`, after `project()`, where `Modules/Linker/GNU.cmake` has already run: the Ninja generator reads `CMAKE_LINK_DEPENDS_USE_LINKER` when it writes the link rule, and `OFF` makes it link without `-Wl,--dependency-file`. The path with spaces stays, so the test still checks quoting.

- [ ] **Step 4: Run `test_shader_install` and `test_startup_failures` to watch them pass**

Give the Bash call a 600000 ms timeout.

```bash
cmake --build "$B/dbg" > "$B/green.build" 2>&1; echo build=$?
ctest --test-dir "$B/dbg" -R '^test_shader_install$' --timeout 120 -V > "$B/green.ctest" 2>&1; echo ctest=$?
grep -E 'Installed shader helper|dependency cycle|tests passed|Failed|\*\*\*' "$B/green.ctest"
ctest --test-dir "$B/dbg" -R '^test_startup_failures$' --timeout 120 -V > "$B/startup.ctest" 2>&1; echo startup=$?
grep -E 'FAIL:|Startup failure|tests passed|Failed|\*\*\*' "$B/startup.ctest"
```

Before (step 2): `ctest=8` and the `dependency cycle` line. After: `build=0`, `ctest=0`, and 3 lines: `<n>: Installed shader helper: GPU results, included headers, and no-op builds passed`, `The following tests passed:` and `100% tests passed, 0 tests failed out of 1`. Then `startup=0` and 3 lines: `<n>: Startup failure returns and cleanup: 0 failures`, `The following tests passed:` and `100% tests passed, 0 tests failed out of 1`. No `dependency cycle` and no `FAIL:` line. A `test_command_context` flake cannot show here: neither regex selects it.

- [ ] **Step 5: Prove that the test sees the fix reverted**

The mutant puts back the copy of `tests/shader_install_test.py` at HEAD, which is the Task 14 commit with no `set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)`. Run it before the commit of step 6: after the commit, HEAD holds the fix and the mutant changes nothing. The build of step 2 is done, so the `cmake --build` of each run is incremental and each run takes seconds, far below the 280-second default of `--timeout`. Give the Bash call a 600000 ms timeout.

```bash
( cd "$W" && bash ~/.claude/skills/writing-plans/mutate.sh \
    --run "cmake --build $B/dbg > /dev/null && ctest --test-dir $B/dbg -R '^test_shader_install\$' --timeout 120 --output-on-failure" \
    --expect '^RuntimeError: ninja: error: dependency cycle: consumer -> consumer$' \
    --head tests/shader_install_test.py ) > "$B/mutate.txt" 2>&1
echo "mutate=$?"
cat "$B/mutate.txt"
git -C "$W" status --porcelain
```

Expected: `mutate=0`, the first line of `$B/mutate.txt` is `KILLED`, and the one line that matches `--expect` is `RuntimeError: ninja: error: dependency cycle: consumer -> consumer`. The status prints only ` M tests/shader_install_test.py`, because `mutate.sh` put the fixed file back. `SURVIVED` or `WRONG REASON` means that the test does not see the linker dependency file: stop and report. For any other first line, follow the verdicts of `mutate.sh` in the `writing-plans` skill, § Remember.

- [ ] **Step 6: Commit**

```bash
cat > "$B/msg" <<'EOF'
fix(tests): build the test_shader_install consumer without the linker dependency file (nga-col.46)

CMake 4.3 with Ninja links through -Wl,--dependency-file when GNU ld
offers it (Modules/Linker/GNU.cmake). GNU ld 2.45 writes that file
without escaping spaces. The consumer of test_shader_install builds in
a temporary directory named "shader consumer ä <random>", so ninja
read the path as separate tokens, consumer came to depend on itself,
and the second build of the test failed with "ninja: error: dependency
cycle: consumer -> consumer".

The consumer CMakeLists.txt that the test writes now sets
CMAKE_LINK_DEPENDS_USE_LINKER to OFF. The path keeps its spaces, so
the test still checks quoting.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01Tbg97RdRKtEAUuje18gwAt
EOF
git -C "$W" add tests/shader_install_test.py
git -C "$W" commit -F "$B/msg"
git -C "$W" status --porcelain
```

Expected: `[upstream-test-fixes <sha>] fix(tests): build the test_shader_install consumer without the linker dependency file (nga-col.46)`, then `1 file changed, 1 insertion(+)`, and no status lines.

- [ ] **Step 7: Check the branch against the acceptance criteria**

```bash
git -C "$R" merge-base --is-ancestor petafab upstream-test-fixes; echo "based=$?"
git -C "$R" rev-list --count petafab..upstream-test-fixes
git -C "$R" diff-tree --no-commit-id --name-only -r upstream-test-fixes
git -C "$R" diff --numstat upstream-test-fixes~1 upstream-test-fixes
git -C "$R" diff upstream-test-fixes~1 upstream-test-fixes | grep -E '^[+-][^+-]'
git -C "$R" log -1 --format=%s upstream-test-fixes
git -C "$R" rev-parse upstream-test-fixes~1
```

Before (step 1): count `1`. After: `based=0`, `2`, `tests/shader_install_test.py` as the only path of the second commit, `1	0	tests/shader_install_test.py`, the one changed line `+set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)` (the prefix `shader consumer \u00e4 ` is not in the diff, so it stays as `petafab` has it), the subject of step 6, which ends `(nga-col.46)`, and `8807a0163aa877502c6f3300d26343132d7d5488`, the Task 14 commit.

- [ ] **Step 8: Record the commit in the bd notes and clean up**

```bash
{
    echo "Fixed on branch upstream-test-fixes (second commit, on 8807a01 from Task 14), worktree .worktrees/upstream-test-fixes. Commit: $(git -C "$R" rev-parse upstream-test-fixes)."
    echo "tests/shader_install_test.py: the consumer CMakeLists.txt sets CMAKE_LINK_DEPENDS_USE_LINKER OFF after project(). The temp prefix 'shader consumer \u00e4 ' is unchanged."
    echo "Before (Debug build of 8807a01):"
    grep -E 'dependency cycle|tests passed' "$B/red.ctest"
    echo "After:"
    grep -E 'Installed shader helper|tests passed' "$B/green.ctest"
    grep -E 'Startup failure|tests passed' "$B/startup.ctest"
    echo "Revert-the-fix mutant (mutate.sh --head tests/shader_install_test.py): $(head -1 "$B/mutate.txt")"
} > "$B/note.txt"
( cd "$R" && bd note nga-col.46 --file "$B/note.txt" ) && echo note46=ok
( cd "$R" && bd note nga-col.43.15 --file "$B/note.txt" ) && echo note15=ok
tmp-rm "$B"
test -e "$B" && echo "left: $B" || echo "clean"
git -C "$W" status --porcelain
```

Expected: `note46=ok`, `note15=ok`, `clean`, and no status lines. `bd show nga-col.46` then shows the commit sha, the `dependency cycle` line before, the `Installed shader helper` line and `0 failures` after, and `KILLED`. The worktree and its `build-clangd` stay: Task 13 merges the branch, and the next sync replays it. No further commit.

---

## Finish

This section replaces Execution Handoff step 10. Run it after Task 13 closes.

1. Report to the owner: the new `integration` sha, the range-diff summary of each topic, each dropped commit with its reason, each Metal stub, and the gate output.
2. Ask the owner before any push. On a yes, push the tags first, in their own `git push origin <tags>`: `pins/integration-<sha>` and the `pre-petafab/*` tags. Then push the new branch `petafab`, then `--force-with-lease` each rewritten topic and `integration`.
3. File one bead in torus-engine (`~/katsepolygon/torus-engine`, under its project epic for the NoGraphicsAPI fork, or its triage epic): move `TORUS_NGA_TAG` in `cmake/NoGraphicsApi.cmake` to the new `integration` sha, and allocate each bound root through `BumpAllocator::allocate_root` or to `DeviceCaps::root_alignment` (`src/Gpu/FrameRing.cpp` builds the `BumpAllocator`). Name the torus-engine spec `docs/superpowers/specs/2026-10-16-nographicsapi-integration-branch-design.md` as superseded on the rewrite model by the fork's `CLAUDE.md`.
4. Tell the owner that `experiments/path-trace-triangle` stops configuring from this checkout once Task 13 moves `integration`. Until its fix lands, it builds from the frozen copy: configure it with `-DNOGRAPHICSAPI_DIR=/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/pre-petafab-integration`. Its fix is one line: include `cmake/NoGraphicsAPI_slang_flags.cmake` in place of `examples/NoGraphicsAPI_slang.cmake`. The fix session sets `NOGRAPHICSAPI_DIR` back to this checkout, or uses a fresh build directory, because the `-D` value stays in the CMake cache. File a bead there if that project has a bd. Otherwise give the owner the line. After the fix configures against this checkout, this fork removes the frozen worktree with `git worktree remove .worktrees/pre-petafab-integration`. The tag stays. Until then, the epic stays open with that removal in its notes.
5. If the owner kept the `examples/` work of Task 1 step 1 on a scratch branch, file a bead under nga-col for a new topic. It starts from `petafab` and joins the queue, the order lists and the `CLAUDE.md` table.
6. `bd close` the epic after the push, or leave it open with the state in its notes when the owner holds the push.
