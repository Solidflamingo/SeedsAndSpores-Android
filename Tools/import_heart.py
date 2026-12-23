from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_sprouts.py').read_text().split("paint=material")[0])
folder=base.parent/'Exports'/'HeartTree'
dest='/Game/Art/Gameplay/HeartTree'
paint=material('HeartTree',1)
for file in sorted(folder.glob('*.fbx')):
    obj=asset(file)
    obj.set_material(0,paint)
    lib.save_loaded_asset(obj)
for file in sorted(folder.glob('*.wav')):asset(file)
u.log('Tree assets ready '+str(len(lib.list_assets(dest))))

