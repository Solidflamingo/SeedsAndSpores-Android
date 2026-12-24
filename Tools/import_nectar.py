from pathlib import Path
import unreal as u
tools_directory=Path(u.Paths.project_dir()).resolve()/'Tools'
exec((tools_directory/'import_petals.py').read_text().split('def material(')[0])
paint=lib.load_asset(dest+'/M_Botany')
assert paint
for kind in ['Berry','Sap','Ice','Fire','Bloom']:
    for shape in ['Nectar','Splash']:
        obj=asset(folder/('SM_'+shape+kind+'.fbx'))
        obj.set_material(0,paint)
        lib.save_loaded_asset(obj)
        u.log('Nectar '+obj.get_name()+' '+str(obj.get_bounding_box()))
for shape in ['Wick','Rime','IceBud']:
    mesh=asset(folder/('SM_'+shape+'.fbx'))
    mesh.set_material(0,paint)
    lib.save_loaded_asset(mesh)
