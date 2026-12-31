import json
import tempfile
import unittest
from pathlib import Path

from tools.sumy_json_to_gltf import build_gltf, triangulate, _clip_polyline, _clip_ring


class SumySectorBuilderTests(unittest.TestCase):
    def test_triangulates_concave_polygon(self):
        points = [(0, 0), (3, 0), (3, 3), (1.5, 1), (0, 3)]
        triangles = triangulate(points)
        self.assertEqual(len(triangles), len(points) - 2)

    def test_clips_long_roads_and_polygons_to_sector_bounds(self):
        bounds = [-10.0, -10.0, 10.0, 10.0]
        lines = _clip_polyline([[-100, 0], [100, 0]], bounds)
        self.assertEqual(len(lines), 1)
        self.assertAlmostEqual(lines[0][0][0], -10.0)
        self.assertAlmostEqual(lines[0][0][1], 0.0)
        self.assertAlmostEqual(lines[0][1][0], 10.0)
        self.assertAlmostEqual(lines[0][1][1], 0.0)
        ring = _clip_ring([(-20, -20), (20, -20), (20, 20), (-20, 20)], bounds)
        self.assertEqual(set(ring), {(-10.0, -10.0), (10.0, -10.0), (10.0, 10.0), (-10.0, 10.0)})

    def test_builds_embedded_gltf_with_extruded_building_and_road(self):
        world = {
            "roads": [{
                "tags": {"highway": "residential"},
                "geometry": {"type": "LineString", "coordinates": [[0, 0], [20, 0], [20, 20]]}
            }],
            "buildings": [{
                "tags": {"building": "house", "height": "6"},
                "geometry": {"type": "MultiPolygon", "coordinates": [
                    [[[14, 2], [18, 2], [18, 7], [14, 7], [14, 2]]]
                ]}
            }, {
                "tags": {"building": "apartments", "building:levels": "4"},
                "geometry": {"type": "Polygon", "coordinates": [[[2, 2], [12, 2], [12, 10], [2, 10], [2, 2]]]}
            }],
            "green_areas": [{
                "tags": {"leisure": "park"},
                "geometry": {"type": "Polygon", "coordinates": [[[22, 2], [28, 2], [28, 8], [22, 8], [22, 2]]]}
            }],
            "points_of_interest": [{
                "tags": {"highway": "bus_stop", "name": "Тестова зупинка"},
                "geometry": {"type": "Point", "coordinates": [5, 1]}
            }],
            "water": [{
                "tags": {"waterway": "stream"},
                "geometry": {"type": "LineString", "coordinates": [[0, 5], [20, 5]]}
            }],
        }
        with tempfile.TemporaryDirectory() as temp:
            output = Path(temp) / "sector.gltf"
            counts = build_gltf(world, output)
            gltf = json.loads(output.read_text(encoding="utf-8"))
        self.assertEqual(counts["buildings_extruded"], 2)
        self.assertEqual(counts["road_segments"], 2)
        self.assertEqual(counts["waterway_segments"], 1)
        self.assertEqual(counts["green_polygons"], 1)
        self.assertEqual(counts["bus_stop_signs"], 1)
        self.assertEqual(counts["roof_parapet_buildings"], 2)
        self.assertGreater(counts["residential_balconies"], 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "balcony")["primitives"]), 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "roof_detail")["primitives"]), 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "bus_stop")["primitives"]), 0)
        self.assertEqual(counts["mesh_count"], 16)
        self.assertEqual(counts["entrance_doors"], 2)
        self.assertEqual(counts["entrance_details"], 2)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "entrance_steps")["primitives"]), 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "entrance_canopy")["primitives"]), 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "door")["primitives"]), 0)
        self.assertGreater(counts["sidewalk_segments"], 0)
        self.assertGreater(counts["curb_segments"], 0)
        self.assertGreater(counts["road_marking_segments"], 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "road_marking")["primitives"]), 0)
        self.assertEqual(counts["mesh_count"], 17)
        self.assertGreater(counts["facade_window_panels"], 0)
        self.assertGreater(counts["night_illuminated_window_panels"], 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "window_lit")["primitives"]), 0)
        self.assertGreater(len(next(m for m in gltf["meshes"] if m["name"] == "entrance_light")["primitives"]), 0)
        self.assertTrue(gltf["buffers"][0]["uri"].startswith("data:application/octet-stream;base64,"))
        self.assertEqual(gltf["asset"]["version"], "2.0")
        self.assertTrue(all("pbrMetallicRoughness" in material for material in gltf["materials"]))
        self.assertTrue(all(primitive["material"] < len(gltf["materials"])
                            for mesh in gltf["meshes"] for primitive in mesh["primitives"]))
        self.assertGreater(counts["triangles"], 0)


if __name__ == "__main__":
    unittest.main()
