"""Dormant and active seed shells. The entire character is the seed."""
import bisect
from mathutils import Matrix
# Vertical sections of eight propagules. The last columns are lateral offset and depth.
shells={
'Emerald':('be682f','39c47d',[(0,4),(10,24),(22,34),(42,37),(68,35),(79,27),(86,5)],0,.9),
'Topaz':('262039','ffbc32',[(0,6),(7,21),(20,31),(39,36),(58,32),(82,20),(110,3)],-14,.68),
'Ruby':('bd1e36','ff6930',[(0,10),(7,30),(21,40),(43,44),(61,40),(76,29),(85,8)],10,.79),
'Sapphire':('3440af','75d6ff',[(0,8),(9,27),(24,39),(44,41),(62,34),(76,23),(90,12),(112,2)],18,.82),
'Diamond':('ded8ba','abebff',[(0,5),(13,20),(34,31),(55,32),(72,23),(86,9)],-4,.87),
'Amethyst':('6f35a3','e59fff',[(0,6),(6,23),(20,37),(36,42),(52,40),(66,34),(79,21),(84,4)],6,.96),
'Opal':('e79570','ffe6a4',[(0,4),(13,22),(36,39),(54,43),(72,37),(90,20),(98,4)],-14,.76),
'Aquamarine':('118887','7cfff4',[(0,9),(6,26),(16,36),(33,42),(49,40),(66,29),(75,6)],0,.85)}
def seed_character(k,t,sleep):
    start=len(verts)
    shell,magic,profile,lean,depth=shells[k]
    if k=='Emerald' and t>=3:shell=['ac5a2b','99522b','85472a'][t-3]
    trim=rim[t]
    metal=gold if t>=4 else trim
    top=profile[-1][0]
    def offset(z):return lean*(max(0,z)/top)**2
    def radius(z):
        z=max(0,min(z,top))
        for (a,r),(b,s) in zip(profile,profile[1:]):
            if z<=b:return r+(s-r)*(z-a)/(b-a)
        return profile[-1][1]
    def surface(y,z,pad=0):
        return (depth*math.sqrt(max(0,radius(z)**2-(y-offset(z))**2))+pad,y,z)
    def point(a,z,pad=0):
        return ((radius(z)+pad)*depth*cos(a),offset(z)+(radius(z)+pad)*sin(a),z)
    def shell_line(col,a,low,high,w,sweep=0):
        stalk(col,[point(a+sweep*(i/10-.5),low+(high-low)*i/10,.55) for i in range(11)],w,.6*w)
    def disc(col,y,z,w,h,pad=0,thick=2,tilt=0):
        oval(col,surface(y,z,pad),(thick,w,h),(tilt,-.08,.012*(y-offset(z))),n=12)
    def line(col,points,w,pad=2):
        stalk(col,[surface(y,z,pad) for y,z in points],w,w)
    piece(shell,(0,0,0),profile,24,(depth,1,1))
    for j in range(start,len(verts)):
        v=verts[j];v.y+=offset(v.z*100)*.01
    # Family specific seed coats. No foliage or stalks.
    if k=='Emerald':
        for i in range(13):
            a=tau*i/13
            shell_line('86421e',a,5,22 if cos(a)>.5 else 68,1)
        cup='60341f' if t<3 else '225e43'
        piece(cup,(0,0,61),[(0,34),(4,41),(12,41),(21,35),(28,24),(31,11)],18,(.96,1,1))
        for j in range(2+t//2):
            n=14-j
            for i in range(n):
                a=tau*(i+.5*j)/n
                r=[38,34,27,17][j]
                color=['944621','a55b2b','c87c30','d48c42'][j] if t<3 else ['23834e','48ab57','72c85b','9bd84f'][j]
                oval(color,(.94*r*cos(a),r*sin(a),68+j*7),(6,9,7),(0,-.19*j,a),n=8)
        ring(metal if t>=2 else leather,62,42,4,n=18)
        stalk(bronze,[(0,0,89),(-3,-1,100),(-6,-10,106)],5,3)
        if t>=2:jewel((39,0,71),5+t,magic)
        if t>=4:
            for s in [-1,1]:
                stalk(gold,[(1,s*27,82),(0,s*40,95),(-4,s*45,110)],5,.7)
                jewel((0,s*40,96),6,magic)
        if t==5:jewel((1,-3,111),13,magic)
    elif k=='Topaz':
        for i in range(14):
            a=i*tau/14
            if cos(a)>.55:
                shell_line(cream,a,3,21,2)
                shell_line(cream,a,60,107,2.4)
            else:shell_line(cream if i%2 else 'ad8762',a,3,107,2.6)
        for s in [-1,1]:
            shell_line(honey,s*.92,8,107,3)
            if t>=2:shell_line(gold,s*1.34,6,108,3+t*.45)
        if t>=3:
            for j in range(t-1):
                z=70+10*j
                disc(honey,offset(z),z,4,6,1)
        if t>=4:
            arc((-12,-4,64),50,0,.27,pi-.27,honey,2,9)
            if t==5:
                for i in range(7):
                    a=pi*(i+1)/8
                    rod(orange,(-12,-4+50*cos(a),64+50*sin(a)),(-12,-4+67*cos(a),64+67*sin(a)),5,1)
    elif k=='Ruby':
        # Kidney shaped poppy seed, with red lacquered pits and a dark hilum.
        for j in range(start,len(verts)):
            v=verts[j]
            if v.y<-.13:v.y+=.15*math.exp(-((v.z-.48)/.21)**2)
        oval(mulberry,(0,-29,46),(20,9,21),(.06,0,.23))
        for i in range(24):
            a=tau*i/24
            for z in [13,23,60,69,77]:
                if z>70 and i%2:continue
                if sin(a)<-.55 and z<65:continue
                q=point(a+.1*(z%2),z)
                dot('79172c',q,3.7)
                dot('f63c37',V(q)+V((1.6*cos(a),1.6*sin(a),1.5)),2.45)
        for s in [-1,1]:
            if t>=1:line(orange,[(s*4,68),(s*15,62),(s*22,63)],1.65,4)
            if t>=3:
                for j in range(t-2):
                    q=(-2,s*(39+3*j),50+10*j)
                    point_end=(-6,s*(47-j*6),72+12*j)
                    stalk(red,[(0,0,36),q,point_end],8,.8)
                    dot(orange,point_end,3)
        if t>=4:jewel((6,6,86),11 if t==4 else 15,orange)
    elif k=='Sapphire':
        for s in [-1,1]:
            for i in range(4):
                shell_line(['6883ef','273189',sky,'476ada'][i],s*(.88+.43*i),4,110,2.7,s*.31)
            if t>=1:shell_line(sky,s*.44,62,110,1.8,.45*s)
        dot(sky,(0,lean,109),5)
        if t>=2:
            for j in range(t-1):dot(ice,point(-1.05+j*.36,65+6*j,2),3.7)
        if t>=4:
            for s in [-1,1]:
                arc((-4,0,47),49,0,s*.52+pi/2,s*1.64+pi/2,sky,2)
                jewel((0,s*47,41),8,sky)
            if t==5:
                jewel((1,lean,116),12,sky)
                curl((0,lean,108),[(0,-10,14),(0,-25,2),(0,-18,-12),(0,6,-15),(0,11,6)],sky,4)
    elif k=='Diamond':
        for i in range(12):
            a=tau*i/12;shell_line(white,a,3,19 if cos(a)>.45 else 77,2.8)
        # Pappus tuft with fine silver bristles, no petals.
        for j in range(13):
            a=j*tau/13
            tip=(-13+13*cos(a),-5+(24+t*3)*sin(a),94+13*cos(2*a)+2*t)
            rod(cream,(-4,-2,68),tip,1.35,.68)
            oval(white,tip,(6,5,11),(-.53*sin(a),-.21,0),n=8)
        for s in [-1,1]:
            for j in range(1+t//2):
                q=(0,s*(34+4*j),71+j*9)
                oval('b3dfe4' if j%2 else white,q,(8,7,19),(-s*.48,0,0))
            if t>=3:jewel((2,s*34,47),7,sky)
            if t>=4:
                for j in range(t-2):
                    rod(ice,(-4,s*21,46),(-8,s*(59-j*6),66+14*j),6,1)
        if t==5:jewel((7,-3,107),11,sky)
    elif k=='Amethyst':
        # Purple spiny spore with a contrasting germ pore.
        for j,z in enumerate([12,24,39,54,67,77]):
            for i in range(11):
                a=(i+j*.5)*tau/11
                if cos(a)>.52 and 18<z<66:continue
                q=point(a,z)
                dot(dusk,q,6.1)
                tip=V(q)+V((cos(a),sin(a),(z-41)/34))*(5+t*1.45)
                rod(lilac,q,tip,4.5,2);dot('da98ff',tip,3)
        oval(dusk,(0,6,80),(19,21,8))
        oval(lilac,(3,6,84),(15,15,7))
        if t>=2:dot(ice,(6,6,89),5+t)
        if t>=3:
            arc((-6,0,46),57,.15,-.44,pi+.44,lilac,2,7)
            for s in [-1,1]:jewel((0,s*53,23),8,ice)
        if t==5:
            arc((-12,0,55),61,.23,.18,pi-.18,gold,2,5)
            jewel((0,0,114),10,lilac)
    elif k=='Aquamarine':
        # Cluster of water fern spore cases with bright bubble rims.
        for i in range(9):
            a=tau*i/9
            q=V((-9,37*cos(a),38+34*sin(a)))
            size=12+3*sin(a*3)+t*.57
            dot(teal,q,size);dot(mint,q+V((3,0,3)),size*.89)
            dot(ice,q+V((size*.91,-2,size*.53)),size*.28)
        for s in [-1,1]:
            if t>=2:dot(ice,(3,s*28,76),5+t)
            if t>=3:
                for j in range(t-1):
                    q=(3,s*(53-j*6),55+j*14)
                    dot(sky,q,7-j*.6);dot(ice,V(q)+V((4,0,3)),3)
        if t>=4:
            dot(teal,(-2,0,87),12);dot(ice,(3,0,91),8)
        if t==5:
            jewel((0,0,105),12,sky)
            for s in [-1,1]:curl((-4,0,10),[(0,s*43,3),(0,s*17,18),(0,-s*7,12)],sky,4)
    elif k=='Opal':
        for i in range(16):
            a=tau*i/16
            if cos(a)>.64:
                shell_line(cream,a,2,21,2.5)
                shell_line(cream,a,64,95,2.5)
            else:shell_line(cream if i%2 else 'be634d',a,2,97,3.5,.28)
        # Pearl hilum, satin ridges and a trailing chain of satellite spores.
        for j in range(3+t):
            a=2.32*j
            q=(-7,35*cos(a),53+39*sin(a))
            dot(cream,q,10);dot(white,V(q)+V((5,0,4)),6)
        if t>=2:
            for s in [-1,1]:
                for i in range(t+1):dot(white,(8,s*(40+6*sin(i)),52-i*8),4.9)
        if t>=4:
            arc((-10,-6,60),49,.2,-.3,pi+.25,gold,2,9)
            dot('ffd7e9',(-6,-12,105),10)
        if t==5:
            for s in [-1,1]:
                for i in range(3):dot(white,(-6,-12+s*19,100-14*i),7)
            dot(white,(-4,-12,110),11)
    # The face follows the shell's curvature, with no separate head or neck.
    z0={'Emerald':42,'Topaz':42,'Ruby':42,'Sapphire':44,'Diamond':42,'Amethyst':44,'Opal':45,'Aquamarine':35}[k]
    if sleep:
        for s in [-1,1]:
            line(ink,[(7*s,z0+4),(13*s,z0+1),(21*s,z0+4)],2.3)
            disc(blush,19*s,z0-4,4,2)
        line(ink,[(-4,z0-5),(0,z0-7),(4,z0-5)],1.6)
    elif k=='Amethyst':
        disc(dusk,1,z0,25,23,-1,8)
        disc(cream,1,z0,21,19,4,7)
        disc(purple,4,z0,14,17,9,4)
        disc(ink,6,z0,8,13,12,3)
        disc(white,3,z0+6,4,4,15,2)
        disc(dusk,1,z0+18,24,5,6,4,-.12)
        line(cream,[(-6,19),(1,17),(8,20)],1.6)
    else:
        for s in [-1,1]:
            y=14*s
            if k in ('Ruby','Emerald'):
                disc(ink,y,z0+2,13,10,1,4,s*.18)
                disc(yellow if k=='Ruby' else white,y,z0+2,10,7,4,3,s*.28)
                disc(ink,y-s*2,z0+2,3.7,6,7,2)
                disc(lime if k=='Emerald' else ink,y,z0+10,14,4,5,3,s*.31)
                if k=='Emerald':
                    disc(tan,s*11,z0-10,15,6,5,6,-s*.25)
                    disc(bronze,0,z0-4,7,6,7,5)
            elif k=='Opal':
                disc(bronze,y,z0+3,14,14,2,5)
                disc(cream,y,z0+3,11,11,6,3)
                disc(ink,y,z0+3,4,6,9)
                disc(white,y-3,z0+8,2,2,11)
            elif k=='Aquamarine':
                a=20*s
                dot(mint,surface(a,z0+13,-2),17)
                disc(cream,a,z0+13,12,12,10,7)
                disc(ink,a-s*1.5,z0+13,7,9,15,4)
                disc(white,a-2,z0+16,2.8,3,18)
            elif k=='Topaz':
                line(white,[(s*6,z0),(s*14,z0+8),(s*21,z0+1)],2.65)
                for j in range(3):dot(honey,surface((17+j*3)*s,z0-5+3*(j%2)),1.6)
            else:
                line(ink,[(s*6,z0+5),(s*12,z0+1),(s*17,z0+1),(s*22,z0+6)],2.25)
                disc(blush,s*20,z0-6,4,2.5,1)
                if k=='Sapphire':disc(ice,s*20,z0-10,2,4,2)
                else:disc(white,s*6,z0-5,9,5,2,4)
        if k in ('Aquamarine','Topaz','Ruby'):
            disc(ink,0,z0-10,13,9,1,4)
            disc(berry,0,z0-14,8,4,5,2)
            if k=='Ruby':disc(cream,3,z0-5,3,4,5)
        if k=='Diamond':disc(wine,0,z0-2,4,3,6)
        if k=='Sapphire':disc(ink,1,z0-10,5,8,2)
        if k=='Opal':disc(rose,0,z0-10,4,2,1)
    # Rotate only the shell towards the player. Keep the stone socket flat.
    R=Euler((.06 if k!='Opal' else -.09,-.64,.08)).to_matrix()
    shift=V((0,0,.44))
    for j in range(start,len(verts)):verts[j]=R@(verts[j]-shift)+shift
    dz=(.085 if sleep else .155)-min(q.z for q in verts[start:])
    for j in range(start,len(verts)):verts[j].z+=dz
    rad=30 if sleep else 37-t
    ring('433137',0,rad,8,n=12)
    ring(trim,5,rad+1,5,n=12)
    ring('21403e',9,rad-2,6,n=12)
    if not sleep:
        for i in range(t+1):
            a=(i-t*.5)*.36
            dot(trim,(rad*cos(a),rad*sin(a),12),4)
        if t>=3:
            for s in [-1,1]:
                jewel((7,s*rad,17),4+t*.65,magic)

# Each family keeps its seed coat, colours and eye motif through six ages.
mouths={}
def growing_seed(k,t):
    shell,light,_,_,_=shells[k]
    shadow={'Emerald':'60341f','Ruby':'79172c','Topaz':'262039','Sapphire':'273189','Opal':'be634d','Aquamarine':teal,'Diamond':'b3dfe4','Amethyst':dusk}[k]
    start=len(verts)
    # round infant, teardrop juvenile, armoured adolescent, elongated elder
    w,h=[(29,55),(34,78),(39,88),(43,93),(48,107),(45,126)][t]
    if k in ('Topaz','Sapphire'):h*=1.21;w*=.85
    if k in ('Ruby','Aquamarine','Amethyst'):h*=.88;w*=1.08
    depth=w*(.78 if k in ('Topaz','Opal') else .91)
    curve=[[(0,.12),(.13,.68),(.4,1),(.65,.94),(.89,.55),(1,.09)],
           [(0,.18),(.12,.7),(.32,1),(.55,.96),(.78,.61),(1,.06)],
           [(0,.08),(.15,.62),(.45,1),(.8,.96),(1,.18)],
           [(0,.05),(.24,.88),(.5,1),(.67,.97),(.86,.52),(1,.11)],
           [(0,.16),(.18,.63),(.43,1),(.64,1),(.84,.84),(1,.12)],
           [(0,.05),(.25,.83),(.43,1),(.62,.91),(.77,.55),(1,.04)]][t]
    lean={'Opal':-1,'Sapphire':1,'Topaz':-.65,'Ruby':.45}.get(k,0)
    def center(z):return lean*w*.57*max(0,(z/h-.45)*2)**2
    def rad(z):
        for (a,r),(b,q) in zip(curve,curve[1:]):
            if z<=h*b:return w*(r+(q-r)*(z/h-a)/(b-a))
        return 0
    def coat(a,z,d=0):
        r=rad(z)
        return ((r*depth/w+d)*cos(a),center(z)+(r+d)*sin(a),z)
    piece(shell,(0,0,0),[(h*a,w*r) for a,r in curve],22,(depth/w,1,1))
    for v in verts[start:]:v.y+=.01*center(v.z*100)
    def seam(a,lo,hi,col,r=1.6,sweep=0):
        stalk(col,[coat(a+i*sweep/10,h*(lo+(hi-lo)*i/10),.25) for i in range(11)],r,.65*r)
    def fan(c,b,e,r,s):
        blade(c,b,e,r,4,3,normal=(1,0,0),curl=s*r*.36)
    def pearl(p,r,col):
        dot(shadow,p,r);dot(col,V(p)+V((.2*r,0,.2*r)),r*.87)
        dot(white,V(p)+V((r*.84,-r*.19,r*.46)),r*.23)
    old=t==5
    for s in [-1,1]:
        seam(s*1.12,.06,.96,light,1.3,s*.28)
    if k=='Emerald':
        # Acorn helmet. On older oaks the cap splits into two gnarled branches.
        r=w*(.76 if t==1 else 1.04)
        cap=h*.68
        piece('60341f' if t<3 else '225e43',(0,0,cap),[(0,r*.94),(5,r*1.04),(13,r),(h*.28,r*.51),(h*.32,4)],16)
        rod(bronze,(0,0,h*.94),(0,-7,h+10),5,3)
        for j in range(t//2+1):
            for i in range(13):
                a=tau*(i+j*.5)/13
                oval(['a55b2b','944621','c87c30'][j] if t<3 else ['23834e','48ab57','9bd84f'][j],((r-j*4)*cos(a),(r-j*4)*sin(a),cap+6+j*7),(5,10,7),(0,0,a))
        if t>=3:
            ring(gold,cap,r+2,5)
            jewel((r+3,0,cap+6),9,light)
        if t>=4:
            for s in [-1,1]:
                b=(-5,s*30,cap+7)
                pts=[b,(-9,s*59,cap+29),(-7,s*56,h+23)]
                if old:pts.extend([(-4,s*39,h+39),(1,s*32,h+53)])
                stalk(bronze,pts,12,2)
                stalk(gold,[(-2,s*56,cap+26),(1,s*74,h+6),(0,s*71,h+19)],6,1)
                fan(light,pts[1],(-8,s*86,h-12),10,s)
                if old:
                    jewel(pts[-1],9,light)
                    for j in range(3):fan('9bd84f',(-8,s*49,h+12),(-12,s*(72-j*17),h+41-j*5),8,s)
    elif k=='Topaz':
        for a in [-1.55,-.82,-.26,.26,.82,1.55]:
            seam(a,.64,.99,cream,2.3);seam(a,.02,.16,cream)
        if t>=3:
            n=[0,0,0,7,12,18][t]
            for j in range(n):
                a=tau*j/n if old else pi*j/(n-1)
                r=75+(j%2)*14
                fan(honey if j%2 else orange,(-16,26*cos(a),h*.52+28*sin(a)),(-21,r*cos(a),h*.52+r*sin(a)),9,1)
                if old:dot(cream,(-20,r*cos(a),h*.52+r*sin(a)),3)
            if t>=4:
                arc((-12,0,h*.52),63,0,0,tau,gold,3)
                jewel((26,0,h*.74),11,honey)
    elif k=='Ruby':
        for j in range(13):
            for a in [.21,.72,.82]:
                if a>.7 or j%2:dot(shadow,coat(j*tau/13,a*h,1),2+t*.36)
        if t>=3:
            for s in [-1,1]:
                for j in range(t-1):
                    b=(-5,s*24,h*.28)
                    q=(-6,s*(47+10*j),h*(1.27-.19*j))
                    fan(red if j%2 else orange,b,q,14,s)
                    fan(honey,(3,s*37,h*.42),(1,s*(47+10*j),q[2]-10),6,s)
            if t>=4:
                for j in range(3 if not old else 7):
                    a=j*2.4
                    fan(red if j%2 else orange,(0,0,h*.7),(7,40*sin(a),h+30+20*cos(a)),13,1)
                jewel((31,0,h*.8),15,orange)
    elif k=='Sapphire':
        for s in [-1,1]:
            seam(s*.66,.58,.99,sky,2.5,s*.7)
            if t>=3:
                for j in range(t-2):
                    fan(ice if j%2 else sky,(-9,s*22,24),(-14,s*(57+11*j),h*(.81-.19*j)),12,s)
                if t>=4:
                    stalk(sky,[(-9,s*23,30),(-11,s*66,h*.46),(-5,s*62,h*.81),(1,s*42,h*.9)],5,1)
                    pearl((5,s*48,h*.83),9,ice)
        if t>=4:
            stalk(blue,[(0,center(h),h-4),(0,11,h+20),(1,-14,h+23),(1,-23,h+8)],9,3)
            pearl((1,-23,h+5),10,sky)
            if old:
                for j in range(5):jewel((-6,-50+j*25,h+36-abs(j-2)*14),11,ice)
    elif k=='Diamond':
        for i in range(9):
            a=tau*i/9
            seam(a,.06,.17,white,2)
            if t>=1:
                tip=(-8+10*cos(a),sin(a)*(18+t*3),h+8+12*cos(2*a))
                rod(ivory,(0,0,h*.71),tip,1.8,1)
                oval(white,tip,(5,6,10),(-.48*sin(a),0,0))
        if t>=3:
            for s in [-1,1]:
                for j in range(t):
                    p=(-7,s*24,h*.32);q=(-9,s*(42+9*j),h*(1.3-.18*j))
                    fan(ice if j%2 else white,p,q,11,s)
                    rod(sky,p,q,1.7,.5)
                if old:
                    for j in range(3):jewel((0,s*(48+j*16),h*.52-j*15),9,sky)
            if t>=4:
                arc((-18,0,h*.88),53,0,.04,pi-.04,gold,3)
                jewel((0,0,h+42),13,sky)
    elif k=='Amethyst':
        if t>=1:
            for i in range(9):
                a=i*tau/9
                dot(lilac,coat(a,h*.71,1),5)
        if t>=3:
            for j in range(6 if not old else 10):
                a=tau*j/(6 if not old else 10)
                r=54 if t==3 else 72
                q=(-11,r*cos(a),h*.57+r*sin(a))
                rod(dusk,(-16,0,h*.57),q,13,2)
                pearl(q,9,light)
            if t>=4:
                arc((-21,0,h*.57),67,0,0,tau,lilac,3)
                if old:
                    for s in [-1,1]:
                        stalk(dusk,[(0,s*24,h*.8),(0,s*29,h+21),(6,s*12,h+47)],10,1)
                    jewel((0,0,h+29),14,light)
    elif k=='Aquamarine':
        for j in range([2,4,5,8,12,15][t]):
            a=tau*j/[2,4,5,8,12,15][t]
            pearl((-12,w*cos(a),h*.53+w*sin(a)),8+1.6*t+3*cos(a*3),mint)
        if t>=3:
            for s in [-1,1]:
                fan(light,(-4,s*21,17),(-5,s*69,h*.62),14,s)
                if t>=4:
                    pts=[(-7,s*15,h*.6),(-8,s*68,h*.76),(0,s*72,h*1.11),(0,s*49,h*1.28),(0,s*34,h*1.13)]
                    stalk(teal,pts,12,2);pearl(pts[-1],12,ice)
                    if old:
                        pearl((0,s*83,h*.74),11,sky)
                        pearl((0,s*61,h*1.52),8,ice)
            if old:pearl((0,0,h+32),22,light)
    else:
        # Oyster spore: pleated peach shell, pearl earrings and a folding fan.
        for a in [-1.4,-.85,-.4,.4,.85,1.4]:seam(a,.61,.99,cream,2)
        if t>=3:
            n=2*t+1
            for i in range(n):
                a=pi*(i+.5)/n
                q=(-12,78*cos(a),h*.54+(64+t*5)*sin(a))
                fan(peach if i%2 else cream,(-14,0,h*.46),q,14,1)
                if t>=4:pearl(q,8 if i!=t else 15,ivory)
            if old:
                for s in [-1,1]:
                    for i in range(7):pearl((3,s*(48+17*sin(pi*i/6)),h*.6-i*11),6,white)
    # Uncommon has a single curled husk. Rare splits into two species-specific crests.
    if t==1:
        b=(-6,center(h*.83),h*.81)
        fan(light,b,(-7,center(h)+23,h+17),8,1)
        rod(jade,b,(-8,center(h)+22,h+17),1.8,.5)
    if t==2:
        for s in (-1,1):
            b=(-6,s*w*.54,h*.56)
            q=(-6,s*(w+16),h*.98)
            if k=='Emerald':
                stalk(bronze,[b,(-4,s*40,75),q],5,2)
                fan(lime,(-4,s*34,72),(-5,s*51,103),12,s)
            elif k=='Aquamarine':
                pearl(q,13,light);pearl((-6,s*37,h+7),8,sky)
            elif k=='Ruby':
                fan(orange,b,q,12,s);fan(honey,b,(-9,s*30,h+18),7,s)
            elif k=='Opal':
                for i in range(3):pearl((-5,s*(46-9*i),h*.73+i*14),7,ivory)
            elif k=='Diamond':
                for j in range(3):fan(white if j!=1 else sky,b,(-6,s*(34+10*j),h+12-13*j),8,s)
            elif k=='Sapphire':
                fan(sky,b,(-5,s*54,h*.74),11,s);jewel(q,8,ice)
            elif k=='Topaz':
                for j in range(3):fan(honey if j%2 else orange,b,(-7,s*(25+13*j),h+11-17*j),10,s)
            else:
                stalk(dusk,[b,q],6,1);jewel(q,10,lilac)
        jewel((depth*.76,center(h*.73),h*.76),7,gold)
    # Expressive eyes sit on the curved coat. Young eyes are near the chin.
    z=h*[.47,.48,.49,.49,.5,.5][t]
    mouth_z=z-([10,12,17,18,19,20][t] if k!='Amethyst' else .50*w+.055*h)
    mouth_z=max(h*.15,mouth_z)
    def eye(col,y,zz,r,ry,pad=0,tilt=0):
        x=depth/w*math.sqrt(max(0,rad(zz)**2-(y-center(zz))**2))
        oval(col,(x+pad,y,zz),(3.8,r,ry),(tilt,0,.43*y/w),n=14)
    if k=='Amethyst':
        z+=.065*h
        eye(dusk,0,z,w*.65,w*.48,1)
        eye(white,0,z,w*.55,w*.41,4)
        eye(light,0,z,w*.39,w*.37,7)
        eye(ink,0,z,w*(.31 if t<3 else .13),w*.33,10)
        eye(white,-5,z+6,3,3,13)
        eye(ink,0,mouth_z,3+t*.6,2+t*.32,2)
    else:
        for s in (-1,1):
            y=w*.43*s
            if t<2:
                eye(ink,y,z,5+t,6+t,1)
                eye(white,y-1.5,z+2,2,2,4)
                eye(blush,y*1.42,z-7,4,2,1)
            elif k=='Topaz' or k=='Diamond' and t==3:
                stalk(ink if k!='Topaz' else cream,[(depth*.75,y*1.55,z),(depth,y,z+7),(depth,y*.49,z)],2.8,2.3)
            else:
                angle=s*(.32 if k in ('Emerald','Ruby','Sapphire') else -.14)
                if k in ('Opal','Aquamarine'):eye(bronze if k=='Opal' else mint,y,z,13,12,1)
                eye(ink,y,z,11,9,3,angle)
                eye(ivory,y,z,9.6,7,5,angle)
                eye(shadow,y-s*2,z,5,6,8)
                eye(white,y-3,z+3,2.6,2.6,11)
                if t>=4:eye(gold if old else shadow,y,z+10,16,4,7,angle)
            if k=='Emerald' and t>=3:
                eye(tan,s*15,z-13,13,4,3,s*.24)
                if old:
                    for j in range(3):fan(cream,(depth-3,s*(3+7*j),z-14),(depth-9,s*(8+9*j),-7+j*9),8,s)
        if k=='Emerald' and t>=3:
            eye(ink,0,mouth_z,5,3,7)
        else:
            if k in ('Ruby','Aquamarine','Topaz') and t>=2:
                eye(ink,0,mouth_z,8,5,2);eye(rose,0,mouth_z-2,4,2,5)
            else:
                eye(ink,0,mouth_z,3 if t<2 else 5,2.4,2)
    R=Euler((.08 if t<2 else 0,-.64,.08)).to_matrix()
    shift=V((0,0,.44))
    for j in range(start,len(verts)):verts[j]=R@(verts[j]-shift)+shift
    dz=.12-min(q.z for q in verts[start:])
    for j in range(start,len(verts)):verts[j].z+=dz
    lip=R@(V((rad(mouth_z)*depth/w+6,0,mouth_z))*.01-shift)+shift
    lip.z+=dz
    mouths[key]=lip*100
    r=[29,31,34,38,43,46][t]
    ring('433137',0,r,7,n=12)
    ring(rim[t],4,r+1,5,n=12)
    ring('21403e',8,r-2,5,n=12)
    if old:ring(gold,1,r+2,3,n=12)

