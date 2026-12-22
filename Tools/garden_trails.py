"""Create fitted paving, immovable garden stone and articulated keeper parts in Blender."""
from pathlib import Path
tools=Path(__file__).parent
source=(tools/'garden_mesh.py').read_text()
exec(source.split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
out=out.parent/'Trails'
out.mkdir(exist_ok=True)
def part(name,pivot):
    shift=Vector(pivot)*.01
    for v in verts:v-=shift
    save('SM_Ranger'+name)
# Reuse the hand built keeper with separate shoulder and hip pivots.
body=source[source.index('piece(teal,'):source.index("save('SM_Keeper')")]
arms=body[body.index('for k in [-1,1]:'):body.index("oval('e29855'")]
exec(body.replace(arms,''))
part('Coat',(0,0,0))
for k in [-1,1]:
    exec(arms.split('rod(leather,(30')[0].replace('for k in [-1,1]:','if True:'))
    if k<0:exec(arms[arms.index('rod(leather,(30'):])
    part('Spade' if k<0 else 'Sleeve',(0,32*k,74))
oval(dark,(7,0,12),(27,14,12))
rod(leather,(0,0,10),(0,0,42),13,11)
ring(gold,21,14,4)
part('Boot',(0,0,39))
palette[:]=(out.parent/'Edging'/'palette.txt').read_text().split()
def slab(c,x,y,w,h,z,r):
    # Clipped rectangular corners with bevels. No tile extends into its neighbour.
    start=len(verts)
    a,b=w*.5,h*.5
    points=[(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]
    for height,inset in [(-2,0),(z-1.6,0),(z,1.6)]:
        for i,(u,v) in enumerate(points):
            verts.append(Vector((x+u*(1-inset/a),y+v*(1-inset/b),height))*.01)
            if height!=z:
                f=start+i+(8 if height!=-2 else 0)
                n=f+1 if i<7 else f-7
                faces.append((f,n,n+8,f+8));inks.append(palette.index(c))
    faces.append(tuple(range(start+16,start+24)));inks.append(palette.index(c))
for j in range(3):
    slab('766249',0,0,128,128,1,.15)
    for row in range(4):
        cuts=[-64,-43,0,43,64] if row%2 else [-64,-21,21,64]
        cuts[1:-1]=[v+random.uniform(-4,4) for v in cuts[1:-1]]
        for a,b in zip(cuts,cuts[1:]):
            slab(random.choice(palette[1:7]),(a+b)*.5,row*32-48,b-a-2.6,29.4,random.uniform(4.6,6.4),random.uniform(3,6))
    save('SM_Sett'+str(j))
# Low, weathered outcrop around the playable lane, with moss and a few flowers.
for x,y,r,z in [(0,1,61,69),(-44,32,27,35),(38,-40,29,42),(-38,-40,21,23)]:
    piece('766249',(x,y,0),[(-7,.87),(10,1),(z*.75,.91),(z,.66)],8,(r,r,1),rough=.095)
    piece('908774',(x,y,0),[(z*.60,.955),(z*.86,.88),(z+1,.67)],8,(r,r,1),rough=.09)
    oval('557327',(x-5,y+3,z),(r*.66,r*.62,7),n=8,rough=.14)
for i in range(7):
    oval(random.choice(['759331','7d9c34','496524']),(22*cos(i),24*sin(i),77),(7,8,4),n=6)
save('SM_Rimrock')
for i in range(12):
    x,y=random.uniform(-56,56),random.uniform(-56,56)
    oval(random.choice(['837c50','9c9568','807054']),(x,y,1),(random.uniform(6,14),7,3),n=6)
    for t in [-1,1]:oval(random.choice(['7d9c34','759331','557327']),(x+t*5,y,7),(3,3,12),(0,t*.55,0),6)
save('SM_Heath')
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'GardenTrails.blend'))
