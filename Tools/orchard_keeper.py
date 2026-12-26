"""The orchard warden. Centimetre modelling and animation pivots shared with the field keeper."""
from pathlib import Path
import numpy as np
tools=Path(__file__).resolve().parent
exec((tools/'keeper_coat.py').read_text().split("sculpt('293748'")[0])
skin='d6895f';lit='eb9d6c'; bronze='ab5341'; wine='592d33';dark='242033'
jade='164343';fern='247064';saffron='ffbc56';copper='ae481e';ochre='e96f26';leather='532e2a'
shadow='526079'; ash='a4b4c9'; mist='d7e1ed'; silver='fff5df';ink='272639';teal='00b592'
parts=[]
# More radial samples on fabric, hat, fingers and cheeks. Preserve the UV palette.
base_piece=piece
def piece(c,p,rings,n=12,*args,**kw):
    base_piece(c,p,rings,max(12,round(n*1.5)),*args,**kw)

oldpart=part
# --stride exports the articulated coat, trousers and boots. Run
# the earlier shapes to keep palette indices identical to the existing loom.
import sys
stride_only='--stride' in sys.argv
def part(name,pivot):
    if name in ['Coat','Crest','Locks']:
        for v in verts:v.z+=max(0,min(.083,(.79-v.z)*.24))
    if name=='Boot':
        for v in verts:
            if v.z>.26:v.z+=(v.z-.26)*.38

    if stride_only:
        if name=='Coat':
            oldpart('Jacket',pivot)
        else:
            verts.clear(); inks.clear(); faces.clear()
        return
    oldpart(name,pivot)
    obj=bpy.data.objects['SM_Ranger'+name]
    obj.location=Vector(pivot)*.01
    if name=='Boot':obj.location.y=-.16
    parts.append(obj)
def sweep(c,points,w,h,n=8):
    # Flat tapered ribbons, broad across the silhouette
    start=len(verts)
    strand(c,points,w,n)
    for i,p in enumerate(points):
        for v in verts[start+n*i:start+n*(i+1)]:
            off=v-Vector(p)*.01
            v.x+=off.x*(h-1)
def arc(c,points,r):strand(c,points,[r]*len(points),6)
def petal(c,pts):
    if c not in palette:palette.append(c)
    off=len(verts)
    verts.extend([Vector(v)*.01 for v in pts])
    if (verts[off+1]-verts[off]).cross(verts[off+2]-verts[off]).x<0:faces.append(tuple(reversed(range(off,len(verts)))))
    else:faces.append(tuple(range(off,len(verts))))
    inks.append(palette.index(c))
# Long working vest flaring into side vents. Dark trousers, cross-body tool harness.
sculpt(ink,[(29,0,13,21),(39,0,16,25),(52,0,13,18)])
sculpt(jade,[(40,0,16,23),(53,0,13,18),(68,0,16,24),(79,0,18,30),(84,0,16,32),(90,-2,12,16)],20)
# Keep colour indices stable when the tails are emitted separately.
for colour in (fern,gold):
    if colour not in palette:palette.append(colour)
def coat_tail(k):
    sweep(fern,[(-3,18*k,57),(-5,22*k,46),(-9,27*k,30),(-20,29*k,16),(-29,32*k,13)],[4,8,9,6,.3],1.8)
    arc(gold,[(7,21*k,48),(4,30*k,30),(-14,32*k,17),(-29,32*k,13)],.94)
for k in [-1,1]:
    if not stride_only:coat_tail(k)
    for j in range(3):oval(gold,(15.8+j*.68,7*k,57+5*j),(1.15,1.3,1.25),n=6)
sculpt(skin,[(68,15,2,3),(78,12,7,14),(86,6,11,23),(91,2,11,16),(95,0,9,10),(108,0,9,9)],20)
for k in [-1,1]:
    strand(fern,[(-4,11*k,96),(6,16*k,89),(15,15*k,84),(18,9*k,76),(17,1*k,64)],[3,6,5,3,.8])
    arc(gold,[(5,13*k,92),(15,12*k,87),(19,7*k,78),(17,.3*k,64)],.82)
    strand(bronze,[(11,3*k,89),(12,8*k,89.5),(12,13*k,89)],[.1,.61,.18])
