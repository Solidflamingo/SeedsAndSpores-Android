"""A 60 fps sprite sheet of vines tearing out and then burrowing into soil."""
from pathlib import Path
exec(Path(__file__).with_name('grove_motion.py').read_text().split('for i in range(256):')[0])
for key,rgba in [('bark',(.28,.085,.014,1)),('loam',(.12,.043,.014,1)),('root',(.7,.34,.085,1))]:
 m=bpy.data.materials.new(key);m.use_nodes=True
 m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=rgba
 mats.append(m)
for i in range(64):
 center=Vector((2*(i%8)-7,7-2*(i//8),0))
 u=(i%32)/31; up=i<32
 h=sin(pi*u)**.66
 for j in range(9):
  angle=tau*j/9+.1
  reach=(.59+.11*sin(j*3))*(.27+.73*(u if up else (1-(1-u)**4)))
  base=(.42*u if up else .31*(1-u))
  if i%32 in (0,31):continue
  rings=[]
  for k in range(17):
   t=k/16
   q=reach*t
   r=(.046+.007*cos(j))*(1-t*.81)*h
   x=.082*sin(7*t+u*6+j)*h
   rings.append((q,r,r,.022+x*.4,x))
  pos=(.11*cos(angle),.10*sin(angle)+base,.012*j)
  shape(pos,(0,0,angle-pi/2),rings,8,[16,18,18,3,3,3,3,4,3,4,4,3,4,4,4,13])
  for k in [7,12,16]:
   q,_,_,z,x=rings[k]
   xx=pos[0]+q*cos(angle)+x*sin(angle)
   yy=pos[1]+q*sin(angle)-x*cos(angle)
   petal((xx,yy,.15),angle-pi/2+(-1 if k%2 else 1)*.91,.19*h,.068*h,[3,4,13],.25,.16,True)
 for j in range(22):
  t=u-.03*(j%4)
  if 0<t<1:
   x=(-1)**j*(.1+(.49+.21*sin(j*23)**2)*t)
   y=(.13+.26*sin(5*j)**2)*sin(pi*t)+.15*cos(j*47)*t
   bead(x,y,.18,(.054+.025*cos(j*5))*sin(t*pi)**.65,16+j%2)
scene.render.resolution_x=scene.render.resolution_y=1536
render('T_RootMotion',8)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'RootMotion.blend'))
