import json
import tempfile
import unittest
from pathlib import Path

from tools.osm_to_sumy import convert_osm, project_lon_lat


FIXTURE = """<?xml version="1.0" encoding="UTF-8"?>
<osm version="0.6">
  <node id="1" lat="50.9077" lon="34.7981"/>
  <node id="2" lat="50.9077" lon="34.7991"/>
  <node id="3" lat="50.9087" lon="34.7991"/>
  <node id="4" lat="50.9087" lon="34.7981"/>
  <node id="6" lat="50.9100" lon="34.8010"/>
  <node id="7" lat="50.9100" lon="34.8020"/>
  <node id="8" lat="50.9110" lon="34.8020"/>
  <node id="9" lat="50.9110" lon="34.8010"/>
  <node id="10" lat="50.9102" lon="34.8012"/>
  <node id="11" lat="50.9102" lon="34.8015"/>
  <node id="12" lat="50.9105" lon="34.8015"/>
  <node id="13" lat="50.9105" lon="34.8012"/>
  <node id="5" lat="50.9090" lon="34.8000">
    <tag k="name" v="Тестова зупинка"/>
    <tag k="highway" v="bus_stop"/>
  </node>
  <way id="10">
    <nd ref="1"/><nd ref="2"/>
    <tag k="highway" v="residential"/>
    <tag k="name" v="Тестова вулиця"/>
  </way>
  <way id="20">
    <nd ref="1"/><nd ref="2"/><nd ref="3"/><nd ref="4"/><nd ref="1"/>
    <tag k="building" v="apartments"/>
    <tag k="building:levels" v="5"/>
  </way>
  <way id="30">
    <nd ref="1"/><nd ref="2"/><nd ref="3"/><nd ref="4"/><nd ref="1"/>
    <tag k="leisure" v="park"/>
    <tag k="name" v="Тестовий парк"/>
  </way>
  <way id="40">
    <nd ref="1"/><nd ref="2"/>
    <tag k="waterway" v="stream"/>
  </way>
  <way id="50">
    <nd ref="1"/><nd ref="2"/><nd ref="3"/><nd ref="4"/><nd ref="1"/>
    <tag k="amenity" v="school"/>
    <tag k="name" v="Тестова школа"/>
  </way>
  <way id="60"><nd ref="6"/><nd ref="7"/><nd ref="8"/></way>
  <way id="61"><nd ref="8"/><nd ref="9"/><nd ref="6"/></way>
  <way id="62"><nd ref="10"/><nd ref="11"/><nd ref="12"/><nd ref="13"/><nd ref="10"/></way>
  <relation id="100">
    <member type="way" ref="60" role="outer"/>
    <member type="way" ref="61" role="outer"/>
    <member type="way" ref="62" role="inner"/>
    <tag k="type" v="multipolygon"/>
    <tag k="natural" v="water"/>
    <tag k="name" v="Тестове озеро"/>
  </relation>
</osm>
"""


class OSMConverterTests(unittest.TestCase):
    def test_local_projection_is_metric_and_origin_is_zero(self):
        self.assertEqual(project_lon_lat(34.7981, 50.9077, 34.7981, 50.9077), (0.0, 0.0))
        x, y = project_lon_lat(34.7991, 50.9087, 34.7981, 50.9077)
        self.assertGreater(x, 60.0)
        self.assertGreater(y, 100.0)

    def test_converts_roads_buildings_green_water_and_poi(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "fixture.osm"
            output = root / "sector.json"
            source.write_text(FIXTURE, encoding="utf-8")
            result = convert_osm(source, output, 50.9077, 34.7981)
            data = json.loads(output.read_text(encoding="utf-8"))

        self.assertEqual(result["counts"]["roads"], 1)
        self.assertEqual(result["counts"]["buildings"], 1)
        self.assertEqual(result["counts"]["green_areas"], 1)
        self.assertEqual(result["counts"]["water"], 2)
        self.assertEqual(data["water"][1]["source"]["type"], "relation")
        self.assertEqual(data["water"][1]["geometry"]["type"], "Polygon")
        self.assertEqual(len(data["water"][1]["geometry"]["coordinates"]), 2)
        self.assertEqual(result["counts"]["points_of_interest"], 2)
        self.assertEqual(data["points_of_interest"][1]["geometry"]["type"], "Polygon")
        self.assertEqual(data["source"]["license"], "ODbL-1.0")
        self.assertEqual(data["buildings"][0]["tags"]["building:levels"], "5")
        self.assertEqual(data["roads"][0]["name"], "Тестова вулиця")
        self.assertGreater(data["counts"]["road_graph_nodes"], 0)

    def test_rejects_malformed_xml(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "broken.osm"
            output = root / "out.json"
            source.write_text("<osm><node>", encoding="utf-8")
            with self.assertRaises(ValueError):
                convert_osm(source, output, 50.9077, 34.7981)
            self.assertFalse(output.exists())


if __name__ == "__main__":
    unittest.main()
