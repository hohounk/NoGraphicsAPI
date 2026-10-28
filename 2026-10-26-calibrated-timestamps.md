# Calibrated Timestamps Implementation Plan

> **For agentic workers:** Execution is tracked in bd (beads), not by checkbox state: convert this plan's tasks to a bd epic with child tasks (`bd create --parent`, `bd dep add` for ordering), then work it via `bd ready` / `bd update <id> --claim` / `bd close`. Every task goes through Execution Handoff step 6. A stale task gets a fresh `task-specifier` first. Every dispatched task then gets a fresh `implementer` (Agent tool). The checkbox (`- [ ]`) syntax below is for human readability.

**Goal:** Give a client one call that returns a GPU timestamp tick and a host clock time taken at the same moment, so torus-engine can emit periodic Tracy GPU calibration events and the GPU zones of a long capture stay aligned with the CPU frames instead of drifting from a one-time alignment.

**Rejected alternatives:**
- `bool calibrate_timestamps(Device*, uint64*, uint64*)` with out-params: the header exposes optional extensions as `DeviceCaps` flags and returns small structs, and no function in it fills a pointer on return.
- `max_deviation_ns` in the result: Tracy does not consume it, and Metal has no equivalent.
- A caller-chosen host time domain: AGENTS.md asks for one fixed feature set.
- `CLOCK_MONOTONIC_RAW` on Linux: what Tracy's own Vulkan backend uses, but not what `std::chrono::steady_clock` reads. The owner chose `CLOCK_MONOTONIC` on 2026-10-26.
- Coupling the call to `DeviceDesc::timestamp_query_count`: calibration is harmless without timestamps and the coupling adds a branch.

**Architecture:** A new `DeviceCaps::calibrated_timestamps` flag, a `TimestampCalibration {gpu_ticks, cpu_ns}` struct and `calibrate_timestamps(Device*)` next to `read_timestamps`. Vulkan detects `VK_KHR_calibrated_timestamps` (or the EXT) during candidate inspection, requires the device domain plus the platform host domain, enables the extension and loads `vkGetCalibratedTimestampsKHR`. Metal wraps `sampleTimestamps:gpuTimestamp:`. One test samples twice around a GPU marker and checks the host domain, the ordering and the period.

**Tech Stack:** C++20, Vulkan 1.4 header 357 (`VK_KHR_calibrated_timestamps`), Metal 4, CMake + CTest, clang++ with libc++ for the gate.

**Spec:** `/home/hoho/katsepolygon/forks/NoGraphicsAPI/prompts/2026-10-26-calibrated-timestamps-design.md`

**Detail horizon:** Both tasks carry full TDD depth. No task is tapered, so no `task-specifier` dispatch is expected.

No `Suite:` is declared. The repository has no runner. The implementer builds the tests it names in a scratch build directory and the orchestrator runs the Gate from the fork's `CLAUDE.md` after the last commit. Self-Review item 7 (rehearsal) is skipped for that reason.

**Repository notes (this fork, overrides the skill defaults):**
- This plan and its spec live in `prompts/`, which `.git/info/exclude` keeps out of git. Nothing commits them. The fork diff against `main` holds code, tests and the two support documents only. Execution Handoff steps 1 and 2 (main-checkout guard, plan commit, `Spec-base` stamp) therefore do not run. `Spec-base` is the tip of `main`, which the topic branch is cut from.
- The branch is the topic `calibrated-timestamps`, cut from `main`, in the worktree `.worktrees/calibrated-timestamps`. The fork's `CLAUDE.md` names topic branches by topic, not `feature/<id>`.
- The bead `nga-col.7` is the epic. Its two children are the tasks below.
- This session does not merge into `integration` and does not push. The parent agent-deck session merges with `--no-ff` and adds the queue row to `CLAUDE.md`. Execution Handoff step 10 therefore ends with the branch kept and its tip SHA reported in the notes of `nga-col.7`.

## Global Constraints

- AGENTS.md rules apply: no C++ standard library headers, our own `uint32`/`uint64`, no `auto`, designated initializers with named fields, no lambdas, no trivial wrappers, 160-column lines, asserts for programmer errors and no checks after initialization.
- Keep upstream's API. Add fields and functions, never change an existing signature except `inspect_candidate`, which is file-local.
- The Linux host clock is `CLOCK_MONOTONIC`. The Windows host clock is `QueryPerformanceCounter` scaled to nanoseconds with the seconds and remainder split. The Apple CPU value is the `sampleTimestamps:` CPU timestamp, already in nanoseconds.
- Prefer `VK_KHR_calibrated_timestamps`. Fall back to `VK_EXT_calibrated_timestamps`. Both enums are aliases, so one domain-check path serves both.
- The device is never rejected for a missing calibration extension or domain. The cap turns off instead.
- Every build and test command runs from the worktree root `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps` with a scratch build directory from `mktemp -d /tmp/nga-cal.XXXX`. Remove it with `tmp-rm <dir>` at the end of the task. `rm -rf` is denied on this host.
- Build flags for every scratch build: `-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF`.
- The upstream test `test_command_context` is a known flake ("Timestamp readback failed in batch 3"). One failure of it alone is not a finding. Record it in the bead notes.
- Commit messages: conventional commits, scope `vulkan`, `metal`, `api` or `docs`, with `(nga-col.7)` at the end of the subject, matching the `debug-utils` topic. End with the attribution lines the session carries.

