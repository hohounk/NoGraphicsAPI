# Calibrated timestamps: paired CPU and GPU times

Bead: nga-col.7. Date: 2026-10-26. Spec base: main at ffd9f2ab6b7442dcfbe0cb0051d84d0edb078d89.

This file lives in `prompts/`, which `.git/info/exclude` keeps out of the fork. The fork diff
against `main` holds code, tests and the two support documents only. The bead holds a copy of
the decisions.

## Goal

A client places GPU timestamps on the CPU timeline. One call returns a GPU tick and a CPU time
taken at the same moment. The first client is torus-engine (bead torus-fqx.155.2). It emits a
Tracy GPU calibration event from the pair, so the GPU zones of a long capture stay aligned with
the CPU frames. Today Tracy aligns the two clocks once, and the alignment drifts.

Worth it when: a Tracy capture of torus-engine over several minutes shows the GPU zones under
the matching CPU frame at the end of the capture as well as at the start.

## Decisions

Two decisions came from the owner on 2026-10-26.

1. Shape: a struct return plus a `DeviceCaps` flag, not a `bool` with two pointer out-params.
   Reason: the header exposes optional extensions as caps flags (`unified_image_layouts`,
   `swapchain_maintenance1`) and returns small structs (`uint32x2`, `GpuHeap`). The only scalar
   pointer parameter in the header is the deferred destination of `write_timestamp`
   (`grep -nE '\b(uint64|uint32|bool|float|Error|int32)\*' include/NoGraphicsAPI/NoGraphicsAPI.hpp`,
   one hit). No function fills a pointer on return.
2. Host clock on Linux: `CLOCK_MONOTONIC`, not `CLOCK_MONOTONIC_RAW`. Reason: it is what
   `std::chrono::steady_clock` reads, so every caller can compare the value with its own clock.
   NTP slews it, typically about 10 ppm. Periodic recalibration bounds the drift against an
   unslewed clock such as rdtsc.

Rejected alternatives:

- `max_deviation_ns` in the struct. Tracy does not consume it. Metal has no equivalent.
- `VK_EXT_calibrated_timestamps` as a fallback. The owner dropped it on 2026-10-26 at the simplify step:
  every Vulkan 1.4 driver carries the KHR extension (promoted in 1.3.270), and AGENTS.md asks for no fallback paths.
- A caller-chosen host domain. AGENTS.md asks for one fixed feature set.
- Coupling the function to `DeviceDesc::timestamp_query_count`. Calibration is harmless without
  timestamps, and the coupling adds a branch.

## Public API

In `include/NoGraphicsAPI/NoGraphicsAPI.hpp`:

```cpp
struct DeviceCaps
{
    ...
    float timestamp_period_ns = 0.0f; // Nanoseconds per timestamp tick; zero when profiling is unavailable.
    bool calibrated_timestamps = false; // calibrate_timestamps returns a real pair.
    ...
};

struct TimestampCalibration
{
    uint64 gpu_ticks = 0; // Same clock as write_timestamp results.
    uint64 cpu_ns = 0;    // Vulkan: CLOCK_MONOTONIC, or QueryPerformanceCounter scaled to nanoseconds on Windows. Metal: the Metal CPU timestamp in nanoseconds.
};

// Samples the GPU timestamp clock and the host clock at one moment. Zeros when DeviceCaps::calibrated_timestamps is false.
[[nodiscard]] TimestampCalibration calibrate_timestamps(Device* device) noexcept;
```

The flag sits after `timestamp_period_ns`. The struct sits with the other small result structs.
The function sits directly after `read_timestamps`, so the timestamp API stays in one group.
The function is safe to call from any thread, like `get_device_caps`.

## Vulkan backend (`src/NoGraphicsAPI.cpp`)

Selection, in `inspect_candidate` (signature unchanged):

- `Candidate::calibrated_timestamps` records whether the device lists `VK_KHR_calibrated_timestamps`,
  next to the other optional-extension flags. Selection never rejects a device for it.

Creation, in `create_device` after the candidate is selected:

- When the flag is set, load `vkGetPhysicalDeviceCalibrateableTimeDomainsKHR` through
  `vkGetInstanceProcAddr` once and list the domains of the selected device. Require
  `VK_TIME_DOMAIN_DEVICE_KHR` and the host domain `host_time_domain`:
  `VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR` on Windows, `VK_TIME_DOMAIN_CLOCK_MONOTONIC_KHR`
  elsewhere. A missing domain turns the cap off.
