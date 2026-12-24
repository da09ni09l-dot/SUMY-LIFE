# Development Progress

Updated: 2026-12-24

## Current milestone: Window and first 3D scene

**Implementation progress: 9/10 tasks (90%).** This is progress within the current foundation milestone, not the percentage of the entire game completed.

- [x] SDL3 window creation
- [x] Main event loop and close handling
- [x] Escape key handling
- [x] Frame counter and FPS display in window title
- [x] Renderer interface and initial scene pipeline
- [x] Keyboard movement and look controls
- [x] Software-projected 3D renderer prototype
- [x] 3D ground, street, apartment blocks and test scene
- [x] Mouse-look controls
- [ ] Verify build through CI and fix platform issues

## Current prototype controls

- W / S: move forward and backward
- A / D: move sideways
- Mouse: look around (relative mouse mode)
- Left / Right arrows or Q / E: look left and right (keyboard fallback)
- Up / Down arrows: look up and down (keyboard fallback)
- Space / Left Ctrl: move camera vertically
- Escape: quit

## Completed repository foundation

- C++20 / CMake project structure
- SDL3 pinned to release-3.2.10 through CMake FetchContent
- Initial Sumy world configuration and staged roadmap
- Windows GitHub Actions build workflow added

## Renderer limitations

The current 3D prototype transforms simple box geometry into screen-space triangles and submits them through SDL_RenderGeometry. It uses painter-style depth sorting, not a hardware depth buffer. It has no textured models, physically based lighting, character, collision, or real map data yet. This is a stepping stone, not the final renderer.

## Verification note

Source files have been saved and read back from GitHub. A successful compiler/CI run has not yet been confirmed, so this progress percentage counts implemented tasks rather than verified release readiness.

## Overall game status

Early prototype only. There is no complete Sumy map, player character, drivable vehicle, interiors, or life-simulation gameplay yet.
