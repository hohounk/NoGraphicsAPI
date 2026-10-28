# ImGui multi-viewport: deferred until SDL3 and imgui support Wayland

Bead: nga-col.17. Date: 2026-10-28. Status: decision, no build. The owner chose to defer on 2026-10-28.

This record states a decision not to act now. It holds the findings, the trigger to revisit, and the shape of the work at that time.

## Goal

Multi-viewport lets the user drag an ImGui window out of the main window into its own OS window. The backend of nga-col.16 does not set
`ImGuiBackendFlags_RendererHasViewports`. The owner asked what it takes to make multi-viewport work on SDL3 on Wayland, the session type
of the owner's desktop (KDE Plasma, KWin). So the goal is native Wayland multi-viewport, not multi-viewport under XWayland.

## Findings

Multi-viewport needs three layers. Only layer 3 is in this fork.

1. **SDL3.** SDL must move a window with the pointer during a drag and report the window under the drop. On Wayland this needs the
   `xdg-toplevel-drag` protocol. SDL draft PR libsdl-org/SDL#16432 ("Add dockable windows", milestone 3.6.0) adds it. Its author reports
   that it works only on KDE. The host SDL is 3.4.16, and `strings /usr/lib64/libSDL3.so.0.4.16` shows no `toplevel_drag` name.
2. **imgui.** `imgui_impl_sdl3.cpp` (v1.93.0-docking, `ImGui_ImplSDL3_Init`) sets `ImGuiBackendFlags_PlatformHasViewports` only for the
   drivers in `capture_and_global_state_whitelist`: `windows`, `cocoa`, `x11`, `DIVE` and `VMAN`. On Wayland the flag stays clear, so
   imgui never makes a second viewport, whatever the renderer does. imgui core also keeps viewport positions and `io.MousePos` in global
   desktop coordinates, and Wayland gives no global window position to a client. A fix needs a design change in imgui core. Issue
   ocornut/imgui#8609 proposes `xdg-toplevel-drag`. It is open, with no design answer and no PR.
3. **Renderer.** The backend needs one swapchain for each viewport, through the `Renderer_CreateWindow`, `Renderer_DestroyWindow`,
   `Renderer_SetWindowSize`, `Renderer_RenderWindow` and `Renderer_SwapBuffers` callbacks of `ImGuiPlatformIO`. NoGraphicsAPI holds one
   surface and one swapchain for each device (linux-wsi `src/NoGraphicsAPI.cpp`, `struct Device`: `surface`, `swapchain`,
   `present_contexts`). `acquire(CommandBuffer*)` and `submit_and_present(Device*, const SubmitDesc&)` take no swapchain argument.
   Device selection checks presentation support against the one surface (`inspect_candidate`).

KWin advertises `xdg_toplevel_drag_manager_v1` (`wayland-info` on the owner's desktop). When layers 1 and 2 land, this desktop is one of
the first where native multi-viewport can work.

## Decision

Build nothing now. Keep nga-col.17 deferred.

Layer 3 has no user on Wayland until layers 1 and 2 land, and neither has a date. Layer 3 also costs a public core API change
(many surfaces for each device). That change touches the Metal header, which the owner cannot test, and it widens the drift from upstream,
which keeps one `DeviceDesc::window` for each device.

## Trigger to revisit

Revisit nga-col.17 when both are true:

- An SDL release has the dockable windows of libsdl-org/SDL#16432, or a successor, with Wayland support.
- An imgui release enables viewports on Wayland in `imgui_impl_sdl3`, through ocornut/imgui#8609 or a successor.

## Work at that time

Layer 3 is the same on X11 and on Wayland. Test it under XWayland (`SDL_VIDEO_DRIVER=x11`) before the Wayland path exists.

- Core API: give the swapchain its own object with a create function next to its destroy function. Give `acquire` and
  `submit_and_present` a swapchain. Choose the device against the first surface. The Vulkan `struct Swapchain` already stands apart from
  `struct Device`, but the present contexts and the retired swapchains live in `Device` and must move or be shared. This is a core topic
  of its own, and other multi-window apps can use it too.
- Backend: set `RendererHasViewports` and implement the five `Renderer_*` callbacks on top of the core API.

## Rejected alternatives

- **Close as unsupported.** It loses the finding that KDE is the first target of the upstream work. The owner chose to keep the bead.
- **Build layer 3 now, test under XWayland.** It pays the core API cost and the Metal and upstream drift before a Wayland user exists.
- **Drive the upstream work.** The imgui core design belongs to ocornut. A local patch means an imgui fork, and torus-engine spec
  `2026-10-28-imgui-overlay-design.md` (decision 2) rejected an imgui fork.
