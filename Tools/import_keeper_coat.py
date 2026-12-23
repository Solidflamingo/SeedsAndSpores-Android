"""Reimport just the coat and hat, retaining the rig and other garden materials."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_garden.py').read_text().split("material('Earth',13)")[0])
mat=material('RangerLoom',1)
exec((base/'Tools'/'import_edging.py').read_text().split("def material(")[0])
dest='/Game/Art/Gameplay/Trails'
obj=asset(base.parent/'Exports/Trails/SM_RangerCoat.fbx',replace=True)
obj.set_material(0,mat)
lib.save_loaded_asset(obj)
u.log('Keeper coat imported '+str(obj.get_bounding_box()))
