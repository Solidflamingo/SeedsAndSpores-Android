"""Import the entrance meshes with the existing loom materials."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools/import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
for key,material in [('BarrenFan','BurrowLoam'),('CinderTrail','PressedFelt')]:
    ob=asset(base.parent/'Exports'/'Bench'/('SM_'+key+'.fbx'),True)
    mat=lib.load_asset(dest+'/M_'+material)
    assert mat
    ob.set_material(0,mat)
    lib.save_loaded_asset(ob,False)
    u.log('Cave mesh '+key+' '+str(ob.get_bounding_box()))