---

### Task 1: Public API, Vulkan backend, test and Vulkan docs

**Status:** specified
**Spec-base:** ffd9f2ab6b7442dcfbe0cb0051d84d0edb078d89

**Deliverable:** `calibrate_timestamps(Device*)` is declared in the public header, implemented on Vulkan through `VK_KHR_calibrated_timestamps` or the EXT, covered by `test_timestamp_calibration`, and documented in `docs/vulkan-support.md`.

**Acceptance criteria:**
- `test_timestamp_calibration` passes on the host RTX 3090 (NVIDIA) and reports `Timestamp calibration: 0 failures`.
- The test exits 77 on a device whose `DeviceCaps::calibrated_timestamps` is false.
- `test_api` still compiles with the new `static_assert` on the signature of `calibrate_timestamps`.
- `test_startup_failures` still passes, which shows the device creation path still works with an eighth extension slot and the new candidate field. (`test_debug_utils` exists only on the `debug-utils` topic; the owner dropped it from this criterion on 2026-10-26. The Gate on `integration` runs it after the merge.)
- With `VK_KHR_calibrated_timestamps` hidden from the device (not testable without a layer; the review reads the code), `DeviceCaps::calibrated_timestamps` is false and the call returns zeros.
- `docs/vulkan-support.md` names the extension, the host clock per platform and the cap.

**Files:**
- Modify: `include/NoGraphicsAPI/NoGraphicsAPI.hpp` (`DeviceCaps` after `timestamp_period_ns`; new struct after `struct DeviceInit`; new function after `read_timestamps`)
- Modify: `src/NoGraphicsAPI.cpp` (`host_time_domain` after `max_device_extensions`; last member of `DeviceFunctions`; `Device` after `timestamp_query_count`; `Candidate` after `khr_swapchain_maintenance1`; `inspect_candidate` signature, its domain query and its one call in `create_device`; `enabled_device_extensions`, the function loads and `state->caps` in `create_device`; new function between `read_timestamps` and `begin_commands`)
- Create: `tests/timestamp_calibration_test.cpp`
- Modify: `tests/CMakeLists.txt` (after the `test_texture_alias` block; this branch has no `test_device_info` or `test_debug_utils` block)
- Modify: `tests/api_test.cpp` (one `using` and one `static_assert` next to `WriteTimestampFunction`)
- Modify: `docs/vulkan-support.md` (timestamp paragraph in "Submission, presentation, and lifetime")

**Interfaces:**
- Consumes: `template<typename T> T load_instance_proc(VkInstance, const char*)` and `load_device_proc(VkDevice, const char*)` (source: existing, `src/NoGraphicsAPI.cpp`).
- Consumes: `bool has_name(Span<const VkExtensionProperties>, const char*)` (source: existing).
- Consumes: `Error inspect_candidate(VkPhysicalDevice, VkSurfaceKHR, bool, bool, const DeviceDesc&, Candidate&)` (source: existing; this task adds a leading `VkInstance` parameter).
- Consumes: `write_timestamp`, `read_timestamps`, `create_timeline_semaphore`, `wait_timeline`, `submit`, `create_command_pool`, `begin_commands`, `end_commands` (source: existing public API).
- Produces: `struct TimestampCalibration { uint64 gpu_ticks = 0; uint64 cpu_ns = 0; };` in namespace `gpu`.
- Produces: `[[nodiscard]] TimestampCalibration calibrate_timestamps(Device* device) noexcept;` in namespace `gpu`.
- Produces: `bool DeviceCaps::calibrated_timestamps` (default false), declared directly after `timestamp_period_ns` so designated initializers in both backends place it between `.timestamp_period_ns` and `.sub_texel_precision_bits`.
- Produces: `PFN_vkGetCalibratedTimestampsKHR DeviceFunctions::get_calibrated_timestamps` (Vulkan internal), `const char* Candidate::calibrated_timestamps_extension` (Vulkan internal).

**Assumptions:**
- A1: `enabled_device_extensions` in `create_device` is declared with size 7 and every slot can be used at once (source: `src/NoGraphicsAPI.cpp`, the `const char* enabled_device_extensions[7]{};` line; 7 names can be appended).
- A2: `inspect_candidate` has one caller, inside the physical-device loop of `create_device`, and that caller has `state->instance` in scope (source: `grep -n 'inspect_candidate(' src/NoGraphicsAPI.cpp` prints the definition and one call).
- A3: `state->caps` is assigned after the `state->fn.*` loads in `create_device`, so `.calibrated_timestamps = state->fn.get_calibrated_timestamps != nullptr` reads the loaded pointer (source: fn loads at the `state->fn.write_sampler_descriptors = ...` block, caps assignment later in the same function).
- A4: The host RTX 3090 and the RADV device both advertise `VK_KHR_calibrated_timestamps` and `VK_EXT_calibrated_timestamps` (source: `vulkaninfo` on 2026-10-26, four hits).
- A5: The system Vulkan header is version 357 and declares `VkCalibratedTimestampInfoKHR`, `PFN_vkGetCalibratedTimestampsKHR`, `PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR`, `VK_TIME_DOMAIN_DEVICE_KHR`, `VK_TIME_DOMAIN_CLOCK_MONOTONIC_KHR` and `VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR` (source: `/usr/include/vulkan/vulkan_core.h`, checked 2026-10-26).
- A6: `tests/debug_utils_test.cpp` shows the test pattern this repo uses: a `check(bool, const char*)` helper that counts `failures`, `create_device()` with a 77 exit on `Error::unsupported`, `submit` with a `completion` timeline point and `wait_timeline` (source: existing test).
  - absorbed: `tests/debug_utils_test.cpp` does not exist at ffd9f2a (it lives on the `debug-utils` topic only). The same pattern exists on this branch: `check(bool, const char*)` counting `failures` and a final `%u failures` line in `tests/startup_failures_test.cpp`, a 77 exit on `Error::unsupported` in `tests/timeline_retirement_test.cpp`, and `submit` with `.completion` plus `wait_timeline` in `tests/command_context_test.cpp`. The test file content is unchanged.