- When both domains are present, append the extension name to `enabled_device_extensions` (the
  array grew from 7 to 8) and load `vkGetCalibratedTimestampsKHR` into `DeviceFunctions`. Null
  without the extension.
- `caps.calibrated_timestamps` is `fn.get_calibrated_timestamps != nullptr`.
- The constants `max_time_domains`, `host_time_domain` and the two-entry `calibration_infos`
  array sit after upstream's limits block, so an upstream edit to that block does not conflict.

Function:

- One `vkGetCalibratedTimestampsKHR` call with `timestampCount = 2` and the constant
  `calibration_infos` (device domain first, host domain second). Return `{ts[0], ts[1]}`. On
  Windows read `QueryPerformanceFrequency` (a user-mode read, not a syscall) and scale `ts[1]`
  in 64-bit integer math with the seconds and the remainder split, since
  `ts * 1000000000 / frequency` overflows within minutes at a 10 MHz counter.
- A `VK_ERROR_DEVICE_LOST` or other failure returns zeros. No report. `assert_vk` style
  reporting is not needed: the caller sees zeros and the cap tells it the call is supported.

## Metal backend (`src/NoGraphicsAPIMetal.mm`)

- `[device->metal sampleTimestamps:&cpu gpuTimestamp:&gpu]`. Apple documents the CPU value as
  nanoseconds of an absolute time it does not name (MTLTimestamp: "nanoseconds for a point in absolute time or
  Mach absolute time"), so the header and the docs name no clock on Apple. Apple documents nanoseconds ("The system measures CPU timestamps in nanoseconds",
  developer.apple.com/documentation/metal/converting-gpu-timestamps-into-cpu-time). The GPU
  value is in the same ticks as the counter heap results, which `timestamp_period_ns` already
  scales by the mach timebase. Return `{gpu, cpu}` unscaled.
- `caps.calibrated_timestamps = true` always.
- This host is Linux. The Metal path compiles and runs nowhere here. The bead notes record that.

## Test (`tests/timestamp_calibration_test.cpp`, target `test_timestamp_calibration`)

Registered next to `test_debug_utils` in `tests/CMakeLists.txt` with `SKIP_RETURN_CODE 77`,
`TIMEOUT 60`, and the validation `FAIL_REGULAR_EXPRESSION`. It needs no shader. It links
`NoGraphicsAPI::NoGraphicsAPI` only.

1. Create a headless device with `timestamp_query_count = 1`. Exit 77 when `calibrated_timestamps`
   is false or `timestamp_period_ns` is zero.
2. Sample A. Read the host clock right after: `clock_gettime(CLOCK_MONOTONIC)`, or
   `QueryPerformanceCounter` scaled the same way on Windows. The two differ by less than 1 ms,
   else fail. This catches a wrong host domain. The check is compiled out on Apple
   (`#if !defined(__APPLE__)`), where the Metal backend names no host clock.
3. Record one `write_timestamp` on queue 0, submit, wait for the timeline. Sample B repeatedly
   until its `cpu_ns` is at least 20 ms past sample A. `read_timestamps`.
4. Fail unless all of: `cpu_B > cpu_A`. `gpu_A <= gpu_marker <= gpu_B`.
   `|(gpu_B - gpu_A) * period - (cpu_B - cpu_A)| <= 10 % of (cpu_B - cpu_A)`.
5. `wait_idle`, destroy.

Also one `static_assert` on the function type in `tests/api_test.cpp`, next to the one for
`write_timestamp`.

The test is the detector of the bead: it fails when the domains are wrong or the period does not
match.

## Documentation

- `docs/vulkan-support.md`: one `(optional)` row for the extension in the requirements table with
  its reflink, and three sentences in the timestamp paragraph of "Submission, presentation, and
  lifetime" that name the host clock per platform and the cap.
- `docs/metal-support.md`: one sentence after the Metal 4 timestamp paragraph.

## Branch and gate

- New topic `calibrated-timestamps` from `main`, worktree `.worktrees/calibrated-timestamps`.
  Commits go there. No merge into `integration` and no push from this session.
- The owner's parent session merges with `--no-ff` and adds the row to the queue table in
  `CLAUDE.md` on `integration`, after `surface-formats`.
- The Gate runs from the worktree root after the last commit.

## Out of scope

`max_deviation`, a caller-chosen domain, `CLOCK_MONOTONIC_RAW`, coupling to
`timestamp_query_count`, any change to torus-engine.
