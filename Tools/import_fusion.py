from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
folder=base.parent/'Exports'/'BotanicalFX'
dest='/Game/Audio/SFX'
for name in ('GroveLost','SpadeDrop','LastPaws','KeeperUp','GroveReady','SpadeBite','RootVault','SeedRecall','SoilBurst','CanopyOpen','ShovelCast','PetalVolley','AncientAwaken','BudSpring'):
    obj=asset(folder/(name+'.wav'),replace=True)
    assert isinstance(obj,u.SoundWave)
    lib.save_loaded_asset(obj)
if __import__('os').getenv('GROVE_AUDIO_ONLY'):
    u.log('Fusion foley updated')
else:
    dest='/Game/Art/Gameplay/Nursery'
    paint=lib.load_asset(dest+'/M_KernelPalette')
    dust=lib.load_asset(dest+'/M_FusionDust') if lib.does_asset_exist(dest+'/M_FusionDust') else tools.create_asset('M_FusionDust',dest,u.Material,u.MaterialFactoryNew())
    dust.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    dust.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    dust.set_editor_property('used_with_instanced_static_meshes',True)
    ed.delete_all_material_expressions(dust)
    def node(cls,x,y,**attrs):
        m=ed.create_material_expression(dust,cls,x,y)
        for k,v in attrs.items():m.set_editor_property(k,v)
        return m
    tone=node(u.MaterialExpressionConstant3Vector,-420,-200,constant=u.LinearColor(3800,2030,845,1))
    edge=node(u.MaterialExpressionFresnel,-940,120,exponent=1.2)
    soft=node(u.MaterialExpressionOneMinus,-720,120)
    opacity=node(u.MaterialExpressionMultiply,-450,120,const_b=.49)
    assert ed.connect_material_expressions(edge,'',soft,'')
    assert ed.connect_material_expressions(soft,'',opacity,'A')
    assert ed.connect_material_property(tone,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert ed.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
    ed.recompile_material(dust)
    lib.save_loaded_asset(dust,False)
    for name in ('Root','Shoot','Clod','Dust','Leaf'):
        obj=asset(folder/('SM_Fusion'+name+'.fbx'),replace=True)
        obj.set_material(0,dust if name=='Dust' else paint)
        lib.save_loaded_asset(obj,False)
        u.log('Imported fusion '+name+' '+str(obj.get_bounding_box()))
