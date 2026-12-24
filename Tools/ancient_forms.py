"""Final transformations. The nursery provides the atlas, sockets and mesh helpers."""
# Face planes lean up into the play camera. Keep the widest features high,
# with open space around the stem for the red and orange enamel rims.
front=V((.70,0,.714)).normalized()
across=V((0,1,0))
up=front.cross(across)
def radial(a):
    return cos(a)*up+sin(a)*across

def plume(c,q,end,width):
    # Broad, camera-facing feather or petal with a raised central ridge.
    q=V(q);axis=V(end)-q
    side=front.cross(axis).normalized()
    index=len(verts)
    stops=[(0,.04),(.31,.78),(.64,1.),(.84,.59),(1,.02)]
    piece(c,q,stops,6)
    for i,(f,w) in enumerate(stops):
        for j in range(6):
            a=tau*j/6
            verts[index+6*i+j]=.01*(q+axis*f+width*w*(cos(a)*side+(.35+.47*sin(a))*front))

def gem(c,q,r,axis=up):
    piece(c,q,[(-1.43*r,.3),(0,r),(.55*r,.74*r),(1.72*r,.1)],6,rot=axis.to_track_quat('Z','Y'))

def lens(c,q,r,deep):
    oval(c,q,(deep,r,r),(0,-.79,0),n=14)

def corona(c,q,r,width,start=0,end=tau,n=20):
    last=q+radial(start)*r
    for j in range(1,n+1):
        nxt=q+radial(start+(end-start)*j/n)*r
        tip(c,last,nxt,width,width,6)
        last=nxt

def moon_gate():
    # A mushroom opens into two sides of a golden orrery framing a star pupil.
    violet='7136a9';orchid='b777fe'
    piece('331d47',(0,0,0),[(0,26),(18,18),(60,11),(78,35),(82,32)],10)
    for l in sides:
        oval(violet,(1,28*l,65),(18,19,12),(-l*.38,0,0))
        for j in range(3):
            q=V((4,l*(25+12*j),68+9*j))
            plume(orchid if j==2 else violet,(0,0,52),q+up*17,11)
            gem(honey,q+front*7-up*9,4)
    q=V((2,0,125))
    corona(gold,q,49,3.2)
    for l in sides:
        a0=1.1*l
        last=q+radial(a0)*40
        for j in range(1,13):
            f=j/12
            nxt=q+radial(a0+pi*f)*40
            tip(honey if l==1 else orchid,last,nxt,1+11*sin(pi*(j-1)/12),1+11*sin(pi*f))
            last=nxt
        gem(ice,q+across*l*49,7)
    lens(violet,q,31,20)
    lens(orchid,q+front*13,25,11)
    lens(black,q+front*19,19,9)
    gem('83fadd',q+front*29,10)
    bead(ivory,q+front*32+up*7-across*6,4)
    gem(honey,q+up*53,10)
    return q+front*34

def river_dragon(ancient):
    # A coiling single river serpent and a three-headed tide guardian.
    aqua='83fadd';ocean='12aa94'
    leaves(2,6,31,teal)
    def head(q,r,l):
        q=V(q)
        def at(x,y,z):return q+r*(front*x+across*y+up*z)
        oval(ocean,q,(20*r,29*r,21*r))
        for s in sides:
            for j,col in enumerate((teal,sky,aqua)):
                plume(col,at(-5,s*10,-3),at(-7,s*(39-3*j),-13+16*j),9*r)
            a=at(-4,14*s,9)
            b=at(-8,24*s,30)
            tip(gold,a,b,5*r,3*r)
            tip(honey,b,at(-6,17*s,42),3*r,.2)
            u=at(13,13*s,7)
            bead(mint,u,11*r);bead(black,u+front*7*r,7.6*r)
            bead(ivory,u+front*14*r+up*3*r-across*2*r,2.6*r)
        oval(aqua,at(19,0,-8),(10*r,18*r,10*r),(0,-.79,0))
        for s in sides:bead(lapis,at(28,s*6,-7),2*r)
        if not l:
            gem(ice,at(7,0,19),7*r)
            bead(sky,at(0,0,38),9*r)
            bead(ivory,at(7,-3,42),3*r)
        return at(27,0,-14)
    path=[(0,0,6),(4,-18,32),(-9,-17,69),(-18,9,90),(-11,11,117),(2,0,144)]
    for i,(a,b) in enumerate(zip(path,path[1:])):
        tip(teal,a,b,18-i,17-i)
        bead(ocean,b,17-i)
        oval(aqua,V(b)+V((14,0,-5)),(6,12,11))
        plume(sky,b,V(b)+V((-18,-24,18)),10)
    if ancient:
        for l in sides:
            curve(teal,[(0,0,10),(5,l*33,43),(12,l*40,76)],10)
            head((17,l*41,91),.65,l)
    else:
        for l in sides:
            for j in range(3):
                plume([teal,ocean,ice][j],(0,0,48),(8,l*(47-5*j),51+17*j),11)
            curve(honey,[(35,l*11,140),(43,l*31,134),(38,l*43,145)],2)
    return head((6,0,144),1 if ancient else 1.18,0)

