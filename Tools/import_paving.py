from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Trails'
# Give the stones a woven face of their own, distinct from the tree-canopy fabric.
src=(base/'Tools/import_loom.py').read_text()
exec(src[src.index('def node('):src.index('def mark(')])
path=dest+'/M_CushionStone'
m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_CushionStone',dest,u.Material,u.MaterialFactoryNew())
ed.delete_all_material_expressions(m)
m.set_editor_property('used_with_instanced_static_meshes',True)
pigment=node('TextureSample',-500,0,texture=lib.load_asset('/Game/Art/Gameplay/Edging/T_Border'))
pos=node('PreSkinnedPosition',-1250,380)
coords=custom(-980,380,'Diagonal linen','return float2(P.x+.31*P.y,P.y-.31*P.x)*.012;',{'P':pos},u.CustomMaterialOutputType.CMOT_FLOAT2)
vi=node('VertexInterpolator',-750,390)
link(coords,vi)
linen=node('TextureSample',-500,390,texture=lib.load_asset('/Game/Art/Gameplay/Loom/T_LoomTwill'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(vi,linen,'UVs')
top=custom(0,0,'Sandstone and woven flax',"""
float pad=smoothstep(.18,.43,Clay.r);
float3 stone=lerp(Clay*float3(.77,.83,.82),Clay*float3(1.15,1.06,1.02),pad);
float yarn=clamp(1.04+1.86*(Weft.r-.58)+.87*(Weft.b-.5),.67,1.38);
return lerp(stone*yarn,float3(.92,.77,.52),.34*pad*Weft.g);
""",{'Clay':pigment,'Weft':linen},u.CustomMaterialOutputType.CMOT_FLOAT3)
lit=node('Multiply',350,200,const_b=855.)
link(top,lit,'A')
assert ed.connect_material_property(top,'',u.MaterialProperty.MP_BASE_COLOR)
assert ed.connect_material_property(lit,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(m)
lib.save_loaded_asset(m,False)
mat=m
for i in range(8):
    obj=asset(base.parent/f'Exports/Trails/SM_Sett{i}.fbx',replace=True)
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)
    u.log('Paving '+obj.get_name()+' '+str(obj.get_bounding_box()))
