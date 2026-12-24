# SUMY-LIFE — Engine Architecture

## Project direction

SUMY-LIFE is an open-world life simulator set in Sumy, Ukraine. It is being built around a custom C++ engine, with a focus on realistic city spaces and modest-PC performance.

## Initial technical baseline

- Language: C++20
- Build system: CMake 3.20+
- Window/input: SDL3
- Current renderer: CPU-side camera projection and triangle depth sorting, submitted to SDL_RenderGeometry
- Next renderer milestone: SDL3 GPU API with a depth buffer, shaders, materials and explicit GPU resource lifetime
- Physics: isolated behind an engine interface so implementation can change
- World data: external JSON and glTF assets
- World streaming: load nearby city sectors and release distant sectors
- Currency: Ukrainian hryvnia (UAH, ₴)

Third-party libraries are pinned to known versions. SDL3 is fetched by CMake at the pinned release tag. The current renderer is intentionally a small stepping stone; it is not the final graphics architecture. The GPU backend will be introduced incrementally and validated in CI before replacing the fallback.

## Planned engine modules

| Module | Responsibility |
| --- | --- |
| Core | startup, logging, configuration, timing |
| Platform | window, input, filesystem |
| Renderer | materials, meshes, lighting, visibility |
| World | city sectors, roads, buildings, streaming |
| Physics | collision, vehicles, doors, character movement |
| Audio | ambience, traffic, interiors, radio |
| Gameplay | player needs, jobs, money, inventory |
| UI | HUD, phone, map, shop and property menus |
| Save | player state, properties, vehicles, settings |

## Performance principles

1. Stream the city by sectors instead of keeping the entire world active.
2. Use level of detail for buildings, vehicles, and props.
3. Use occlusion and distance culling.
4. Keep collision meshes simpler than visual meshes.
5. Reuse materials and meshes where possible.
6. Load interiors on demand when a player opens a real door.
7. Keep low-quality settings viable at 8 GB RAM; this is a target, not a measured result.

## City data and accuracy

The city layout should be based on verifiable geographic data and original or appropriately licensed assets. The initial district list in config/world.json is a planning scaffold. Exact building footprints, road geometry, and addresses must be sourced and validated before being treated as complete.

## Current renderer limitations

The prototype builds simple box geometry, projects it through a movable camera, sorts triangles from far to near, and submits them to SDL_RenderGeometry. It does not yet have a hardware depth buffer, texture mapping, real-world building meshes, collision, or advanced lighting. The current scene is a generic city-street test scene, not a geographically accurate section of Sumy.

## Current status

The repository contains the C++ application bootstrap, SDL3 platform layer, a basic 3D street-scene prototype, and project documentation. The first Windows CI build has passed. Character control, vehicles, a real city map, interiors, and life simulation remain future milestones.
