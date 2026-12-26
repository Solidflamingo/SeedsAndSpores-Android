# Reuse the pot's UV palette. Keep the lip and the mended clay wall, but
# terminate the saucer at its foot and put a real table beneath it.
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=(root/'Tools/potting_bench.py').read_text().split("save('SM_Planter')")[0]
src=src.replace("zip(profile,profile[1:],cols)","zip(profile[:-3],profile[1:-2],cols)")
src=src[:src.index('# Worktop grain')]+'''for c in ['603a2a','aa7547','774935','976041','603b30']:
    if c not in palette:palette.append(c)
''' +src[src.index('# Slip relief'):]
# Drop earth below the lawn to remove coplanar patches in the distance.
src=src.replace('(-56,11),(-22,18),(0,39)','(-56,-9),(-22,-6),(0,39)').replace('(-335,-6),(-200,-4),(-120,-3)','(-335,-27),(-200,-24),(-120,-18)')
exec(src)
save('SM_DiningPot')
work=(root/'Tools/worktable.py').read_text()
exec(work[work.index('im=bpy'):work.index('# Woven gingham')])
# Rounded solid edges, shadowed apron, two fine inset lines and turned legs.
def rect(x,y,r,z):
    result=[]
    for k in range(4):
        for i in range(9):
            t=(k+i/8)*pi/2
            result.append(((x-r)*(1 if k in (0,3) else -1)+r*cos(t),(y-r)*(1 if k<2 else -1)+r*sin(t),z))
    return result
def ringtable(x,y,z,r,profile):
    for (d,h,_),(e,k,c) in zip(profile,profile[1:]):
        strip(rect(x+d,y+d,r+d,z+h),rect(x+e,y+e,r+e,z+k),c)
top=-1216
ringtable(5750,3980,top,220,[(0,0,''),(26,-6,'cb9057'),(51,-32,'a15e37'),(57,-57,'85412c'),(55,-125,'663527'),(52,-144,'c08954'),(47,-159,'8a4733'),(21,-181,'472322'),(-105,-182,'331f1c'),(-108,-425,'643928'),(-111,-446,'c18452'),(-144,-463,'563022')])
def cap(x,y,z,r,c):
    row=rect(x,y,r,z)
    off=len(verts)
    verts.extend(Vector(q)*.01 for q in row)
    face(tuple(range(off,off+len(row))),c)
cap(5750,3980,top,220,'82543e')
# Stoneware on a recessed grout bed, with a narrow bevel catching light.
cap(24000,24000,-5068,500,'664937')
for i in range(-19,20):
    for j in range(-15,16):
        start=len(verts)
        colour=['debe93','d4ad85','e7cda2','e5c097'][(i*3+j*5+i*j)%4] if (i+j)%2 else '729483'
        ringtable(321,321,-5050,16,[(0,0,''),(6,-6,'ad906d'),(6,-17,'947454')])
        cap(321,321,-5050,16,colour)
        for n in range(start,len(verts)):verts[n]+=Vector((i*6.60,j*6.60,0))
for k in range(-13,14):
    y=k*298
    limit=5580 if abs(k)==13 else 5745
    rod('603a2a',(-limit,y,top+1),(limit,y,top+1),5,n=6)
    rod('aa7547',(-limit,y+8,top+1),(limit,y+8,top+1),2.8,n=6)
    for side in [-1,1]:
        x=side*random.uniform(1300,3890)
        for j,c in enumerate(['774935','976041','603b30']):
            ellipse(x,y+75,top+2+j*2,105-35*j,23-7*j,c,14)
for x in (-5290,5290):
    for y in (-3520,3520):
        piece('81402d',(x,y,-5050),[(0,179),(59,192),(142,144),(297,115),(2410,190),(2580,220),(2680,173),(2810,212),(2980,268),(3150,225),(3290,243),(3710,228)],32)
        for h in [204,2530,3230]:rod('c18452',(x,y,-5050+h),(x,y,-5020+h),145 if h==204 else 232,n=32)
finish('DiningTable')
# Fabric runners wrap over the front and rear mouldings. Welt and fringe
# follow the same fold as the gingham rather than floating above the wood.
for number,(centre,width,colour) in enumerate([(-820,2470,['ba664c','d59467','f1c18b']),(3910,2340,['266961','418679','75af93'])]):
    def point(u,t):
        x=centre+width*(u-.5)
        # Start the bend beyond the flat top. The old 124 radius arc cut
        # through the first bevel between its samples on the outer lip.
        radius=84
        distance=max(0,abs(t)-3983)
        ang=min(pi/2,distance/radius)
        tail=max(0,distance-pi*radius/2)
        y=min(abs(t),3983)+radius*sin(ang)+tail*.075
        z=top+19-radius*(1-cos(ang))-tail
        fold=sin(u*38+.52*sin(u*11))*min(tail*.11,31)
        return (x,(1 if t>0 else -1)*(y+fold),z+sin(u*19+t*.005)*2+min(1,tail/450)*45*sin(u*7))
    cols=20 if not number else 12
    ts=list(range(-5325,5326,125))
    for i in range(cols):
        for j,(a,b) in enumerate(zip(ts,ts[1:])):
            knots=[a]+[v for v in range(a+5,b,5) if 3960<abs(v)<4170]+[b]
            for lo,hi in zip(knots,knots[1:]):
                k=len(verts)
                verts.extend(Vector(point(q/cols,t))*.01 for q,t in [(i,lo),(i+1,lo),(i+1,hi),(i,hi)])
                face((k,k+1,k+2,k+3),colour[i%2+j%2])
    for u in [0,.03,.97,1]:
        rope([point(u,t) for t in range(-5325,5326,15)],8,'ffe398')
    for side in [-1,1]:
        for j in range(cols*4+1):
            a=Vector(point(j/(cols*4),5325*side))
            rod('ffdda1',a,a+Vector((12*sin(j),side*18,-115-22*cos(j))),9,n=6)
finish('DroppedCloth')