arc(leather,[(0,-9,94),(10,-9,93),(15,-6,89),(19,0,84),(15,6,89),(10,9,93),(0,9,94)],.72)
oval(gold,(19,0,83),(1.5,2.9,3.5),n=8)
oval(teal,(20,0,83),(1,1.95,2.6),n=8)
# Leather pruning belt, brass buckle and clipped seed satchel
sculpt(leather,[(42,0,17,25),(44,0,18,25),(50,0,17,22),(52,0,16,21)],20)
for z in (43,51):
    arc('a46035',[(17.6*cos(a),24*sin(a),z) for a in np.linspace(-1.38,1.38,14)],.8)
oval(gold,(18,0,47),(2,6,5),n=8);oval(jade,(19,0,47),(2,4,3),n=8)
oval('9a4928',(11,20,40),(8,8,10));oval('ce7338',(12,20,44),(9,8.5,5));oval(gold,(20,21,42),(1.7,1.5,1.5))
for i in range(2):rod(jade,(10,21,46),(8,26+5*i,55-i*3),1.2,2)
# Cross-body gardener's apron, double top stitching and a brass acorn clasp.
for k in (-1,1):
    for j in range(6):
        z=52+j*3
        rod(cream,(14.4+.17*(z-52),k*8,z),(14.7+.17*(z-52),k*8,z+1.5),.44,n=7)
    oval(copper,(7,k*22,51),(3,4,4))
    oval(gold,(10,k*22,51),(2,2,2))
part('Coat',(0,0,0))
# Tapered cheeks, eye socket undercut, chin. Face patches follow actual polygon facets.
head=[(97,10,6,5),(99,8,10.5,8),(106,4,15.3,15),(112,2,17.5,17.8),(116,1,18,18.5),(120,1,18.8,19),(128,0,18.4,18.7),(136,-2,15,16),(140,-2,10,12)]
sculpt(lit,head,48)
def front(y,z,dx=0):
    for l,r in zip(head,head[1:]):
        if l[0]<=z<=r[0]:
            t=(z-l[0])/(r[0]-l[0])
            def fx(s):
                _,x,rx,ry=s
                a=math.asin(min(1,abs(y)/ry))*48/tau
                i=int(a)
                f=lambda b:sin(b*tau/48)
                h=(abs(y)/ry-f(i))/max(.001,f(i+1)-f(i))
                return x+rx*((1-h)*cos(i*tau/48)+h*cos((i+1)*tau/48))
            return (fx(l)*(1-t)+fx(r)*t+dx,y,z)
    raise RuntimeError(z)
for k in [-1,1]:
    oval(skin,(2,17.5*k,110.7),(4,3.2,6.5),n=8)
    oval(bronze,(4,19*k,111),(2,1.8,3.8),n=7)
    def line(c,points,w,d=.21):strand(c,[front(y*k,z,d) for y,z in points],w)
    cut=[(3.4,114.45),(6,115.55),(9,116.24),(11,116.38),(13.7,116.8),(11,114),(8,113.2),(5,113.6)]
    for i in range(len(cut)):petal('fff2dc',[front(y*k,z,.32) for y,z in [(8.3,114.67),cut[i],cut[(i+1)%len(cut)]]])
    oval('184142',front(7.7*k,114.8,.46),(.58,1.93,1.75),(0,0,k*.42),n=12)
    oval('55c297',front(7.7*k,114.2,.91),(.31,1.19,.92),(0,0,k*.42),n=10)
    oval(ink,front(7.6*k,115,1.05),(.25,.76,1.10),(0,0,k*.42),n=9)
    oval('fffedf',front(7.1*k,115.4,1.27),(.14,.36,.34),n=8)
    line(dark,[(3.2,114.35),(6,115.72),(8,116.1),(10.5,116.36),(12.9,116.52),(14.7,117.6)],[.08,.46,.63,.64,.61,.06],.61)
    line(wine,[(4,113.8),(7,113),(10,113.3),(13,115.5)],[.05,.25,.29,.11],.48)
    line('47333a',[(2.5,118.5),(5,118.6),(9,120.1),(11.4,120.45),(15.4,119.4)],[.12,1.04,1.15,.97,.12],.51)
    line(bronze,[(12,109),(14,110.6),(16,112)],[.05,.36,.05],.19)
    if k<0:
        oval(gold,(4,-19,106.7),(1.65,1.7,1.75),n=8)
        strand(gold,[(4,-19,106),(4,-20,100),(4,-20,98)],[.5,1.5,.1])
