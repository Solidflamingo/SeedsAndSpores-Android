import math
import os
import sys

import bpy
from mathutils import Vector


args = sys.argv[sys.argv.index("--") + 1 :]
if len(args) != 1:
    raise RuntimeError("Usage: blender --background --python build_gameplay_assets.py -- <project_dir>")

project_dir = os.path.abspath(args[0])
art_dir = os.path.join(project_dir, "Content", "Art")
blend_dir = os.path.join(art_dir, "Blender")
export_dir = os.path.join(art_dir, "Exports", "Gameplay")
os.makedirs(blend_dir, exist_ok=True)
os.makedirs(export_dir, exist_ok=True)

UNIT_SCALE = 100.0
SIDES = 8


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for collection in list(bpy.data.collections):
        if collection != bpy.context.scene.collection:
            bpy.data.collections.remove(collection)
    for datablocks in (bpy.data.materials, bpy.data.meshes, bpy.data.curves, bpy.data.cameras, bpy.data.lights):
        for datablock in list(datablocks):
            datablocks.remove(datablock)


def material(name, color, roughness=0.82, emission=None):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1.0)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Roughness"].default_value = roughness
    if emission:
        shader.inputs["Emission Color"].default_value = (*emission, 1.0)
        shader.inputs["Emission Strength"].default_value = 0.22
    return mat


def new_asset(name):
    collection = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(collection)
    return collection, []


def add_primitive(collection, objects, op, name, location, scale, mat, **kwargs):
    op(location=location, **kwargs)
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    obj.data.materials.append(mat)
    for polygon in obj.data.polygons:
        polygon.use_smooth = False
    for parent in list(obj.users_collection):
        parent.objects.unlink(obj)
    collection.objects.link(obj)
    objects.append(obj)
    return obj


def ico(collection, objects, name, location, scale, mat, subdivisions=1):
    return add_primitive(
        collection, objects, bpy.ops.mesh.primitive_ico_sphere_add,
        name, location, scale, mat, subdivisions=subdivisions, radius=1.0,
    )


def cylinder(collection, objects, name, location, radius, depth, mat, vertices=SIDES, radius2=None):
    op = bpy.ops.mesh.primitive_cylinder_add if radius2 is None else bpy.ops.mesh.primitive_cone_add
    args = {"vertices": vertices, "radius": radius, "depth": depth}
    if radius2 is not None:
        args["radius1"] = radius
        args["radius2"] = radius2
        args.pop("radius", None)
    return add_primitive(collection, objects, op, name, location, (1.0, 1.0, 1.0), mat, **args)


def torus(collection, objects, name, location, major_radius, minor_radius, mat):
    return add_primitive(
        collection, objects, bpy.ops.mesh.primitive_torus_add,
        name, location, (1.0, 1.0, 1.0), mat,
        major_segments=12, minor_segments=4,
        major_radius=major_radius, minor_radius=minor_radius,
    )


def profile_mesh(collection, objects, name, rings, sides, mat):
    vertices = []
    for radius, z in rings:
        for index in range(sides):
            angle = 2.0 * math.pi * index / sides
            vertices.append((radius * math.cos(angle), radius * math.sin(angle), z))
    faces = []
    for ring in range(len(rings) - 1):
        for index in range(sides):
            a = ring * sides + index
            b = ring * sides + (index + 1) % sides
            faces.append((a, b, b + sides, a + sides))
    faces.append(tuple((len(rings) - 1) * sides + index for index in range(sides)))
    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(mat)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    objects.append(obj)
    return obj


def leaf(collection, objects, name, location, scale, rotation, mat):
    obj = ico(collection, objects, name, location, scale, mat, subdivisions=1)
    obj.rotation_euler = rotation
    return obj


