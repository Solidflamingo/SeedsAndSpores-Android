"""Blender botanical cast. Units are cm. The positive X axis faces the player."""
from pathlib import Path
import json, math, random
tools=Path(__file__).resolve().parent
exec((tools/'garden_cast.py').read_text().split('def face(')[0])
out=tools.parents[1]/'Exports'/'Nursery'
out.mkdir(exist_ok=True)
refresh=set(os.environ.get('GROVE_MODELS','').split())
if refresh:
    # Retain UV positions for previously imported meshes.
    palette[:]=(out/'palette.txt').read_text().split()
    exec('def save('+source.split('def save(')[1].split("dark=")[0].replace('    mesh.update()','    mesh.update()\n    for f in mesh.polygons: f.use_smooth=True').replace('    bpy.ops.export_scene.fbx(', '    if name[3:] in refresh:bpy.ops.export_scene.fbx('))
# Share a single hand-painted atlas. Project local colour across whole crowns so
# veins, flecks and root shadows continue across polygon boundaries.
export_mesh=save
old_writer=source.split('def save(')[1].split("dark=")[0]
a=old_writer.index('        for j,i in enumerate(face.loop_indices):')
b=old_writer.index('    ob=bpy.data.objects',a)
old_writer=old_writer[:a]+"""        for i in face.loop_indices:
            co=mesh.vertices[mesh.loops[i].vertex_index].co
            side=.85*co.y+.26*co.x
            rise=co.z-.22*co.x
            uv.data[i].uv=(u+.026*max(-1,min(1,side/span)),v+.026*max(-1,min(1,2*(rise-zmin)/height-1)))
""" + old_writer[b:]
old_writer=old_writer.replace("    mesh.update()","""    mesh.update()
    for f in mesh.polygons:f.use_smooth=True
    span=max(max(abs(v.x),abs(v.y)) for v in verts)+.001
    zmin=min(v.z for v in verts)
    height=max(v.z for v in verts)-zmin+.001""").replace("    bpy.ops.export_scene.fbx(","    if not refresh or name[3:] in refresh:bpy.ops.export_scene.fbx(")
exec("def save("+old_writer)
upgraded={'h04Y','h02U','h02W','h02L','h02P','h02O','h05E'}
grades=['Chipped','Flawed','Normal','Flawless','Perfect','Great']
rim=['ded8ba','7dd76b','ffcf57','e39cff','fa7923','ef5363']
ink='25182b'; ivory='fffbdf'; blush='ff8069'; bronze='945329'; sea='146048'
V=Vector
def dot(c,p,r):oval(c,p,(r,r,r),n=8)
def stalk(c,points,w,end=1):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        d=(end-w)/(len(points)-1)
        rod(c,a,b,w+d*i,w+d*(i+1))
        if i:dot(c,a,w+d*i)
def blade(c,p,q,w,bend=0,thick=3,lobe=0,normal=(.72,0,.7),curl=0):
    # Swept tapered blade, curved midrib with a rolled margin.
    v=V(q)-V(p); across=V(normal).cross(v).normalized()
    if not across.length:across=V((0,1,0))
    up=v.normalized().cross(across)
    base=len(verts)
    piece(c,p,[(i,1) for i in range(9)],8)
    for i in range(9):
        t=i/8;s=sin(pi*t);r=(s**.66+.025)*(1+.14*t)*(1+lobe*cos(t*6*pi))
        for j in range(8):
            a=tau*j/8
            verts[base+8*i+j]=.01*(V(p)+v*t+across*(cos(a)*w*r+curl*s)+up*(bend*s+thick*(sin(a)+.65*cos(a)**2)*r))
