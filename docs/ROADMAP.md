# SUMY-LIFE Roadmap

Milestones are complete only after code and a reproducible check exist in the repository.

## Milestone 0 — Repository and bootstrap
- [x] Create repository
- [x] Add CMake C++20 project
- [x] Add application entry point
- [x] Add initial Sumy world configuration
- [ ] Verify build on Windows and Linux

## Milestone 1 — Window and first 3D scene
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

## Milestone 2 — GPU renderer foundation
- [x] Review SDL3 GPU API and supported backend requirements
- [x] Add isolated SDL GPU device/window lifecycle scaffolding (Windows CI compile-verified)
- [x] Add a renderer backend interface separating scene rendering from SDL platform setup (software fallback adapter)
- [x] Implement swapchain clear render pass with a resizable depth target (compile-verified)
- [ ] Validate GPU device creation and swapchain presentation at runtime
- [x] Implement depth-buffered triangle rendering path (Windows CI compile-verified; runtime pending)
- [x] Add shader loading and a basic graphics pipeline (DXIL/SPIR-V build outputs; runtime pending)
- [x] Add GPU resource cleanup and depth-target resize handling (compile-verified)
- [x] Keep the current SDL_Renderer prototype available as a fallback during transition

Implementation notes: docs/GPU_RENDERER_NOTES.md. Run the dedicated test mode with `--gpu-triangle-test`; runtime behavior still needs verification on a supported GPU.

## Milestone 3 — World pipeline
- [ ] glTF model loading
  - [x] Parse and validate glTF 2.0 assets and extract triangle geometry to CPU arrays (Windows CI build-verified)
  - [x] Add automated glTF geometry regression test and run it through Windows CI/CTest
  - [ ] Upload vertex/index buffers to GPU and render loaded meshes in the scene
- [ ] Terrain and road data pipeline
- [ ] City-sector streaming
- [ ] Building placement and LOD
- [ ] Collision and navigation foundations

## Milestone 4 — Player and interaction
- [ ] Third-person character controller and follow camera
- [ ] First-person camera mode
- [ ] Runtime camera-mode toggle between first and third person
- [ ] Smooth camera transitions and collision-aware camera positioning
- [ ] Separate first-/third-person camera presets for on-foot and vehicle control
- [ ] Vehicle entry and exit
- [ ] Physical door interaction
- [ ] Interior streaming
- [ ] Save/load foundation

## Milestone 5 — Sumy vertical slice
- [ ] One carefully validated city area
- [ ] Roads, sidewalks, landmarks and building exteriors
- [ ] Basic traffic and pedestrians
- [ ] Mini-map prototype
- [ ] Performance profiling on an 8 GB RAM machine

## Milestone 6 — Life simulation systems
- [ ] Ukrainian hryvnia economy
- [ ] Shops and checkout menus
- [ ] Inventory
- [ ] Jobs and salary
- [ ] Hunger, thirst and fatigue
- [ ] Properties and furnishing
- [ ] Vehicle ownership, fuel and service

## Milestone 7 — Expansion and polish
- [ ] Expand the city district by district
- [ ] Unique interiors for key locations
- [ ] Reusable interior templates for ordinary buildings
- [ ] Police, medical and emergency services
- [ ] Audio, weather, day/night and optimization

## Definition of done

A feature is not complete merely because it is planned or described. It needs implementation, a test or reproducible manual check, and documentation of known limitations.
