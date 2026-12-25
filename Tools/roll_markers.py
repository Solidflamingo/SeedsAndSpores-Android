"""Run headless in Blender. Each in-world seed cue is one solid mesh with the garden palette."""
from pathlib import Path
tools = Path(__file__).resolve().parent
exec((tools/'fusion_meshes.py').read_text().split('# A braided')[0])

def export(label):
    assert len(palette)==size, 'Use the existing KernelPalette swatches'
    save('SM_Roll'+label)

# Azure toadstool. The cap, luminous gills and porcelain dots read from any azimuth.
piece('195261',(0,0,0),[(-33,8),(-29,15),(-15,12),(0,9),(7,16)],12)
piece('96fff4',(0,0,0),[(-28,12),(-24,15),(-12,12),(5,11)],12)
piece('273189',(0,0,0),[(-5,15),(-1,36),(7,38),(14,35)],16)
piece('6ce4ff',(0,0,0),[(2,36),(6,39),(10,36)],16)
piece('365fe6',(0,0,0),[(7,39),(16,36),(27,27),(34,14),(36,2)],16)
oval('abebff',(0,0,35),(10,10,3),n=9)
for i in range(6):
    a=tau*i/6
    oval('abebff',(29*cos(a),29*sin(a),24),(7,7,3),rot=(0,.81,a),n=7)
for x,z,r in [(-39,-13,5),(39,30,5),(-32,37,3.6)]:
    oval('6ce4ff',(x,0,z),(r,)*3,n=7)
export('Spore')

# Star-shaped purple blossom with swept leaves and a raised pollen centre.
rod('492373',(0,0,-33),(0,0,14),5,6,9)
for side in (-1,1):
    piece('b777fe',(0,0,-30),[(0,2),(11,10),(24,12),(38,1)],8,(1,.55,1),(0,side*1.09,0))
for j in range(6):
    a=tau*j/6
    for dz,col,width in [(0,'492373',16),(6,'b777fe',14)]:
        piece(col,(0,0,4+dz),[(3,4),(15,width*.89),(25,width),(35,10),(42,1)],9,(.6,1,1),(0,1.14,a))
    oval('ef97ff',(24*cos(a),24*sin(a),28),(7,6,4),(0,-.4,a),n=7)
oval('6f35a3',(0,0,23),(19,19,12),n=12)
oval('fff6cd',(0,0,30),(14,14,9),n=12)
export('Bloom')

# Two veined, honey-gold leaves meet in a single climbing stem.
# Face upward as well as forward so the pair stays legible at the gameplay pitch.
for side in (-1,1):
    def pt(t,w=0,depth=0):
        return (side*(3+37*t-12*w), 23*t-12+9*w-depth, 49*t-22+13*w+depth)
    for j in range(9):
        t=j/8
        a=sin(pi*t)**.68
        verts.extend(Vector(pt(t,k*a,h*a))*.01 for k,h in [(-.94,0),(-.63,4),(0,8),(.63,4),(.94,0),(0,-8)])
        if not j:continue
        for k,c in enumerate(['ffbd38','fff6cd','ffbd38','ffbd38','743919','743919']):
            u=len(verts)-6+k
            v=len(verts)-6+(k+1)%6
            f=(u-6,u,v,v-6)
            faces.append(f if side==1 else f[::-1]);inks.append(palette.index(c))
    branch('743919',[pt(t,0,8*sin(pi*t)**.68) for t in (0,.22,.51,.84)],2.4,.75)
    branch('ffbd38',[(0,-19,-35),(0,-12,-21),pt(.27,0,5)],6,3)
oval('fff6cd',(0,-17,-22),(6,6,6),n=9)
piece('ffbd38',(0,14,22),[(-12,1),(-3,5),(0,11),(3,5),(13,1)],8,rot=(-.65,0,0))
export('Twins')
for i,ob in enumerate(bpy.context.scene.objects):
    ob.location.x=i*1.25
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'RollMarkers.blend'),compress=True)
