"""Hand-shaped combat miniatures. Each FBX pivots at the center of its animation."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=tools.parents[1]/'Exports'/'BotanicalFX'
out.mkdir(exist_ok=True)
def emit(name):
    save('SM_'+name)
    obj=bpy.data.objects['SM_'+name]
    obj.location=(len(bpy.data.objects)%6*.96, len(bpy.data.objects)//6*.96,0)
def p(a,r,z=0):return Vector((cos(a)*r,sin(a)*r,z))
def bead(col,q,r):oval(col,q,(r,r,r),n=7)
def blade(a,l,w,c,v,tilt=0,crinkle=False):
    start=len(verts)
    piece(c,(0,0,0),[(i,1) for i in range(8)],6)
    mid=[]
    for i in range(8):
        t=i/7;f=sin(t*pi)
        axis=p(a,l*t,tilt*t+6*f)+p(a+pi*.5,f*4)
        mid.append(axis+Vector((0,0,2)))
        for j in range(6):
            b=tau*j/6
            verts[start+6*i+j]=.01*(axis+p(a+pi/2,(.045+f**.63)*w*cos(b)*(1.25 if crinkle and i%2 else 1),2*sin(b)+2.5*cos(b)**2*f))
    for i in range(1,6):rod(v,mid[i],mid[i+1],1.25,.72,5)
def petals(count,r,w,col,alt,core):
    for j in range(count):
        a=tau*j/count
        oval(col if j%2 else alt,p(a,r*.59,1),(r*.5,w,4),(0,-.22,a),8)
    bead(core,(0,0,7),9)
    for i in range(5):bead(cream,p(tau*i/5,6,13),2)
def hoop(r,c,w,n=18):
    for i in range(n):rod(c,p(tau*i/n,r),p(tau*(i+1)/n,r),w,w,5)

ivory='fffce2'; citron='e6ff6e'; mint='66efa1'; coral='ff4931'; berry='b60936'
violet='9442df'; lilac='f18cff'; yellow='ffdb23';ice='bbffff';blue='328af4';aqua='13e5e9'
# Small, round acorn, scaled cap, glint, stem and paired leaves.
piece('bf5923',(0,0,0),[(-25,1),(-19,11),(-9,17),(8,18),(14,11)],12)
piece('6d3017',(0,0,0),[(6,18),(9,21),(15,18),(20,8)],12)
for j in range(9):
    a=tau*j/9
    oval(straw,p(a,18,12),(3,5,4),(0,0,a),7)
rod(leather,(0,0,16),(3,2,29),4,2)
oval('ffb953',(13,10,-4),(3,4,7),(0,.3,.7),7)
for a in [.5,3.4]:oval(lime,p(a,10,24),(13,6,3),(0,-.35,a),8)
emit('Acorn')
blade(.3,34,13,'67c338',citron,7,True);emit('Leaf')
for a in [0,2.094,4.188]:blade(a,31,9,'8ed6c1',ivory,5,True)
bead(ivory,(0,0,4),7);emit('Silver')
blade(0,35,10,'acede3',ivory,8,True);emit('Frond')
for name,col,alt in [('Poppy',berry,coral),('Bloom','f43386','ffb7da'),('Ember','fa520b',yellow)]:
    petals(5 if name!='Ember' else 8,25,11 if name!='Ember' else 6,col,alt,'392132' if name=='Poppy' else yellow)
    emit(name)
    oval(col,(0,0,1),(15,11,4),(0,-.27,0),8)
    for side in (-1,1):oval(alt,(7,side*5,4),(10,7,3),(side*.22,-.35,0),8)
    emit(name+'Petal')
petals(12,27,5,yellow,'ff9b14',leather);emit('Sun')
for name,col,hi in [('Dew',blue,aqua),('Pearl','f69c78',cream),('Puff','87ce28',citron),('Sap','c41b24','ff811b')]:
    piece(col,(0,0,0),[(-17,3),(-11,14),(0,17),(7,14),(22,1)],10)
    oval(hi,(0,0,4),(15,15,10),n=9)
    bead(ivory,(9,6,11),5);bead(ivory,(3,12,10),2)
    emit(name)
for a in range(8):
    angle=a*pi/4
    rod(cream,(0,0,0),p(angle,25,7),1.2,.6)
    oval(ivory,p(angle,18,9),(11,5,4),(0,-.25,angle),7)
bead(yellow,(0,0,1),8);emit('Fluff')
piece('6053cc',(0,0,0),[(-14,20),(-2,14),(12,12),(20,4)],10)
for i in range(6):bead('86cfff',p(i*pi/3,17,-14),6)
rod(gold,(0,0,-8),(0,0,-21),2);bead(yellow,(0,0,-22),5);emit('Chime')
for name,col,hi in [('Ring',lilac,cream),('Ripple',aqua,ivory),('Chorus','7487ff',ice),('Corona',yellow,ivory)]:
    hoop(25,col,2.8)
    for j in range(6):bead(hi,p(j*pi/3,25),3.5)
    emit(name)
piece(cream,(0,0,0),[(-16,6),(0,8),(5,2)],8)
piece(violet,(0,0,0),[(-2,20),(6,19),(15,12),(18,3)],10)
for j in range(6):bead(lilac,p(tau*j/6,14,10),4)
emit('Cap')
for name,col,hi in [('Root','ad1627','ff7332'),('Vine','289048','b5fa3a')]:
    # Local Z runs from zero to 50 to join adjacent branch segments.
    rod(col,(0,0,0),(0,0,50),6,5)
    rod(hi,(4,0,0),(4,0,50),2.3,1.6)
    bead(col,(0,0,1),6)
    rod(hi,(2,0,20),(9,12,37),4,.4)
    emit(name)
for s in [-1,1]:
    for j in range(3):blade(s*(1.05+j*.43),34-j*3,11,'4c185e',lilac,9 if j==0 else 1)
oval('30122d',(0,0,0),(14,10,10))
for j in [-1,1]:bead(yellow,(7,4*j,7),3)
emit('Wing')
for i in range(4):blade(pi*i*.5,23,6,lilac,ivory,3)
emit('Star')
(out/'palette.txt').write_text(' '.join(palette))
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'BotanicalFX.blend'),compress=True)

