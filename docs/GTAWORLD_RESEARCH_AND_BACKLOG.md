# GTAWorld research for SUMY LIFE

Research date: 2026-12-30

## Executive conclusion

The reviewed gtaworld.org.ua pages are a useful catalogue of Ukrainian GTA projects and modding references, but the reviewed pages do not publish the source code of a standalone game engine. The featured projects GTA: KaskaD and GTA: Lviv are described as modifications built on the proprietary GTA: San Andreas engine. They are useful as design and production case studies, not as a drop-in source-code foundation for the custom SUMY LIFE engine.

Do not replace the existing C++/SDL3 engine with these game packages. Keep SUMY LIFE's own engine and evaluate only independently licensed source code, tools, data formats, or assets whose authors and redistribution terms can be verified.

## Reviewed material

### 1. GTA: KaskaD — Ivano-Frankivsk
- Category page: https://gtaworld.org.ua/gta-kaskad
- Project/download information: https://gtaworld.org.ua/3848-zavantazhyty-gta-kaskad-ivano-frankivsk.html
- Demo information: https://gtaworld.org.ua/1146-zavantazhyty-gta-kaskad-demo.html
- The site describes a San Andreas-based modification recreating the Kaskad district, with buildings, vehicles, story missions, a gym and a club.
- The demo page points to a full-game download instruction; it does not offer engine source code.
- Use as a case study for district-scale urban reconstruction, mission/activity design, and prioritizing recognizable landmarks.
- Do not import the packaged game or proprietary GTA files into SUMY LIFE.

### 2. GTA: Lviv — Rayon Psykhiv
- Category page: https://gtaworld.org.ua/gta-lviv
- Project page: https://gtaworld.org.ua/840-gta-ljviv-rajon-psyxiv.html
- The page describes a PC project built on GTA: San Andreas, with a Syhiv map, large residential buildings, supermarkets, trolleybuses, trams, apartments and mansions.
- The archive also refers to building models, a stairwell/interior that can be entered, and tram track work.
- Use as a case study for Ukrainian city asset lists, transport variety, building entrances, and district-level scope.
- The project page offers a packaged game download, not a public engine source repository. Obtain explicit permission before reusing any project-specific models, textures, maps, scripts, branding, or other assets.

### 3. Modding tools and asset catalogues
- GTA.com.ua tools catalogue: https://gta.com.ua/uk/files/gta-san-andreas/tools
- GTA.com.ua San Andreas files: https://gta.com.ua/files/gta-san-andreas
- The catalogues list modding utilities, CLEO scripts, vehicle models, skins, textures and other files. A catalogue entry or downloadable archive is not evidence of an open-source license.
- Candidate tools may be evaluated for workflow inspiration only. Before using any executable or archive, verify provenance, scan it, inspect its contents, and check the author's license. Do not run unknown binaries on the development machine.

### 4. Site's Ukrainian localization work
- https://gtaworld.org.ua/6-ukranzacja-gta-san-andreas-versja-2-0.html
- This is a useful historical reference for Ukrainian interface terminology, alphabet/font support, hryvnia display and localization QA. It is not a game-engine source.

## What can be transferred into SUMY LIFE as knowledge

1. **Urban-world production:** split Sumy into districts and recognizable subareas; build a list of landmarks, residential blocks, shops, transport corridors and public spaces.
2. **Building pipeline:** establish reusable apartment-block modules, unique landmark buildings, entrances, stairwells and selected interiors.
3. **Transport content:** plan trolleybuses, buses, trams where appropriate to Sumy's real transport, plus civilian vehicles; create original/licensed models.
4. **Gameplay activity catalogue:** jobs, shops, gyms, clubs and missions can inform a new original life-simulation design.
5. **Localization:** Ukrainian-first UI, correct Ukrainian typography, hryvnia formatting and terminology.
6. **Asset workflow research:** investigate open tools and documented formats for modeling/importing; do not assume GTA-specific DFF/TXD/IMG or CLEO assets are directly compatible with the glTF/SDL GPU pipeline.