def nursery_face(p,r,c,mood=0,wide=1):
    p=V(p);oval(c,p,(r,r*wide,r*.94),n=16)
    for s in [-1,1]:
        e=p+V((.822,s*.401*wide,.37))*r
        if mood==1 or (mood==2 and s==-1):
            stalk(ink,[e+V((0,-.14*r,0)),e+V((0,0,.11*r)),e+V((0,.14*r,0))],.057*r,.057*r)
        else:
            oval(ink,e,(.135*r,.157*r,.218*r),(0,-.43,.09*s),n=12)
            dot(ivory,e+V((.087,.035,.126))*r,.062*r)
        oval(blush,p+V((.77,s*.61*wide,.15))*r,(.081*r,.14*r,.078*r),n=8)
        rod(ink,p+V((.99,0,.062))*r,p+V((.975,.12*s,.14))*r,.04*r)
def petals(p,n,r,w,c,h=None,lift=0,offset=0,bend=3,lobe=0,curl=0):
    for i in range(n):
        a=(i+offset)*tau/n
        blade(c if i%2==0 or not h else h,p,V(p)+V((-.64*r*cos(a)+lift,r*sin(a),.768*r*cos(a)+lift)),w,bend,4,lobe,curl=curl)
def cluster(p,r,c,h,n=5):
    for i in range(n):
        a=tau*i/n
        oval(c,V(p)+V((-.44*cos(a),.67*sin(a),.5*cos(a)))*r,(r*.39,r*.41,r*.39),n=8)
    dot(h,V(p)+V((.22,0,.22))*r,.32*r)
def fan(p,r,c,h):
    x,y,z=p
    for k in range(-2,3):
        blade(c if k%2 else h,p,(x-r*.42,y+r*.54*k,z+r*(1.32-abs(k)*.4)),r*.28,4,3,.16)
def bell(p,c,h,r=1,dir=(.55,0,-.8)):
    v=V(dir).normalized();R=v.to_track_quat('Z','Y')
    piece(c,p,[(0,4),(4,12),(17,14),(27,17),(30,22),(33,22)],14,(r,r,r),R)
    for i in range(6):
        a=tau*i/6
        dot(h,V(p)+R@V((18*cos(a),18*sin(a),32))*r,5*r)
    rod(yellow,V(p)+v*31*r,V(p)+v*42*r,2*r);dot(gold,V(p)+v*42*r,4*r)
def gills(p,c,h,r,tilt):
    R=Euler(tilt).to_matrix()
    piece(c,p,[(-3,3),(0,31),(5,34),(13,29),(21,20),(24,6)],16,(r,r,r),tilt)
    for i in range(13):
        a=i*tau/13
        oval(h,V(p)+R@V((18*cos(a),18*sin(a),0))*r,(14*r,2*r,2*r),(R@Euler((0,-.05,a)).to_matrix()).to_quaternion(),n=7)
def leafbase(z,r,n=7):
    for i in range(n):
        a=tau*i/n
        blade([jade,sea,lime][i%3],(0,0,z),(r*cos(a),r*sin(a),z+11+(i%3)*8),r*.27,6,4,.1,(0,0,1))
def hybrid_bud(k):
    # A closed flower with a glimpse of its own colour between the folded sepals.
    style,col,tip=forms[k]
    # Separate two families whose closed buds previously looked identical.
    if k=='h04Z':
        for j in (-1,1):
            blade(lime,(0,0,23),(0,j*31,66),10,7,4,curl=j*4)
    if k=='h059':
        piece(honey,(0,0,34),[(0,8),(27,6),(37,2)],9)
    lobes=4+tiers[k]%4
    size=20+tiers[k]*.6
    oval(col,(0,0,28),(size*.75,size,size*1.21),n=13)
    for i in range(lobes):
        a=i*tau/lobes
        b=V((cos(a),sin(a),0))
        blade(jade if i%2 else leaf,(0,0,1),b*size+V((0,0,36)),13,7,3,normal=(cos(a),sin(a),-.35))
        oval(tip,b*size*.46+V((0,0,45)),(7,7,11),(0,.25,a))