def smile(collection, objects, name, center, width, material):
    curve = bpy.data.curves.new(name + "_Curve", "CURVE")
    curve.dimensions = "3D"
    curve.resolution_u = 8
    curve.bevel_depth = 0.022
    curve.bevel_resolution = 2
    spline = curve.splines.new("BEZIER")
    spline.bezier_points.add(2)
    x, y, z = center
    for point, position in zip(
        spline.bezier_points,
        ((x - width / 2, y, z + width * 0.13), (x, y, z - width * 0.10), (x + width / 2, y, z + width * 0.13)),
    ):
        point.co = position
        point.handle_left_type = "AUTO"
        point.handle_right_type = "AUTO"
    obj = bpy.data.objects.new(name, curve)
    collection.objects.link(obj)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.convert(target="MESH")
    obj = bpy.context.object
    obj.data.materials.append(material)
    objects.append(obj)
    return obj


def face(collection, objects, prefix, x, y, z, spacing, eye_scale, mats, smile_width, cheek_scale):
    eye_width, eye_depth, eye_height = eye_scale
    for index, direction in enumerate((-1, 1)):
        eye_x = x + direction * spacing / 2
        ico(
            collection, objects, f"{prefix}_EyeWhite_{index + 1}",
            (eye_x, y, z), (eye_width, eye_depth, eye_height), mats["eye_white"], subdivisions=2,
        )
        ico(
            collection, objects, f"{prefix}_Pupil_{index + 1}",
            (eye_x + direction * eye_width * 0.18, y - eye_depth * 0.80, z - eye_height * 0.06),
            (eye_width * 0.54, eye_depth * 0.44, eye_height * 0.62), mats["pupil"], subdivisions=2,
        )
        ico(
            collection, objects, f"{prefix}_EyeSparkle_{index + 1}",
            (eye_x - eye_width * 0.12, y - eye_depth * 1.17, z + eye_height * 0.22),
            (eye_width * 0.19, eye_depth * 0.12, eye_height * 0.20), mats["eye_glint"], subdivisions=1,
        )
        ico(
            collection, objects, f"{prefix}_Blush_{index + 1}",
            (x + direction * (spacing * 0.88), y + eye_depth * 0.14, z - eye_height * 1.14),
            cheek_scale, mats["cheek"], subdivisions=2,
        )
    smile(
        collection, objects, f"{prefix}_Smile",
        (x, y - eye_depth * 1.16, z - eye_height * 1.15),
        smile_width, mats["mouth"],
    )


def create_seed_tower(mats):
    collection, objects = new_asset("SRC_Tower_Seed")
    ico(collection, objects, "SeedTower_BarkFoot", (0, 0, 0.23), (0.74, 0.65, 0.36), mats["bark"], subdivisions=2)
    ico(collection, objects, "SeedTower_MossCap", (0, 0, 0.45), (0.62, 0.57, 0.15), mats["moss"], subdivisions=2)
    for index, (x, y, angle) in enumerate(((-0.49, -0.18, -0.55), (0.50, -0.16, 0.60), (-0.34, 0.31, -0.3))):
        leaf(collection, objects, f"SeedTower_RootLeaf_{index + 1}", (x, y, 0.50), (0.29, 0.11, 0.075), (0, angle, angle), mats["leaf"])
    torus(collection, objects, "SeedTower_RootBand", (0, 0, 0.49), 0.50, 0.055, mats["bark_light"])
    cylinder(collection, objects, "SeedTower_Stem", (0, 0, 0.83), 0.15, 0.70, mats["stem"], vertices=7, radius2=0.08)
    ico(collection, objects, "SeedTower_Seed", (0, 0, 1.30), (0.39, 0.34, 0.48), mats["seed"], subdivisions=2)
    face(collection, objects, "SeedTower", 0, -0.29, 1.33, 0.27, (0.105, 0.065, 0.125), mats, 0.16, (0.075, 0.035, 0.055))
    leaf(collection, objects, "SeedTower_LeftLeaf", (-0.31, 0, 1.53), (0.32, 0.12, 0.11), (0, -0.45, -0.35), mats["leaf"])
    leaf(collection, objects, "SeedTower_RightLeaf", (0.31, 0, 1.51), (0.32, 0.12, 0.11), (0, 0.45, 0.35), mats["leaf_light"])
    ico(collection, objects, "SeedTower_TinyFlower", (0.11, -0.22, 1.79), (0.12, 0.12, 0.12), mats["petal"], subdivisions=1)
    ico(collection, objects, "SeedTower_FlowerHeart", (0.11, -0.31, 1.79), (0.055, 0.04, 0.055), mats["seed"], subdivisions=1)
    return collection, objects