- A7: On this branch `create_device` appends at most 7 device extension names at once: descriptor heap, device address commands, untyped pointers, unified image layouts and mesh shader, plus swapchain and swapchain maintenance1 on a windowed Win32 device. A Linux device appends at most 5. The calibrated-timestamps name makes 8, so the array grows to `[8]` (source: the `enabled_device_extensions[enabled_device_extension_count++]` lines in `create_device`).
- A8: `test_startup_failures` compiles the backend into itself (`#include "../src/NoGraphicsAPI.cpp"` in `tests/startup_failures_test.cpp`), so it exercises the changed `inspect_candidate` and `create_device`. `test_debug_utils` does not exist on this branch: `grep -rn debug_utils tests/` prints nothing. The steps build and run `test_startup_failures` only. The acceptance criterion that names `test_debug_utils` cannot be met on this branch and goes to the user.
- A9: A build of ffd9f2a with the Global Constraints flags prints exactly one warning for the targets this task builds: `-Wsign-conversion`, `implicit conversion changes signedness: 'int' to 'VkQueueFlags'`, in `inspect_candidate` (source: scratch build on 2026-10-26). It is inherited, and step 6 excludes it by its text.
- A10: On the host RTX 3090, `CLOCK_MONOTONIC_RAW` and `CLOCK_MONOTONIC` differ by about 9.7 ms, and the driver lists `VK_TIME_DOMAIN_CLOCK_MONOTONIC_RAW_KHR`, so mutant 7(a) keeps the cap on and fails the 1 ms domain check (source: scratch run on 2026-10-26).

- [ ] **Step 1: Write the failing test**

Create `tests/timestamp_calibration_test.cpp`:

```cpp
#include <NoGraphicsAPI/NoGraphicsAPI.hpp>

#include <stdio.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

namespace
{
uint32 failures = 0;

void check(bool condition, const char* message) noexcept
{
    if (condition) return;
    fprintf(stderr, "FAILED: %s\n", message);
    ++failures;
}

// The host clock that calibrate_timestamps names, in nanoseconds. Zero on a platform where the test does not check the domain.
uint64 host_clock_ns() noexcept
{
#if defined(_WIN32)
    LARGE_INTEGER counter{};
    LARGE_INTEGER frequency{};
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    const uint64 ticks = static_cast<uint64>(counter.QuadPart);
    const uint64 rate = static_cast<uint64>(frequency.QuadPart);
    return ticks / rate * 1000000000ull + ticks % rate * 1000000000ull / rate;
#elif defined(__linux__)
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return static_cast<uint64>(now.tv_sec) * 1000000000ull + static_cast<uint64>(now.tv_nsec);
#else
    return 0;
#endif
}

void sleep_ms(uint32 milliseconds) noexcept
{
#if defined(_WIN32)
    Sleep(milliseconds);
#else
    const timespec duration{.tv_sec = 0, .tv_nsec = static_cast<long>(milliseconds) * 1000000};
    nanosleep(&duration, nullptr);
#endif
}
} // namespace

int main()
{
    const gpu::DeviceInit init = gpu::create_device({.timestamp_query_count = 1});
    if (init.error == gpu::Error::unsupported)
    {
        printf("SKIP: required Vulkan device features are unavailable.\n");
        return 77;
    }
    check(init.device != nullptr, "device creation succeeds");
    if (!init.device) return 1;
    const gpu::DeviceCaps& caps = gpu::get_device_caps(init.device);
    if (!caps.calibrated_timestamps || caps.timestamp_period_ns == 0.0f)
    {
        printf("SKIP: calibrated timestamps are unavailable on this device.\n");
        gpu::destroy_device(init.device);
        return 77;
    }

    const gpu::TimestampCalibration first = gpu::calibrate_timestamps(init.device);
    const uint64 host_now = host_clock_ns();
    check(first.gpu_ticks != 0 && first.cpu_ns != 0, "a supported device returns a nonzero pair");
    if (host_now != 0)
    {
        const uint64 domain_gap = host_now > first.cpu_ns ? host_now - first.cpu_ns : first.cpu_ns - host_now;
        check(domain_gap < 1000000, "cpu_ns is on the named host clock, within 1 ms of a direct read");
        if (domain_gap >= 1000000)
            fprintf(stderr, "  cpu_ns %llu, host clock %llu\n", static_cast<unsigned long long>(first.cpu_ns), static_cast<unsigned long long>(host_now));
    }

    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(init.device);
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    uint64 marker = 0;
    gpu::write_timestamp(commands, &marker);
    gpu::end_commands(commands);
    gpu::CommandBuffer* const submitted[]{commands};
    gpu::submit(init.device, {.commands = submitted, .completion = {.semaphore = timeline, .value = 1}});
    gpu::wait_timeline({.semaphore = timeline, .value = 1});
    sleep_ms(20);
    const gpu::TimestampCalibration second = gpu::calibrate_timestamps(init.device);
    gpu::read_timestamps(pool);

    check(second.cpu_ns > first.cpu_ns, "the host clock advances between samples");
    check(second.gpu_ticks > first.gpu_ticks, "the GPU clock advances between samples");
    check(marker != 0 && first.gpu_ticks <= marker && marker <= second.gpu_ticks, "a GPU marker written between two samples lies between their GPU ticks");
    const double gpu_delta_ns = static_cast<double>(second.gpu_ticks - first.gpu_ticks) * static_cast<double>(caps.timestamp_period_ns);
    const double cpu_delta_ns = static_cast<double>(second.cpu_ns - first.cpu_ns);
    const double period_error = gpu_delta_ns > cpu_delta_ns ? gpu_delta_ns - cpu_delta_ns : cpu_delta_ns - gpu_delta_ns;
    check(period_error <= cpu_delta_ns * 0.1, "GPU delta times the period is within 10 percent of the CPU delta");
    if (failures)
    {
        fprintf(stderr, "  gpu ticks %llu -> %llu (period %f ns), marker %llu, cpu ns %llu -> %llu\n",
                static_cast<unsigned long long>(first.gpu_ticks), static_cast<unsigned long long>(second.gpu_ticks),
                static_cast<double>(caps.timestamp_period_ns), static_cast<unsigned long long>(marker),
                static_cast<unsigned long long>(first.cpu_ns), static_cast<unsigned long long>(second.cpu_ns));
    }

    gpu::wait_idle(init.device);
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(init.device);
    printf("Timestamp calibration: %u failures\n", failures);
    return failures ? 1 : 0;
}
```

