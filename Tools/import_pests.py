from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_sprouts.py').read_text().split("paint=material")[0])
folder=base.parent/'Exports'/'GrovePests'
dest='/Game/Art/Gameplay/GrovePests'
paint=material('Critters',1)
for file in sorted(folder.glob('*.fbx')):
    obj=asset(file)
    obj.set_material(0,paint)
    lib.save_loaded_asset(obj)
for file in sorted(folder.glob('*.wav')):asset(file)
u.log('Pest assets ready '+str(len(lib.list_assets(dest))))
