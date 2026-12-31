#!/usr/bin/env python3
"""Build a first low-poly 3D Sumy sector from the OSM intermediate JSON."""
from __future__ import annotations

import argparse
import base64
import json
import math
import struct
import sys
from pathlib import Path
from typing import Any

MATERIALS = {
    "road": {"name": "Asphalt", "pbrMetallicRoughness": {"baseColorFactor": [0.16, 0.17, 0.18, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.92}},
    "road_marking": {"name": "White road lane markings", "pbrMetallicRoughness": {"baseColorFactor": [0.88, 0.87, 0.79, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.86}},
    "building": {"name": "Building plaster", "pbrMetallicRoughness": {"baseColorFactor": [0.68, 0.63, 0.54, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.88}},
    "balcony": {"name": "Concrete balcony slabs and metal railings", "pbrMetallicRoughness": {"baseColorFactor": [0.40, 0.41, 0.40, 1.0], "metallicFactor": 0.22, "roughnessFactor": 0.78}},
    "roof_detail": {"name": "Flat roof parapet and coping", "pbrMetallicRoughness": {"baseColorFactor": [0.48, 0.46, 0.42, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.9}},
    "green": {"name": "Grass", "pbrMetallicRoughness": {"baseColorFactor": [0.16, 0.32, 0.13, 1.0], "metallicFactor": 0.0, "roughnessFactor": 1.0}},
    "water": {"name": "Water", "pbrMetallicRoughness": {"baseColorFactor": [0.08, 0.28, 0.42, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.3}},
    "poi": {"name": "Public place", "pbrMetallicRoughness": {"baseColorFactor": [0.62, 0.48, 0.27, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.85}},
    "window": {"name": "Blue-grey exterior glazing", "pbrMetallicRoughness": {"baseColorFactor": [0.20, 0.34, 0.40, 1.0], "metallicFactor": 0.18, "roughnessFactor": 0.28}},
    "window_lit": {"name": "Warm illuminated apartment windows (night variant)", "emissiveFactor": [1.0, 0.48, 0.16], "pbrMetallicRoughness": {"baseColorFactor": [1.0, 0.66, 0.30, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.55}},
    "sidewalk": {"name": "Concrete sidewalk", "pbrMetallicRoughness": {"baseColorFactor": [0.48, 0.47, 0.43, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.95}},
    "curb": {"name": "Concrete curb", "pbrMetallicRoughness": {"baseColorFactor": [0.62, 0.60, 0.54, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.88}},
    "door": {"name": "Exterior entrance door", "pbrMetallicRoughness": {"baseColorFactor": [0.22, 0.16, 0.11, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.72}},
    "doorframe": {"name": "Entrance door frame", "pbrMetallicRoughness": {"baseColorFactor": [0.60, 0.56, 0.47, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.82}},
    "entrance_steps": {"name": "Concrete entrance steps", "pbrMetallicRoughness": {"baseColorFactor": [0.43, 0.42, 0.39, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.94}},
    "entrance_canopy": {"name": "Entrance canopy metal and concrete", "pbrMetallicRoughness": {"baseColorFactor": [0.28, 0.30, 0.31, 1.0], "metallicFactor": 0.12, "roughnessFactor": 0.7}},
    "entrance_light": {"name": "Warm entrance lamp (night variant)", "emissiveFactor": [1.0, 0.55, 0.22], "pbrMetallicRoughness": {"baseColorFactor": [1.0, 0.78, 0.42, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.4}},
    "bus_stop": {"name": "Blue public transport stop sign", "pbrMetallicRoughness": {"baseColorFactor": [0.08, 0.28, 0.68, 1.0], "metallicFactor": 0.05, "roughnessFactor": 0.62}},
}
ROAD_WIDTHS = {
    "motorway": 10.0, "trunk": 9.0, "primary": 8.0, "secondary": 7.0,
    "tertiary": 6.0, "residential": 5.0, "living_street": 4.0,
    "service": 3.0, "pedestrian": 3.0, "track": 2.5, "path": 1.5,
}


class MeshBuilder:
    def __init__(self) -> None:
        self.vertices: list[tuple[float, float, float, float, float, float, float, float]] = []
        self.indices: list[int] = []

    def triangle(self, a: tuple[float, float, float], b: tuple[float, float, float],
                 c: tuple[float, float, float], normal: tuple[float, float, float],
                 uv_a=(0.0, 0.0), uv_b=(1.0, 0.0), uv_c=(1.0, 1.0)) -> None:
        base = len(self.vertices)
        for p, uv in zip((a, b, c), (uv_a, uv_b, uv_c)):
            self.vertices.append((p[0], p[1], p[2], normal[0], normal[1], normal[2], uv[0], uv[1]))
        self.indices.extend((base, base + 1, base + 2))


def _clean_ring(ring: list[list[float]]) -> list[tuple[float, float]]:
    points = [(float(p[0]), float(p[1])) for p in ring]
    if len(points) > 1 and points[0] == points[-1]:
        points.pop()
    compact: list[tuple[float, float]] = []
    for point in points:
        if not compact or point != compact[-1]:
            compact.append(point)
    return compact


def _clip_segment(a: tuple[float, float], b: tuple[float, float],
                  bounds: list[float]) -> tuple[tuple[float, float], tuple[float, float]] | None:
    xmin, ymin, xmax, ymax = bounds
    dx, dy = b[0] - a[0], b[1] - a[1]
    p = (-dx, dx, -dy, dy)
    q = (a[0] - xmin, xmax - a[0], a[1] - ymin, ymax - a[1])
    u0, u1 = 0.0, 1.0
    for pi, qi in zip(p, q):
        if abs(pi) < 1e-12:
            if qi < 0:
                return None
            continue
        ratio = qi / pi
        if pi < 0:
            u0 = max(u0, ratio)
        else:
            u1 = min(u1, ratio)
        if u0 > u1:
            return None
    return ((a[0] + u0 * dx, a[1] + u0 * dy),
            (a[0] + u1 * dx, a[1] + u1 * dy))


def _clip_polyline(coords: list[list[float]], bounds: list[float] | None) -> list[list[list[float]]]:
    if not bounds:
        return [coords] if len(coords) >= 2 else []
    output: list[list[list[float]]] = []
    current: list[list[float]] = []
    for i in range(len(coords) - 1):
        clipped = _clip_segment((float(coords[i][0]), float(coords[i][1])),
                                 (float(coords[i + 1][0]), float(coords[i + 1][1])), bounds)
        if clipped is None:
            if len(current) >= 2:
                output.append(current)
            current = []
            continue
        start, end = clipped
        start_point, end_point = [start[0], start[1]], [end[0], end[1]]
        if current and math.dist(current[-1], start_point) < 1e-5:
            current.append(end_point)
        else:
            if len(current) >= 2:
                output.append(current)
            current = [start_point, end_point]
    if len(current) >= 2:
        output.append(current)
    return output


def _clip_ring(points: list[tuple[float, float]], bounds: list[float] | None) -> list[tuple[float, float]]:
    if not bounds or not points:
        return points
    xmin, ymin, xmax, ymax = bounds
    edges = (
        (lambda p: p[0] >= xmin, lambda a, b: (xmin, a[1] + (b[1] - a[1]) * (xmin - a[0]) / (b[0] - a[0]))),
        (lambda p: p[0] <= xmax, lambda a, b: (xmax, a[1] + (b[1] - a[1]) * (xmax - a[0]) / (b[0] - a[0]))),
        (lambda p: p[1] >= ymin, lambda a, b: (a[0] + (b[0] - a[0]) * (ymin - a[1]) / (b[1] - a[1]), ymin)),
        (lambda p: p[1] <= ymax, lambda a, b: (a[0] + (b[0] - a[0]) * (ymax - a[1]) / (b[1] - a[1]), ymax)),
    )
    output = points
    for inside, intersection in edges:
        if not output:
            break
        input_points = output
        output = []
        previous = input_points[-1]
        previous_inside = inside(previous)
        for current in input_points:
            current_inside = inside(current)
            if current_inside:
                if not previous_inside:
                    output.append(intersection(previous, current))
                output.append(current)
            elif previous_inside:
                output.append(intersection(previous, current))
            previous, previous_inside = current, current_inside
    return output


def _area(points: list[tuple[float, float]]) -> float:
    return sum(points[i][0] * points[(i + 1) % len(points)][1]
               - points[(i + 1) % len(points)][0] * points[i][1]
               for i in range(len(points))) * 0.5


def _inside_triangle(p, a, b, c) -> bool:
    def cross(u, v, w):
        return (v[0] - u[0]) * (w[1] - u[1]) - (v[1] - u[1]) * (w[0] - u[0])
    c1, c2, c3 = cross(a, b, p), cross(b, c, p), cross(c, a, p)
    return (c1 >= -1e-8 and c2 >= -1e-8 and c3 >= -1e-8) or (c1 <= 1e-8 and c2 <= 1e-8 and c3 <= 1e-8)


def triangulate(points: list[tuple[float, float]]) -> list[tuple[int, int, int]]:
    """Ear-clip a simple polygon. Self-intersections and holes are rejected upstream."""
    if len(points) < 3:
        return []
    order = list(range(len(points)))
    if _area(points) < 0:
        order.reverse()
    triangles: list[tuple[int, int, int]] = []
    guard = len(order) * len(order)
    while len(order) > 3 and guard > 0:
        guard -= 1
        ear_found = False
        for i in range(len(order)):
            prev_i, curr_i, next_i = order[i - 1], order[i], order[(i + 1) % len(order)]
            a, b, c = points[prev_i], points[curr_i], points[next_i]
            cross = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
            if cross <= 1e-9:
                continue
            if any(_inside_triangle(points[k], a, b, c)
                   for k in order if k not in {prev_i, curr_i, next_i}):
                continue
            triangles.append((prev_i, curr_i, next_i))
            del order[i]
            ear_found = True
            break
        if not ear_found:
            return []
    if len(order) == 3:
        triangles.append((order[0], order[1], order[2]))
    return triangles


def _height(tags: dict[str, str]) -> float:
    raw = tags.get("height", "")
    try:
        value = float(raw.lower().replace("meters", "").replace("meter", "").replace("m", "").strip())
        if math.isfinite(value) and 0.5 <= value <= 250.0:
            return value
    except ValueError:
        pass
    try:
        levels = float(tags.get("building:levels", ""))
        if math.isfinite(levels) and 0.5 <= levels <= 80.0:
            return levels * 3.0
    except ValueError:
        pass
    return 9.0


def _polygon_geometry(builder: MeshBuilder, rings: list[list[list[float]]], y: float, bounds: list[float] | None = None) -> bool:
    if not rings:
        return False
    # First pass intentionally supports simple outer rings only. Preserve holes in OSM JSON;
    # omit a polygon with holes rather than silently filling courtyards/lakes.
    if len(rings) != 1:
        return False
    points = _clip_ring(_clean_ring(rings[0]), bounds)
    if len(points) < 3:
        return False
    triangles = triangulate(points)
    if not triangles:
        return False
    for ia, ib, ic in triangles:
        a, b, c = points[ia], points[ib], points[ic]
        builder.triangle((a[0], y, a[1]), (c[0], y, c[1]), (b[0], y, b[1]),
                         (0.0, 1.0, 0.0),
                         (a[0] * 0.1, a[1] * 0.1), (b[0] * 0.1, b[1] * 0.1), (c[0] * 0.1, c[1] * 0.1))
    return True


def _extrude_building(builder: MeshBuilder, rings: list[list[list[float]]], height: float,
                      bounds: list[float] | None = None,
                      door_builder: MeshBuilder | None = None,
                      frame_builder: MeshBuilder | None = None,
                      roof_builder: MeshBuilder | None = None) -> bool:
    if not rings or len(rings) != 1:
        return False
    points = _clip_ring(_clean_ring(rings[0]), bounds)
    if len(points) < 3:
        return False
    triangles = triangulate(points)
    if not triangles:
        return False
    for ia, ib, ic in triangles:
        a, b, c = points[ia], points[ib], points[ic]
        builder.triangle((a[0], height, a[1]), (c[0], height, c[1]), (b[0], height, b[1]),
                         (0.0, 1.0, 0.0))
    edges = [(math.dist(points[i], points[(i + 1) % len(points)]), i)
             for i in range(len(points))]
    longest, door_edge = max(edges) if edges else (0.0, -1)
    if longest < 2.4:
        door_edge = -1
    ccw = _area(points) > 0
    for i, a in enumerate(points):
        b = points[(i + 1) % len(points)]
        dx, dz = b[0] - a[0], b[1] - a[1]
        length = math.hypot(dx, dz)
        if length < 1e-5:
            continue
        normal = (dz / length, 0.0, -dx / length) if ccw else (-dz / length, 0.0, dx / length)

        def point(t: float, y: float, inset: float = 0.0) -> tuple[float, float, float]:
            return (a[0] + dx * t + normal[0] * inset, y,
                    a[1] + dz * t + normal[2] * inset)

        def quad(target: MeshBuilder, t0: float, t1: float, y0: float, y1: float,
                 inset: float = 0.0) -> None:
            q0, q1 = point(t0, y0, inset), point(t1, y0, inset)
            q2, q3 = point(t1, y1, inset), point(t0, y1, inset)
            if ccw:
                target.triangle(q0, q2, q1, normal)
                target.triangle(q0, q3, q2, normal)
            else:
                target.triangle(q0, q1, q2, normal)
                target.triangle(q0, q2, q3, normal)
        if roof_builder is not None:
            # Low perimeter parapet gives flat-roof apartment blocks a readable silhouette.
            quad(roof_builder, 0.0, 1.0, height, height + 0.22)
            # Narrow coping strip on top of the parapet.
            outer0 = point(0.0, height + 0.22, 0.0)
            outer1 = point(1.0, height + 0.22, 0.0)
            inner1 = point(1.0, height + 0.22, -0.14)
            inner0 = point(0.0, height + 0.22, -0.14)
            roof_builder.triangle(outer0, outer1, inner1, (0.0, 1.0, 0.0))
            roof_builder.triangle(outer0, inner1, inner0, (0.0, 1.0, 0.0))


        if i != door_edge:
            quad(builder, 0.0, 1.0, 0.0, height)
            continue
        door_width = min(1.05, length * 0.42)
        half_t = door_width / (2.0 * length)
        t0, t1 = 0.5 - half_t, 0.5 + half_t
        door_height = min(2.1, height * 0.72)
        # The wall is split around the entrance, leaving a true walk-through opening.
        quad(builder, 0.0, t0, 0.0, height)
        quad(builder, t1, 1.0, 0.0, height)
        quad(builder, t0, t1, door_height, height)
        if frame_builder is not None:
            jamb_t = 0.075 / length
            quad(frame_builder, t0, min(t0 + jamb_t, t1), 0.0, door_height, 0.035)
            quad(frame_builder, max(t1 - jamb_t, t0), t1, 0.0, door_height, 0.035)
            quad(frame_builder, t0, t1, door_height - 0.075, door_height, 0.035)
        if door_builder is not None:
            # Kept as a separate leaf mesh for future hinge animation and interaction.
            quad(door_builder, t0 + 0.035 / length, t1 - 0.035 / length,
                 0.035, door_height - 0.035, -0.025)
    return True


def _add_entrance_details(steps: MeshBuilder, canopy: MeshBuilder, lamp: MeshBuilder,
                          points: list[tuple[float, float]]) -> bool:
    """Add a raised stoop and canopy aligned to the generated entrance wall."""
    if len(points) < 3:
        return False
    edges = [(math.dist(points[i], points[(i + 1) % len(points)]), i)
             for i in range(len(points))]
    length, edge_index = max(edges) if edges else (0.0, -1)
    if length < 2.4:
        return False
    a, b = points[edge_index], points[(edge_index + 1) % len(points)]
    dx, dz = b[0] - a[0], b[1] - a[1]
    tangent_len = math.hypot(dx, dz)
    if tangent_len < 1e-5:
        return False
    tx, tz = dx / tangent_len, dz / tangent_len
    ccw = _area(points) > 0
    nx, nz = ((dz / tangent_len, -dx / tangent_len) if ccw
              else (-dz / tangent_len, dx / tangent_len))
    half_width = min(0.78, length * 0.2)
    center_x, center_z = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5

    def rect(target: MeshBuilder, depth0: float, depth1: float,
             y: float, thickness: float) -> None:
        p0 = (center_x - tx * half_width + nx * depth0, y, center_z - tz * half_width + nz * depth0)
        p1 = (center_x + tx * half_width + nx * depth0, y, center_z + tz * half_width + nz * depth0)
        p2 = (center_x + tx * half_width + nx * depth1, y, center_z + tz * half_width + nz * depth1)
        p3 = (center_x - tx * half_width + nx * depth1, y, center_z - tz * half_width + nz * depth1)
        target.triangle(p0, p1, p2, (0.0, 1.0, 0.0))
        target.triangle(p0, p2, p3, (0.0, 1.0, 0.0))
        if thickness > 0:
            q0, q1 = (p0[0], y - thickness, p0[2]), (p1[0], y - thickness, p1[2])
            target.triangle(p0, q0, q1, (nx, 0.0, nz))
            target.triangle(p0, q1, p1, (nx, 0.0, nz))

    rect(steps, 0.05, 0.34, 0.13, 0.06)
    rect(steps, 0.34, 0.63, 0.19, 0.06)
    rect(steps, 0.63, 0.92, 0.25, 0.06)
    rect(canopy, 0.0, 0.92, 2.38, 0.10)
    # Small glowing wall fixture above the doorway; emissive material is used at night.
    lamp_x = center_x + nx * 0.055
    lamp_z = center_z + nz * 0.055
    lp0 = (lamp_x - tx * 0.13, 2.02, lamp_z - tz * 0.13)
    lp1 = (lamp_x + tx * 0.13, 2.02, lamp_z + tz * 0.13)
    lp2 = (lp1[0], 2.20, lp1[2])
    lp3 = (lp0[0], 2.20, lp0[2])
    lamp.triangle(lp0, lp1, lp2, (nx, 0.0, nz))
    lamp.triangle(lp0, lp2, lp3, (nx, 0.0, nz))
    return True


def _add_facade_windows(builder: MeshBuilder, lit_builder: MeshBuilder, points: list[tuple[float, float]], height: float) -> tuple[int, int]:
    """Add restrained low-poly window panels to each exterior wall."""
    added = 0
    lit_added = 0
    floor_levels = [y for y in (2.35 + 2.8 * floor for floor in range(max(0, int((height - 1.0) / 2.8))))
                    if y + 1.15 < height - 0.25]
    for i, a in enumerate(points):
        b = points[(i + 1) % len(points)]
        dx, dz = b[0] - a[0], b[1] - a[1]
        length = math.hypot(dx, dz)
        if length < 3.2:
            continue
        nx, nz = dz / length, -dx / length
        count = max(1, int(length // 3.2))
        for slot in range(count):
            center_t = (slot + 0.5) / count
            half_width = min(0.62, length / count * 0.22)
            for y in floor_levels:
                center_x = a[0] + dx * center_t
                center_z = a[1] + dz * center_t
                left_t = center_t - half_width / length
                right_t = center_t + half_width / length
                p0 = (a[0] + dx * left_t + nx * 0.045, y, a[1] + dz * left_t + nz * 0.045)
                p1 = (a[0] + dx * right_t + nx * 0.045, y, a[1] + dz * right_t + nz * 0.045)
                p2 = (p1[0], y + 1.15, p1[2])
                p3 = (p0[0], y + 1.15, p0[2])
                normal = (nx, 0.0, nz)
                # Stable pseudo-random occupancy: roughly one window in five is lit at night.
                seed = (round(center_x * 10) * 73856093) ^ (round(center_z * 10) * 19349663) ^ (i * 83492791) ^ (slot * 2654435761) ^ (int(y * 10) * 97531)
                target = lit_builder if seed % 5 == 0 else builder
                target.triangle(p0, p1, p2, normal)
                target.triangle(p0, p2, p3, normal)
                if target is lit_builder:
                    lit_added += 1
                else:
                    added += 1
    return added, lit_added


def _add_residential_balconies(builder: MeshBuilder, points: list[tuple[float, float]], height: float) -> int:
    """Add sparse concrete balconies and metal railings to apartment/residential blocks."""
    if height < 8.5 or len(points) < 3:
        return 0
    added = 0
    floors = max(1, int((height - 2.0) // 2.8))
    ccw = _area(points) > 0
    for edge_index, a in enumerate(points):
        b = points[(edge_index + 1) % len(points)]
        dx, dz = b[0] - a[0], b[1] - a[1]
        length = math.hypot(dx, dz)
        if length < 8.0:
            continue
        nx, nz = ((dz / length, -dx / length) if ccw else (-dz / length, dx / length))
        # One balcony per sufficiently long facade edge; keep a clear margin at both ends.
        center_t = 0.5
        half_width = min(1.05, length * 0.16)
        for floor in range(1, floors):
            y = 0.35 + floor * 2.8
            if y + 1.15 >= height - 0.3:
                continue
            cx, cz = a[0] + dx * center_t, a[1] + dz * center_t
            def p(t: float, depth: float, level: float) -> tuple[float, float, float]:
                return (cx + (t - 0.5) * 2.0 * half_width * dx / length + nx * depth,
                        level, cz + (t - 0.5) * 2.0 * half_width * dz / length + nz * depth)
            # Balcony floor slab, projecting 0.9 m from the facade.
            q0, q1 = p(0, 0.02, y), p(1, 0.02, y)
            q2, q3 = p(1, 0.92, y), p(0, 0.92, y)
            builder.triangle(q0, q1, q2, (0.0, 1.0, 0.0))
            builder.triangle(q0, q2, q3, (0.0, 1.0, 0.0))
            # Front fascia and a simple open metal guardrail (top rail + side returns).
            f0, f1 = p(0, 0.92, y), p(1, 0.92, y)
            f2, f3 = p(1, 0.92, y + 0.18), p(0, 0.92, y + 0.18)
            builder.triangle(f0, f1, f2, (nx, 0.0, nz))
            builder.triangle(f0, f2, f3, (nx, 0.0, nz))
            r0, r1 = p(0, 0.92, y + 1.02), p(1, 0.92, y + 1.02)
            builder.triangle(f3, f2, r1, (nx, 0.0, nz))
            builder.triangle(f3, r1, r0, (nx, 0.0, nz))
            # Side railings close the balcony ends without filling the whole opening.
            for left in (0, 1):
                a0, a1 = p(left, 0.02, y + 0.18), p(left, 0.92, y + 0.18)
                b0, b1 = p(left, 0.92, y + 1.02), p(left, 0.02, y + 1.02)
                builder.triangle(a0, a1, b0, (dx / length, 0.0, dz / length))
                builder.triangle(a0, b0, b1, (dx / length, 0.0, dz / length))
            added += 1
    return added


def _add_road_edges(sidewalk: MeshBuilder, curb: MeshBuilder,
                    coords: list[list[float]], road_width: float) -> tuple[int, int]:
    """Create paired sidewalk strips and raised curb bands beside each road segment."""
    sidewalk_segments = 0
    curb_segments = 0
    half = road_width * 0.5
    curb_width = 0.18
    sidewalk_width = 1.65
    for i in range(len(coords) - 1):
        ax, az = float(coords[i][0]), float(coords[i][1])
        bx, bz = float(coords[i + 1][0]), float(coords[i + 1][1])
        dx, dz = bx - ax, bz - az
        length = math.hypot(dx, dz)
        if length < 1.0:
            continue
        nx, nz = -dz / length, dx / length
        for side in (-1.0, 1.0):
            def point(t: float, offset: float, y: float) -> tuple[float, float, float]:
                return (ax + dx * t + nx * offset * side, y,
                        az + dz * t + nz * offset * side)
            inner, outer = half, half + curb_width
            c0, c1 = point(0.0, inner, 0.09), point(1.0, inner, 0.09)
            c2, c3 = point(1.0, outer, 0.09), point(0.0, outer, 0.09)
            curb.triangle(c0, c1, c2, (0.0, 1.0, 0.0))
            curb.triangle(c0, c2, c3, (0.0, 1.0, 0.0))
            curb_segments += 1
            s0, s1 = point(0.0, outer, 0.045), point(1.0, outer, 0.045)
            s2, s3 = point(1.0, outer + sidewalk_width, 0.045), point(0.0, outer + sidewalk_width, 0.045)
            sidewalk.triangle(s0, s1, s2, (0.0, 1.0, 0.0))
            sidewalk.triangle(s0, s2, s3, (0.0, 1.0, 0.0))
            sidewalk_segments += 1
    return sidewalk_segments, curb_segments



def _add_road_markings(builder: MeshBuilder, coords: list[list[float]],
                       road_width: float, highway: str) -> int:
    """Add broken centre-line paint to larger two-way urban roads."""
    if highway not in {"trunk", "primary", "secondary", "tertiary"} and not (
        highway == "residential" and road_width >= 6.5
    ):
        return 0
    dash_length = 3.0
    gap_length = 5.0
    half_marking = 0.065
    added = 0
    for i in range(len(coords) - 1):
        ax, az = float(coords[i][0]), float(coords[i][1])
        bx, bz = float(coords[i + 1][0]), float(coords[i + 1][1])
        dx, dz = bx - ax, bz - az
        length = math.hypot(dx, dz)
        if length < 1.0:
            continue
        tx, tz = dx / length, dz / length
        nx, nz = -tz * half_marking, tx * half_marking
        distance = 1.0
        while distance < length - 0.5:
            end = min(distance + dash_length, length - 0.25)
            if end <= distance:
                break
            a = (ax + tx * distance + nx, -0.012, az + tz * distance + nz)
            b = (ax + tx * end + nx, -0.012, az + tz * end + nz)
            c = (ax + tx * end - nx, -0.012, az + tz * end - nz)
            d = (ax + tx * distance - nx, -0.012, az + tz * distance - nz)
            builder.triangle(a, c, b, (0.0, 1.0, 0.0))
            builder.triangle(a, d, c, (0.0, 1.0, 0.0))
            added += 1
            distance += dash_length + gap_length
    return added


def _add_bus_stop(builder: MeshBuilder, point: list[float]) -> None:
    """Create a compact, upright blue bus-stop sign at an OSM stop node."""
    x, z = float(point[0]), float(point[1])
    half = 0.045
    bottom, top = 0.0, 2.35
    corners = [
        (x - half, bottom, z - half), (x + half, bottom, z - half),
        (x + half, top, z - half), (x - half, top, z - half),
        (x - half, bottom, z + half), (x + half, bottom, z + half),
        (x + half, top, z + half), (x - half, top, z + half),
    ]
    faces = ((0, 1, 2, 3, (0.0, 0.0, -1.0)), (5, 4, 7, 6, (0.0, 0.0, 1.0)),
             (4, 0, 3, 7, (-1.0, 0.0, 0.0)), (1, 5, 6, 2, (1.0, 0.0, 0.0)))
    for a, b, c, d, normal in faces:
        builder.triangle(corners[a], corners[b], corners[c], normal)
        builder.triangle(corners[a], corners[c], corners[d], normal)
    # Rectangular route plate above the pole, visible from both sides.
    p0 = (x - 0.34, 2.05, z - 0.055)
    p1 = (x + 0.34, 2.05, z - 0.055)
    p2 = (x + 0.34, 2.62, z - 0.055)
    p3 = (x - 0.34, 2.62, z - 0.055)
    builder.triangle(p0, p1, p2, (0.0, 0.0, -1.0))
    builder.triangle(p0, p2, p3, (0.0, 0.0, -1.0))
    q0, q1, q2, q3 = ((p0[0], p0[1], z + 0.055), (p1[0], p1[1], z + 0.055),
                      (p2[0], p2[1], z + 0.055), (p3[0], p3[1], z + 0.055))
    builder.triangle(q2, q1, q0, (0.0, 0.0, 1.0))
    builder.triangle(q3, q2, q0, (0.0, 0.0, 1.0))


def _add_road(builder: MeshBuilder, coords: list[list[float]], width: float) -> int:
    added = 0
    half = width * 0.5
    for i in range(len(coords) - 1):
        ax, az = float(coords[i][0]), float(coords[i][1])
        bx, bz = float(coords[i + 1][0]), float(coords[i + 1][1])
        dx, dz = bx - ax, bz - az
        length = math.hypot(dx, dz)
        if length < 0.05:
            continue
        ox, oz = -dz / length * half, dx / length * half
        a, b = (ax + ox, -0.03, az + oz), (ax - ox, -0.03, az - oz)
        c, d = (bx - ox, -0.03, bz - oz), (bx + ox, -0.03, bz + oz)
        builder.triangle(a, c, b, (0, 1, 0), (0, 0), (length / 5, 1), (0, 1))
        builder.triangle(a, d, c, (0, 1, 0), (0, 0), (length / 5, 0), (length / 5, 1))
        added += 1
    return added


def build_gltf(world: dict[str, Any], output_path: Path) -> dict[str, int]:
    builders = {key: MeshBuilder() for key in MATERIALS}
    clip_bounds = world.get("clip_bounds_m")
    skipped_polygons = 0
    road_segments = 0
    sidewalk_segments = 0
    curb_segments = 0
    road_marking_segments = 0
    for road in world.get("roads", []):
        tags = road.get("tags", {})
        highway = tags.get("highway", "residential")
        width = ROAD_WIDTHS.get(highway, 4.0)
        try:
            width = min(30.0, max(1.0, float(tags.get("width", width))))
        except (TypeError, ValueError):
            pass
        for line in _clip_polyline(road["geometry"]["coordinates"], clip_bounds):
            road_segments += _add_road(builders["road"], line, width)
            road_marking_segments += _add_road_markings(builders["road_marking"], line, width, highway)
            side_count, curb_count = _add_road_edges(builders["sidewalk"], builders["curb"], line, width)
            sidewalk_segments += side_count
            curb_segments += curb_count

    building_count = 0
    balcony_count = 0
    entrance_count = 0
    entrance_detail_count = 0
    window_count = 0
    lit_window_count = 0
    for building in world.get("buildings", []):
        geometry = building.get("geometry", {})
        polygons = geometry.get("coordinates", []) if geometry.get("type") == "MultiPolygon" else [geometry.get("coordinates", [])]
        if geometry.get("type") not in {"Polygon", "MultiPolygon"}:
            skipped_polygons += 1
            continue
        for rings in polygons:
            height = _height(building.get("tags", {}))
            clipped_rings = [_clip_ring(_clean_ring(rings[0]), clip_bounds)] if rings else []
            if _extrude_building(builders["building"], rings, height, clip_bounds,
                                 builders["door"], builders["doorframe"], builders["roof_detail"]):
                building_count += 1
                if clipped_rings and len(clipped_rings[0]) >= 3 and max(
                    math.dist(clipped_rings[0][i], clipped_rings[0][(i + 1) % len(clipped_rings[0])])
                    for i in range(len(clipped_rings[0]))) >= 2.4:
                    entrance_count += 1
                    if _add_entrance_details(builders["entrance_steps"], builders["entrance_canopy"], builders["entrance_light"], clipped_rings[0]):
                        entrance_detail_count += 1
                if clipped_rings and len(clipped_rings[0]) >= 3:
                    regular_windows, lit_windows = _add_facade_windows(builders["window"], builders["window_lit"], clipped_rings[0], height)
                    window_count += regular_windows
                    lit_window_count += lit_windows
                    building_type = building.get("tags", {}).get("building", "")
                    if building_type in {"apartments", "residential", "dormitory"}:
                        balcony_count += _add_residential_balconies(builders["balcony"], clipped_rings[0], height)
            else:
                skipped_polygons += 1

    green_count = 0
    for feature in world.get("green_areas", []):
        geometry = feature.get("geometry", {})
        polygons = geometry.get("coordinates", []) if geometry.get("type") == "MultiPolygon" else [geometry.get("coordinates", [])]
        for rings in polygons:
            if _polygon_geometry(builders["green"], rings, -0.02, clip_bounds):
                green_count += 1
            else:
                skipped_polygons += 1

    bus_stop_count = 0
    for feature in world.get("points_of_interest", []):
        tags = feature.get("tags", {})
        geometry = feature.get("geometry", {})
        is_bus_stop = tags.get("highway") == "bus_stop" or tags.get("public_transport") in {"platform", "stop_position"}
        if not is_bus_stop or geometry.get("type") != "Point":
            continue
        point = geometry.get("coordinates", [])
        if len(point) < 2:
            continue
        x, z = float(point[0]), float(point[1])
        if clip_bounds and not (clip_bounds[0] <= x <= clip_bounds[2] and clip_bounds[1] <= z <= clip_bounds[3]):
            continue
        _add_bus_stop(builders["bus_stop"], point)
        bus_stop_count += 1

    water_count = 0
    waterway_segments = 0
    for feature in world.get("water", []):
        geometry = feature.get("geometry", {})
        if geometry.get("type") == "LineString":
            tags = feature.get("tags", {})
            waterway = tags.get("waterway", "stream")
            width = {"river": 18.0, "canal": 6.0, "stream": 2.5, "drain": 1.5, "ditch": 1.5}.get(waterway, 2.5)
            for line in _clip_polyline(geometry.get("coordinates", []), clip_bounds):
                waterway_segments += _add_road(builders["water"], line, width)
            continue
        polygons = geometry.get("coordinates", []) if geometry.get("type") == "MultiPolygon" else [geometry.get("coordinates", [])]
        for rings in polygons:
            if _polygon_geometry(builders["water"], rings, -0.01, clip_bounds):
                water_count += 1
            else:
                skipped_polygons += 1

    binary = bytearray()
    buffer_views = []
    accessors = []
    meshes = []
    nodes = []
    scene_meshes = []
    gltf_materials = []
    for key, builder in builders.items():
        if not builder.indices:
            continue
        while len(binary) % 4:
            binary.append(0)
        vertex_offset = len(binary)
        flat_positions = []
        for vertex in builder.vertices:
            binary.extend(struct.pack("<8f", *vertex))
            flat_positions.append(vertex[:3])
        vertex_length = len(binary) - vertex_offset
        vertex_view = len(buffer_views)
        buffer_views.append({"buffer": 0, "byteOffset": vertex_offset, "byteLength": vertex_length, "byteStride": 32, "target": 34962})
        position_min = [min(p[i] for p in flat_positions) for i in range(3)]
        position_max = [max(p[i] for p in flat_positions) for i in range(3)]
        position_accessor = len(accessors)
        accessors.append({"bufferView": vertex_view, "byteOffset": 0, "componentType": 5126, "count": len(builder.vertices), "type": "VEC3", "min": position_min, "max": position_max})
        normal_accessor = len(accessors)
        accessors.append({"bufferView": vertex_view, "byteOffset": 12, "componentType": 5126, "count": len(builder.vertices), "type": "VEC3"})
        uv_accessor = len(accessors)
        accessors.append({"bufferView": vertex_view, "byteOffset": 24, "componentType": 5126, "count": len(builder.vertices), "type": "VEC2"})
        while len(binary) % 4:
            binary.append(0)
        index_offset = len(binary)
        for index in builder.indices:
            binary.extend(struct.pack("<I", index))
        index_view = len(buffer_views)
        buffer_views.append({"buffer": 0, "byteOffset": index_offset, "byteLength": len(binary) - index_offset, "target": 34963})
        index_accessor = len(accessors)
        accessors.append({"bufferView": index_view, "byteOffset": 0, "componentType": 5125, "count": len(builder.indices), "type": "SCALAR", "min": [min(builder.indices)], "max": [max(builder.indices)]})
        material_index = len(gltf_materials)
        gltf_materials.append(MATERIALS[key])
        mesh_index = len(meshes)
        meshes.append({"name": key, "primitives": [{"attributes": {"POSITION": position_accessor, "NORMAL": normal_accessor, "TEXCOORD_0": uv_accessor}, "indices": index_accessor, "material": material_index, "mode": 4}]})
        nodes.append({"name": key, "mesh": mesh_index})
        scene_meshes.append(mesh_index)

    gltf = {
        "asset": {"version": "2.0", "generator": "SUMY LIFE OSM sector builder"},
        "scene": 0,
        "scenes": [{"nodes": list(range(len(nodes)))}],
        "nodes": nodes,
        "meshes": meshes,
        "materials": gltf_materials,
        "buffers": [{"byteLength": len(binary), "uri": "data:application/octet-stream;base64," + base64.b64encode(binary).decode("ascii")}],
        "bufferViews": buffer_views,
        "accessors": accessors,
    }
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(json.dumps(gltf, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    return {
        "buildings_extruded": building_count,
        "residential_balconies": balcony_count,
        "entrance_doors": entrance_count,
        "entrance_details": entrance_detail_count,
        "facade_window_panels": window_count,
        "night_illuminated_window_panels": lit_window_count,
        "road_segments": road_segments,
        "road_marking_segments": road_marking_segments,
        "sidewalk_segments": sidewalk_segments,
        "curb_segments": curb_segments,
        "green_polygons": green_count,
        "water_polygons": water_count,
        "waterway_segments": waterway_segments,
        "bus_stop_signs": bus_stop_count,
        "roof_parapet_buildings": building_count,
        "skipped_polygons": skipped_polygons,
        "mesh_count": len(meshes),
        "vertices": sum(len(builder.vertices) for builder in builders.values()),
        "triangles": sum(len(builder.indices) // 3 for builder in builders.values()),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="SUMY LIFE intermediate JSON")
    parser.add_argument("output", type=Path, help="glTF 2.0 output file")
    args = parser.parse_args()
    try:
        world = json.loads(args.input.read_text(encoding="utf-8"))
        counts = build_gltf(world, args.output)
    except (OSError, ValueError, KeyError, TypeError, struct.error) as exc:
        print(f"Sector build failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps(counts, ensure_ascii=False, indent=2))
    print(f"Wrote {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
