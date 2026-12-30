#!/usr/bin/env python3
"""Convert an OpenStreetMap XML extract into SUMY LIFE's local metric JSON.

This is an offline build tool. It does not make network requests and does not
consume rendered map tiles. OSM data attribution is retained in the output.
"""
from __future__ import annotations

import argparse
import json
import math
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any

SCHEMA_VERSION = 1
OSM_ATTRIBUTION = "© OpenStreetMap contributors"
EARTH_RADIUS_M = 6_371_008.8

ROAD_CLASSES = {
    "motorway", "motorway_link", "trunk", "trunk_link", "primary",
    "primary_link", "secondary", "secondary_link", "tertiary",
    "tertiary_link", "unclassified", "residential", "living_street",
    "service", "pedestrian", "track", "road", "busway",
}
GREEN_KEYS = {"leisure": {"park", "garden", "playground", "recreation_ground"},
              "landuse": {"grass", "forest", "meadow", "village_green", "recreation_ground"},
              "natural": {"wood", "grassland", "scrub", "heath"}}
POI_KEYS = {"amenity", "shop", "tourism", "historic", "public_transport", "healthcare", "office"}


def project_lon_lat(lon: float, lat: float, origin_lon: float, origin_lat: float) -> tuple[float, float]:
    """Local equirectangular projection, adequate for city-scale sectors."""
    if not all(math.isfinite(v) for v in (lon, lat, origin_lon, origin_lat)):
        raise ValueError("coordinates must be finite")
    if not -180.0 <= lon <= 180.0 or not -90.0 <= lat <= 90.0:
        raise ValueError("longitude/latitude out of range")
    lat0 = math.radians(origin_lat)
    x = EARTH_RADIUS_M * math.radians(lon - origin_lon) * math.cos(lat0)
    y = EARTH_RADIUS_M * math.radians(lat - origin_lat)
    return (round(x, 3), round(y, 3))


def _tags(element: ET.Element) -> dict[str, str]:
    return {tag.attrib["k"]: tag.attrib["v"] for tag in element.findall("tag")
            if "k" in tag.attrib and "v" in tag.attrib}


def _is_area(tags: dict[str, str]) -> bool:
    return (tags.get("area") == "yes" or "building" in tags
            or tags.get("landuse") in {"grass", "forest", "meadow", "residential", "industrial", "commercial", "retail"}
            or tags.get("leisure") in {"park", "garden", "playground", "recreation_ground"}
            or tags.get("natural") in {"wood", "grassland", "scrub", "heath", "water"}
            or tags.get("water") is not None or tags.get("waterway") in {"riverbank", "dock", "boatyard"}
            or bool(POI_KEYS.intersection(tags)))


def _feature(osm_id: str, tags: dict[str, str], geometry: dict[str, Any]) -> dict[str, Any]:
    result: dict[str, Any] = {"source": {"type": "way", "id": osm_id}, "tags": tags, "geometry": geometry}
    if "name" in tags:
        result["name"] = tags["name"]
    return result


