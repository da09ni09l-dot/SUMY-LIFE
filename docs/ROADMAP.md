# SUMY-LIFE Roadmap

Milestones are complete only after code and a reproducible check exist in the repository.

## 3D world depth, surfaces and material quality

SUMY LIFE must never present the city as a flat plane with untextured box buildings. The target is a layered, physically dimensional 3D environment with authored surface detail and coherent materials.

- [ ] Use real 3D geometry for terrain elevation, curbs, sidewalks, building facades, balconies, roofs, entrances, stairs and street furniture; avoid relying on flat cards for major world structures.
- [ ] Create textured road and sidewalk surfaces with appropriate roughness/normal detail, markings, patches, cracks, drains and manholes where appropriate.
- [ ] Give buildings material variation and facade detail: brick, plaster, concrete, glass, metal, window frames, doors, balconies and roof elements.
- [ ] Add layered street and courtyard props such as trees, fences, benches, signs, lighting, bins and playground equipment.
- [ ] Support physically based material inputs where appropriate (base color, normal, roughness, metallic, ambient occlusion) with sensible fallbacks for low-end hardware.
- [ ] Use baked or efficiently rendered lighting, shadows and ambient occlusion where needed; do not promise expensive effects without performance testing.
- [ ] Ensure interiors have actual 3D room structure, floors, ceilings, walls, doors, furniture and light sources.
- [ ] Define texture resolution, geometry density, LOD and memory budgets so the visual target remains compatible with the 8 GB RAM minimum goal.

## Visual identity and art direction

SUMY LIFE must have one coherent, contemporary visual identity. The visual quality target is comparable in ambition to a modern open-world title such as GTA V, while all art direction, assets, interface layouts, characters, vehicles, audio and world content remain original or properly licensed. GTA V is a quality and presentation reference; UKRAINE GTA is an additional reference for recognizable Ukrainian urban atmosphere, local businesses, vehicles and role-play context. Both are references only: do not copy proprietary assets, UI, maps, characters, branding or code. SUMY LIFE must use original or properly licensed content and a more detailed, coherent visual standard of its own.

- [ ] Create and approve a visual design bible before large-scale content production: lighting, color grading, materials, architecture, road furniture, vegetation, weather, time of day and level of detail.
- [ ] Define a consistent realistic/semi-photorealistic target for city environments, character proportions, vehicles, interiors, animation and VFX.
- [ ] Design a unified modern HUD, phone, map, menus, icons, typography and interaction prompts; avoid mixing unrelated prototype styles.
- [ ] Establish asset quality budgets and technical standards for geometry, textures, materials, animation, LOD and performance on the target PC.
- [ ] Build a representative visual benchmark scene in Sumy and review it in-game before scaling production across the city.
- [ ] Treat prototype content from earlier builds as reusable only after it passes the approved art-direction and technical-quality review; replace or rebuild inconsistent content rather than preserving it for its own sake.

## Modern open-world design direction

SUMY LIFE should use a contemporary open-world life-simulation format rather than reproduce the original GTA: San Andreas presentation. GTA is a reference for systemic depth and freedom, not a visual, content, or map template.

### World access and buildings
- [ ] Keep the city seamless at street level; avoid loading-screen transitions for ordinary doors where practical.
- [ ] Every building designated as enterable has a physical, usable entrance door in the world.
- [ ] Entering happens by approaching and interacting with the actual door; no floating entry markers, teleport pads, or menu-only entrances.
- [ ] Stream interiors on demand behind the door transition, preserving player position and world state; use a short unobtrusive transition only when technically necessary.
- [ ] Ordinary apartment blocks use reusable but varied interior layouts; important public places and selected homes receive bespoke layouts.
- [ ] Support multi-floor buildings, stairwells, elevators where appropriate, apartment doors, and enterable private houses/cottages.
- [ ] Make building access rules part of gameplay where appropriate (open hours, locked/private doors, keys or permissions), without arbitrarily blocking locations intended to be freely accessible.

### Contemporary presentation and interaction
- [ ] Build a modern, readable HUD and phone interface with map, GPS, contacts, notifications and service apps.
- [ ] Use contextual interactions at physical objects (doors, counters, vehicles, furniture) instead of relying on old-style floating markers.
- [ ] Support first- and third-person on-foot views with smooth switching, plus dedicated vehicle camera modes.
- [ ] Use modern lighting/material workflows, detailed but efficient assets, animation blending, ambient audio and day/night/weather systems.
- [ ] Keep accessibility and usability in mind: remappable controls, scalable UI, subtitles and clear interaction prompts.

### Open-world simulation
- [ ] Make traffic and pedestrians respond to roads, crossings, signals, obstacles and the player.
- [ ] Let the player enter, use and leave shops and public services physically; purchases happen at a clerk or checkout interface.
- [ ] Keep player needs, jobs, money, properties, vehicles and inventory persistent through save/load.
- [ ] Make GPS routes, map markers and navigation useful without turning the world into a list of teleport destinations.

