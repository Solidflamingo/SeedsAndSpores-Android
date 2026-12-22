from pathlib import Path
import unreal as u
p=Path(u.Paths.project_dir()).resolve().parent/'Exports/Garden/T_Earth.png'
t=u.AssetImportTask()
t.filename=str(p)
t.destination_path='/Game/Art/Gameplay/Garden'
t.automated=True
t.replace_existing=True
t.save=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
assert t.imported_object_paths
u.log("GardenSoil refreshed "+str(t.imported_object_paths))
