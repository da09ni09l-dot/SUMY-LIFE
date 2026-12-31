# Sumy city data pipeline

Status: first central-Sumy OSM extract has been converted to a glTF blockout; regular gameplay-scene integration and citywide sector validation remain pending.
Research date: 2026-12-30.

## Goal

Build the real geographic foundation of SUMY LIFE in the custom C++20/SDL3 engine. The first playable world should be a representative, recognizable Sumy area, then expand district by district. The project must not depend on the GTA: San Andreas executable, proprietary GTA assets, or GTA mod archives.

## Primary geographic source

### OpenStreetMap (OSM)
- Main data source candidate: https://www.openstreetmap.org/
- Export/download guidance: https://www.openstreetmap.org/export
- OSM Ukraine community: https://openstreetmap.org.ua/
- OSM data is available under the Open Database License (ODbL). Retain attribution to OpenStreetMap contributors and review ODbL obligations before distributing a database or derivative database.
- Use vector geographic features, not rendered map screenshots/tiles, as the basis for world geometry.
- Do not treat OSM as ground truth: validate important streets, building footprints, access, road direction, crossings and points of interest against reliable sources and manual review.

## Sumy public-transport references

- Sumy City Council transport monitoring page: https://smr.gov.ua/uk/dovidka/transport/hromadskyi-pasazhyrskyi-transport/16037-monitoring-gromadskogo-transportu.html
  - It identifies gps.sumy.ua as the city's public-transport monitoring service and documents a GTFS-Realtime vehicle-position endpoint.
  - The cited endpoint is real-time vehicle positions, not a complete static GTFS timetable/routes archive.
- Current route/map reference: https://www.eway.in.ua/en/cities/sumy
- Additional route reference: https://sumyvoice.com.ua/transport/
- Use route pages and public information as references for route geometry and stops; verify date/status before encoding. Do not scrape or redistribute proprietary app data without permission.
- For the first city build, author route lines and stops as a versioned local dataset after verification. Do not make live GPS tracking a dependency of the offline game.

## World-data schema

Convert source data into engine-independent intermediate data, then into runtime-ready sectors.

### Geographic feature classes
- Road centerlines: road class, name, directionality, lanes when known, speed class, surface, bridge/tunnel flags.
- Road areas: carriageway polygons, pedestrian streets, parking areas where mapped.
- Pedestrian network: sidewalks where mapped, footpaths, crossings, stairs.
- Building footprints: polygon, height/levels if available, building/use category, name/address when public and appropriate.
- Water: riverbanks, streams, ponds; preserve Psel geometry and other mapped waterways.
- Green areas: parks, gardens, forests, grass and recreation polygons.
- Transit: stops, route variants, route shapes, vehicle type and route identifier.
- POIs: public landmarks, shops, schools, hospitals, municipal facilities, sport/culture sites.
- Terrain: elevation source to be evaluated separately; OSM contour/spot data may be incomplete.

### Coordinate handling
- Keep source geographic coordinates in WGS84 (longitude/latitude) in the import/intermediate layer.
- Convert to a local metric coordinate system centered near Sumy for runtime geometry and physics; document the projection and origin in a world manifest.
- Use double precision during geographic conversion; convert to float only for local sector coordinates.
- Define a stable world origin and sector grid so later imports do not move existing content.
- Avoid using raw longitude/latitude as game-space coordinates.

### Runtime sector layout
- Divide the city into deterministic sectors (initial design target: 500 m or 1 km cells; benchmark before fixing).
- Store source IDs and tags for traceability.
- Generate road graph nodes/edges and building footprint meshes as separate outputs.
- Keep roads, buildings, POIs, transit and terrain independently reloadable.
- Generate collision meshes separately from render meshes.
- Add LOD and culling metadata before scaling to the whole city.

## Import and build stages

### Stage A — data audit
- [ ] Select a bounded first test area in Sumy.
- [ ] Download an OSM vector extract for that area using OSM export/Overpass or a reputable extract provider.
- [ ] Record extract date, query/bounds, source IDs, ODbL attribution and transformation steps.
- [ ] Produce feature counts and a QA report for roads, buildings, water, green spaces and POIs.
- [ ] Manually compare a few known landmarks and road junctions with current references.

