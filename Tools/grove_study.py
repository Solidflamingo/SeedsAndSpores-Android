"""Blender study. Seed characters grow into distinct botanical defenses."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('def save(')[0])
root=tools.parents[1]
scene=bpy.context.scene
def pos(a,r,z):return (r*cos(a),r*sin(a),z)
def leaf(o,a,l,w,h,c):
    piece(c,o,[(0,1),(.28*l,.71*w),(.58*l,w),(.81*l,.75*w),(l,.3)],7,(.28,1,1),(0,h,a),.07)
def soil(i):
    ring('20332c',-12,66,8,n=32)
    ring('714024',-6,62,7,n=32)
    ring('532a21',-1,56,4,n=32)
    for j in range(25):
        a=j*tau/25
        oval(random.choice(['6e9836','346645','7b5034','3a7439']),pos(a,54,3),(6,10,4),(0,0,a+.2),7,.18)
def save(name,i):
    m=bpy.data.meshes.new(name)
    m.from_pydata(verts,[],faces)
    for c in palette:
        mat=bpy.data.materials.get(c) or bpy.data.materials.new(c)
        mat.diffuse_color=tuple((int(c[k:k+2],16)/255)**2.2 for k in (0,2,4))+(1,)
        mat.use_nodes=True
        node=mat.node_tree.nodes.get("Principled BSDF")
        node.inputs['Base Color'].default_value=mat.diffuse_color
        node.inputs['Roughness'].default_value=.76
        m.materials.append(mat)
    for f,id in zip(m.polygons,inks):f.material_index=id
    ob=bpy.data.objects.new(name,m)
    bpy.context.collection.objects.link(ob)
    ob.location=((i%3-1)*1.88,(.5-i//3)*1.84,0)
    verts.clear();faces.clear();inks.clear()
def eyes(y,z,w):
    for a in (-1,1):
        oval('391329',(w*a,y,z),(3.1,2.3,5.3))
        oval('fff1c2',(w*a+1,y-1.85,z+2),(1.2,1.2,1.3))
    for a in (-1,1):oval('ff7251',(w*a*1.5,y+2,z-5),(3,1.8,1.6))
soil(0)
piece('fd8131',(0,0,0),[(3,7),(16,17),(33,24),(42,22),(47,14),(48,3)],14,rough=.04)
eyes(-21,34,9)
for j in range(3):
    leaf((0,0,47),j*2.45,27+6*j,9,.55+j*.18,['94ce3c','53a436','247441'][j])
for x,z in [(5,21),(-5,15)]:rod('b75029',(x-5,-z*.87,z),(x+4,-z*.87,z),1.2)
save('Carrot pip',0)
soil(1)
for j in range(12):leaf(pos(j*.524,7,2),j*.524,48,13,1.15,['297344','6fbc34'][j%2])
for j in (1,2,0):
    a=j*tau/3-1.1
    b=Vector(pos(a,13,11))
    n=Vector((cos(a),sin(a),1.08)).normalized()
    rod('ed541b',b,b+n*47,6,18)
    for z,r,c,h in [(17,11,'ffb129',4),(36,17,'ff8c21',9),(44,18,'ffd147',6),(50,13,'932c21',.8),(51,9,'421528',1)]:rod(c,b+n*z,b+n*(z+h),r)
    for k in range(3):leaf(b+n*33,a+k*.8-.8,24,6,.22+k*.13,'70b930')
save('Carrot volley',1)
soil(2)
for j in range(10):
    a=j*tau/10
    rod('773826',pos(a,48,4),(0,0,39),4,16)
piece('9e5429',(0,0,1),[(0,26),(30,13),(52,21),(63,13)],9,rough=.19)
for j in range(7):
    a=j*tau/7
    p=pos(a,33,55+6*(j%2))
    rod('7f4627',(0,0,32),p,11,6)
    oval('28563b',p,(26,24,19),n=9,rough=.13)
    oval(['78ad25','488837','96b834'][j%3],Vector(p)+Vector((1,1,12)),(24,24,19),n=9,rough=.16)
    ac=Vector(pos(a,49,p[2]-9))
    oval('e98b24',ac,(8,8,12))
    oval('803d24',ac+Vector((0,0,7)),(10,10,7))
oval('a0ce2e',(0,0,83),(32,33,20),rough=.15)
for i in range(6):leaf((0,0,93),i*tau/6,27,9,.85,'ffce48')
save('Acorn bastion',2)
soil(3)
for j in range(9):leaf((0,0,4),j*tau/9,57,13,1.22,'278a79' if j%2 else '6ac747')
for i in range(4):
    a=tau*i/4+.4
    p=Vector(pos(a,33,57+i*9))
    rod('206f62',(0,0,0),p,5,3)
    piece('6352c4',p,[(-32,22),(-27,20),(-8,14),(0,8),(4,1)],12,rough=.07)
    for j in range(6):
        b=tau*j/6
        oval('9f85ff',p+Vector(pos(b,14,-27)),(9,10,7),(0,0,b))
    oval('60e9ff',p+Vector((0,0,-35)),(7,7,10))
    for j in range(4):leaf(p,a+j*tau/4,17,6,1.78,'58bb88')
save('Frost bells',3)
soil(4)
for j in range(10):leaf((0,0,4),j*.628,57,17,1.02,'296945' if j%2 else '84b525')
for i in range(5):
    x,y,z=pos(i*tau/5,24,27)
    oval('bb243e',(x,y,z),(15,16,20))
    for a in range(3):leaf((x,y,z+12),a*tau/3,17,7,1.37,'609731')
for j in range(8):
    a=j*tau/8
    leaf((0,0,26),a,55,19,.91,'ff3b36')
    leaf((0,0,40),a+.25,38,13,.92,'ff8845')
oval('482140',(0,0,65),(21,21,15))
for i in range(14):oval('ffe355',pos(tau*i/14,18,76),(3,3,6))
save('Pepper bloom',4)
soil(5)
for j in range(5):
    a=tau*j/5
    x,y,z=pos(a,32,29+j%2*12)
    rod('af8476',(x*.7,y*.7,0),(x,y,z),11,6)
    piece('773aab',(x,y,z),[(-5,22),(0,23),(9,14),(15,3)],13)
    for k in range(6):oval('eabfff',Vector((x,y,z))+Vector(pos(k*tau/6,13,8)),(3,3,2))
rod('ffc88c',(0,0,4),(0,0,57),17,9)
piece('9041cb',(0,0,54),[(-5,36),(2,33),(19,24),(28,6)],17,rough=.07)
ring('60ffe1',48,36,5)
for i in range(9):
    a=i*tau/9
    oval('f4bcff',pos(a,24,71),(4,6,4),(0,0,a))
    oval('a3ffdc',pos(a,51,48+i%3*8),(2,2,3))
save('Lantern caps',5)
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.15))
bpy.context.object.data.materials.append(bpy.data.materials['20332c'])
bpy.ops.object.camera_add(location=(0,-9,11.5))
cam=scene.camera=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=5.55
cam.rotation_euler=(Vector((0,0,.36))-cam.location).to_track_quat('-Z','Y').to_euler()
scene.render.engine='CYCLES';scene.cycles.samples=5;scene.cycles.use_denoising=True
scene.world=bpy.data.worlds.new('Grove');scene.world.color=(.46,.58,.65)
for loc,c,e in [((-4,-3,7),(1,.82,.53),670),((3,2,4),(.67,.9,1),380)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    l=bpy.context.object;l.data.energy=e;l.data.color=c;l.data.shape='DISK';l.data.size=4
    l.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler()
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.resolution_x=1200;scene.render.resolution_y=740;scene.render.resolution_percentage=100
scene.render.filepath=str(root/'Previews'/'Grove study.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'Grove study.blend'))
bpy.ops.render.render(write_still=True)
