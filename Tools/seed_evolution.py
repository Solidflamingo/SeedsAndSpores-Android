"""Six stages for each family, shared by the world mesh, portrait and shot socket.
Local +X faces the player. All modelling dimensions and sockets are centimetres.
The nursery owns the shared pigment atlas and FBX writer.
"""
from math import sin, cos, tau, pi
from mathutils import Vector as V, Euler
wood='8b4321';black='1f1933';ivory='fff6cd';sun='ffcd23';rose='ff5841'
ice='9ceee9';teal='177775';sky='78e2ff';pine='163d35';gold='edb54e'
cream='ffedac';navy='362842';ochre='b85422';citrus='ffb525';honey='ffdc62'
mint='69bd52';fern='188363';lapis='195261';pink='ff8365';lime='afdd45'
sides=(-1,1)
def p(a,r,z=0):return V((r*cos(a),r*sin(a),z))
def bead(c,q,r):oval(c,q,(r,r,r),n=10)
def leaflet(c,start,end,w,roll=0):
    q=V(end)-V(start)
    rot=q.to_track_quat('Z','X')
    piece(c,start,[(0,.1),(q.length*.28,w*.78),(q.length*.53,w),(q.length*.8,w*.55),(q.length,.25)],8,(.4,1,1),rot)
def curve(c,points,r):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        rod(c,a,b,r,r*.92,8)
        if i:bead(c,a,r)
def tip(c,a,b,d,e,n=9):rod(c,V(a),V(b),d,e,n)
def seed(q,r,c=navy,angle=0,eyes=False,banana=0):
    q=V(q);R=Euler((angle,-.56,banana)).to_matrix()
    def at(x,y,z):return q+R@V((x*r,y*r,z*r))
    profile=[(-.76,.19),(-.58,.64),(-.16,.81),(.26,.75),(.64,.49),(1.13,.05)]
    piece(c,q,[(z*r,w*r) for z,w in profile],14,(.8,1,1),R.to_quaternion())
    for side in (-1,1):
        curve(cream,[at(.8*w*.48,w*.89*side,z) for z,w in profile],r*.059)
    if eyes:
        for side in (-1,1):
            bead('0e0b15',at(.59,side*.31,-.03),r*.125)
            bead(ivory,at(.68,side*.31,.01),r*.04)
            bead(pink,at(.46,side*.45,-.22),r*.08)
    else:
        curve(sun,[at(.81*w,0,z) for z,w in profile[2:]],r*.054)
def leaves(z,n,r,col=mint):
    for j in range(n):
        a=tau*j/n+.43
        start=V((0,0,z))
        to=p(a,r,z+(8 if j%2 else 19))
        leaflet(col if j%2 else fern,start,to,r*.27)
        tip(lime,start+V((0,0,2)),to+V((0,0,1)),1.3,.3,5)
def shrine(t):
    # Sunflower, the approved Sun Shrine. Origin of the concept bed is at z=23.
    if t==0:
        seed((0,0,37),16,navy,0,True);return (11,0,40)
    h=[0,50,62,76,89,110][t]
    curve(wood,[(0,0,23),(-3,9,37),(-8,-6,h*.78),(0,0,h)],6+t)
    for side in (-1,1):
        tip(ochre,(0,4,33),(3,side*25,23),6,1)
    if t==1:
        for side in [-1,1]:leaflet(mint if side==1 else lime,(0,0,h),(-2,side*24,h+13),11)
        oval(sun,(0,0,h+7),(10,11,13));seed((9,0,34),11,navy,.4);return (15,0,37)
    for j in range(3 if t==2 else 5):
        a=j*2.44
        end=p(a,23 if t==2 else 32,h-5-15*(j%2))
        tip(ochre,(0,-3,h*.68),end,6,4)
        oval(fern,end,(20,18,12),n=9)
        oval(mint if j%2 else lime,end+V((0,0,6)),(16,15,9),n=9)
        if t>=3:
            bead(citrus,end+V((8,0,-13)),6)
            tip(rose,end+V((8,0,-13)),end+V((8,0,-25)),1.5,1)
    if t==2:
        disk((4,0,84),25);return (10,0,90)
    for j in range(t-2):
        top=h+14+j*22
        extent=35-j*6
        if t==3:
            oval(ochre,(1,0,top+1),(21,23,21),n=12)
        else:
            piece(rose,(0,0,top),[(-13,extent*.73),(5,extent*.72)],4,rot=(0,0,.785))
            piece(honey,(0,0,top),[(4,extent*1.29),(9,extent*.96)],4,rot=(0,0,.785))
            piece(lapis,(0,0,top),[(7,extent*1.29),(11,extent*.86),(22,extent*.44)],4,rot=(0,0,.785))
            for side in (-1,1):
                tip(wood,(extent*.52,side*extent*.45,top-12),(extent*.52,side*extent*.45,top+6),2,2)
                bead(citrus,(extent*.85,side*extent*.87,top+8),3)
        oval(black,(extent*.54,0,top-3),(4,8,10))
        oval(honey,(extent*.58+3,0,top-3),(3,5,7))
    crown=V((0,0,top+27))
    disk(crown,[0,0,0,29,31,34][t])
    if t>=4:
        for l in sides:disk((24,31*l,h-7),14)
    return crown+V((5,0,5))