### Performance and streaming
- [ ] Stream city sectors, interiors and asset bundles independently with explicit memory budgets.
- [ ] Apply LOD, visibility culling, instancing and simplified collision geometry.
- [ ] Prioritize stable frame pacing and playable low settings; the 8 GB RAM / 720p target must be measured on real hardware before being claimed.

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

## City-first development priority

The next major content goal is a recognizable, geographically grounded Sumy city shell before expanding life-simulation features. Use lessons from Ukrainian GTA city projects as production references only; keep all runtime code, assets and world content original or properly licensed. The geographic data pipeline, source links, licensing notes and acceptance criteria are documented in `docs/SUMY_CITY_DATA_PIPELINE.md`.

Priority order:
1. Import and validate real Sumy geographic data (roads, junctions, building footprints, water, green areas and public places).
2. Render the first representative Sumy sector in the regular gameplay scene.
3. Add building massing, sidewalks, street detail, bridges, Psel and city landmarks.
4. Add verified public-transport stops/routes, road graph and vehicle navigation.
5. Expand the map district by district; then deepen interiors, NPCs, economy and life simulation.

OpenStreetMap is the primary candidate for vector geography under ODbL with attribution. Sumy public-transport sources are references only until route geometry, current status and reuse rights are verified. Do not treat GPS real-time vehicle positions as a static route/timetable dataset.

## Milestone 3 — World pipeline
- [ ] glTF model loading
  - [x] Parse and validate glTF 2.0 assets and extract triangle geometry to CPU arrays (Windows CI build-verified)
  - [x] Add automated glTF geometry regression test and run it through Windows CI/CTest
  - [x] Add SDL GPU vertex/index buffer upload and indexed-draw diagnostic (`--gpu-mesh-test`, Windows CI build-verified)
  - [x] Add glTF geometry smoke-test mode (`--gpu-model-test <path-to-file.gltf>`, CPU loader + GPU indexed draw; Windows CI build-verified)
  - [x] Add GPU vertex-stage model-view-projection uniform binding and perspective projection for the diagnostic model path (Windows CI build and CTest verified)
  - [x] Traverse the selected glTF scene hierarchy and apply accumulated node world transforms to mesh instances (Windows CI regression-tested)
  - [x] Transform vertex normals with the inverse-transpose world matrix; regression-tested with non-uniform node scale (Windows CI run 51626414986)
  - [x] Upload shared glTF scene geometry and draw transformed instances through per-instance MVP uniforms (`--gpu-scene-test <path-to-file.gltf>`, Windows CI run 51735806134; runtime GPU validation pending)
  - [x] Reject non-finite GPU scene instance transforms before upload (Windows CI run 51735806134)
  - [ ] Render loaded meshes in the regular scene with gameplay camera matrices, materials, and textures
- [ ] Terrain and road data pipeline
  - [x] Identify Sumy OSM city relation and add Overpass queries for city and central sample extracts
  - [x] Add offline OSM XML to local-metric JSON converter with roads, building footprints, waterways, green areas and POIs
  - [x] Add converter regression tests and Windows CI execution
  - [ ] Import and review a real Sumy OSM extract
  - [x] Assemble OSM relation multipolygons and inner rings, including hole assignment (Windows CI tested)
  - [x] Generate first embedded glTF 2.0 blockout meshes: road ribbons, extruded building shells, parks, water and waterways (Python tests added; latest CI verification pending)
  - [ ] Download and validate a real Sumy extract, then generate its first sector
  - [ ] Load the generated sector into the regular gameplay camera, collision/navigation and streaming systems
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


## Future online multiplayer architecture

Online multiplayer is a planned core direction for SUMY LIFE, not a later bolt-on. The first playable version may be developed offline, but gameplay systems and world state should be designed so they can later run in an authoritative server environment.

- [ ] Define an authoritative server model for player movement, interactions, economy, ownership and shared world state; clients must not be trusted to decide valuable outcomes.
- [ ] Separate simulation/gameplay rules from rendering and local input so the same rules can run on a dedicated server without a GPU.
- [ ] Define versioned network messages and entity identifiers for players, vehicles, doors, shops and world objects.
- [ ] Add client prediction and server reconciliation for responsive movement, with interpolation for remote players and vehicles.
- [ ] Design persistence around server-owned accounts, characters, inventory, money, properties and vehicle ownership.
- [ ] Plan authentication, session/lobby flow, reconnect handling, server-side validation, rate limits and abuse protection.
- [ ] Add scalable city-region/interest management so clients receive updates only for nearby relevant entities.
- [ ] Keep single-player/offline development and automated tests possible without a live server.
- [ ] Add dedicated-server, multi-client integration tests before declaring multiplayer features complete.

Online status: planned architecture only. No networking, accounts, dedicated servers, matchmaking or multiplayer gameplay are implemented yet.

## Definition of done

A feature is not complete merely because it is planned or described. It needs implementation, a test or reproducible manual check, and documentation of known limitations.
