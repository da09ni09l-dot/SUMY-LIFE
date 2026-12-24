# SUMY-LIFE

Open-world life simulator set in Sumy, Ukraine, powered by a custom C++ game engine. The goal is a detailed, living version of the city with vehicles, interiors, jobs, shops, properties and Ukrainian atmosphere — while remaining scalable to modest PCs.

## Current status

**Early 3D engine prototype — not yet a playable game.** The repository contains a C++20 application, an SDL3 window and event loop, a software-projected 3D street scene, keyboard camera movement, an FPS counter, and an initial Sumy world configuration.

## Build

Requirements: CMake 3.20+, Git, and a C++20 compiler. CMake downloads the pinned SDL3 source dependency during configuration.

```bash
cmake -S . -B build
cmake --build build --config Release
```

Run the resulting `sumy_life` executable from the build output directory. Controls: WASD to move, arrow keys or Q/E to look, Space/Left Ctrl to move vertically, Escape to quit.

## Repository layout

- `src/` — application entry point
- `engine/` — custom engine code and renderer
- `config/` — world and game configuration
- `docs/ARCHITECTURE.md` — technical direction
- `docs/ROADMAP.md` — staged development plan
- `docs/PROGRESS.md` — current implementation progress and limitations

## Design goals

- Full-city Sumy world, expanded and validated district by district
- Real doors and streamed interiors rather than teleport markers
- Ukrainian hryvnia (₴) economy
- GTA-inspired minimap with an original visual identity
- Streaming, level of detail and scalable graphics for lower-end PCs

The 8 GB RAM / 720p / 30 FPS values are initial design targets, not measured performance guarantees. Exact city geometry and building data still need verification and suitable licensing.

## Development principles

Features are marked complete only after implementation and a reproducible check. See [the roadmap](docs/ROADMAP.md), [progress tracker](docs/PROGRESS.md), and [architecture notes](docs/ARCHITECTURE.md).