def disk(q,r,petal=citrus,alt=sun,core='60341f',count=12):
    # Flower angled upward into the play camera. The centre stays dark at distance.
    q=V(q)
    for i in range(count):
        a=tau*i/count
        d=V((-.72*cos(a),sin(a),.694*cos(a)))
        leaflet(alt if i%2 else petal,q+d*r*.21,q+d*r,r*.215)
    oval(core,q,(r*.23,r*.56,r*.56),(0,-.8,0),12)
    for j in range(7):
        a=tau*j/7
        bead('bc8043',q+V((.15-.27*cos(a),.39*sin(a),.15+.27*cos(a)))*r,r*.079)

def eyes(q,w,color=black):
    for l in sides:
        c=V(q)+V((0,l*w,0))
        oval(color,c,(.34*w,.41*w,.58*w),(0,-.55,0),8)
        bead(ivory,c+V((.23,.08,.33))*w,.157*w)

def root(c,h,r=16):
    piece(c,(0,0,0),[(0,r*1.28),(.28*h,r*.75),(.78*h,r*.52),(h,r)],10)
    for a in (0,2,4):
        tip(c,p(a,r*1.65,1),p(a,r*.24,h*.54),1,r*.51)

def oak(t):
    # Capped acorn to an awakened forest sentinel with branching antlers.
    if t<=1:
        oval('c87c30',(0,0,15),(15,15,18),n=12)
        piece(wood,(0,0,22),[(0,17),(5,18),(11,10),(12,3)],12)
        tip(wood,(0,0,30),(0,-4,40),3,2)
        eyes((14,0,15),5)
        if t:
            leaflet(lime,(0,-4,39),(0,-22,55),9)
            leaflet(mint,(0,-4,39),(-6,23,46),10)
            for l in sides:tip(ochre,(0,0,10),(9,l*17,-3),6,1)
        return (16,0,12)
    h=[0,0,60,73,86,100][t]
    root(wood,h,13+t)
    for i in range(3 if t<4 else 5):
        a=i*2.4+2.95
        q=V((-14,0,h))+p(a,17+t*1.95,9 if i==0 else -4-i*1.8)
        tip(wood,(0,0,h*.42),q,7,4)
        oval(fern,q,(19,21,17),n=8,rough=.06)
        oval(lime if i%2 else mint,q+V((0,0,9)),(18,18,14),n=9)
    if t==2:
        eyes((11,0,32),5)
        return (12,0,29)
    q=V((21,0,h-7))
    oval('944621',q,(17,22,22))
    for l in sides:
        leaflet(mint,q+V((1,0,5)),q+V((3,l*34,21)),10)
        if t==3:
            q1=V((15,l*36,27))
            tip(wood,(0,0,27),q1,8,5)
            oval('94512b',q1,(11,12,12))
            oval(lime,q1+V((0,0,7)),(11,12,8))
        if t>=4:
            arc=[(10,l*9,h),(8,l*25,h+16),(7,l*42,h+23),(4,l*48,h+44)]
            for i in range(3):tip(gold if t==5 else cream,arc[i],arc[i+1],6-i,5-i if i<2 else .5)
            tip(honey if t==5 else cream,arc[1],(6,l*22,h+37),4,.4)
            if t==5:
                tip(honey,arc[2],(7,l*33,h+51),3,.4)
                for j in range(3):
                    leaflet('49cf96' if j==0 else fern,(14,0,h-24),(14,l*(42-7*j),h-27-j*13),11)
    for l in sides:
        oval('d39456',q+V((12,10*l,4)),(7,9,14),(l*.48,0,0))
    eyes(q+V((18,0,6)),8)
    oval(cream,q+V((16,0,-5)),(9,12,10))
    oval(black,q+V((24,0,-2)),(4,6,4))
    if t==5:
        piece('83fadd',(29,0,h+14),[(-13,1),(0,9),(16,.2)],5)
    return q+V((23,0,-9))

