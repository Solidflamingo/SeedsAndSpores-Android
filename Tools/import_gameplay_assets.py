import glob
import json
import os

import unreal


project_dir = os.path.abspath(unreal.Paths.project_dir())
root_dir = os.path.dirname(project_dir)
export_dir = os.path.join(root_dir, "Exports", "Gameplay")
mapping_path = os.path.join(project_dir, "Content", "Data", "Botanical Display Names.json")
with open(mapping_path, encoding="utf-8") as mapping_file:
    display_data = json.load(mapping_file)

tower_assets = (
    set(display_data["mesh_assets"].values())
    | set(display_data["family_mesh_assets"].values())
    | {display_data["default_mesh_asset"]}
)
gameplay_assets = {
    "SM_Enemy_Creep",
    "SM_Builder_Placement",
}
expected_assets = tower_assets | gameplay_assets
fbx_paths = sorted(glob.glob(os.path.join(export_dir, "SM_*.fbx")))
found_assets = {os.path.splitext(os.path.basename(path))[0] for path in fbx_paths}
if found_assets != expected_assets:
    raise RuntimeError(
        f"Expected playable baseline FBX exports {sorted(expected_assets)} in {export_dir}; "
        f"found {sorted(found_assets)}"
    )

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
destinations = {
    **{asset_name: "/Game/Art/Gameplay/BotanicalTowers" for asset_name in tower_assets},
    **{asset_name: "/Game/Art/Gameplay" for asset_name in gameplay_assets},
}

for fbx_path in fbx_paths:
    asset_name = os.path.splitext(os.path.basename(fbx_path))[0]
    destination_path = destinations[asset_name]
    task = unreal.AssetImportTask()
    task.filename = fbx_path
    task.destination_path = destination_path
    task.destination_name = asset_name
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
    asset_tools.import_asset_tasks([task])

    asset_path = f"{destination_path}/{asset_name}"
    imported_asset = unreal.EditorAssetLibrary.load_asset(asset_path)
    if not isinstance(imported_asset, unreal.StaticMesh):
        raise RuntimeError(f"Failed to import gameplay static mesh: {asset_path}")

for destination_path in sorted(set(destinations.values())):
    unreal.EditorAssetLibrary.save_directory(destination_path)
unreal.log(f"Imported {len(fbx_paths)} playable baseline static meshes to {export_dir}.")
