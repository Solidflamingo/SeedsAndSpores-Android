"""Import the wheel-thrown planter and workbench pieces together."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
folder=base.parent/'Exports/Bench'
tex=asset(folder/'T_Wheel.png',True)
tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
lib.save_loaded_asset(tex,False)
src=(base/'Tools/import_loom.py').read_text()
exec(src[src.index('def node('):src.index('def mark(')])
# CC0 height swatches from ambientCG. Keep the source archives out of the build.
# https://ambientcg.com/view?id=Fabric034 and https://ambientcg.com/view?id=Clay003
for key in ['Fabric034','Clay003']:
    swatch=asset(folder/('T_'+key+'.jpg'),True)
    swatch.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    swatch.set_editor_property('srgb',False)
    lib.save_loaded_asset(swatch,False)
path=dest+'/M_Wheel'
m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_Wheel',dest,u.Material,u.MaterialFactoryNew())
ed.delete_all_material_expressions(m)
m.set_editor_property('used_with_instanced_static_meshes',True)
pigment=node('TextureSample',-500,0,texture=tex)
pos=node('PreSkinnedPosition',-1250,380)
coords=custom(-980,380,'Ribbed cotton','return float2(P.z+.34*P.y,.93*P.x+.86*P.y)*.00145;',{'P':pos},u.CustomMaterialOutputType.CMOT_FLOAT2)
vi=node('VertexInterpolator',-750,390)
link(coords,vi)
linen=node('TextureSample',-500,390,texture=lib.load_asset('/Game/Art/Gameplay/Garden/T_Clay003'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(vi,linen,'UVs')
top=custom(0,0,'Tactile surface',"""
float weave=clamp(1.02+.72*(Weft.r-.44),.75,1.26);
return Clay*weave;
""",{'Clay':pigment,'Weft':linen},u.CustomMaterialOutputType.CMOT_FLOAT3)
lit=node('Multiply',350,200,const_b=610.)
link(top,lit,'A')
assert ed.connect_material_property(top,'',u.MaterialProperty.MP_BASE_COLOR)
assert ed.connect_material_property(lit,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(m)
lib.save_loaded_asset(m,False)
ceramic=m
path=dest+'/M_PressedFelt'
m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_PressedFelt',dest,u.Material,u.MaterialFactoryNew())
ed.delete_all_material_expressions(m)
m.set_editor_property('used_with_instanced_static_meshes',True)
pigment=node('TextureSample',-500,0,texture=tex)
pos=node('PreSkinnedPosition',-1250,380)
coords=custom(-980,380,'Felt warp','return float2(.87*P.x+.49*P.y,.49*P.x-.87*P.y+.63*P.z)/79.0+.23;',{'P':pos},u.CustomMaterialOutputType.CMOT_FLOAT2)
vi=node('VertexInterpolator',-750,390)
link(coords,vi)
weave=node('TextureSample',-470,390,texture=lib.load_asset('/Game/Art/Gameplay/Loom/T_LoomPetal'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(vi,weave,'UVs')
top=custom(-100,0,'Embroidered wool','''
float nap=clamp(1.04+3.0*(Cloth.r-.579)+1.5*(Cloth.b-.5),.39,1.67);
return lerp(Pigment*nap,float3(.79,.72,.36),saturate((Cloth.g-.063)*1.31)*.58);
''',{'Pigment':pigment,'Cloth':weave},u.CustomMaterialOutputType.CMOT_FLOAT3)
lit=node('Multiply',350,200,const_b=655.)
link(top,lit,'A')
assert ed.connect_material_property(top,'',u.MaterialProperty.MP_BASE_COLOR)
assert ed.connect_material_property(lit,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(m)
lib.save_loaded_asset(m,False)
for f in sorted(folder.glob('SM_*.fbx')):
    obj=asset(f,True)
    obj.set_material(0,m if f.stem.startswith(('SM_Sprig','SM_Echeveria','SM_PlantVine','SM_PlantBud','SM_BedSeam','SM_MossBed','SM_Sachet')) else ceramic)
    lib.save_loaded_asset(obj,False)
    u.log('Stitched '+obj.get_name()+' '+str(obj.get_bounding_box()))
cave=asset(base.parent/'Exports/Garden/SM_BugCavern.fbx',True)
cave.set_material(0,lib.load_asset(dest+'/M_RootPaint'))
lib.save_loaded_asset(cave,False)
u.log('Stitched cave '+str(cave.get_bounding_box()))

# Build the matching ground in isolation without rebuilding unrelated plant palettes.
game='/Game/Art/Gameplay/'
basepin=u.MaterialProperty.MP_BASE_COLOR
fillpin=u.MaterialProperty.MP_EMISSIVE_COLOR
patch=(base/'Tools/import_patchwork.py').read_text()
exec(patch[patch.index("m=lib.load_asset(game+'Garden/M_SewnLawn')"):patch.index("path=game+'Loom/M_ThreadPortrait'")])
