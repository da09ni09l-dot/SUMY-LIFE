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
- [ ] Verify build through CI and fix platform issues

## Milestone 2 — World pipeline
- [ ] glTF model loading
- [ ] Terrain and road data pipeline
- [ ] City-sector streaming
- [ ] Building placement and LOD
- [ ] Collision and navigation foundations

## Milestone 3 — Player and interaction
- [ ] Third-person character controller
- [ ] Vehicle entry and exit
- [ ] Physical door interaction
- [ ] Interior streaming
- [ ] Save/load foundation

## Milestone 4 — Sumy vertical slice
- [ ] One carefully validated city area
- [ ] Roads, sidewalks, landmarks and building exteriors
- [ ] Basic traffic and pedestrians
- [ ] Mini-map prototype
- [ ] Performance profiling on an 8 GB RAM machine

## Milestone 5 — Life simulation systems
- [ ] Ukrainian hryvnia economy
- [ ] Shops and checkout menus
- [ ] Inventory
- [ ] Jobs and salary
- [ ] Hunger, thirst and fatigue
- [ ] Properties and furnishing
- [ ] Vehicle ownership, fuel and service

## Milestone 6 — Expansion and polish
- [ ] Expand the city district by district
- [ ] Unique interiors for key locations
- [ ] Reusable interior templates for ordinary buildings
- [ ] Police, medical and emergency services
- [ ] Audio, weather, day/night and optimization

## Definition of done

A feature is not complete merely because it is planned or described. It needs implementation, a test or reproducible manual check, and documentation of known limitations.