def frost(t):
    # A snowdrop unfurls into a hanging chime and an icy belfry.
    blue='3247cf';indigo='241b81'
    if t<2:
        seed((0,0,16),20,blue,.22,True)
        if t:
            for l in sides:leaflet(sky,(0,0,6),(-8,l*23,40),9)
            piece(ice,(-5,0,31),[(0,4),(9,8),(23,.1)],5)
        return (13,0,17)
    def bell(q,r):
        piece(blue,q,[(-.52*r,r),(-.3*r,.74*r),(.54*r,.64*r),(.82*r,.31*r)],12,rot=(0,-.83,0))
        low=V(q)+V((.42,0,-.38))*r
        piece(ice,low,[(-.12*r,r),(0,1.06*r),(.16*r,.93*r)],12,rot=(0,-.83,0))
        oval(indigo,low+V((.10,0,-.10))*r,(.76*r,.76*r,.09*r),(0,-.83,0))
        bead(sky,low+V((.31,0,-.29))*r,r*.28)
        return low+V((.45,0,-.41))*r
    if t==2:
        curve(fern,[(0,0,0),(-16,0,34),(-14,0,56),(-6,0,60),(1,0,55)],4)
        leaves(3,5,25,teal)
        return bell((9,0,43),23)
    h=[0,0,0,68,95,117][t]
    for l in sides:
        x=l*23
        piece(indigo if t==3 else '476ada',(0,x,0),[(0,11),(11,9),(h-12,6),(h,10)],8)
        piece(ice,(0,x,h),[(0,11),(6,9),(22,.4)],6)
        for i in range(t-1):
            tip(ice if i%2 else sky,(0,x,0),(-6+i*5,x+l*(14+i*3),23+i*6),9,.1,5)
    tip(sky,(0,-26,h),(0,26,h),6,6)
    if t>=4:
        piece(blue,(0,0,h),[(0,38),(7,28),(23,15),(39,0)],6)
        piece(ice,(0,0,h+19),[(0,21),(10,10),(27,0)],6)
        if t==5:
            for l in sides:
                piece(indigo,(-5,38*l,0),[(0,13),(h*.67,9),(h*.7,15)],6)
                piece(sky,(-5,38*l,h*.7),[(0,18),(6,13),(38,1)],6)
            for i in range(6):
                a=tau*i/6
                leaflet(ice,(10,0,h+42),V((10,0,h+42))+V((-.63*cos(a),sin(a),.78*cos(a)))*20,4)
    rod(honey,(0,0,h),(0,0,h-19),3)
    return bell((10,0,h-30),23 if t<5 else 29)

