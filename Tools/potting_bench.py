"""Blender construction of the felt planter and potting bench. 1 metre = 1 cell."""
from pathlib import Path
base=Path(__file__).resolve().parents[1]
exec((base/'Tools/garden_mesh.py').read_text().split('# Oversized')[0].replace("name.startswith('SM_Ranger')","True"))
out=base.parent/'Exports/Bench'
out.mkdir(exist_ok=True)
def face(indices,color):
    if color not in palette:palette.append(color)
    faces.append(indices);inks.append(palette.index(color))
# Four broad arcs give the playing rectangle room inside a thrown clay bowl.
def rim(d,z):
    path=[]
    for j in range(224):
        theta=j*tau/224
        u,v=cos(theta),sin(theta)
        r=(abs(u)**3.76+abs(v)**3.76)**(-1/3.76)
        x=(2610+d)*u*r
        y=(2140+d)*v*r
        # The west lip is actually chipped through. Profile breaks line up across the rings.
        slot=abs(y-700-52*sin(d*.033)-38*cos(37*theta))
        reach=1040+70*cos(27*theta)+.17*d
        cut=(1-min(1,slot/reach))**.52 if x<-1680 and z>=-269 and d>=-56 else 0
        # Pull the chipped lip out in broken steps, exposing a deep wedge of earth.
        if x<0 and z>=-269 and d>=-56:
            x-=cut*(336+91*sin(53*theta)+41*cos(31*theta))
        path.append((x,y,z+2.6*sin(13*theta)+1.6*cos(21*theta)-cut*(z+443)))
    return path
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
# The soil meets an inward bevel. The rolled lip overhangs a tapered body
# with a separate low saucer. Bench sits well below the play surface.
profile=[(-650,-10),(-490,-8),(-335,-6),(-200,-4),(-120,-3),(-56,11),(-22,18),(0,39),(6,104),(18,132),(45,153),(87,162),(126,161),(162,151),(180,126),(183,91),(178,36),(163,16),(138,7),(125,-5),(108,-101),(100,-123),(94,-138),(78,-221),(23,-378),(-21,-473),(-54,-512),(-90,-523),(12,-529),(108,-511),(167,-436),(187,-414),(213,-412),(239,-432),(241,-457),(206,-553),(169,-584),(126,-603),(152,-613),(280,-1214),(395,-615),(600,-616),(14800,-616)]
cols='4c3020 533626 60412b 5d3b29 503125 39221e 49231e 81402d b65333 ce6742 e28250 eb8857 ed8350 db633e c85334 b34a2e 963522 753121 78301f ad472b c15b37 d97348 c85c39 b95233 a6492e 8b3926 58271c 3d2018 623127 984429 c05c37 dc774b f2925a d9673e b34529 9d3c26 74311f 351c17 452922 59322a 6e4130 82543e'.split()
assert len(cols)==len(profile)-1
# Rolled clay collar, inset shoulder and tall tapered wall down to a small foot.
profile[8:]=[(4,103),(18,138),(45,168),(99,180),(163,174),(205,153),(228,116),(231,60),(221,-120),(199,-164),(149,-185),(113,-192),(78,-209),(61,-269),(46,-300),(19,-333),(-245,-1010),(-299,-1140),(-328,-1170),(-340,-1192),(-361,-1203),(-375,-1208),(-330,-1210),(-295,-1209),(-260,-1209),(-240,-1211),(-216,-1213),(-192,-1214),(-160,-1214),(-80,-1214),(18,-1214),(280,-1214),(600,-1216),(14800,-1216)]
for ink in cols:
    if ink not in palette:palette.append(ink)
cols[28:38]=['3d2018']*10
for a,b,c in zip(profile,profile[1:],cols):strip(rim(*a),rim(*b),c)
# Two broken runs of pale embroidery on the rim, a hand-finished edge.
for d,z in [(63,177),(143,183)]:
    p=rim(d,z)
    for i in range(len(p)):
        a,b=p[i-1],p[i]
        if a[0]<0 and abs(a[1]-700)<1140:continue
        tuck([a,b],36,3.2,'ffdda1')
# Clay fragments, split, bare soil and shrivelled runners around the breach.
# A recessed fissure with uneven clay edges, tapering beneath the burrow.
split=[(-2260,714,6,1),(-2312,731,8,18),(-2376,689,10,25),(-2438,715,10,12),
       (-2459,671,10,16),(-2530,691,10,24),(-2564,670,14,14),(-2618,705,22,23),
       (-2653,691,19,16),(-2690,733,24,19),(-2736,716,18,8),(-2761,728,9,1)]