def convert_osm(input_path: Path, output_path: Path, origin_lat: float, origin_lon: float) -> dict[str, Any]:
    nodes: dict[str, tuple[float, float]] = {}
    ways: list[tuple[str, list[str], dict[str, str]]] = []
    node_pois: list[dict[str, Any]] = []
    warnings: list[str] = []

    try:
        with input_path.open("rb") as source_stream:
            for event, element in ET.iterparse(source_stream, events=("end",)):
                if element.tag == "node":
                    osm_id = element.attrib.get("id")
                    if not osm_id:
                        warnings.append("Skipped node without id")
                        element.clear()
                        continue
                    try:
                        lon = float(element.attrib["lon"])
                        lat = float(element.attrib["lat"])
                        xy = project_lon_lat(lon, lat, origin_lon, origin_lat)
                    except (KeyError, ValueError) as exc:
                        warnings.append(f"Skipped node {osm_id}: {exc}")
                        element.clear()
                        continue
                    nodes[osm_id] = xy
                    tags = _tags(element)
                    if tags and (POI_KEYS.intersection(tags) or tags.get("highway") == "bus_stop"
                                 or tags.get("railway") in {"tram_stop", "station"}):
                        item: dict[str, Any] = {
                            "source": {"type": "node", "id": osm_id},
                            "tags": tags,
                            "geometry": {"type": "Point", "coordinates": list(xy)},
                        }
                        if "name" in tags:
                            item["name"] = tags["name"]
                        node_pois.append(item)
                elif element.tag == "way":
                    osm_id = element.attrib.get("id")
                    refs = [nd.attrib["ref"] for nd in element.findall("nd") if "ref" in nd.attrib]
                    tags = _tags(element)
                    if osm_id and tags:
                        ways.append((osm_id, refs, tags))
                if element.tag in {"node", "way"}:
                    element.clear()
    except ET.ParseError as exc:
        raise ValueError(f"invalid OSM XML: {exc}") from exc

    roads: list[dict[str, Any]] = []
    buildings: list[dict[str, Any]] = []
    water: list[dict[str, Any]] = []
    green: list[dict[str, Any]] = []
    pois = node_pois[:]
    other_areas: list[dict[str, Any]] = []
    road_nodes: dict[str, dict[str, Any]] = {}

    for osm_id, refs, tags in ways:
        coords = [nodes[ref] for ref in refs if ref in nodes]
        if len(coords) < 2:
            warnings.append(f"Skipped way {osm_id}: fewer than two resolvable nodes")
            continue

        is_closed = len(refs) >= 4 and refs[0] == refs[-1] and len(coords) >= 4
        if "highway" in tags and tags["highway"] in ROAD_CLASSES:
            roads.append(_feature(osm_id, tags, {"type": "LineString", "coordinates": [list(p) for p in coords]}))
            for ref in refs:
                if ref in nodes:
                    road_nodes.setdefault(ref, {"id": ref, "position": list(nodes[ref]), "ways": []})["ways"].append(osm_id)
        elif tags.get("waterway") in {"river", "stream", "canal", "drain", "ditch"}:
            water.append(_feature(osm_id, tags, {"type": "LineString", "coordinates": [list(p) for p in coords]}))
        elif is_closed and _is_area(tags):
            item = _feature(osm_id, tags, {"type": "Polygon", "coordinates": [[list(p) for p in coords]]})
            if "building" in tags:
                buildings.append(item)
            elif tags.get("natural") == "water" or "water" in tags or "waterway" in tags:
                water.append(item)
            elif any(tags.get(key) in values for key, values in GREEN_KEYS.items()):
                green.append(item)
            elif tags.get("landuse") in {"residential", "industrial", "commercial", "retail"}:
                other_areas.append(item)
            elif POI_KEYS.intersection(tags):
                pois.append(item)
            else:
                other_areas.append(item)
        elif POI_KEYS.intersection(tags) or tags.get("highway") == "bus_stop":
            item = _feature(osm_id, tags, {"type": "LineString", "coordinates": [list(p) for p in coords]})
            pois.append(item)

    result: dict[str, Any] = {
        "schema_version": SCHEMA_VERSION,
        "world_id": "sumy_ukraine",
        "source": {
            "dataset": "OpenStreetMap",
            "attribution": OSM_ATTRIBUTION,
            "license": "ODbL-1.0",
            "input_file": input_path.name,
            "note": "Keep attribution and comply with ODbL when distributing OSM-derived data.",
        },
        "projection": {
            "name": "local_equirectangular",
            "origin": {"latitude": origin_lat, "longitude": origin_lon},
            "units": "meters",
            "axis": "x east, y north",
        },
        "counts": {
            "nodes": len(nodes), "ways": len(ways), "roads": len(roads),
            "buildings": len(buildings), "water": len(water), "green_areas": len(green),
            "points_of_interest": len(pois), "other_areas": len(other_areas),
            "road_graph_nodes": len(road_nodes),
        },
        "roads": roads,
        "road_graph_nodes": list(road_nodes.values()),
        "buildings": buildings,
        "water": water,
        "green_areas": green,
        "points_of_interest": pois,
        "other_areas": other_areas,
        "warnings": warnings,
    }
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(json.dumps(result, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="OSM XML (.osm) input file")
    parser.add_argument("output", type=Path, help="SUMY LIFE JSON output file")
    parser.add_argument("--origin-lat", type=float, default=50.9077, help="local projection origin latitude (default: Sumy center)")
    parser.add_argument("--origin-lon", type=float, default=34.7981, help="local projection origin longitude (default: Sumy center)")
    args = parser.parse_args()
    try:
        result = convert_osm(args.input, args.output, args.origin_lat, args.origin_lon)
    except (OSError, ValueError) as exc:
        print(f"OSM conversion failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps(result["counts"], ensure_ascii=False, indent=2))
    print(f"Wrote {args.output}")
    if result["warnings"]:
        print(f"Warnings: {len(result['warnings'])}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
