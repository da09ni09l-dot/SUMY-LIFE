# OpenStreetMap source data for Sumy

The city boundary is represented in OpenStreetMap by relation **3678531** (Sumy). The relation ID was cross-checked against OpenStreetMap-linked geographic references on 2026-12-30. Always re-check it when downloading a fresh extract.

## Queries

- `queries/sumy_city.overpassql` — tagged roads, building footprints, land use, green areas, water, public places and transit stop nodes within the Sumy city relation area.
- `queries/sumy_centre_sample.overpassql` — a deliberately small initial sample rectangle near central Sumy. This is a converter smoke-test area, not a final approved vertical-slice boundary.

## Download workflow

1. Open https://overpass-turbo.eu/
2. Open one of the query files and paste its contents into the editor.
3. Run the query and export raw data as OSM XML.
4. Save the city extract as `data/osm/source/sumy_city.osm` (do not commit a large raw extract until its size, provenance and repository storage strategy have been reviewed).
5. Convert locally:

   ```powershell
   python tools/osm_to_sumy.py data/osm/source/sumy_city.osm data/osm/generated/sumy_city.json
   ```

6. Inspect the feature counts and warnings before using the result in-game.

The converter is offline and deterministic for a given OSM XML file and projection origin. It converts nodes, ways and tagged multipolygon/boundary relations, joining member ways into outer and inner rings. The intermediate JSON is not itself a rendered city.

## Build a first 3D sector

After converting the OSM XML to the intermediate JSON, generate a first glTF 2.0 sector:

```powershell
python tools/osm_to_sumy.py data/osm/source/sumy_city.osm data/osm/generated/sumy_city.json
python tools/sumy_json_to_gltf.py data/osm/generated/sumy_city.json data/osm/generated/sumy_city.gltf
```

The glTF builder creates simple 3D road ribbons, extruded building footprints (height from `height` or `building:levels`, otherwise a 9 m placeholder), and flat green/water polygons and waterway ribbons. It uses embedded geometry and basic PBR material factors so the existing glTF loader can read the result. This is an early blockout, not final art: there are no facade details, windows, sidewalks, curbs, traffic markings, terrain elevation, textures or street furniture yet. Polygon holes are preserved by the OSM converter but currently skipped by the first mesh builder rather than incorrectly filled.

For a GPU diagnostic, run the existing application with:

```powershell
SUMY-LIFE.exe --gpu-scene-test data/osm/generated/sumy_city.gltf
```

This diagnostic normalizes the loaded scene to a test view; it is not yet the regular open-world camera or sector streaming path. Physical GPU runtime validation is still required.

## Attribution and license

OpenStreetMap data is available under the Open Database License (ODbL). Any distributed output derived from OSM must retain attribution to OpenStreetMap contributors and comply with the applicable ODbL requirements. Include an attribution in the game credits and in distributed data documentation. Do not use rendered map tiles or screenshots as world textures.

Attribution text: **© OpenStreetMap contributors** — https://www.openstreetmap.org/copyright

## Data hygiene

- Record the source URL/query, download date and extract checksum for every release.
- Keep raw source data separate from generated game data.
- Do not commit unreviewed or excessively large extracts.
- Validate named streets, transport stops and landmarks against current references before treating them as canonical.
