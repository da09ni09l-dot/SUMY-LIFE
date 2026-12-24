# SUMY-LIFE — Engine Architecture

## Project direction

SUMY-LIFE is an open-world life simulator set in Sumy, Ukraine. It is being built around a custom C++ engine, with a focus on realistic city spaces and modest-PC performance.

## Initial technical baseline

- Language: C++20
- Build system: CMake 3.20+
- Renderer: custom renderer planned, starting with a conservative graphics baseline
- Physics: isolated behind an engine interface so implementation can change
- World data: external JSON and glTF assets
- World streaming: load nearby city sectors and release distant sectors
- Currency: Ukrainian hryvnia (UAH, ₴)

Third-party libraries will be introduced behind clear interfaces and pinned to known versions. The first bootstrap intentionally has no external runtime dependencies.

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

## Current status

The repository currently contains a minimal C++ application bootstrap and project configuration. There is no playable renderer, map, character controller, or finished city yet.