def create_spore_tower(mats):
    collection, objects = new_asset("SRC_Tower_Spore")
    ico(collection, objects, "SporeTower_BarkFoot", (0, 0, 0.22), (0.73, 0.64, 0.35), mats["bark"], subdivisions=2)
    ico(collection, objects, "SporeTower_MossCap", (0, 0, 0.44), (0.63, 0.57, 0.15), mats["moss"], subdivisions=2)
    for index, (x, y, angle) in enumerate(((-0.47, -0.18, -0.50), (0.45, -0.20, 0.55))):
        leaf(collection, objects, f"SporeTower_RootLeaf_{index + 1}", (x, y, 0.48), (0.29, 0.11, 0.075), (0, angle, angle), mats["leaf_light"])
    profile_mesh(
        collection, objects, "SporeTower_Stem",
        [(0.25, 0.48), (0.22, 0.72), (0.20, 0.90), (0.14, 1.08)], 7, mats["stem"],
    )
    face(collection, objects, "SporeTower", 0, -0.34, 0.70, 0.34, (0.12, 0.075, 0.15), mats, 0.19, (0.075, 0.035, 0.05))
    torus(collection, objects, "SporeTower_Gills", (0, 0, 1.13), 0.72, 0.10, mats["gill"])
    profile_mesh(
        collection, objects, "SporeTower_Cap",
        [(0.24, 1.20), (0.67, 1.22), (0.86, 1.34), (0.81, 1.49), (0.61, 1.66), (0.31, 1.80), (0.12, 1.84)],
        10, mats["spore"],
    )
    for index, (x, y, z, size) in enumerate(((-0.43, -0.42, 1.49, 0.12), (0.20, -0.55, 1.55, 0.09), (0.52, -0.19, 1.43, 0.13), (-0.13, 0.02, 1.74, 0.10))):
        ico(collection, objects, f"SporeTower_CapSpot_{index + 1}", (x, y, z), (size, size * 0.55, size * 0.65), mats["spore_glint"] if index % 2 else mats["petal"], subdivisions=1)
    for index, (x, y, z) in enumerate(((-0.82, -0.24, 1.50), (0.80, -0.10, 1.63), (-0.60, 0.42, 1.82))):
        ico(collection, objects, f"SporeTower_FloatSpore_{index + 1}", (x, y, z), (0.11, 0.11, 0.11), mats["spore_glint"], subdivisions=2)
    ico(collection, objects, "SporeTower_CapFlower", (0, -0.02, 1.83), (0.14, 0.13, 0.12), mats["petal"], subdivisions=1)
    return collection, objects