Register it in `tests/CMakeLists.txt`. Replace these three lines, which close the `test_texture_alias` block and occur once:

```cmake
add_test(NAME test_texture_alias COMMAND test_texture_alias)
set_tests_properties(test_texture_alias PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
```

with:

```cmake
add_test(NAME test_texture_alias COMMAND test_texture_alias)
set_tests_properties(test_texture_alias PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")

add_executable(test_timestamp_calibration timestamp_calibration_test.cpp)
NoGraphicsAPI_disable_exceptions(test_timestamp_calibration)
target_link_libraries(test_timestamp_calibration PRIVATE NoGraphicsAPI::NoGraphicsAPI)
add_test(NAME test_timestamp_calibration COMMAND test_timestamp_calibration)
set_tests_properties(test_timestamp_calibration PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 60 FAIL_REGULAR_EXPRESSION "Validation Error;NoGraphicsAPI validation:")
```

The blank line that follows the old block, before `if(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")`, stays.

In `tests/api_test.cpp`, replace the line

```cpp
using WriteTimestampFunction = void (*)(gpu::CommandBuffer*, uint64*, gpu::Stage) noexcept;
```

with

```cpp
using WriteTimestampFunction = void (*)(gpu::CommandBuffer*, uint64*, gpu::Stage) noexcept;
using CalibrateTimestampsFunction = gpu::TimestampCalibration (*)(gpu::Device*) noexcept;
```

and replace the line

```cpp
static_assert(gpu::detail::is_same_v<decltype(&gpu::write_timestamp), WriteTimestampFunction>);
```

with

```cpp
static_assert(gpu::detail::is_same_v<decltype(&gpu::write_timestamp), WriteTimestampFunction>);
static_assert(gpu::detail::is_same_v<decltype(&gpu::calibrate_timestamps), CalibrateTimestampsFunction>);
```

- [ ] **Step 2: Run the build to verify it fails**

The scratch build directory must survive into later Bash calls, so its path goes into `/tmp/nga-cal-task1.path`. Every later step reads it back.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(mktemp -d /tmp/nga-cal.XXXX); echo "$B" > /tmp/nga-cal-task1.path; echo "$B"
cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/cfg.log" 2>&1; echo cfg=$?
cmake --build "$B" --target test_timestamp_calibration test_api > "$B/red.log" 2>&1; echo build=$?
grep -cE "no member named 'calibrated_timestamps'|no member named 'calibrate_timestamps'|no type named 'TimestampCalibration'" "$B/red.log"
```

Expected: `cfg=0`, `build=1`, and a count of at least 1 (7 on the host). Before this task the header has none of the three names, so `timestamp_calibration_test.cpp` does not compile. After step 3 the same grep prints `0` and step 6 prints `build=0`.

- [ ] **Step 3: Declare the API in the header**

In `include/NoGraphicsAPI/NoGraphicsAPI.hpp`, replace the line

```cpp
    float timestamp_period_ns = 0.0f; // Nanoseconds per timestamp tick; zero when profiling is unavailable.
```

with

```cpp
    float timestamp_period_ns = 0.0f; // Nanoseconds per timestamp tick; zero when profiling is unavailable.
    bool calibrated_timestamps = false; // calibrate_timestamps returns a real pair. False when the backend lacks the extension or a time domain.
```

Replace

```cpp
struct DeviceInit
{
    Device* device = nullptr;
    Error error = Error::none;
};
```

with

```cpp
struct DeviceInit
{
    Device* device = nullptr;
    Error error = Error::none;
};

