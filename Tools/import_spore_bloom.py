from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/BotanicalFX'
folder=base.parent/'Exports'/'BotanicalFX'
for name,reference in [('MouldFan','M_FungalThread'),('PinMould',None),('MouldVapour','M_SporeVeil')]:
    m=asset(folder/('SM_'+name+'.fbx'),replace=True)
    mat=lib.load_asset(dest+'/'+reference) if reference else lib.load_asset('/Game/Art/Gameplay/Nursery/SM_FusionRoot').get_material(0)
    assert mat
    m.set_material(0,mat)
    lib.save_loaded_asset(m,False)
    u.log('Colony '+name+str(m.get_bounding_box()))
