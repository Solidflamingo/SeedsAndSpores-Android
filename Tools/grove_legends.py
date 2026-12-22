"""Botanical anatomy and late-game silhouettes. Coordinates in centimetres."""
def ray(a):
    return V((-.672*cos(a),sin(a),.741*cos(a)))
sunward=V((.741,0,.672))
def royal_keeper():
    # A walking orchard at rest. The player keeps their separate straw-hatted gardener.
    piece(bark,(0,0,17),[(0,41),(19,32),(46,23),(84,33),(103,23)],13,rough=.09)
    for i in range(7):
        a=i*tau/7
        stalk(bronze,[(16*cos(a),16*sin(a),69),(29*cos(a),29*sin(a),29),(51*cos(a),51*sin(a),12)],9,2)
    for s in (-1,1):
        stalk(leather,[(0,0,55),(-3,s*48,78),(-11,s*70,116),(-6,s*73,151)],14,4)
        for j in range(3):
            q=(-17,s*(38+j*17),139-j*12)
            oval([leaf,jade,pine][j],q,(32,33,31),rough=.13)
            for i in range(3):
                v=V(q)+V((19,s*(i-1)*16,16-10*i))
                oval(lime if j==0 else mint,v,(12,11,12),rough=.12)
        stalk(gold,[(3,s*74,116),(8,s*83,95),(9,s*82,78)],2,2)
        jewel((10,s*82,73),10,orange)
        for i in range(3):
            q=(13,s*(58+i*12),73-i*12)
            blade(jade,(0,s*18,32),q,13,5,4,.2)
    oval(pine,(-10,0,128),(44,51,36),rough=.12)
    ring(honey,145,43,12,(-8,0))
    for j in range(9):
        a=j*tau/9
        q=(-8+48*cos(a),48*sin(a),185+14*(j%2==0))
        blade(gold,(-8+30*cos(a),30*sin(a),142),q,14,4,6,normal=(cos(a),sin(a),0))
        dot(cream,q,5)
    jewel((37,0,160),13,mint)
    face((23,0,99),34,bronze,1)
    jewel((41,0,49),9,sky)

def bloodroot(ancient):
    heart=V((-7,0,114 if ancient else 108))
    stalk('749440',[(0,0,15),(5,-8,49),(-9,2,79),heart],8,5)
    # A lobed clasping leaf, folded around one side of the stem.
    base=V((12,0,33))
    for j in range(7):
        a=-2.12+j*.305
        v=ray(a)
        tip=base+v*(69-abs(j-3)*6)+sunward*5
        blade('378578' if j%2 else '277367',base,tip,18,6,5,.14)
        stalk('93c576',[base+sunward*5,(base+tip)*.5+sunward*11,tip],2,.6)
    for s in (-1,1):
        # Segmented red rhizomes and fresh drops of sap.
        path=[(1,0,34),(21,18*s,39),(35,31*s,33),(39,44*s,24),(36,56*s,27)]
        stalk('992636',path,15,5)
        stalk('e44127',[(x+6,y,z+5) for x,y,z in path],6,2)
        for j in range(2):
            x,y,z=path[j+1]
            stalk('b93328',[(x,y,z),(x+13,y+6*s,z-6),(x+15,y-3*s,10)],5,1)
        if ancient:
            stalk(wine,[(21,s*23,34),(20,s*58,42),(8,s*78,76),(-4,s*74,101)],9,2)
            for j in range(3):
                q=(17-j*9,s*(59+j*8),55+j*22)
                blade(red,(20,s*39,39),q,10,6,curl=11*s)
                jewel(q,6+j,'ff4021')
        for x,y,z in [(41,55*s,21),(49,28*s,15)]:
            oval(red,(x,y,z),(6,5,8))
            dot(peach,(x+4,y-2,z+5),2.2)
    for i in range(10 if ancient else 8):
        v=ray(tau*(i+.12)/(10 if ancient else 8))
        q=heart+v*(39 if ancient else 34)+sunward*(3 if i%2 else -2)
        oval(white if i%2 else 'ffe6d2',q,(16,12,37 if ancient else 32),v.to_track_quat('Z','Y'),n=14)
        stalk(rose if ancient else 'ffd391',[heart+sunward*12,q+sunward*16,q+v*17+sunward*11],3,1)
    dot(honey,heart+sunward*11,19)
    for i in range(15):
        v=ray(i*tau/15)
        q=heart+sunward*(26+4*(i%2))+v*(18+i%3*2)
        rod(orange,heart+sunward*13+v*6,q,2)
        oval(yellow if i%2 else gold,q,(4,4,6))
    dot(lime,heart+sunward*30,9)
    dot(cream,heart+sunward*38,4)