struct TimestampCalibration
{
    uint64 gpu_ticks = 0; // Same clock as write_timestamp results.
    uint64 cpu_ns = 0; // Linux: CLOCK_MONOTONIC. Windows: QueryPerformanceCounter scaled to nanoseconds. Apple: the Metal CPU timestamp in nanoseconds.
};
```

Replace the line

```cpp
void read_timestamps(CommandPool* pool) noexcept;
```

with

```cpp
void read_timestamps(CommandPool* pool) noexcept;
// Samples the GPU timestamp clock and the host clock at one moment. Zeros when DeviceCaps::calibrated_timestamps is false.
[[nodiscard]] TimestampCalibration calibrate_timestamps(Device* device) noexcept;
```

- [ ] **Step 4: Vulkan backend, part 1: constant, function table, device state, candidate**

In `src/NoGraphicsAPI.cpp`. Every old text below occurs exactly once in the file.

(a) In the anonymous namespace near the top, replace the line

```cpp
constexpr uint32 max_device_extensions = 512;
```

with

```cpp
constexpr uint32 max_device_extensions = 512;
#if defined(_WIN32)
constexpr VkTimeDomainKHR host_time_domain = VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR;
#else
constexpr VkTimeDomainKHR host_time_domain = VK_TIME_DOMAIN_CLOCK_MONOTONIC_KHR;
#endif
```

(b) In `struct DeviceFunctions`, replace its last member line

```cpp
    PFN_vkCmdCopyImageToMemoryKHR cmd_copy_image_to_memory = nullptr;
```

with

```cpp
    PFN_vkCmdCopyImageToMemoryKHR cmd_copy_image_to_memory = nullptr;
    // Null without VK_KHR_calibrated_timestamps or VK_EXT_calibrated_timestamps.
    PFN_vkGetCalibratedTimestampsKHR get_calibrated_timestamps = nullptr;
```

(c) In `struct Device`, replace the line

```cpp
    uint32 timestamp_query_count = 0;
```

with

```cpp
    uint32 timestamp_query_count = 0;
#if defined(_WIN32)
    uint64 host_clock_frequency = 1; // QueryPerformanceFrequency, for calibrate_timestamps.
#endif
```

(d) In `struct Candidate`, replace the line

```cpp
    bool khr_swapchain_maintenance1 = false;
```

with

```cpp
    bool khr_swapchain_maintenance1 = false;
    const char* calibrated_timestamps_extension = nullptr; // Enabled when the device and host time domains are both available.
```

(e) Replace the two signature lines of `inspect_candidate`

```cpp
Error inspect_candidate(VkPhysicalDevice physical_device, VkSurfaceKHR surface, bool khr_surface_maintenance1, bool ext_surface_maintenance1,
                        const DeviceDesc& desc, Candidate& output) noexcept
```

with

```cpp
Error inspect_candidate(VkInstance instance, VkPhysicalDevice physical_device, VkSurfaceKHR surface, bool khr_surface_maintenance1,
                        bool ext_surface_maintenance1, const DeviceDesc& desc, Candidate& output) noexcept
```

and replace its one call, in the physical-device loop of `create_device`,

```cpp
        error = inspect_candidate(physical_device, state->surface, khr_surface_maintenance1, ext_surface_maintenance1, desc, candidate);
```

with

```cpp
        error = inspect_candidate(state->instance, physical_device, state->surface, khr_surface_maintenance1, ext_surface_maintenance1, desc, candidate);
```

(f) Inside `inspect_candidate`, replace the two lines

```cpp
    if (result.properties.apiVersion < VK_API_VERSION_1_4)
        return Error::unsupported;
```

with

```cpp
    if (result.properties.apiVersion < VK_API_VERSION_1_4)
        return Error::unsupported;

    const bool khr_calibrated_timestamps = has_name({extensions, extension_count}, VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME);
    const bool ext_calibrated_timestamps = !khr_calibrated_timestamps && has_name({extensions, extension_count}, VK_EXT_CALIBRATED_TIMESTAMPS_EXTENSION_NAME);
    if (khr_calibrated_timestamps || ext_calibrated_timestamps)
    {
        const PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR get_time_domains = load_instance_proc<PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR>(
            instance, khr_calibrated_timestamps ? "vkGetPhysicalDeviceCalibrateableTimeDomainsKHR" : "vkGetPhysicalDeviceCalibrateableTimeDomainsEXT");
        VkTimeDomainKHR domains[8]{};
        uint32 domain_count = 8;
        bool device_domain = false;
        bool host_domain = false;
        if (get_time_domains && get_time_domains(physical_device, &domain_count, domains) == VK_SUCCESS)
        {
            for (uint32 index = 0; index < domain_count; ++index)
            {
                device_domain = device_domain || domains[index] == VK_TIME_DOMAIN_DEVICE_KHR;
                host_domain = host_domain || domains[index] == host_time_domain;
            }
        }
        if (device_domain && host_domain)
            result.calibrated_timestamps_extension =
                khr_calibrated_timestamps ? VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME : VK_EXT_CALIBRATED_TIMESTAMPS_EXTENSION_NAME;
    }
```

The spec defines four time domains, so eight slots never return `VK_INCOMPLETE`.

- [ ] **Step 5: Vulkan backend, part 2: enable, load, cap, function**

Still in `src/NoGraphicsAPI.cpp`. Every old text below occurs exactly once in the file.

(a) In `create_device`, replace the line

```cpp
    const char* enabled_device_extensions[7]{};
