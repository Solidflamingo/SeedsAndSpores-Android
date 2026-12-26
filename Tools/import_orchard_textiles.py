import unreal as u
from pathlib import Path
base=Path(u.Paths.project_dir()).resolve()

srcpath=base/'Tools'
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
game='/Game/Art/Gameplay/'
src=(srcpath/'import_loom.py').read_text()
exec(src[src.index('profiles='):src.index('for path,(style,period')])
for path,(style,period,relief,thread,nap) in profiles.items():
    if path.endswith('M_RangerLoom'): continue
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
    strength=.48 if 'Sanctuary' in path or 'Critters' in path else .65 if style in ('Twill','Bark') else .56
    finish.set_editor_property('code',f'''
float light=clamp(1.025+{strength}*((Cloth.r-.579)*3.6+(Cloth.b-.5)*1.21),.69,1.36);
float seam=smoothstep(.06,.54,Cloth.g)*.43;
''' + ('''
float bead=saturate((max(Pigment.r,max(Pigment.g,Pigment.b))-.018)*25.);
float3 floss=min(3.8,.96+float3(.58,.41,.19)/(Pigment+.059));
return lerp(float3(1,1,1),lerp(light.xxx,floss,seam),bead);
''' if front else 'return lerp(light.xxx,float3(3.5,2.72,2.14),seam);'))
    ed.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log('Stitched '+path)


from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()

src=base/'Tools'
exec((src/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
loom=(src/'import_loom.py').read_text()
exec(loom[loom.index('def node('):loom.index('def mark(')])
tex=asset(base.parent/'Exports/Garden/T_OrchardWear.png',True)
tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
tex.set_editor_property('srgb',False)
lib.save_loaded_asset(tex,False)
game='/Game/Art/Gameplay/'
basepin=u.MaterialProperty.MP_BASE_COLOR
fillpin=u.MaterialProperty.MP_EMISSIVE_COLOR
p=(src/'import_patchwork.py').read_text()
exec(p[p.index("m=lib.load_asset(game+'Garden/M_SewnLawn')"):p.index('broad=node(')])
broad=node('TextureSample',-520,0,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
coord=node('Multiply',-910,0,const_b=2048./39600.)
link(uv,coord,'A')
link(coord,broad,'UVs')
exec(p[p.index('stitches=node(',p.index('broad=node(')):p.index('quilt=custom(')])
quilt=custom(0,0,'Felt grass and exposed soil','''
float grain=clamp(1.+.57*(Knit.r-.52),.88,1.13);
float3 moss=lerp(float3(.105,.222,.049),float3(.209,.347,.084),saturate(.46+1.04*(Wear.g-.5)+.23*(Wear.b-.5)));
float3 dry=lerp(moss,float3(.29,.257,.083),smoothstep(.01,.83,Wear.r)*.67);
float3 loam=lerp(float3(.193,.106,.047),float3(.315,.195,.101),Wear.b);
float knit=clamp(1.+.81*(Fibres.r-.58)+.4*(Fibres.b-.5),.85,1.15);

float bare=smoothstep(.36,.94,Wear.r+.32*(Knit.r-.52));
float contact=1.-.125*saturate(1.-abs(bare-.69)*3.);
float lip=1.+.073*saturate(1.-abs(bare-.23)*4.);
float pile=grain*knit;
float fleck=clamp(1.+1.6*(Knit.r-.52),.82,1.18);
return lerp(dry*pile*lip,loam*fleck,bare*.96)*contact;
''',{'Wear':broad,'Knit':yarn,'Fibres':stitches},u.CustomMaterialOutputType.CMOT_FLOAT3)
exec(p[p.index('glow=node(',p.index('quilt=custom(')):p.index("path=game+'Loom/M_ThreadPortrait'")])
