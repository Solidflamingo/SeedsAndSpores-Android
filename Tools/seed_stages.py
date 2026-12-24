"""Species-specific mature structures, in local centimetres before posing."""
def mature(k,t,W,H,body,glow):
    def leaf(a,b,w,col,s=0,lobe=0):
        blade(col,a,b,w,4,5,lobe,normal=(1,0,0),curl=s*w*.31)
    def path(points,col,w):stalk(col,points,w,2)
    def blossom(p,n,r,col,heart):
        p=V(p)
        for j in range(n):
            a=tau*j/n
            oval(col,p+V((0,r*cos(a),r*sin(a)))*.56,(r*.3,r*.51,r*.39),(a,0,0),n=9)
        dot(heart,p+V((.3*r,0,0)),.35*r)
    def fruit(p,col,r):
        oval(col,p,(r,r,r*1.16));dot(cream,V(p)+V((.82,-.27,.6))*r,.22*r)
    if t==0:return
    if k=='Emerald':
        if t==2:
            # A cracked cap discloses a young cork stem.
            path([(0,0,H),(-6,-9,H+18),(0,1,H+33)],leather,7)
            leaf((0,-5,H+16),(0,-43,H+31),15,lime,1,.21)
        if t==3:
            for s in [-1,1]:
                leaf((0,s*9,6),(-3,64*s,35),20,jade,s,.22)
                fruit((0,47*s,H*.79),orange,10)
        if t==4:
            # A bonsai canopy, balanced over a leaning trunk.
            path([(-8,0,H),(-12,24,H+24),(-9,2,H+42)],leather,14)
            for y,z in [(-30,39),(28,58),(5,68)]:
                oval('458835',(-9,y,H+z),(26,37,19),rough=.1)
                oval(lime,(1,y-5,H+z+7),(22,30,13),rough=.08)
        if t==5:
            for s in [-1,1]:
                path([(-2,s*8,11),(-5,37*s,5),(-3,54*s,18),(-2,67*s,4)],bronze,11)
                leaf((0,26*s,8),(-17,74*s,56),18,orange,s,.22)
            blossom((4,0,H+12),6,19,honey,red)
    elif k=='Ruby':
        if t==1:
            path([(0,0,H),(-5,-14,H+19),(0,12,H+31)],'458835',6)
            leaf((0,-10,H+16),(0,34,H+13),11,lime)
        if t==2:
            # A closed papery poppy bud with a seam down its centre.
            oval('458835',(0,0,H+12),(15,21,21))
            oval(rose,(10,0,H+16),(10,13,18))
        if t==3:
            blossom((1,0,H+16),4,34,rose,ink)
        if t==4:
            for s in [-1,1]:
                leaf((-14,s*9,H*.3),(-10,s*71,H+19),24,red,s,.28)
                leaf((3,s*12,H*.2),(0,s*62,H*.32),16,honey,-s)
            piece(gold,(0,0,H),[(0,8),(22,14),(36,9)],12)
            oval(wine,(0,0,H+37),(14,19,4))
        if t==5:
            for s in (-1,1):
                path([(0,33*s,13),(-10,70*s,9),(-24,82*s,45),(-11,63*s,66)],red,12)
                blossom((0,68*s,68),5,21,tangerine,yellow)
            blossom((2,0,H+34),7,32,orange,red)
    elif k=='Amethyst':
        if t==1:
            oval(purple,(0,0,H+16),(23,21,25))
            oval(glow,(10,-6,H+28),(9,11,8))
        if t==2:
            for s in [-1,1]:
                leaf((-8,s*14,6),(-4,s*51,H*.55),12,glow,s)
        if t==3:
            # A tilted parasol with a skirt of gills.
            for j in range(12):
                a=tau*j/12
                rod(pink,(0,0,H*.72),(-3+49*cos(a),-4+49*sin(a),H*.66),4,1)
            blossom((27,-26,H*.85),5,16,glow,honey)
        if t==4:
            for s in [-1,1]:
                leaf((0,0,H),(-9,48*s,H+55),15,purple,-s,.13)
            fruit((1,0,H+24),mint,18)
        if t==5:
            # A witch's cap growing into a curled wand.
            path([(-7,0,H+11),(-4,13,H+35),(-5,-12,H+56),(0,-38,H+45)],'402547',28)
            jewel((3,-42,H+34),10,honey)
    elif k=='Aquamarine':
        if t==1:
            leaf((-9,0,H*.8),(-13,30,H+27),14,lime)
        if t==2:
            # A tadpole tail rolls out to one side.
            path([(-17,0,12),(-8,-44,6),(-7,-61,29),(-7,-55,56)],teal,13)
            leaf((-7,-56,31),(-4,-73,68),11,mint)
        if t==3:
            # A lily pad cap with a small pink bud.
            oval(jade,(-6,0,H+5),(39,44,9))
            blossom((1,12,H+21),5,16,pink,cream)
        if t==4:
            for s in [-1,1]:
                leaf((-4,22*s,14),(-27,71*s,H+39),20,sky,-s,.28)
        if t==5:
            for s in [-1,1]:
                path([(-9,s*27,5),(-12,s*61,20),(-3,s*72,51),(0,s*61,68)],mint,12)
                fruit((0,62*s,65),glow,12)
            blossom((3,0,H+31),7,30,pink,gold)
    elif k=='Diamond':
        if t==2:
            for s in [-1,1]:oval(ice,(0,s*35,16),(13,14,18),(-s*.48,0,0))
        if t==3:
            for s in [-1,1]:
                q=(-13,s*55,H*.81)
                leaf((-7,s*10,17),q,22,sky,s,.29)
                blossom(q,5,13,white,gold)
        if t==4:
            blossom((13,0,H+32),7,36,white,sky)
        if t==5:
            for s in [-1,1]:
                path([(0,22*s,H),(-9,54*s,H+29),(-5,63*s,H+55)],ice,8)
                jewel((-4,63*s,H+52),11,sky)
                leaf((0,s*20,0),(-9,s*71,10),15,cream,s)
    elif k=='Topaz':
        if t==1:
            path([(1,0,10),(-5,0,-6),(1,18,-13)],jade,7)
        if t==2:
            # A sour little sprout poking out of broken husk wings.
            for s in [-1,1]:leaf((0,0,0),(-12,s*57,26),16,'458835',s)
        if t==3:
            blossom((-4,-30,H*.87),6,27,yellow,bronze)
        if t==4:
            for s in [-1,1]:
                path([(-6,0,11),(-8,s*41,24),(-4,60*s,8)],jade,7)
                blossom((0,62*s,12),7,20,orange,leather)
        if t==5:
            # Two sun satellites flanking the open disk.
            for s in [-1,1]:
                blossom((0,54*s,H*.84),9,25,honey,leather)
                leaf((0,8*s,6),(-9,64*s,-14),20,jade,-s)
    elif k=='Sapphire':
        if t==1:leaf((0,0,9),(-2,-33,-8),10,sky)
        if t==2:
            bell((0,16,H-18),blue,sky,.88,(-.08,.88,-.45))
        if t==3:
            for s in [-1,1]:
                leaf((-11,12*s,6),(-14,71*s,85),23,blue,-s,.18)
                leaf((-6,22*s,18),(-9,66*s,74),11,glow,-s)
        if t==4:
            path([(-9,0,0),(-12,51,2),(0,61,33),(-3,38,55)],blue,15)
            fruit((0,54,43),glow,12)
        if t==5:
            for s in [-1,1]:
                stem=(-14,s*63,97)
                path([(-16,s*3,61),(-10,s*39,H+2),stem],teal,7)
                bell(stem,sky,white,.94,(.45,.2*s,-1))
    elif k=='Opal':
        # The root itself changes from a globule to a fork and a spiral.
        if t==2:
            for s in [-1,1]:
                path([(-6,s*12,25),(0,s*16,1),(0,s*28,-19)],body,17)
        if t>=3:
            path([(-6,0,29),(-4,-24,5),(0,6,-19),(0,22,-9)],body,24)
            path([(-5,16,25),(-1,18,-2),(1,-4,-17),(1,-23,-25)],orange,16)
        if t==3:blossom((0,-24,H+28),5,19,cream,honey)
        if t==4:
            for s in [-1,1]:
                path([(-8,s*7,H),(-4,44*s,H+13),(-6,54*s,H+46)],'458835',5)
                oval(lime,(-6,54*s,H+41),(12,16,20))
        if t==5:
            for j in (-1,1,0):
                q=(0,46*j,H+68-26*abs(j))
                path([(-5,0,H-11),(-12,28*j,H+17),q],jade,6)
                blossom(q,7,25,cream,honey)
