# SUMY-LIFE

Open-world life simulator set in Sumy, Ukraine, powered by a custom C++ game engine. The goal is a detailed, living version of the city with vehicles, interiors, jobs, shops, properties and Ukrainian atmosphere — while remaining scalable to modest PCs.

## Current status

**Early engine bootstrap — not yet a playable game.** The repository contains a minimal C++20 application entry point, CMake build configuration, an initial world configuration and development documentation.

## Build

Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build --config Release
```

Run the resulting `sumy_life` executable from the build output directory.

## Repository layout

- `src/` — application entry point
- `engine/` — custom engine code
- `config/` — world and game configuration
- `docs/ARCHITECTURE.md` — technical direction
- `docs/ROADMAP.md` — staged development plan

## Design goals

- Full-city Sumy world, expanded and validated district by district
- Real doors and streamed interiors rather than teleport markers
- Ukrainian hryvnia (₴) economy
- GTA-inspired minimap with an original visual identity
- Streaming, level of detail and scalable graphics for lower-end PCs

The 8 GB RAM / 720p / 30 FPS values are initial design targets, not measured performance guarantees. Exact city geometry and building data still need verification and suitable licensing.

## Development principles

Features are marked complete only after implementation and a reproducible check. See [the roadmap](docs/ROADMAP.md) and [architecture notes](docs/ARCHITECTURE.md).
