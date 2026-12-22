import json
import math
import os
import random
import sys

import bpy
from mathutils import Vector


args = sys.argv[sys.argv.index("--") + 1 :]
if len(args) != 2:
    raise RuntimeError("Usage: blender --background --python build_board.py -- <project_dir> <reference_json>")

project_dir, reference_json = args
art_dir = os.path.join(project_dir, "Content", "Art")
blend_dir = os.path.join(art_dir, "Blender")
export_dir = os.path.join(art_dir, "Exports")
os.makedirs(blend_dir, exist_ok=True)
os.makedirs(export_dir, exist_ok=True)

with open(reference_json, "r", encoding="utf-8") as source:
    reference = json.load(source)

routes = reference.get("routes", [])
if len(routes) != 8:
    raise RuntimeError(f"Expected 8 reference routes; found {len(routes)}")

for route in routes:
    if len(route.get("waypoints", [])) != 9:
        raise RuntimeError(f"Player {route.get('player')} does not have 9 route points")

UNIT_SCALE = 0.01
PATH_WIDTH = 7.5
random.seed(790)


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for datablocks in (bpy.data.materials, bpy.data.curves, bpy.data.meshes, bpy.data.cameras, bpy.data.lights):
        for datablock in list(datablocks):
            datablocks.remove(datablock)


def make_material(name, color, roughness=0.9, emission=None):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*color, 1.0)
    material.use_nodes = True
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Roughness"].default_value = roughness
    if emission is not None:
        shader.inputs["Emission Color"].default_value = (*emission, 1.0)
        shader.inputs["Emission Strength"].default_value = 0.35
    return material


def add_cylinder(name, x, y, radius, depth, z, vertices, material):
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=vertices,
        radius=radius,
        depth=depth,
        location=(x, y, z),
    )
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(material)
    return obj


def make_ribbon(name, points, width, material):
    half_width = width * 0.5
    left_edge = []
    right_edge = []

    for index, (x, y) in enumerate(points):
        if index == 0:
            dx = points[1][0] - x
            dy = points[1][1] - y
            length = math.hypot(dx, dy)
            normal = (-dy / length, dx / length)
            offset = normal
            distance = half_width
        elif index == len(points) - 1:
            dx = x - points[index - 1][0]
            dy = y - points[index - 1][1]
            length = math.hypot(dx, dy)
            normal = (-dy / length, dx / length)
            offset = normal
            distance = half_width
        else:
            before_x = x - points[index - 1][0]
            before_y = y - points[index - 1][1]
            before_length = math.hypot(before_x, before_y)
            before_normal = (-before_y / before_length, before_x / before_length)

            after_x = points[index + 1][0] - x
            after_y = points[index + 1][1] - y
            after_length = math.hypot(after_x, after_y)
            after_normal = (-after_y / after_length, after_x / after_length)

            miter_x = before_normal[0] + after_normal[0]
            miter_y = before_normal[1] + after_normal[1]
            miter_length = math.hypot(miter_x, miter_y)
            if miter_length < 1e-6:
                offset = after_normal
                distance = half_width
            else:
                offset = (miter_x / miter_length, miter_y / miter_length)
                denominator = offset[0] * after_normal[0] + offset[1] * after_normal[1]
                distance = min(half_width / max(abs(denominator), 0.25), half_width * 2.0)

        left_edge.append((x + offset[0] * distance, y + offset[1] * distance, 0.14))
        right_edge.append((x - offset[0] * distance, y - offset[1] * distance, 0.14))

    vertices = left_edge + right_edge
    count = len(points)
    faces = [
        (index, count + index, count + index + 1, index + 1)
        for index in range(count - 1)
    ]

    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(material)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


clear_scene()

mat_base = make_material("M_DeepSoil", (0.075, 0.105, 0.075))
mat_ground = make_material("M_MossGround", (0.19, 0.29, 0.14))
mat_path = make_material("M_EarthPath", (0.30, 0.19, 0.105))
mat_checkpoint = make_material("M_CheckpointStone", (0.47, 0.39, 0.24))
mat_spawn = make_material("M_SeedBed", (0.29, 0.52, 0.18), emission=(0.12, 0.24, 0.05))
mat_mine = make_material("M_SporeMine", (0.38, 0.44, 0.24), emission=(0.10, 0.16, 0.07))

