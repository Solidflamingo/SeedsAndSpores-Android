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
path=dest+'/M_Wheel'
m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_Wheel',dest,u.Material,u.MaterialFactoryNew())
ed.delete_all_material_expressions(m)
m.set_editor_property('used_with_instanced_static_meshes',True)
pigment=node('TextureSample',-500,0,texture=tex)
pos=node('PreSkinnedPosition',-1250,380)
coords=custom(-980,380,'Ribbed cotton','return float2(P.x+.16*P.y,P.y-.13*P.x-.66*P.z)*.004;',{'P':pos},u.CustomMaterialOutputType.CMOT_FLOAT2)
vi=node('VertexInterpolator',-750,390)
link(coords,vi)
linen=node('TextureSample',-500,390,texture=lib.load_asset('/Game/Art/Gameplay/Loom/T_LoomPetal'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(vi,linen,'UVs')
top=custom(0,0,'Tactile surface',"""
float weave=clamp(1.02+2.05*(Weft.r-.58)+1.3*(Weft.b-.5),.52,1.43);
return Clay*weave;
""",{'Clay':pigment,'Weft':linen},u.CustomMaterialOutputType.CMOT_FLOAT3)
lit=node('Multiply',350,200,const_b=610.)
link(top,lit,'A')
assert ed.connect_material_property(top,'',u.MaterialProperty.MP_BASE_COLOR)
assert ed.connect_material_property(lit,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(m)
lib.save_loaded_asset(m,False)
for f in sorted(folder.glob('SM_*.fbx')):
    obj=asset(f,True)
    obj.set_material(0,m)
    lib.save_loaded_asset(obj,False)
    u.log('Stitched '+obj.get_name()+' '+str(obj.get_bounding_box()))
cave=asset(base.parent/'Exports/Garden/SM_BugCavern.fbx',True)
cave.set_material(0,lib.load_asset(dest+'/M_RootPaint'))
lib.save_loaded_asset(cave,False)
u.log('Stitched cave '+str(cave.get_bounding_box()))