def poppy(t):
    # Poppy capsule, bud, flower, mortar, firebird and flaming roc.
    red='e52536';berry='891934'
    if t==0:
        oval(red,(0,0,14),(15,17,15))
        ring(berry,24,11,4)
        eyes((14,0,16),6)
        return (15,0,13)
    root(fern,[0,24,45,53,64,89][t],9 if t<4 else 15)
    leaves(2,5,22 if t<4 else 32,mint)
    if t==1:
        oval(berry,(0,0,28),(15,16,17))
        oval(red,(1,0,36),(13,14,14))
        for l in sides:leaflet('ff747d',(10,0,27),(7,14*l,52),8)
        eyes((15,0,30),5)
        return (17,0,27)
    if t<=3:
        q=V((0,0,51 if t==2 else 67))
        for i in range(6):
            a=i*tau/6
            oval(red if i%2 else 'ff6930',q+V((-.72*cos(a),sin(a),.69*cos(a)))*20,(8,17,19),(0,-.80,0),9)
        if t==2:
            oval(berry,q,(11,17,17),(0,-.80,0))
            bead(citrus,q+V((8,0,9)),7)
            return q+V((13,0,13))
        piece(berry,q,[(-6,15),(20,17),(29,21)],10,rot=(0,.85,0))
        piece(citrus,q,[(26,22),(32,21)],10,rot=(0,.85,0))
        piece(black,q,[(32,15),(33,14)],10,rot=(0,.85,0))
        bead('ff4021',q+V((25,0,22)),11)
        return q+V((31,0,27))
    h=92 if t==4 else 107
    oval(berry,(0,0,h-10),(20,20,31))
    for l in sides:
        for i in range(4):
            q=(-8+i*4,l*(47-6*i),h+42-16*i)
            leaflet([berry,red,'ff6930',citrus][i],(5,l*7,h-18),q,13)
            if t==5:leaflet(honey,(-5,l*24,h+5-i*10),(-14,l*(57-i*5),h+70-21*i),6)
        leaflet(red,(6,0,h-25),(22,l*33,10),11)
    oval(red,(10,0,h+12),(19,20,19))
    for l in sides:
        leaflet(citrus,(13,0,h+22),(0,16*l,h+45),7)
        oval(cream,(22,l*9,h+15),(7,9,9))
    eyes((28,0,h+17),8)
    tip(gold,(26,0,h+12),(40,0,h+7),8,.1,6)
    if t==5:
        disk((20,0,h-12),20,red,'ff6930',berry,8)
        leaflet(honey,(0,0,h+24),(-11,0,h+60),9)
    return (39,0,h+9)

def water(t):
    # Duckweed nest, tadpole and a bubble-spitting pond dragon.
    ocean='12aa94';aqua='83fadd'
    if t<2:
        oval(fern,(0,0,3),(19,21,4))
        oval(ocean,(2,0,16),(14,16,14))
        if t:
            curve(teal,[(-6,0,10),(-11,-17,15),(-7,-21,31)],5)
            leaflet(aqua,(-7,-21,28),(-12,-12,49),9)
            bead(aqua,(9,12,27),7)
        eyes((14,0,20),6)
        return (17,0,15)
    h=[0,0,44,59,84,110][t]
    leaves(3,6,32+t*2,ocean)
    if t<4:
        oval(teal,(0,0,h*.47),(18,20,h*.5))
        for l in sides:
            oval(ocean,(8,l*20,14),(16,11,12))
            for k in range(3):bead(mint,(23,l*(14+5*k),7),4)
        x=7
    else:
        # Arching neck, contrasting throat armour and swept river fins.
        seg=[(3,5,8),(-6,-18,h*.28),(-14,-20,h*.58),(-10,0,h*.86),(8,9,h)]
        for i,(a,b) in enumerate(zip(seg,seg[1:])):
            tip(teal,a,b,18-i,17-i)
            oval(ocean,b,(17-i,17-i,17-i),n=9)
            oval(aqua,V(b)+V((12,0,-3)),(7,11,10),n=8)
            leaflet(sky,b,V(b)+V((-27,-19,11)),10)
        x=12
    q=V((x,0,h))
    oval(ocean,q,(20,28,18))
    for l in sides:
        u=q+V((6,l*16,11))
        bead(mint,u,12)
        bead(black,u+V((8,0,5)),7)
        bead(ivory,u+V((12,1,9)),2.6)
        if t>=3:
            for i in range(1 if t==3 else 3):
                leaflet(aqua if i%2==0 else sky,q+V((-5,l*16,0)),q+V((-19,l*(37+5*i),28-17*i)),10)
        if t==5:
            curve(honey,[u,u+V((-10,l*11,17)),u+V((-19,l*13,35))],3)
            curve(cream,[q+V((20,l*12,0)),q+V((26,l*31,-8)),q+V((17,l*42,3))],2)
    oval(aqua,q+V((14,0,-4)),(9,19,9))
    oval(lapis,q+V((22,0,-2)),(3,8,6))
    if t>=3:
        bead('6ce4ff',q+V((29,0,0)),7)
        if t==5:
            bead(ice,q+V((-3,0,34)),12)
            bead(ivory,q+V((3,3,43)),4)
    return q+V((24,0,-1))

