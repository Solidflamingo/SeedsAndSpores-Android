from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
folder=base.parent/'Exports'/'BotanicalFX'
dest='/Game/Audio/SFX'
for name in ['CapTamp', 'CapBurrow', 'CapThread', 'CapCrown', 'CapCoral', 'CapCage', 'CapWeb', 'CapFan', 'CapVenom', 'CapFlute', 'CapRuby', 'CapStar', 'CapMane', 'CapPuff', 'CapFrost', 'CapSpirit']:
    obj=asset(folder/(name+'.wav'),replace=True)
    assert isinstance(obj,u.SoundWave)
    lib.save_loaded_asset(obj)

dest='/Game/Art/Gameplay/BotanicalFX'
for mesh,material,rgb,alpha in [('Hypha','M_FungalThread',(700,7200,5200),.94),('SporePearl','M_PollenGrain',(4200,10500,3700),1.),('MistCap','M_SporeVeil',(320,4300,2700),.28)]:
    dust=lib.load_asset(dest+'/'+material) if lib.does_asset_exist(dest+'/'+material) else tools.create_asset(material,dest,u.Material,u.MaterialFactoryNew())
    dust.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    dust.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    dust.set_editor_property('used_with_instanced_static_meshes',True)
    ed.delete_all_material_expressions(dust)
    def node(cls,x,y,**attrs):
        m=ed.create_material_expression(dust,cls,x,y)
        for k,v in attrs.items():m.set_editor_property(k,v)
        return m
    tone=node(u.MaterialExpressionConstant3Vector,-420,-200,constant=u.LinearColor(*rgb,1))
    edge=node(u.MaterialExpressionFresnel,-940,120,exponent=1.2)
    soft=node(u.MaterialExpressionOneMinus,-720,120)
    opacity=node(u.MaterialExpressionMultiply,-450,120,const_b=alpha)
    assert ed.connect_material_expressions(edge,'',soft,'')
    assert ed.connect_material_expressions(soft,'',opacity,'A')
    assert ed.connect_material_property(tone,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert ed.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
    ed.recompile_material(dust)
    lib.save_loaded_asset(dust,False)

    obj=asset(folder/('SM_'+mesh+'.fbx'),replace=True)
    obj.set_material(0,dust)
    lib.save_loaded_asset(obj,False)