def elder_stag():
    # Crown of autumn foliage, forked antlers, carved bark and hanging acorns.
    root('60341f',108,23)
    for l in sides:
        curve(wood,[(0,0,24),(-12,32*l,89),(-17,39*l,125)],11)
        for j in range(3):
            q=V((-18,l*(40-15*j),115+j*11))
            oval(fern,q,(18,25,22),n=9,rough=.09)
            oval([mint,lime,'ffbd38'][j],q+V((0,0,12)),(20,24,20),n=9,rough=.09)
        q=V((12,l*47,84))
        tip(wood,q,(-12,40*l,127),2,2)
        oval(citrus,q,(8,8,13));ring(wood,88,10,5,(12,l*47))
        for j in range(3):
            plume([pine,fern,mint][j],(12,0,83),(18,l*(26+8*j),25+j*16),12)
        arm=[(16,11*l,107),(13,32*l,124),(9,53*l,149),(0,56*l,180)]
        for j in range(3):
            tip(gold,arm[j],arm[j+1],7-2*j,5-2*j)
            tip(honey,arm[j+1],(2,(20+j*12)*l,154+17*j),4,.3)
    q=V((26,0,103))
    lens('94512b',q,30,20)
    for l in sides:
        plume(cream,q,q+across*l*38+up*10,10)
        lens('d39456',q+front*15+l*across*12,12,7)
        plume(cream,q+front*15+up*6,q+front*19+across*25*l+up*15,5)
    eyes(q+front*21,12)
    lens(cream,q+front*20-up*12,12,9)
    bead(black,q+front*28-up*10,6)
    gem('83fadd',q+front*18+up*20,8)
    return q+front*27-up*17

def fire_roc():
    # Open poppy, arcing fire wings and long split tail.
    red='e52536';rust='891934';flame='ff6930'
    root(fern,93,13)
    leaves(1,5,28)
    q=V((4,0,106))
    for i in range(7):
        a=(i-3)*.37
        plume([red,flame,honey,rust,honey,flame,red][i],q,q+radial(pi+a)*(78-11*abs(i-3)),12)
    lens(rust,q,24,17)
    for l in sides:
        wing=q+l*across*34+up*15
        tip(red,q,wing,14,10)
        for j in range(5):
            start=wing+up*(8-6*j)
            end=q+across*l*(62-3*j)+up*(69-21*j)
            plume([rust,red,flame,red,rust][j],start,end,12)
            plume(honey,start+front*7,end*.70+start*.30+front*7,4)
        plume(flame,q+up*28,q+l*across*21+up*64,9)
    plume(sun,q+up*31,q+up*78,8)
    head=q+up*26+front*11
    lens(red,head,21,15)
    for l in sides:
        lens(cream,head+front*13+across*9*l,9,6)
    eyes(head+front*19,9)
    tip(gold,head+front*18,head+front*32-up*12,7,.1,6)
    disk(q+front*20-up*7,23,flame,red,rust,7)
    bead(sun,q+front*26-up*7,6)
    return head+front*32-up*12

def polar_owl():
    # White edelweiss owl with a layered fan of night-blue, gold-tipped eyespots.
    white='fffbe2';storm='33506c'
    root(teal,86,14)
    leaves(1,6,33)
    q=V((4,0,115))
    for j in range(-4,5):
        d=radial(j*.54)
        mid=q-front*22
        end=mid+d*(68 if j%2 else 75)
        plume(storm,mid,end,16)
        plume('b3dfe4',mid+front*7,end+front*7,11)
        spot=end+front*12-d*18
        lens(gold,spot,9,4);lens(lapis,spot+front*4,6,3)
    lens(storm,q-up*22,30,21)
    for l in sides:
        for j in range(3):
            plume(white if j%2==0 else 'b3dfe4',q+across*l*22,q+across*l*(53-j*12)-up*(28+12*j),11)
        plume(white,q,q+up*39+across*31*l,13)
        e=q+front*10+across*l*14
        lens(white,e,19,15);lens(storm,e+front*12,13,7)
        lens(sun,e+front*17,10,5);bead(black,e+front*21,7)
        bead(white,e+front*27+up*3,2.4)
    tip(citrus,q+front*24,q+front*34-up*12,7,.1,5)
    disk(q+front*23-up*33,23,white,ivory,sun,8)
    return q+front*33-up*11

