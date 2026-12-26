from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
bench=(base/'Tools/import_bench.py').read_text()
exec(bench[:bench.index("src=(base/")])
for key in ['Planter','RimSun','Windfall','Crumbs','Robin','RobinWing','RobinLeft','SilverEdge','KeeperCan','Picket']:
    obj=asset(folder/('SM_'+key+'.fbx'),True)
    obj.set_material(0,lib.load_asset(dest+('/M_Wheel' if key=='Planter' else '/M_PressedFelt')))
    lib.save_loaded_asset(obj,False)
    u.log('Wild mesh '+key+' '+str(obj.get_bounding_box()))
wear=(base/'Tools/import_orchard_textiles.py').read_text()
exec(wear[wear.index('from pathlib import Path',100):])
