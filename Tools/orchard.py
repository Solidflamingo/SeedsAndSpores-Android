"""Hand shaped grove props using the same small palette as the gardener."""
from pathlib import Path
tools=Path(__file__).parent
exec((tools/'hedge_variants.py').read_text().split('for index,accent')[0])
verts.clear();faces.clear();inks.clear()
random.seed(231)
def finish(name,x,y):
 assert palette==(out/'palette.txt').read_text().split()
 save('SM_'+name)
 bpy.data.objects['SM_'+name].location=(x,y,0)
def pip(p,r,col,s=1):
 piece(col,p,[(-r*.84,r*.54),(0,r),(r*.89,r*.57)],7,s=(1,1,s),rough=.055)
def blade(p,a,r,w,col,h):
 st=len(verts)
 for x,y,z in [(0,0,0),(.48,-1,.38),(.72,-.72,.64),(1,0,.97),(.72,.72,.64),(.48,1,.38),(.51,0,.76)]:
  verts.append((Vector(p)+Vector((x*r*cos(a)-y*w*sin(a),x*r*sin(a)+y*w*cos(a),z*h)))*.01)
 for j in range(6):
  faces.append((st+j,st+(j+1)%6,st+6));inks.append(palette.index(col if j<3 else {leaf:'385824',lime:'6b9732','6b9732':leaf}.get(col,col)))
def leaves(p,size,n=9):
 for j in range(n):
  blade(p,2.4*j,size*random.uniform(.54,1),size*.21,[leaf,lime,'6b9732'][j%3],size*random.uniform(.22,.7))
def flower(x,y,z,r,col,petals=6):
 for j in range(petals):
  a=tau*j/petals
  piece(col,(x+cos(a)*r*.56,y+sin(a)*r*.56,z),[(-.16,.55),(0,1),(.23,.62)],5,(r*.62,r*.4,r),(0,-.32,a))
 pip((x,y,z+r*.24),.39*r,'ffcf69' if col!=cream else gold)
def daisies(x,y,z,R,col):
 for j in range(3):
  a=j*2.4
  flower(x+R*cos(a)*1.25,y+R*sin(a)*1.25,z+(j%2)*R*.56,R*(1-j*.12),col,5)
for i,color in enumerate([cream,'ebabff','91ccff']):
 for j in range(5):
  x=random.uniform(-37,37); y=random.uniform(-24,24)
  leaves((x,y,1),random.uniform(11,25),5)
  if j<2:flower(x,y,9,6+i,color,5)
 finish('Meadow'+str(i),i*1.3,-3)
# Hollyhocks and potted geraniums.
for i,(cx,cy,r) in enumerate([(0,14,43),(49,-23,28),(-42,-23,25)]):
 piece('d97847',(cx,cy,0),[(0,r*.64),(r*1.14,r)],12)
 ring(leather,1.04*r,r*1.12,.27*r,(cx,cy))
 ring('e29855',1.13*r,r*1.13,.16*r,(cx,cy))
 ring(dark,1.24*r,r*.91,.065*r,(cx,cy))
 leaves((cx,cy,r*1.33),r*1.27)
 for j in range(5):
  x,y=cx+cos(j*2.4)*r*.7,cy+sin(j*2.4)*r*.7
  z=r*(2.8-.22*j)
  rod(leaf,(cx,cy,r*1.28),(x,y,z),r*.065,n=5)
  flower(x,y,z,r*.39,['ebabff',cream,'ed3024'][i])
finish('GeraniumPots',0,0)
# Carved wooden bee house with a pitched teal roof, front hole and landing shelf.
for x in [-29,29]:
 for y in [-20,20]: rod(leather,(x,y,0),(x,y,36),5)
def plank(p,s,c=leather,a=0):
 piece(c,p,[(-1,1),(1,1)],4,(s[0]*1.414,s[1]*1.414,s[2]),(0,a,pi/4) if not a else (Euler((0,a,0)).to_matrix()@Euler((0,0,pi/4)).to_matrix()).to_euler())
for j in range(4):
 plank((0,0,35+j*16),(43,34,7.6),straw if j%2 else 'ffcf69')
for k in [-1,1]:
 plank((k*26,0,112),(32,45,6),teal,k*.50)
 for j in range(4): plank((k*(9+11*j),0,124-j*6),(7,47,3),'19c1b3' if j%2==0 else teal,k*.50)
for y in [-35,35]:
 oval(dark,(0,y,62),(13,3,14))
 plank((0,y*1.16,46),(20,12,3))
for x in [-53,49]:
 leaves((x,0,0),49);daisies(x,2,32,13,cream)
finish('Apiary',2,0)
# Mossy stone bird bath with a single water lily.
piece('716c53',(0,0,0),[(0,42),(11,45),(18,25),(54,19),(64,38),(80,72)],13)
ring('b4a78b',78,75,14)
ring(teal,91,66,2)
ring('19c1b3',93,62,1)
for x,y in [(21,6),(-38,4),(-17,-26)]:
 piece('407437',(x,y,94),[(0,15),(2,17)],8)
flower(18,6,99,23,'ebabff',8)
flower(18,6,106,14,cream,6)
for j in range(6):leaves((39*cos(j),39*sin(j),1),37,6)
finish('BirdBath',4,0)
for i in range(2):
 for j in range(5):
  x,y=random.uniform(-62,62),random.uniform(-52,52)
  leaves((x,y,0),54,7)
  if i:
   rod(leaf,(x,y,0),(x,y,78+j*8),2,n=5)
   for k in range(5): pip((x+6*cos(k*2.4),y+6*sin(k*2.4),47+j*8+k*9),11-k*.94,['994ed4','ebabff','91ccff'][j%3],1.35)
  else:
   h=29+j*9
   rod(cream,(x,y,0),(x,y,h),9,6)
   piece('d97847' if j%2 else red,(x,y,h),[(-2,26),(7,24),(19,15),(22,6)],9,rough=.08)
   for k in range(4):pip((x+10*cos(k*pi/2),y+10*sin(k*pi/2),h+20),3.6,cream)
 finish(['Toadstools','Lavender'][i],6+i*2,0)
# Border of folded leaves and low daisies on top of mossy boulders.
for j in range(5):
 x,y=random.uniform(-41,41),random.uniform(-42,42)
 leaves((x,y,0),36,6)
 if j<2:daisies(x,y,21,10,'ffcf69' if j else cream)
finish('StonePosy',10,0)
# Additional crowns share the exact side wall of the five existing hedges.
for i in range(3):
 verts[:],faces[:],inks[:]=perimeter
 for j in range(4):
  for k in range(4):
   x,y=(j-1.5)*23,(k-1.5)*23
   z=42+5*sin(j+i)*cos(k)
   spray(x,y,z,18,12,['27472a',leaf,['6b9732',leaf,'6b9732'][i]])
 for j in range(5):
  x,y=31*cos(j*2.4),31*sin(j*2.4)
  leaves((x,y,51),17,5)
  if j%2==0:
   if i==0: flower(x,y,59,9,'ffcf69',5)
   if i==1: daisies(x,y,57,5,'ebabff')
   if i==2:
    for k in range(3): pip((x+6*cos(2*k),y+6*sin(2*k),59),4.8,'91ccff')
 leaves((0,0,51),31,9)
 finish('MazeHedge'+str(i+5),i*1.5,3)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'Orchard.blend'))