all_points = []
for route in routes:
    for waypoint in route["waypoints"]:
        all_points.append((waypoint["center"][0] * UNIT_SCALE, waypoint["center"][1] * UNIT_SCALE))
    all_points.append((route["mine"][0] * UNIT_SCALE, route["mine"][1] * UNIT_SCALE))

board_radius = max(math.hypot(x, y) for x, y in all_points) + 12.0
add_cylinder("Board_Base", 0.0, 0.0, board_radius + 1.5, 4.0, -2.0, 16, mat_base)
add_cylinder("Board_Top", 0.0, 0.0, board_radius, 0.24, -0.02, 16, mat_ground)

for route in routes:
    player = route["player"]
    route_points = [
        (point["center"][0] * UNIT_SCALE, point["center"][1] * UNIT_SCALE)
        for point in route["waypoints"]
    ]
    make_ribbon(f"Route_P{player}", route_points, PATH_WIDTH, mat_path)

    for waypoint in route["waypoints"][1:-1]:
        x, y = waypoint["center"]
        add_cylinder(
            f"P{player}_Checkpoint_{waypoint['step']}",
            x * UNIT_SCALE,
            y * UNIT_SCALE,
            1.15,
            0.20,
            0.25,
            8,
            mat_checkpoint,
        )

    spawn_x, spawn_y = route_points[0]
    add_cylinder(f"P{player}_Spawn", spawn_x, spawn_y, 3.2, 0.24, 0.28, 10, mat_spawn)

    exit_x, exit_y = route_points[-1]
    add_cylinder(f"P{player}_Exit", exit_x, exit_y, 2.5, 0.22, 0.25, 10, mat_checkpoint)

    mine_x, mine_y = route["mine"]
    add_cylinder(
        f"P{player}_Mine",
        mine_x * UNIT_SCALE,
        mine_y * UNIT_SCALE,
        2.1,
        0.30,
        0.33,
        10,
        mat_mine,
    )

scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.render.engine = "BLENDER_EEVEE"
scene.render.resolution_x = 1280
scene.render.resolution_y = 960
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.world.color = (0.12, 0.16, 0.10)

bpy.ops.object.light_add(type="SUN", location=(0.0, 0.0, 130.0))
sun = bpy.context.object
sun.name = "Preview_Sun"
sun.data.energy = 2.0
sun.rotation_euler = (math.radians(24.0), math.radians(-18.0), math.radians(-28.0))

bpy.ops.object.camera_add(location=(board_radius * 1.25, -board_radius * 1.35, board_radius * 1.65))
camera = bpy.context.object
camera.name = "Preview_Camera"
camera.rotation_euler = (Vector((0.0, 0.0, 0.0)) - camera.location).to_track_quat("-Z", "Y").to_euler()
camera.data.type = "ORTHO"
camera.data.ortho_scale = board_radius * 2.9
scene.camera = camera
scene.render.filepath = os.path.join(art_dir, "SeedsAndSporesBoardPreview.png")

blend_path = os.path.join(blend_dir, "SeedsAndSporesBoard.blend")
fbx_path = os.path.join(export_dir, "SeedsAndSporesBoard.fbx")

bpy.ops.wm.save_as_mainfile(filepath=blend_path)
bpy.ops.render.render(write_still=True)

bpy.ops.object.select_all(action="DESELECT")
for obj in scene.objects:
    if obj.type == "MESH":
        obj.select_set(True)
bpy.context.view_layer.objects.active = next(obj for obj in scene.objects if obj.type == "MESH")

bpy.ops.export_scene.fbx(
    filepath=fbx_path,
    use_selection=True,
    object_types={"MESH"},
    global_scale=100.0,
    apply_unit_scale=True,
    apply_scale_options="FBX_SCALE_ALL",
    axis_forward="-Z",
    axis_up="Y",
    use_mesh_modifiers=True,
    mesh_smooth_type="OFF",
    add_leaf_bones=False,
    path_mode="AUTO",
)

print(f"Board generated from {len(routes)} routes")
print(f"Board radius: {board_radius:.2f} m")
print(f"Blend: {blend_path}")
print(f"FBX: {fbx_path}")
print(f"Preview: {scene.render.filepath}")
