from pathlib import Path
import unreal as u
tools_directory=Path(u.Paths.project_dir()).resolve()/'Tools'
exec((tools_directory/'import_petals.py').read_text().split('def material(')[0])
paint=lib.load_asset(dest+'/M_Botany')
assert paint
for p in sorted(folder.glob('SM_Bolt*.fbx')):
    mesh=asset(p)
    mesh.set_material(0,paint)
    lib.save_loaded_asset(mesh)
    u.log('Bolt '+mesh.get_name()+' '+str(mesh.get_bounding_box()))
