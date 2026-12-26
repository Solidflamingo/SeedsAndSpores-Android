"""Vegetable cottages, open threshold modules and the tunnel under the old orchard."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_village.py').read_text().split("# The Keeper's cottage.")[0])
def finish(name,x,y):
    save('SM_'+name)
    bpy.data.objects['SM_'+name].location=(x,y,0)
def tuft(at,axis,w,c,split=False):
    a=Vector(at); d=Vector(axis)
    side=Vector((d.y,-d.x,0)).normalized()
    normal=side.cross(d).normalized()
    rings=[(0,.09),(.28,.63),(.45,.85),(.55,.68),(.72,1),(.88,.83),(.98,.43),(1,.06)] if split else [(0,.05),(.34,.7),(.6,1),(.81,.83),(1,.05)]
    s=len(verts)
    for t,r in rings:
        p=a+t*d+normal*(sin(pi*t)*w*.43)
        for j in range(8):
            v=p+side*(cos(tau*j/8)*r*w)+normal*(sin(tau*j/8)*r*w*.27)
            verts.append(.01*v)
    for k in range(len(rings)-1):
        for j in range(8):
            i=s+k*8; l=(j+1)%8
            faces.append((i+j,i+l,i+l+8,i+j+8));inks.append(palette.index(c))
    last=a
    for t,r in rings[1:-2]:
        end=a+t*d+normal*(sin(pi*t)*w*.43+r*w*.27)
        rod('d7eb60',last,end,2.8-t*2,2.4-t*2,6);last=end
for c in ['a8d332','71b928','40913a','168250','7ace3c','3aa447','da6330','87381e','211529','febd75']:
    if c not in palette:palette.append(c)
def garden_door(r,angle,exit=False):
    # Recessed arched wood and masonry grow directly from the bulb.
    first=len(verts)
    for c,dy,w in [('693421',0,25),('b75b2d',-2,22),('ffbf57',-4,19),('301831',-5,16)]:
        y=-r+dy
        box((0,y+10,13),(w,10,14),c)
        rod(c,(0,y,26),(0,y+21,26),w,n=16)
    for s in [-1,1]:
        for j in range(3):
            box((s*21,-r-4,5+j*10),(4.7,3,4.6),'d88149')
    if not exit:
        box((0,-r-4,47),(6,4,6),honey)
        for s in [-1,1]:
            for j in range(3):
                pip((s*(28+j*6),-r+4+j*3,8),9,green if j else lime,1.3)
            pip((s*31,-r,17),5,white)
    R=Euler((0,0,angle)).to_matrix()
    for j in range(first,len(verts)):verts[j]=R@verts[j]
def round_light(x,y,z,a,r=11):
    d=Vector((sin(a),-cos(a),.45)).normalized();p=Vector((x,y,z))
    for j,col in enumerate([leather,honey,dark,'ffb634']):
        rod(col,p+d*(j*3-9),p+d*(j*3+3),r*(1.3-.18*j),n=14)
    u=Vector((cos(a),sin(a),0))
    rod(leather,p+d*13-r*u,p+d*13+r*u,1.7)
    v=d.cross(u)
    rod(leather,p+d*13-v*r,p+d*13+v*r,1.7)
for col in ('693421','b75b2d','ffbf57','301831','d88149'):
    if col not in palette:palette.append(col)
for i,name in enumerate(['Carrot','Mushroom','Pumpkin','Corn','Radish','Strawberry','Aubergine']):
    if i==0:
        piece('ff8626',(0,0,0),[(-12,38),(12,48),(72,67),(106,67),(124,55),(132,32),(133,9)],24)
        for j in range(11):
            a=j*2.4;z=48+7*j;r=min(66,40+z*.36) if z<104 else 66-(z-104)*.55
            oval('d86019',(r*sin(a),-r*cos(a),z),(19 if j%3 else 11,2.6,3),(0,.1,a))
        for k in range(5):
            a=k*tau/5
            end=Vector((60*cos(a),60*sin(a),44+19*(k%2)))
            stem=Vector((0,0,126));u=Vector((-sin(a),cos(a),0))
            rod(leaf,stem,stem+end,5,2)
            for j in [-1,1]:
                for m in [.23,.51]:
                    tuft(stem+end*m,end*.38+u*23*j,12,'71b928' if k%2 else '40913a')
            tuft(stem+end*.48,end*.6,15,'a8d332')
        round_light(0,-67,83,0,15);r=58
    elif i==1:
        piece('ffe8b7',(0,0,0),[(-6,52),(17,57),(64,40),(89,49)],18)
        rimstart=len(verts)
        piece('ffd3a4',(0,0,68),[(0,42),(10,83),(16,87)],22)
        piece('e53625',(0,0,79),[(0,86),(9,91),(28,80),(50,55),(61,31),(65,4)],22)
        for j in range(12):
            a=j*2.4;z=[18,41,54][j%3];d=[84,64,42][j%3]
            oval(cream,(d*cos(a),d*sin(a),79+z),(5,11,12),(0,-.45-j%3*.255,a))
        oval(white,(0,0,144),(16,15,3))
        # Peaked side over the lane, the eaves turn up above both thresholds.
        for v in verts[rimstart:]:
            v.x*=.87;v.y*=.87
            v.z+=.15-.19*v.y
        r=54
    elif i==2:
        for j in range(10):
            a=j*tau/10
            oval('ef7321' if j%2 else 'ff8e21',(45*cos(a),45*sin(a),56),(39,25,59),(0,.1,a),n=14)
        rod('376631',(0,0,91),(0,0,132),18,10)
        rod('5e8835',(0,0,127),(23,1,150),11,7)
        tuft((2,2,114),(-60,34,11),32,'40913a',True)
        for j in range(13):
            a=j*.5
            pt=(35+j*2,16*cos(a),127+15*sin(a))
            if j:rod(lime,last,pt,3)
            last=pt
        round_light(0,-69,86,0,12);r=76
    elif i==3:
        piece(honey,(0,0,0),[(-6,49),(107,51),(140,38),(159,14)],18)
        for j in range(8):
            z=38+j*16
            radius=[52,53,54,53,51,45,38,25][j]
            for m in range(14):
                a=m*tau/14
                oval(['ffcb25','ffe553','ffb721'][(m+j*j)%3],(radius*cos(a),radius*sin(a),z),(11,13 if j<6 else 10,11),(0,-j*.06,a),n=7)
        for j in range(7):
            a=-.79+j*.8
            tuft((31*cos(a),31*sin(a),-5),(57*cos(a),57*sin(a),86+28*(j%3)),26,'40913a' if j%2 else '71b928')
        r=63
    elif i==4:
        piece(white,(0,0,0),[(-8,28),(33,54),(61,73)],18)
        piece('e72963',(0,0,42),[(0,65),(19,76),(43,76),(62,60),(74,23)],18)
        for j in range(6):
            a=tau*j/6
            tuft((0,0,106),(72*cos(a),72*sin(a),46+24*(j%2)),28,['168250','7ace3c','40913a'][j%3],True)
        for j in [-1,1]:round_light(j*46,-58,78,j*.67,12)
        r=64
    elif i==5:
        piece('ed263d',(0,0,0),[(-9,31),(22,51),(75,78),(100,78),(119,63),(127,33),(128,6)],24)
        for j,(z,d) in enumerate([(37,58),(59,70),(82,78),(104,74)]):
            for m in range(12):
                a=(m+j*.5)*tau/12
                oval('ffdc79',(d*cos(a),d*sin(a),z),(3.3,4,6),(0,.22,a),n=6)
        for j in range(7):
            a=j*tau/7
            tuft((0,0,133),(83*cos(a),83*sin(a),-24+9*(j%2)),21,'40913a' if j%2 else '71b928')
        rod(leaf,(0,0,123),(-19,8,153),9,5)
        round_light(0,-77,77,0,14);r=59
    else:
        start=len(verts)
        piece('68389d',(0,0,0),[(-8,54),(23,73),(53,78),(82,69),(130,42),(153,34),(161,8)],22)
        for v in verts[start:]:v.x+=max(v.z-.58,0)**2*.43
        for j in range(6):
            a=j*tau/6
            tuft((41,0,162),(57*cos(a)-11,49*sin(a),-39),20,'168250' if j%2 else '40913a')
        rod(leaf,(37,0,150),(66,0,183),13,7)
        round_light(9,-67,83,.09,15);r=77
    # Little stones nestle into the earth around each threshold.
    for gate in (0,math.radians(126.87)*(1 if i in (0,6) else -1)):
        for j in range(3):
            x=(j%2-.5)*6;y=-r-13-j*19
            oval(['bc8147','d59858','ad703f'][j],(x*cos(gate)-y*sin(gate),x*sin(gate)+y*cos(gate),3),(19-j*2,11,2.8),(0,0,gate+j*.14),n=8,rough=.07)
    garden_door(r,0)
    garden_door(r,math.radians(126.87)*(1 if i in (0,6) else -1),True)
    for v in verts:v.z+=.07
    finish('GardenHut'+str(i+1),3*(i%4),-3*(i//4))
# A single raised bed covering the four no-plant squares without seams.
box((0,0,1),(128,128,3),'743919')
for j in range(26):
    a=j*tau/26
    r=104/max(abs(cos(a)),abs(sin(a)))
    oval(random.choice(['85492b','965733','87462a']),(r*cos(a),r*sin(a),3),(21,20,4),n=8,rough=.1)
piece('965733',(0,0,0),[(3,116),(7,94),(9,53)],24,rough=.065)
for j in range(68):
    x,y=random.uniform(-117,117),random.uniform(-117,117)
    if x*x+y*y<71**2:continue
    oval(random.choice(['693421','ae7242','bd7742']),(x,y,7),(random.uniform(2,7),4,2),n=6)
for x in [-1,1]:
    for y in [-1,1]:
        if x==1 and y==-1:continue
        for j in range(3 if x==y else 5):
            a=j*tau/5
            tuft((x*95,y*95,5),(21*cos(a),21*sin(a),14+8*(j%2)),8,'71b928' if j%2 else '40913a')
finish('KitchenSoil',10,-3)
# Tunnel slopes into the hillside, with a rim of keystones and a shadowed throat.
rock=['554652','65505e','58495e','72606a','806665']
for j in range(6):
    x=-326-95*j
    for k in (-1,0,1):
        y=85+k*132+random.uniform(-32,32)
        z=155+65*math.sin(j*.94)+random.uniform(-18,28)-abs(k)*46
        piece(random.choice(rock),(x,y,0),[(-24,135),(z*.54,114),(z,83)],9,rough=.19)
        piece(random.choice(['546636','49673e','70853d']),(x,y,z),[(-28,78),(-10,94),(15,78),(30,41)],9,rough=.18)
# Skip the old orchard ridge. Retain its palette and random sequence for the arch.
verts.clear(); faces.clear(); inks.clear()
F=Vector((.74,-.673,0));U=Vector((.673,.74,0))
def cave(x,y,z):return Vector((-85,46,0))+x*U+F*(y-1.02*z)+Vector((0,0,z))
# Nested ovals on a tilted plane, deliberately open to the game camera.
for k,col in enumerate(['463348','2c1e37','181228']):
    p=cave(0,3*k,43)
    piece(col,p,[(-32,1),(0,1)],18,s=(122-11*k,133-10*k,1),rot=(.775,0,.832))
for j in range(11):
    a=pi*j/10
    x=117*cos(a);z=126*sin(a)
    p=cave(x,4,z)
    oval(random.choice(rock),p,(50,51,65 if j in (0,10) else 47),(a,0,.41),n=8,rough=.16)
    if j in [1,3,4,7,9]:
        oval('6a8837',p+Vector((0,0,29)),(39,40,18),n=8,rough=.22)
for x,z in [(-26,68),(26,36)]:
    for k in (-1,1):oval('ffbe39',cave(x+k*12,23,z),(7,7,10))
for side in (-1,1):
    for j in range(3):
        x=side*random.uniform(116,185)
        p=cave(x,random.uniform(-96,10),0)
        r=random.uniform(14,32)
        q=p+Vector((0,0,r*1.53))
        rod('c0a6cf',p,q,r*.28,r*.17)
        piece('994ed4',q,[(-5,r*.68),(0,r),(r*.53,r*.6),(r*.71,r*.24)],9)
        pip(q+Vector((1,-3,.68*r)),r*.24,'ebabff')
# The dry wash and tunnels carry the silhouette. Props sit at the edges only.
for j in range(28):
    x=-40-random.random()*603
    y=random.choice([-1,1])*random.uniform(207,325)
    if math.hypot((x+355)/373,y/387)<.95:pip((x,y,6),random.uniform(4,12),random.choice(['554652','ab8455','523134']),.5)
for j in range(4):
    x=-262-j*44
    box((x,-329,18),(11,5,25),'743919',(.41,.22*j-.61,0))
box((-321,-324,25),(87,6,6),'743919',(.06,-.32,.02))
for x,y in [(-127,-174),(-283,222)]:
    for j in range(6):
        a=j*tau/6
        q=Vector((x+22*cos(a),y+19*sin(a),18))
        oval('d1ecbe' if j%2 else '97c2c3',q,(11,13,20),(.26*j,.2,-a),n=8)
        pip(q+Vector((3,-2,15)),4,'58495e')
    for j in range(5):
        a=j*tau/5
        tuft((x+31*cos(a),y+29*sin(a),5),(25*cos(a),25*sin(a),random.uniform(10,30)),9,'40913a',True)
# Thin exposed roots curl over the mouth, with one primary and two smaller forks.
for j in range(3):
    points=[(-205,-37,177),(-203,-102,122),(-174,-128,76),(-196,-157,24),(-168,-183,7)]
    if j:points=[points[j],(-202-34*j,-146,71),(-258-36*j,-171,21),(-241-48*j,-200,6)]
    for a,b in zip(points,points[1:]):rod('684129',a,b,8-j*2,5-j*2,n=7)
# Keep the throat and its wave marker in place. Tuck the back of the burrow
# against the inside of the planter, below its rim, without crossing the lip.
for i,point in enumerate(verts):
    v=Vector(point)
    if v.x<-1.1:
        v.z*=max(.32,1+(v.x+1.1)*.145)
        v.x=-1.1-2.7*(1-math.exp((v.x+1.1)*.55))
    verts[i]=v
finish('BugCavern',0,-10)
exec((tools/'burrow_loam.py').read_text())
img=bpy.data.images.new('T_RootPaint',width=256,height=256)
assert len(palette)<=256
colors=[[(int(c[j:j+2],16)/255) for j in (0,2,4)]+[1.] for c in palette]+[[0,0,0,1]]*(256-len(palette))
img.pixels.foreach_set([v for y in range(256) for x in range(256) for v in colors[(15-y//16)*16+x//16]])
img.filepath_raw=str(out/'T_RootPaint.png')
img.file_format='PNG'
img.save()
# Little purple weevils. The moving flock is a single instanced mesh.
oval(dark,(0,0,6),(11,8,6),n=7)
for sign in [-1,1]:
    oval('994ed4',(-3,sign*4,10),(9,4,5),n=6)
    pip((8,sign*4,9),3.1,honey)
    rod(dark,(7,sign*3,8),(14,sign*9,12),1.2,.6,n=4)
    pip((-4,sign*4,14),2.8,'ebabff')
    for k in range(3):rod(dark,(-6+k*5,0,6),(-8+k*6,sign*11,0),1.5,.7,n=4)
finish('Weevil',6,-4)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'PottingHuts.blend'))