def create_epic_seed_tower(mats):
    collection, objects = new_asset("SRC_Tower_Seed_Epic")
    ico(collection, objects, "EpicSeed_BarkFoot", (0, 0, 0.24), (0.82, 0.73, 0.38), mats["bark"], subdivisions=2)
    ico(collection, objects, "EpicSeed_MossCrown", (0, 0, 0.48), (0.72, 0.64, 0.17), mats["moss"], subdivisions=2)
    torus(collection, objects, "EpicSeed_GoldenRootRing", (0, 0, 0.51), 0.67, 0.07, mats["seed"])
    cylinder(collection, objects, "EpicSeed_Stem", (0, 0, 1.02), 0.20, 1.05, mats["stem"], vertices=8, radius2=0.11)
    ico(collection, objects, "EpicSeed_Heart", (0, 0, 1.70), (0.53, 0.44, 0.64), mats["seed"], subdivisions=2)
    face(collection, objects, "EpicSeed", 0, -0.38, 1.69, 0.34, (0.145, 0.085, 0.17), mats, 0.22, (0.09, 0.045, 0.065))

    for index, (x, y, z, size) in enumerate(((-0.74, 0.02, 1.58, 0.25), (0.74, 0.02, 1.58, 0.25), (-0.47, 0.12, 2.23, 0.18), (0.47, 0.12, 2.23, 0.18))):
        ico(collection, objects, f"EpicSeed_OrbitSeed_{index + 1}", (x, y, z), (size, size * 0.82, size * 1.08), mats["seed"] if index < 2 else mats["petal"], subdivisions=2)
        leaf(collection, objects, f"EpicSeed_OrbitLeaf_{index + 1}", (x * 1.05, y + 0.07, z - size * 0.82), (size * 0.95, size * 0.30, size * 0.28), (0, 0.45 if x > 0 else -0.45, 0.18), mats["leaf_light"])

    for index, (x, z, angle) in enumerate(((-0.70, 2.16, -0.65), (-0.38, 2.48, -0.28), (0.0, 2.58, 0), (0.38, 2.48, 0.28), (0.70, 2.16, 0.65))):
        leaf(collection, objects, f"EpicSeed_CrownLeaf_{index + 1}", (x, 0.02, z), (0.40, 0.15, 0.14), (0, angle, angle), mats["leaf"] if index % 2 else mats["leaf_light"])
    torus(collection, objects, "EpicSeed_Halo", (0, 0, 2.22), 0.84, 0.055, mats["gill"])
    ico(collection, objects, "EpicSeed_CrownBloom", (0, -0.02, 2.57), (0.20, 0.18, 0.18), mats["petal"], subdivisions=2)
    ico(collection, objects, "EpicSeed_BloomHeart", (0, -0.18, 2.58), (0.09, 0.06, 0.09), mats["seed"], subdivisions=2)
    return collection, objects


def create_epic_spore_tower(mats):
    collection, objects = new_asset("SRC_Tower_Spore_Epic")
    ico(collection, objects, "EpicSpore_BarkFoot", (0, 0, 0.23), (0.83, 0.72, 0.37), mats["bark"], subdivisions=2)
    ico(collection, objects, "EpicSpore_MossCrown", (0, 0, 0.47), (0.72, 0.64, 0.17), mats["moss"], subdivisions=2)
    torus(collection, objects, "EpicSpore_GlowingRootRing", (0, 0, 0.52), 0.66, 0.065, mats["spore_glint"])
    profile_mesh(
        collection, objects, "EpicSpore_Stem",
        [(0.29, 0.51), (0.26, 0.83), (0.24, 1.18), (0.19, 1.48)], 8, mats["stem"],
    )
    face(collection, objects, "EpicSpore", 0, -0.45, 0.76, 0.36, (0.14, 0.08, 0.17), mats, 0.22, (0.09, 0.045, 0.06))
    torus(collection, objects, "EpicSpore_UndersideGills", (0, 0, 1.53), 0.85, 0.12, mats["gill"])
    profile_mesh(
        collection, objects, "EpicSpore_GreatCap",
        [(0.25, 1.49), (0.71, 1.52), (1.01, 1.66), (1.04, 1.84), (0.82, 2.06), (0.52, 2.25), (0.20, 2.32)],
        12, mats["spore"],
    )
    torus(collection, objects, "EpicSpore_CapRibbon", (0, 0, 1.72), 0.93, 0.065, mats["petal"])
    for index, (x, y, z, size) in enumerate(((-0.63, -0.54, 1.88, 0.13), (-0.23, -0.70, 1.80, 0.10), (0.31, -0.67, 1.91, 0.12), (0.69, -0.44, 1.84, 0.11), (-0.05, -0.28, 2.22, 0.12))):
        ico(collection, objects, f"EpicSpore_CapSpot_{index + 1}", (x, y, z), (size, size * 0.58, size * 0.68), mats["spore_glint"] if index % 2 else mats["petal"], subdivisions=2)
    for index, (x, y, z, size) in enumerate(((-0.96, -0.15, 2.09, 0.14), (0.94, 0.12, 2.24, 0.12), (-0.55, 0.46, 2.49, 0.10), (0.40, 0.56, 2.49, 0.11))):
        ico(collection, objects, f"EpicSpore_OrbitSpore_{index + 1}", (x, y, z), (size, size, size), mats["spore_glint"], subdivisions=2)
    return collection, objects


