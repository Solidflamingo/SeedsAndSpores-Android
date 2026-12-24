# Single translucent contact plane. No render target or dynamic shadow pass.
import unreal as u
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
dest='/Game/Art/Gameplay/Trails'
name='M_KeeperContact'
path=dest+'/'+name
mat=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
def node(kind,x,y=0):
    return ed.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
def connect(a,b,key):
    assert ed.connect_material_expressions(a,'',b,key)
if not ed.get_num_material_expressions(mat):
    uv=node('TextureCoordinate',-1200)
    centre=node('Subtract',-1020)
    centre.set_editor_property('const_b',.5)
    connect(uv,centre,'A')
    rr=node('DotProduct',-820)
    connect(centre,rr,'A')
    connect(centre,rr,'B')
    mul=node('Multiply',-650)
    mul.set_editor_property('const_b',4.0)
    connect(rr,mul,'A')
    fade=node('OneMinus',-520)
    connect(mul,fade,'')
    clamp=node('Saturate',-390)
    connect(fade,clamp,'')
    soft=node('Multiply',-265)
    connect(clamp,soft,'A')
    connect(clamp,soft,'B')
    opacity=node('Multiply',-130)
    opacity.set_editor_property('const_b',.52)
    connect(soft,opacity,'A')
    assert ed.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
mat.set_editor_property('used_with_instanced_static_meshes',True)
ed.recompile_material(mat)
lib.save_loaded_asset(mat,False)
