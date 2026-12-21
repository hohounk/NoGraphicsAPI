# NoGraphicsAPI fork of hohounk

This checkout is the one shared home for every change to NoGraphicsAPI that a
project of the owner needs.

The upstream coding rules apply to every change here:

@AGENTS.md

## Branches

`main` is a fast-forward mirror of `upstream/main`, and `petafab` one of
`upstream/petafab`. Each row of the table below that the replay order of
"Upstream sync" step 3 names is a patch queue on `main`, or on the topic
that its row names. `petafab`, `pr/16-device-diagnostics`, `plans` and `integration` are
not queue entries. A branch with no row is not part of the fork: a scratch or
spike branch, or a topic that left the queue and that the owner has not
deleted yet. Its tag `pre-wsi-sync/<topic>` keeps its old tip. An upstream sync
replays that queue onto the new `main` and rebuilds `integration` from the result. Between syncs, a topic
gains new commits only.

| Branch | Role | On an upstream sync |
|---|---|---|
| `main` | Mirror of `upstream/main`, at `6f5f336` or newer: it holds all of `upstream/petafab`, and Linux presents through upstream's `LinuxWindow`. Base of the queue. | Fast-forward only. No fork commits. |
| `petafab` | Mirror of `upstream/petafab`. Not the base and not a queue entry, see the end of "Upstream sync". | Fast-forward only. No fork commits. |
| `device-lost` | Lost-device reports from submit, the waits and the present fences, with the window test `test_device_lost_present` | Replay its commits onto `main`. |
| `validation-forwarding` | `DeviceDesc::validation`, and validation messages forwarded to the error callback | Replay its commits onto `main`. |
| `feature/nga-col.72-structured-errors` | `ErrorCategory`, `ErrorReport`, `set_error_report_callback`, and process-wide fallback `set_default_error_report_callback` (nga-col.72). Cut from `validation-forwarding`, because both topics touch `debug_callback`. | Replay its commits onto the replayed `validation-forwarding`. |
| `feature/nga-col.73-uint-clear-color` | `uint32x4` and `ColorAttachment::clear_uint` for unsigned integer color attachments (nga-col.73) | Replay its commits onto `main`. |
| `linux-wsi` | The nga-col.50 fix in the swapchain code, and the zero-extent window test `test_zero_extent` on `LinuxWindow` (nga-col.28) | Replay its commits onto `main`. |
| `pr/16-device-diagnostics` | Upstream PR #16, frozen at `a48f70e` | Does not move. Not a queue entry. Moves only when the owner takes a newer PR head. |
| `pr/16-fixes` | The PR #16 carry and the local fixes to it, with the window test `test_swapchain_maintenance_ext` | Replay the PR's code commits and the local fixes onto `main`. The frozen branch is not an ancestor of the result. |
| `clang-warnings` | Fixes for clang warnings on upstream lines under the gate flags (nga-col.2, nga-col.3) | Replay its commits onto `main`. Drop a commit that upstream has fixed in the meantime. |
| `debug-utils` | Object names and command labels through `VK_EXT_debug_utils`, in every build (nga-col.6, nga-col.8) | Replay its commits onto `main`. |
| `surface-formats` | One query of the surface formats, so a short driver list does not fail the swapchain setup (nga-col.5) | Replay its commits onto `main`. |
| `calibrated-timestamps` | `calibrate_timestamps`: paired GPU ticks and CPU nanoseconds through `VK_KHR_calibrated_timestamps` and Metal `sampleTimestamps` (nga-col.7) | Replay its commits onto `main`. |
| `feature/nga-col.57-fragment-barycentric` | Required `VK_KHR_fragment_shader_barycentric`, `fragmentShaderBarycentric` and `geometryShader` (nga-col.57). Cut from `calibrated-timestamps`, because both topics change the size of `enabled_device_extensions`. | Replay its commits onto the replayed `calibrated-timestamps`. |
| `feature/nga-col.70-memory-budget` | `get_memory_budget`: the Vulkan heap of a `MemoryType`, with its usage and budget through `VK_EXT_memory_budget` when the device offers it (nga-col.70). Cut from `feature/nga-col.57-fragment-barycentric`, because it also changes the size of `enabled_device_extensions`. | Replay its commits onto the replayed `feature/nga-col.57-fragment-barycentric`. |
| `imgui-backend` | Dear ImGui renderer backend `NoGraphicsAPI::ImGuiBackend` behind `NOGRAPHICSAPI_BUILD_IMGUI_BACKEND`, Vulkan only, and the SDL3 ImGui example on a `LinuxWindow` (nga-col.16) | Replay its commits onto `main`. |
| `plans` | Orphan branch with the specs and plans of the fork topics, in the worktree `.worktrees/plans` (nga-col.23) | Does not move. Not a queue entry. Never merges into a topic or `integration`. |
| `integration` | **Every consumer pins a commit SHA of this branch** | Rebuild from the new `main` by `--no-ff` merges of the queue, plus `CLAUDE.md` commits. The previous tip is tagged before the branch moves. |