def crown(k,small=False):
    if k=='n00H':
        royal_keeper()
        return
    if k in ('h01O','h02U'):
        bloodroot(k=='h02U')
        return
    evolved=k=='h05E'
    k={'h04Y':'h015','h02W':'h01B','h02L':'h018','h02P':'h017','h02O':'h01A','h05E':'h016'}.get(k,k)
    p=(-6,0,101)
    if k in ['h04Z','h04W','h03Z','h035','h04U']:
        for i in range(3 if k=='h035' else 1):
            y=(i-1)*31 if k=='h035' else 0
            for j in range(5-i):
                rod(leaf if k=='h035' else leather,(0,y,16+26*j),(-5,y,44+26*j),12 if k=='h035' else 25-2*j)
                if k=='h035':ring(lime,39+26*j,14,5,(0,y))
            if k=='h035':fan((0,y,145-i*26),32,lime,leaf)
        if k=='h04W':
            for i in range(5):piece(pine if i%2 else jade,(-8,0,57+i*25),[(0,60-i*9),(14,39-i*6),(50,2)],13,rough=.15)
            for s in [-1,1]:oval(bronze,(22,s*35,87),(10,12,22))
        elif k!='h035':
            for i in range(10):
                a=i*2.4;x=44*cos(a);y=49*sin(a);q=(x,y,126+16*sin(3*a))
                rod(bronze,(0,0,81),q,8,4)
                if k=='h03Z':fan(q,25,jade,lime)
                else:
                    oval(leaf if i%2 else jade,q,(26,28,24),rough=.1)
                    if k=='h04U':cluster((x+12,y,q[2]-9),13,cream,ivory)
                    else:rod(bronze,q,(x,y,q[2]+34),8,1)
        face((45,0,94) if k=='h04W' else (16,0,63),24,'a1cb4a' if k=='h035' else 'bc8043',1)
        return
    rod(sea,(0,0,12),p,15,9)
    if k=='n000':
        # Crane head, pointed green spathe and a swept fan of orange sepals.
        for s in [-1,1]:
            blade(jade,(0,0,23),(-14,s*63,105),20,9)
            blade(lime,(0,0,23),(10,s*54,76),9,3)
        for i in range(6):
            blade(orange if i%2 else yellow,(-8,16,102),(-18,-77+i*19,137+43*sin(i*.55)),12,7,5,curl=-11)
        for y in [21,49]:
            blade(blue,(-4,-11,100),(-15,y,163),10,4)
        blade(sea,(-3,-55,82),(3,84,128),24,5,9)
        blade(rose,(7,-50,89),(3,84,128),6,9)
        face((13,1,104),24,'ff9f34',2)
        if young:rod(yellow,(28,13,106),(36,48,110),11,1)
    elif k=='h015':
        for s in [-1,1]:
            for j in range(4):
                blade(c,(0,0,94),(-14,s*(37+13*j),176-j*25),18,5,6,.19,curl=9*s)
                stalk(h,[(1,0,107),(9,50*s,106),(17,(70-j*8)*s,77),(23,(51-j*7)*s,39+j*4)],2.4,1)
            blade(h,(0,0,100),(-23,s*24,176),11,5)
        face((10,0,104),31,'865092',0,1.18)
        if young:
            for s in [-1,1]:rod(cream,(37,s*12,104),(36,s*11,95),3,1)
    elif k in ['h018','n00E','h054','n00F','h041','h051']:
        if k=='h018':stalk(leaf,[(0,0,25),(-17,-27,106),(-16,-8,162),(-12,32,150)],9,6)
        elif k in ['n00F','h054']:
            for s in [-1,1]:
                stalk(leaf,[(0,0,31),(-15,s*34,105),(-18,s*27,147),(-9,s*11,171)],6,3)
                blade(lime,(0,0,26),(-15,s*58,86),12,7)
        else:
            stalk(jade,[(0,0,58),(-21,-9,115),(-15,0,157)],8,5)
        for j in range(10 if k!='n00E' else 5):
            y=(-1)**j*(28+j*2);z=155-11*j
            q=(-6,y,z)
            if k=='h018':
                y=(-1)**j*(31+11*sin(j*.65))
                q=(-6,y,z)
                if j<2:stalk(leaf,[(-12,-5,156),(-7,y,164),q],5)
                else:rod(jade,(-6,(-1)**j*(31+11*sin((j-2)*.65)),z+23),q,3)
            elif k in ['n00F','h054']:
                y=(-1)**j*(12+3*j)
                q=(-10,y,176-j*9)
            else:
                y=(-1)**j*(16+6*j)
                z=160-17*j if k=='n00E' else 158-10*j
                q=(-12+5*sin(j),y,z)
                stalk(jade,[(-15,-3,z-32),(-13,y*.67,z-19),q],5,3)
                blade(lime,(-16,0,z-42),(-7,y*1.41,z-21),9,3)
            if k=='h018':
                blade(mint if j%2 else sky,q,(11,y*1.39,z-40),14,10,6,curl=11)
                blade(teal,q,(4,y*1.25,z-26),7,4)
            elif k=='n00E':
                direction=V((.65,y/46,.42)).normalized()
                bell(q,c,h,1.05,direction)
                end=V(q)+direction*34
                oval(wine,end,(13,13,13))
                dot(yellow,end+direction*11,6)
            elif k=='h051':bell(q,c,h,.54,(.5,y/50,-.75))
            else:
                if k=='n00F':blade(purple,q,(1,y*1.35,q[2]+13),7,4)
                cluster(q,14+j*.55,c,white if k!='h041' else yellow)
                if k=='h054':blade(blue,q,(-30,y*1.5,z+25),6)
        face((14,0,81),25,mint if k=='h018' else h,1)
    elif k in ['h01A','h033','h02V','h03Y','h04S','h04T']:
        for i in range(9):
            a=i*2.4;y=62*sin(a);q=(-19+25*cos(a),y,121+41*cos(a))
            if k=='h04S':
                blade(leaf,(0,0,32),(35,y,25+i*3),17,60,4,curl=25)
            elif k=='h04T':
                blade(jade,(0,0,20),(-7,y*1.15,83+22*cos(a)),9,8)
                cluster((0,12*sin(a),79+i*12),18,cream,lime)
            else:
                blade(c,(0,0,26),q,(5 if k=='h01A' else 20) if k!='h02V' else 29,6,4,.39 if k=='h02V' else .09)
                for j in range(1,5):
                    v=V((0,0,26)).lerp(V(q),.17*j)
                    if k=='h03Y':oval(pine,v+V((7,0,6)),(6,9,10))
                    elif k=='h01A':
                        for s in [-1,1]:blade(c if i%2 else h,v,v+V((4,14*s,16)),5,4,3,.15)
                    else:rod(h,v,v+V((3,12,12)),2,1)
        face((34,0,91) if k=='h04S' else (17,0,65),25,cream if k in ['h01A','h033'] else '9fd56d',1)
    elif k in ['h016','h029','n001','e006','n00C']:
        if k=='n001':
            for i in range(6):
                a=i*tau/6;q=(27*cos(a),44*sin(a),100+38*cos(a))
                rod(leaf,(0,0,31),q,6)
                oval(wine,q,(21,20,15))
                for j in range(9):
                    b=tau*j/9;e=V(q)+V((18*cos(b),22*sin(b),20))
                    rod(rose,q,e,1.5);dot('ff9d99',e,4)
        elif k=='n00C':
            for i in range(13):
                a=tau*i/13;q=(-8-31*cos(a),50*sin(a),102+39*cos(a))
                dot(leaf,q,14);rod(cream,q,(-5-48*cos(a),72*sin(a),103+61*cos(a)),8,1)
                if i%2:cluster(V(q)+V((16,0,9)),22,rose,yellow)
        elif k=='h016':
            count=54 if evolved else 26
            for i in range(count):
                a=i*2.4;t=1-2*(i+.5)/count
                q=V(p)+V((48*cos(a)*math.sqrt(1-t*t),58*sin(a)*math.sqrt(1-t*t),55*t+17))
                rod(red,p,q,3,2);cluster(q,11,c,orange)
        else:
            for i in range(7 if k=='e006' else 14):
                a=tau*i/(7 if k=='e006' else 14)
                q=(-8+38*cos(a),58*sin(a),113+12*cos(a))
                blade(c,p,V(q)+V((0,0,57 if k=='e006' else 27)),13 if k=='e006' else 7,-16,4,.26,curl=12)
                end=(-20+55*cos(a),71*sin(a),139+28*sin(a*2))
                stalk(h,[p,q,end],2.5,1);oval(yellow,end,(4,7,3))
        face((32 if k=='h016' else 16,0,100),26,'ff7751' if k!='n001' else 'bedf66',2)
    elif k in ['h017','n00A','h05A','h02J','h05G']:
        for j in range(5):
            a=j*2.4;t=(-10+16*cos(a),43*sin(a),133+26*cos(a))
            rod(jade,(0,0,52),t,6)
            if k=='h02J':
                oval(c,t,(17,21,32),rough=.22)
                for i in range(4):dot(wine,V(t)+V((8,8*sin(i*2),-20+12*i)),8)
            else:
                for i in range(7):
                    b=tau*i/7;q=V(t)+V((12*cos(b),22*sin(b),18*cos(b)))
                    if k=='h05G':blade(pink,t,q+V((0,0,20)),9,6)
                    elif k=='h05A':petals(q,5,15,6,white);dot(rose,q+V((6,0,4)),4)
                    else:cluster(q,13 if k=='h017' else 10,c,h if k=='h017' else yellow,4 if k=='h017' else 5)
        face((20,0,81),25,h if k=='h02J' else 'f3ba86',1)
    elif k in ['h059','h04V','n008','h05C','h02N','h04X']:
        if k=='h059':
            for i in range(13):
                a=tau*i/13
                blade(wine,(0,0,25),(49*cos(a),62*sin(a),107-40*cos(a)),23,9,4,.21,(0,0,1))
            piece(cream,(0,0,56),[(0,22),(40,21),(104,13),(127,6),(130,1)])
            face((27,0,69),21,'df815e',2)
        elif k=='h04V':
            piece(wine,(0,0,22),[(0,17),(14,33),(43,42),(70,31),(96,37)],18)
            ring(rose,114,44,12);ring(ink,126,34,2)
            stalk(leaf,[(-29,0,100),(-37,0,145),(-10,0,156)],5)
            oval(lime,(-13,0,152),(31,40,8),(0,.34,0))
            face((32,0,70),25,'da6143')
        else:
            for i in range(3):
                y=[-42,42,0][i];z=[90,107,154][i];q=(-6,y,z)
                stalk(leaf,[(0,0,24),(-18,y,z-5),q],6)
                if k=='h02N':
                    piece(orange,q,[(-51,2),(-31,19),(-14,22),(-3,13),(0,2)],8)
                    for j in range(6):
                        a=tau*j/6;stalk(yellow,[q,(22*cos(a),y+22*sin(a),z-21),(-6,y,z-50)],1.5)
                elif k=='n008':
                    piece(purple,q,[(-40,24),(-26,25),(-7,21),(5,10),(7,4)],14,rot=(0,-.32,0))
                    oval(ink,(12,y,z-25),(7,14,14))
                else:bell(q,c,h,1.06,(.68,0,-1 if k=='h05C' else .75))
            face((12,0,93),24,h,0)
    elif k in ['h014','h02K','n004','h053','h056','n005']:
        for s in [-1,1]:
            if k in ['h014','h02K']:
                blade(h,p,(-5,75*s,92),13,6,4,.26,curl=s*14)
                blade(c,p,(-20,s*19,174),19,8)
                oval(c,(11,s*12,87),(29,27,28))
                if k=='h02K':
                    for i in range(5):rod(wine,(3,s*8,110+10*i),(3,s*21,117+10*i),2)
            elif k=='n005':
                blade(white,p,(-7,s*74,137),11,5,4,curl=s*16)
                stalk(white,[p,(14,s*24,76),(28,s*31,48),(25,s*51,61)],8,2)
                blade(cream,p,(-12,s*21,166),11,6)
            else:
                blade(c,p,(-9,s*43,173 if k=='n004' else 145),22,8,5,.2)
                blade(h,p,(21,s*64,84 if k=='n004' else 63),25,6,4,.16)
                blade(yellow,p,(24,s*48,98),6,7)
        blade(c,p,(-19,0,187 if k=='n004' else 157),23,8,4,.15)
        face((25,0,92 if k in ['h014','h02K'] else 111),25,c if k=='h014' else h,2)
    elif k in ['h01B','h05D','h057','h058','h05F','h02Q','n003','h019']:
        if k in ['h01B','h05D','h057']:
            ring(leaf,32,64,10);ring(lime,42,62,4)
            stalk(jade,[(0,0,18),(-5,43,89),(-1,43,112)],4)
            oval(c,(-1,43,118),(14,12,24))
        n,w,l,angle={'h01B':(9,23,59,.3),'h057':(16,11,62,.18),'h05D':(13,12,60,.48),'h058':(14,14,54,.43),'h05F':(13,12,52,.84),'h02Q':(6,30,48,.65),'n003':(6,28,63,.46),'h019':(17,8,65,.28)}[k]
        if k=='h01B':co=('ffe99d','ffbd36')
        else:co=c,h
        for j in range(4 if k in ['h058','h02Q','h05F'] else 3):
            for i in range(n):
                a=tau*(i+j*.45)/n;r=l-j*8
                tip=(-11+r*cos(a),r*sin(a),85+j*18+r*angle-30*cos(a))
                blade(co[j%2],(-5,0,54+14*j),tip,w,7,5,.08,(0,0,1),12 if k=='h02Q' else 0)
        face((24,0,112),26,'ffd462' if k!='h05F' else cream,1)
    else:
        n,w,length,co,center,turn={'hatw':(5,18,66,white,yellow,19),'h050':(7,11,51,cream,jade,3),'h01N':(5,33,60,'ffe7ee','75324a',-4),'h03X':(5,30,59,lime,cream,1),'n002':(10,15,65,purple,white,0),'h040':(12,12,58,ivory,blue,0),'n009':(6,36,66,white,sky,10),'h02M':(23,6,62,lilac,yellow,1),'h02R':(13,12,66,yellow,leather,4),'h04A':(5,36,69,'bd3920',wine,0),'h052':(5,32,59,blue,orange,6),'h055':(4,31,65,purple,pink,3),'h05B':(8,20,61,pink,yellow,3)}[k]
        petals(p,n,length,w,co,None,0,0,5,.14 if k in ['h05B','h052'] else 0,turn)
        if k in ['n002','h040']:
            for j in range(38):
                a=tau*j/38;v=V((-.64*cos(a),sin(a),.77*cos(a)))
                q=V(p)+v*45+V((9,0,10));rod(blue if k=='h040' else lilac,p,q,2);dot(white,q,3)
            for j in range(3):rod(lime,(10,0,122),(14,22*(j-1),148),4);dot(wine,(14,22*(j-1),148),6)
        if k=='h04A':
            for j in range(5):
                a=j*tau/5
                for b in [-.2,0,.2]:
                    dot(cream,(1-32*cos(a+b),49*sin(a+b),109+38*cos(a+b)),5)
            oval(ink,(6,0,111),(31,37,30))
        if k in ['h050','h03X','h055']:
            for s in [-1,1]:
                rod(jade,(0,0,34),(2,44*s,76),5)
                cluster((2,44*s,76),21,co,center)
        face((19 if k!='h04A' else 31,0,117),25,center,0 if k!='hatw' else 2)
