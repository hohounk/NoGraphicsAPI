# Memory budget query for the heap of a memory type (nga-col.70)

## Goal

torus-engine reports the process usage and the budget of the Vulkan heap that a NoGraphicsAPI memory type uses
(torus-engine spec `docs/superpowers/specs/2026-12-15-performance-measurement-design.md`, section 8.3, Task 19 of its plan).
Before this topic, the public header did not name that heap, and the fork had no budget query.

## API

```cpp
struct MemoryBudget
{
    bool supported = false; // VK_EXT_memory_budget is enabled. False on Metal.
    uint32 heap_index = 0;  // The Vulkan heap that create_gpu_heap allocates this memory type from.
    uint64 usage_bytes = 0; // heapUsage
    uint64 budget_bytes = 0; // heapBudget
};
[[nodiscard]] MemoryBudget get_memory_budget(const Device* device, MemoryType memory) noexcept;
```

## Decisions

- Base branch: `feature/nga-col.57-fragment-barycentric`. The new extension changes the size of `enabled_device_extensions`,
  and `calibrated-timestamps` and nga-col.57 change the same line. That is the rule for changes that cannot be moved apart.
- `create_device` enables `VK_EXT_memory_budget` when the device offers it, and does not fail without it. AGENTS.md prefers
  required features over optional paths. The acceptance criteria of nga-col.70, set by the owner, ask for an optional extension.
  The precedent is `VK_KHR_calibrated_timestamps` (nga-col.7).
- The heap index comes from the same memory type selection that `create_gpu_heap` uses. The flags of each `MemoryType` live
  in one helper, `gpu_heap_memory_properties`, that both functions call. Thus the reported heap cannot drift from the allocation path.
- The query keeps no state. Each call reads the buffer memory requirements and calls `vkGetPhysicalDeviceMemoryProperties2`.
  The consumer calls it at most once per second.
- Without the extension, the query still returns the heap index, with `supported` false and zero usage and budget.
- Metal returns an empty result. The owner has no Mac, so the stub only keeps the API defined on every backend.

## Test

`test_startup_failures`, function `memory_budgets`: for the offered and the hidden extension (the hook removes it from
`vkEnumerateDeviceExtensionProperties`), and for each `MemoryType`:
- `create_device` enables the extension exactly when the device offers it.
- `supported` matches. The heap index equals the `heapIndex` of the `memoryTypeIndex` that the allocation used.
- With the extension, the budget is nonzero and the usage grows by at least the size of a 16 MiB heap.
- Without it, usage and budget are zero.