## Rules

- Consumers pin a commit SHA of `integration` through CMake FetchContent,
  with no patch step. Never pin a branch name or a topic.
- Make every NoGraphicsAPI change in this checkout. Never edit a FetchContent
  copy such as `.deps/` of a consumer.
- This checkout stays on `integration`.
- A fix goes on its topic branch, in a worktree under `.worktrees/`. Give a
  new worktree its compile database, see "clangd" below. Then the
  topic merges into `integration` with `--no-ff`, in this checkout. A conflict
  in that merge is resolved on the topic and the merge is repeated: the next
  upstream sync drops `integration` and replays the topics, so a resolution
  that exists only on `integration` is lost. Commit only `CLAUDE.md` on
  `integration` directly. Check: this command prints nothing.

  ```bash
  git log --first-parent --no-merges main..integration -- . ':!CLAUDE.md'
  ```

  If it prints a commit, do not push. See "When a check fails".

- When a replay conflicts, keep upstream's API and edit the patch to match.
  Do not put back an API, a field, or a signature that the new `main` removed.
  Before the rebuilt `integration` is committed, `git diff main integration`
  is the whole fork and must not contain such an API.
- The unversioned hook `.git/hooks/pre-commit` rejects a commit with staged
  conflict markers. It covers every worktree. Do not bypass it with
  `--no-verify`. If the hook is missing, restore it from the notes of bead
  torus-fqx.5.11 in torus-engine.
- A new topic starts from `main`, gets its own branch, and joins the queue.
  A topic that fixes code that only another topic holds starts from that
  topic, as `pr/16-fixes` does.
- Write a spec or plan for a topic on the branch `plans`, in
  `.worktrees/plans`, not in the untracked `prompts/`. Commit each change,
  each task-specifier rewrite too, so that the plan keeps its history.
- Before you read code for a plan, create the worktree of the topic from
  its base branch. Read every anchor of the plan in that worktree: a
  function, a field, a test target. This checkout is on `integration`,
  which also holds the code of every other topic, so an anchor that you read
  here can be absent from the topic (nga-col.15).
- A consumer that needs a change starts an agent-deck session here:
  `agent-deck launch ~/katsepolygon/forks/NoGraphicsAPI -t "<title>" -c claude --message "<the change>"`.
  The consumer then moves its pin to the new `integration` SHA.
- A local build against this checkout uses
  `-DFETCHCONTENT_SOURCE_DIR_NOGRAPHICSAPI=<this checkout>`. Remove the
  override before a consumer records a pin.
- Never open a pull request or an issue on `sebbbi/NoGraphicsAPI`, and never
  push to `upstream`. The upstream push URL is `DISABLED` in this clone.
- A `git push` to `origin` needs the owner's yes. After an upstream sync the
  push is a force-with-lease of the rewritten branches. Push the
  `pins/integration-<sha>` tag first, in the same update, so pins that
  already exist stay fetchable.

## Gate

Run after each merge into `integration` and at every sync, from the root of
this checkout, in a session with `WAYLAND_DISPLAY` set:

```bash
test -n "$WAYLAND_DISPLAY" || echo "NO WAYLAND_DISPLAY: the window tests skip, and the gate fails"
B=$(mktemp -d /tmp/nga-gate.XXXX)
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
W=(test_zero_extent test_device_lost_present test_swapchain_maintenance_ext)
R=(test_startup_failures test_debug_utils "${W[@]}")
cmake -S . -B "$B/suite" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > "$B/suite.cfg" 2>&1 \
  && cmake --build "$B/suite" > "$B/suite.build" 2>&1 \
  && timeout -k 5 540 ctest --test-dir "$B/suite" --timeout 120 --no-tests=error > "$B/suite.ctest" 2>&1; echo "suite=$?"
cmake -S . -B "$B/rel" "${F[@]}" -DCMAKE_BUILD_TYPE=Release -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/rel.cfg" 2>&1 \
  && cmake --build "$B/rel" --target "${R[@]}" > "$B/rel.build" 2>&1 \
  && timeout -k 5 300 ctest --test-dir "$B/rel" -R "^($(IFS='|'; echo "${R[*]}"))" --timeout 120 --no-tests=error > "$B/rel.ctest" 2>&1; echo "release=$?"
cmake -S . -B "$B/ex" "${F[@]}" -DNOGRAPHICSAPI_BUILD_TESTS=OFF -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON -DNOGRAPHICSAPI_BUILD_IMGUI_BACKEND=ON > "$B/ex.cfg" 2>&1
cmake --build "$B/ex" -- -k 0 > "$B/ex.build" 2>&1; echo "examples=$?"; grep '^FAILED:' "$B/ex.build"
echo "example executables: $(find "$B/ex/examples" -type f -perm -u+x -name 'example_*' | wc -l)"
for t in test_presentation "${W[@]}"; do grep -Eq "Test +#[0-9]+: $t \.+ +Passed" "$B/suite.ctest" || echo "MISSING: $t in the suite"; done
for t in "${R[@]}"; do grep -Eq "Test +#[0-9]+: $t \.+ +Passed" "$B/rel.ctest" || echo "MISSING: $t in Release"; done
grep -E 'tests passed|Failed|\*\*\*' "$B/suite.ctest" "$B/rel.ctest"
tmp-rm "$B"
```

The gate passes when `suite=0`, `release=0` and `examples=0`, with no
`FAILED:` line, at least one example executable, and no `MISSING:` line.
`W` names the window tests of the fork, and a topic that adds one adds its
name there. A window test that skips prints no `Passed` line, so it fails
the gate: `test_zero_extent` runs on Wayland only, and the window tests
exist only when the configure finds Xlib, or wayland-client with
wayland-scanner and wayland-protocols (`cmake/NoGraphicsAPILinuxWindow.cmake`).
Without them, `NoGraphicsAPI_linux_window` and every window test vanish with
no error. `--no-tests=error` fails a `ctest` call that selects no test. The
examples build on Linux with `example_window_linux.cpp`, so no example
source fails.

The suite and the examples configure fetch imgui from GitHub. For an offline Gate, add
`-DFETCHCONTENT_SOURCE_DIR_IMGUI=<a v1.93.0-docking checkout>` to `F`. The examples build
needs SDL3 with its CMake config package for `example_imgui`.

The Release run exists because `assert_vk` is a no-op under `NDEBUG`, and the
first build has no `CMAKE_BUILD_TYPE`, so the window tests of `W` run there
too. `test_debug_utils` runs there, because `VK_EXT_debug_utils` must stay
on in builds with `NDEBUG`.