```

with

```cpp
    const char* enabled_device_extensions[8]{};
```

(b) Replace the line

```cpp
    enabled_device_extensions[enabled_device_extension_count++] = VK_EXT_MESH_SHADER_EXTENSION_NAME;
```

with

```cpp
    enabled_device_extensions[enabled_device_extension_count++] = VK_EXT_MESH_SHADER_EXTENSION_NAME;
    if (selected.calibrated_timestamps_extension) enabled_device_extensions[enabled_device_extension_count++] = selected.calibrated_timestamps_extension;
```

(c) The device function loads end with an `else` block that loads `vkCmdDrawMeshTasksIndirectEXT` and creates the buffer map. Replace its last two lines

```cpp
        state->buffer_map = new detail::BufferAddressMap{};
    }
```

with

```cpp
        state->buffer_map = new detail::BufferAddressMap{};
    }
    if (selected.calibrated_timestamps_extension)
    {
        state->fn.get_calibrated_timestamps = load_device_proc<PFN_vkGetCalibratedTimestampsKHR>(state->device,
            strcmp(selected.calibrated_timestamps_extension, VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME) == 0
                ? "vkGetCalibratedTimestampsKHR" : "vkGetCalibratedTimestampsEXT");
#if defined(_WIN32)
        LARGE_INTEGER frequency{};
        QueryPerformanceFrequency(&frequency);
        state->host_clock_frequency = static_cast<uint64>(frequency.QuadPart);
#endif
    }
```

The blank line and the `if (presentation)` block that follow stay.

(d) In the `state->caps = { ... };` initializer, replace the line

```cpp
        .timestamp_period_ns = selected.properties.limits.timestampPeriod,
```

with

```cpp
        .timestamp_period_ns = selected.properties.limits.timestampPeriod,
        .calibrated_timestamps = state->fn.get_calibrated_timestamps != nullptr,
```

(e) `void read_timestamps(CommandPool* pool) noexcept` is followed by a blank line and `begin_commands`. Replace the line

```cpp
CommandBuffer* begin_commands(CommandPool* pool) noexcept
```

with

```cpp
TimestampCalibration calibrate_timestamps(Device* device) noexcept
{
    assert(device && "calibrate_timestamps called with a null device");
    if (!device->fn.get_calibrated_timestamps) return {};
    const VkCalibratedTimestampInfoKHR infos[2]{
        {.sType = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, .timeDomain = VK_TIME_DOMAIN_DEVICE_KHR},
        {.sType = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, .timeDomain = host_time_domain},
    };
    uint64 timestamps[2]{};
    uint64 max_deviation = 0;
    if (device->fn.get_calibrated_timestamps(device->device, 2, infos, timestamps, &max_deviation) != VK_SUCCESS) return {};
#if defined(_WIN32)
    const uint64 rate = device->host_clock_frequency;
    timestamps[1] = timestamps[1] / rate * 1000000000ull + timestamps[1] % rate * 1000000000ull / rate;
#endif
    return {.gpu_ticks = timestamps[0], .cpu_ns = timestamps[1]};
}

CommandBuffer* begin_commands(CommandPool* pool) noexcept
```

- [ ] **Step 6: Build and run the tests to verify they pass**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(cat /tmp/nga-cal-task1.path); echo "$B"
cmake --build "$B" --target test_timestamp_calibration test_api test_startup_failures > "$B/green.log" 2>&1; echo build=$?
grep 'warning:' "$B/green.log" | grep -vc "'int' to 'VkQueueFlags'"
ctest --test-dir "$B" -R '^test_(timestamp_calibration|api|startup_failures)$' --timeout 120 2>&1 | tail -8
```

Expected: `build=0` (step 2 printed `build=1`), the new-warning count is `0`, and ctest prints `100% tests passed, 0 tests failed out of 3`. The only warning the build prints is the inherited `-Wsign-conversion` line of assumption A9. `test_debug_utils` does not exist on this branch (assumption A8), so it is not built or run. Run the calibration test once more directly to see its line:

```bash
B=$(cat /tmp/nga-cal-task1.path); "$B/tests/test_timestamp_calibration"; echo exit=$?
```

Expected: `Timestamp calibration: 0 failures` and `exit=0`. Before step 3 the binary did not exist.

- [ ] **Step 7: Prove the assertions with mutants**

Each call must print `KILLED` on its first line. Run each from the worktree root with a 600000 ms Bash timeout.

(a) A wrong host domain. Swap `CLOCK_MONOTONIC` for `CLOCK_MONOTONIC_RAW` on the library side. The two clocks share a rate but differ by an offset that grows with uptime, about 9.7 ms on the host (assumption A10), so the 1 ms domain check goes red. If this one prints `SURVIVED`, the offset on this host has fallen below 1 ms: report that in the task notes and treat it as a pass of the harness, not of the mutant.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(cat /tmp/nga-cal-task1.path)
bash ~/.claude/skills/writing-plans/mutate.sh --run "cmake --build $B --target test_timestamp_calibration > /dev/null 2>&1 && $B/tests/test_timestamp_calibration" \
    --expect '^FAILED: cpu_ns is on the named host clock' \
    --edit src/NoGraphicsAPI.cpp 'constexpr VkTimeDomainKHR host_time_domain = VK_TIME_DOMAIN_CLOCK_MONOTONIC_KHR;' 'constexpr VkTimeDomainKHR host_time_domain = VK_TIME_DOMAIN_CLOCK_MONOTONIC_RAW_KHR;'
