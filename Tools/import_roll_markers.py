"""Import Blender's three roll markers as static meshes. They share the seed material."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
folder=base.parent/'Exports'/'BotanicalFX'
dest='/Game/Art/Gameplay/BotanicalFX'
paint=lib.load_asset('/Game/Art/Gameplay/Nursery/M_KernelPalette')
assert paint
for kind in ('Spore','Bloom','Twins'):
    mesh=asset(folder/('SM_Roll'+kind+'.fbx'),replace=True)
    mesh.set_material(0,paint)
    lib.save_loaded_asset(mesh,False)
    u.log('Roll mesh '+kind+' '+str(mesh.get_bounds().box_extent))
