from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
folder=base.parent/'Exports/Garden'
def material(key,repeat):
    texture=asset(folder/('T_'+key+'.png'),replace=True)
    path=dest+'/M_'+key
    if lib.does_asset_exist(path): return lib.load_asset(path)
    m=tools.create_asset('M_'+key,dest,u.Material,u.MaterialFactoryNew())
    tex=ed.create_material_expression(m,u.MaterialExpressionTextureSample,-450,0)
    tex.set_editor_property('texture',texture)
    uv=ed.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-800,0)
    uv.set_editor_property('u_tiling',repeat)
    uv.set_editor_property('v_tiling',repeat)
    ed.connect_material_expressions(uv,'',tex,'UVs')
    ed.connect_material_property(tex,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    # Shadow fill preserves local colour on the unlit side of the models.
    fill=ed.create_material_expression(m,u.MaterialExpressionMultiply,-220,260)
    fill.set_editor_property('const_b',690.0)
    ed.connect_material_expressions(tex,'RGB',fill,'A')
    ed.connect_material_property(fill,'',u.MaterialProperty.MP_EMISSIVE_COLOR)

    ed.recompile_material(m)
    lib.save_loaded_asset(m)
    return m

mat=material('RootPaint',1)
mat.set_editor_property('used_with_instanced_static_meshes',True)
ed.recompile_material(mat)
lib.save_loaded_asset(mat)
for name in [f'GardenHut{i}' for i in range(1,8)]+['BugCavern','KitchenSoil','Weevil']:
    obj=asset(base.parent/f'Exports/Garden/SM_{name}.fbx',replace=True)
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)

loam=material('BurrowLoam',1)
loam.set_editor_property('used_with_instanced_static_meshes',True)
ed.recompile_material(loam)
lib.save_loaded_asset(loam)
bed=asset(folder/'SM_BurrowLoam.fbx',replace=True)
bed.set_material(0,loam)
lib.save_loaded_asset(bed)