```

(b) Swapped domains. Return the host time as `gpu_ticks` and the device time as `cpu_ns`. The domain check and the marker check go red.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(cat /tmp/nga-cal-task1.path)
bash ~/.claude/skills/writing-plans/mutate.sh --run "cmake --build $B --target test_timestamp_calibration > /dev/null 2>&1 && $B/tests/test_timestamp_calibration" \
    --expect '^FAILED: a GPU marker written between two samples' \
    --edit src/NoGraphicsAPI.cpp '    return {.gpu_ticks = timestamps[0], .cpu_ns = timestamps[1]};' '    return {.gpu_ticks = timestamps[1], .cpu_ns = timestamps[0]};'
```

(c) The cap lies. Return zeros while the pointer is loaded: the test then runs on a device that returns zeros, and the nonzero-pair check goes red.

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(cat /tmp/nga-cal-task1.path)
bash ~/.claude/skills/writing-plans/mutate.sh --run "cmake --build $B --target test_timestamp_calibration > /dev/null 2>&1 && $B/tests/test_timestamp_calibration" \
    --expect '^FAILED: a supported device returns a nonzero pair' \
    --edit src/NoGraphicsAPI.cpp '    if (!device->fn.get_calibrated_timestamps) return {};' '    if (device->fn.get_calibrated_timestamps) return {};'
```

- [ ] **Step 8: Document the Vulkan behavior**

In `docs/vulkan-support.md`, in the paragraph of "Submission, presentation, and lifetime" that starts with `` `write_timestamp(commands, cpu_destination)` ``, replace the line

```
Timestamp storage follows command-pool reuse and destruction.
```

with

```
Timestamp storage follows command-pool reuse and destruction.
`calibrate_timestamps(device)` returns one GPU tick and one host time sampled together through `VK_KHR_calibrated_timestamps`
or `VK_EXT_calibrated_timestamps`. The host clock is `CLOCK_MONOTONIC` on Linux and `QueryPerformanceCounter`, scaled to nanoseconds,
on Windows. `DeviceCaps::calibrated_timestamps` is false, and the call returns zeros, when the extension or one of the two time domains is missing.
```

Verify: `grep -c 'calibrate_timestamps(device)' docs/vulkan-support.md` prints `1`. Before this step it prints `0`.

- [ ] **Step 9: Commit**

```bash
cd /home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps
B=$(cat /tmp/nga-cal-task1.path)
git add include/NoGraphicsAPI/NoGraphicsAPI.hpp src/NoGraphicsAPI.cpp tests/timestamp_calibration_test.cpp tests/CMakeLists.txt tests/api_test.cpp docs/vulkan-support.md
git commit -m "feat(vulkan): pair a GPU tick with the host clock through VK_KHR_calibrated_timestamps (nga-col.7)" -m "A client places GPU timestamps on the CPU timeline with calibrate_timestamps.
The host clock is CLOCK_MONOTONIC on Linux and QueryPerformanceCounter on Windows.
DeviceCaps::calibrated_timestamps is false when the extension or a time domain is missing,
and the device is never rejected for it." -m "Co-Authored-By: Claude Fable 5.1 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_019y2gBeV4C382xsPf5umSTr"
tmp-rm "$B" /tmp/nga-cal-task1.path
git status --short
```

Expected: the commit succeeds and `git status --short` prints nothing (the plan under `prompts/` is excluded from git).

---

### Task 2: Metal backend and Metal docs

**Status:** specified
**Spec-base:** ffd9f2ab6b7442dcfbe0cb0051d84d0edb078d89

**Deliverable:** `calibrate_timestamps` is implemented in `src/NoGraphicsAPIMetal.mm` through `sampleTimestamps:gpuTimestamp:`, the Metal cap is true, and `docs/metal-support.md` describes it.

**Acceptance criteria:**
- `src/NoGraphicsAPIMetal.mm` defines `TimestampCalibration calibrate_timestamps(Device* device) noexcept` directly after `read_timestamps`, calls `sampleTimestamps:gpuTimestamp:` once and returns the two values unscaled.
- The Metal `device->caps` initializer sets `.calibrated_timestamps = true` between `.timestamp_period_ns` and `.sub_texel_precision_bits`.
- `docs/metal-support.md` has one sentence on the call after the Metal 4 timestamp paragraph.
- The Linux build of the library and `test_timestamp_calibration` is unchanged by this task (Metal sources are not compiled on Linux), and `test_timestamp_calibration` still passes.
- The task notes state that the Metal path is compile-unverified on this host. Nothing on this host can build Objective-C++ against the Metal SDK.

**Files:**
- Modify: `src/NoGraphicsAPIMetal.mm` (`device->caps` initializer in `create_device`; new function after `read_timestamps`)
- Modify: `docs/metal-support.md` (after the "Metal 4 timestamps use native counter heaps." paragraph)

**Interfaces:**
- Consumes: `struct TimestampCalibration { uint64 gpu_ticks; uint64 cpu_ns; }` and `[[nodiscard]] TimestampCalibration calibrate_timestamps(Device*) noexcept` (source: Task 1 Produces).
- Consumes: `bool DeviceCaps::calibrated_timestamps` declared directly after `timestamp_period_ns` (source: Task 1 Produces).
- Consumes: `-[MTLDevice sampleTimestamps:gpuTimestamp:]` with two `MTLTimestamp*` out-params (source: Metal SDK, existing dependency of the file).
- Produces: nothing new. The Metal definition completes the Task 1 declaration.

**Assumptions:**
- A1: The Metal `Device` struct holds `id<MTLDevice> metal` and `DeviceCaps caps` (source: `struct Device` in `src/NoGraphicsAPIMetal.mm`).
- A2: The Metal `device->caps = { ... };` initializer in `create_device` sets `.timestamp_period_ns` directly before `.sub_texel_precision_bits`, so the new field slots between them in declaration order (source: the `device->caps = {` block in `src/NoGraphicsAPIMetal.mm`, and the Task 1 header placement).
- A3: Apple documents the CPU value of `sampleTimestamps:` as nanoseconds ("The system measures CPU timestamps in nanoseconds", developer.apple.com, "Converting GPU timestamps into CPU time", read 2026-10-26). The GPU value shares the clock of the counter heap results that `timestamp_period_ns` already scales.
- A4: Metal functions in this file that touch no Objective-C object lifetime do not need `@autoreleasepool`; `get_device_caps` and `supports_texture_format` are written without one (source: existing code).

- [ ] **Step 1: Write the RED check**

Metal does not compile on this host, so the RED/GREEN cycle for this task is a content check plus the Linux regression build.

```bash
grep -c 'sampleTimestamps:' src/NoGraphicsAPIMetal.mm; grep -c '\.calibrated_timestamps = true,' src/NoGraphicsAPIMetal.mm; grep -c 'calibrate_timestamps(device)' docs/metal-support.md
```

Expected before the change: `0`, `0`, `0`.

- [ ] **Step 2: Implement the Metal function and cap**

In `src/NoGraphicsAPIMetal.mm`:

(a) In the `device->caps = { ... };` initializer inside `create_device`, directly after the line that starts with `.timestamp_period_ns = static_cast<float>(timebase.numer)` add:

```objc
            .calibrated_timestamps = true,
```

(b) Directly after the closing `}` of `void read_timestamps(CommandPool* pool) noexcept` add:

```objc