exec((tools/'grove_faces.py').read_text())
exec((tools/'grove_growth.py').read_text())
exec((tools/'grove_seeds.py').read_text())
exec((tools/'bloom_tiers.py').read_text().split("if __name__")[0])
exec((tools/'grove_legends.py').read_text())
exec((tools/'grove_spores.py').read_text())
exec((tools/'signature_plants.py').read_text())
exec((tools/'orchard_cast.py').read_text())
exec((tools/'kitchen_cast.py').read_text())
exec((tools/'spore_caps.py').read_text())
exec((tools/'rootstocks.py').read_text())
# Keep the new characters separate from the combination plants' palette globals.
evolution=dict(piece=piece,oval=oval,rod=rod,ring=ring,verts=verts)
exec((tools/'seed_evolution.py').read_text(),evolution)
exec((tools/'ancient_forms.py').read_text(),evolution)
forms['n00H']=('tree',jade,gold)
for key,u in units.items():
    family=u['family'] or key
    style,c,h=forms[family]
    rank=grades.index(u['grade']) if u['grade'] else 4
    random.seed(family)
    young=True
    if u['family']:
        evolution["build"](family,rank,True)
        save('SM_Kernel'+key)
        young=False
        mouths[key]=evolution["build"](family,rank)
        save('SM_Crown'+key)
        continue
    if key in colonies:
        spore_mat(key,True);save('SM_Kernel'+key)
        random.seed(family)
        spore_mat(key,False);save('SM_Crown'+key)
        continue
    hybrid_bud(family);save('SM_Kernel'+key)
    random.seed(family)
    young=False
    if key in signature_ids:
        signature(key)
        rootstock(key)
        save('SM_Crown'+key)
        continue
    if key in varieties:harvest(key)
    else:orchard_cast(key,tiers[key])
    rootstock(key)
    save('SM_Crown'+key)
