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
yarn=cloth(uv)
old=node('TextureSample',-520,0,texture=lib.load_asset(game+'Garden/T_GroveLawn'))
link(node('TextureCoordinate',-860,0,u_tiling=10.,v_tiling=10.),old,'UVs')
quilt=custom(0,0,'Curved running stitch and overlapping fabric panels','''
float2 q=UV*.293;
q+=.115*sin(q.yx*4.+float2(.7,1.5))+.055*sin(q.yx*7.5+q.xy*2.);
float2 d=abs(frac(q)-.5);
float edge=.5-max(d.x,d.y);
float along=(d.x>d.y)?q.y:q.x;
float pitch=abs(frac(along*32.)-.5);
float dash=1.-smoothstep(.26,.4,pitch);
float seam=1.-smoothstep(.0015,.0055,abs(edge-.009));
float weight=saturate(1.6-32.*fwidth(edge));
float nap=clamp(1.045+(Knit.r-.579)*1.86+(Knit.b-.5)*.93,.49,1.53);
float variation=frac(dot(floor(q),float2(.353,.687)));
float3 color=Grass*lerp(float3(.76,1.,.84),float3(1.13,1.07,.69),variation)*nap;
float loam=smoothstep(.01,.17,Grass.r-Grass.g);
color=lerp(color,Grass*float3(.96,.90,.89)*nap,loam);
color*=1.-.27*weight*(1.-smoothstep(0.,.016,edge));
return lerp(color,lerp(float3(.48,.63,.24),float3(.86,.53,.28),loam),weight*seam*dash*.43);
''',{'UV':uv,'Grass':old,'Knit':yarn},u.CustomMaterialOutputType.CMOT_FLOAT3)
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