strand(lit,[(19,0,117),(20.1,0,113),(21.9,0,110.35),(20,0,109.25)],[.7,1.3,1.8,1.5])
for k in [-1,1]:strand(bronze,[(21,0,109.1),(20,1.5*k,109.36),(19.2,2.3*k,109.7)],[.15,.46,.21])
strand(wine,[front(y,z,.38) for y,z in [(-6,106.8),(-4,105.65),(-1,105.1),(1,105.2),(4,105.5),(5.6,106)]],[.1,.47,.49,.43,.36,.12])
strand(skin,[front(y,z,.34) for y,z in [(-3,104.2),(-1,103.65),(1,103.61),(3,104)]],[.1,.68,.64,.1])
# Moonlight locks, swept off the back and over one lapel.
sculpt(ash,[(98,-8,9,13),(119,-7,15,20),(130,-5,20,21),(141,-4,17,16),(145,-5,11,11)])
for k in [-1,1]:
    strand(ash,[(2,k*12,137),(5,k*16,128),(4,k*17,117),(1,k*15,111)],[7,6,5,3])
for k in [-1,1]:
    strand(ash,[(12,4*k,133),(16,12*k,130),(11,17*k,119),(8,18*k,103),(14,20*k,94),(19,20*k,84)],[6,5,4,3,2.2,.15])
    strand(mist,[(14,3*k,133),(18,8*k,130),(16,14*k,123),(11,17*k,114),(10,18*k,103),(16,17*k,94),(21,14*k,84),(19,12*k,75 if k>0 else 81)],[5,5.4,4.7,3.6,3.5,3.1,2,.08])
    strand(silver,[(14,1*k,135),(21,7*k,130),(19,13*k,125),(13,17*k,116),(12,17*k,106)],[3.4,3.1,2.7,1.6,.12])
strand(silver,[(11,4,135),(21,2,131),(21,-4,126),(18,-11,120),(14,-13,113)],[4.4,3.3,2.9,1.5,.05])
# Folded russet hat; high brim at the front, forest band, faded stitches and a single calendula.
start=len(verts)
piece(copper,(0,0,0),[(-3,22),(-2,32),(0,36),(1,36),(2,34),(3,20)],36,(1,1.09,1))
piece(ochre,(0,0,0),[(1,34),(2.2,35),(3,31),(4,24),(5,21),(13,20),(19,15),(21,6)],36,(1,1.09,1))
piece(jade,(0,0,0),[(4,22),(5,22.8),(9,22),(10,21)],32,(1,1.09,1))
for i in range(36):
    a=tau*i/36
    cord(cream,(32*cos(a),35*sin(a),2.95),(32*cos(a+.09),35*sin(a+.09),2.95),.48)
for v in verts[start:]:
    v.z+=.017*sin(v.y*14)+.52*v.x
    v.x-=.05;v.z+=1.30
for j in range(7):
    a=j*tau/7
    oval('ffcd52',(8+3.8*cos(a),-23.6,149+3.8*sin(a)),(2.2,2.1,2.4),n=6)
oval('8b4020',(8,-25.7,149),(3.1,2.1,3.1),n=8)
for k in (-1,1):
    for y,z,r in [(10,111,.37),(12,110.6,.29),(11.5,112,.32),(8.8,110.4,.22)]:
        oval('a55239',front(k*y,z,.27),(.24,r,r),n=6)
    # Small hammered hoop.
    arc(gold,[(4+2.3*cos(a),k*19.4,105+2.8*sin(a)) for a in np.linspace(0,tau,17)],.56)
part('Face',(1,0,96))
for k in (-1,1):
    oval(lit,front(k*8,115,1.32),(1.3,6.5,2.45),(0,0,k*.49),n=16)
    strand(wine,[front(k*y,z,2.55) for y,z in [(3,114.7),(8,114.1),(13,115.6)]],[.13,.5,.1])
part('Lids',(1,0,96))
for i in range(9):
    y=(i-4)*4.65
    f=abs(i-4)
    hair=[(-5,y*.72,137),(-16,y,126),(-22+f*2,y*1.14,108),(-24+f*2,y*1.35+6,89),(-35+f*2,y*1.45+9,71),(-48,y*1.55+3,51+f*2),(-65-i%3*4,y*1.43-11,40+f*3.8)]
    strand([mist,ash,mist,silver,ash,silver,mist,ash,mist][i],hair,[4,6,6.4,6,5,3.9,.3])
    if i%2==0:strand(silver,[(x-4,y,z+2) for x,y,z in hair[:-1]],[1,3,3,2.5,2,.2])
for k in [-1,1]:
    strand(mist,[(-1,k*17,134),(-8,k*21,117),(-9,k*21,99),(-19,k*32,89),(-33,k*37,73),(-47,k*39,72)],[6,6,6,4.7,3,.18])
