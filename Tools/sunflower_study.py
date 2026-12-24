'''Blender exploratory sculpts. Run in background. No runtime assets are replaced.'''
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=tools.parents[1]/'Previews'
V=Vector
s=bpy.context.scene
cocoa='301d35';navy='362842';ochre='b85422';citrus='ffb525';honey='ffdc62';foam='fff1bb'
peat='57362d';mint='69bd52';fern='188363';lapis='195261';pink='ff8365';lime='afdd45'
gems=['e6d9ba','7ce563','fbc535','dc83ff','ff7839','fa3852']
def p(a,r,z=0):return V((r*cos(a),r*sin(a),z))
def bead(c,q,r):oval(c,q,(r,r,r),n=10)
def leaflet(c,start,end,w,roll=0):
    q=V(end)-V(start)
    rot=q.to_track_quat('Z','X')
    piece(c,start,[(0,.1),(q.length*.28,w*.78),(q.length*.53,w),(q.length*.8,w*.55),(q.length,.25)],8,(.4,1,1),rot)
def curve(c,points,r):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        rod(c,a,b,r,r*.92,8)
        if i:bead(c,a,r)
def pot(i,t):
    if i==0:
        piece(peat,(0,0,0),[(0,47),(8,51),(13,42)],24)
        for j in range(15):
            a=tau*j/15
            oval([fern,mint,lime][j%3],p(a,44,11),(10,13,5),(.28,0,a+.4),n=8)
    if i==1:
        piece(lapis,(0,0,0),[(0,32),(5,33),(19,47),(26,43)],18)
        ring('38b39f',17,47,5,n=18)
        ring(peat,24,40,3,n=18)
        for j in range(14):bead(foam,p(j*tau/14,40,14),2.6)
    if i==2:
        for j in range(12):
            a=tau*j/12
            rod(ochre,p(a,33),p(a,44,22),6,6,6)
        for j in range(4):
            ring(['9b4821','e88c32'][j%2],3+j*5,40+2*j,4,n=22)
        ring(peat,20,41,3,n=22)
    if i==3:
        piece('80402a',(0,0,0),[(0,49),(6,43),(24,39),(32,41)],10,rough=.07)
        for j in range(9):
            a=j*tau/9
            rod('a45a29',p(a,48,3),p(a,39,27),7,4,6)
            oval(mint,p(a,39,28),(7,12,5),(0,0,a),n=7)
        ring('e29d49',31,37,3);ring(peat,34,28,1)
    if i==4:
        piece('8c3d2a',(0,0,0),[(0,32),(19,46),(24,45)],9)
        ring('ef7440',21,49,7,n=9);ring(peat,28,40,1,n=9)
        for j in range(7):oval(cream,p(tau*j/7,39,13),(5,5,5),n=6)
    if i==5:
        piece('1a3449',(0,0,0),[(0,44),(5,48),(18,35),(22,42)],8)
        ring(gold,20,43,3,n=8);ring(lapis,23,35,2,n=8)
        for j in range(8):
            a=tau*j/8
            piece('297c79',p(a,40,17),[(-9,8),(8,8),(17,2)],5)
    ring(gems[t],2,50 if i in (0,3,5) else 42,3,n=32)
def kernel(o,r,t,face=True,turn=0,body=navy):
    o=V(o)
    R=Euler((turn,-.53,0)).to_matrix()
    def loc(a):return o+R@(V(a)*r)
    profile=[(-.90,.19),(-.8,.62),(-.52,.91),(-.1,1),(.41,.85),(.94,.46),(1.36,.08)]
    piece(body,o,[(z*r,w*r) for z,w in profile],16,(.88,1,1),R.to_quaternion())
    for a in ([1.13,-1.13,2.2,-2.2] if face else [0,.8,-.8,1.64,-1.64,2.35,-2.35]):
        spine=[loc((.88*(w+.012)*cos(a),(w+.012)*sin(a),z)) for z,w in profile]
        curve(honey if t>1 else foam,spine,r*.055)
    if face:
        for sign in [-1,1]:
            bead('150f20',loc((.83,sign*.39,-.09)),.145*r)
            bead('fff4df',loc((.95,sign*.39,-.04)),.046*r)
            oval(pink,loc((.71,sign*.58,-.32)),(.09*r,.145*r,.084*r))
        curve(foam,[loc((.85,-.12,-.27)),loc((.85,0,-.35)),loc((.85,.12,-.27))],.032*r)
    return loc((0,0,1.29))
