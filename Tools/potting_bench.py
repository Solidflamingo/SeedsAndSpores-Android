"""Blender construction of the felt planter and potting bench. 1 metre = 1 cell."""
from pathlib import Path
base=Path(__file__).resolve().parents[1]
exec((base/'Tools/garden_mesh.py').read_text().split('# Oversized')[0].replace("name.startswith('SM_Ranger')","True"))
out=base.parent/'Exports/Bench'
out.mkdir(exist_ok=True)
def face(indices,color):
    if color not in palette:palette.append(color)
    faces.append(indices);inks.append(palette.index(color))
def corner(d,r,z,x=0,y=0):
    a,b=2213+d,1713+d
    return [(x+sx*(a-r)+r*cos(k*pi/2+i*pi/24),y+sy*(b-r)+r*sin(k*pi/2+i*pi/24),z) for k,(sx,sy) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]) for i in range(13)]
def strip(a,b,c):
    off=len(verts)
    verts.extend(Vector(v)*.01 for v in a+b)
    n=len(a)
    for i in range(n):
        j=(i+1)%n
        face((off+i,off+n+i,off+n+j,off+j),c)
def ellipse(x,y,z,a,b,col,segments=24):
    oval(col,(x,y,z),(a,b,1.2),n=segments)
def rope(path,r,c):
    for a,b in zip(path,path[1:]):rod(c,a,b,r,n=7)
def tuck(path,step,r,col):
    lengths=[(Vector(b)-Vector(a)).length for a,b in zip(path,path[1:])]
    nextp=step/2
    for a,b,l in zip(path,path[1:],lengths):
        while nextp<l:
            v=(Vector(b)-Vector(a))/l
            p=Vector(a)+nextp*v
            rod(col,p-step*.29*v,p+step*.29*v,r,n=5)
            nextp+=step
        nextp-=l
# Annular bench outside the soil. Rounded lip with honey piping and hand-sewn edging.
profile=[(-2,32,1.5),(30,56,3),(78,88,3),(134,151,4),(154,165,5),(165,177,24),(172,182,94),(182,194,119),(204,216,130),(240,252,133),(250,262,132),(283,295,127),(298,310,116),(305,317,101),(305,317,77),(298,310,69),(285,297,63),(280,292,47),(278,290,30),(272,284,12),(278,290,10),(301,313,9),(355,367,7),(418,430,6),(450,462,5),(514,526,4),(690,702,3),(8400,777,2)]
cols='483124 674331 593427 432821 512a1e 87402c b85236 e06e43 eb8052 f8b255 e67748 dc6036 be472d a63a28 8c3225 f5a748 a33b25 943827 6a3022 412126 372027 533031 694035 754532 805137 88583e 895940'.split()
assert len(cols)==len(profile)-1
for a,b,c in zip(profile,profile[1:],cols):strip(corner(*a),corner(*b),c)
for d,z in [(211,131),(276,129)]:
    p=corner(d,d+12,z)
    tuck(p+[p[0]],42,3.8,'ffe4a0')
# Raised leaf embroidery with paired button flowers.
def daisy(x,y,z,r,c):
    for j in range(6):
        a=tau*j/6
        oval(c,(x+r*.59*cos(a),y+r*.59*sin(a),z),(r*.53,r*.27,r*.15),(0,0,a),6)
    oval('ffb431',(x,y,z+r*.12),(r*.38,r*.38,r*.22),n=9)
for side in [-1,1]:
    for flip in [0,1]:
        for q in range(-3+flip,4-flip):
            x,y=(side*2457,q*620+80) if flip else (q*615,side*1957)
            daisy(x,y,136,34,'fff4cc')
            for sign in [-1,1]:
                for j in range(2):
                    a=sign*(.35 if j else -.35)+pi/2*flip
                    t=sign*(60+41*j)
                    oval(['89a543','49825b'][j],(x+t*(1-flip),y+t*flip,135),(30,12,6),(0,0,a),7)
    arc=[(side*(2485+275*sin(pi*i/24)),319*cos(pi*i/24),77+29*sin(pi*i/24)) for i in range(25)]
    rope(arc,47,'9d422f')
    rope([(x,y,z+32) for x,y,z in arc],22,'d96c43')
    tuck([(x,y,z+52) for x,y,z in arc],48,6,cream)
    for x,y,z in (arc[0],arc[-1]):oval('f7b45d',(x,y,131),(44,49,16))
# Slats and knots in the large wooden worktop.
for y in range(-6900,6901,286):
    a=0 if abs(y)>2240 else 2730
    for sign in [-1,1]:
        rod('623e32',(sign*a,y,4),(sign*7320,y,4),6,6,5)
        rod('ae734c',(sign*a,y+10,4),(sign*7320,y+10,4),3,3,5)
        x=random.uniform(a+200,5600)*sign
        for j,c in enumerate(['774935','976041','603b30']):ellipse(x,y+170,6+2*j,147-49*j,34-11*j,c,10)