def create_builder_marker(mats):
    collection, objects = new_asset("SRC_Builder_Placement")
    torus(collection, objects, "BuildMarker_OuterRing", (0, 0, 0.11), 0.84, 0.095, mats["seed"])
    torus(collection, objects, "BuildMarker_InnerRing", (0, 0, 0.12), 0.62, 0.045, mats["leaf_light"])
    ico(collection, objects, "BuildMarker_Pad", (0, 0, 0.06), (0.43, 0.40, 0.14), mats["moss"], subdivisions=2)
    ico(collection, objects, "BuildMarker_Seed", (0, 0, 0.48), (0.29, 0.24, 0.35), mats["seed"], subdivisions=2)
    face(collection, objects, "BuildMarker", 0, -0.20, 0.49, 0.16, (0.06, 0.042, 0.075), mats, 0.11, (0.04, 0.022, 0.03))
    for index, (x, y, angle) in enumerate(((-0.85, 0, -0.50), (0.85, 0, 0.50), (0, -0.83, 0.20), (0, 0.83, -0.20))):
        leaf(collection, objects, f"BuildMarker_Leaf_{index + 1}", (x, y, 0.16), (0.24, 0.11, 0.07), (0, angle, angle), mats["leaf"])
    return collection, objects


def create_rock(mats):
    collection, objects = new_asset("SRC_Obstacle_Rock")
    ico(collection, objects, "Rock_Main", (0, 0, 0.45), (0.72, 0.62, 0.57), mats["stone"], subdivisions=2)
    ico(collection, objects, "Rock_Left", (-0.43, -0.04, 0.27), (0.39, 0.35, 0.34), mats["stone_light"], subdivisions=2)
    ico(collection, objects, "Rock_Right", (0.42, 0.05, 0.30), (0.40, 0.35, 0.37), mats["stone_dark"], subdivisions=2)
    face(collection, objects, "Rock", 0, -0.55, 0.53, 0.29, (0.10, 0.06, 0.13), mats, 0.16, (0.07, 0.035, 0.05))
    ico(collection, objects, "Rock_Lichen", (-0.16, -0.52, 0.88), (0.25, 0.12, 0.09), mats["leaf"], subdivisions=2)
    ico(collection, objects, "Rock_Lichen_2", (0.32, -0.45, 0.80), (0.16, 0.10, 0.08), mats["leaf_light"], subdivisions=2)
    for index, (x, y, z) in enumerate(((-0.66, -0.16, 0.87), (-0.49, -0.35, 0.95), (-0.29, -0.50, 0.96))):
        ico(collection, objects, f"Rock_FlowerPetal_{index + 1}", (x, y, z), (0.10, 0.07, 0.08), mats["petal"], subdivisions=1)
    return collection, objects


