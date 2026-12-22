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

