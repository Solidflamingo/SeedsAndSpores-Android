import unreal as u
from pathlib import Path
for song in ['AcornGuard','ThistleDash','DewdropHollow']:
    t=u.AssetImportTask()
    t.filename=str(Path(u.Paths.project_dir()).resolve().parent/'Exports'/(song+'.wav'))
    t.destination_path='/Game/Audio/Music'
    if song=='ThistleDash' and u.EditorAssetLibrary.does_asset_exist('/Game/Audio/Music/'+song):continue
    t.replace_existing=True
    t.automated=t.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    assert u.EditorAssetLibrary.does_asset_exist('/Game/Audio/Music/'+song)
