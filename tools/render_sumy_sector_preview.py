"""Render a deterministic preview image of a generated SUMY LIFE glTF sector.

Run with:
  blender -b --python tools/render_sumy_sector_preview.py -- input.gltf output.png
The image is a preview of the real generated sector geometry, not a screenshot
of the interactive game runtime.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector


def arguments():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if len(args) != 2:
        raise SystemExit("Expected input glTF and output PNG after --")
    return Path(args[0]).resolve(), Path(args[1]).resolve()


def main():
    source, destination = arguments()
    if not source.is_file():
        raise SystemExit(f"glTF not found: {source}")

    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(source))

    depsgraph = bpy.context.evaluated_depsgraph_get()
    corners = []
    for obj in bpy.context.scene.objects:
        if obj.type != "MESH":
            continue
        evaluated = obj.evaluated_get(depsgraph)
        corners.extend(evaluated.matrix_world @ Vector(corner)
                       for corner in evaluated.bound_box)
    if not corners:
        raise SystemExit("Imported glTF contains no renderable mesh objects")

    minimum = Vector(tuple(min(point[i] for point in corners) for i in range(3)))
    maximum = Vector(tuple(max(point[i] for point in corners) for i in range(3)))
    center = (minimum + maximum) * 0.5
    extent = maximum - minimum
    span = max(extent.x, extent.y, extent.z, 1.0)

    # Blender's glTF importer converts glTF's Y-up scene into Blender Z-up.
    bpy.ops.mesh.primitive_plane_add(size=span * 2.8,
                                     location=(center.x, center.y, minimum.z - 0.22))
    ground = bpy.context.object
    ground.name = "Preview ground (presentation only)"
    material = bpy.data.materials.new("Neutral preview ground")
    material.diffuse_color = (0.075, 0.09, 0.085, 1.0)
    material.use_nodes = True
    bsdf = material.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (0.075, 0.09, 0.085, 1.0)
        bsdf.inputs["Roughness"].default_value = 0.95
    ground.data.materials.append(material)

    world = bpy.data.worlds.new("SUMY LIFE preview world")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.16, 0.20, 0.25, 1.0)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.45
    bpy.context.scene.world = world

    def area_light(name, location, energy, size):
        data = bpy.data.lights.new(name, "AREA")
        data.energy = energy
        data.shape = "DISK"
        data.size = size
        obj = bpy.data.objects.new(name, data)
        bpy.context.collection.objects.link(obj)
        obj.location = location
        obj.rotation_euler = (Vector(center) - obj.location).to_track_quat("-Z", "Y").to_euler()

    area_light("Large soft key", center + Vector((span * 0.8, -span * 0.7, span * 1.5)),
               span * span * 18.0, span * 0.9)
    area_light("Cool fill", center + Vector((-span, span * 0.4, span * 0.8)),
               span * span * 7.0, span * 1.1)
    area_light("Rim light", center + Vector((span * 0.2, span, span * 1.2)),
               span * span * 10.0, span * 0.8)

    camera_data = bpy.data.cameras.new("Sector overview camera")
    camera = bpy.data.objects.new("Sector overview camera", camera_data)
    bpy.context.collection.objects.link(camera)
    camera.location = center + Vector((span * 1.45, -span * 1.65, span * 1.55))
    camera.rotation_euler = (Vector(center) - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera_data.type = "ORTHO"
    camera_data.ortho_scale = span * 2.35
    bpy.context.scene.camera = camera

    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE_NEXT"
    scene.eevee.taa_render_samples = 48
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 900
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "AgX"
    scene.camera.data.lens = 50
    scene.render.filepath = str(destination)
    destination.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.render.render(write_still=True)
    print(f"Rendered actual glTF sector preview: {destination}")


if __name__ == "__main__":
    main()
