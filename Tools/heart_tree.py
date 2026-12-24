"""The Heart Tree. The playable entrance is on the west side of the root garden."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=out.parent/'HeartTree'
out.mkdir(exist_ok=True)
random.seed(95)
# Keep the shipped palette and a single draw call.
palette.extend('683226 904627 34734b 89bf51 a75b31 793824 814225 8e4d2b cf8f38 ffca52 fff0b0 15544b 329369 87c74d a3d858 5eb764 388461 ffb1ac ffcf53 63ac53 6a3216 ffcc50 e72c54 ffb89b'.split())
rng=random.uniform
lamps=[]
gold='ffcc50';honey='cf8f38';ivory='fff0b0';pink='ffb1ac';deep='15544b'
bark=['683226','814225','904627','a75b31','904627','793824']
def poly(c,indices):
 faces.append(indices);inks.append(palette.index(c))
def pt(p):
 verts.append(Vector(p)*.01)
 return len(verts)-1
# Continuous tapered, twisting grain on the roots and limbs.
def bough(path,n=10,colors=bark):
 v=[Vector(p[:3]) for p in path]
 u=Vector((0,1,0))
 for j,(p,t) in enumerate(zip(v,path)):
  d=(v[min(j+1,len(v)-1)]-v[max(0,j-1)]).normalized()
  if abs(d.dot(u))>.97:u=Vector((1,0,0))
  w=d.cross(u).normalized();u=w.cross(d).normalized()
  start=len(verts)
  for k in range(n):
   a=tau*k/n+.13*j
   pt(p+t[3]*(1+.06*cos(3*a))*(u*cos(a)+w*sin(a)))
  for k in range(n):
   i=start+k;h=start+(k+1)%n
   if j:poly(colors[k%len(colors)],(i-n,h-n,h,i))
 poly(colors[0],tuple(range(start,start+n)))
def leaf(p,d,width,c,lit):
 p=Vector(p); d=Vector(d); side=Vector((-d.y,d.x,0)).normalized()*width
 mid=p+d*.46
 base=pt(p);l=pt(mid+side);tip=pt(p+d);r=pt(mid-side);ridge=pt(mid+Vector((0,0,width*.56)))
 for i,j in [(base,r),(r,tip),(tip,l),(l,base)]:poly(c if l in [i,j] else lit,(i,j,ridge))
 poly(c,(base,l,tip,r))
def bud(p,r,c):
 piece(c,p,[(-.85*r,.39*r),(-.22*r,r),(.50*r,.78*r),(.85*r,.29*r)],7,rough=.06)
def flower(p,r):
 for k in range(5):
  a=tau*k/5+.18
  d=Vector((cos(a),sin(a),.32))
  piece(pink if k%2 else 'ffb89b',Vector(p)+d*r*.52,[(-.19,.38),(0,.57),(.26,.38)],6,(r,r*.76,r),(.0,-.32,a))
 bud(Vector(p)+Vector((0,0,.29*r)),.39*r,'ffcf53')
# Deep moss & golden stone steps, broken at the incoming cobbles.
for j in range(27):
 a=(j-13)*.218
 cs=cos(a);sn=sin(a)
 r=255+16*cos(4*a)
 p=Vector((r*cs,r*sn,5))
 piece('683226',p,[(-12,38),(8,37),(14,28)],7,(.9,1.12,1),(0,0,a))
 piece(deep if j%4 else '34734b',p,[(9,35),(18,35),(26,24)],7,(.92,1.14,1),(0,0,a),.07)
 for k in [-1,1]:
  leaf(p+Vector((0,0,22)),(27*cs-k*sn*18,27*sn+k*cs*18,rng(16,43)),12,'329369','89bf51')
 if j%3==0:flower(p+Vector((0,0,31)),15)
for j in range(10):
 a=(j-4.5)*.58
 def root(r,z,b,t):return (r*cos(a+b),r*sin(a+b),z,t)
 bough([root(26,157,.58,55),root(57,95,.29,51),root(98,53,.04,42),
        root(153,25,-.05,33),root(212,21,.06,18),root(269,16,-.04,5)])
 bough([root(99,52,.04,22),root(155,18,.19,20),root(231,9,.33,4)],7)
 for k in range(3):
  r=169+27*k; p=Vector(root(r,21,.27,0)[:3])
  leaf(p,(39*cos(a+k),39*sin(a+k),42-k*6),19,'388461','87c74d')
# High trunk splits and curls around a suspended jewel.
bough([(0,0,-6,114),(8,-7,70,94),(23,-6,143,72),(31,6,209,68),(25,16,280,85),(8,20,362,67),(0,8,428,29)],16)
for side in [-1,1]:
 bough([(23,0,121,55),(55*side,6,172,54),(123*side,17,209,43),
       (172*side,23,276,32),(161*side,16,333,23),(119*side,24,394,9)])
 bough([(10,0,151,47),(63*side,-50,183,32),(91*side,-80,235,22),(150*side,-73,267,8)])
 bough([(26*side,-52,118,13),(57*side,-78,173,11),(102*side,-104,205,9),(141*side,-83,263,5)],7,[honey,gold])
 for k in range(2):
  p=Vector((side*(175+k*42),-21+k*28,272+k*28))
  end=p-Vector((0,0,137+42*k))
  lamps.append(tuple(end))
  rod(honey,p,end,2.6,n=6)
  piece(honey,end,[(-31,2),(-12,17),(9,16),(23,3)],6)
  piece(ivory,end,[(-19,8),(-8,20),(6,19),(14,9)],6)
  bud(end-Vector((0,0,35)),6,gold)
# Two guardian roots form a threshold on either side of the road.
for s in [-1,1]:
 p=(-234,s*89,0)
 piece('683226',p,[(0,30),(16,35),(23,22),(73,17),(89,26)],8)
 lamps.append((*p[:2],117))
 ring(gold,75,26,9,p[:2],8)
 piece(gold,(*p[:2],86),[(0,6),(31,22),(67,1)],7)
 piece(ivory,(*p[:2],86),[(9,14),(31,24),(53,10)],7)
# Scalloped, tiered boughs. Each leafy pad has a cool underside and a sunlit rim.
def crown(x,y,z,r,level):
 tones=[('15544b','388461','329369'),('15544b','329369','5eb764'),('388461','63ac53','87c74d')][level]
 for k in range(7):
  a=tau*k/7+.22
  h=r*rng(.38,.56)
  p=Vector((x+.60*r*cos(a),y+.51*r*sin(a),z+rng(-.16,.08)*r))
  piece(tones[0],p,[(-.92,.32),(-.54,.92),(.06,1.),(.24,.65)],8,(h,h*.94,h),rough=.1)
  piece(tones[1 if k%3 else 2],p,[(-.18,.90),(.16,1.04),(.57,.79),(.82,.33)],8,(h,h*.96,h),rough=.12)
  for q in [-.44,.39]:
   leaf(p+Vector((0,0,h*.67)),(h*.89*cos(a+q),h*.89*sin(a+q),h*.15),h*.34,tones[2],'a3d858' if level==2 else '87c74d')
  if k in [1,4]:flower(p+Vector((0,0,h*.8)),h*.38)
 oval(tones[2],(x,y,z+r*.13),(r*.74,r*.67,r*.51),n=9,rough=.11)
for p in [(-139,50,252,95,0),(144,47,243,121,0),(24,116,296,97,0),
          (-170,30,332,101,1),(173,10,327,111,1),(62,67,357,113,1),
          (-109,80,389,94,2),(117,66,402,85,2),(5,61,432,95,2)]:
 crown(*p)
# Wind-shaped crown above the heart. A twisting spire rises between two tiers.
bough([(9,18,319,66),(-18,38,413,51),(-31,38,478,37),(11,35,532,28),(18,27,586,9)],12)
for s in [-1,1]:
 bough([(0,45,415,36),(80*s,42,452,25),(114*s,64,516 if s>0 else 501,11)])
crown(-84,37,473,87,0)
crown(82,50,482,88,1)
crown(-18,24,557,103,2)
for k in range(5):
 a=tau*k/5
 leaf((-12,18,585),(71*cos(a),62*sin(a),68+24*sin(2*a)),27,'89bf51','a3d858')
bud((-12,12,642),23,gold)
bud((-12,12,661),13,ivory)
# A living curtain climbing two sides of the tree, with gaps for the jewel.
def vine(points):
 bough([(*p,5.5-j*.22) for j,p in enumerate(points)],6,['15544b','388461','63ac53'])
 for j,p in enumerate(points[1:]):
  s=(-1)**j
  leaf(p,(s*rng(15,27),-9,-rng(16,34)),12,'89bf51','a3d858')
  if j%4==1:flower(Vector(p)+Vector((0,-9,0)),10)
for j,(x,y,z,length) in enumerate([(-218,-31,352,143),(-163,-66,336,93),(138,-69,334,145),(220,-52,351,109),
    (-84,-32,492,83),(67,-30,512,93)]):
 vine([(x+12*sin(.76*k+j),y-5*k,z-k*length/7) for k in range(8)])
for s in [-1,1]:
 vine([(s*(29+68*cos(k*.38)), -74-20*sin(k*.54), 193-12*k) for k in range(14)])
# The younger trees grow in clumps with different crowns and blooms.
def sapling(x,y,h,r,tone):
 lean=r*rng(-.36,.36)
 bough([(x,y,0,21),(x,y,37,13),(x+lean,y,h,9)],7)
 for j in [-1,1]:
  bough([(x,y,h*.35,10),(x+j*r*.5,y,h*.64,7),(x+j*r*.55,y,h,4)],6)
 for i in range(3):
  a=i*2.095
  leaf((x,y,22),(48*cos(a),47*sin(a),13),17,'388461','87c74d')
 colors=[('15544b','388461','5eb764'),('34734b','63ac53','a3d858'),('814225','e72c54','ffb1ac'),('388461','89bf51','ffcf53')][tone]
 for j,(dx,dy,dz,scale) in enumerate([(-.36,0,-.08,.65),(.39,.17,.1,.70),(.02,-.22,.51,.75)]):
  p=Vector((x+lean+dx*r,y+dy*r,h+dz*r))
  q=r*scale
  piece(colors[0],p,[(-.92,.4),(-.45,.85),(.04,1),(.41,.72)],8,(q,q,q),rough=.12)
  piece(colors[1],p,[(-.17,.98),(.39,.92),(.85,.48),(.94,.13)],8,(q,q,q),rough=.12)
  bud(p+Vector((0,0,q*.7)),q*.48,colors[2])
  if j==2 and tone in (1,2):flower(p+Vector((6,-q*.51,q*.81)),15)
for p in [(-237,204,98,45,1),(-233,143,69,43,0),(-166,213,74,43,2),
          (207,173,150,69,1),(249,83,112,47,0),(230,-17,103,56,2),
          (229,-131,134,56,1),(164,-202,86,53,0),(96,-228,70,41,3),
          (-224,-172,96,50,2),(-163,-216,73,44,1),(-97,-226,58,32,0)]:
 sapling(*p)
# Hanging lights and strands of leaves arch over the gate.
for s in [-1,1]:
 p=Vector((s*146,-143,326))
 bough([(s*105,-77,289,14),(*p,8)],7)
 end=p-Vector((0,0,119 if s>0 else 145))
 lamps.append(tuple(end))
 rod(honey,p,end,2.7,n=6)
 piece(honey,end,[(-38,4),(-21,21),(15,21),(33,4)],7)
 piece(ivory,end,[(-23,12),(-6,23),(12,22),(19,13)],8)
 ring(gold,end.z-18,21,6,end.xy)
 bud(end-Vector((0,0,41)),7,gold)
# A gilt sunburst cradles the heart, facing the player above the western entrance.
center=Vector((-6,-54,572));up=Vector((0,.777,.629));normal=Vector((0,-.629,.777))
right=Vector((1,0,0))
def plane(x,y,z):return center+right*x+up*y+normal*z
# Twin gilded stems curl around the heart and meet in the crown.
for s in (-1,1):
 for width,c in [(16,[deep,'34734b','388461']), (6,[gold,honey,ivory])]:
  path=[(*plane(s*x,y,h+(18 if width==6 else 0)),width*t) for x,y,h,t in
        [(0,-153,-29,1.0),(64,-107,6,1.18),(119,-41,13,1.1),(138,24,8,.85),(125,68,6,.49),(102,80,0,.1)]]
  bough(path,8,c)
 for j in range(4):
  x,y=[(43,-109),(94,-65),(129,-16),(135,31)][j]
  leaf(plane(s*x,y,10),(s*(59-j*6),-17+j*14,10+j*6),22,'63ac53','a3d858')
 # Slender lantern chains hang from the upper canopy and outside branches.
 for x,y,z,h in [(112,-108,440,73),(235,-41,336,87),(55,-139,308,101)]:
  lamp=Vector((s*x,y,z-h+(12 if s>0 else 0)))
  lamps.append(tuple(lamp))
  rod(honey,(s*x,y,z+30),lamp,2.1,1.8,6)
  piece(honey,lamp,[(-29,2),(-13,18),(14,20),(27,2)],7)
  piece(ivory,lamp,[(-15,13),(-5,21),(11,18)],7)
  bud(lamp-Vector((0,0,28)),6,gold)
def heart(c,r,h):
 n=40
 for size,lift in [(1,0),(.87,12),(.42,26)]:
  start=len(verts)
  for j in range(n):
   a=-tau*j/n
   pt(plane(size*r*sin(a)**3,size*r*(13*cos(a)-5*cos(2*a)-2*cos(3*a)-cos(4*a)+2)/16,h+lift))
  if lift:
   for j in range(n):
    x=start+j;y=start+(j+1)%n
    poly(c,(x-n,y-n,y,x))
 poly(c,tuple(range(start,start+n)))
heart('6a3216',128,0);heart(gold,118,14);heart('e72c54',96,31)
oval(ivory,plane(-46,37,58),(17,10,6),(.68,-.21,.43),8)
bud(plane(-64,14,55),7,'ffb89b')
# Spawn yaw +90 puts the lane entrance on the left in Classic.
# World-space lantern centres in units of the tree's maximum horizontal span.
span=100*max(max(p[i] for p in verts)-min(p[i] for p in verts) for i in [0,1])
anchors=tools.parent/'Source'/'SeedsAndSpores'/'Private'/'SeedSporeHeartLights.inl'
anchors.write_text('// Generated by Tools/heart_tree.py. Coordinates are fractions of the canopy span.\n'+
 ''.join('    FVector(%.6f, %.6f, %.6f),\n'%(x/span,-y/span,z/span) for x,y,z in lamps),newline="\n")
for p in verts:p.x,p.y=-p.y,p.x
print('Heart Tree',len(verts),'verts',len(faces),'faces',len(palette),'tones')
ids=inks.copy()
save('SM_HeartTree')
ob=bpy.context.view_layer.objects.active
for c in palette:
 m=bpy.data.materials.new(c);m.diffuse_color=tuple((v/255)**2.2 for v in bytes.fromhex(c))+(1,);ob.data.materials.append(m)
for f,i in zip(ob.data.polygons,ids):f.material_index=i
# One instanced companion mesh. Pearl body, two gold eyes and a swept bud tail.
bud((0,0,0),12,ivory)
piece('a3d858',(0,0,0),[(4,11),(15,7),(28,1)],7,rot=(0,-.54,0))
for s in [-1,1]:
 oval('ffca52',(6,s*6,4),(4,3,3),n=6)
 oval(deep,(8,s*5,5),(2,2,3),n=6)
 leaf((0,s*7,2),(-13,s*14,10),6,'89bf51',ivory)
bud((-14,0,17),5,ivory)
bud((-21,0,24),2.8,'ffcf53')
ids=inks.copy()
save('SM_GroveWisp')
wisp=bpy.context.view_layer.objects.active
for m in ob.data.materials:wisp.data.materials.append(m)
for f,i in zip(wisp.data.polygons,ids):f.material_index=i
wisp.location=(3.3,0,2.4)
(out/'palette.txt').write_text('\n'.join(palette))
bpy.context.preferences.filepaths.file_preview_type='NONE'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'HeartTree.blend'))