def create_enemy(mats):
    collection, objects = new_asset("SRC_Enemy_Creep")
    for index, (x, y, angle) in enumerate(((-0.40, -0.30, -0.65), (0.40, -0.30, 0.65), (-0.40, 0.30, -0.35), (0.40, 0.30, 0.35))):
        leg = cylinder(collection, objects, f"Creep_Leg_{index + 1}", (x, y, 0.22), 0.07, 0.49, mats["bark"], vertices=5, radius2=0.045)
        leg.rotation_euler[1] = angle
        leg.rotation_euler[0] = 0.15 if y > 0 else -0.15
    ico(collection, objects, "Creep_Body", (0, 0, 0.56), (0.60, 0.48, 0.39), mats["creep"], subdivisions=2)
    ico(collection, objects, "Creep_BackShell", (-0.12, 0.03, 0.80), (0.40, 0.41, 0.27), mats["creep_shell"], subdivisions=2)
    face(collection, objects, "Creep", 0, -0.42, 0.65, 0.29, (0.105, 0.065, 0.13), mats, 0.17, (0.07, 0.035, 0.05))
    for index, x in enumerate((-0.20, 0.20)):
        antenna = cylinder(collection, objects, f"Creep_Antenna_{index + 1}", (x, -0.18, 1.00), 0.035, 0.25, mats["stem"], vertices=5)
        antenna.rotation_euler[1] = -0.20 if index == 0 else 0.20
        ico(collection, objects, f"Creep_AntennaTip_{index + 1}", (x + (0.04 if index else -0.04), -0.18, 1.15), (0.12, 0.11, 0.13), mats["petal"] if index else mats["seed"], subdivisions=2)
    ico(collection, objects, "Creep_Belly", (0.03, -0.42, 0.32), (0.25, 0.06, 0.11), mats["belly"], subdivisions=2)
    return collection, objects


def create_seed_projectile(mats):
    collection, objects = new_asset("SRC_Projectile_Seed")
    ico(collection, objects, "SeedShot_Core", (0, 0, 0), (0.26, 0.20, 0.36), mats["seed"], subdivisions=2)
    ico(collection, objects, "SeedShot_Glint", (-0.08, -0.14, 0.10), (0.055, 0.035, 0.09), mats["eye_glint"], subdivisions=1)
    leaf(collection, objects, "SeedShot_Fin_Left", (0.17, 0, -0.12), (0.21, 0.08, 0.08), (0, -0.34, 0.27), mats["leaf"])
    leaf(collection, objects, "SeedShot_Fin_Right", (-0.17, 0, -0.12), (0.16, 0.07, 0.06), (0, 0.34, -0.24), mats["leaf_light"])
    for index, scale in enumerate((0.115, 0.08)):
        ico(collection, objects, f"SeedShot_Trail_{index + 1}", (-0.31 - index * 0.14, 0.025, -0.035 - index * 0.025), (scale, scale, scale), mats["leaf_light"], subdivisions=2)
    return collection, objects


def create_spore_projectile(mats):
    collection, objects = new_asset("SRC_Projectile_Spore")
    ico(collection, objects, "SporeShot_Core", (0, 0, 0), (0.27, 0.25, 0.25), mats["spore"], subdivisions=2)
    for index, (x, y, z, scale) in enumerate(((0.26, 0.02, 0.08, 0.10), (-0.18, 0.18, -0.10, 0.12), (-0.12, -0.19, 0.18, 0.08), (0.08, -0.23, -0.16, 0.09))):
        ico(collection, objects, f"SporeShot_Orbit_{index + 1}", (x, y, z), (scale, scale, scale), mats["spore_glint"], subdivisions=2)
    face(collection, objects, "SporeShot", 0, -0.20, 0.04, 0.18, (0.06, 0.05, 0.07), mats, 0.10, (0.025, 0.02, 0.025))
    for index, scale in enumerate((0.12, 0.085)):
        ico(collection, objects, f"SporeShot_Trail_{index + 1}", (-0.31 - index * 0.14, 0.025, -0.08), (scale, scale, scale), mats["petal"], subdivisions=2)
    return collection, objects


def export_asset(collection, objects, asset_name):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    path = os.path.join(export_dir, asset_name + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"MESH"},
        global_scale=UNIT_SCALE,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="-Z",
        axis_up="Y",
        use_mesh_modifiers=True,
        mesh_smooth_type="OFF",
        add_leaf_bones=False,
        path_mode="AUTO",
    )
    return path


