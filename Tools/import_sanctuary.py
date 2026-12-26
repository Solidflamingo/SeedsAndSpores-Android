from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_nursery.py').read_text().split('paint=material')[0])
mesh_only='GroveMeshOnly' in u.SystemLibrary.get_command_line()
refresh={'Meadow'} if mesh_only else set()
folder=base.parent/'Exports'/'Sanctuary'
dest='/Game/Art/Gameplay/Sanctuary'
if mesh_only:
    new_mesh=asset(folder/'SM_Meadow.fbx')
    new_mesh.set_material(0,lib.load_asset(dest+'/M_Sanctuary'))
    assert lib.save_loaded_asset(new_mesh,False)
    u.log('Stitched rosette canopy saved')
else:
    paint=material('Sanctuary',1)
    paint.set_editor_property('used_with_instanced_static_meshes',True)
    ed.recompile_material(paint)
    lib.save_loaded_asset(paint)
    # A feathered woodland ground plane with baked dappled light.
    grass=asset(folder/'T_Woodland.png')
    mp=dest+'/M_Woodland'
    if not lib.does_asset_exist(mp):
        woodland=tools.create_asset('M_Woodland',dest,u.Material,u.MaterialFactoryNew())
        woodland.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        woodland.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        tex=ed.create_material_expression(woodland,u.MaterialExpressionTextureSample,-460,0)
        tex.set_editor_property('texture',grass)
        mult=ed.create_material_expression(woodland,u.MaterialExpressionMultiply,-230,0)
        mult.set_editor_property('const_b',6500.)
        ed.connect_material_expressions(tex,'RGB',mult,'A')
        ed.connect_material_property(mult,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        ed.connect_material_property(tex,'A',u.MaterialProperty.MP_OPACITY)
        ed.recompile_material(woodland)
        lib.save_loaded_asset(woodland)
    else:woodland=lib.load_asset(mp)
    for f in sorted(folder.glob('SM_*.fbx')):
        obj=asset(f)
        obj.set_material(0,woodland if f.stem=='SM_Woodland' else paint)
        lib.save_loaded_asset(obj)
        u.log('Sanctuary asset '+f.stem+' '+str(obj.get_bounding_box()))
    import shutil
    shutil.copyfile(folder/'T_Sanctuary.png',folder/'T_SanctuaryFade.png')
    fade=material('SanctuaryFade',1)
    fade.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    if ed.get_num_material_expressions(fade)<5:
        opacity=ed.create_material_expression(fade,u.MaterialExpressionScalarParameter,-230,460)
        opacity.set_editor_property('parameter_name','Presence')
        opacity.set_editor_property('default_value',1.)
        assert ed.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
    ed.recompile_material(fade)
    lib.save_loaded_asset(fade)
