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
for i in range(4):
    for j in range(4):
        x,y=(i-1.5)*23+random.uniform(-3,3),(j-1.5)*23+random.uniform(-3,3)
        top=random.choice(['6b9732','407437','6b9732'])
        spray(x,y,41+random.uniform(-3,3),18,12,['385824','407437',top])
# Folded young leaves break up the clipped crown.
for x,y,z,a in [(-27,21,53,.4),(26,-31,53,2.5),(3,-4,55,1.3),(-38,-28,50,2.8),(24,31,52,-.8)]:
    for t in (a-.75,a+.75):
        start=len(verts)
        for u,v,w in [(0,0,0),(7,-5,2),(15,0,6),(7,5,2),(7,0,5)]:
            verts.append(Vector((x+u*cos(t)-v*sin(t),y+u*sin(t)+v*cos(t),z+w))*.01)
        for k in range(4):
            faces.append((start+k,start+(k+1)%4,start+4))
            inks.append(palette.index(lime if k<2 else '6b9732'))
assert len(palette)==len((out/'palette.txt').read_text().split())
save('SM_MazeHedge')
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'MazeHedge.blend'))