def crest(q,t,side=1):
    for j in range(2+t//2):
        a=-.88+1.76*j/(1+t//2)

        leaf=V((-4,27*sin(a)*side,8+21*cos(1.6*a)))*(.71+.08*t)
        leaflet(lime if j%2 else mint,q,q+leaf,7)
def specimen(i,t):
    pot(i,t)
    a=.65+.07*t
    h=41+10*t
    if i==0:
        q=V((0,0,h))
        curve(fern,[(0,0,9),(0,-10,h*.46),q],6)
        for j in range(5):
            b=j*tau/5
            leaflet(fern if j%2 else mint,(0,0,11),p(b,35,h*.57),11)
        top=kernel(q,32*a,t)
        crest(top,t)
        if t>=2:
            for j in range(3+t):
                b=j*tau/(3+t)
                leaflet(citrus if j%2 else honey,q+V((0,0,-15)),q+p(b,39*a,-4),10)
    elif i==1:
        q=V((1,13,h+5));top=kernel(q,26*a,t,False,.13)
        points=[V((0,13-42*sin(u*pi*.65),26+(h+53)*sin(u*1.75))) for u in [j/10 for j in range(11)]]
        points[0]=V((0,-8,23))
        points.extend([top+V((0,-10,14)),top])
        curve(fern,points,4.1)
        for j in range(4+t):
            b=tau*j/(4+t)
            leaflet(honey if j%2 else citrus,top,top+p(b,29*a,-19*a),9)
        for j in range(2+t//2):
            q=points[j+1]
            leaflet(mint if j%2 else lime,q,q+V((3,(-1)**(j+1)*29,16)),10)
        if t>1:
            for j in range(t-1):
                q=points[6+j]
                rod(gold,q,q+V((2,0,-12)),1)
                bead(citrus,q+V((2,0,-14)),4)
    elif i==2:
        q=V((0,0,h+9))
        curve(mint,[(0,0,19),(-6,11,32),q],4)
        kernel(q,26*a,t,True,-.22)
        for sign in [-1,1]:
            for j in range(1+t//2):
                start=q+V((-5,11*sign,-6))
                tip=start+V((-13,(30+j*4)*sign,42-17*j))*a
                leaflet(honey if j%2 else citrus,start,tip,12)
                rod(foam,start,tip,1.8)
            e=q+V((1,sign*20,39))*a
            rod(cocoa,q,e,1.8);bead(honey,e,5)
            for j in range(3):leaflet(mint if j%2 else fern,(0,0,19),(j*9,sign*(24+j*5),39-j*5),8)
    elif i==3:
        q=V((0,0,h+19))
        piece(peat,(0,0,31),[(0,12),(h-20,7)],8)
        kernel(q,29*a,t,False,0,'23273d')
        for j in range(5+t):
            b=j*tau/(5+t)
            u=V((0,0,34))
            end=q+p(b,39*a,(-13 if j%2 else 1)*a)
            mid=u.lerp(end,.58)+p(b,10)
            curve(ochre,[u,mid,end],5)
            leaflet(lime if j%2 else fern,mid,end+p(b,3,14),9)
            if t>2:bead(honey,end,4)
        bead(citrus,q+V((21*a,0,4)),6*a)
    elif i==4:
        for side in [-1,1]:
            q=V((0,side*20*a,h+9+side*11))
            curve(fern,[(0,-side*13,24),(0,0,h*.59),q],5)
            top=kernel(q,19*a,t,True,-side*.53,navy if side>0 else '63364a')
            crest(top,t,side)
            for j in range(2+t//2):
                start=V((2,0,25+j*3))
                leaflet(lime if j%2 else mint,start,start+V((0,side*(38-j*4),14+j*7)),9)
    else:
        q=V((0,0,h+17))
        kernel(q,24*a,t,False,.1,'19283d')
        for j in range(3+t//2):
            b=tau*j/(3+t//2)
            leaf=V((0,0,25))
            leaflet(fern,leaf,leaf+p(b,33,21),11)
        for j in range(6+t*2):
            b=tau*j/(6+t*2)
            end=q+V((-14*cos(b),sin(b)*42,cos(b)*39))
            leaflet(citrus if j%2 else honey,q.lerp(end,.71),end,5)
        for j in range(2+t//2):
            bead(foam,q+p(j*2.4,34,-19+8*j),3.3)
    mesh=bpy.data.meshes.new('Seed')
    mesh.from_pydata(verts,[],faces);mesh.update()
    ob=bpy.data.objects.new(names[i]+' '+str(t+1),mesh);bpy.context.collection.objects.link(ob)
    for c in palette:
        m=bpy.data.materials.get(c) or bpy.data.materials.new(c)
        m.diffuse_color=tuple((int(c[j:j+2],16)/255)**2.2 for j in (0,2,4))+(1,)
        mesh.materials.append(m)
    for f,c in zip(mesh.polygons,inks):f.material_index=c
    verts.clear();faces.clear();inks.clear()
    return ob
names=['Pip','Sun lantern','Honeywing','Briar heart','Twins','Eclipse']
models={(i,t):specimen(i,t) for i in range(6) for t in range(6)}
s.render.engine='CYCLES';s.cycles.samples=6;s.cycles.use_denoising=True
s.world=bpy.data.worlds.new('Sky');s.world.color=(.43,.53,.58)
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=55,location=(0,0,-.02))
m=bpy.data.materials.new('Ground');m.diffuse_color=(.032,.095,.075,1);bpy.context.object.data.materials.append(m)
bpy.ops.object.light_add(type='SUN',location=(6,-3,7))
sun=bpy.context.object;sun.rotation_euler=(-sun.location).to_track_quat('-Z','Y').to_euler()
sun.data.energy=3.8;sun.data.angle=.22
bpy.ops.object.light_add(type='AREA',location=(1,0,7))
bpy.context.object.data.energy=580;bpy.context.object.data.shape='DISK';bpy.context.object.data.size=6
bpy.ops.object.camera_add(location=(14,0,14))
cam=s.camera=bpy.context.object;cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
font=bpy.data.fonts.load(str(tools.parent/'Content/Data/Type/BreeSerif.ttf'))
ink=bpy.data.materials.new('Label');ink.diffuse_color=(1.,.83,.48,1)
def label(msg,x,y,size):
    bpy.ops.object.text_add(location=(-y*1.414,x,.025))
    item=bpy.context.object;item.rotation_euler=cam.rotation_euler;item.visible_shadow=False
    tx=item.data;tx.body=msg;tx.align_x='CENTER';tx.align_y='CENTER';tx.size=size;tx.font=font;tx.materials.append(ink)
for m in bpy.data.materials:
    m.use_nodes=True
    shader=m.node_tree.nodes.get('Principled BSDF')
    if shader:
        shader.inputs['Base Color'].default_value=m.diffuse_color
        shader.inputs['Roughness'].default_value=.53
def image(file,w,h,span):
    cam.data.ortho_scale=span;s.render.resolution_percentage=100;s.render.resolution_x=w;s.render.resolution_y=h
    s.render.filepath=str(out/(file+'.png'))
    bpy.ops.render.render(write_still=True)
for (i,t),ob in models.items():
    ob.hide_render=t!=4
    ob.location=((i//3-.5)*2.58+.46,(i%3-1)*1.77,0)
    if t==4:label(str(i+1)+'   '+names[i],ob.location.y,-ob.location.x*.707-.505,.167)
image('Sunflower-choices',1620,1240,5.52)
for ob in list(s.objects):
    if ob.type=='FONT':ob.hide_render=True
for (i,t),ob in models.items():
    ob.hide_render=False
    ob.location=((i-2.5)*2.32+.46,(t-2.5)*1.54+.50,0)
    if t==0:label(str(i+1),-4.6,-ob.location.x*.707+.21,.37)
for t,name in enumerate(('Common','Uncommon','Rare','Epic','Mythic','Ancient')):
    label(name,(t-2.5)*1.54+.50,5.14,.218)
image('Sunflower-growth',2080,2200,11.36)
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'Sunflower concepts.blend'),compress=True)