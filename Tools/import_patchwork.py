"""Rebuild loom responses from the shared Blender swatches without restacking graphs."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/BotanicalFX'
eye=asset(base.parent/'Exports/BotanicalFX/SM_KickEye.fbx',True)
eye.set_material(0,lib.load_asset('/Game/Art/Gameplay/Nursery/M_KernelPalette'))
lib.save_loaded_asset(eye,False)
game='/Game/Art/Gameplay/'
src=(base/'Tools/import_loom.py').read_text()
exec(src[src.index('profiles='):src.index('for path,(style,period')])
for path,(style,period,relief,thread,nap) in profiles.items():
    m=lib.load_asset(game+path)
    old=ed.get_material_property_input_node(m,fillpin)
    def inputs(o):return ed.get_inputs_for_material_expression(m,o)
    finish=next(i for i in inputs(old) if isinstance(i,u.MaterialExpressionCustom))
    front=ed.get_material_property_input_node(m,basepin)
    sample=next(i for i in inputs(finish) if isinstance(i,u.MaterialExpressionTextureSample))
    vi=inputs(sample)[0]
    uv=inputs(vi)[0]
    scale=1.0 if style in ('Round','Square') else 1.72 if 'Critters' in path else 1.47
    import re
    mapping=re.sub(r' / [0-9.]+', ' / %.2f'%(period*scale),uv.get_editor_property('code'))
    uv.set_editor_property('code',mapping)
    finish.set_editor_property('code','''
float light=clamp(1.08+(Cloth.r-.579)*4.7+(Cloth.b-.5)*1.65,.33,1.85);
float seam=smoothstep(.034,.54,Cloth.g);
''' + ('''
float bead=saturate((max(Pigment.r,max(Pigment.g,Pigment.b))-.018)*25.);
float3 floss=min(8.,.88+float3(.9,.64,.31)/(Pigment+.026));
return lerp(float3(1,1,1),lerp(light.xxx,floss,seam),bead);
''' if front else 'return lerp(light.xxx,float3(3.5,2.72,2.14),seam);'))
    ed.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log('Stitched '+path)
def cloth(coord):
    n=node('TextureSample',-500,410,texture=lib.load_asset(game+'Loom/T_LoomPetal'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    link(coord,n,'UVs')
    return n
exec((base/'Tools'/'refresh_soil.py').read_text().replace('T_Earth','T_GroveLawn'))
m=lib.load_asset(game+'Garden/M_SewnLawn')
ed.delete_all_material_expressions(m)
world=node('WorldPosition',-1600,450)
uv=custom(-1300,450,'Meadow knit','return P.xy / 2048.;',{'P':world},u.CustomMaterialOutputType.CMOT_FLOAT2)
# ambientCG Fabric034, CC0. Keep the pile soft so the route arrows remain legible.
felt=lib.load_asset(game+'Garden/T_Fabric034')
yarn=node('TextureSample',-500,410,texture=felt,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(uv,yarn,'UVs')
# A soft ground of wool with islands of warm exposed loam. Sample the pile at
# two scales so the meadow stays quiet at a distance and tactile when close.
broad=node('TextureSample',-520,0,texture=lib.load_asset(game+'Garden/T_Clay003'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(node('TextureCoordinate',-860,0,u_tiling=1.3,v_tiling=1.1),broad,'UVs')
stitches=node('TextureSample',-525,660,texture=lib.load_asset(game+'Loom/T_LoomTwill'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
link(uv,stitches,'UVs')
quilt=custom(0,0,'Felt nap and muted loam','''
float2 p=UV*.65;
float light=sin(p.x*.66+p.y*.51)+.45*cos(p.y*1.21-p.x*.53);
float grain=clamp(1.+.57*(Knit.r-.52),.88,1.13);
float3 moss=lerp(float3(.116,.238,.061),float3(.202,.333,.076),saturate(.43+.22*light+.7*(Clay.r-.5)));
float island=sin(p.x+.77*sin(p.y*1.32))+.82*cos(p.y*1.42+p.x*.72)+.25*sin(p.y*3.2-p.x);
float dirt=smoothstep(.76,1.96,island+1.3*(Clay.r-.52));
float knit=clamp(1.+.89*(Fibres.r-.58)+.47*(Fibres.b-.5),.83,1.16);
return lerp(moss,float3(.238,.18,.071),dirt*.71)*grain*knit;
''',{'UV':uv,'Clay':broad,'Knit':yarn,'Fibres':stitches},u.CustomMaterialOutputType.CMOT_FLOAT3)
glow=node('Multiply',430,250,const_b=690.)
link(quilt,glow,'A')
ed.connect_material_property(quilt,'',basepin)
ed.connect_material_property(glow,'',fillpin)
ed.recompile_material(m)
assert lib.save_loaded_asset(m,False)
path=game+'Loom/M_ThreadPortrait'
m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_ThreadPortrait',game+'Loom',u.Material,u.MaterialFactoryNew())
m.set_editor_property('material_domain',u.MaterialDomain.MD_UI)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
ed.delete_all_material_expressions(m)
face=node('TextureSampleParameter2D',-540,-130,parameter_name='Portrait',texture=lib.load_asset(game+'Nursery/T_IconCrowne000'))
thread=cloth(node('TextureCoordinate',-850,400,u_tiling=.74,v_tiling=.74))
icon=custom(0,0,'Embroidery on inventory art','''
float raised=clamp(1.12+(Wool.r-.579)*2.6+(Wool.b-.5)*1.25,.33,1.83);
float seam=smoothstep(.06,.53,Wool.g);
float eye=saturate((max(C.r,max(C.g,C.b))-.02)*18.);
return pow(saturate(lerp(C,lerp(C*raised,float3(.97,.81,.5),seam*.58),eye)),.70);
''',{'C':face,'Wool':thread},u.CustomMaterialOutputType.CMOT_FLOAT3)
assert ed.connect_material_property(icon,'',fillpin)
assert ed.connect_material_property(face,'A',u.MaterialProperty.MP_OPACITY)
ed.recompile_material(m)
assert lib.save_loaded_asset(m,False)
u.log('Stitched done')