def carrot_ace():
    # Rabbit pilot behind the controls of a twin carrot launcher.
    orange='fa7820'
    root(wood,77,16)
    leaves(6,5,36)
    ring(gold,71,33,9)
    oval(orange,(0,0,85),(25,31,26))
    ring(teal,94,29,8)
    q=V((6,0,128))
    for l in sides:
        for col,w,d in ((cream,11,0),(pink,6,6)):
            plume(col,q+front*d+across*9*l,q+front*d+across*l*26+up*61,w)
        for j in range(3):
            plume(mint if j%2 else lime,(0,28*l,77),(-8,(46+7*j)*l,118-j*12),10)
        start=V((0,31*l,77))
        end=start+front*46-up*10
        tip(orange,start,end,10,19)
        tip(honey,end-front*6,end,21,21)
        lens('60341f',end,16,4)
        lens('ff6930',end+front*4,9,3)
    lens('ffb565',q,27,20)
    for l in sides:
        e=q+front*17+across*l*12+up*4
        lens(wood,e,13,7);lens(gold,e+front*4,12,5)
        lens(lapis,e+front*8,9,4);bead(ice,e+front*12+up*3,3)
        lens(ivory,q+front*20-up*9+across*l*6,8,6)
    bead(wood,q+front*26-up*5,4)
    return end+front*7

def winter_heart():
    # An open crystal blossom carries a bell with a snowflake across its mouth.
    blue='3247cf';indigo='241b81'
    piece(indigo,(0,0,0),[(0,25),(22,14),(83,18),(94,32)],8)
    for l in sides:
        for j in range(3):
            q=V((0,l*(45-j*11),62+j*31))
            tip(blue,(0,l*12,10),q,8,13)
            gem(sky if j!=1 else ice,q,14,V((-.25,.26*l,.93)).normalized())
    q=V((5,0,117))
    for j in range(8):
        a=(j-3.5)*.56
        d=radial(a)
        gem(ice if j%2 else sky,q-front*16+d*43,10,d)
    piece(blue,q,[(-30,40),(-22,38),(7,27),(27,21),(35,7)],12,rot=up.to_track_quat('Z','Y'))
    lens(indigo,q+front*30,28,10)
    corona(sky,q+front*35,28,3)
    for j in range(6):
        v=radial(j*tau/6)
        mid=q+front*40
        tip(ice,mid,mid+23*v,3,2)
        for l in sides:tip(ice,mid+v*13,mid+v*13+radial(j*tau/6+.79*l)*10,2,.7)
    gem(ivory,mid,7)
    bead(sky,q-up*42,12)
    return mid+front*6

def sun_citadel():
    # The stepped shrine unfolds into an eclipse sunflower over twin lanterns.
    root(wood,90,19)
    leaves(2,6,34)
    for j in range(2):
        z=45+34*j
        piece(rose,(0,0,z),[(0,26),(23,26)],6)
        piece(lapis,(0,0,z+17),[(0,43),(7,39),(21,18)],6)
        ring(honey,z+16,43,5,n=6)
        for l in sides:
            tip(wood,(10,17*l,z+9),(5,45*l,z+28),5,3)
            oval(citrus,(5,45*l,z+16),(9,9,12))
            ring(rose,z+6,7,4,(5,45*l))
    q=V((4,0,142))
    for j in range(12):
        a=j*tau/12
        d=radial(a)
        plume('ff6930',q-front*6,q-front*6+d*59,11)
        plume(sun,q, q+radial(a+.26)*53,12)
    lens('60341f',q,29,13)
    corona(citrus,q+front*9,26,3)
    for j in range(10):bead(honey,q+front*13+radial(j*tau/10)*19,3)
    gem(sun,q+front*16,9)
    for l in sides:disk((23,l*35,72),18)
    return q+front*24

legends={'Topaz':sun_citadel,'Emerald':elder_stag,'Sapphire':winter_heart,'Ruby':fire_roc,
         'Aquamarine':lambda:river_dragon(True),'Diamond':polar_owl,'Opal':carrot_ace,'Amethyst':moon_gate}
