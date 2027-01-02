## Automated 3D sector preview image — 2027-01-02

Added `tools/render_sumy_sector_preview.py`, a Blender background renderer that imports the actual generated sector glTF, frames its mesh bounds, adds neutral presentation lighting and writes a 1600×900 PNG. The Sumy sector workflow now installs Blender, renders this PNG after the OSM-to-glTF build, checks that the image exists, and includes it in the uploaded sector artifact.

This is an authentic render of the generated OSM-derived 3D geometry, not a screenshot of the interactive game runtime. It is intended as the first visual review artifact while the sector is not yet integrated into ordinary gameplay rendering. The new workflow step has been committed; its first CI execution and resulting PNG are not yet verified.

Implementation commits: `b922a19` (preview renderer), `ccb1b88` (workflow integration).

## Road lane markings — 2026-12-31

The OSM-to-glTF generator now adds broken white centre-line markings to trunk, primary, secondary and tertiary roads, plus residential roads only when the mapped road width is at least 6.5 m. Markings are generated as a separate material mesh and included in sector statistics. Regression coverage checks that the test primary road produces lane-marking geometry.

Implementation commits: `42fbab2` (generator), `46b9ea2` (test).

Limitations: this is a first centre-line pass, not a full road-marking system. Junction markings, turn arrows, stop lines, parking bays, crosswalk geometry, lane direction semantics and traffic rules remain outstanding. The change is committed, but a Windows CI run for this exact commit has not yet been observed.

## 9th microdistrict added to sector pipeline — 2026-12-30

Added a separate `9_mikroraion` preset to the manual Sumy sector workflow. Its initial extraction window is centered on the 9th microdistrict around Mykhaila Lushpy Avenue, Ivana Sirka Street and Zbroinykh Syl Ukrainy Street, with a deliberate overlap toward the adjacent 12th microdistrict to support later stitching. This is a data-acquisition rectangle, not an official administrative boundary. The actual OSM feature coverage and shared-edge continuity still need verification after running the sector build.

## Multi-district Sumy sector presets — 2026-12-30

The sector-build workflow now offers prepared extraction windows for:
- Central Sumy (existing baseline sector).
- Khimmistechko.
- 12th microdistrict.
- Romenskyi masyv.

Each preset uses the same local metric origin and OSM-to-glTF pipeline, so adjacent sector outputs remain in a common coordinate space and can be assembled later. Custom bounds can still override a preset. These rectangles are initial data-acquisition windows, not authoritative neighborhood boundaries; their coverage and overlaps must be checked against the actual OSM features after each build.

The workflow also validates the maximum extraction window and uploads the generated sector bundle. No new non-central district artifact is claimed yet; a manual workflow dispatch is still required to generate each preset.

## Building roof silhouette details — 2026-12-30

Generated building meshes now include a low perimeter parapet and narrow coping strip around flat roofs. The detail uses a dedicated roof material and is emitted alongside the building geometry, so apartment blocks have a more readable roofline in the sector model. The generator reports the number of buildings receiving this detail; regression tests verify the roof mesh.

Implementation commits: `e6290b6` (generator), `8a21676` (test).

Limitations: this is a first roofline pass. Roof equipment, pitched roofs, chimneys, rooftop access structures, textures and LOD are still outstanding.

# Development Progress


## Public transport stop geometry — 2026-12-30

The OSM-to-glTF sector generator now turns mapped bus-stop / public-transport platform nodes into a simple upright 3D blue stop sign. Stop points are checked against the sector bounds, included in a dedicated material mesh, and counted in the generated sector statistics. A regression test verifies the sign mesh and count.

Implementation commits: `2a61300` (generator), `3f6037c` (test).

Limitations: this is visual stop infrastructure only. It does not yet contain route numbers, timetables, trolleybus/bus vehicle models, passenger behavior, or live GPS. Route geometry and stop assignments must be verified before being treated as in-game transit data.

## Sumy geographic data pipeline — first implementation slice

Updated: 2026-12-30.

