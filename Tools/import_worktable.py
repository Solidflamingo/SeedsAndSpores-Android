from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools/import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
for key in ('Runner','Snips','Cutting','Ladybird','SunSpade','DewFlask'):
    ob=asset(base.parent/'Exports'/'Bench'/('SM_'+key+'.fbx'),True)
    ob.set_material(0,lib.load_asset(dest+('/M_Wheel' if key in ('Snips','SunSpade','DewFlask') else '/M_PressedFelt')))
    lib.save_loaded_asset(ob,False)
    u.log('Table mesh '+key+' '+str(ob.get_bounding_box()))
dest='/Game/Audio/Music'
score=asset(base.parent/'Exports'/'Bench'/'DuskAtTheGrove.wav',True)
score.set_editor_property('looping',False)
lib.save_loaded_asset(score,False)
