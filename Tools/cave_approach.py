"""Blender build for the dry fan and collapsed paving at the Sidewinder mouth."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
exec((root/'Tools/worktable.py').read_text().split('# Woven gingham')[0])
random.seed(27122)
# Rolled irregular edges following seven 1/2/3/3/3/2/1-cell rows.
def blend(t):
    t=max(0,min(1,t))
    return t*t*(3-2*t)
def reach(y):
    return 3.50-blend((abs(y)-1.14)/.72)-blend((abs(y)-2.14)/.72)
def pos(x,y,z):return Vector((128*x,128*y,z))
for i in range(141):
    y=i*.05-3.5
    width=reach(y)+.037*sin(12*y)+.016*cos(31*y)
    for j in range(13):
        t=j/12
        x=.41+(width-.41)*t
        h=2.65+min(1,(3.5-abs(y))*10,(1-t)*9)*(.9+.37*sin(7*x+5*y)+.42*sin(13*y-2*x))
        verts.append(.01*pos(x,y,h))
        if i*j:
            k=len(verts)-1
            face((k-14,k-13,k,k-1),'783f24')
save('SM_BarrenFan')
soil=bpy.data.objects['SM_BarrenFan']
for loop in soil.data.loops:
    x,y,z=soil.data.vertices[loop.vertex_index].co
    soil.data.uv_layers.active.data[loop.index].uv=(.31+x*.114,.5+y*.099)
soil.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(out/'SM_BarrenFan.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
soil.select_set(False)
def rubble(x,y,z,r):
    piece(random.choice(('40251e','5e3322','ac7246','804428','38241e')), (128*x,128*y,z),
          [(-.5*r,r),(.45*r,.83*r),(.81*r,.38*r)],6,(1,.84,1),rough=.24)
for i in range(185):
    y=random.uniform(-3.47,3.47)
    x=random.uniform(.48,reach(y))
    if abs(y)>.6:rubble(x,y,3.6,random.uniform(1.3,6.6))
# Curling fissures and fragments of severed root.
for i in range(19):
    y=random.choice((-1,1))*random.uniform(.55,2.86)
    x=random.uniform(.55,reach(y)-.2)
    p=pos(x,y,4.7)
    for k in range(5):
        a=random.uniform(-.08,.12)
        y+=.081*(1 if y>0 else -1)
        x+=a
        if x>reach(y) or x<.48 or abs(y)>3.46:break
        q=pos(x,y,4.7)
        rod('45241c' if i%4 else 'ba8352',p,q,2.1-.31*k,1.8-.31*k,5)
        if k==2:rod('482921',p,p+Vector((-10,6,0)),1.6,.25,5)
        p=q
# Each sett is bevelled and pitched separately. Split some through the crown.
def shard(points,x,y,top):
    center=sum((Vector(v) for v in points),Vector((0.,0.)))/len(points)
    z=random.uniform(7,10)
    dx=random.uniform(-.11,.11)
    dy=random.uniform(-.09,.09)
    n=len(points)
    for j,(s,h) in enumerate(((.94,0),(1,z-2.7),(.82,z))):
        for v in points:
            p=Vector(v)*s+center*(1-s)
            verts.append(.01*Vector((x+p.x,y+p.y,h+(dx*p.x+dy*p.y if j else 0))))
        k=len(verts)-n
        if j:
            for a in range(n):
                u=k+a;v=k+(a+1)%n
                face((u-n,v-n,v,u),'302227' if j==1 else '735d50')
    face(tuple(range(k,k+n)),top)
for row in (-1,0,1):
    for col in range(9):
        x=85+col*42+random.uniform(-3,3)
        y=row*41+random.uniform(-4,4)
        if (row,col) in ((1,1),(-1,4),(0,2),(1,6)):
            for i in range(8):rubble((x+random.uniform(-15,15))/128,(y+random.uniform(-13,13))/128,4,random.uniform(2,7))
            continue
        color=random.choice(('393337','483f3d','504443','4f4541','655750') if col<7 else ('7b6a59','978575'))
        a,b=random.uniform(15,19),random.uniform(15,19)
        if random.random()<.47:
            shard([(-a,-b+4),(-a+4,-b),(a-4,-b),(-4,0),(-a,b-4)],x-1,y-1,color)
            shard([(a,-b+5),(a,b-5),(a-5,b),(-a+4,b),(2,0)],x+1,y+1,color)
        else:
            shard([(-a,-b+5),(-a+6,-b),(a-3,-b),(a,-b+4),(a,b-6),(a-6,b),(-a+4,b),(-a,b-6)],x,y,color)
finish('CinderTrail')