def duplicate_for_preview(objects, collection, offset_x):
    duplicates = []
    for obj in objects:
        duplicate = obj.copy()
        duplicate.data = obj.data
        duplicate.name = "Preview_" + obj.name
        duplicate.location.x += offset_x
        collection.objects.link(duplicate)
        duplicates.append(duplicate)
    return duplicates


clear_scene()
mats = {
    "bark": material("M_Bark", (0.25, 0.14, 0.075), roughness=0.72),
    "bark_light": material("M_Bark_Light", (0.49, 0.29, 0.12), roughness=0.68),
    "moss": material("M_Moss", (0.30, 0.49, 0.17), roughness=0.75),
    "stem": material("M_Stem", (0.43, 0.66, 0.28), roughness=0.66),
    "leaf": material("M_Leaf", (0.25, 0.66, 0.20), roughness=0.62),
    "leaf_light": material("M_Leaf_Light", (0.60, 0.82, 0.32), roughness=0.58),
    "seed": material("M_Seed_Gold", (1.0, 0.61, 0.10), roughness=0.48, emission=(0.20, 0.08, 0.005)),
    "spore": material("M_Spore_Violet", (0.62, 0.34, 0.82), roughness=0.58, emission=(0.06, 0.015, 0.10)),
    "spore_glint": material("M_Spore_Glow", (0.80, 0.92, 0.93), roughness=0.42, emission=(0.12, 0.22, 0.22)),
    "gill": material("M_Gill_Cream", (1.0, 0.79, 0.42), roughness=0.70),
    "stone": material("M_Stone", (0.46, 0.49, 0.49), roughness=0.90),
    "stone_light": material("M_Stone_Light", (0.68, 0.62, 0.52), roughness=0.88),
    "stone_dark": material("M_Stone_Dark", (0.34, 0.44, 0.48), roughness=0.90),
    "creep": material("M_Creep_Coral", (0.95, 0.34, 0.20), roughness=0.55),
    "creep_shell": material("M_Creep_TealShell", (0.10, 0.57, 0.56), roughness=0.60),
    "belly": material("M_Creep_Belly", (1.0, 0.73, 0.38), roughness=0.72),
    "eye_white": material("M_Eye_WarmWhite", (1.0, 0.94, 0.79), roughness=0.32),
    "pupil": material("M_Eye_DarkBrown", (0.12, 0.075, 0.055), roughness=0.26),
    "eye_glint": material("M_Eye_Glint", (1.0, 1.0, 0.94), roughness=0.18),
    "cheek": material("M_Cheek_Pink", (1.0, 0.37, 0.36), roughness=0.72),
    "mouth": material("M_Mouth", (0.19, 0.09, 0.075), roughness=0.72),
    "petal": material("M_Flower_Petal", (1.0, 0.48, 0.67), roughness=0.58),
}

asset_builders = (
    ("SM_Tower_Seed", create_seed_tower),
    ("SM_Tower_Spore", create_spore_tower),
    ("SM_Tower_Seed_Epic", create_epic_seed_tower),
    ("SM_Tower_Spore_Epic", create_epic_spore_tower),
    ("SM_Builder_Placement", create_builder_marker),
    ("SM_Obstacle_Rock", create_rock),
    ("SM_Enemy_Creep", create_enemy),
    ("SM_Projectile_Seed", create_seed_projectile),
    ("SM_Projectile_Spore", create_spore_projectile),
)
assets = []
for asset_name, builder in asset_builders:
    collection, objects = builder(mats)
    exported = export_asset(collection, objects, asset_name)
    assets.append((asset_name, collection, objects, exported))

preview_collection = bpy.data.collections.new("PREVIEW_Staging")
bpy.context.scene.collection.children.link(preview_collection)
preview_positions = [(index - (len(assets) - 1) / 2) * 3.2 for index in range(len(assets))]
preview_objects = []
for (asset_name, source_collection, objects, _), offset in zip(assets, preview_positions):
    source_collection.hide_render = True
    preview_objects.extend(duplicate_for_preview(objects, preview_collection, offset))
    for obj in objects:
        obj.hide_set(True)

