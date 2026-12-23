from pathlib import Path
import os
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
folder=base.parent/'Exports'/'Trails'
dest='/Game/Art/Gameplay/Trails'
for file in sorted(folder.glob('SM_Ranger*.fbx' if os.getenv('KEEPER_ONLY') else '*.fbx')):
    obj=asset(file,replace=bool(os.getenv('KEEPER_ONLY')))
    mat=lib.load_asset('/Game/Art/Gameplay/'+('Garden/M_RangerLoom' if file.stem=='SM_RangerCoat' else 'Garden/M_Foliage' if 'Ranger' in file.stem else 'Edging/M_Border'))
    assert mat
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)
    u.log('Trail imported '+file.stem+' '+str(obj.get_bounding_box()))