part('Locks',(-13,0,124))
# Joint origins are model centimetres. Axes mirror on import into Unreal.
for k in (-1,1):
    oval(fern,(0,31*k,79),(12,11,12),n=16)
    rod(cream,(0,31*k,79),(3,34*k,72),11,12,18)
    rod(gold,(2,33*k,75),(2.5,33.5*k,74),11.9,12,16)
    strand(lit,[(3,34*k,72),(5,36*k,67),(6,37*k,61),(7,38*k,55)],[9.8,9.5,8,6.8],16)
    oval(lit,(7,38*k,55),(7,7,7),n=12)
    part('Spade' if k<0 else 'Sleeve',(0,32*k,74))
    strand(lit,[(7,38*k,55),(11,40*k,53),(16,42*k,51),(22,45*k,49)],[6.45,8.2,7.2,5.8],16)
    rod(leather,(13,41*k,52),(23,46*k,48),8,6,16)
    for x,y,z,r in [(14,41.5,51.6,8.1),(21,45,48.8,6.85)]:
        rod(gold,(x,y*k,z),(x+1,(y+.5)*k,z-.4),r,r,16)
    oval(teal,(18,50*k,51),(2,1.5,2.6))
    part('BracerR' if k<0 else 'BracerL',(7,38*k,55))
    # Each finger curls over the grip. Separate thumb opposes the knuckles.
    oval(leather,(22,47*k,50),(6.4,8.1,6.6),n=16)
    for j in range(4):
        y=(41.8+j*3.65)*k
        reach=1. if j<3 else .82
        strand('82432c',[(23,y,52),(26,y,53),(30,y,51),(31,y,48),(29,y,48-3*reach),(26,y,45)],[2,2.05,2.05,1.95,1.8,1.42],12)
        oval('b86b3d',(30,y,50),(1.44,1.5,1.7),n=8)
    strand('9c5335',[(21,41*k,49),(24,39*k,49),(27,40*k,51),(28,43*k,52)],[3.3,3,2.8,2],14)
    part('PalmR' if k<0 else 'PalmL',(26,47*k,48))
# The top handle is the origin, shared with the right palm. A curved, fluted scoop.
rod(leather,(26,-61,48),(26,-33,48),3.3,n=18)
for y in (-61,-36):rod(gold,(26,y,48),(26,y+3,48),3.65,n=18)
rod('8b4d28',(26,-47,46),(26,-47,6),2.85,3.6,18)
rod(gold,(26,-47,11),(26,-47,6),4,4.2,16)
piece('a6c5c7',(26,-47,-15),[(0,1),(2,5),(6,10),(12,13),(21,13),(24,11),(25,4)],24,(.25,1,1))
strand('e2f6ea',[(26,-47,-14),(28,-47,-10),(29.4,-47,-1),(29,-47,7)],[.5,1,1.6,1.1])
part('Hoe',(26,-47,48))
rod(ink,(0,0,18),(0,0,43),10,11,16)
oval(ink,(0,0,20),(10,10,10),n=14)
part('Thigh',(0,0,39))
def shoe():
    oval(leather,(6,0,8),(18.5,10,8),n=16)
    piece(dark,(6,0,0),[(0,15),(1,18.5),(4,18.5),(5,17)],20,(1,.55,1))
def cuff():
    rod(leather,(0,0,6),(0,0,22),9,10.5,18)
    ring('894329',17,11.6,5);ring(gold,16,11.8,1.4)
def laces():
    for z in (9,12,15):rod(ochre,(10,-4,z),(10,4,z+1.1),.8)
shoe();cuff();laces()
part('Boot',(0,0,20))
if stride_only:
    # Reuse the sculpted vest panels and their original palette. Hang
    # each from the waist so it can clear the recovering heel.
    for k in (-1,1):
        coat_tail(k)
        for v in verts:v.z+=max(0,min(.083,(.79-v.z)*.24))
        oldpart('TailR' if k<0 else 'TailL',(-4,20*k,59))
    rod(ink,(0,0,21),(0,0,49),10,11,16)
    oval(ink,(0,0,23),(10,10,10),n=14)
    oldpart('Trouser',(0,0,45))
    # Overlapping rounded welt seals the bend when pushing off the toe.
    rod(leather,(0,0,6),(0,0,25),9,10.5,18)
    ring('894329',20,11.6,5);ring(gold,19,11.8,1.4)
    oval(leather,(0,0,8),(9.2,9.2,7.2),n=18)
    oldpart('Calf',(0,0,23))
    shoe();laces()
    oldpart('Shoe',(0,0,8))
    print('Stride parts exported')
    sys.exit(0)
