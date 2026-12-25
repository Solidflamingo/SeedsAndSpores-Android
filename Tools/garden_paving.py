"""A stone apron with rounded shoulders, moss joints and the same profile at every join.
Each mesh is centred on a single route tile. Shared boundary sites give continuous
stonework in either direction, including corners. The route is never read from the mesh.
"""
from pathlib import Path
import sys
hut="--hut" in sys.argv
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=out.parent/'Trails'
out.mkdir(exist_ok=True)
palette[:]=(out.parent/'Edging'/'palette.txt').read_text().split()
def face(c,points):
    faces.append(tuple(points))
    inks.append(palette.index(c))
def clip(shape,n,mid):
    poly=[]
    for a,b in zip(shape,shape[1:]+shape[:1]):
        d=(a-mid).dot(n)
        e=(b-mid).dot(n)
        if d<=0:poly.append(a)
        if (d<=0)!=(e<=0):poly.append(a.lerp(b,d/(d-e)))
    return poly
def outline(center,sites):
    p=[Vector(q) for q in [(-120,-120),(120,-120),(120,120),(-120,120)]]
    for q in sites:
        if (q-center).length_squared<1:continue
        p=clip(p,q-center,(center+q)*.5)
    # Clip off worn corners. Preserve small changes of angle on the long edges.
    p=[a for i,a in enumerate(p) if (a-p[i-1]).length>2.1]
    ring=[]
    for i,a in enumerate(p):
        cut=random.uniform(.23,.38)
        ring.extend([a.lerp(p[i-1],cut),a.lerp(p[(i+1)%len(p)],cut)])
    return ring
def cobble(seed,sites):
    border=outline(seed,sites)
    ct=sum(border,Vector((0,0)))/len(border)
    ct=ct.lerp(seed,.42)
    z=random.uniform(5.9,7.1)
    shade=random.choices([1,2,3,4,5,6,8],[13,21,7,10,15,12,6])[0]
    top=palette[random.choice([9,10,12,15,9,10,9])] if hut else palette[shade]
    # The face of each stone tilts independently. Three bevel bands soften the ledge.
    slope=Vector((random.uniform(-.044,.044),random.uniform(-.044,.044)))
    base=len(verts)
    side=len(border)
    for k,(level,amount) in enumerate([(-.9,1.045),(1.25,1.025),(z-3.5,.945),(z-1.10,.86),(z,.73)]):
        for i,v in enumerate(border):
            q=ct+(v-ct)*amount
            height=level+((q-ct).dot(slope) if k>1 else 0)
            verts.append(Vector((q.x,q.y,height))*.01)
            if k>0:
                a=base+(k-1)*side+i
                b=base+(k-1)*side+(i+1)%side
                edge=border[(i+1)%side]-v
                sunny=edge.y-edge.x>0
                color=['','496524','766249',('978575' if sunny else '908774'),top][k]
                if k==3 and shade==8:color='837c50'
                face(color,[a,b,b+side,a+side])
    # A shallow domed face, quiet enough to read the route arrows.
    peak=len(verts)
    verts.append(Vector((ct.x,ct.y,z+random.uniform(.65,1.21)))*.01)
    for i in range(side):
        face(top,[base+4*side+i,base+4*side+(i+1)%side,peak])
    if random.random()<.14:
        # Fine flecks of pale sandstone and a second worn spot.
        for i in range(2):
            a=Vector((random.uniform(-4,4),random.uniform(-4,4)))
            q=ct+a
            r=random.uniform(.7,1.93)
            piece(random.choice(['9d917e','baaa8f','978575']),(q.x,q.y,z+.58+a.dot(slope)),[(-.43,r),(.27,r*.91)],5,(1,.74,1),rough=.18)
    if random.random()<.28:
        a=random.choice(border).lerp(ct,.102)
        for j in range(random.randint(2,4)):
            h=random.uniform(2.2,4.05)
            x,y=a.x+random.uniform(-3,3),a.y+random.uniform(-2,2)
            piece(random.choice(['557327','759331','496524']),(x,y,2.3),[(-1,h*1.08),(h*.53,h*1.24),(h,h*.7)],6,rough=.12)
        if random.random()<.46:
            for a0 in [0,2.1,4.2]:
                x,y=a.x+2*cos(a0),a.y+2.8*sin(a0)
                piece(random.choice(['759331','7d9c34','97bb40']),(x,y,5.2),[(-1,2),(1.4,1.7),(3,.28)],5,(1,.65,1),(0,.78,a0))
# Periodic neighbours near the boundary, variable central flagstones.
fixed=random.Random(289)
rim={}
# Larger padded, hand-cut stones. Preserve shared seam positions on all eight neighbours.
for j in range(3):
    for i in range(3):
        if i!=1 or j!=1:
            rim[i,j]=Vector(((i-1)*128/3+fixed.uniform(-7,7),(j-1)*128/3+fixed.uniform(-7,7)))
for kind in range(1 if hut else 8):
    random.seed(kind+141)
    inner=[Vector((random.uniform(-8,8),random.uniform(-8,8)))]
    if kind%3==1:inner=[Vector((-12,6)),Vector((11,-4))]
    if kind%3==2:inner=[Vector((4,11)),Vector((-6,-12))]
    sites=list(rim.values())+inner
    neighbours=[p+Vector((x,y)) for x in (-128,0,128) for y in (-128,0,128) for p in sites]
    for p in sites:cobble(p,[q for q in neighbours if (p-q).length_squared<118**2])
    name='SM_SettCourt' if hut else 'SM_Sett'+str(kind)
    save(name)
    obj=bpy.data.objects[name]
    obj.location=(kind%4*1.28,kind//4*1.28,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/('CourtStones.blend' if hut else 'CushionPaving.blend')))
