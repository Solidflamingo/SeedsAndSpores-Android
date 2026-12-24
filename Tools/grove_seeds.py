"""Eight garden characters. Model local X is the face normal, +Z the crown."""
mouths={}
exec((tools/'seed_stages.py').read_text())
def seed_character(k,t,sleep):
    growing_seed(k,t,sleep)

def growing_seed(k,t,sleep=False):
    start=len(verts)
    # Each cross-section has its own shoulders, cheek volume, point and posture.
    color,accent,high,W,H,D,slope,profile={
      'Emerald':('b65b2a','713218','a1d548',43,84,39,0,[.10,.67,.87,.98,1,.98,.88,.56,.1]),
      'Ruby':('d52145','891934','ff9341',48,77,40,.14,[.36,.71,.95,1,.98,.86,.71,.55,.35]),
      'Amethyst':('9c67db','492373','ef97ff',42,69,36,-.05,[.53,.89,1,.95,.86,.82,.73,.68,.44]),
      'Aquamarine':('12aa94','08736f','83fadd',48,69,42,0,[.31,.74,.98,1,.97,.83,.71,.54,.14]),
      'Diamond':('fff2d0','bdaf94','e2ffff',41,76,38,0,[.33,.72,.93,1,.93,.76,.59,.39,.14]),
      'Topaz':('32233e','140e2d','ffd55b',35,99,30,-.57,[.25,.73,.95,1,.92,.7,.48,.23,.01]),
      'Sapphire':('3247cf','241b81','6ce4ff',42,100,36,.65,[.31,.83,1,.99,.83,.61,.41,.24,.025]),
      'Opal':('ff9367','af4f4f','ffdfbb',44,84,36,.04,[.16,.46,.73,.93,1,.99,.91,.68,.36])}[k]
    if k=='Opal':
        color,accent,high='fa7820','ce461c','ffcf4a'
        profile=[[.19,.72,.97,1,.99,.88,.65,.49,.18],
                 [.14,.54,.79,.92,1,.98,.87,.65,.38],
                 [.55,.63,.79,.91,.98,1,.88,.74,.46],
                 [.41,.66,.82,.94,1,.87,.95,.64,.26],
                 [.18,.51,.72,.84,.96,1,.98,.83,.29],
                 [.43,.58,.86,.98,1,.94,.86,.72,.25]][t]
    # New anatomy at each stage. Compound root, high shoulders, winged hull and mature husk.
    profile=[a*b for a,b in zip(profile,[[1.5,1.12,1.02,1,.98,.96,.9,.83,.8],
        [.76,.84,.94,1,1,1.02,.95,.77,.5],[1.27,1.1,1,.98,.98,1,1.05,.99,.95],
        [.6,.8,.97,1,1.03,1.08,1.06,1,.84],[1.15,1.03,.97,1,.99,.95,1.03,1.03,1],
        [.71,.91,.98,.96,1,1.08,1.06,.97,.64]][t])]
    H*=[.81,1.04,.96,1.14,1.,1.17][t]
    W*=[1.04,.94,.99,1,.99,1.07][t]
    zs=[0,.12,.26,.42,.57,.72,.84,.94,1.]
    curves=[.08,-.07,.06,-.05,.09,-.04]
    profile=[r*(1+curves[t]*(2*u-1)) for u,r in zip(zs,profile)]
    def center(u):return slope*W*(max(0,u-.48)/.52)**2
    def radius(u):
        for j in range(1,len(zs)):
            if u<=zs[j]:
                f=(u-zs[j-1])/(zs[j]-zs[j-1]);return profile[j-1]*(1-f)+profile[j]*f
        return 0
    def skin(y,z,add=0):
        u=z/H
        return V((D*math.sqrt(max(0,radius(u)**2-((y-center(u))/W)**2))+add,y,z))
    def mark(col,y,z,w,h,d=2,thick=2,tilt=0):
        p=skin(y,z,d)
        oval(col,p,(thick,w,h),(tilt,0,.57*y/W),n=12)
    def leafwing(a,b,w,col,s=1,roll=0):
        blade(col,a,b,w,3,4,roll,normal=(1,0,0),curl=s*w*.22)
    def curlstem(points,col,w=4):stalk(col,points,w,1.6)
    def drop(p,r,col):
        dot(col,p,r)
        dot(ivory,V(p)+V((.8,-.34,.36))*r,.24*r)
    def cap(c,z,r,h,b):
        piece(c,(0,b,z),[(0,r*.85),(.14*h,r),(.46*h,.95*r),(.81*h,.67*r),(h,.27*r)],20,(.95,1,1))
    def arch(y,z,r,sign=1,col=ink,w=2.5):
        stalk(col,[skin(y+r*cos(pi*j/6),z+sign*r*.54*sin(pi*j/6),4) for j in range(7)],w,w)
    def iris(y,z,r,col=ink,look=0):
        p=skin(y,z,3)
        oval(ink,p,(4,r,r*1.21),n=14)
        if r>=9:
            oval(ivory,p+V((2,0,0)),(4,r*.85,r*1.04),n=12)
            oval(col,p+V((5,look,1)),(3,r*.66,r*.88),n=12)
        dot(white,p+V((7.9,look-.3*r,.49*r)),.25*r)
    piece(color,(0,0,0),[(z*H,r*W) for z,r in zip(zs,profile)],24,(D/W,1,1))
    for v in verts[start:]:v.y+=center(v.z*100/H)*.01
    # Hatching lips are also the projectile socket.
    z=H*.44
    lipZ=z-10
    lipY=0
    if k=='Emerald':
        # Nutty, a shy acorn scout growing into a bark-bearded stag.
        z=.43*H;lipZ=z-10
        cap(accent,H*.69,W*1.13,30,0)
        for j in range(2):
            for m in range(11):
                a=tau*(m+.5*j)/11
                p=(W*(.98-.17*j)*cos(a),W*(1.02-.17*j)*sin(a),H*.69+9+j*10)
                oval(['94512b','be7232'][j] if t<3 else [jade,leaf][j],p,(7,13,9),(0,-.47,a),n=8)
        rod(leather,(0,0,H*.69+23),(0,-8,H*.69+42),6,4)
        if t==1:leafwing((0,0,H*.69+30),(0,39,H*.69+54),15,lime)
        if t>=3:
            for s in [-1,1]:
                q=(-5,42*s,H*.7+31)
                curlstem([(0,15*s,H*.7+10),q,(-7,57*s,H*.7+49)],leather,8)
                leafwing(q,(-7,s*74,H*.69+32),12,leaf,s,.2)
                if t>=3:
                    rod(bronze,q,(-6,39*s,H*.7+64),6,2)
                    leafwing(q,(-8,66*s,H*.7+63),13,lime if t<5 else orange,s,.2)
                if t>=4:
                    for j in range(3):
                        leafwing((D-4,s*(3+8*j),z-8),(D-7,s*(9+13*j),z-34+j*5),10,honey if t==4 else cream,s)
                if t==5:
                    rod(leather,(-7,57*s,H*.7+49),(-3,s*78,H*.7+76),5,2)
                    drop((-4,78*s,H*.7+74),7,honey)
        for s in [-1,1]:
            y=s*16
            if sleep or t in (1,4):arch(y,z,6,-1)
            else:iris(y,z,7 if t<2 else 9,leather,s*-2)
            if t>=2:mark(cream if t==5 else accent,y,z+10,10,3,4,3,s*.21)
            if t>=3:mark(honey if t<5 else cream,s*10,z-10,12,5,6,4,s*.3)
    elif k=='Ruby':
        # A freckled hothead with a poppy capsule, flared cheeks and fire-red petals.
        z=.46*H;lipZ=z-10
        for j in range(9):
            a=tau*j/9
            oval(accent,(13*cos(a),13*sin(a),H-1),(17,6,4),(0,-.24,a))
        for s in (-1,1):
            for j in range(3):mark('ffb565',s*(26+5*(j%2)),H*.25+j*4,2.6,2.3)
            if sleep:arch(18*s,z,8,-1)
            else:iris(18*s,z,7+t*.55,accent,-2*s)
            if t>0:mark('521732',s*17,z+10,13,3.6,6,3,s*(.12+.075*t))
            for j in range([0,0,1,0,0,2][t]):
                a=.35+.47*j
                b=(-6,14*s,H*.68)
                q=(-8,s*(19+58*sin(a)),H*.61+(41+3*t)*cos(a))
                leafwing(b,q,17 if t<4 else 15,orange if j%2==0 else rose,s,.1)
                if t>=3:leafwing((6,14*s,H*.69),V(q)*.81+V((14,0,6)),10,honey,s)
        if t>=4:leafwing((0,0,H-4),(-5,-9,H+46),14,orange)
        if t==5:drop((D*.7,0,H*.81),9,yellow)
    elif k=='Amethyst':
        # A watchful deceiver. A lilac mushroom beret opens into a constellation of eyes.
        z=.43*H;lipZ=z-19
        brim=41+4*t
        cap(accent,H*.75,brim,24+t*4,-4)
        cap('8140b4',H*.75+5,brim*.98,25+t*4,-4)
        for j in range(6):
            a=j*tau/6
            oval(high,(.69*brim*cos(a),.69*brim*sin(a)-4,H*.75+22+2*t),(7,9,4),(0,-.65,a))
        if sleep:arch(0,z,17,-1,w=4)
        else:
            iris(0,z,16+t*.84,accent,3 if t==1 else 0)
            if t>=2:mark('36133b',0,z,4,12,13,3)
        if t==1:leafwing((0,-17,H),(0,-39,H+28),10,lilac)
        for s in [-1,1]:
            for j in range([0,0,1,0,1,2][t]):
                q=(-7,(62+j*4)*s,H*.5+51-34*j)
                curlstem([(-9,s*21,17),(-12,s*55,23),q],accent,6)
                drop(q,12,purple)
                if t>=3:drop(V(q)+V((8,0,0)),7,ivory);dot(ink,V(q)+V((14,0,0)),4)
        if t>=4:
            for j in [-1,0,1]:jewel((1,21*j,H+32-9*abs(j)),11,honey if t==5 else high)
    elif k=='Aquamarine':
        # A happy pond skipper with stalk eyes, lilypad ears and bubble gills.
        lipZ=.39*H
        for s in [-1,1]:
            p=V((16,s*24,.76*H))
            oval(color,p,(19,18,19))
            if sleep or t==1:
                stalk(ink,[p+V((18,8*s,-1)),p+V((19,0,5)),p+V((18,-8*s,-1))],2.7,2.7)
            else:
                dot(ink,p+V((15,0,2)),10)
                dot(ivory,p+V((23,-4,5)),3.6)
            mark(blush,s*29,H*.43,7,4)
            for j in range([0,1,0,2,0,1][t]):
                q=(-7,s*(67-j*2),H*.78-j*21)
                leafwing((-6,s*27,33),q,14,mint if j!=1 else high,s)
                if t>=3:drop(q,8,high)
            if t>=4:
                q=(-8,41*s,H+37);curlstem([(-8,s*21,H-15),(-7,18*s,H+25),q],teal)
                drop(q,14,high)
        if t>=2:drop((0,0,H+4),8+1.4*t,high)

    elif k=='Topaz':
        # A laughing striped sunflower pip with a growing solar ruff.
        z=H*.43;lipZ=z-9
        for j in [-2,-1,0,1,2]:
            a=.49*j
            def stripe(u):
                return (D*radius(u)*cos(a)+1,center(u)+W*radius(u)*sin(a),H*u)
            curlstem([stripe(.61+i*.045) for i in range(9)],honey if j%2 else ivory,3)
            if j:curlstem([stripe(.08+i*.036) for i in range(5)],honey,2)
        for s in [-1,1]:
            arch(s*14,z,7.8,-1 if sleep else 1,high,3.1)
            mark(rose,s*22,z-7,4,2)
        if t:
            n=[0,2,4,6,9,13][t]
            for j in range(n):
                a=(j-(n-1)*.5)*[0,1.12,.65,.61,.55,.45][t]
                pos=V((-10,0,H*.5))
                r=54 if t==1 else 59+4*t
                v=V((0,sin(a),cos(a)))
                leafwing(pos,pos+v*r,14 if t<=2 else 16,high if j%2 else orange)
                if t>=4:leafwing(pos+V((6,0,0)),pos+v*(r*.8)+V((9,0,0)),9,yellow)
                if t==5:dot(cream,pos+v*(r-6)+V((5,0,0)),3)
    elif k=='Diamond':
        # A drowsy edelweiss dormouse curled in a downy seed parachute.
        z=.43*H;lipZ=z-8
        for s in [-1,1]:
            if t==2 and s==1 and not sleep:iris(15,z,7,teal)
            else:arch(s*15,z,7,-1,accent if sleep else '4d3843',2.6)
            mark(blush,s*23,z-9,6,3)
            if t>=1:
                q=(-5,27*s,H+20+4*t)
                oval(ivory,q,(11,13,27),(-.37*s,0,0));oval(sky,V(q)+V((9,0,0)),(4,7,17),(-.37*s,0,0))
            for j in range([0,0,1,0,0,2][t]):
                a=.9+j*.48
                b=V((-4,s*21,z))
                q=b+V((-7,s*40*sin(a),43*cos(a)))
                leafwing(b,q,12,ice if j%2 else white,s)
                if t==5:drop(q,5,sky)
        for j in range(5):
            q=(6,(j-2)*13,H*.83-3*(j-2)**2)
            oval(ivory,q,(19,15,16),n=9,rough=.045)
        if t>=2:petals((16,0,H*.91),6,21,7,white,ice);dot(gold,(24,0,H*.91+6),7)
        if t>=4:piece(honey,(-4,0,H+11),[(0,21),(13,13),(22,4)],6)
    elif k=='Sapphire':
        # A shy blue drop. Fins unfurl into a gliding kingfisher.
        z=.374*H;lipZ=z-13
        for s in [-1,1]:
            if sleep:arch(s*17,z,8,-1)
            else:
                iris(s*17,z,11,accent,-2*s)
                mark(high,s*18,z-8,5,2,9)
            mark('938cff',s*26,z-11,6,3)
            for j in range([0,0,1,0,2,1][t]):
                q=(-7,(57+5*t-j*6)*s,z+21+7*t-24*j)
                leafwing((-6,21*s,z-9),q,13,[sky,'6080ed',blue,high][j],s)
                if t>=4:drop(q,5,ice)
        drop((1,center(1),H),7 if t<3 else 10,high)
        if t>=2:leafwing((0,3,H*.68),(-3,-28,H+9),13,high)
        if t>=3:leafwing((-3,2,H*.72),(-8,-2,H+31),13,'78a2ff')
        if t==5:
            for j in range(3):jewel((0,-29+j*26,H+26-j*9),8,sky)
    else:
        # A cheeky carrot with a tapered taproot and carved transverse wrinkles.
        z=.5*H;lipZ=z-10;lipY=3
        for s in [-1,1]:
            if sleep or s==-1:arch(s*17,z,7,-1 if sleep else 1)
            else:iris(s*17,z,9,accent,-2)
            mark('ffad70',s*26,z-8,5,3)
            mark(accent,21*s,H*.7,11,2,1)
            mark(accent,11*s,H*.19,8,1.7,1)
        for j in ([-1,1] if t in (0,1,2) else [-1,0,1]):
            leafwing((0,0,H*.89),(-7,j*[15,28,34,41,25,37][t],H+[12,33,20,38,26,32][t]-j*9),8 if not t else 14,lime if j>0 else jade,j,.21)
    mature(k,t,W,H,color,high)
    if not sleep:
        if k=='Topaz':
            mark(rose,0,lipZ,6,5,3);mark(pink,0,lipZ-2,4,2,5)
        elif k in ('Opal','Aquamarine'):arch(lipY,lipZ,7 if k=='Opal' else 11,-1,w=2.3)
        elif k=='Ruby' and t>1:
            mark(ink,0,lipZ,8,5,3);mark(white,4,lipZ+2,2,2,5)
        else:mark(ink,lipY,lipZ,3.6,2.9,5 if k!='Emerald' else 9)
    # Rigid rotation preserves the proportions and registers the mouth from the same pose.
    pose={'Emerald':.10,'Opal':-.19,'Sapphire':-.13,'Ruby':.13,'Topaz':.08,'Amethyst':.14}
    R=Euler((pose.get(k,0)*(1-t*.17),-.69 if not sleep else -.96,.03)).to_matrix()
    pivot=V((0,0,.01*H*.44))
    for j in range(start,len(verts)):verts[j]=R@(verts[j]-pivot)+pivot
    lift=.05-min(v.z for v in verts[start:])
    for v in verts[start:]:v.z+=lift
    if not sleep:
        lip=R@(skin(lipY,lipZ,8)*.01-pivot)+pivot
        lip.z+=lift
        mouths[key]=lip*100
    else:
        for s in [-1,1]:
            blade(jade,(0,0,0),(22,46*s,38),20,5,6)
