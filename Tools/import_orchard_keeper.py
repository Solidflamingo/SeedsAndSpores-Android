from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()

src=base/'Tools'
exec((src/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
loom=(src/'import_loom.py').read_text()
exec(loom[loom.index('def node('):loom.index('def mark(')])
asset(base.parent/'Exports/Garden/T_RangerLoom.png',True)
m=lib.load_asset(dest+'/M_OrchardKeeper') or tools.create_asset('M_OrchardKeeper',dest,u.Material,u.MaterialFactoryNew())
tex=lib.load_asset(dest+'/T_RangerLoom')
ed.delete_all_material_expressions(m)
pig=node('TextureSample',-500,0,texture=tex)
pos=node('PreSkinnedPosition',-1250,380)
coords=custom(-980,380,'Weave','return float2(.87*P.x+.49*P.y,.49*P.x-.87*P.y+.63*P.z)/121.0+.23;',{'P':pos},u.CustomMaterialOutputType.CMOT_FLOAT2)
vi=node('VertexInterpolator',-750,390)
link(coords,vi)
weave=node('TextureSample',-470,390,texture=lib.load_asset(dest+'/T_Fabric034'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(vi,weave,'UVs')
top=custom(-100,0,'Woven vest and hat','''
float fabric = saturate((Base.g-Base.r)*17.) + step(.41,Base.r)*step(Base.g,.245)*step(Base.b,.085);
return Base*(1.+clamp(1.32*(Cloth.r-.52),-.185,.185)*saturate(fabric));
''',{'Base':pig,'Cloth':weave},u.CustomMaterialOutputType.CMOT_FLOAT3)
lit=node('Multiply',350,200,const_b=810.)
link(top,lit,'A')
assert ed.connect_material_property(top,'',u.MaterialProperty.MP_BASE_COLOR)
assert ed.connect_material_property(lit,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(m)
lib.save_loaded_asset(m,False)


dest='/Game/Art/Gameplay/Trails'
for name in ['Coat','Face','Locks','Spade','Hoe','Boot','Sleeve']:
    obj=asset(base.parent/'Exports/Trails'/('SM_Ranger'+name+'.fbx'),replace=True)
    obj.set_material(0,m)
    lib.save_loaded_asset(obj,False)
    u.log('Stitched keeper '+name+' '+str(obj.get_bounding_box()))