def alpine(t):
    # White fleece opens into a flower, then a guardian snow owl.
    feather='b3dfe4';white='fffbe2';storm='33506c'
    if t==0:
        oval(ivory,(0,0,14),(13,14,16))
        for i in (-1,0,1):leaflet(white,(0,0,23),(-3,i*10,36-4*abs(i)),5)
        eyes((12,0,17),5)
        return (13,0,14)
    if t==1:
        leaves(0,5,21)
        for i in range(3):oval(white,(0,(i-1)*10,25 if i!=1 else 33),(10,10,13))
        eyes((10,0,31),5)
        return (13,0,27)
    root('277367',[0,0,55,49,68,90][t],11)
    leaves(1,6,27)
    if t==2:
        disk((0,0,59),32,ivory,white,gold,9)
        return (7,0,66)
    h=[0,0,0,65,86,113][t]
    oval(storm if t>3 else feather,(0,0,h-19),(17,22,26))
    for l in sides:
        if t==3:oval(white,(2,19*l,h-15),(10,11,18),(l*.43,0,0))
        else:
            for i in range(4):
                wing=V((3*i-6,l*(43-i*4),h+25-15*i))
                if t==5:wing+=V((-6,l*16,19-i))
                leaflet([white,feather,ivory,white][i],(3,7*l,h-27),wing,10)
                if t==5:leaflet(gold,wing*.31+V((3,6*l,.62*h)),wing,3)
        leaflet(white,(0,l*12,h),(0,l*25,h+25),9)
    oval(white,(6,0,h),(17,22,18))
    for l in sides:
        v=V((17,l*10,h+5))
        bead(storm,v,11);bead(sun,v+V((6,0,4)),7);bead(black,v+V((9,0,7)),5)
        bead(white,v+V((12,2,10)),1.7)
    tip(citrus,(22,0,h+4),(31,0,h-4),6,.4,5)
    disk((18,0,h-23),12,white,ivory,citrus,7)
    if t==5:disk((-6,0,h+25),22,white,feather,sun,8)
    return (30,0,h-2)

def carrot(t):
    # Root to long-eared gardener to wind-powered mill. Carrot sails spread haste.
    orange='fa7820';rust='ce461c'
    if t<=2:
        h=[29,42,54][t];w=[14,17,18][t]
        piece(orange,(0,0,0),[(0,4),(h*.38,w*.8),(h*.74,w),(h*.94,w*.8),(h,6)],12)
        eyes((w*.94,0,h*.72),w*.37)
        for l in sides:
            leaflet(lime if l>0 else mint,(0,0,h-3),(-5,l*(6+t*6),h+10+t*5),4+2*t)
            if t==1:leaflet(mint,(0,0,10),(-8,l*20,24),9)
            if t>=1:oval(rust,(w*.68,l*6,h*.38),(2,6,2))
            if t==2:
                oval(cream,(5,l*14,9),(12,8,8))
                oval(ivory,(9,l*16,25),(7,6,10))
                oval(cream,(w,l*4,h*.61),(5,6,6))
        return (w+2,0,h*.57)
    h=[0,0,0,61,104,135][t]
    if t==3:
        oval(orange,(0,0,28),(22,19,29))
        for l in sides:
            oval(cream,(12,l*15,8),(13,10,8))
            oval(ivory,(12,l*17,32),(9,8,12))
    else:
        piece(orange,(0,0,0),[(0,30),(12,31),(h-10,18),(h-4,16)],10)
        piece(rust,(0,0,h-20),[(0,32),(7,32),(19,21)],10)
        ring(honey,7,32,6)
        oval(wood,(27,0,19),(6,10,16))
        for l in sides:
            oval(lapis,(17,l*16,h-34),(6,7,10))
    q=V((12 if t>3 else 0,0,h+9 if t>3 else h))
    for l in sides:
        for col,x,w in [(cream,-2,10),(pink,4,6)]:
            oval(col,q+V((x,l*15,25)),(w*.85,w,23),(-l*.33,0,0))
    oval('ffb565',q,(18,23,18))
    eyes(q+V((16,0,6)),8)
    for l in sides:oval(ivory,q+V((16,l*6,-3)),(6,8,7))
    bead(wood,q+V((22,0,1)),3)
    if t>3:
        q=V((30,0,h*.54))
        n=4 if t==4 else 6
        for j in range(n):
            a=j*tau/n+.68
            direction=V((-.25*cos(a),sin(a),cos(a)))
            tip(wood,q,q+direction*33,2,2)
            tip(orange if j%2 else citrus,q+direction*6,q+direction*36,2,10,8)
            for b in (-1,1):
                leaflet(mint if b==1 else lime,q+direction*33,q+direction*(48 if t==4 else 55)+V((0,cos(a),-sin(a)))*b*8,6)
        bead(wood,q,10);bead(honey,q+V((6,0,3)),6)
        if t==5:
            ring(fern,h+21,20,5,(10,0))
            for i in range(5):leaflet(lime if i%2 else mint,(0,0,h+21),(-8,10*(i-2),h+55-6*abs(i-2)),7)
        return q+V((9,0,4))
    return q+V((21,0,-6))