hatRust=leather;hatCopper=copper;hatUmber=jade;hatLight=cream
# Sample the same Fabric034 swatch as the panels for the keeper's clothing.
code=(tools/'keeper_coat.py').read_text()
tex=bpy.data.images.load(str(out.parent/'Bench/T_Fabric034.jpg'))
tex.colorspace_settings.name='Non-Color'
buf=np.empty(len(tex.pixels),np.float32)
tex.pixels.foreach_get(buf)
grain=buf.reshape(tex.size[1],tex.size[0],4)[230:294,305:369,0]
exec(code[code.index('N=1024'):code.index('bpy.ops.wm.save_as_mainfile')].replace('loom=1+.095*np.sin((gx+gy)*1.15)+.065*np.sin((gx-gy)*.78)+.055*np.cos(gy*.5)','loom=np.clip(1+1.8*(grain-grain.mean()),.83,1.17)'))
img.pack()
meshmat=bpy.data.materials.new('Orchard colours')
meshmat.use_nodes=True
nodes=meshmat.node_tree.nodes
shader=nodes.get('Principled BSDF')
shader.inputs['Roughness'].default_value=.76
t=nodes.new('ShaderNodeTexImage')
t.image=img
meshmat.node_tree.links.new(t.outputs[0],shader.inputs['Base Color'])
for obj in parts:obj.data.materials.append(meshmat)
# Rigid bone weights keep woven seams and tool sockets intact.
for obj in parts[-2:]:
    obj.location.y=-.16
    b=obj.copy();b.location.y=.16
    bpy.context.collection.objects.link(b); parts.insert(0,b)
    break
boot=parts[-1];boot.location.y=-.16
b=boot.copy();b.location.y=.16;bpy.context.collection.objects.link(b);parts.append(b)
bpy.ops.object.select_all(action='DESELECT')
rig=bpy.data.armatures.new('OrchardFK')
actor=bpy.data.objects.new('OrchardFK',rig);scene.collection.objects.link(actor)
bpy.context.view_layer.objects.active=actor;actor.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
bones={}
for m in parts:
    name=m.name[9:].split('.')[0]
    if name in ('Boot','Thigh'):name+='R' if m.location.y<0 else 'L'
    bone=rig.edit_bones.new(name);bone.head=m.location;bone.tail=m.location+Vector((0,0,.1))
    bones[name]=(bone,m)
for name,(bone,m) in bones.items():
    parent={'BracerR':'Spade','BracerL':'Sleeve','PalmR':'BracerR','PalmL':'BracerL','Hoe':'PalmR','Lids':'Face','BootL':'ThighL','BootR':'ThighR'}.get(name,'Coat')
    if name!='Coat':bone.parent=bones[parent][0]
bpy.ops.object.mode_set(mode='OBJECT')
for name,(_,m) in bones.items():
    world=m.matrix_world.copy();m.parent=actor;m.parent_type='BONE';m.parent_bone=name;m.matrix_world=world
scene.render.fps=60
print('KEEPER RIG',list(bones),sum(len(f.vertices)-2 for m in parts for f in m.data.polygons))

# studio
def aim(o,point):
    o.rotation_euler=(Vector(point)-o.location).to_track_quat('-Z','Y').to_euler()
def key(loc,colour,power,size):
    bpy.ops.object.light_add(type='AREA',location=loc)
    o=bpy.context.object
    o.data.energy=power;o.data.color=colour;o.data.shape='DISK';o.data.size=size
    aim(o,(0,0,.96))
key((2,3.5,4.4),(1,.82,.59),375,3.3)
key((3,-2.5,2.1),(.75,.88,1),205,3.8)
key((-2,-.8,3.1),(1,.85,.55),340,2.4)
scene.world=bpy.data.worlds.new("Moss")
scene.world.color=(.17,.22,.24)
bpy.ops.mesh.primitive_plane_add(size=100,location=(0,0,-.001))
floor=bpy.data.materials.new('Forest');floor.use_nodes=True;floor.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.041,.096,.086,1)
bpy.context.object.data.materials.append(floor)
bpy.ops.object.camera_add(location=(5,-1.9,2.38))
cam=bpy.context.object;scene.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=1.94
aim(cam,(0,0,.807))
scene.render.engine='CYCLES'
scene.cycles.samples=12
scene.cycles.max_bounces=3
scene.cycles.use_denoising=True
scene.render.resolution_percentage=100
scene.render.resolution_x=820;scene.render.resolution_y=960
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.filepath=str(out.parents[1]/'Source/OrchardKeeper.png')
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'OrchardKeeper.blend'))
