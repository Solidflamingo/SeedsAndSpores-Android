"""Harvest collection. Each key specifies an active plant sculpture, built for the game camera."""
def orchard_cast(k,tier):
    style,c,h=forms[k]
    def at(a,r,z):return V((r*cos(a),r*sin(a),z))
    def stem(q,w=7,base=(0,0,1),bend=0):
        if k in arches:
            # Grow a curved cane to the head. Its elbow throws a leaf in counterbalance.
            tip=V(q)
            a=V(base)
            side=1 if tip.y>0 else -1
            knee=a.lerp(tip,.40)+V((-16,-side*37,5))
            crook=a.lerp(tip,.90)+V((-17,-side*22,13))
            def cane(t):
                u=1-t
                return a*u**3+3*knee*t*u*u+3*crook*t*t*u+tip*t**3
            stalk(jade,[cane(i/7) for i in range(8)],w+3,w*.86)
            if tip.z>=140:
                for t,sign in ((.32,-side),(.56,side)):
                    root=cane(t)
                    blade(leaf if sign==side else lime,root,root+V((13,sign*55,27)),15,12,5,.09,curl=sign*8)
                if k in ('h01N','h040','h05D','h058'):
                    start=cane(.61)
                    end=start+V((22,-side*56,9))
                    stalk(jade,[start,start+V((5,-side*32,27)),end],5,3)
                    bell(end,c,h,.59,(.68,-side*.28,-.82))
            return
        mid=V(base).lerp(V(q),.5)+V((-6,bend,0))
        stalk(jade,[base,mid,q],w,w*.73)
    def rosette(a,n,size,width,col,tip,up=0,curl=0):
        for i in range(n):
            v=tau*i/n
            blade(col if i%2 else tip,a,V(a)+at(v,size,up),width,7,4,.09,normal=(0,0,1),curl=curl)
    def bud(p,r,col,accent,count=5,swirl=0):
        for i in range(count):
            a=i*tau/count
            blade(col,p,V(p)+ray(a)*r+sunward*(r*.24),r*.38,r*.12,r*.17,curl=swirl)
        dot(accent,V(p)+sunward*r*.33,r*.29)
    def ringlets(p,n,r,length,col,b=3):
        for j in range(n):
            a=tau*j/n
            end=V(p)+ray(a)*r+sunward*length
            rod(gold,V(p),end,1.75,1.25,n=5)
            dot(col,end,b)
    def pet(p,r=25,color=cream,mood=0):
        nursery_face(p,r,color,mood)
    def foliage(n=5,r=57):
        rosette((0,0,6),n,r,18,leaf,jade,23,5)
    def plate(p,r,col):
        piece(col,p,[(-7,r*.72),(1,r),(6,r*.89)],16,rot=sunward.to_track_quat('Z','Y'))
    # height, horizontal reach, forward nod
    arches={'h01O':(144,-34,9),'h02U':(198,26,8),'h016':(147,26,17),'h05E':(206,-24,7),
            'h029':(165,29,19),'e006':(187,-34,8),'h01B':(143,27,7),'h02W':(171,-27,12),
            'h05D':(201,31,12),'h01N':(170,-43,14),'h05B':(227,24,10),'h052':(186,42,18),
            'h040':(181,-28,18),'h019':(160,-37,13),'h058':(196,36,11),'h02Q':(167,25,16),'h05F':(207,-34,17)}
    def apex(j=0):
        z,y,x=arches[k]
        if j:return V((x+12,66*j,z*(.63 if j*y>0 else .47)))
        return V((x,y,z))
    p=apex() if k in arches else V((0,0,78))
    if k=='n00H':
        # The last graft grows the keeper's orchard around the brim of his hat.
        for j in range(7):
            a=tau*j/7
            stalk(leather,[(0,0,0),at(a,27,17),at(a,53,7)],12,3)
        pet((0,0,72),56,'e79570',2)
        for j in range(7):
            a=(j-3)*.39
            oval(ivory,(46-19*abs(a),51*sin(a),46-15*cos(a)),(16,15,20))
        oval(peach,(58,0,80),(14,13,11))
        ring(bronze,100,75,11,n=24);ring(honey,109,74,7,n=24)
        piece(orange,(0,0,115),[(0,46),(25,42),(38,26)],18)
        ring(teal,116,46,12,n=20)
        for j in range(3):
            q=(-11,(j-1)*31,161-abs(1-j)*11)
            oval(jade,q,(28,31,30),rough=.08);bud(V(q)+sunward*24,15,white,gold)
    elif k in ('h04Z','h03Z'):
        dragon=k=='h03Z'
        for j in range(6):
            a=tau*j/6
            stalk(bronze,[(0,0,41),at(a,33,9),at(a+.25,61,3)],11,3)
        piece(leather,(0,0,0),[(0,30),(35,20),(74,26)],10,rough=.13)
        for j in range(5):
            a=j*tau/5
            q=at(a,57,91+12*cos(3*a))
            stalk(bronze,[(0,0,50),at(a,41,65),q],13,6)
            if dragon:rosette(q,9,44,9,pine,mint,25,6)
            else:
                oval(leaf,q,(44,43,34),rough=.14)
                oval(lime,q+V((9,3,19)),(30,33,19),rough=.12)
                for m in range(4):
                    b=tau*m/4
                    rod(cream,at(a,24,47+m*6),at(a+.11,39,52+m*6),4,.2,n=5)
                oval(orange,q+V((31,0,-8)),(11,11,15))
        if dragon:rosette((0,0,111),11,54,11,jade,lime,40)
        else:pet((17,0,73),26,bronze,1)
    elif k=='h035':
        foliage()
        for j in (-1,1,0):
            a=j*32
            ht={-1:90,1:62,0:127}[j]
            x=12 if j else -14
            rod(jade,(x,a,0),(x,a,ht),15,13)
            for z in range(11,ht,25):ring(lime,z,16,5,(x,a),12)
            ring(honey,ht,14,5,(x,a),12)
            fan((x,a,ht),29,jade,lime)
        pet((19,0,68),23,lime,2)
    elif k in ('h04U','h02V','h03Y','h033','h04S','h01A','h02O'):
        if k=='h04U':
            for s in (-1,1):
                stalk(leather,[(0,0,1),(0,10*s,42),(0,47*s,86),(4,76*s,96)],9,5)
                for j in range(4):
                    q=(0,18*s+j*s*14,54+j*12)
                    blade(jade,q,(-15,s*(9+j*17),112+j*8),17,5)
                    oval(cream,V(q)+V((10,0,-3)),(13,12,13))
            pet((6,0,56),25,rose,1)
        elif k=='h04S':
            for s in (-1,1):
                for j in range(3):
                    path=[V((0,0,11)),V((-31,j*7*s,62)),V((7,(48+j*9)*s,104-j*22)),V((38,(77+j*6)*s,48-j*14)),V((53,s*61,8+j*4))]
                    for a,b in zip(path,path[1:]):blade([jade,leaf,lime][j],a,b,18,6,6,.12)
            for j in (-1,0,1):
                q=(-12,j*23,103-abs(j)*19)
                stem(q,5);oval(orange,q,(14,11,24))
                for a in range(4):ring(honey,q[2]-12+a*7,13,3,q[:2])
        else:
            silver=k in ('h01A','h02O')
            n={'h02V':5,'h03Y':7,'h033':6,'h01A':9,'h02O':13}[k]
            for j in range(n):
                a=(j/(n-1)-.5)*3.72
                l=92-17*(j%2)
                base=V((0,0,6));end=V((-26,l*sin(a),72+l*(1.17 if silver else 1.37)*cos(a)))
                blade(c if j%2 else h,base,end,13 if silver else 25,8,5,.42 if silver else .1,curl=5)
                rod(white if silver else lime,base,end,2,.7)
                if k in ('h03Y','h02V'):
                    for m in range(3):
                        q=base.lerp(end,.4+m*.16)+sunward*11
                        for s in [-1,1]:
                            dot(pine if k=='h02V' else purple,q+V((0,8*s,0)),4.5)
            if k=='h02O':
                for j in [-1,1,0]:bud((8,28*j,71-18*abs(j)),23,cream,gold)
            elif k=='h01A':pet((15,0,43),22,ice,1)
            elif k=='h033':
                for j in (-1,1):
                    for i in range(4):cluster((12,23*j,63+16*i),13,lilac,white)
            elif k=='h03Y':pet((17,0,51),24,jade,2)
            else:bell((10,0,45),cream,lime,1.53,(.65,0,.8))
    elif k in ('h018','h02L','h054','h041','h04T'):
        foliage(7)
        if k in ('h018','h02L'):
            for s in ([-1,1] if k=='h02L' else [1]):
                path=[(0,0,0),(-18,-38*s,80),(-22,-28*s,130),(-10,30*s,147),(1,61*s,123)]
                stalk(jade,path,10,4)
                for m in range(7):
                    q=V((1,s*(26+m*5),133-m*13))
                    blade(mint if m%2 else sky,q,q+V((24,s*18,-27)),11,5,5,curl=-9*s)
            if k=='h018':pet((13,-16,67),22,mint)
            else:bud((12,0,65),38,sky,cream,6)
        elif k=='h041':
            for j in [-2,2,-1,1,0]:
                q=(-12,j*29,117-abs(j)*26)
                stem(q,4);bud(q,29,blue,white)
        else:
            for j in ([0] if k=='h04T' else [-1,1,0]):
                ht=172-42*abs(j); y=40*j
                stem((0,y,ht),6)
                for i in range(14):
                    a=i*2.4
                    q=at(a,24-i,ht-96+i*7)+V((0,y,0))
                    if k=='h04T':oval(honey if i%2 else ivory,q,(13,12,18))
                    else:bud(q,15 if i<9 else 11,sky if i%2 else blue,white)
            if k=='h04T':rosette((0,0,2),15,81,11,teal,lime,42)
    elif k in ('h017','h02P','hatw','h050','h051','h05A','h05G'):
        foliage()
        if k in ('h017','h02P'):
            for s in ([-1,1,0] if k=='h02P' else [0]):
                q=V((-10,45*s,114-abs(s)*44 if k=='h02P' else 76))
                stem(q)
                for j in range(12):
                    a=2.4*j
                    cluster(q+at(a,35-j*2,5*j),17 if j<9 else 13,[pink,lilac,'9281ed'][s+1],white,4)
            if k=='h017':pet((26,0,63),21,lilac,1)
        elif k=='h05G':
            for j in range(7):
                q=at(j*tau/7,41,63+17*(j%2))
                stem(q);petals(q,6,38,13,white,pink,10);cluster(q+sunward*13,16,pink,wine)
            pet((0,0,108),29,cream,1)
        else:
            for j in range(8):
                a=tau*j/8
                q=V((0,0,82))+ray(a)*(52 if k!='h050' else 42)+sunward*(12*(j%2))
                stem(q,5,bend=12)
                if k=='h051':bell(q,cream,lime,.91,sunward+ray(a)*.42)
                else:bud(q,32 if k!='h05A' else 26,white,rose if k=='h05A' else gold,5,10 if k=='hatw' else 0)
            if k=='h050':pet((9,0,92),30,cream,2)
            elif k=='h05A':bud((11,0,88),46,pink,wine)
            elif k=='h051':jewel((16,0,93),24,honey)
            else:rosette((0,0,48),6,42,13,jade,lime,44)
    elif k in ('h015','h059','h04A','h014','h02K','h056','h053','h055'):
        foliage(6,65)
        stem(p,12)
        if k=='h015':
            for s in (-1,1):
                for j in range(3):
                    blade(c,p,(-23,s*(86-j*5),137-32*j),24,9,6,.23,curl=s*8)
                stalk(lilac,[(0,s*19,80),(12,s*58,53),(27,s*68,9)],2,.6)
            pet(p,31,plum,2)
            for s in (-1,1):blade(purple,p,(-8,s*25,128),13)
        elif k=='h059':
            for j in range(11):
                a=j*tau/11
                q=at(a,60,99-35*cos(a))
                blade(wine,(0,0,14),q,26,13,7,.16,normal=(0,0,1))
                oval(rose,q,(12,16,8),(0,0,a),n=7)
            piece(honey,(0,0,50),[(0,22),(58,18),(106,13),(121,3)],14)
        elif k=='h04A':
            for j in range(5):
                q=V((0,0,57))+ray(tau*j/5)*55
                oval(c,q,(40,43,33),(0,.56,0))
                for i in range(7):dot(h,q+sunward*32+ray(tau*i/7)*21,4.5)
            plate((4,0,60),42,orange);plate((9,0,66),32,wine)
            ringlets((16,0,71),13,26,7,honey,3)
        elif k in ('h014','h02K'):
            for s in ([0] if k=='h014' else [-1,1]):
                q=V((1,s*39,82+18*s))
                stem(q)
                blade(cream,q,q+ray(0)*65,29,6,6,lobe=.11)
                for a in [-1,1]:
                    tip=q+V((12,a*47,-38))
                    blade(wine,q,tip,9,12,6,curl=22*a)
                    dot(honey,tip,6)
                oval(yellow if not s else orange,q+V((21,0,-12)),(24,31,25))
                oval(bronze,q+V((28,0,6)),(18,21,11))
                if not s:pet(q+V((23,0,9)),14,ivory,2)
        elif k=='h053':
            for j in [-1,1,0]:
                q=(-15,48*j,112-abs(j)*47)
                stem(q)
                petals(q,3,52,22,blue,lilac,10,.5,8,.2,7)
                petals(q,3,41,14,lilac,white,18,0,7,.21,-9)
                ringlets(q,3,17,22,gold,5)
        elif k=='h056':
            petals(p,5,86,31,purple,lilac,0,0,11,.18,9)
            bell(p,pink,cream,1.56,sunward)
            bud(p+sunward*52,23,wine,gold)
        else:
            for j in [-1,1,0]:
                q=(-16,j*56,100-28*abs(j))
                stem(q)
                petals(q,6,53 if j else 68,18,purple,lilac,6,.5,7,.07,7)
                ringlets(q,11,13,23,cream,3.5)
    elif k in ('h029','e006','h016','h05E','h02J','h01O','h02U'):
        foliage()
        if k in ('h01O','h02U'):
            for j in range(6):
                a=tau*j/6
                stalk(red,[(0,0,49),at(a,29,17),at(a+.31,62,6)],12,4)
            for j in ([-1,1,0] if k=='h02U' else [0]):
                q=apex(j)
                stem(q,6)
                petals(q,9,44 if j else 59,13,white,cream,8)
                ringlets(q,11,14,18,gold,4)
                if not j and k=='h02U':pet(q+sunward*12,16,honey,1)
        elif k=='h02J':
            for j in range(11):
                u=(j-5)/5
                q=(10*sin(j*2.6),u*65,125-30*u*u+6*cos(j*2.5))
                blade(wine,(0,0,10),q,15,12,6,.18)
                oval(rose,q,(23,14,19),(.32*u,0,0),rough=.1)
            pet((16,0,69),23,wine)
        elif k in ('h016','h05E'):
            for j in ([0] if k=='h016' else [-1,1,0]):
                q=apex(j);stem(q)
                r=29 if j else 44
                oval(red,q,(r,r,r))
                for m in range(38):
                    a=2.4*m;z=1-2*(m+.5)/38
                    tip=q+at(a,math.sqrt(1-z*z),z)*r*1.23
                    rod(rose,q,tip,4,2,n=5)
                    dot(orange if m%3 else gold,tip,5)
            if k=='h016':pet(q+sunward*36,22,red,1)
        else:
            stem(p,8)
            for j in range(8):
                a=tau*j/8
                q=p+ray(a)*72
                blade(tangerine,p,q,12 if k=='h029' else 21,14,5,.25,curl=12)
                tip=q+ray(a+.91)*28+sunward*20
                blade(rose if k=='h029' else yellow,q,tip,8,4)
                if k=='h029':
                    stalk(red,[p,q+sunward*27,tip+sunward*32],2,1)
                    dot(peach,tip+sunward*32,4)
            ringlets(p,9,21,17,gold,5)
    elif k in ('h01B','h02W','h05D','h019','h058','h02Q','h05F','h040','h03X','h01N','h02M','h05B','h02R','h052','h04X'):
        # Different petal arrangements, not concentric copies of the same daisy.
        if k in ('h01B','h02W','h05D'):
            for j in range(5):
                a=tau*j/5
                oval(jade if j%2 else teal,at(a,31,9),(42,32,8),(0,-.23,a))
            p=apex()
            stem(p,10)
            for j in range(2 if k=='h01B' else 3):
                petals(p,8 if k!='h05D' else 12,77-16*j,19 if k!='h05D' else 12,c,h,j*11,j*.46,-8)
            if k=='h01B':pet(p+sunward*15,23,cream,1)
            elif k=='h02W':
                plate(p+sunward*36,24,honey)
                ringlets(p+sunward*38,10,17,7,cream,4)
                for j in (-1,1):
                    q=apex(j);stem(q,4);oval(pink,q,(14,13,25))
            else:ringlets(p,19,18,46,yellow,4)
        elif k in ('h03X','h01N','h02M','h05B','h02R','h052','h04X'):
            foliage()
            for j in ([-1,1,0] if k in ('h05B','h04X','h03X') else [0]):
                q=apex(j)
                stem(q,6)
                if k=='h04X':
                    bell(q,blue,sky,1.22,sunward)
                    petals(q+sunward*34,5,36,12,blue,lilac,7)
                    ringlets(q+sunward*35,6,10,5,white,3)
                else:
                    n={'h01N':5,'h03X':5,'h05B':8,'h02M':19,'h02R':12,'h052':5}[k]
                    length=42 if j else 69
                    petals(q,n,length,length*min(.54,3/n),c,h,6,.5,-7,.04,4)
                    if k=='h02R':
                        pet(q+sunward*16,28,'442032',2)
                    elif k=='h02M':pet(q+sunward*13,22,honey,1)
                    else:
                        ringlets(q,n+5,17 if not j else 11,22,yellow,4)
                        dot(lime if k!='h05B' else orange,q+sunward*21,11)
        elif k=='h040':
            foliage();stem(p)
            petals(p,10,81,19,white,sky,2)
            for j in range(36):
                a=tau*j/36
                v=p+ray(a)*38+sunward*17
                rod(purple,p,v,3,2)
                rod(blue,v,v+ray(a)*21,2,1.5)
            ringlets(p,5,24,34,lime,6)
            jewel(p+sunward*36,12,sky)
        else:
            foliage()
            stem(p,12)
            n,levels,w,lift,curve,turn={
              'h019':(13,3,11,8,7,3),'h058':(15,5,12,7,12,3),
              'h02Q':(7,4,29,10,-13,16),'h05F':(14,3,13,17,-13,0)}[k]
            for j in range(levels):
                petals(p,n,86-j*14,w,c if j<2 else h,h,lift*j,j*.46,curve,.06,turn)
            if k=='h05F':
                oval(pink,p+sunward*46,(35,34,33))
                for j in range(30):
                    a=tau*j/30
                    dot(cream,p+sunward*69+ray(a)*24,5)
            elif k=='h019':pet(p+sunward*27,22,cream,1)
            elif k=='h058':ringlets(p,13,13,43,gold,4)
            else:bud(p+sunward*38,26,rose,pink,6,11)
    else:raise ValueError('Missing sculpture '+k)
