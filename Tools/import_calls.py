from pathlib import Path
import unreal as u
folder=Path(u.Paths.project_dir()).resolve().parent/'Exports'/'SpeciesCalls'
dest='/Game/Art/Gameplay/SpeciesCalls'
tasks=[]
for f in sorted(folder.glob('SFX_Call_*.wav')):
 task=u.AssetImportTask()
 task.filename=str(f)
 task.destination_path=dest
 task.destination_name=f.stem
 task.automated=True
 task.replace_existing=True
 task.save=True
 tasks.append(task)
assert len(tasks)==119
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
 assert isinstance(u.EditorAssetLibrary.load_asset(dest+'/'+task.destination_name),u.SoundWave),task.filename
u.log('Imported 119 species voices')