- [x] Identify the Sumy OpenStreetMap city relation (relation 3678531) and create Overpass queries for a city extract and a central sample.
- [x] Add `tools/osm_to_sumy.py`: offline OSM XML import, WGS84-to-local-metric projection, roads/road graph, building footprints, water features, green areas, public-place geometry and POIs.
- [x] Assemble OSM multipolygon/boundary relation outer rings from member ways; assign inner rings as polygon holes and emit Polygon/MultiPolygon geometry.
- [x] Preserve OSM source IDs/tags and ODbL attribution metadata.
- [x] Add regression coverage for projection, roads/buildings/green/water/POIs, malformed XML, relation member stitching and inner rings.
- [x] Windows CI run 52712731833 passed the Python OSM tests, CMake configure, C++ build and CTest.
- [x] Add `tools/sumy_json_to_gltf.py`: build embedded glTF 2.0 with road ribbons, extruded building shells, flat park/water surfaces, stream/river ribbons and basic PBR material factors.
- [x] Add Python tests for concave footprint triangulation, building extrusion, roads, park/water geometry and glTF material/accessor references.
- [x] Windows CI run 52713765683 passed Python OSM tests, CMake configure, C++ build and CTest for the first real-data sector pipeline.
- [x] Download and convert a real central-Sumy OSM sample through the automated workflow (run 52713723337, completed successfully).
- [x] Generate and archive the first real-data glTF blockout: 365 building footprints, 205 roads, 72 green areas, 4 water features, 498 POIs; 27,258 vertices and 9,086 triangles across four mesh/material groups. The extract contains 24,587 nodes, 2,449 ways and 30 relations.
- [x] Add procedural exterior window panels to generated building facades; builder regression test added.
- [x] Generate ground-level entrance openings in suitable building facades, with separate door-leaf and frame meshes so the future interaction system can animate doors. Regression test covers entrance generation. This is static geometry only; opening/hinge animation, player collision passage and seamless interior traversal are not implemented yet. Sector artifact workflow 52714156361 completed successfully with the updated generator.
- [ ] Confirm Windows C++ CI for the new facade-window builder test (run 52714185509 is in progress).
- [x] Clip the sample geometry to its approximately 0.86 × 1.0 km extraction area so long OSM river features do not distort the sector bounds.
- [ ] Connect generated sectors to the regular gameplay camera, collision/navigation and sector streaming.
- [ ] Add terrain elevation, sidewalks, curbs, road markings, facade details, windows, roofs and street furniture.

The pipeline now downloads real central-Sumy OSM data and generates an archived glTF blockout. Procedural low-poly window panels are now generated on suitable building walls; these are an early visual pass, not individually modeled architectural windows. The first glTF builder is intentionally simple: building heights use OSM height/levels tags or a 9 m placeholder, and polygons with inner holes are skipped at mesh generation rather than filled incorrectly. The generated sector has not yet been loaded into the regular gameplay world; physical GPU runtime verification and camera/collision/streaming integration remain pending. See `data/osm/README.md` and `docs/SUMY_CITY_DATA_PIPELINE.md`.

Updated: 2026-12-29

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

GPU diagnostics: `--gpu-triangle-test` exercises the vertex-ID triangle; `--gpu-mesh-test` exercises staging upload, vertex/index buffers, and indexed drawing; `--gpu-scene-test <path-to-file.gltf>` loads a glTF scene, uploads shared mesh geometry once, and submits indexed draws for its transformed instances. Scene transforms are rejected if any matrix component is non-finite. The scene diagnostic is Windows CI build-verified (run 51735806134, Build and CTest succeeded), but has not been run on a physical GPU. The normal launch continues to use the software-projected renderer fallback. Shader build outputs are generated when DXC is available; the Windows CI workflow installs DXC.

Technical notes: docs/GPU_RENDERER_NOTES.md. The notes target the repository's pinned SDL 3.2.10 API and avoid newer 3.6-only calls.

## glTF geometry loader

**CPU-side geometry extraction and scene-node transforms: implemented and regression-tested in Windows CI.** The loader parses and validates glTF 2.0 assets, reads triangle-list POSITION data, optional NORMAL and TEXCOORD_0 attributes, and indexed or non-indexed geometry into CPU vertex/index arrays. It traverses the selected/default scene hierarchy, collects mesh instances, applies each node's world transform (including parent translation/rotation/scale), and transforms normals using the inverse-transpose of the world matrix's 3×3 portion.

Regression coverage includes nested parent/child translations and a non-uniform node-scale case that checks the transformed normal direction. The latest Windows CI run, 51626414986, completed successfully, including Build and CTest.

