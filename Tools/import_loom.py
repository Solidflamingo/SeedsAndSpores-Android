"""Attach the baked Blender loom swatches in object space. Run as an Unreal Python commandlet.
Bake with blender -b -P Tools/author_loom.py first. Geometry, collision, animation, UV0,
translucency and palette lookups stay intact. Already treated materials are skipped on a repeat import.
"""
import unreal as u
from pathlib import Path
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
base=Path(u.Paths.project_dir()).resolve()
game='/Game/Art/Gameplay/'
dst=game+'Loom'
swatches={}
for key in ['Petal','Twill','Bark','Round','Square']:
    path=base/'Tools'/'Loom'/('T_Loom'+key+'.png')
    t=u.AssetImportTask()
    t.filename=str(path)
    t.destination_path=dst
    t.automated=True
    t.replace_existing=True
    t.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex=lib.load_asset(dst+'/'+path.stem)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('never_stream',False)
    lib.save_loaded_asset(tex,False)
    swatches[key]=tex
# centimetres per repeat, relief, seam, nap. A softer, fine pile on faces and wildlife.
profiles={
'Nursery/M_KernelPalette':('Petal',78,1.46,.82,.66),
'Sprouts/M_Buds':('Petal',143,1.49,.76,.61),
'GrovePests/M_Critters':('Bark',73,1.39,.72,.72),
'Garden/M_RangerLoom':('Twill',128,1.16,.78,.70),
'Garden/M_RootPaint':('Square',256,1.28,.71,.76),
'Garden/M_Foliage':('Round',133,1.29,.75,.62),
'Garden/M_QuiltGarden':('Petal',161,1.06,.53,.56),
'Garden/M_QuiltBorder':('Bark',215,.81,.33,.54),
'Garden/M_MythicSoil':('Round',133,1.29,.75,.62),
'Edging/M_Border':('Bark',199,1.34,.65,.65),
'Sanctuary/M_Sanctuary':('Petal',82,1.42,.69,.74),
'Sanctuary/M_SanctuaryFade':('Petal',82,1.42,.69,.74),
'Sanctuary/M_Woodland':('Petal',281,.75,.29,.6),
'Garden/M_BurrowLoam':('Bark',217,.86,.25,.68),
'Garden/M_Earth':('Bark',212,.7,.27,.6),
'Garden/M_Grove':('Twill',172,1.2,.48,.72),
'BotanicalFX/M_Botany':('Petal',78,1.09,.47,.5),
'HeartTree/M_HeartTree':('Twill',204,1.35,.77,.76)
}
def node(cls,x,y,**kw):
    o=ed.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,y)
    assert o,cls
    for k,v in kw.items():o.set_editor_property(k,v)
    return o
def link(a,b,p='',out=''):
    assert ed.connect_material_expressions(a,out,b,p),(a.get_name(),b.get_name(),p)
def custom(x,y,label,code,inputs,otype):
    pins=[]
    for pin in inputs:
        aux=u.CustomInput()
        aux.set_editor_property('input_name',pin)
        pins.append(aux)
    c=node('Custom',x,y,description=label,code=code,output_type=otype,inputs=pins)
    for pin,n in inputs.items():link(n,c,pin)
    return c
def mark(prop,orig,kind):
    last=ed.get_material_property_input_node(m,prop)
    if not last:return
    if last.get_editor_property('desc')=='Loom '+kind:return
    dest=node('Multiply',680,300 if kind=='Fill' else 0,desc='Loom '+kind)
    link(orig,dest,'A')
    link(finish,dest,'B')
    assert ed.connect_material_property(dest,'',prop)
basepin=u.MaterialProperty.MP_BASE_COLOR
fillpin=u.MaterialProperty.MP_EMISSIVE_COLOR
for path,(style,period,relief,thread,nap) in profiles.items():
    m=lib.load_asset(game+path)
    assert m,path
    front=ed.get_material_property_input_node(m,basepin)
    fill=ed.get_material_property_input_node(m,fillpin)
    assert fill,path
    # Tilt the loom toward the game camera. No time or screen position in the UVs.
    # The vertex interpolator avoids per-pixel matrix operations and stays local on instances.
    mapping='return float2(dot(P,float3(.31,.952,.13)),dot(P,float3(.82,-.27,-.68))) / '+str(float(period))+' + float2(.419,.674);'
    if 'Woodland' in path or 'Loam' in path or 'Earth' in path:
        mapping='return P.xy / '+str(float(period))+';'
    if style in ('Round','Square'):
        # The pad vertices are centred on the origin. Rise tilts the upper part of
        # the model, while the hem stays flush with the flat soil.
        mapping='return (P.xy + max(P.z-17.,0.)*float2(.23,-.52)) / '+str(float(period))+' + .5;'
    shader=f"""
float raised = (Cloth.r-0.579)*{relief:.4f};
float wool = (Cloth.b-0.5)*{nap:.4f};
float light = clamp(1.055+raised*1.92+wool*1.4,0.37,1.77);
float seam = saturate((Cloth.g-.052)*{(thread*1.76):.4f});
"""
    if fill.get_editor_property('desc')=='Loom Fill':
        u.log('Loom: already applied '+path)
        continue
    if 'M_Quilt' in path:
        # Replace the previous world-space weave, so moving scenery carries its own yarn.
        ed.delete_all_material_expressions(m)
        border=path.endswith('Border')
        front=node('TextureSample',-680,0,texture=lib.load_asset(game+('Edging/T_Border' if border else 'Garden/T_Foliage')))
        fill=node('Multiply',-260,310,const_b=950. if border else 690.)
        link(front,fill,'A')
        assert ed.connect_material_property(front,'RGB',basepin)
        assert ed.connect_material_property(fill,'',fillpin)
    pos=node('PreSkinnedPosition',-1580,800)
    uv=custom(-1320,800,'Cut on the bias',mapping,{'P':pos},u.CustomMaterialOutputType.CMOT_FLOAT2)
    vi=node('VertexInterpolator',-1030,800)
    link(uv,vi)
    yarn=node('TextureSample',-760,800,texture=swatches[style],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    link(vi,yarn,'UVs')
    params={'Cloth':yarn}
    if front:
        # Mix honey-coloured floss into the lit surface and matching shadow fill.
        # Suppress thread on dark eye beads and preserve the bright tips of petals.
        shader+='''
float eye = saturate((max(Pigment.r,max(Pigment.g,Pigment.b))-.033)*12.);
float3 gold = min(float3(7,6,4),.94+float3(.64,.44,.20)/(Pigment+.028));
return lerp(float3(1,1,1),lerp(light.xxx,gold,seam),eye);'''
        params['Pigment']=front
    else:
        shader+='return lerp(light.xxx,float3(3.5,2.72,2.14),seam);'
    finish=custom(-310,800,'Loom '+style,shader,params,u.CustomMaterialOutputType.CMOT_FLOAT3)
    if front:mark(basepin,front,'Surface')
    mark(fillpin,fill,'Fill')
    ed.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log('Loom: '+path)
u.log('Loom: done')
