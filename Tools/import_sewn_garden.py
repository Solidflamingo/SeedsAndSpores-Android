"""Import the sewn meadow and shared scenery materials without touching meshes."""
import unreal as u
from pathlib import Path
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
felt=asset(base.parent/'Exports'/'T_MeadowFelt.png',replace=True)
for axis in ['address_x','address_y']:
    felt.set_editor_property(axis,u.TextureAddress.TA_MIRROR)
felt.set_editor_property('srgb',True)
lib.save_loaded_asset(felt,False)

def mat(name):
    global m
    m=lib.load_asset(dest+'/'+name) if lib.does_asset_exist(dest+'/'+name) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    ed.delete_all_material_expressions(m)
    m.set_editor_property('used_with_instanced_static_meshes',True)

def node(cls,x,y,**kwargs):
    obj=ed.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,y)
    for k,v in kwargs.items():obj.set_editor_property(k,v)
    return obj
def link(src,dst,pin,out=''):
    assert ed.connect_material_expressions(src,out,dst,pin),pin
def tint(color,y):
    return node('Constant3Vector',-580,y,constant=u.LinearColor(*color,1))
def mul(a,b,x,y):
    o=node('Multiply',x,y)
    link(a,o,'A')
    if isinstance(b,float):o.set_editor_property('const_b',b)
    else:link(b,o,'B')
    return o
def tex(asset,uv,x,y):
    o=node('TextureSample',x,y,texture=asset)
    if uv:link(uv,o,'UVs')
    return o
def finish(color,light):
    ed.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
    ed.connect_material_property(mul(color,light,-170,290),'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    ed.recompile_material(m)
    lib.save_loaded_asset(m,False)

mat('M_SewnLawn')
# Mix in the broad, naturally worn areas, at a different scale to the thread.
old=tex(lib.load_asset(dest+'/T_GroveLawn'),node('TextureCoordinate',-1350,0,u_tiling=10.,v_tiling=10.),-1100,0)
wool=tex(felt,node('TextureCoordinate',-1350,350,u_tiling=16.,v_tiling=16.),-1100,350)
weave=mul(wool,tint((.56,.78,1.44),500),-430,350)
mix=node('LinearInterpolate',-290,0,const_alpha=.63)
link(old,mix,'A')
link(weave,mix,'B')
finish(mix,690.)

# World-aligned nap shared by the eight paving variants and scenery pieces.
for name,key,light in [('M_QuiltBorder','Edging/T_Border',950.),('M_QuiltGarden','Garden/T_Foliage',690.)]:
    mat(name)
    pos=node('WorldPosition',-1740,300)
    xy=node('ComponentMask',-1550,300,r=True,g=True,b=False,a=False)
    link(pos,xy,'')
    wool=tex(felt,mul(xy,1./1240.,-1360,300),-1160,300)
    grey=node('ComponentMask',-930,300,r=False,g=True,b=False,a=False)
    link(wool,grey,'')
    strength=node('Add',-550,280,const_b=.22)
    link(mul(grey,2.36,-755,300),strength,'A')
    palette=tex(lib.load_asset('/Game/Art/Gameplay/'+key),None,-800,0)
    finish(mul(palette,strength,-340,30),light)
mat('M_Thread')
finish(tint((.94,.72,.36),0),880.)
u.log('Sewn materials ready')
