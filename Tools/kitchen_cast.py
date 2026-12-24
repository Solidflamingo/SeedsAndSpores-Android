"""Kitchen garden, orchard and climbing plants. Definitions keyed by gameplay ID."""
varieties={"h03X":"Snap Pea","h050":"Meyer Lemon","h051":"Midnight Fig","hatw":"Starfruit","h02J":"Chilli Pepper","h04U":"Honeycrisp","h033":"Aloe","h04S":"Rhubarb","h05G":"Lychee","h054":"Wisteria","h03Y":"Prickly Pear","h041":"Concord Grape","h014":"Carrot Cannon","h02K":"Carrot Battery","h02M":"Artichoke","h05A":"Honeycomb Melon","h04T":"Sweetcorn","h04X":"Blueberry","h055":"Dragon Fruit","h053":"Sugar Pine","h02R":"Cacao","n000":"Fire Coral","n003":"Lion's Mane","n00C":"Red Cage","n00A":"Puffball","n002":"Violet Webcap","n004":"Turkey Tail","n008":"Death Cap","n00E":"Chanterelle","n001":"Ruby Cup","n009":"Earthstar","n00F":"Blue Tooth","n005":"Ghost Fungus"}
def harvest(k):
    def at(a,r,h):return V((r*cos(a),r*sin(a),h))
    def curl(p,w=6,col=jade):stalk(col,p,w,2)
    def wheel(q,n,l,w,color,rise=22):
        for j in range(n):
            a=tau*j/n
            blade(color if j%2 else leaf,q,V(q)+at(a,l,rise),w,6,5,normal=(0,0,1),curl=4)
    def tree():
        # Split orchard trunks, fan-trained pears and a weeping fig canopy.
        height,lean,stride={'h050':(132,22,44),'h051':(153,-16,40),'hatw':(144,-21,37),
                            'h04U':(112,15,48),'h05G':(166,20,38),'h02R':(141,-12,40)}[k]
        fork=V((-6,-lean*.6,height*.46))
        neck=V((-16,lean,height*.84))
        stalk(leather,[(0,0,0),(2,-lean*.72,22),fork,neck,(-13,lean,height)],19,9)
        for j in range(4):
            stalk(bronze,[fork*.46,at(j*pi*.5,22,9),at(j*pi*.5,49,3)],11,3)
        for j in range(6):
            a=j*tau/6
            top=j%2
            q=at(a,stride+(0 if top else 17),height+(32 if top else -25)+11*sin(a*2))+V((0,lean*(1 if top else -.6),0))
            stalk(bronze,[neck if top else fork,q*.74+V((-4,0,15)),q],10,5)
            oval(jade if j%2 else leaf,q,(36,33,25),n=9,rough=.13)
            oval(lime,q+V((4,-3,16)),(24,25,14),n=9,rough=.12)
            yield q+V((24,4,-9))
    if k in ['h050','h051','hatw','h04U','h05G','h02R']:
        for j,p in enumerate(tree()):
            if k=='hatw':
                offset=len(verts)
                piece(yellow,p,[(-25,3),(-15,21),(11,22),(24,6)],10,rot=sunward.to_track_quat('Z','Y'))
                for i,v in enumerate(verts[offset:]):
                    if i%2:verts[offset+i]=v.lerp(p*.01,.53)
            elif k=='h051':
                piece('623c83',p,[(-29,7),(-24,17),(-10,21),(8,13),(19,5)],12)
                dot(rose,p+V((16,0,-12)),7)
            elif k=='h05G':
                for m in range(3):
                    q=p+at(m*tau/3,11,-9*m)
                    oval(rose,q,(13,14,13),rough=.17,n=9)
                    for r in [-1,1]:dot(pink,q+V((9,6*r,6)),3)
            elif k=='h02R':
                for m in range(7):
                    a=m*tau/7
                    oval(orange if j%2 else red,p+at(a,10,-13),(9,9,32),(.23,.16,0),n=8)
            elif k=='h04U':
                for s in [-1,1]:oval('e52536',p+V((0,s*7,-8)),(17,14,21),(s*.22,0,0))
                blade(lime,p+V((0,0,8)),p+V((6,21,21)),7)
            else:
                piece('ffda2e',p,[(-26,2),(-19,11),(-8,17),(8,17),(21,10),(25,2)],12,rot=(.4,.2,0))
                dot(white,p+sunward*14,3)
        if k=='h04U':nursery_face((28,0,63),22,red,2)
    elif k in ('h014','h02K'):
        wheel((0,0,6),9,68,19,leaf,24)
        for j in ([-1,0,1] if k=='h02K' else [0]):
            q=V((-8,j*13,16 if j else 42))
            if j==0:
                oval('dc4a13',(-7,0,29),(21,20,25),n=12)
                ring(honey,35,20,5,(-7,0))
            d=V((.32,j*.44,1 if j==0 else .65)).normalized()
            if k=='h014':d=V((.48,0,1)).normalized()
            r=1.26 if k=='h014' else 1.
            rot=d.to_track_quat('Z','Y')
            piece('f57817',q,[(0,7),(40,19),(78,27),(91,25)],16,(r,r,1),rot)
            for z,w in [(35,19),(61,25),(82,30)]:
                piece(honey if z==82 else 'dc4a13',q+d*z,[(0,w),(5,w+1)],16,(r,r,1),rot)
            rod('823021',q+d*89,q+d*93,21*r,n=16)
            rod('33182b',q+d*93,q+d*94,15*r,n=16)
            blade(jade,q,q+V((-42,j*14,69)),17,4,4,.23)
        if k=='h014':nursery_face((13,0,32),18,orange,2)
    elif k in ('h041','h054','h04X'):
        # Curved woody support with three pendant racemes.
        wisteria=k=='h054'
        for j in (-1,1,0):
            q=V((-9,55*j,191-49*abs(j) if wisteria else 146-26*abs(j)))
            stalk(leather,[(0,0,1),(-13,j*9,71),(-22,j*39,125),q],13,4)
            wheel(q,4,37,14,jade,13)
            for i in range(16 if wisteria else 10):
                a=i*2.4
                v=q+at(a,21-1.1*i,-14-i*(6 if wisteria else 7))
                if wisteria:
                    oval(lilac if i>5 else purple,v,(11,13,16),(.43,0,a))
                    dot(pink,v+V((5,0,-8)),5)
                else:
                    dot('4b4bae' if k=='h04X' else '623187',v,14-i*.38)
                    dot(ink if k=='h04X' else lilac,v+sunward*11,4)
    elif k=='h03X':
        curl([(0,0,1),(-11,-43,49),(-6,-42,103),(2,-13,127),(5,5,119),(4,-3,105)],9)
        wheel((0,0,1),5,54,17,jade)
        for s in [-1,1]:
            a=(16+s*19,-56,99);b=(16+s*20,67,59)
            blade('549e30',a,b,24,-26,8,normal=(0,s*.65,s),curl=9)
        for j in (-1,0,1):
            nursery_face((20,j*34,64-j*15+j*j*9),19,lime,j+1)
    elif k=='h02J':
        for j in [-1,0,1]:
            p=V((-12,j*46,112-16*abs(j)))
            curl([(0,0,0),(-26,j*17,73),p],10)
            path=[p,p+V((19,8,0)),p+V((29,7,-26)),p+V((33,-4,-52)),p+V((19,-19,-59))]
            stalk('de2823' if j else orange,path,19,1)
            wheel(p+V((9,0,9)),5,23,10,leaf,-9)
        wheel((0,0,1),5,62,13,leaf,33)
    elif k in ('h033','h02M','h055'):
        if k=='h055':
            piece('df3164',(0,0,0),[(0,29),(24,51),(63,56),(94,45),(117,24)],18)
            for i in range(18):
                a=i*2.4
                blade(rose,at(a,37,6+5*i),at(a,63,39+5*i),17,5,6,normal=at(a,1,0))
                blade(lime,at(a,60,33+5*i),at(a,70,58+5*i),9,3,4,normal=at(a,1,0))
            wheel((0,0,110),6,31,11,leaf,37)
        elif k=='h033':
            for j in range(11):
                a=j*2.4
                q=at(a,73-j*4,51+8*j)
                blade(teal if j%2 else jade,(0,0,0),q,19,8,9,normal=(0,0,1))
                for m in range(4):dot(ice,q*(.35+.14*m)+V((10,0,8)),2.5)
        else:
            for j in range(22):
                a=j*2.4
                q=at(a,51-j,28+3*j)
                oval([leaf,jade,lime][j%3],q,(16,20,29),(0,.36,a))
            for j in range(19):
                a=j*2.4
                rod(lilac,at(a,14,78),at(a,22,113+7*sin(j)),5,2)
    elif k=='h04S':
        for j in range(7):
            a=j*tau/7
            q=at(a,61,92+28*sin(3*a))
            stalk('e63354',[(0,0,0),at(a,24,58),q],10,6)
            blade(leaf if j%2 else jade,q-at(a,20,9),q+at(a,33,10),38,7,5,.23,normal=(0,0,1))
    elif k=='h04T':
        piece(gold,(0,0,0),[(0,26),(116,33),(141,11)],16)
        for j in range(10):
            for i in range(11):
                a=tau*i/11
                oval(yellow if (i+j)%3 else honey,at(a,31-max(0,j-7)*5,16+13*j),(9,10,8),n=7)
        for j in range(6):
            a=j*tau/6
            blade(leaf if j%2 else lime,at(a,19,0),at(a,74,68+43*(j%2)),26,18,6,normal=at(a,1,0))
    elif k=='h05A':
        wheel((0,0,1),8,79,24,leaf,39)
        oval('6bb34e',(0,0,62),(58,63,58),n=18)
        for j in range(13):
            a=j*tau/13
            curl([at(a+.12*sin(m*1.6),59*sin(pi*m/10),62+58*cos(pi*m/10)) for m in range(11)],5,pine)
        curl([(0,0,112),(0,11,142),(0,40,145),(0,52,123),(5,38,114)],8)
        nursery_face((42,0,93),24,lime,2)
    elif k=='h053':
        rod(leather,(0,0,0),(0,0,161),16,5)
        for j in range(5):
            z=34+j*26;r=80-j*12
            piece([pine,teal,jade,leaf,lime][j],(0,0,z),[(-10,r*.88),(1,r),(49,r*.24)],12,rough=.14)
            for m in range(8):
                a=m*tau/8+j*.4
                blade(jade if j%2 else mint,at(a,r*.3,z+34),at(a,r,z-6),12,6,5,normal=at(a,1,1))
                if j<3 and m%3==0:oval(bronze,at(a,r*.85,z-9),(8,9,18))
    elif k=='h03Y':
        # Upright fan of jointed prickly pear pads. Fruit and flowers sit above the pad tips.
        for x,y,z,a,w,h,col in [(0,0,39,0,33,46,'146048'),(-8,-39,79,.76,29,46,jade),
                                (-16,36,98,-.62,33,52,'146048'),(-16,-45,128,-.08,27,40,jade),
                                (6,59,68,-.74,22,32,jade),(13,1,124,-.13,28,44,jade)]:
            oval(col,(x,y,z),(19,w,h),(a,0,0),n=13)
            for u,v in [(-.42,-.35),(.42,-.35),(0,0),(-.42,.35),(.42,.35)]:
                pos=(x+17,y+u*w*cos(a)-v*h*sin(a),z+v*h*cos(a)+u*w*sin(a))
                oval('ffd462',pos,(3.6,3.0,4),(a,0,0),n=5)
        for x,y,z,a in [(16,6,169,.23),(-10,-41,166,-.17),(-11,61,142,-.5)]:
            oval(wine,(x,y,z),(14,15,17),(a,0,0))
            oval(rose,(x+4,y,z+5),(14,14,15),(a,0,0))
            q=V((x+11,y,z+17))
            for j in range(5):
                b=tau*j/5
                oval(orange if j%2 else yellow,q+V((5*cos(b),9*sin(b),-6*cos(b))),(5,7,6),n=7)
            dot(ivory,q+V((4,0,4)),5)
    else:raise ValueError(k)
