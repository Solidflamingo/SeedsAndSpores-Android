"""Loose earth, scattered crumbs and creeping vines. No solid edging."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
random.seed(471)
def patch(c,x,y,z,w,h,a,n=7,jitter=.22):
    start=len(verts)
    for i in range(n):
        t=tau*i/n
        r=random.uniform(1-jitter,1+jitter)
        u,v=w*r*cos(t),h*r*sin(t)
        verts.append(Vector((x+u*cos(a)-v*sin(a),y+v*cos(a)+u*sin(a),z))*.01)
    for i in range(1,n-1):
        faces.append((start,start+i,start+i+1))
        inks.append(palette.index(c))
# A flush patch taking the shape of the occupied cell. Scatter earth into
# the perimeter so it blends into the lawn without a rim or raised sides.
def soil_radius(t):
    return 1/(abs(cos(t))**7+abs(sin(t))**7)**(1/7)
verts.append(Vector((0,0,.073)))
for i in range(64):
    t=i*tau/64
    r=soil_radius(t)*random.uniform(55,61)
    verts.append(Vector((r*cos(t),r*sin(t),7.3))*.01)
    faces.append((0,1+i,1+(i+1)%64))
    inks.append(palette.index('5c5342'))
for i in range(100):
    t=i*2.4
    r=random.uniform(18,54)*soil_radius(t)
    patch(random.choice(['716c53','5c5342','474632','716c53']),r*cos(t),r*sin(t),7.35+i*.006,random.uniform(3,8),random.uniform(4,10),t)
for i in range(128):
    t=random.random()*tau
    r=random.uniform(33,62)*soil_radius(t)
    patch(random.choice(['5c5342','988363','474632','918269']),r*cos(t),r*sin(t),8+i*.005,random.uniform(1,3),random.uniform(1,4),t,5)
for start,length in [(.3,1.48),(2.35,1.18),(4.22,1.02)]:
    last=None
    for j in range(10):
        t=start+j*length/9
        r=(43+8*sin(j*.31)+3*sin(j*.91+start))*soil_radius(t)
        x,y=r*cos(t),r*sin(t)
        if last:rod('385824',last,(x,y,9),1.8,1.4,n=5)
        last=(x,y,9)
        if j%2:
            a=t+(.74 if j%4==1 else 2.38)
            for sign in (-1,1):
                at=len(verts)
                for u,v,z in [(0,0,9),(7,sign*4,10),(15,0,11),(8,0,13)]:
                    verts.append(Vector((x+u*cos(a)-v*sin(a),y+v*cos(a)+u*sin(a),z))*.01)
                for tri in [(0,1,3),(1,2,3)]:
                    faces.append(tuple(at+i for i in (tri if sign<0 else tri[::-1])))
                    inks.append(palette.index('6b9732' if sign<0 else lime))
for v in verts:
    v.x=max(-.63,min(.63,v.x))
    v.y=max(-.63,min(.63,v.y))
assert len(palette)==len((out/'palette.txt').read_text().split())
save('SM_SoilPlot')
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'SoilPlot.blend'))
