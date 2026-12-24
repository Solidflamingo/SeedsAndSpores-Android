"""Low fungal fruiting bodies with individual growth habits, no upright blocking stems."""
def colony(k):
    def p(a,r,z):return V((r*cos(a),r*sin(a),z))
    def disk(q,r,col,top):
        piece(col,q,[(0,r*.7),(5,r),(9,r*.85),(11,r*.44)],12,rough=.075)
        oval(top,V(q)+V((0,0,11)),(.42*r,.42*r,3),n=8)
    def tuft(q,n,r,col):
        for i in range(n):
            a=i*tau/n
            blade(col,q,q+p(a,r,12),r*.29,4,3,normal=(0,0,1))
    if k=='n000':
        for j in range(7):
            a=j*tau/7
            q=p(a,26,18)
            rod(orange,(0,0,11),q,6,4)
            for s in (-1,0,1):
                tip=p(a+.28*s,41-4*abs(s),31-6*abs(s))
                rod(red,q,tip,4,3);dot(yellow,tip,4)
    elif k=='n003':
        for i in range(44):
            q=p(i*2.4,6.1*math.sqrt(i),21+9*cos(i*.06))
            oval(cream if i%3 else white,q,(6,6,12),(.2,.31,i))
    elif k=='n00C':
        for j in range(7):
            a=j*tau/7
            stalk(red,[p(a,18,11),p(a,39,20),p(a+.48,33,32),p(a+.91,39,20)],5,5)
        disk((0,0,10),15,wine,orange)
    elif k in ['n00A','n008']:
        for j in range(5 if k=='n00A' else 3):
            q=p(j*2.4,6+7*j,16)
            if k=='n00A':
                oval(ivory,q,(17,17,14),rough=.12)
                dot(bronze,q+V((0,0,13)),4)
            else:
                disk(q,24,'8fc329',lime)
                for i in range(4):dot(white,q+p(i*pi*.5,13,9),3)
    elif k=='n002':
        for j in range(8):
            a=j*tau/8
            stalk(lilac,[p(a,0,15),p(a,44,16),p(a+pi/4,44,16)],2,1)
            rod(white,p(a,28,17),p(a+pi/4,28,17),1.5)
        disk((0,0,15),22,purple,lilac)
    elif k in ('n004','n005'):
        for j in range(6):
            q=p(j*2.4,31-4*j,13+j*2)
            for m,c in enumerate(([ivory,orange,leather,honey,bronze] if k=='n004' else [teal,mint,ice,white])):
                oval(c,q+V((0,0,2*m)),(25-4*m,19-3*m,3),(0,.1,j*2.4))
    elif k in ('n00E','n001'):
        for j in range(4):
            q=p(j*2.4,10+6*j,11)
            piece(tangerine if k=='n001' else honey,q,[(0,7),(12,14),(18,19),(18,14),(11,9)],12,rough=.12)
            oval(wine if k=='n001' else orange,q+V((0,0,13)),(13,13,3))
    elif k=='n009':
        tuft(V((0,0,10)),8,49,peach)
        oval(cream,(0,0,21),(21,21,16));dot(leather,(0,0,35),5)
    else:
        for j in range(29):
            q=p(j*2.4,7*math.sqrt(j),13)
            rod(blue,q,q+V((5,1,15+8*cos(j))),7,2,n=6)
            dot(ice,q+V((5,1,15+8*cos(j))),3)
