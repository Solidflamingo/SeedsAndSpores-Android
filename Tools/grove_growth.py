"""Secondary growth, champion forms, and species specific anatomy."""
def jewel(p,r,color,highlight=white):
    piece(color,p,[(-r*1.45,.08*r),(-.14*r,r),(.48*r,.83*r),(1.7*r,.04*r)],6,rot=(0,-.42,0))
    oval(highlight,V(p)+V((.55,.12,.68))*r,(.29*r,.22*r,.38*r),n=6)
def curl(p,steps,color,width):
    q=V(p);path=[q]
    for x,y,z in steps:
        q=q+V((x,y,z));path.append(q)
    stalk(color,path,width,.8)
def oakleaf(p,q,w,col):
    blade(col,p,q,w,7,4,.19)
    rod('b9df4b',V(p)+V((2,0,2)),V(q)+V((2,0,2)),2,.5)
def arc(p,r,ratio,start,end,color,w,beads=0):
    def at(a):return V(p)+V((-ratio*r*sin(a),r*cos(a),r*sin(a)))
    stalk(color,[at(start+(end-start)*i/20) for i in range(21)],w,w)
    for i in range(beads):
        dot(cream,at(start+(end-start)*(i+.5)/beads),w*1.85)
def flourish(k):
    k={'h04Y':'h015','h02W':'h01B','h02L':'h018','h02P':'h017','h02O':'h01A','h05E':'h016'}.get(k,k)
    if k=='h015':
        for s in [-1,1]:
            # Folded wing fingers.
            for j in range(3):
                tip=(-8,s*(91-12*j),105-21*j)
                blade(dusk,(0,s*26,77),tip,18,4,5,.25)
                stalk(lilac,[(2,s*26,79),(4,s*65,117),tip],3,1)
        jewel((18,0,67),10,rose)
    elif k=='h018':
        for s in [-1,1]:
            curl((-8,s*41,78),[(15,s*21,-18),(10,s*5,-21),(8,-s*18,-11),(5,-s*9,14)],mint,5)
            blade(teal,(-10,0,67),(-7,s*77,141),13,4,4,curl=14*s)
    elif k in ('h01B','n003','h019','h05D','h057'):
        arc((-28,0,132),57,.45,0,pi,gold if k!='h019' else sky,2.1,11)
        for s in [-1,1]:
            for j in range(3):
                q=(-34,s*(18+j*18),198-13*j)
                blade(cream if k=='h01B' else c,(-10,0,106),q,14,5)
                dot(gold,q,4)
    elif k in ('h040','n002'):
        for i in range(6):
            a=i*tau/6
            jewel((-12-43*cos(a),77*sin(a),105+58*cos(a)),9,c)
        arc((-10,0,104),73,.75,0,tau,gold,2,18)
    elif k=='n000':
        for s in [-1,1]:
            for j in range(3):
                tip=(-5-j*9,s*(71+j*8),74+17*j)
                blade([blue,teal,mint][j],(0,0,43),tip,12,7,curl=12*s)
        for j in range(3):
            blade(orange,(-16,6,115),(-47,-76+j*15,160+20*j),11,8)
    elif k in ('n004','h053','n005'):
        for s in [-1,1]:
            for j in range(3):
                blade(white if k=='n005' else blue,(0,s*6,43),(-15,s*(74-j*16),63+j*11),12,3)
            if k!='n005':
                blade(honey,(10,0,49),(22,48*s,90),7,5)
        if k=='n005':arc((-21,0,115),65,.42,-.4,pi+.4,ice,2,6)
    elif k in ['h029','h016','n00C','h01N']:
        for s in [-1,1]:
            for j in range(3):
                q=(-14,s*(71-j*12),69+12*j)
                blade(wine,(0,0,39),q,13,6)
                if k=='h029':
                    stalk(red,[(0,0,76),(4,(47+j*11)*s,90-j*7),(29,(69+j*7)*s,30+j*5)],4,1)
                else:dot(orange if k=='h016' else c,q,6)
    elif k in ('h017','n00A','h03X','h014'):
        for s in [-1,1]:
            for j in range(2):
                q=(4,s*(46+17*j),53+23*j)
                rod(jade,(0,0,33),q,5)
                cluster(q,15,c,h)
    elif k=='h01A':
        for s in [-1,1]:
            for j in range(3):
                blade('a7d6c6',(0,0,30),(-13,s*(73-j*6),101+j*24),11,5,3,.33)
            curl((0,s*41,66),[(0,s*23,8),(0,s*9,20),(0,-s*19,7),(0,-s*1,-7)],white,4)
    elif k in ('n001','n00E','n008','n009','n00F'):
        for s in [-1,1]:
            blade(leaf,(-4,0,24),(-8,s*69,117),14,4,4,.17)
            if k in ('n009','n008'):jewel((4,s*48,64),12,sky)
            if k=='n00F':curl((0,s*21,34),[(4,33*s,9),(5,18*s,18),(4,-10*s,21)],teal,6)

