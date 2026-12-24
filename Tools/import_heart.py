from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_nursery.py').read_text().split("paint=material")[0])
refresh={'HeartTree','GroveWisp'}
folder=base.parent/'Exports'/'HeartTree'
dest='/Game/Art/Gameplay/HeartTree'
paint=material('HeartTree',1)
for file in sorted(folder.glob('*.fbx')):
    obj=asset(file)
    obj.set_material(0,paint)
    lib.save_loaded_asset(obj)
# Two inexpensive depth-tested additive glows. No point lights or post-process bloom.
for name,shade in [('M_GlowAmber',(1.,.48,.08)),('M_GlowMint',(.35,1.,.66))]:
    path=dest+'/'+name
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('two_sided',True)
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
        falloff=node('Multiply',-180)
        connect(soft,falloff,'A')
        connect(soft,falloff,'B')
        emission=node('Constant3Vector',-200,-200)
        emission.set_editor_property('constant',u.LinearColor(*(v*2200 for v in shade),1.))
        assert ed.connect_material_property(emission,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert ed.connect_material_property(falloff,'',u.MaterialProperty.MP_OPACITY)
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    ed.recompile_material(mat)
    lib.save_loaded_asset(mat,False)
u.log('Tree assets ready '+str(len(lib.list_assets(dest))))

