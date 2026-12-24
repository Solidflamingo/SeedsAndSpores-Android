"""Nectar ammunition with a separate impact crown. 100 cm outer radius."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_attacks.py').read_text().split('# Small, round acorn')[0])
palette[:]=(out/'palette.txt').read_text().split()
colors=len(palette)
for name,body,tip in [('Berry','b60936','ff4931'),('Sap','87ce28','e6ff6e'),
                      ('Ice','328af4','13e5e9'),('Fire','fa520b','ffdb23'),
                      ('Bloom','9442df','f18cff')]:
    oval(body,(0,0,0),(24,24,24),n=12)
    oval(tip,(0,0,8),(22,22,18),n=12)
    bead(ivory,(11,-7,22),6)
    bead(ivory,(4,-16,19),3)
    for j in range(3):
        a=tau*j/3
        oval(tip,p(a,12,-18),(15,7,5),(0,.38,a),n=7)
    emit('Nectar'+name)
    # Lobes sweep up at the lip. Open centre leaves the enemies visible.
    for j in range(10):
        a=tau*j/10
        h=25+12*(j%3)
        start=len(verts)
        piece(tip if j%2 else body,(0,0,0),[(i,1) for i in range(5)],6)
        for i,(r,w,z) in enumerate([(14,4,0),(39,13,4),(60,16,7),(76,10,h*.51),(83,1,h)]):
            for m in range(6):
                b=m*tau/6
                verts[start+i*6+m]=.01*(p(a,r,z)+p(a+pi/2,w*cos(b),sin(b)*min(w,4)))
        bead(tip,p(a+.04,94,h+19),6)
    emit('Splash'+name)
# Wind-bent flame on a petal. Local Z is the wick, local X points outwards.
for col,delta,scale in [('b60936',0,1.),('fa520b',3,.84),('ffdb23',6,.61),('fff0be',8,.36)]:
    start=len(verts)
    piece(col,(0,0,0),[(0,3),(10,11),(19,10),(34,5),(49,.4)],7)
    for v in verts[start:]:
        t=v.z/.49
        v.x=v.x*scale+.01*(delta+4*t+10*t*t)
        v.y=v.y*scale+(.08*t*t-.04*sin(t*pi*2))*scale
        v.z*=scale
bead('ffdb23',(.5,6,56),2.2)
emit('Wick')
# Faceted ice lance and a cluster of rime crystals for slow attacks.
piece(blue,(0,0,0),[(-22,1),(-5,13),(8,10),(34,.45)],6)
for j in range(3):
    a=tau*j/3
    rod(aqua,p(a,10,-7),p(a,1,31),4,.7,5)
    rod(ice,p(a,8,-4),p(a+.32,19,-23),6,.72,5)
emit('IceBud')
for j in range(3):
    a=tau*j/3
    tip=p(a,6+j*3,17+j*6)
    rod(aqua,(0,0,0),tip*.58,4,6,5)
    rod(ice,tip*.58,tip,6,.2,5)
emit('Rime')
assert len(palette)==colors
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'Nectar.blend'),compress=True)
