"""Run in Blender background. Build original tiling relief swatches from real yarn.
No game mesh is loaded. Red = knit relief, green = hem thread, blue = soft nap.
The orthographic camera crops the centre repeat of an oversized swatch.
"""
import bpy as b, math
from math import sin,cos,tau
from pathlib import Path
dst=Path(__file__).resolve().parent/'Loom'
dst.mkdir(exist_ok=True,parents=True)
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=6
s.cycles.use_denoising=False
s.render.resolution_x=s.render.resolution_y=1024
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGB'
s.view_settings.view_transform='Raw'
s.render.film_transparent=False
s.render.threads_mode='FIXED'
s.render.threads=5
b.ops.object.camera_add(location=(0,0,9))
s.camera=b.context.object
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=16
def dye(label,hem=False):
    m=b.data.materials.new(label)
    m.use_nodes=True
    nodes=m.node_tree.nodes
    nodes.clear()
    def node(name,**args):
        n=nodes.new('ShaderNode'+name)
        for k,v in args.items():setattr(n,k,v)
        return n
    def plug(n,i,q):
        if isinstance(q,(int,float,tuple)):n.inputs[i].default_value=q
        else:m.node_tree.links.new(q,n.inputs[i])
    def mathop(op,a,b):
        n=node('Math',operation=op);plug(n,0,a);plug(n,1,b)
        return n.outputs[0]
    def mul(a,b):return mathop('MULTIPLY',a,b)
    def add(a,b):return mathop('ADD',a,b)
    g=node('NewGeometry')
    def noise(scale):
        n=node('TexNoise')
        plug(n,'Vector',g.outputs['Position'])
        plug(n,'Scale',scale);plug(n,'Detail',3.5);plug(n,'Roughness',.67)
        return n.outputs['Fac']
    light=node('VectorMath',operation='DOT_PRODUCT')
    plug(light,0,g.outputs['Normal']);plug(light,1,(-.36,.46,.81))
    ao=node('AmbientOcclusion',samples=3)
    plug(ao,'Distance',.43)
    grain=add(mul(noise(11.),.64),mul(noise(3.2),.36))
    relief=mul(add(.46,mul(light.outputs['Value'],.32)),add(.26,mul(ao.outputs['AO'],.74)))
    rgb=node('CombineXYZ')
    plug(rgb,0,add(mul(relief,.86),mul(grain,.21)) if label!='Piping' else mul(relief,.36))
    plug(rgb,1,add(.23,relief) if hem else 0.)
    plug(rgb,2,add(mul(grain,.84),mul(noise(1.3),.16)))
    em=node('Emission');plug(em,0,rgb.outputs[0])
    plug(node('OutputMaterial'),'Surface',em.outputs[0])
    return m
yarn=dye('Flax')
piping=dye('Piping')
edge=dye('Buttonhole floss',True)
b.ops.mesh.primitive_plane_add(size=21,location=(0,0,-.34))
b.context.object.data.materials.append(yarn)
def skein(name,size,mat):
    curve=b.data.curves.new(name,'CURVE')
    curve.dimensions='3D';curve.resolution_u=3
    curve.bevel_depth=size;curve.bevel_resolution=2
    curve.use_fill_caps=True
    o=b.data.objects.new(name,curve);s.collection.objects.link(o);o.data.materials.append(mat)
    def spin(points):
        sp=curve.splines.new('NURBS');sp.points.add(len(points)-1)
        for p,q in zip(sp.points,points):p.co=(*q,1)
        sp.order_u=min(3,len(points));sp.use_endpoint_u=True
    return o,spin
base,loop=skein('Interlocking stockinette',.184,yarn)
for j in range(-10,11):
    pts=[]
    for i in range(-10,10):
        for k in range(16):
            t=k/16
            pts.append((i+t+.208*sin(t*tau),j-.85*cos(t*tau),.148*cos(2*t*tau)+.045*sin(t*tau)))
    loop(pts)
for design in ('Petal','Twill','Bark','Round','Square'):
    body,welt=skein('Cord',.148,piping)
    hem,thread=skein('Stitches',.172,edge)
    def path(t,j):
        a=t*tau/16
        if design=='Petal':return j*8+1.85*sin(a)+.47*cos(2*a)-1.2
        if design=='Twill':return j*8+1.35*cos(a)+.32*sin(2*a)+1.8
        return j*8+.86*sin(2*a)+t+2.6
    edges=design in ('Round','Square')
    if edges:
        # Rounded hems for the seed cups and straight blanket stitching around hut plots.
        count=30 if design=='Round' else 52
        def point(t):
            if design=='Round':return 6.52*cos(t*tau),6.52*sin(t*tau)
            c=t*4
            a=6.91
            return [(a, a*(2*c-1)),(a*(3-2*c),a),(-a,a*(5-2*c)),(a*(2*c-7),-a)][int(c)%4]
        welt([(*point(i/(4*count)),.28) for i in range(4*count+1)])
        for i in range(count):
            thread([(*point((i+.5+.335*t)/count),.15+.48*(1-t*t)) for t in (-1,-.83,0,.83,1)])
    for j in ([] if edges else range(-2,3)):
        welt([(x/10,path(x/10,j),.295) for x in range(-95,96)])
        for i in range(-7,7):
            x=i*1.6
            if design=='Twill':
                for d in (1,-1):
                    thread([(x+t*.70,path(x+t*.70,j)+d*t*.45,.34+.18*(1-t*t)) for t in (-1,-.68,0,.68,1)])
            else:
                thread([(x+t*.52,path(x+t*.52,j)+.19*t,.15+.49*(1-t*t)) for t in (-1,-.82,0,.82,1)])
    s.render.filepath=str(dst/('T_Loom'+design+'.png'))
    b.ops.render.render(write_still=True)
    for o in (body,hem):b.data.objects.remove(o,do_unlink=True)
