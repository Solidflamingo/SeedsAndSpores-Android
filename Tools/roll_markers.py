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

# Two matching honey kernels, each with its own green shoot and raised seam.
for side in (-1,1):
    p=(side*20,0,-4)
    angle=side*.25
    piece('743919',p,[(-25,8),(-19,17),(-4,19),(10,15),(25,3)],11,rot=(0,angle,0))
    piece('ffbd38',(p[0],0,0),[(-19,14),(-9,19),(3,19),(15,12),(24,3)],11,rot=(0,angle,0))
    for front in (-1,1):
        oval('fff6cd',(side*22,front*16,3),(3.8,3.8,11),(0,angle,0),n=6)
    piece('188363',(side*25,0,17),[(0,4),(8,10),(17,9),(26,1)],7,(1,.52,1),(0,side*.68,0))
    piece('afdd45',(side*25,-1,20),[(0,3),(9,10),(16,8),(25,1)],7,(1,.51,1),(0,side*.68,0))
export('Twins')
for i,ob in enumerate(bpy.context.scene.objects):
    ob.location.x=i*1.25
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'RollMarkers.blend'),compress=True)
