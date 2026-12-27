# Switch HUD implementation plan

## Goal

Add an optional, gameplay-only Nintendo-style controller visualiser to the PS5 Switch UI v6.0 / ProsperoEden v1.005.000 port. The visualiser must be drawn by the existing Vulkan HUD path, have a fully transparent background, use restrained red/blue Joy-Con accents, and remain independent of the existing performance HUD.

## Verified integration points

- `headless/devices.h` declares `Pad`, `PadEngine`, and the PS5 pad polling interface.
- `headless/pad.cpp` translates DualSense samples into guest virtual-gamepad button and axis events. `PadEngine::SetButtonState` and `PadEngine::SetStickPosition` are the final input-state handoff points.
- `headless/hud.h` defines the current 128-byte `HudSnapshot`. Its size is statically asserted because Vulkan guarantees only 128 bytes of push constants.
- `headless/vulkan_hud_prepare.inc` creates the existing HUD graphics pipeline and descriptor resources.
- `headless/vulkan_hud_draw.inc` records the existing HUD draw call.
- `headless/vulkan_hud.vert` and `headless/vulkan_hud.frag` implement the existing HUD shaders.
- `headless/settings_store.h` holds persisted user preferences.

## Required implementation design

1. **Input snapshot:** introduce a small, thread-safe controller-visualisation snapshot updated from the actual PS5 pad polling path. Track face buttons, D-pad, shoulders/triggers, stick clicks, and normalized left/right stick axes. Do not infer input from the guest's emulated state: the overlay should show physical DualSense input mapped to the Switch layout. Publish snapshots atomically or under a short lock; do not make renderer code call the pad API.
2. **Rendering:** extend the Vulkan HUD draw path with a separate overlay draw, rather than enlarging `HudSnapshot` or changing its 128-byte push-constant contract. Use a dedicated shader/pipeline or a carefully bounded extension to the existing pipeline. Draw transparent pixels outside controller strokes and button shapes; do not use a solid backing panel.
3. **Visual design:** paired left/right Joy-Con silhouettes; restrained blue/red edge accents; neutral translucent body strokes; brief eased button illumination; stick caps positioned from normalized axes. Keep all geometry within a compact 16:9-safe region.
4. **Lifecycle and performance:** default off until enabled; reset all displayed inputs on disconnect, game exit, and controller reassignment. Avoid allocations and blocking locks in the render loop. Skip the overlay draw entirely when disabled.
5. **Settings:** add a persisted toggle and compact placement/scale choices only after the rendering path is proven. Preserve existing settings JSON compatibility by giving new fields safe defaults.
6. **Validation:** compile the PS5 Vulkan target, run static checks, test transparency over a moving game scene, verify no regression to the existing performance HUD, and test connect/disconnect and every mapped button/axis. Do not install on the user's console until a build artifact and rollback path are available.

## Important constraints / unresolved checks

- The current `PadEngine` methods hand input to Eden but do not expose a read-only physical-input snapshot for the HUD. This must be added deliberately at the input boundary.
- The current Vulkan HUD pipeline is built around a text/loading shader and a 128-byte push-constant snapshot. Reusing it for controller geometry without a separate data path risks breaking the loading screen or exceeding Vulkan's guaranteed push-constant size.
- No build has been run for this feature yet. A source commit is not a tested PS5 payload.
