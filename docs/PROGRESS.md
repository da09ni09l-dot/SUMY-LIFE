# Development Progress

Updated: 2026-12-24

## Completed milestone: Window and first 3D scene

**Milestone implementation and Windows CI build: 10/10 tasks (100%).** This percentage applies only to the first-window/3D-scene foundation milestone, not to the entire game.

- [x] SDL3 window creation
- [x] Main event loop and close handling
- [x] Escape key handling
- [x] Frame counter and FPS display in window title
- [x] Renderer interface and initial scene pipeline
- [x] Keyboard movement and look controls
- [x] Software-projected 3D renderer prototype
- [x] 3D ground, street, apartment blocks and test scene
- [x] Mouse-look controls
- [x] Verify Windows build through GitHub Actions

## Current milestone: GPU renderer foundation

**Implementation progress: 0%.** This is a new milestone; work has not yet been implemented.

Planned tasks:
- Review SDL3 GPU API and supported backend requirements
- Separate renderer backend from platform/window setup
- Create and validate a minimal GPU device and swapchain
- Add depth-buffered triangle rendering
- Add shader loading and a basic material pipeline
- Add GPU resource cleanup and resize handling
- Preserve the current renderer as a fallback during transition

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

## Verification

GitHub Actions Windows build succeeded for commit 3bde9a29df748ee83dd47c9e66fdd5a38df7d8aa:
https://github.com/da09ni09l-dot/SUMY-LIFE/actions/runs/51525412633

This confirms compilation in the configured Windows CI environment. It does not yet confirm runtime behavior on the target laptop or Linux compatibility.

## Overall game status

Early prototype only. There is no complete Sumy map, player character, drivable vehicle, interiors, or life-simulation gameplay yet.