for row in (split,[(-2448,696,11,9),(-2449,744,10,10),(-2498,811,16,6),(-2492,863,13,1)],
            [(-2381,694,8,11),(-2369,648,10,14),(-2328,584,10,3),(-2338,552,9,1)]):
    start=len(verts)
    for i,(x,y,z,w) in enumerate(row):
        p=row[max(0,i-1)];q=row[min(i+1,len(row)-1)]
        side=Vector((p[1]-q[1],q[0]-p[0],0)).normalized()
        for t,h in [(-1,0),(-.74,7),(-.49,2),(.39,3),(.8,10),(1,1)]:
            verts.append((Vector((x,y,z+h))+t*w*side)*.01)
        if i:
            k=start+(i-1)*6
            for l,hue in enumerate(['773921','a85e30','2c1a18','56291b','a4522a']):
                t=k+l
                face((t,t+6,t+7,t+1),hue)
# Broken fired-clay cross-sections. Dark side, warm fresh fracture and a thin glaze.
cracks=random.Random(72)
for side in [-1,1]:
    for j in range(10):
        x=-cracks.uniform(2595,2830)
        y=700+side*(93+52*j)
        r=cracks.uniform(57,134)
        z=-75-cracks.uniform(4,66)
        piece('56291b',(x,y,z),[(-190,r*.88),(0,r),(44,r*.65)],6,(1,.85,1),(0,.35,j),.24)
    for j in range(14):
        y=700+side*(143+59*j)
        x=-cracks.uniform(2320,2550)+max(y-1100,0)*.20
        r=cracks.uniform(39,98)
        z=cracks.uniform(12,77)
        rot=(cracks.uniform(-.55,.55),cracks.uniform(-.5,.5),j*.9)
        piece('a6492e',(x,y,z),[(-67,r*.86),(0,r),(29,r*.95)],5,(1,.64,1),rot,.18)
        piece('ed8350',(x,y,z),[(29,r*.95),(37,r*.85)],5,(1,.64,1),rot,.12)
    for j in range(6):
        x=-cracks.uniform(2940,3210)
        y=700+side*cracks.uniform(46,664)
        piece('c85c39',(x,y,-1208),[(0,76),(36,58),(65,42)],5,(1,.74,1),(0,.24,j),.24)
for j in range(26):
    x,y=random.uniform(-2510,-2233),700+random.choice([-1,1])*random.uniform(58,685)
    radius=random.uniform(18,48)
    oval(random.choice(['753423','351f1b','9e462b','482a21','bc613b']),(x,y,16),(radius,radius*.61,radius*.72),(0,.4,j*1.21),5,.17)
for j in range(8):
    x,y=random.uniform(-2490,-2275),700+(-1)**j*random.uniform(145,455)
    rope([(x,y,14),(x+19,y,72),(x+41,y+16,105),(x+64,y-5,86)],4,'916033')
    oval('ae773d',(x+63,y,79),(26,9,6),(0,.85,j),6)
# Raised leaf embroidery with paired button flowers.
def daisy(x,y,z,r,c):
    for j in range(6):
        a=tau*j/6
        oval(c,(x+r*.59*cos(a),y+r*.59*sin(a),z),(r*.53,r*.27,r*.15),(0,0,a),6)
    oval('ffb431',(x,y,z+r*.12),(r*.38,r*.38,r*.22),n=9)
# Worktop grain is at saucer height, extending well past the pan limits.
for y in range(-11100,11101,312):
    rod('603a2a',(-12600,y,-1214),(12600,y,-1214),6,6,5)
    rod('aa7547',(-12600,y+8,-1214),(12600,y+8,-1214),3,3,5)
    for sign in [-1,1]:
        x=random.uniform(500,7600)*sign
        for j,c in enumerate(['774935','976041','603b30']):ellipse(x,y+170,-1212+2*j,147-49*j,34-11*j,c,10)
# Slip relief on the front wall, wrapping around its taper.
for j in range(-6,7):
    x=j*257
    def wall(x,z):return (2140+19+(z+333)*.39)*(1-abs(x/(2629+(z+333)*.39))**3.76)**(1/3.76)
    pts=[]
    for k in range(9):
        t=k/8
        xx=x+257*(t-.5)
        z=-628+81*sin((j+t)*pi)
        pts.append((xx,-wall(xx,z),z))
    rope(pts,13,'eb8857')
    for sign in [-1,1]:
        xx=x+50*sign
        z=pts[4][2]+103*sign
        oval('e28250',(xx,-wall(xx,z),z),(93,19,42),(.34,-.55*sign,-.26*x/1500),9)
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
def felt_leaf(shade,point,size,rotation):
    oval(shade,point,size,rotation,8)
    mat=Euler(rotation).to_matrix()
    def st(u,v):
        return Vector(point)+mat@Vector((size[0]*u,size[1]*v,size[2]*math.sqrt(1-u*u-v*v)))
    # Small paired stitches up the leaf spine, with a raised contrasting folded edge.
    for a in [-.54,-.18,.18,.54]:
        rod('e7db8a',st(a-.12,-.07),st(a+.12,.07),1.74,n=5)
    for a in [-.48,0,.48]:
        rod('a7c95f',st(a-.17,.67),st(a+.17,.67),1.3,n=5)
