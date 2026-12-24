# The two painted rim swatches share UVs with the keeper's leather palette.
# Isolate them on this bed alone, so shadows don't wash the rim to tan.
from pathlib import Path
import unreal as u
root=Path(u.Paths.project_dir()).resolve()
dest='/Game/Art/Gameplay/Garden'
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
mat=lib.load_asset(dest+'/M_MythicSoil') if lib.does_asset_exist(dest+'/M_MythicSoil') else u.AssetToolsHelpers.get_asset_tools().create_asset('M_MythicSoil',dest,u.Material,u.MaterialFactoryNew())
ed.delete_all_material_expressions(mat)
palette=(root.parent/'Exports/Garden/palette.txt').read_text().split()
def node(kind,x,y,**attrs):
    n=ed.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in attrs.items():n.set_editor_property(k,v)
    return n
def wire(a,b,key,pin=''):
    assert ed.connect_material_expressions(a,pin,b,key)
uv=node('TextureCoordinate',-1040,0)
tex=node('TextureSample',-680,-330,texture=lib.load_asset(dest+'/T_Foliage'))
wire(uv,tex,'UVs')
output=tex
for i,(key,rgb) in enumerate([('d97847',(.62,.039,.002)),('e29855',(1.,.137,.001))]):
    idx=palette.index(key)
    y=i*390
    pt=node('Constant2Vector',-1050,y+125,r=(idx%16+.5)/16,g=(idx//16+.5)/16)
    mask=node('SphereMask',-720,y,attenuation_radius=.025,hardness_percent=95.)
    wire(uv,mask,'A')
    wire(pt,mask,'B')
    color=node('Constant3Vector',-470,y+100,constant=u.LinearColor(*rgb,1.))
    mix=node('LinearInterpolate',-220+i*280,y)
    wire(output,mix,'A','RGB' if not i else '')
    wire(color,mix,'B')
    wire(mask,mix,'Alpha')
    output=mix
fill=node('Multiply',410,410,const_b=760.)
wire(output,fill,'A')
assert ed.connect_material_property(output,'',u.MaterialProperty.MP_BASE_COLOR)
assert ed.connect_material_property(fill,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(mat)
assert lib.save_loaded_asset(mat,False)
obj=lib.load_asset(dest+'/SM_BedSoil4')
obj.set_material(0,mat)
assert lib.save_loaded_asset(obj,False)
u.log('Mythic orange material ready')
