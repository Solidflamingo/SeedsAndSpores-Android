from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
for i in range(1,5):
    obj=asset(base.parent/f'Exports/Garden/SM_MazeHedge{i}.fbx',replace=True)
    mat=lib.load_asset(dest+'/M_Foliage')
    assert mat
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)