for j in range(2):
    for i in range(13):
        a=i*2.4
        r=51*math.sqrt(i/12)
        felt_leaf(['315f49','558f60','87af54','b7d471'][3-i//4],(r*cos(a),r*sin(a),51-r*.62),(43,19,15),(0,-.97+.061*i,a))
    if j:daisy(0,0,83,38,'ff8398')
    save('SM_Echeveria'+str(j))
# Fiddleheads and miniature wildflowers among the succulent cuttings.
for k in range(2):
    for j in range(5):
        a=j*2.4
        x,y=28*cos(a),28*sin(a)
        felt_leaf(['517d38','6d9941','538550'][j%3],(x,y,18),(37,16,12),(0,-.46,a))
    for j in range(3):
        a=j*2.4
        x,y,z=25*cos(a),25*sin(a),58+24*j
        rod('59733c',(x*.5,y*.5,7),(x,y,z),4,n=7)
        if k:daisy(x,y,z,18 if j==0 else 25,'fff2a1' if j!=1 else 'fe865b')
        else:
            rope([(x+17*cos(t*.41),y,z+17*sin(t*.41)) for t in range(14)],5,'a2c64d')
            for m in range(4):
                oval('93bc4b',(x+(-1)**m*12,y,z-18-m*8),(17,7,5),(0,(-1)**m*-.52,0),6)
    save('SM_Sprig'+str(k))
# Low-relief planting token. The vine sits on the soil and the leaves can pulse independently.
for i in range(36):
    a,b=tau*i/36,tau*(i+1)/36
    def knot(t):return (44*cos(t),44*sin(t),4+1.3*sin(3*t))
    rod('396129',knot(a),knot(b),3.9,n=7)
    rod('ffe782',Vector(knot(a))+Vector((0,0,3)),Vector(knot(b))+Vector((0,0,3)),1.6,n=6)
    if i%4==0:oval('b7eb50',knot(a),(8,4,2.4),(0,0,a+1.05),6)
save('SM_PlantVine')
for sign in [-1,1]:
    # Pointed leaves with folded faces and a bright raised midrib.
    a=Vector((0,-15,7)); b=Vector((sign*(24 if sign==1 else 26),27 if sign==1 else 12,24 if sign==1 else 18))
    perp=Vector((b.y-a.y,a.x-b.x,0)).normalized()
    off=len(verts)
    for i in range(11):
        t=i/10; r=.25+14*sin(t*pi)**.87
        pt=a.lerp(b,t)+Vector((0,0,4*sin(t*pi)))
        for j in (-1,0,1):verts.append((pt+perp*(j*r)+Vector((0,0,(1-abs(j))*r*.35)))*.01)
        if i:
            n=off+i*3
            for j in [0,1]:face((n-2+j,n+j+1,n+j,n-3+j),['8fdf19','e8ff57'][j])
    rope([a,a.lerp(b,.5)+Vector((0,0,10)),b],1.6,'fff4ab')
rod('bae337',(0,-32,6),a,3,n=7)
save('SM_PlantBud')
# Bank only on non-walkable plots. A low, interlocking moss and loam edge.
piece('503729',(0,0,1),[(0,52),(7,55),(13,43)],9,rough=.08)
for j in range(8):
    a=j*2.4
    r=32+9*sin(7*a)
    oval(['506b34','688241','7c9143','455f36'][j%4],(r*cos(a),r*sin(a),11),(23,19,10),(0,-.17,a),6,.12)
save('SM_MossBed')
# A thin hand-bound soil seam. At most 0.12 tiles high, clear of the playable side.
rod('593422',(-400,0,1),(400,0,1),13,n=9)
for j in range(40):
    x=-390+20*j
    rod('d59b5d',(x-6,-4,13.1),(x+6,4,13.1),1.6,n=5)
for j in [2,6,7,14,20,31,35]:
    x=-390+20*j
    for k in [-1,1]:
        oval(['748733','94af50'][j%2],(x+6*k,k,14),(10,5,2),(.22,.13*k,.75*k),6)
save('SM_BedSeam')
exec((base/'Tools/pot_wilds.py').read_text())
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