ground_mat = material("M_Preview_Ground", (0.35, 0.45, 0.29), roughness=0.92)
bpy.ops.mesh.primitive_plane_add(size=32.0, location=(0, 0, -0.03))
ground = bpy.context.object
ground.name = "PREVIEW_Ground"
ground.data.materials.append(ground_mat)
preview_collection.objects.link(ground)
for collection in list(ground.users_collection):
    if collection != preview_collection:
        collection.objects.unlink(ground)

for index, (asset_name, _, _, _) in enumerate(assets):
    bpy.ops.object.text_add(location=(preview_positions[index], -1.35, 0.02))
    label = bpy.context.object
    label.name = "PREVIEW_Label_" + asset_name
    label.data.body = asset_name.replace("SM_", "").replace("_", " ")
    label.data.align_x = "CENTER"
    label.data.size = 0.36
    label.data.extrude = 0
    label.data.materials.append(mats["mouth"])
    preview_collection.objects.link(label)
    for collection in list(label.users_collection):
        if collection != preview_collection:
            collection.objects.unlink(label)

scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.render.engine = "BLENDER_EEVEE"
scene.render.resolution_x = 1900
scene.render.resolution_y = 820
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.render.filepath = os.path.join(art_dir, "SeedsAndSporesGameplayPreview.png")
scene.world.color = (0.34, 0.39, 0.30)
scene.world.use_nodes = True
scene.world.node_tree.nodes.get("Background").inputs["Color"].default_value = (0.47, 0.53, 0.44, 1.0)
scene.world.node_tree.nodes.get("Background").inputs["Strength"].default_value = 0.7

bpy.ops.object.light_add(type="AREA", location=(0.0, -8.0, 13.0))
key = bpy.context.object
key.name = "PREVIEW_Key"
key.data.energy = 2500
key.data.shape = "DISK"
key.data.size = 12.0
key.rotation_euler = (Vector((0.0, 0.0, 0.4)) - key.location).to_track_quat("-Z", "Y").to_euler()
preview_collection.objects.link(key)
for collection in list(key.users_collection):
    if collection != preview_collection:
        collection.objects.unlink(key)
key.hide_set(True)

bpy.ops.object.light_add(type="AREA", location=(7.0, 5.0, 8.0))
fill = bpy.context.object
fill.name = "PREVIEW_Fill"
fill.data.energy = 1400
fill.data.size = 9.0
fill.rotation_euler = (Vector((0.0, 0.0, 0.5)) - fill.location).to_track_quat("-Z", "Y").to_euler()
preview_collection.objects.link(fill)
for collection in list(fill.users_collection):
    if collection != preview_collection:
        collection.objects.unlink(fill)
fill.hide_set(True)

bpy.ops.object.camera_add(location=(0.0, -23.0, 18.0))
camera = bpy.context.object
camera.name = "PREVIEW_Camera"
camera.rotation_euler = (Vector((0.0, 0.0, 0.55)) - camera.location).to_track_quat("-Z", "Y").to_euler()
camera.data.type = "ORTHO"
camera.data.ortho_scale = 30.0
scene.camera = camera
preview_collection.objects.link(camera)
for collection in list(camera.users_collection):
    if collection != preview_collection:
        collection.objects.unlink(camera)
camera.hide_set(True)

bpy.ops.object.select_all(action="DESELECT")
bpy.context.view_layer.objects.active = None
blend_path = os.path.join(blend_dir, "SeedsAndSporesGameplay.blend")
bpy.ops.wm.save_as_mainfile(filepath=blend_path)
bpy.ops.render.render(write_still=True)

print(f"Blender: {bpy.app.version_string}")
print(f"Native source: {blend_path}")
print(f"Preview: {scene.render.filepath}")
for asset_name, _, _, path in assets:
    print(f"FBX: {path} ({os.path.getsize(path)} bytes)")
