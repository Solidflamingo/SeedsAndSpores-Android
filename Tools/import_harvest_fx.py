from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
folder=base.parent/'Exports'/'BotanicalFX'
dest='/Game/Art/Gameplay/BotanicalFX'
palette=lib.load_asset('/Game/Art/Gameplay/Nursery/SM_FusionRoot').get_material(0)
assert palette
for kind in ('VelvetMat','FruitingMould','ShovelTurf','SpringFern','SporeHeart'):
    mesh=asset(folder/('SM_'+kind+'.fbx'),replace=True)
    mesh.set_material(0,palette)
    lib.save_loaded_asset(mesh,False)
exec((base/'Tools'/'import_upgrade_foley.py').read_text())
