import unreal as u
from pathlib import Path
t=u.AssetImportTask()
t.filename=str(Path(u.Paths.project_dir()).resolve().parent/'Exports'/'BrambleWaltz.wav')
t.destination_path='/Game/Audio/Music'
t.automated=True
t.save=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
assert u.EditorAssetLibrary.does_asset_exist('/Game/Audio/Music/BrambleWaltz')
