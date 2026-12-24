from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_village.py').read_text().split("# The Keeper's cottage")[0])
# Two curved chestnut rails, a slatted top, climbing roses winding over the lattice.
def curve(i,y):
 a=pi*i/12
 return (155*cos(a),y,176+146*sin(a))
for y in [-60,60]:
 for side in [-1,1]:
  box((155*side,y,90),(12,12,93),leather)
  box((155*side,y,24),(19,19,24),stone)
  box((155*side,y,170),(17,17,13),tan)
  for j in range(7):
   blade((side*155,y,30+j*23),j*2.4,53,19,green if j%2 else leaf,39)
 for i in range(12):rod(tan,curve(i,y),curve(i+1,y),13,n=6)
for i in range(13):
 x,y,z=curve(i,0)
 box((x,0,z),(10,89,12),leather,(0,pi*i/12,0))
 for k in range(3):
  q=(x+random.uniform(-15,15),k*62-62,z+18)
  pip(q,random.uniform(33,47),[leaf,green,lime][(i+k)%3],.71)
  if (i+k)%3==0:flower(q[0],q[1],z+49,29,cream if i%2 else 'ed3024',6)
for s in [-1,1]:
 bed(161*s,-85,90,lilac)
finish('RoseArbor',0,0)
# Ground hugging banks with distinct colour families at game scale.
for i,tint in enumerate([cream,'91ccff',honey,lilac]):
 for j in range(6):
  x,y=j*24-60,random.uniform(-30,30)
  for k in range(4):blade((x,y,1),k*2.4+j,random.uniform(16,29),9,[leaf,green,lime][k%3],12)
  if j%2==0:flower(x,y,13,11+j,tint,5)
 finish('PetalBank'+str(i),i*2,-5)
# Tiny honeybee, dark head, bands, pale paired wings.
for i,c in enumerate([leather,honey,dark,honey,dark]):
 rod(c,(i*9-22,0,0),(i*9-12,0,0),[8,14,16,15,12][i],n=8)
for s in [-1,1]:
 pip((20,s*7,6),3,white)
 piece(white,(0,s*15,13),[(-3,0.55),(0,1),(3,.55)],7,(11,18,1),(s*.42,0,s*.4))
finish('HoneyScout',0,-8)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'RoseWalk.blend'))
