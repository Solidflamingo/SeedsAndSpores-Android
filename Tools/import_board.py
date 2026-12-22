import glob
import os

import unreal


project_dir = unreal.Paths.project_dir()
fbx_path = os.path.join(project_dir, "Content", "Art", "Exports", "SeedsAndSporesBoard.fbx")
generated_audio_dir = os.path.join(project_dir, "Content", "Audio", "Generated")
destination_path = "/Game/Art/Environment"
mesh_asset_path = destination_path + "/SM_SeedSporeBoard"
level_asset_path = "/Game/Maps/SeedSporeArena"

if not os.path.isfile(fbx_path):
    raise RuntimeError(f"Board FBX not found: {fbx_path}")

task = unreal.AssetImportTask()
task.filename = fbx_path
task.destination_path = destination_path
task.destination_name = "SM_SeedSporeBoard"
task.automated = True
task.replace_existing = True
task.save = True

options = unreal.FbxImportUI()
options.import_mesh = True
options.import_as_skeletal = False
options.import_materials = True
options.import_textures = False
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.generate_lightmap_u_vs = True
task.options = options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

mesh = unreal.EditorAssetLibrary.load_asset(mesh_asset_path)
if not isinstance(mesh, unreal.StaticMesh):
    raise RuntimeError(f"Failed to import board static mesh: {mesh_asset_path}")

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(level_asset_path):
    level_editor.load_level(level_asset_path)
else:
    level_editor.new_level(level_asset_path)


def find_actor(label):
    return next(
        (actor for actor in actor_editor.get_all_level_actors() if actor.get_actor_label() == label),
        None,
    )


board_actor = find_actor("Seeds and Spores Board")
if board_actor is None:
    board_actor = actor_editor.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
board_actor.set_actor_label("Seeds and Spores Board")
board_actor.static_mesh_component.set_static_mesh(mesh)

sun = find_actor("Board Sun")
if sun is None:
    sun = actor_editor.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 0.0, 25000.0),
        unreal.Rotator(-38.0, -32.0, 0.0),
    )
sun.set_actor_label("Board Sun")
sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent)
sun_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
sun_component.set_editor_property("intensity", 30000.0)

sky = find_actor("Board Sky Light")
if sky is None:
    sky = actor_editor.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(0.0, 0.0, 10000.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
sky.set_actor_label("Board Sky Light")
sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
sky_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
sky_component.set_editor_property("intensity", 1.0)
sky_component.recapture_sky()

for audio_path in sorted(glob.glob(os.path.join(generated_audio_dir, "*.wav"))):
    filename = os.path.basename(audio_path)
    audio_task = unreal.AssetImportTask()
    audio_task.filename = audio_path
    audio_task.destination_path = "/Game/Audio/Ambience" if filename.startswith("AMB_") else "/Game/Audio/SFX"
    audio_task.destination_name = os.path.splitext(filename)[0]
    audio_task.automated = True
    audio_task.replace_existing = True
    audio_task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([audio_task])

level_editor.set_level_viewport_camera_info(
    unreal.Vector(0.0, -22000.0, 29000.0),
    unreal.Rotator(-53.0, 90.0, 0.0),
    level_editor.get_active_viewport_config_key(),
)
level_editor.save_current_level()
unreal.EditorAssetLibrary.save_directory(destination_path)
unreal.log(f"Imported route board and saved level: {level_asset_path}")