## Recommended implementation backlog

### P0 — Protect and verify the foundation
- [ ] Keep the current custom C++20 + SDL3 engine as the target runtime.
- [ ] Preserve the existing GPU/glTF work; do not replace it with a GTA executable or mod package.
- [ ] Add an asset provenance register: source, author, license, permitted use, modifications, attribution and redistribution conditions.
- [ ] Do not add GTA proprietary game files, executable files, original map data, audio, models, textures or scripts to the repository.

### P1 — Audit reusable open-source tooling
- [ ] Identify exact tools used to inspect/export 3D assets and map data; prefer open-source tools with explicit licenses.
- [ ] Evaluate Blender and open glTF pipelines for original SUMY LIFE assets.
- [ ] Evaluate open geographic data (for example, OpenStreetMap under its applicable attribution/share-alike terms) for road/building layout; independently verify coverage and data quality.
- [ ] If a GTA modding tool is considered, inspect its source repository and license rather than relying on a download page.
- [ ] Test any accepted import/export path with a tiny original sample asset before adapting production content.

### P2 — Build a Sumy content plan inspired by the case studies
- [ ] Define the first representative Sumy vertical-slice district and its real-world boundaries.
- [ ] Inventory roads, intersections, building footprints, landmarks, transit stops, shops, green spaces and terrain.
- [ ] Create original modular building kits and a small set of unique landmarks.
- [ ] Define enterable-building classes: exterior-only, reusable interior, bespoke interior.
- [ ] Define a realistic local transport plan and original/licensed vehicle asset requirements.
- [ ] Create an original Ukrainian UI/localization glossary and UAH formatting rules.

### P3 — Continue engine implementation
- [ ] Complete runtime verification of SDL GPU device creation and swapchain presentation on supported hardware.
- [ ] Integrate glTF scene rendering into the regular gameplay scene, including camera matrices, materials and textures.
- [ ] Add terrain/road data ingestion, city-sector streaming, collision and navigation foundations.
- [ ] Add building placement, LOD and memory budgets for the 8 GB RAM target.
- [ ] Build and profile the first Sumy district before expanding city coverage.

### P4 — Gameplay and online foundations
- [ ] Implement character controller, camera, physical doors and on-demand interiors.
- [ ] Add vehicle entry/exit, traffic and pedestrian foundations.
- [ ] Add shops, inventory, jobs, UAH economy and persistence.
- [ ] Keep simulation independent from rendering so an authoritative multiplayer server can be added later.

## Reuse decision rules

- **Green:** ideas, publicly documented workflows, independently developed code under a compatible explicit license, or assets with written permission and clear redistribution rights.
- **Yellow:** downloadable mods, model packs, maps, scripts, tools or formats with unclear authorship/license. Research only until rights are verified.
- **Red:** proprietary GTA: San Andreas engine/code, executable, original assets, extracted game content, or copied project assets without permission. Do not import into SUMY LIFE.

## Sources reviewed

- https://gtaworld.org.ua/
- https://gtaworld.org.ua/gta-kaskad
- https://gtaworld.org.ua/3848-zavantazhyty-gta-kaskad-ivano-frankivsk.html
- https://gtaworld.org.ua/1146-zavantazhyty-gta-kaskad-demo.html
- https://gtaworld.org.ua/gta-lviv
- https://gtaworld.org.ua/840-gta-ljviv-rajon-psyxiv.html
- https://gta.com.ua/uk/files/gta-san-andreas/tools
- https://gta.com.ua/files/gta-san-andreas

## Verification status

This is a web-page research audit, not a source-code audit. No third-party code or assets have been downloaded, executed, copied, or merged into SUMY LIFE. No permissions have been obtained from the creators of GTA: KaskaD or GTA: Lviv. Any future code reuse requires a separate repository-level license and dependency review.
