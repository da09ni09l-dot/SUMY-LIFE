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

**Milestone implementation progress: 8/9 tasks (89%).** This percentage applies only to the GPU-renderer foundation milestone, not to the entire game. The GPU device runtime test is still pending. Windows CI has compiled the GPU triangle pipeline, shader loading, depth target, and resource lifecycle code, but this does not prove that the GPU path runs correctly on a physical device.

- [x] Review SDL3 GPU API and supported backend requirements
- [x] Add isolated SDL GPU device/window lifecycle scaffolding
- [x] Implement swapchain clear render pass with a resizable depth target (compile-verified)
- [x] Add a renderer backend interface separating scene rendering from SDL platform setup (software fallback adapter)
- [ ] Validate GPU device creation and swapchain presentation at runtime
- [x] Implement depth-buffered triangle rendering path (Windows CI compile-verified; runtime pending)
- [x] Add shader loading and a basic graphics pipeline (DXIL/SPIR-V build outputs; runtime pending)
- [x] Add GPU resource cleanup and depth-target resize handling (compile-verified)
- [x] Preserve the current renderer as a fallback during transition

GPU triangle test mode: launch with `--gpu-triangle-test`. The normal launch continues to use the software-projected renderer fallback. Shader build outputs are generated when DXC is available; the Windows CI workflow installs DXC.

Technical notes: docs/GPU_RENDERER_NOTES.md. The notes target the repository's pinned SDL 3.2.10 API and avoid newer 3.6-only calls.

## glTF geometry loader

**CPU-side geometry extraction: implemented and Windows CI build-verified.** The loader parses and validates glTF 2.0 assets, reads triangle-list POSITION data, optional NORMAL and TEXCOORD_0 attributes, and indexed or non-indexed geometry into CPU vertex/index arrays. The latest two Windows CI runs succeeded (commits 6f6b0e5 and 3f8e310).

This is not yet visible model rendering: GPU vertex/index buffer upload, a vertex-input graphics pipeline, transforms, materials/textures, and scene integration remain pending. The existing regular scene still uses the software-projected box prototype.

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

The current normal 3D prototype transforms simple box geometry into screen-space triangles and submits them through SDL_RenderGeometry. It uses painter-style depth sorting, not a hardware depth buffer. The separate GPU test path now has a compile-verified triangle pipeline, but it has not yet been runtime-verified. There are no textured city models, physically based lighting, character, collision, or real map data yet. This is a stepping stone, not the final renderer.

## Verification

Latest Windows CI build succeeded for commit 6801252ad7b4f6c39b142c964900e7e568ae51ce:
https://github.com/da09ni09l-dot/SUMY-LIFE/actions/runs/51561614315

This confirms compilation in the configured Windows CI environment. It does not yet confirm runtime behavior on the target laptop or Linux compatibility.

## Overall game status

Early prototype only. There is no complete Sumy map, player character, drivable vehicle, interiors, or life-simulation gameplay yet.
