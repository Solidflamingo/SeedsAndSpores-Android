"""Small instanced garden effects. Model dimensions are cm on a 100 cm bed."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'fusion_meshes.py').read_text().split('# A braided')[0])

def tube(color,pts,radii,n=7):
    # Parallel transport keeps the section round through bends, without rod seams.
    pts=list(map(Vector,pts))
    side=Vector((0,1,0))
    for j,p in enumerate(pts):
        tangent=(pts[min(j+1,len(pts)-1)]-pts[max(0,j-1)]).normalized()
        up=tangent.cross(side).normalized()
        side=up.cross(tangent).normalized()
        start=len(verts)
        for k in range(n):
            a=tau*k/n
            verts.append(.01*(p+(side*cos(a)+up*sin(a))*radii[j]))
        if j:
            for k in range(n):
                a=start+k;b=start+(k+1)%n
                faces.append((a-n,b-n,b,a));inks.append(palette.index(color))
        if j==0 or j==len(pts)-1:
            faces.append(tuple(range(start,start+n))[::1 if j else -1]);inks.append(palette.index(color))

# Velvet colony. Nested, lobed shelves, forked veins and microfilaments.
for j in range(5):
    t=(j-2)*.55
    x=18+12*cos(t);y=14*sin(t)
    oval('187c77',(x,y,1),(16,7,3),(0,-.12,t*.65),n=9,rough=.055)
    oval('51bc98',(x+1,y,2),(16,6,3.5),(0,-.17,t*.65),n=9,rough=.08)
    tube('d5efaf',[(2,0,0),(14,y*.38,3),(x,y,6),(x+9,y*1.24,7),(x+19,y*1.58,4)], [1.8,1.4,1.1,.8,.16],5)
    for m in range(4):
        a=t*.9+(-1)**m*.65
        root=(x+m*2,y+sin(a)*m,5.8)
        tip=(root[0]+(5+m)*cos(a),root[1]+(4+m)*sin(a),9+2*sin(j+m))
        tube('fff6cd',[root,tip],[.7,.16],4)
        if m%2:oval('96fff4',tip,(1,1,1.2),n=5)
save('SM_VelvetMat')
# A small cluster of bending translucent-coloured fruiting bodies.
for j,(x,y,h,b,r) in enumerate([(0,0,29,8,6.8),(4,7,17,7,4.4),(2,-6,21,8,5)]):
    pts=[(x+b*(i/8)**2,y+sin(pi*i/8)*2,h*i/8) for i in range(9)]
    tube('96fff4',pts,[2.2,1.8,1.5,1.25,1,1,1.12,1.22,1.55])
    p=pts[-1]
    piece('187c77',p,[(-r*.45,r*.36),(-r*.14,r),(.28*r,.96*r),(.7*r,.74*r),(.94*r,.2*r)],12,rot=(0,.28,0))
    piece('7cfff4',p,[(0,r*1.03),(.23*r,r),(.54*r,.84*r),(.78*r,.6*r),(r,.22*r)],12,rot=(0,.28,0))
    oval('fff6cd',(x+b+.17*r,y-.11*r,h+.84*r),(.4*r,.4*r,.22*r),n=8)
save('SM_FruitingMould')
# Shovel bite with a broken, rooted lip of turf. A small ballistic clump.
oval('60341f',(0,0,0),(12,7,6),n=8,rough=.18)
oval('945329',(0,0,3),(12,7,4),n=7,rough=.21)
for j in range(3):
    x=j*6-6
    tube('d39456',[(x,0,0),(x-2,0,-6),(x+1,j,-9),(x-3,4,-12)],[1.15,1,.65,.1],5)
    piece(['258456','97bb40','407437'][j],(x,1,4),[(0,1),(6,3.6),(12+j*2,.1)],6,(1,.27,1),rot=(.12*j,.78*(j-1),.7*j))
save('SM_ShovelTurf')
# A curling fern with graduated opposing leaflets. A growing spiral around the stem.
def curl(f):
    a=2.7*f
    r=16+28*f
    return Vector((r*cos(a)-16,r*sin(a),73*f-18*f**5))
tube('23834e',[curl(i/24) for i in range(25)],[2.6-.088*i for i in range(25)],8)
for i in range(7):
    t=.16+i*.117
    a=2.7*t
    for side in [-1,1]:
        rot=(Vector((side*cos(a)-.27*sin(a),side*sin(a)+.27*cos(a),.57))).normalized().to_track_quat('Z','Y')
        l=18-9*t
        piece(['258456','48ab57','72c85b','97bb40','afdd45','bedf66','d5efaf'][i],curl(t),[(0,.3),(.3*l,3.8),(.58*l,4.7),(.82*l,2.8),(l,.1)],8,(.32,1,1),rot)
oval('ffdc62',curl(1),(3.5,3.5,4.4),n=9)
save('SM_SpringFern')
# A single spore in flight. Three curved ribs taper into a central pearl.
for j in range(3):
    a=tau*j/3
    def wing(f):
        r=9*sin(pi*f)
        return (f*27-14,r*sin(a+f*2.1),r*cos(a+f*2.1))
    tube('7cfff4',[wing(i/13) for i in range(14)],[.25+1.65*sin(pi*i/13) for i in range(14)],7)
oval('fff6cd',(0,0,0),(8.2,6,6),n=12)
save('SM_SporeHeart')
assert len(palette)==size
for i,ob in enumerate(bpy.context.scene.objects):ob.location.y=i*1.3
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'HarvestFX.blend'),compress=True)