The SDL GPU path has vertex/index buffer creation, staging-buffer upload, a vertex-input graphics pipeline, indexed draw submission, vertex and fragment uniform slots, base-color sampler binding, and a vertex-stage model-view-projection uniform slot supplied with a perspective projection matrix and window aspect ratio. `uploadScene()` packs unique mesh geometry into shared GPU buffers and retains per-mesh index ranges plus per-instance transforms; `renderSceneFrame()` draws each instance with its own MVP matrix. The `--gpu-scene-test <path-to-file.gltf>` diagnostic loads the selected glTF scene, computes/normalizes its combined bounds, uploads it and submits per-instance indexed draws. Scene upload rejects non-finite instance matrices. `--gpu-mesh-test` uploads a synthetic indexed triangle. `--gpu-model-test <path-to-file.gltf>` loads glTF triangle geometry, applies scene-node transforms, normalizes its bounds into the diagnostic view, uploads it, and submits indexed drawing. This remains an opt-in diagnostic scene renderer rather than the normal game renderer. GPU base-color material/texture binding and sampling are implemented in this path; full metallic-roughness PBR, gameplay camera integration, and regular city-scene integration remain future work. The CPU glTF scene loader now retains per-primitive index ranges and material indices, and reads glTF metallic-roughness PBR base-color factors, metallic/roughness factors, and the referenced base-color image index. Regression assertions were added for those fields; this latest change is committed but its CI run has not yet been observed. Windows CI run 51735806134 completed successfully: configure, build, DXC shader compilation, and CTest all passed after the scene diagnostic and non-finite-transform validation were added. Runtime validation on a physical GPU is still pending. Full metallic-roughness PBR, additional glTF texture slots and extensions, gameplay camera integration, and regular city-scene integration remain future work. The normal game launch still uses the software-projected box prototype.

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
- Windows GitHub Actions build workflow with build and CTest steps

## Renderer limitations

The current normal 3D prototype transforms simple box geometry into screen-space triangles and submits them through SDL_RenderGeometry. It uses painter-style depth sorting, not a hardware depth buffer. The separate GPU test path now includes triangle and indexed-mesh pipelines; the indexed-mesh code is Windows CI compile-verified (run 51591382329), and neither path has been runtime-verified on the target hardware. There are no textured city models, physically based lighting, character, collision, or real map data yet. This is a stepping stone, not the final renderer.

## Verification

Latest Windows CI run for the GPU glTF scene diagnostic and transform validation succeeded:
https://github.com/da09ni09l-dot/SUMY-LIFE/actions/runs/51735806134

The run completed Windows configuration, build, DXC shader compilation, and CTest successfully. This verifies compilation and automated CPU-side tests in the configured Windows CI environment. It does not confirm GPU runtime behavior on the target laptop or Linux compatibility.

## Overall game status

Early prototype only. There is no complete Sumy map, player character, drivable vehicle, interiors, or life-simulation gameplay yet.


## glTF encoded image extraction

The CPU scene loader now copies encoded glTF image payloads into `GltfSceneData::images`. It handles base64 data URIs, external image files relative to the glTF document, and image bufferViews. Each image retains its MIME type when supplied or embedded in a data URI, and materials retain the corresponding base-color image index. A regression fixture verifies embedded payload bytes and material-to-image linkage. The CPU image decoder now converts supported PNG/JPEG payloads to RGBA8 using pinned stb_image. It validates dimensions and input size, clears output on failure, and has regression coverage for a valid 1x1 PNG and corrupt bytes. Windows CI runs 51954797502 and 51954844297 completed successfully (configure, build, and CTest). The SDL GPU scene path now decodes each image to RGBA8, uploads it to a sampleable GPU texture, and binds the glTF primitive's base-color texture and factor for its indexed draw. Primitive index ranges retain their material indices, the mesh shader forwards UVs and samples the base-color map, and a 1x1 white fallback texture keeps untextured materials and the mesh diagnostic on the same pipeline. The shader now uses the glTF metallic and roughness factors for a simple diffuse/specular lighting approximation; this is not a complete energy-conserving PBR implementation and does not yet sample a metallic-roughness texture. This is compile/runtime-path implementation only: physical GPU rendering has not yet been validated.


## GPU glTF base-color material rendering

The GPU scene upload now preserves each mesh's primitive index ranges and material index. During rendering, each instance iterates its primitive ranges, pushes the material base-color factor, binds the referenced decoded image and shared sampler when present, and issues an indexed draw for that primitive. The mesh vertex shader forwards UVs and normals; the fragment shader samples the base-color texture and applies a simple directional diffuse term. A 1x1 white fallback texture is created with the GPU device so untextured primitives and the standalone mesh diagnostic can use the same shader resource layout.

This is the first material/texture sampling path, not full glTF PBR: metallic and roughness are parsed but not yet evaluated, and alpha modes, normal/occlusion/emissive maps, mip generation, texture transforms, and advanced material extensions remain outstanding. Windows CI is being run for these changes; physical GPU runtime validation is still required.


## GPU instance normal transforms

