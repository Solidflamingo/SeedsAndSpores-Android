from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()

src=base/'Tools'
exec((src/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
loom=(src/'import_loom.py').read_text()
exec(loom[loom.index('def node('):loom.index('def mark(')])
import os
stride_only=os.environ.get('GROVE_STRIDE')=='1'
if not stride_only:asset(base.parent/'Exports/Garden/T_RangerLoom.png',True)
m=lib.load_asset(dest+'/M_OrchardKeeper')
assert m
dest='/Game/Art/Gameplay/Trails'
pieces=['Coat','Face','Locks','Spade','Hoe','Boot','Sleeve','PalmL','PalmR','BracerL','BracerR','Thigh','Lids']
for name in (['Jacket','TailR','TailL','Trouser','Calf','Shoe'] if stride_only else pieces):
    obj=asset(base.parent/'Exports/Trails'/('SM_Ranger'+name+'.fbx'),replace=True)
    obj.set_material(0,m)
    lib.save_loaded_asset(obj,False)
    u.log('Stitched keeper '+name+' '+str(obj.get_bounding_box()))