assert len(palette)<=256
assert len(mouths)==48
(tools.parent/'Source/SeedsAndSpores/Private/SeedSporeMouths.inl').write_text(
    '// Local seed lips in centimetres. Generated by Tools/nursery.py.\n'+
    ''.join('    {TEXT("%s"), FVector(%.3f,%.3f,%.3f)},\n'%(key,v.x,-v.y,v.z) for key,v in sorted(mouths.items())),newline='\n')
(out/'palette.txt').write_text(' '.join(palette))
studio=(tools/'garden_detail.py').read_text().split('# Studio portraits for the command panel')[1]
studio=studio.replace("('SM_Keeper','SM_Flora','SM_Briar')","('SM_Kernel','SM_Crown')").replace("scene.cycles.samples=5","scene.cycles.samples=4").replace("4,-2.7","4,-1.1").replace("else 3.5","else 2.36")
studio=studio.replace('    ob.hide_render=False',"""    local=cam.rotation_euler.to_matrix()
    points=[local.transposed()@v.co for v in ob.data.vertices]
    lo=Vector(tuple(min(p[j] for p in points) for j in range(3)))
    hi=Vector(tuple(max(p[j] for p in points) for j in range(3)))
    cam.location=local@((lo+hi)*.5+Vector((0,0,5)))
    cam.data.ortho_scale=max((hi-lo).x,(hi-lo).y)*1.10
    ob.hide_render=False""")
if refresh:
    studio=studio.replace("    keeper=ob.name==", "    if ob.name[3:] not in refresh:continue\\n    keeper=ob.name==".replace('\\n',chr(10)))
if not os.environ.get("GROVE_GEOMETRY_ONLY"):exec(studio)
else:scene=bpy.context.scene
for i,ob in enumerate([o for o in scene.objects if o.type=='MESH']):
    ob.hide_render=False
    ob.location=(2.1*(i%16),-2.4*(i//16),0)
    ob.rotation_euler[2]=-pi/2
scene.camera=None
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'Nursery.blend'),compress=True)
