"""The Heart Tree. Curving roots and twin flowering boughs cradle a faceted heart."""
from pathlib import Path
tools=Path(__file__).parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=out.parent/'HeartTree'
out.mkdir(exist_ok=True)
random.seed(95)
piece('683226',(0,0,0),[(-8,111),(26,104),(78,73),(157,54),(230,72),(290,41)],16,rough=.09)
for j in range(11):
 a=tau*j/11
 p=[(r*cos(a+b),r*sin(a+b),z) for r,b,z in [(200,.26,3),(136,.12,13),(83,0,37),(54,-.14,103),(50,-.32,171),(66,-.65,224)]]
 for i in range(5):
  rod(['904627','a75b31','793824'][j%3],p[i],p[i+1],[5,20,32,24,17][i],[21,33,25,18,14][i])
 oval('34734b',p[1],(43,25,18),(0,0,a),rough=.13)
 for b in [-.5,.5]:oval('89bf51',(p[1][0],p[1][1],36),(34,13,7),(0,-.4,a+b))
for side in [-1,1]:
 pts=[(0,0,113),(82*side,0,185),(149*side,0,249),(159*side,18,309),(100*side,66,373)]
 for j in range(4):
  rod('814225',pts[j],pts[j+1],53-j*9,45-j*9)
  oval('8e4d2b',pts[j+1],(45-j*9,)*3)
 for j in range(3):
  x=side*(146+25*j);y=-50+27*j
  rod('cf8f38',(x,y,321),(x,y,187+j*25),2)
  oval('ffca52',(x,y,184+j*25),(12,12,21))
  ring('fff0b0',182+j*25,13,6,(x,y))
# Layered heart-shaped canopy, leaving the heartstone exposed.
for j in range(29):
 a=tau*j/29
 x=197*sin(a)**3
 y=10*(12*cos(a)-4*cos(2*a)-2*cos(3*a))+44
 z=310+.48*y+random.uniform(-19,19)
 r=random.uniform(61,85)
 oval('15544b',(x,y,z-27),(r,r*.82,r*.78),n=9,rough=.13)
 oval(['329369','388461','63ac53'][j%3],(x,y,z+9),(r,r*.88,r*.81),n=11,rough=.095)
 for k in range(4):
  u=a+1.57*k
  q=(x+cos(u)*r*.47,y+sin(u)*r*.47,z+r*.65)
  oval(['87c74d','a3d858','5eb764'][k%3],q,(32,23,14),(.16,.24,u),8,.13)
 if j%2:
  for k in range(5):
   u=tau*k/5
   oval('ffb1ac',(x+13*cos(u),y+13*sin(u),z+r*.9),(15,10,7),(0,0,u),7)
  oval('ffcf53',(x,y,z+r*.95),(10,10,9))
# Closed faceted gem and gold bezel oriented to the playing camera.
center=Vector((0,-67,405));up=Vector((0,.78,.626));normal=Vector((0,-.626,.78))
def heart(c,r,h):
 base=len(verts);n=40
 if c not in palette:palette.append(c)
 for size,lift in [(1,0),(.87,12),(.42,26)]:
  for j in range(n):
   a=-tau*j/n
   p=center+normal*(h+lift)+size*r*(Vector((sin(a)**3,0,0))+up*((13*cos(a)-5*cos(2*a)-2*cos(3*a)-cos(4*a)+2)/16))
   verts.append(p*.01)
 for j in range(n):
  for k in range(2):
   x=base+k*n+j;y=base+k*n+(j+1)%n
   faces.append((x,y,y+n,x+n));inks.append(palette.index(c))
 faces.append(tuple(range(base+2*n,base+3*n)));inks.append(palette.index(c))
 faces.append(tuple(reversed(range(base,base+n))));inks.append(palette.index(c))
heart('6a3216',125,0);heart('ffcc50',116,14);heart('e72c54',95,31)
oval('ffb89b',center+normal*55+up*38+Vector((-42,0,0)),(17,12,8),(.68,0,.4))
ids=inks.copy()
save('SM_HeartTree')
ob=bpy.context.view_layer.objects.active
for c in palette:
 m=bpy.data.materials.new(c);m.diffuse_color=tuple((v/255)**2.2 for v in bytes.fromhex(c))+(1,);ob.data.materials.append(m)
for f,i in zip(ob.data.polygons,ids):f.material_index=i
(out/'palette.txt').write_text('\n'.join(palette))
bpy.context.preferences.filepaths.file_preview_type='NONE'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'HeartTree.blend'))
