"""Import only embroidered animated sections and the four tree variants."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
for path in sorted((base.parent/'Exports/Needle').glob('SM_*.fbx')):
    tree=path.stem.startswith('SM_GroveTree')
    dest='/Game/Art/Gameplay/'+('Edging' if tree else 'GrovePests')
    assert lib.does_asset_exist(dest+'/'+path.stem)
    obj=asset(path,True)
    paint=lib.load_asset(dest+('/M_Border' if tree else '/M_Critters'))
    assert obj and paint
    obj.set_material(0,paint)
    assert lib.save_loaded_asset(obj,False)
    u.log('Stitched '+path.stem)
