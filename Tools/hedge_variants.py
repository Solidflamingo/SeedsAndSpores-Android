"""Dense boxwood, with a broken leaf edge all the way down to the ground."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
random.seed(34)
# Interlocking sprays. Darker faces under the leaf canopy give each spray depth.
def spray(x,y,z,r,h,colors):
    start=len(verts)
    phase=random.random()*tau
    for i in range(7):
        a=phase+i*tau/7
        for j,(radius,height) in enumerate(((.63,-.95),(1,0),(.76,.65))):
            q=radius*r*random.uniform(.88,1.09)
            verts.append(Vector((x+q*cos(a),y+q*sin(a),max(0,z+h*(height+random.uniform(-.13,.13)))))*.01)
    verts.append(Vector((x+r*.12,y,z+h))*.01)
    for i in range(7):
        a=start+i*3
        b=start+(i+1)%7*3
        for j,f in enumerate(((a,b,b+1,a+1),(a+1,b+1,b+2,a+2),(a+2,b+2,start+21))):
            faces.append(f)
            inks.append(palette.index(colors[j]))
# Low, shadowed heart, buried in foliage on every side.
piece('27472a',(0,0,0),[(0,37),(22,48),(36,41)],12)
for side in range(4):
    a=side*pi/2
    for i in range(4):
        x,y=39,-39+i*19.5
        spray(x*cos(a)-y*sin(a),y*cos(a)+x*sin(a),14,15,17,['183e30','27472a','385824'])
        spray(x*cos(a)-y*sin(a),y*cos(a)+x*sin(a),30+random.uniform(-3,3),15,15,['27472a','385824','407437'])
# Preserve the original perimeter geometry across all five forms.
perimeter=(verts[:],faces[:],inks[:])
for index,accent in enumerate(['6b9732','407437','6b9732','97bb40'],1):
    random.seed(810+index)
    verts[:],faces[:],inks[:]=perimeter
    for i in range(4):
        for j in range(4):
            x,y=(i-1.5)*23+random.uniform(-3,3),(j-1.5)*23+random.uniform(-3,3)
            top=random.choice(['6b9732','407437','6b9732']+[accent]*2)
            spray(x,y,41+random.uniform(-3,3),18,12,['385824','407437',top])
    # Sculpt only above the shared perimeter, with different crown profiles.
    if index==1: # rounded cushion
        spray(1,-1,50,34,16,['407437','6b9732','97bb40'])
    elif index==2: # twin dark lobes
        for x in [-20,20]:
            spray(x,0,51,25,14,['27472a','407437','6b9732'])
    elif index==3: # low berry hedge, scalloped ridge
        for x,y in [(-31,-16),(0,12),(29,-16)]:
            spray(x,y,48,19,13,['385824','6b9732','407437'])
    else: # asymmetrical fresh growth
        for k in range(4):
            spray(-24+14*k,18-11*k,48+3*k,18,12,['407437','6b9732','97bb40'])
    # Folded young leaves break up the clipped crown.
    for x,y,z,a in [(-27,21,53,.4),(26,-31,53,2.5),(3,-4,55,1.3),(-38,-28,50,2.8),(24,31,52,-.8)]:
        a+=random.uniform(-.6,.6)
        for t in (a-.75,a+.75):
            start=len(verts)
            for u,v,w in [(0,0,0),(7,-5,2),(15,0,6),(7,5,2),(7,0,5)]:
                verts.append(Vector((x+u*cos(t)-v*sin(t),y+u*sin(t)+v*cos(t),z+w))*.01)
            for k in range(4):
                faces.append((start+k,start+(k+1)%4,start+4))
                inks.append(palette.index(lime if k<2 else '6b9732'))
    if index in (1,3):
        # Tiny ivory flower clusters or coppery berries in the canopy.
        for x,y in [(-24,15),(14,-15),(25,21)]:
            for k in range(3):
                a=k*tau/3
                piece(cream if index==1 else 'd97847',(x+cos(a)*5,y+sin(a)*5,60 if index==1 else 58),[(-4,2),(0,4.1),(3.6,2.5)],6)
    assert len(palette)==len((out/'palette.txt').read_text().split())
    name=f'SM_MazeHedge{index}'
    save(name)
    bpy.data.objects[name].location.x=index*1.4
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'HedgeVariants.blend'))