def legend(k,level):
    p=V((-10,0,107))
    if k=='h02U':return
    if k=='h05E':
        for i in range(22):
            a=tau*i/22
            v=ray(a)
            tip=p+v*(82+10*(i%3))+sunward*6
            stalk(orange,[p+v*36,p+v*72+ray(a+.9)*8,tip],3,1)
            oval(yellow,tip,(4,4,8),v.to_track_quat('Z','Y'))
            if i%2:blade(red,p,tip,11,7,curl=16)
    if k=='h05B':
        # Pinwheel petals, orbiting stars and comet tails.
        for j in range(8):
            a=j*tau/8
            q=p+ray(a)*92
            blade(rose if j%2 else pink,p,q,19,3,4,curl=24)
            star=q+ray(a+.55)*10+sunward*11
            jewel(star,8,gold)
            stalk(cream,[star,p+ray(a+.32)*88,p+ray(a+.61)*72],2.7,.4)
    if k in ('h058','h057','h05F'):
        n={'h058':15,'h057':11,'h05F':9}[k]
        for i in range(n):
            a=i*tau/n
            if k=='h05F':
                v=ray((i-4)*.39)
                q=p+v*93
                blade(rose,p-V((0,0,40)),q,17,5,5,.11)
                blade(pink,p+v*36,q+sunward*3,10,4)
                oval(cream,q,(4,4,10),v.to_track_quat('Z','Y'))
            elif k=='h058':
                blade(c,p,p+ray(a)*86,14,-7,5,.14,curl=19)
                blade(h,p,p+ray(a+.14)*72+sunward*11,10,6,curl=11)
            else:
                blade('57af8e',p,p+ray(a)*91,24,1,4,.14)
                blade(white,p,p+ray(a)*79+sunward*9,13,7)
                dot(sky,p+ray(a)*91,5)
    for s in (-1,1):
        if k=='h04Y':
            for j in range(4):
                q=(-12,s*(118-10*j),175-33*j)
                blade(ink,(-8,s*20,76),q,22,2,6,.22,curl=-15*s)
                stalk(purple,[(0,s*15,85),(-8,s*72,167),q],6,2)
                jewel(q,7,lilac)
            stalk(lilac,[(29,s*25,88),(26,s*50,38),(32,s*85,27),(37,s*92,48)],3,.6)
        elif k=='h02L':
            for j in range(4):
                q=(4+j*6,s*(67-j*3),117-20*j)
                blade(mint if j%2 else sky,q,(q[0]+8,s*83,q[2]-35),12,4,curl=-8*s)
            stalk(jade,[(-5,0,152),(-2,s*48,157),(4,s*67,117),(22,s*58,57)],5,2)
        elif k=='h02P':
            for j in range(4):
                q=(-11,s*(42+7*j),117+j*21)
                rod(jade,(0,s*26,54),q,3)
                cluster(q,30-j*5,pink if j>1 else c,cream)
        elif k=='h02O':
            for j in range(3):
                q=(-22,s*(87-j*12),104+29*j)
                blade('a7d6c6',(0,0,41),q,17,6,4,.29,curl=s*12)
                stalk(white,[(0,0,41),(0,s*54,85),q],2,1)
        elif k=='h02W':
            q=(16,s*64,69)
            stalk(jade,[(0,0,19),(9,s*45,36),q],6,3)
            oval(honey,q,(16,19,14))
            for i in range(6):dot(cream,V(q)+sunward*11+ray(i*tau/6)*10,4)
            blade(lime,(0,0,34),(-9,s*83,76),20,3)
        elif k=='h05C':
            for i in range(2):
                q=(-15,s*(65+18*i),184-48*i)
                stalk(ice,[(0,0,18),(-17,s*36,47),(-26,s*(47+22*i),q[2]-5),q],6,4)
                bell(q,white,sky,.82,(.56,s*.47,-1))
                jewel((3,q[1]+s*17,q[2]-50),6,sky)
        elif k in ('h055','h05G','h05A','h054','h051'):
            q=(-9,63*s,63)
            stalk(jade,[(0,0,23),q,(-17,82*s,110),(-15,69*s,151),(-13,51*s,157)],5,1)
            for j in range(4):
                stem=(-10,s*(64+13*sin(j)),66+26*j)
                if k=='h051':bell(stem,cream,yellow,.66,(.5,s*.8,-.9))
                elif k=='h05G':
                    fan(stem,22,pink,white)
                    dot(cream,stem,8)
                elif k=='h054':blade(blue,stem,(-26,s*95,96+28*j),14,4)
                else:
                    petals(stem,4 if k=='h055' else 5,21,10,purple if k=='h055' else white)
                    dot(gold if k=='h055' else rose,V(stem)+sunward*5,6)
        elif k=='h04S':
            for j in range(3):
                base=(6,s*22,56)
                tip=(22,s*(84-j*12),22+j*7)
                blade(leaf if j%2 else lime,base,tip,13,28,4,.14,curl=j*14)
                stalk(orange,[(0,0,40),(-9,s*(44+11*j),84+j*10)],5)
                oval(honey,(-9,s*(44+11*j),84+j*10),(8,8,16))
        elif k=='h04W':
            for j in range(3):
                q=(-3,s*(82-16*j),68+43*j)
                stalk(leather,[(0,0,28+j*41),(-5,q[1],q[2]-15),q],10,3)
                piece(pine,q,[(0,24),(16,18),(40,2)],10,rough=.16)
                piece(ice,V(q)+V((0,0,14)),[(0,19),(27,2)],10,rough=.20)
        elif k=='h04Z':
            for j in range(4):
                q=(7,s*(57+15*sin(j)),83+j*17)
                blade(leather,(0,0,39),q,8,3)
                oval(orange,q,(10,12,9))
        elif level>=6 and k in ('h059','h04V','h04A','h04T','h04X','h052','h056','hatw','h050'):
            # Different bract shapes for traps, spikes and trailing blossoms.
            if k in ('hatw','h050'):
                curl((0,s*38,55),[(12,s*23,20),(3,s*16,29),(7,-s*14,17),(3,-s*11,-12)],leaf,5)
                petals((22,s*52,108),5,18,8,white,curl=7)
            else:
                for j in range(3):
                    tip=(-11,s*(82-10*j),59+j*(31 if k=='h04T' else 18))
                    blade(leaf if j%2 else jade,(0,0,26),tip,15,6,4,.21,curl=11*s)
                    if k in ('h04V','h059'):dot(c,tip,6)