The GPU scene draw path now uploads a second 4x4 transform uniform containing the inverse-transpose of each glTF instance's upper-left 3x3 world transform. The mesh vertex shader applies this matrix to vertex normals before fragment lighting. This prevents non-uniform node scaling from incorrectly skewing normals and therefore the material lighting. Singular or non-finite instance normal transforms are rejected during rendering with an explicit error. The standalone indexed-mesh diagnostic uses an identity normal matrix.

This change is part of the GPU scene diagnostic path; it does not yet add a gameplay camera, a city scene, or a physical-GPU visual validation.


## Approved balanced visual-quality implementation — 2026-12-30

The first code slice after approval of the balanced graphics direction updates the GPU mesh fragment shader to use a more stable metallic/roughness lighting approximation:

- Evaluate a GGX-inspired normal distribution and Schlick Fresnel term using the glTF metallic and roughness factors already extracted by the loader.
- Add a low-cost hemispheric ambient fill so surfaces facing away from the key light retain readable detail.
- Keep the shader inexpensive and avoid introducing expensive screen-space effects as part of the 8 GB RAM target.

Commit: 82bbee5a6d70e38f53b1145604f7f2799ba0e29e.

Verification status: shader source has been committed, but no workflow run has yet been returned for this commit. Do not mark this slice verified until DXC compilation, Windows build and CTest are confirmed. Physical GPU visual validation remains outstanding. This does not yet change the normal application launch from the software renderer or create the first Sumy location.


## glTF normal-map support — 2026-12-30

The GPU glTF scene path now reads each material's `normalTexture` image reference and scale, retains the image as linear (non-sRGB) data, and validates that one image is not assigned simultaneously to base-color and normal-map roles. The GPU upload path selects linear RGBA8 for normal maps and sRGB RGBA8 for base-color images, then binds both texture slots for each primitive. The mesh vertex shader passes world position; the fragment shader derives a tangent frame from screen-space position/UV derivatives and applies the tangent-space normal map before lighting. The normal texture scale is passed per material. A regression fixture covers normal-map image selection, scale, linear-data tagging, and rejection of conflicting color-space reuse.

Implementation commits: `727e718`, `f0d06bd`, `432d2a2`, `b7782d0`, `96e921d`, `a96257f`, `767ce08`, `7dc1f75`, `11aa316`.

Verification status: code and regression tests are committed, but Windows CI / DXC shader compilation have not yet been confirmed for this change set. Physical GPU visual validation is still pending. This remains part of the opt-in GPU glTF diagnostic path; the normal application launch still uses the software renderer. Current limitation: a single glTF image referenced as both base-color and normal-map data is rejected because those texture roles require different GPU color-space formats; texture transforms and alternate UV sets are not yet handled.


## Residential night-lighting geometry prototype — 2026-12-30

The OSM-to-glTF sector generator now separates a deterministic subset of facade windows into a dedicated `window_lit` mesh (approximately one in five panels) with a warm emissive material, while retaining the remaining windows in the normal glazing mesh. Entrance details also receive a small dedicated `entrance_light` mesh and emissive material. The selection is stable across rebuilds so the same windows remain lit in the exported sample.

Implementation commits: `fe6cc38` (generator), `0c31f5b` (regression tests). The test asserts that both night-window and entrance-lamp meshes are generated.

Scope and limitations: this is currently a static night-appearance variant in the exported glTF, not yet a runtime day/night switch or occupancy simulation. It does not yet track whether the player or an NPC is inside a particular apartment, persist individual room-light states, or activate/deactivate nearby interior lights. The normal game renderer still needs emissive-material support and time-of-day integration before this becomes visible as dynamic lighting in gameplay. Windows CI for this change is pending.


## Residential balcony geometry — 2026-12-30

The OSM-to-glTF generator now adds a restrained set of projecting concrete balcony slabs and simple metal guardrails to buildings tagged `apartments`, `residential`, or `dormitory`. Balconies are placed only on sufficiently long facade edges and on floors that fit within the building height; detached houses and commercial/industrial building types are excluded. A dedicated PBR material keeps balcony geometry separate from the main facade mesh.

Implementation: `731e15e` (generator), `7cc14e4` (regression test). The test checks that apartment geometry produces balcony primitives and updates the expected mesh count.

Scope and limitations: this is procedural exterior geometry, not a claim that every real building has been individually surveyed. Balcony positions are inferred from footprint edges, not exact facade plans. Window/door openings, balcony access, collision, and runtime lighting/occupancy still require later integration. Windows CI must pass before this slice is marked verified.
