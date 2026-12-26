# Run in Blender. Reuse the exact packed colour slots of the pot.
from pathlib import Path
root=Path(__file__).resolve().parents[1]
exec((root/'Tools/potting_bench.py').read_text().split('# The soil meets')[0])


im=bpy.data.images.load(str(out/'T_Wheel.png'))
pixels=list(im.pixels)
rgb=[pixels[i:i+3] for i in [4*(256*(247-16*(k//16))+8+16*(k%16)) for k in range(256)]]
def finish(label):
    global palette
    for i,index in enumerate(inks):
        target=[(x/255.)**2.2 for x in bytes.fromhex(palette[index])]
        inks[i]=min(range(256),key=lambda j:sum((a-b)**2 for a,b in zip(target,rgb[j]))) if index not in lookup else lookup[index]
        lookup[index]=inks[i]
    save('SM_'+label)
lookup={}
# Woven gingham runner with a rolled edge and fringe
for i in range(44):
    for j in range(10):
        offset=len(verts)
        for x,y in ((i,j),(i+1,j),(i+1,j+1),(i,j+1)):
            verts.append(Vector((x-22,y-5,.06+.033*sin(x*.68+y*.47))))
        face(tuple(range(offset,offset+4)),['e7c481','bd6742','9a3933'][i%2+j%2])
for side in [-1,1]:
    rod('743427',(-2200,side*496,9),(2200,side*496,9),10,n=8)
    tuck([(-2200,side*467,14),(2200,side*467,14)],55,4,cream)
    for k in range(41):
        y=k*24-480
        rod('dfb467',(2195*side,y,8),(side*random.uniform(2240,2290),y+12,5),7,n=5)
finish('Runner')
# Spring shears with brass hinge and wrapped handles
for sign in (-1,1):
    a=sign*.23
    oval('b2c9bd' if sign>0 else '799fa0',(205,sign*45,34+sign*10),(245,40,10),(0,0,a),18)
    rod('613829',(-405,sign*147,35),(0,0,35),22,14,12)
    rod('347369',(-406,sign*149,35),(-157,sign*58,35),34,31,18)
    for k in range(6):
        x=-391+k*39
        rod('eda240',(x,-sign*x*.365,35),(x+7,-sign*(x+7)*.365,35),35,n=12)
piece('bf8238',(0,0,0),[(0,38),(52,43),(65,32)],18)
piece('ffe898',(0,0,63),[(0,23),(7,17)],12)
finish('Snips')
# A cutting with paired leaves and star blossom
rope([(-313,-63,8),(-145,0,12),(0,0,10),(205,77,14)],9,'588240')
for j in range(5):
    k=(-1)**j
    x=-140+j*62
    oval(['729e38','407437','87ae39'][j%3],(x,k*64+j*8,25),(104,49,18),(0,-.14,k*.86),9)
    rod('b6cc61',(x-46,j*8,37),(x+53,k*124+j*8,41),3,n=6)
for j in range(8):
    a=j*pi/4
    oval('ffe7ab',(215+66*cos(a),76+66*sin(a),42),(62,34,16),(0,-.22,a),10)
oval('ffac18',(215,76,57),(52,52,37),n=14)
finish('Cutting')
# Ladybird, facing +X
oval('271925',(1,0,23),(49,37,22),n=14)
oval('271925',(38,0,32),(23,29,22),n=12)
for k in [-1,1]:
    oval('d63824',(-8,17*k,36),(44,21,25),n=16)
    for x,y,z in [(-28,17,58),(0,24,59),(15,10,56)]:
        oval('30212a',(x,y*k,z),(7,7,4),n=7)
    for m in range(3):rod('37212a',(-28+24*m,k*21,18),(-33+30*m,k*43,3),4,n=6)
    oval('fff0be',(47,14*k,49),(6,6,5),n=7)
finish('Ladybird')

# Keeper relics. The grip stays at the origin and the spout tip matches the stream.
piece('164343',(0,0,-47),[(0,16),(1,19),(4,21),(13,23),(25,22),(32,18),(35,13)],32)
for z,r in [(-46,20),(-41,22),(-18,21),(-14,17)]:
    piece('ecac5c',(0,0,z),[(0,r),(1,r+1),(2,r)],32)
piece('317576',(0,0,-12),[(0,15),(3,10),(4,2)],24)
rope([(0,19*cos(pi*t/20),-14+14*sin(pi*t/20)) for t in range(21)],2.4,'eaaa48')
rope([(-18-16*sin(pi*t/20),0,-29+12*cos(pi*t/20)) for t in range(21)],2.8,'317576')
rod('298d87',(16,0,-39),(53,0,-11),8,3.5,18)
rod('e6a443',(50,0,-13),(60,0,-6),4,10,18)
rod('ffe398',(60,0,-6),(61,0,-5),10,9,18)
for j in range(7):
    a=tau*j/7
    oval('71422b',(61.5+3*sin(a),5*cos(a),-5-4*sin(a)),(.85,.85,.85),n=6)
for side in [-1,1]:
    for j in range(8):
        a=tau*j/8
        oval('ffe7ab',(7*cos(a),side*22,-29+7*sin(a)),(6,2,2.7),(0,-a,0),10)
    oval('55c297',(0,24*side,-29),(5,3,5),n=12)
    for j in range(3):
        oval('85d4b5',(-16-j*4,side*15,-25+j*4),(11,2,3),(0,.5,.22*side),10)
finish('DewFlask')
# Leaf-shaped silver spade with gilt edge, carved vein and twin emeralds.
rod('532e2a',(0,-15,0),(0,15,0),3.3,n=18)
for k in [-1,1]:
    rod('ffbc56',(0,k*13,0),(0,k*16,0),4,4,16)
    rod('eaaa48',(0,k*14,0),(0,k*4,-11),1.8,n=10)
rod('164343',(0,0,0),(0,0,-46),3.6,3,16)
for z in [-10,-13,-29,-32,-38]:
    piece('ecac5c',(0,0,z),[(0,4),(1.5,4.4),(2,4)],14)
piece('ffe7ab',(0,0,-63),[(0,.5),(4,6),(13,15),(21,18),(26,16),(29,10),(30,4)],28,(.19,1,1))
piece('a4bbb7',(0,0,-61),[(0,.4),(5,5),(14,14),(21,16),(25,13),(27,4)],28,(.29,1,1))
for k in [-1,1]:
    for s in [-1,1]:
        for j in range(3):
            oval('eaaa48',(s*2.3,k*(7+3*j),-35+j*2),(2,3,8),(k*.7,0,0),10)
        rod('ffe398',(4*s,0,-52),(4*s,k*11,-42),.85,n=8)
    rod('ffe398',(k*2,0,-60),(k*5,0,-36),1.25,n=9)
    oval('187c77',(k*5,0,-38),(3,5,7),n=12)
    oval('85d4b5',(k*7,0,-37),(1.5,2.4,4),n=9)
finish('SunSpade')
