from pathlib import Path
import unreal as u
folder=Path(u.Paths.project_dir()).resolve().parent/'Exports'/'Edging'
dest='/Game/Art/Gameplay/Edging'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
def asset(path,replace=False):
    name=dest+'/'+path.stem
    if replace or not lib.does_asset_exist(name):
        t=u.AssetImportTask()
        t.filename=str(path)
        t.destination_path=dest
        t.automated=True
        t.replace_existing=replace
        t.save=True
        if path.suffix=='.fbx':
            o=u.FbxImportUI()
            o.import_as_skeletal=False
            o.import_materials=False
            o.import_textures=False
            o.static_mesh_import_data.combine_meshes=True
            o.static_mesh_import_data.generate_lightmap_u_vs=False
            o.static_mesh_import_data.auto_generate_collision=False
            t.options=o
        tools.import_asset_tasks([t])
    obj=lib.load_asset(name)
    assert obj,name
    return obj
def material(key,repeat):
    texture=asset(folder/('T_'+key+'.png'))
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
    fill.set_editor_property('const_b',950.0)
    ed.connect_material_expressions(tex,'RGB',fill,'A')
    ed.connect_material_property(fill,'',u.MaterialProperty.MP_EMISSIVE_COLOR)

    ed.recompile_material(m)
    lib.save_loaded_asset(m)
    return m

paint=material('Border',1)
paint.set_editor_property('used_with_instanced_static_meshes',True)
ed.recompile_material(paint)
lib.save_loaded_asset(paint)
for file in sorted(folder.glob('*.fbx')):
    obj=asset(file)
    obj.set_material(0,paint)
    lib.save_loaded_asset(obj)
    u.log('Garden complete '+file.stem+' '+str(obj.get_bounding_box()))

for f in folder.glob('T_*.png'):
    if f.stem in ('T_Grove','T_Earth','T_Border'):continue
    tex=asset(f)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    lib.save_loaded_asset(tex)


for f in folder.glob('SFX*.wav'):
    asset(f)