The upstream test `test_command_context` fails sometimes ("Timestamp readback
failed in batch 3"), also without the fork commits. If it is the only
failure, run the gate one more time. Record the flake in the notes of the bd
bead that drove the merge, or tell the owner when no bead exists. Do not fix
it here.

## When a check fails

- A failed gate blocks the push. A second `test_command_context` failure in
  a row counts as a failed gate. Fix the cause on its topic branch and merge
  the topic again. Before a push, the owner may instead undo the rebuild.
  The tag `pins/integration-<sha>` is the previous tip.
- A commit that the branch check prints belongs on a topic branch. Before a
  push, ask the owner to move it there. A sync drops it from `integration`
  unless the topic also has it. The tag keeps a pushed copy reachable.
- Never push past a failed check without the owner's yes.

## Upstream sync

1. `git fetch upstream`, then fast-forward `main` to `upstream/main` and
   `petafab` to `upstream/petafab`. If a branch does not fast-forward,
   upstream rewrote it: stop and ask the owner.
2. Tag the current `integration` tip as `pins/integration-<sha>` before the
   branch moves. The tag is what keeps already-published pins fetchable.
3. Replay the queue onto the new `main`, in this order: `device-lost`,
   `validation-forwarding`, `feature/nga-col.72-structured-errors`, `feature/nga-col.73-uint-clear-color`, `linux-wsi`, `pr/16-fixes`, `clang-warnings`, `debug-utils`, `surface-formats`,
   `calibrated-timestamps`, `feature/nga-col.57-fragment-barycentric`, `feature/nga-col.70-memory-budget`, `imgui-backend`.
   Replay code commits. Drop a commit whose tree change
   cancels out, such as a `CLAUDE.md` edit on a topic that does not carry
   that file. Resolve conflicts by the adaptation rule above. Record each
   resolution and its reason in the commit or merge message.
4. Replace `integration` with the new `main`. Merge the queue branches with
   `--no-ff` in the same order. Run the gate.
   No topic holds the code of another, apart from a branch that is cut from
   a topic, so two topics can conflict only in the merge into `integration`.
   Before the merges, run `git merge-tree --write-tree --name-only <a> <b>` for
   each pair of topics: it exits 1 on a conflict and names the files. Resolve
   such a conflict on one topic of the pair, in its worktree: a commit there
   moves its lines away from the lines of the other topic, as
   `validation-forwarding` does for `device-lost` and for `debug-utils`. When the
   two changes cannot be moved apart, cut the later topic from the earlier one,
   as `feature/nga-col.57-fragment-barycentric` is cut from
   `calibrated-timestamps`. Each merge message names each such conflict, the
   commit that holds its resolution and the reason. A merge into `integration`
   that still conflicts is aborted with `git merge --abort`, never resolved
   there (nga-col.33).
   This clone has `rerere.enabled`, and `gc.rerereResolved` is 3650 days. git
   replays a recorded resolution of an earlier replay. Check each file that
   rerere resolved against `git diff main -- <file>` before the commit. A
   resolution that brings back an API that `main` removed is wrong: run
   `git rerere forget <file>` and resolve by hand. After each merge and each
   replayed commit, `git rerere status` must print nothing.
5. Consumers move their pin to the new `integration` SHA.
6. Remove the scratch worktrees of the sync. For each one, make sure that
   `git -C <worktree> status --porcelain` prints nothing. Then run
   `git worktree remove <worktree>`. A tag or a branch must still hold its
   commit. Check: `git worktree list | grep 'detached HEAD'` prints nothing,
   apart from a worktree that the owner keeps on purpose.

The base is `main` since nga-col.74, when `upstream/main` took in all of
`upstream/petafab`. `petafab` stays a mirror only. If
`git merge-base --is-ancestor upstream/petafab upstream/main` exits 1 at a
sync, `upstream/petafab` holds commits that `main` lacks. Ask the owner before
a topic needs them or the base moves.

## clangd

clangd reads `compile_commands.json` from the nearest ancestor directory of
the open file. A worktree under `.worktrees/` without its own falls through
to the one of the main checkout, whose entries name the files of the main
checkout. Then clangd resolves every include against the wrong tree. Give
the main checkout and every worktree its own. Run this from the root of
that checkout. Upstream's `.gitignore` already ignores `/build*/` and
`/compile_commands.json`.

```bash
F=(-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi")
cmake -S . -B build-clangd "${F[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=ON > /tmp/nga-clangd.cfg 2>&1 \
  && ln -sfn build-clangd/compile_commands.json compile_commands.json; echo "clangd=$?"
```

The configure step is enough. No build is needed. Run it again when a
change to a `CMakeLists.txt` adds or removes a source file. Check: this
command prints nothing. `clangd --check` also reports failed refactoring
tweaks as errors, and the pattern keeps only the diagnostics.

```bash
clangd --check=src/NoGraphicsAPI.cpp 2>&1 | grep -E '^E\[[^]]*\] \['
```

## Issue tracking

This project uses **bd** (beads). The database is `nga` on the shared Dolt
server (`bd dolt show`). `git config --local beads.role maintainer` is set in
this clone. Without that role, bd sends new beads to `~/.beads-planning`.

Issues live in that database. `.beads/` is local to this clone
(`.git/info/exclude`), so it never reaches a pull request. `.beads/issues.jsonl`
is a passive export, not the source of truth.

`bd dolt show` lists remotes. The list is empty: this repo has no beads sync,
and `bd dolt push` fails. Do not point `sync.remote` at `origin`. That remote
is the public fork.

## Bead epics
File every new bead except a top-level epic under one of these (`bd create --parent`), or under one of their sub-epics (`bd children <epic>`).
If nothing fits, use the triage epic, `bd config get custom.filing.triage-epic`. A child inherits the `theme:` label on create.

| id | theme | label |
|----|-------|-------|
| nga-col | Triage — unclassified, needs placing | theme:triage |

The rules are in `~/.claude/CLAUDE.md` under `## Filing Beads`. An orphan lands in triage through the `on_create` hook, and the daily `beads-hygiene` sweep reports what the hook missed.