save('SM_Planter')
# One tool per instance. Soft contact shade and bright sewn accents.
ellipse(0,5,5,575,126,'57322a')
rod('a4bbb7',(-200,0,47),(233,0,47),31,n=12)
rod('844328',(12,0,49),(472,0,49),56,65,12)
rod('ecac5c',(41,0,49),(66,0,49),60,n=12)
oval('d28443',(476,0,49),(59,66,66))
ellipse(465,0,114,18,18,'482c28')
for x in range(110,430,35):rod(cream,(x,-3,108),(x+21,-3,108),4,n=6)
for side in [-1,1]:
    oval('779599' if side<0 else 'b1cecb',(-312,side*57,57),(262,93,32),(side*.27,0,side*.16),16)
    oval('bfdadc',(-312,side*119,85),(184,12,12),(0,0,side*.13),12)
rod('516c74',(-491,0,86),(-88,0,91),6,16)
save('SM_Trowel')
for k,floss in enumerate(['eda240','73cabb']):
    ellipse(17,12,5,163,150,'58342b')
    for z in [12,246]:piece('cb8950',(0,0,z),[(0,134),(8,146),(28,146),(35,131)],24)
    for j in range(13):piece(floss if j%3 else ['cd742b','489c93'][k],(0,0,41+j*16),[(0,113),(6,126),(16,128),(24,116)],20,rot=(0,.038*sin(j),0))
    ellipse(0,0,282,51,51,'583128')
    ellipse(-4,-8,284,39,39,'382828')
    rope([(105+18*i,70+56*sin(i*.32),12+196*max(0,1-i/7)**2) for i in range(28)],7,floss)
    save('SM_Reel'+str(k))
ellipse(0,28,5,353,237,'54332e')
piece('298d87',(0,0,7),[(0,214),(25,242),(328,228),(376,205),(380,163)],28)
for z in (28,325,369):piece('85d4b5',(0,0,z),[(0,225),(10,234),(21,225)],28)
ellipse(0,0,390,193,193,'15444c')
rope([(205+209*sin(pi*t/20),0,205+158*cos(pi*t/20)) for t in range(21)],28,'317576')
rope([(0,198*cos(pi*t/20),371+200*sin(pi*t/20)) for t in range(21)],21,'eaaa48')
rod('2c7875',(-170,0,135),(-508,0,435),85,40,16)
rod('e6a443',(-495,0,423),(-577,0,503),37,108,16)
rod('ffe398',(-577,0,503),(-589,0,515),109,102,16)
for j in range(8):
    a=j*tau/8
    oval('71422b',(-590+49*sin(a),68*cos(a),519+49*sin(a)),(10,10,10),n=6)
save('SM_Sprinkler')
for k,c in enumerate(['ff9b44','de5064','8597d9']):
    ellipse(0,-24,6,195,254,'57372d')
    def pad(x,y,a,b,z,c):
        points=[(-a+7,-b),(a-7,-b),(a,-b+7),(a,b-7),(a-7,b),(-a+7,b),(-a,b-7),(-a,-b+7)]
        off=len(verts)
        verts.extend(Vector((x+dx,y+dy,z+dz))*.01 for dz in (0,12) for dx,dy in points)
        face([off+8+i for i in range(8)],c)
        for i in range(8):
            j=(i+1)%8
            face((off+i,off+j,off+j+8,off+i+8),c)
    pad(0,0,159,233,10,'ebc989')
    pad(0,0,147,219,23,'ffe7ab')
    pad(0,-28,130,128,36,['426d45','31726a','614971'][k])
    pad(0,149,155,57,38,c)
    tuck([(-131,149,52),(131,149,52)],30,4,cream)
    daisy(0,-26,51,83,c)
    for j in range(3):oval(leaf,(-55+55*j,-179,40),(27,10,6),(0,0,.45),7)
    for j in range(9):
        x,y=random.uniform(-170,170),-262-random.uniform(0,137)
        oval('593129',(x+2,y-2,12),(15,25,11),n=7)
        oval('cc8747',(x,y,20),(12,21,10),n=7)
    save('SM_Sachet'+str(k))
for j in range(2):
    for i in range(13):
        a=i*2.4
        r=51*math.sqrt(i/12)
        oval(['315f49','558f60','87af54','b7d471'][3-i//4],(r*cos(a),r*sin(a),51-r*.62),(43,19,15),(0,-.97+.061*i,a),8)
    if j:daisy(0,0,83,38,'ff8398')
    save('SM_Echeveria'+str(j))
assert len(palette)<256
im=bpy.data.images.new('T_Wheel',256,256,alpha=False,float_buffer=True)
pix=[]
for y in range(256):
    for x in range(256):
        i=x//16+16*(15-y//16)
        c=palette[i] if i<len(palette) else palette[0]
        pix.extend([((k/255+.055)/1.055)**2.4 for k in bytes.fromhex(c)]+[1.])
im.pixels.foreach_set(pix)
bpy.context.scene.view_settings.view_transform='Standard'
im.save_render(str(out/'T_Wheel.png'),scene=bpy.context.scene)
print('Palette',len(palette))