### Stage B — converter
- [ ] Add a standalone OSM import/conversion utility; do not put HTTP/network access into the game runtime.
- [ ] Parse OSM nodes, ways and relations, including multipolygon building/water/landuse areas.
- [ ] Resolve tags to SUMY LIFE feature classes.
- [ ] Project coordinates into local metric space.
- [ ] Build a connected road graph with one-way and access metadata where present.
- [ ] Validate polygon closure, invalid geometry, duplicate IDs and missing references.
- [ ] Emit versioned sector files and a manifest.

### Stage C — first in-engine world
- [ ] Render road surfaces, sidewalks, lane markings and building footprints from imported geometry.
- [ ] Extrude simple building massing using known heights/levels and conservative fallback heights where missing.
- [ ] Add terrain and water geometry; model Psel and bridges as important geographic anchors.
- [ ] Add road markings, curbs, crossings and street props as a separate authored-detail pass.
- [ ] Add collision and basic road navigation graph.
- [ ] Profile sector loading, draw calls, memory and frame pacing on the 8 GB RAM target.

### Stage D — city and transport expansion
- [ ] Expand sectors across the full built-up city and relevant outskirts.
- [ ] Validate named districts and major roads.
- [ ] Add transit stops and verified route variants for buses and trolleybuses.
- [ ] Create original vehicle models or use properly licensed models.
- [ ] Add traffic lanes, turning connections, stop placement and vehicle schedules/behavior.
- [ ] Add city landmarks, parks, bridges, industrial areas and residential courtyards.
- [ ] Add interiors and gameplay only after the geographic shell is stable.

## First representative area

Do not claim the whole city is complete after one test district. Select an area that includes a useful mix:
- a section of central streets and junctions;
- residential blocks and courtyards;
- shops/public services;
- at least one park or green space;
- a public-transport corridor and stops;
- a recognizable landmark.

The exact boundary is to be chosen after inspecting OSM coverage and balancing the amount of geometry with the current renderer's capabilities.

## Technical integration with current engine

Current repository already has a glTF 2.0 loader and an opt-in GPU scene diagnostic path. A first central-Sumy glTF blockout now exists, including generated road markings on larger road classes. The immediate integration goal is to render imported city meshes in the regular scene with the gameplay camera; OSM conversion should initially emit a simple intermediate representation and/or glTF assets so the existing asset pipeline can be exercised.

Do not mark the city pipeline complete merely because OSM data parses. Completion requires:
1. deterministic import output;
2. geometry validation tests;
3. a reproducible sample sector;
4. in-engine rendering and collision/navigation checks;
5. documented attribution and source provenance.

## Risks and constraints

- OSM completeness varies by street and feature; buildings may lack heights, entrances, addresses or use tags.
- A 2D footprint does not provide realistic facades, balconies, roofs or interiors. Those require original procedural rules and authored assets.
- OSM data license/attribution must be respected.
- Public transport route data may be incomplete or change; GPS real-time positions are not a static timetable.
- Do not scrape third-party map tiles for textures or use map screenshots as game textures.
- Real city infrastructure can change; date-stamp imported data and keep source IDs for future updates.
- Target 8 GB RAM / 720p remains a performance goal until measured on actual hardware.

## Acceptance criteria for the first city slice

- [ ] A documented Sumy area boundary and OSM extract provenance.
- [ ] Roads and junctions form a connected, traversable network.
- [ ] Building footprints align plausibly with roads and courtyards.
- [ ] Water/green areas are represented in the selected area where present.
- [ ] At least one verified transit route and stop set is represented.
- [ ] A sector loads in the custom engine and is visible through the regular gameplay camera.
- [ ] Collision/navigation data is separate from render geometry.
- [ ] Attribution and license notes ship with the data.
- [ ] Performance is measured and reported, not guessed.
