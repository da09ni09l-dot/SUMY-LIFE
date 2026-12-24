# Development Progress

Updated: 2026-12-24

## Current milestone: Window and first scene

**Implementation progress: 5/9 tasks (56%).**

- [x] SDL3 window creation
- [x] Main event loop and close handling
- [x] Escape key handling
- [x] Frame counter and FPS display in window title
- [x] Initial renderer interface and placeholder street scene (2D only)
- [ ] Mouse input and camera controls
- [ ] Real 3D renderer and camera
- [ ] 3D ground plane and test scene
- [ ] Verify build through CI and fix platform issues

## Completed repository foundation

- C++20 / CMake project structure
- SDL3 pinned to release-3.2.10 through CMake FetchContent
- Initial Sumy world configuration and staged roadmap
- Windows GitHub Actions build workflow added

## Important verification note

The source files have been saved and read back from GitHub. The GitHub Actions workflow has not yet reported a run, and no local compiler was available in this workflow to claim a successful build. Therefore the current percentage measures implemented milestone tasks, not a verified playable game.

## Overall game status

Early prototype only. There is no finished 3D renderer, player, drivable vehicle, complete Sumy map, interiors, or life-simulation gameplay yet.
