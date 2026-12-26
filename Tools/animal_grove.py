"""A scale maquette for the animal grove. One shared atlas, six silhouettes."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=out.parent/'Sanctuary'
out.mkdir(exist_ok=True)
random.seed(725)
milk='fff1cf';ink='302031';rose='f69285';sun='ffc039';paw='663a30';green='367b47'
def ell(c,x,y,z,w,d,h,angle=0,n=10):
    oval(c,(x,y,z),(w,d,h),(0,angle,0),n)
def eyes(x,y,z,r=3.2,blush=True):
    for s in [-1,1]:
        ell(ink,s*x,y,z,r,r*.87,r*1.14)
        ell('fffefa',s*x-r*.26,y-r*.74,z+r*.55,r*.39,r*.35,r*.39,n=7)
        if blush:ell(rose,s*(x+3.4),y+1.5,z-4.1,3.3,2,1.62,s*.22,n=8)
def feet(c,w=12):
    for s in (-1,1):
        for y in (-12,11):ell(c,s*w,y,5,6,7.4,5)
def finish(k):
    save('SM_'+k)
    bpy.data.objects['SM_'+k].location=(len(bpy.data.objects)*.9,0,0)
# Mochi rabbit, one tipped ear.
feet('ebc9a3')
ell('efe0bc',0,6,19,20,23,18)
ell(milk,0,25,21,9,8,9)
for s in (-1,1):
    a=s*(.31 if s==1 else .69)
    ell(milk,13*s,-3,49,6.8,5.6,18,a)
    ell(rose,13*s,-6,51,4.4,3.5,13,a)
ell(milk,0,-12,28,22,19,18,n=14)
eyes(10,-27,36)
ell('ae574b',0,-30,32,2.2,2,1.7)
finish('Bunny')
# Cinder fox with white socks and a sweeping brush.
fire='e96227'
feet(paw)
ell(fire,0,5,18,17,21,16)
rod(fire,(5,17,17),(20,26,29),5,11)
rod(milk,(20,26,29),(23,19,44),11,.65)
for s in (-1,1):
    rod(paw,(s*13,-9,36),(s*20,-6,55),10,1)
    rod('ff9971',(s*13,-12,36),(s*20,-10,51),7,.6)
ell(fire,0,-13,29,23,17,18,n=12)
for s in (-1,1):ell(milk,9*s,-24,25,12,7,7,-s*.35)
ell(milk,0,-30,28,9,6,6)
ell(ink,0,-35,31,4,3,3)
eyes(10,-27,36,3.1,False)
finish('Fox')
# Buttercup chick
for s in (-1,1):ell('e17729',7*s,-6,3,6,8,3)
ell(sun,0,1,17,19,20,17)
for s in (-1,1):ell('ed8a21',s*17,4,22,7,12,10,-s*.38)
ell('ffdc52',0,-9,29,19,18,16,n=12)
for i,a in enumerate((-.4,.58)):ell('ffb218',i*5-2,-7,47,3.4,3,6-i*2,a)
eyes(8,-23,35,3)
rod('f17623',(0,-25,30),(0,-34,29),5,.5,6)
finish('Chick')
# Woolly lamb
feet(ink)
ell(milk,0,4,23,23,22,18)
for i in range(8):
    a=tau*i/8
    ell('ffefdb',16*cos(a),5+16*sin(a),26+3*sin(a),11,11,13)
ell('fff9e6',0,5,33,15,16,11)
for s in (-1,1):ell('58393c',s*19,-17,30,10,5,6,s*.42)
ell('53333a',0,-16,25,17,16,15)
for i in range(-1,2):ell(milk,i*8,-15,39-abs(i)*3,8,7,7)
for s in (-1,1):ell('eecb86',s*8,-28,31,4,3,4)
eyes(8,-30,31,2.8,False)
ell('bd8371',0,-31,24,6,4,4)
finish('Lamb')
# Piglet
feet('c76067')
ell('fb9185',0,6,19,20,23,17)
for s in (-1,1):
    rod('dc5961',(12*s,-11,32),(21*s,-10,44),8,2,7)
ell('ffa99f',0,-12,24,22,18,17,n=12)
eyes(11,-26,31,2.7,False)
ell('da5268',0,-29,26,9,6,6.5)
for s in (-1,1):ell('7a3244',3*s,-34,28,1.65,1.5,2,n=7)
for i in range(9):
    a=i*.72
    ell('f67787',5*cos(a),27,23+5*sin(a),2.1,2.4,2.1,n=6)
finish('Piglet')
# Blue duckling
ell('329da2',0,5,15,19,24,15)
ell(milk,0,-11,14,15,13,13)
for s in (-1,1):ell('216384',s*15,7,20,7,15,8,s*.2)
rod('2d5968',(0,19,18),(0,32,28),9,1,7)
ell('3db6a4',0,-13,32,17,16,16,n=12)
eyes(9,-25,37,3.2,False)
ell(sun,0,-31,29,9,10,3.5)
ell('216384',0,-7,46,4,5,6,-.58)
finish('Duck')
# Woodland floor. An irregular, feathered perimeter leaves the native meadow visible.
import numpy as np
trees=[(-348,298,185,77,0),(-243,358,235,86,1),(-393,185,141,55,2),(-104,392,162,55,0),
       (104,372,206,71,2),(213,394,132,46,0),(368,198,202,78,1),(414,89,137,58,0),
       (415,-108,170,53,2),(358,-326,121,47,0),(309,-376,140,56,1),
       (-407,-187,131,52,1),(-379,-295,148,53,2),(-316,-366,112,44,0)]
N=1024
Y,X=np.mgrid[-512:512,-512:512].astype('f')
rng=np.random.default_rng(348)
def noise(s):
    g=rng.normal(0,1,(s+1,s+1)).astype('f')
    q=np.arange(N)*s/N
    idx=q.astype(int)
    u=q-idx;u=u*u*(3-2*u)
    v=g[:,idx]*(1-u)+g[:,idx+1]*u
    return (v[idx]*(1-u[:,None])+v[idx+1]*u[:,None]).astype('f')
def ramp(d):
    a=np.clip(d,0,1)
    return a*a*(3-2*a)
fine=noise(187)
detail=noise(412)
fuzz=noise(43)
r=(abs(X)**3.05+abs(Y)**3.05)**(1/3.05)+12*noise(9)+6*fuzz+2*fine
shade=np.zeros_like(X)
for x,y,h,w,c in trees:
    shade+=np.exp(-((X-x-27)**2+(Y-y+7)**2)/(w*1.19)**2)
path=ramp((49+fuzz*5-abs(Y+13*np.sin(X*.02)))/37)*ramp((-X-164)/220)
light=np.clip(.6+.115*noise(9)+.09*noise(22)+.057*fuzz+.04*fine+.025*detail-.20*shade-.23*ramp((r-270)/168),0,1)
color=np.array([43,98,76])+light[:,:,None]**1.3*np.array([141,113,21])
color+=np.array([10,7,3])*noise(72)[:,:,None]
color=color*(1-.82*path[:,:,None])+np.array([194,155,84])*.82*path[:,:,None]
pixels=np.ones((N,N,4),dtype='f')
pixels[:,:,:3]=np.clip(color/255,0,1)
pixels[:,:,3]=ramp((485-r)/158)*.91
im=bpy.data.images.new('Woodland',N,N,alpha=True)
im.pixels.foreach_set(pixels.ravel())
im.filepath_raw=str(out/'T_Woodland.png');im.file_format='PNG';im.save()
mesh=bpy.data.meshes.new('Woodland')
mesh.from_pydata([(-5.12,-5.12,.018),(5.12,-5.12,.018),(5.12,5.12,.018),(-5.12,5.12,.018)],[],[(0,1,2,3)])
uv=mesh.uv_layers.new()
for i,p in enumerate([(0,0),(1,0),(1,1),(0,1)]):uv.data[i].uv=p
ob=bpy.data.objects.new('SM_Woodland',mesh);bpy.context.collection.objects.link(ob)
ob.select_set(True);bpy.context.view_layer.objects.active=ob
bpy.ops.export_scene.fbx(filepath=str(out/'SM_Woodland.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
ob.select_set(False)
# Swathes of anemones and shade-loving undergrowth.
def tuft(c,x,y,z,w,d,h,n=7):
    piece(c,(x,y,z),[(-.91,.38),(-.26,.98),(.42,.89),(.94,.34)],n,(w,d,h),rough=.13)
def bloom(x,y,z,size=1):
    for j in range(5):
        a=j*tau/5
        piece('fff9e9',(x+size*4*cos(a),y+size*4*sin(a),z),[(-1,2),(1.2,3.6)],5,(size,size,size))
    rod('ffcc37',(x,y,z),(x,y,z+2),2.4*size,2*size,5)
def bank(x,y,d,n):
    for i in range(n):
        a=tau*random.random();l=d*random.random()**.5
        p=x+cos(a)*l;q=y+sin(a)*l*.72
        h=random.uniform(6,12)
        tuft(random.choice(['366350','549351','71a544','518044','81af51']),p,q,h*.7,12,10,h,5)
        if random.random()<.52:bloom(p,q,h*1.7,random.uniform(.55,1.13))
for p,q,d,n in [(-345,295,82,49),(-192,376,72,36),(0,395,83,36),(178,348,71,38),(388,188,65,42),
                (391,-48,49,27),(331,-312,86,55),(-328,-332,82,57),(-396,-138,54,32),
                (-209,-77,34,12),(144,82,36,15),(45,-379,66,34),(-395,66,43,27),(62,239,24,9),(-68,177,46,19),(239,88,32,18),(-251,-189,33,14),(172,-279,49,25),(-8,-265,25,10),(-281,121,29,16)]:
    bank(p,q,d,n)
# Curving split rails tuck behind tree trunks.
def fence(t,z):
    return (432*math.copysign(abs(cos(t))**.65,cos(t)),427*math.copysign(abs(sin(t))**.65,sin(t)),z)
last=None
for j in range(37):
    a=pi+.065+j*(tau-.13)/36
    x,y,_=fence(a,0);z=38+random.uniform(-5,5)
    rod('834f31',(x,y,0),(x,y,z),6,5,7)
    rod('dda65c',(x,y,z-2),(x,y,z+3),6,4,7)
    if last:
        for h in (12,26):
            rod('a47547',(*last,h),(x,y,h),4,4,6)
    last=(x,y)
    if j%3:bank(x,y,29,8)
def lamp(x,y,z,s):
    rod('92522c',(x,y,z-20*s),(x,y,z-15*s),14*s,14*s,7)
    rod('ffdf86',(x,y,z-16*s),(x,y,z+3*s),13*s,12*s,7)
    ell('fff9e9',x,y,z-6*s,13.5*s,13.5*s,9*s,n=8)
    rod('206751',(x,y,z+2*s),(x,y,z+15*s),17*s,1*s,7)
    for i in range(4):
        a=tau*i/4;xx=x+11*s*cos(a);yy=y+11*s*sin(a)
        rod('824022',(xx,yy,z-16*s),(xx,yy,z+3*s),1.5*s,n=5)
for y in (-96,46):
    rod('714329',(-430,y,0),(-430,y,80),9,7,8)
    lamp(-430,y,94,1.13)
    bank(-427,y,26,7)
# Each tree forks below the crown and spreads toward the outside of the clearing.
palettes=[['215946','36764a','5a973d','8cbd48','b1d45a'],['285744','54833f','8fa935','bec947','e0de65'],['195452','267854','38a462','72bf5e','add863']]
for k,(x,y,h,w,c) in enumerate(trees):
    colors=palettes[c];dx=math.copysign(w*.26,x)
    p=(x+dx*.4,y,h*.42);q=(x+dx,y+10,h*.86)
    for i in range(6):
        a=tau*i/6
        rod('744533',(x,y,23),(x+cos(a)*32,y+sin(a)*32,2),10,2,6)
    rod('794735',(x,y,-1),p,w*.26,w*.15,9)
    rod('905736',p,q,w*.16,w*.07,8)
    # Miniature grove of living succulent stems. Broad scalloped rosettes
    # and lanterns frame the animals without hiding them behind tree crowns.
    for t in range(3):
        r=w*(.63-.11*t)
        for l in range(7):
            a=l*tau/7+k+t*.45
            z=h*(.79+.126*t)
            center=(q[0]+r*cos(a),q[1]+r*sin(a),z)
            oval(colors[t+1],center,(r*1.06,r*.44,r*.28),(0,-.22-t*.26,a),7)
            tip=(q[0]+1.65*r*cos(a),q[1]+1.65*r*sin(a),z+r*.32)
            rod(colors[t+2],(q[0]+.74*r*cos(a),q[1]+.74*r*sin(a),z+r*.23),tip,2.5,1.3,5)
    if k%3!=0:
        for l in range(5):
            a=l*tau/5
            ell(milk,q[0]+16*cos(a),q[1]+16*sin(a),h+19,13,13,9,n=6)
        ell(sun,q[0],q[1],h+26,15,15,12,n=8)
    if k in (0,4,6,11,12):
        px=x-math.copysign(w*.6,x)
        rod('583822',(px,y,h*.74),(px,y,h*.42),1.4,n=5)
        lamp(px,y,h*.43,.83)
# Spring pool, an asymmetric bank with lily flowers and reed clumps.
for z,s,col in [(2.7,1.11,'4a804b'),(4,1.04,'7eba63'),(5,.98,'277e73'),(6,.87,'45b8ac'),(6.5,.71,'56d1c6')]:
    piece(col,(291,275,z),[(-.75,1),(.4,.995)],24,(71*s,54*s,1))
    for i in range(48):
        a=tau*i/24
        verts[-48+i].x+=.13*math.sin(a*2+.45)*s
        verts[-48+i].y+=.056*math.sin(a*3)*s
for i in range(16):
    a=i*tau/16;x=291+73*cos(a)+13*sin(a*2+.45);y=275+56*sin(a)+5*sin(a*3)
    if i%5:tuft(random.choice(['bfa882','a29277','dccaac']),x,y,6,random.uniform(8,16),10,random.uniform(6,13))
    else:bank(x,y,17,5)
for x,y in [(261,296),(301,248),(315,303)]:
    ell('4e9652',x,y,8,14,11,1.3,n=8);bloom(x,y,12,1.14)
for i in range(12):
    x=350+random.uniform(-11,11);y=302+random.uniform(-18,18)
    rod(green,(x,y,4),(x+5,y,random.uniform(22,49)),3,.3,5)
for _ in range(145):
    x=random.uniform(-370,370);y=random.uniform(-370,370)
    if (x-291)**2+(y-275)**2<90**2:continue
    for k in range(3):
        a=tau*k/3
        rod(random.choice(['579245','b5d961','70a545']),(x,y,1),(x+7*cos(a),y+7*sin(a),random.uniform(7,15)),2.6,.3,4)
    if random.random()<.23:bloom(x,y,11,.9)
# Swags of seed lanterns follow the rails, leaving the west entrance clear.
# Reuse the animal palette so the critters still share one atlas.
original=len(palette)
for ax,ay,bx,by in [(-223,382,184,386),(-164,-391,160,-392),(382,-255,414,65)]:
    for xx,yy in ((ax,ay),(bx,by)):
        rod('714329',(xx,yy,0),(xx,yy,107),6,4,7)
        lamp(xx,yy,123,1.18)
    prev=(ax,ay,101)
    for k in range(1,17):
        t=k/16
        xx=ax+(bx-ax)*t;yy=ay+(by-ay)*t
        zz=101-32*4*t*(1-t)
        rod('583822',prev,(xx,yy,zz),1.65,n=5)
        if k in (3,8,13):
            rod('583822',(xx,yy,zz),(xx,yy,zz-12),1.3,n=5)
            lamp(xx,yy,zz-15,.89 if k!=8 else 1.06)
        prev=(xx,yy,zz)
# A small colony of spotted mushrooms beside the gate and spring.
for x,y in [(-367,-118),(-371,122),(214,333),(329,-209),(138,370)]:
    for j in range(3):
        a=j*2.4;s=1.12-j*.24
        px=x+cos(a)*19;py=y+sin(a)*16
        rod('fff1cf',(px,py,1),(px,py,19*s),5*s,4*s,7)
        piece(rose if j==1 else sun,(px,py,16*s),[(0,13),(6,12),(12,6),(13,2)],8,(s,s,s))
        for k in range(3):
            ell('fff9e9',px+6*s*cos(2*k),py+6*s*sin(2*k),27*s,2.5*s,2.5*s,1.7*s,n=5)
assert len(palette)==original
finish('Meadow')
# Palette texels sampled from cell centres on every mesh.
size=256
im=bpy.data.images.new('Sanctuary',size,size,alpha=False)
colors=[tuple((int(c[i:i+2],16)/255.)**2.2 for i in (0,2,4))+(1.,) for c in palette]
px=[]
for y in range(size):
    for x in range(size):
        ix=(15-y//16)*16+x//16
        px.extend(colors[ix%len(colors)])
im.pixels.foreach_set(px)
im.filepath_raw=str(out/'T_Sanctuary.png');im.file_format='PNG';im.save()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'AnimalGrove.blend'))