def moon(t):
    # Purple spores to a crescent observatory with a brass anti-air telescope.
    violet='7136a9';orchid='b777fe';night='331d47'
    if t==0:
        oval(violet,(0,0,14),(13,16,16))
        oval(orchid,(0,0,23),(12,14,9))
        eye=V((12,0,16))
        bead(cream,eye,8);bead(night,eye+V((5,0,3)),5)
        return (16,0,10)
    h=[0,32,47,68,85,122][t]
    w=[0,22,28,36,42,48][t]
    piece('da98ff' if t<4 else night,(0,0,0),[(0,w*.7),(h*.5,w*.45),(h,w*.71)],12)
    if t>=2:
        for l in sides:
            q=(4,l*(w-4),h*.29)
            tip(cream,(0,l*13,0),q,6,4)
            oval(orchid,q,(11,14,9))
    piece(violet,(0,0,h),[(-5,w*.8),(0,w),(w*.39,w*.81),(w*.68,w*.55),(w*.73,w*.13)],14)
    piece(orchid,(0,0,h),[(-5,w*.91),(0,w),(4,w*.94)],14)
    for j in range(6):
        a=tau*j/6
        oval('ef97ff',p(a,w*.65,h+.58*w),(w*.14,w*.12,2),n=7)
    if t<=3:
        q=V((w*.61,0,h*.55))
        bead(cream,q,w*.34)
        bead(black,q+V((w*.21,0,w*.14)),w*.24)
        bead(ice,q+V((w*.36,-2,w*.26)),w*.08)
        if t==2:leaflet(orchid,(0,0,h+9),(0,-21,h+37),8)
        if t==3:
            tip(violet,(0,0,h+11),(-2,8,h+42),20,8)
            tip(violet,(-2,8,h+42),(-7,29,h+38),9,.1)
            bead(sun,(-7,29,h+33),6)
            ring(gold,h+18,19,5)
        return q+V((w*.38,0,5))
    ring(gold,h*.36,w*.63,5)
    ring(citrus,h-9,w*.88,4)
    for j in range(5):
        a=(j-2)*.7
        oval(honey,p(a,w*.57,h*.61),(4,5,10),(0,0,a))
    q=V((0,0,h+w*.61))
    bead(night,q,19)
    end=q+V((31,-23,20))
    tip(gold,q,end,11,16)
    tip(black,end,end+V((4,-3,2)),13,13)
    bead('83fadd',end+V((4,-3,3)),10)
    if t==5:
        arc=[q+V((-6,12,26))+V((-.58*sin(a),cos(a),.81*sin(a)))*29 for a in [1.1+i*.39 for i in range(12)]]
        for i in range(11):tip(honey,arc[i],arc[i+1],1+7*sin(pi*i/11),1+7*sin(pi*(i+1)/11))
        piece(ice,q+V((-4,17,29)),[(-16,.2),(0,10),(16,.1)],5)
    return end+V((9,-7,8))

families={'Topaz':shrine,'Emerald':oak,'Sapphire':frost,'Ruby':poppy,
          'Aquamarine':water,'Diamond':alpine,'Opal':carrot,'Amethyst':moon}

def build(family,t,planting=False):
    start=len(verts)
    stage=0 if planting else t
    if stage==5:socket=V(legends[family]())
    elif family=="Aquamarine" and stage==4:socket=V(river_dragon(False))
    else:socket=V(families[family](stage))
    if planting:
        # The seed cracking open previews the family's palette before the reveal.
        r=max(v.y for v in verts[start:])*100
        for j in range(t+1):
            a=(j-t*.5)*.37
            bead(['ded8ba','7dd76b','ffcf57','e39cff','fa7923','ef5363'][t],p(a,r,0),r*.14)
    floor=min(v.z for v in verts[start:])
    for v in verts[start:]:v.z-=floor
    socket.z-=floor*100
    return socket