TimestampCalibration calibrate_timestamps(Device* device) noexcept
{
    assert(device && "calibrate_timestamps called with a null device");
    MTLTimestamp cpu = 0;
    MTLTimestamp gpu = 0;
    [device->metal sampleTimestamps:&cpu gpuTimestamp:&gpu];
    return {.gpu_ticks = gpu, .cpu_ns = cpu};
}
```

- [ ] **Step 3: Document the Metal behavior**

In `docs/metal-support.md`, after the paragraph that ends with `inside-render markers have a [known driver limitation](repro-metal-render-timestamps.md).` add a new paragraph:

```
`calibrate_timestamps(device)` samples the GPU clock and the CPU clock together through `sampleTimestamps:gpuTimestamp:`.
The CPU value is the Metal CPU timestamp in nanoseconds. Apple does not name the clock behind it.
```

- [ ] **Step 4: Run the checks to verify they pass**

```bash
grep -c 'sampleTimestamps:' src/NoGraphicsAPIMetal.mm; grep -c '\.calibrated_timestamps = true,' src/NoGraphicsAPIMetal.mm; grep -c 'calibrate_timestamps(device)' docs/metal-support.md
```

Expected: `1`, `1`, `1`. Then the Linux regression build:

```bash
B=$(mktemp -d /tmp/nga-cal.XXXX)
cmake -S . -B "$B" -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++ "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++ -lc++abi" -DNOGRAPHICSAPI_BUILD_TESTS=ON -DNOGRAPHICSAPI_BUILD_EXAMPLES=OFF > "$B/cfg.log" 2>&1 \
  && cmake --build "$B" --target test_timestamp_calibration > "$B/build.log" 2>&1 && "$B/tests/test_timestamp_calibration"; echo exit=$?
tmp-rm "$B"
```

Expected: `Timestamp calibration: 0 failures`, `exit=0`.

- [ ] **Step 5: Commit**

```bash
git add src/NoGraphicsAPIMetal.mm docs/metal-support.md
git commit -m "feat(metal): pair a GPU tick with the CPU clock through sampleTimestamps (nga-col.7)" -m "Metal reports the CPU value in nanoseconds, so the pair is returned unscaled.
This path is compile-unverified: the fork is developed on Linux." -m "Co-Authored-By: Claude Fable 5.1 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_019y2gBeV4C382xsPf5umSTr"
```

---

## Epic close (adapted to this fork)

After both tasks close and their reviews pass:

1. Run the Gate from the fork's `CLAUDE.md` from the worktree root `/home/hoho/katsepolygon/forks/NoGraphicsAPI/.worktrees/calibrated-timestamps`. It passes when `suite=0`, `release=0` and the only `FAILED:` line names `example_window_win32.cpp.o`.
2. Do not merge into `integration` and do not push. Record the branch tip SHA, the gate result and any `test_command_context` flake in the notes of `nga-col.7`.
3. Report the tip SHA to the parent session, which merges `calibrated-timestamps` into `integration` with `--no-ff` and adds the row to the queue table of `CLAUDE.md`.
