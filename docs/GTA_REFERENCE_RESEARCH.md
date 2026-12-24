# GTA: San Andreas reference research for SUMY LIFE

## Decision

Use GTA: San Andreas as a gameplay and world-streaming reference, not as a source of proprietary game content. SUMY LIFE remains its own C++20 / SDL3 engine and its own Sumy world. Do not replace the engine with Unity or RenderWare.

## Repositories reviewed

### openSA — https://github.com/LakoMoor/openSA

- C++ reimplementation of parts of the San Andreas runtime, built on librw.
- Repository declares the MIT License; preserve its copyright and license notice if any code is ever reused.
- README describes it as early-stage and explicitly says it is a data/streaming layer plus viewers, not a playable game.
- It expects the user's own GTA:SA data/model files for its viewers. SUMY LIFE must not bundle those proprietary files.
- Useful research topics: IDE/IPL world placement, DFF/TXD asset loading concepts, sector streaming, LOD, collision data, path nodes, ambient traffic and pedestrians.
- Not a drop-in base: it depends on librw and GTA-specific data formats/semantics. Port only isolated, reviewed, independently useful algorithms if they can be cleanly separated from proprietary formats and fit our engine.

### SanAndreasUnity — https://github.com/in0finite/SanAndreasUnity

- Open-source reimplementation in Unity, published under MIT.
- README says it requires the user's own GTA installation and is a framework focused on gameplay/modding, not a complete reimplementation.
- Useful as a feature reference for player control, vehicles, world interactions and modular gameplay.
- Not a code foundation for SUMY LIFE because it is Unity/C# and would conflict with our custom C++ engine direction.

### gta-reversed — https://github.com/gta-reversed/gta-reversed

- Reverse-engineered San Andreas implementation. Its README describes a project that patches/replaces functions in the original game and requires original executable/assets.
- Do not import it into SUMY LIFE. Use only high-level public descriptions as historical/technical context, not copied game code or game data.

## Content and licensing rules

- Do not copy or distribute Rockstar executable code, maps, models, textures, audio, missions, scripts, names/logos or extracted game assets.
- Do not make SUMY LIFE depend on a GTA installation.
- Prefer original assets, public/open geographic datasets with compatible licenses, and assets with explicit commercial-use permissions.
- MIT-licensed third-party code may be considered only after file-level license/provenance review, dependency isolation, and preservation of required notices. A repository-level MIT license does not grant rights to third-party game assets or dependencies.

## What we can adapt as design patterns

1. Sector-based world streaming with explicit memory budgets and LOD.
2. Separate world placement data from mesh/material assets.
3. Collision meshes distinct from render meshes.
4. Vehicle handling separated from vehicle presentation.
5. Pedestrian/traffic navigation graphs and spawn/despawn regions.
6. Time-of-day, weather, ambient audio and zone-based population systems.
7. Scriptable missions/interactions, but implemented with our own data and APIs.

## SUMY LIFE implementation sequence

1. Keep the existing SDL3 GPU renderer and glTF CPU geometry loader as the engine foundation.
2. Finish GPU mesh upload/draw and integrate the glTF loader.
3. Define our own city-sector schema (roads, building footprints, entrances, props, navigation, LOD).
4. Build Sumy geography from verifiable, appropriately licensed geographic sources; create original building/vehicle/character assets.
5. Add streamed collision, player movement, vehicles, pedestrians/traffic, doors/interiors and gameplay systems as independent C++ modules.
6. Add performance budgets and test against the stated 8 GB RAM / 720p low-settings target; treat this as unverified until measured.

## Scope note

This research does not mean GTA:SA code or assets have been imported. No engine migration or gameplay feature implementation is claimed by this document. The next concrete engineering task remains the GPU mesh upload/indexed-draw path in the existing SUMY LIFE engine.
