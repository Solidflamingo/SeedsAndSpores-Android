from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Trails'
mat=lib.load_asset('/Game/Art/Gameplay/Edging/M_Border')
for i in ['Court']:
    obj=asset(base.parent/f'Exports/Trails/SM_Sett{i}.fbx',replace=True)
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)
    u.log('Paving '+obj.get_name()+' '+str(obj.get_bounding_box()))
