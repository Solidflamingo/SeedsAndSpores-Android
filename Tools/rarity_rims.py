"""Depth-tested enamel rims for Epic, Mythic and Ancient seed beds."""
import os, unreal as u
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
dest='/Game/Art/Gameplay/Garden'
rims=[('M_EpicRim',(.49,.051,1.)),('M_MythicRim',(1.,.152,.002)),('M_AncientRim',(1.,.003,.012))]
if os.environ.get('GROVE_RIM')=='M_RecipeHalo':
    rims=[('M_RecipeHalo',(.6,.15,1.))]
for name,hue in rims:
    if os.environ.get('GROVE_RIM',name)!=name:continue
    mat=lib.load_asset(dest+'/'+name) if lib.does_asset_exist(dest+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    ed.delete_all_material_expressions(mat)
    def node(kind,x,y,*inputs,**attrs):
        n=ed.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in attrs.items():n.set_editor_property(k,v)
        for i,src in enumerate(inputs):
            assert ed.connect_material_expressions(src,'',n,'AB'[i] if len(inputs)>1 else '')
        return n
    uv=node('TextureCoordinate',-1760,50)
    mid=node('Constant2Vector',-1760,250,r=.5,g=.5)
    radius=node('Distance',-1550,50,uv,mid)
    def scalar(kind,src,x,y,value):
        v=node(kind,x,y,const_b=value)
        assert ed.connect_material_expressions(src,'',v,'A')
        return v
    edge=node('Abs',-1170,50,scalar('Subtract',radius,-1360,50,.352))
    def band(y,slope,peak):
        v=scalar('Multiply',edge,-1000,y,-slope)
        return node('Saturate',-610,y,scalar('Add',v,-800,y,peak))
    cue=name=='M_RecipeHalo'
    halo=band(150,16. if cue else 9.,1.)
    halo=node('Multiply',-385,150,halo,halo)
    falloff=scalar('Multiply',halo,-175,150,.9 if name=='M_AncientRim' else .66)
    rim=band(-125,65. if cue else 38. if name=='M_AncientRim' else 44.,1.45)
    opacity=node('Max',20,25,rim,falloff)
    if name=='M_RecipeHalo':
        # World-space size and the exact HUD tint are supplied per seed at runtime.
        glow=node('VectorParameter',-400,-400,parameter_name='CueTint',default_value=u.LinearColor(5700.,1425.,9500.,1.))
    else:glow=node('Constant3Vector',-400,-400,constant=u.LinearColor(*(x*9500. for x in hue),1.))
    assert ed.connect_material_property(glow,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert ed.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
    ed.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)
    u.log('Finished glowing rim '+name)
