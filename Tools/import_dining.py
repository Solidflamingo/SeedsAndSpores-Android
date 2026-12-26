from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools/import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
for key in ['DiningPot','DiningTable','DroppedCloth']:
    ob=asset(base.parent/'Exports'/'Bench'/('SM_'+key+'.fbx'),True)
    ob.set_material(0,lib.load_asset(dest+('/M_Wheel' if key!='DroppedCloth' else '/M_PressedFelt')))
    lib.save_loaded_asset(ob,False)
    u.log('Table mesh '+key+' '+str(ob.get_bounding_box()))
