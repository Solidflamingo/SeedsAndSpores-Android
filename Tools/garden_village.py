"""Hand-modelled set dressing for the perimeter, exported in cm with the gardener palette."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'orchard.py').read_text().split('for i,color in enumerate')[0])
from mathutils import Quaternion
random.seed(619)
coral='d97847'; honey='ffcf69'; aqua='19c1b3'; tan='e29855'
green='6b9732'; lilac='ebabff'; white='fff5cf'; rust='b23c21'; stone='b4a78b'
def box(p,rad,c,rot=(0,0,0)):
    start=len(verts)
    matrix=Euler(rot).to_matrix()
    for z in [-1,1]:
        for x,y in [(-1,-1),(1,-1),(1,1),(-1,1)]:
            verts.append((Vector(p)+matrix@Vector((x*rad[0],y*rad[1],z*rad[2])))*.01)
    for face in [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:
        faces.append(tuple(start+j for j in face));inks.append(palette.index(c))
def cobble(x,y,z,r,col=stone):
    piece(col,(x,y,z),[(-5,r*.9),(3,r),(7,r*.84)],8,(1,.75,1),rough=.11)
def door(x,y,z,r,round=False):
    for j,(c,k) in enumerate([(leather,1.25),(honey,1.10),(dark,1.02),(teal if not round else 'ffd020',.91)]):
        rod(c,(x,y-3*j,z),(x,y-3*j-4,z),r*k,n=18)
        if not round:box((x,y-3*j-2,z-r*.55),(r*k,2,r*.56),c)
    if not round:
        for j in range(-2,3):box((x+r*.29*j,y-13,z-r*.09),(1,1,r*(.95-.07*j*j)),pine)
        pip((x+r*.52,y-17,z-r*.32),6,honey)
    else:
        for a in [0,pi/2]: box((x,y-14,z),(r,2,2.7),leather,(0,a,0))
        box((x,y-13,z-r),(r*1.34,13,4),leather)
def barrel(x,y,r):
    piece(tan,(x,y,0),[(0,r*.8),(r*.96,r),(r*1.77,r*.86)],12)
    for h in [.25,1.38]:ring('5c5342',r*h,r*.965,r*.15,(x,y))
    ring(leather,r*1.69,r*.95,r*.19,(x,y))
    ring(teal,r*1.8,r*.77,1,(x,y))
def bed(x,y,s,tint):
    leaves((x,y,2),s,10)
    for j in range(4):
        a=j*2.4
        dx=x+.48*s*cos(a);dy=y+.48*s*sin(a);dz=s*(.55+.16*(j%2))
        rod(leaf,(x,y,3),(dx,dy,dz),2,n=4)
        flower(dx,dy,dz,.25*s,tint,5)
def stem(p,h):
    x,y,z=p
    rod(leaf,p,(x+8,y,z+h),9,5)
    for j in range(3):blade((x+3,y,z+.58*h),2.5*j,53,19,lime if j%2 else green,25)
    flower(x+8,y,z+h,30,honey)
def slates(p,outline,n,colors):
    # Rounded, individually overlapped courses, darker under every lip.
    x,y,z=p
    piece(leather,p,[(h,r*.96) for h,r in outline],n*2)
    for k in range(len(outline)-1):
        h,r=outline[k];hh,rr=outline[k+1]
        for j in range(n):
            a=tau*(j+.5*(k%2))/n
            dx=(r-rr)*.5;dz=(hh-h)*.5
            tilt=math.atan2(dz,dx)
            center=(x+(r-dx)*cos(a),y+(r-dx)*sin(a),z+h+dz+5)
            piece(colors[(2*k+j+(j//3))%len(colors)],center,[(-8,.88),(-4,1),(4,.99),(9,.79)],9,
                (math.hypot(dx,dz)*1.45+3,pi*r/n*1.18,1),(0,tilt,a),.026)
# The Keeper's cottage. A bent chimney and a sprout grow from an acorn roof.
piece(cream,(0,0,0),[(0,154),(55,164),(179,153),(204,169)],20)
for h,r,v,c in [(0,165,22,'716c53'),(28,166,14,leather),(165,173,17,leather),(182,183,12,gold)]:ring(c,h,r,v,n=24)
for i in range(14):
    a=tau*i/14
    rod(leather,(156*cos(a),156*sin(a),17),(157*cos(a),157*sin(a),183),8,11,6)
door(0,-165,84,58)
for i in [-1,1]:
    door(i*112,-114,104,31,True)
    bed(i*116,-142,46,lilac)
    for j in range(4):cobble(160*i,-33+j*39,6,29)
for j in range(3):box((0,-189-j*24,18-6*j),(79+j*6,15,5),[leather,tan,'d1ab83'][j])
for j in range(5):cobble(-85+j*45,-264+7*cos(j),2,23)
slates((0,0,0),[(194,209),(222,200),(262,164),(307,119),(337,67),(347,20)],18,[coral,rust,coral,'ed3024',rust])
# Dormer with brass rim, timber cheeks, striped leaf hood.
box((0,-158,247),(49,32,38),leather)
door(0,-189,249,38,True)
for sign in [-1,1]:
    box((sign*33,-171,295),(45,62,8),teal,(0,sign*.53,0))
    box((sign*33,-229,295),(45,6,8),honey,(0,sign*.53,0))
for j in range(5):
    ring('716c53' if j%2 else '988363',264+j*24,32,25,(108,48))
ring(leather,378,40,18,(108,48));ring(dark,396,28,2,(108,48))
stem((0,0,338),60)
for i in range(8): blade((0,0,347),i*tau/8,101,26,lime if i%3 else leaf,-32)
for j in range(7):
    a=j*.55
    leaves((183*cos(a),183*sin(a),2),68)
barrel(-199,-71,39)
bed(188,-83,72,white);bed(-185,7,55,honey)
finish('KeeperCottage',0,0)
# Four canvas sails rotate about the mill hub.
piece('ece1b5',(0,0,0),[(0,126),(69,103),(283,82),(295,91)],14)
for h,r in [(0,129),(51,118),(211,96),(280,109)]:ring(leather,h,r,15)
for j in range(9):
    a=tau*j/9
    rod(tan,(110*cos(a),110*sin(a),50),(87*cos(a),87*sin(a),285),7)
door(0,-116,53,41)
door(-50,-85,165,21,True)
slates((0,0,0),[(285,132),(317,113),(370,71),(406,18)],13,[teal,aqua,teal])
pip((0,0,419),22,gold)
rod(leather,(0,0,254),(0,-169,254),24)
for sign in [-1,1]:bed(sign*115,-49,68,cream)
finish('Windmill',7,0)
for j in range(4):
    a=j*pi/2
    def part(u,v,w,h,c,dep=0):
        box((u*cos(a)-v*sin(a),dep,u*sin(a)+v*cos(a)),(w,4,h),c,(0,-a,0))
    part(111,0,110,6,leather)
    for k in range(5):part(90+k*28,24,13,19,cream if k!=3 else teal,1)
    part(146,46,68,3,straw)
rod(dark,(0,-16,0),(0,16,0),32)
pip((0,-18,0),23,gold)
finish('MillSails',7,0)
# Pitched glass propagation house with two wings, copper ridge and vents.
box((0,0,66),(202,117,64),'91ccff')
for j in range(-3,4):
    for sign in [-1,1]:
        box((j*59,sign*121,66),(27,3,59),teal)
        box((j*59,sign*125,76),(21,2,40),aqua)
        box((j*59,sign*61,172),(30,78,4),['91ccff','bed5cf',aqua][(j+sign)%3],(-sign*.64,0,0))
        box((j*59-28,sign*61,176),(4,83,5),cream,(-sign*.64,0,0))
        box((j*59-28,sign*126,67),(4,6,66),cream)
for s in [-1,1]:
    for z in [10,126]:box((0,s*123,z),(212,7,8),leather)
    for j in range(4):bed(s*(55+38*j),-145,36,[honey,cream,lilac,coral][j])
box((0,0,225),(223,11,8),gold)
for s in [-1,1]:pip((s*219,0,238),13,gold)
door(0,-135,51,39)
finish('Glasshouse',13,0)
# Market awning and produce in wooden crates.
for x in [-141,141]:
    for y in [-80,80]:rod(leather,(x,y,0),(x,y,185),7)
for j in range(9):
    x=36*(j-4)
    col=cream if j%2 else 'ed3024'
    for s in [-1,1]:
        box((x,55*s,193),(18.2,67,6),col,(-s*.44,0,0))
        oval(col,(x,114*s,163),(18,5,20),n=7)
    rod(leather,(x,-81,50),(x,81,50),12,n=6)
box((0,-79,43),(154,32,39),tan)
for j in range(5):
    x=(j-2)*58
    box((x,-94,88),(26,31,12),leather)
    for k in range(6):pip((x+(k%3-1)*16,-108+(k//3)*20,103),12,[coral,lime,red,honey,lilac][j])
barrel(190,-14,36)
bed(-183,-42,53,lilac)
finish('FarmStand',19,0)
# Water garden. Wavy shoreline, broad pools of colour and clumps of reeds.
for j,(z,r,c) in enumerate([(0,308,'385824'),(3,292,'918269'),(7,267,teal),(10,230,aqua),(12,191,teal)]):
    piece(c,(j*4,0,z),[(-2,r),(1,r)],28,(1,.71,1),rough=.05)
for j in range(30):
    a=tau*j/30
    x,y=279*cos(a),199*sin(a)
    if j%3:cobble(x,y,6,random.uniform(29,49),[stone,'716c53','988363'][j%3])
    if j%5<2:
        leaves((x,y,8),72,9)
        if j%2:
            for k in range(3):
                h=83+17*k
                rod(leaf,(x+12*k,y,0),(x+12*k+5,y-11,h),3,n=5)
                pip((x+12*k+5,y-11,h),7,leather,2.6)
for x,y in [(119,74),(-98,-60),(-185,42),(27,-96)]:
    for k in range(3):
        ring(green if k else leaf,13+k*2,42-k*8,3,(x+k*22,y-k*21))
    flower(x,y,23,34,lilac,9);flower(x,y,31,18,cream)
for x,y in [(-87,87),(53,41),(165,-21)]:
    for k in range(2):box((x+17*k,y+12*k,16),(19+6*k,2,1),'bed5cf')
finish('LilyPool',0,8)
# Garden plots with cabbage rosettes, pumpkins or rows of flowers.
for j in range(3):
    box((0,0,5),(153,88,6),'5c5342')
    for s in [-1,1]:
        box((s*155,0,16),(6,92,14),leather)
        box((0,s*88,16),(160,5,14),tan)
    for k in range(8):
        x=(k%4-1.5)*72;y=(k//4-.5)*84
        leaves((x,y,11),52,8)
        if j==0:
            pip((x,y,34),32,green)
            leaves((x,y,44),33,8)
        elif j==1:
            for m in range(7):pip((x+18*cos(m*tau/7),y+18*sin(m*tau/7),38),19,coral if m%2 else tan,1.24)
            rod(leaf,(x,y,51),(x+6,y,76),7,5)
        else: flower(x,y,40,32,[cream,lilac,honey][k%3])
    finish('Allotment'+str(j),6+j*4,8)
# Low timber edging.
for x in [-94,-47,0,47,94]:
    box((x,0,38),(15,6,38),tan)
    piece('d1ab83',(x,0,76),[(0,21),(18,2)],4,(1,.51,1),(0,0,pi/4))
for z in [20,58]:box((0,6,z),(119,7,6),leather)
leaves((60,-9,0),40)
finish('Pickets',0,12)
# Curving perennial borders and flowering shrubs.
for i in range(3):
    for j in range(5):
        x=(j-2)*49;y=24*sin(j)
        spray(x,y,26,57,34,[pine,leaf,green])
        leaves((x,y,45),52,6)
        daisies(x,y,69,14,[lilac,'ffcf69','91ccff'][i] if j%3 else cream)
    finish('Drift'+str(i),3*i+3,12)
# Floating shapes are kept small and share an instanced mesh.
pip((0,0,0),13,'ece1b5')
finish('ChimneyPuff',15,12)
for sign in [-1,1]:
    oval(honey,(sign*9,2,5),(8,11,3),(0,-.62*sign,0),n=6)
    oval(coral,(sign*7,-8,4),(6,7,2),(0,-.62*sign,0),n=6)
rod(dark,(0,-9,2),(0,10,3),2,n=5)
finish('Skipper',16,12)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'GardenVillage.blend'))
