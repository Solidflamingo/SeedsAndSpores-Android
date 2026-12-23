"""Render time-sampled 3D botanical FX directly into two transparent sprite sheets."""
import bpy, math, random
from math import sin, cos, pi, tau
from pathlib import Path
from mathutils import Vector,Euler
bpy.ops.wm.read_factory_settings(use_empty=True)
out=Path(__file__).resolve().parents[2]/'Exports/Garden'
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.use_denoising=False
scene.cycles.max_bounces=1
scene.render.film_transparent=True
scene.render.resolution_x=scene.render.resolution_y=2048
scene.render.resolution_percentage=100
scene.render.image_settings.color_mode='RGBA'
scene.render.fps=60
scene.view_settings.view_transform='Standard'
bpy.ops.object.camera_add(location=(0,0,12))
cam=scene.camera=bpy.context.object
cam.data.type='ORTHO'
scene.world=bpy.data.worlds.new('Fill')
scene.world.color=(.46,.46,.52)
bpy.ops.object.light_add(type='SUN',rotation=(.48,-.5,.1))
bpy.context.object.data.energy=2.4
bpy.context.object.data.angle=.24
mats=[]
for col in ['ff9815','ffe35b','fffbd2','388e35','a5e64a','f6aeff','9548ed','f36cbe','ff3811','ffbb22','ffffff','52bbff','94f8ff','7add20','e7ff68','26ad71']:
 m=bpy.data.materials.new(col);m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF')
 rgb=tuple((int(col[j:j+2],16)/255)**2.2 for j in (0,2,4))+(1,)
 p.inputs['Base Color'].default_value=rgb
 p.inputs['Emission Color'].default_value=rgb
 p.inputs['Emission Strength'].default_value=.55 if len(mats) in (1,2,8,9,10,12,14) else .17
 p.inputs['Roughness'].default_value=.34
 mats.append(m)
v=[];f=[];c=[]
def shape(origin,axis,rings,sides,colors):
 base=len(v);rot=Euler(axis).to_matrix()
 for j,(y,r,h,z,dx) in enumerate(rings):
  for i in range(sides):
   a=tau*i/sides
   v.append(center+Vector(origin)+rot@Vector((dx+r*cos(a),y,z+h*sin(a))))
   if j:
    k=base+j*sides+i;l=base+j*sides+(i+1)%sides
    f.append((k-sides,k,l,l-sides));c.append(colors[min(j-1,len(colors)-1)])
def petal(pos,a,L,w,colors,fold=0,spin=0,leaf=False):
 rings=[(u*L,r*w,.19*w*r,L*(.17*sin(pi*u)+.09*u*u),0) for u,r in [(0,.02),(.28,.58),(.57,1),(.84,.5 if leaf else .91),(1,.01)]]
 shape(pos,(fold,spin,a),rings,8,colors)
def bead(x,y,z,r,col,stretch=1):
 shape((x,y,z),(0,0,0),[(r*sin(t)*stretch,r*cos(t),r*cos(t),0,0) for t in (-1.57,-.76,0,.76,1.57)],7,[col])
def scatter(t,n,palette,burst=False):
 for j in range(n):
  a=tau*j/n+.45*t+sin(j*87)*.072
  u=min(1,max(0,t*1.23-(j%5)*.057))
  if u<=0 or u>=1:continue
  r=(.54+.22*(j%3)/2)*(1-(1-u)**4)
  x,y=r*cos(a),r*sin(a)*(.47 if burst else .85)-.12*u*u
  k=sin(pi*u)**.55
  if j%3==0:bead(x,y,0,.039*k,1 if j%2 else 2)
  else:petal((x,y,.05),a-pi/2+u*2,.15*k,.065*k,palette[j%len(palette)],.4*cos(j),u*7+j)
def render(name,n):
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(v,[],f);mesh.update()
 for m in mats:mesh.materials.append(m)
 for poly,k in zip(mesh.polygons,c):poly.material_index=k;poly.use_smooth=True
 ob=bpy.data.objects.new(name,mesh);scene.collection.objects.link(ob)
 cam.data.ortho_scale=2*n
 scene.render.filepath=str(out/(name+'.png'))
 bpy.ops.render.render(write_still=True)
 ob.hide_render=True;ob.hide_set(True)
 v.clear();f.clear();c.clear()
for i in range(256):
 center=Vector((2*(i%16)-15,15-2*(i//16),0))
 effect=i//32;t=(i%32)/32;A=tau*t
 if effect==0:
  # Honey blossom opens from a cup, then rocks gently on its stem.
  for j in range(6):
   petal((0,0,0),j*tau/6+.12*sin(A),.78,.29,[0,0,1,2],.32+.2*cos(A),.16)
  bead(0,0,.38,.26,0);bead(-.04,.06,.53,.165,1)
 elif effect==1:
  for j in (-1,1):petal((0,-.55,0),j*(.47+.1*sin(A)),1.16,.31,[3,3,4,4],.18,j*.43,True)
  bead(0,-.46,.29,.129,1)
 elif effect==2:scatter(t,14,[[3,4],[0,1,2]])
 elif effect==3:
  for j in (-1,1,0):
   k=A+j*2
   shape((j*.24,-.69,.1 if j else .4),(0,0,-j*.18),[(0,.01,.01,0,0),(.26,.27,.18,0,0),(.59,.21,.15,0,.06*sin(k)),(.93,.13,.08,0,.1*cos(k)),(1.32+.15*sin(k)-abs(j)*.36,.005,.004,0,.16*sin(k))],9,[8,9,9,8])
  bead(.01,-.23,.65,.145,2,1.82)
 elif effect==4:
  petal((0,-.76,0),.48*sin(A),1.48,.49,[10,10],.12,A,True)
 elif effect==5:
  for j in range(5):
   a=j*tau/5+.25*sin(A)
   petal((0,0,0),a,.68+.12*sin(A+j),.18,[11,12,10],.22,.36,True)
  bead(0,0,.2,.23,12)
 elif effect==6:
  for j in range(4):
   u=(t+j*.25)%1
   x=.46*sin(j*17+u);y=1.3*u-.65;r=.25*sin(pi*u)
   bead(x,y,0,r,13);bead(x-r*.32,y+r*.34,r*.88,r*.25,14)
 else:
  for j in range(7):petal((0,0,0),j*tau/7+.12*sin(A),.8,.265,[6,6,7,5],.4+.23*cos(A),.23)
  bead(0,0,.48,.24,1)
render('T_GroveMotion',16)
for i in range(64):
 center=Vector((2*(i%8)-7,7-2*(i//8),0))
 t=i/63
 scatter(t,41,[[6,7,5],[0,1,2],[6,5]],True)
 for j in range(16):
  u=min(1,t*1.64)
  a=tau*j/16+.14*u
  r=.68*(1-(1-u)**3)
  if 0<u<1:petal((r*cos(a),r*.42*sin(a),0),math.atan2(.5*sin(a),cos(a))-pi/2,.22*sin(pi*u),.038*sin(pi*u),[6,5,2],.15,.2,True)
render('T_LuckyPetals',8)
for i in range(256):
 center=Vector((2*(i%16)-15,15-2*(i//16),0))
 effect=i//64;t=(i%64)/63
 if effect==0:
  # Curled runner stems with young leaves opening behind the tip.
  for j in (-1,0,1):
   h=min(1,t*1.85-abs(j)*.1)
   if h<=0:continue
   rings=[]
   for k in range(18):
    u=k*h/17
    x=.115*sin(u*7+j*2)+j*.35
    y=-.72+u*(1.32-abs(j)*.21)
    r=.061*(1-.87*u)
    rings.append((y,r,r,0,x))
   shape((0,0,0),(0,0,0),rings,6,[3]*6+[4])
   for k in range(4):
    u=.19+k*.222
    d=min(1,(h-u)*6)
    if d<=0:continue
    x=.115*sin(u*7+j*2)+j*.35
    y=-.72+u*(1.32-abs(j)*.21)
    petal((x,y,.05),(-1)**k*(1.53-.71*d),.32*d,.119*d,[3,3,4,4],.17,.43,True)
 elif effect==1:
  # Expanding mushroom spores with tiny caps, a pale stalk and pearl droplets.
  for j in range(12):
   u=min(1,max(0,t*1.38-j%4*.106))
   a=tau*j/12+u*.53;r=(1-(1-u)**3)*.73
   x=r*cos(a);y=.46*r*sin(a)+.48*u-.15;k=sin(pi*u)
   if k<.01:continue
   if j%2:bead(x,y,0,.041*k,10)
   else:
    shape((x,y,0),(0,0,.32*sin(a)),[(q*k,w*k,w*k,0,0) for q,w in [(-.1,.02),(0,.023),(.012,.105),(.08,.078),(.105,.001)]],8,[10,10,10,10])
 elif effect==2:
  # An ascending wreath for an upgrade.
  for j in range(14):
   u=min(1,max(0,t*1.48-(j//2)*.061))
   if not 0<u<1:continue
   a=(1 if j%2 else -1)
   x=a*(.18+.48*sin(u*pi));y=-.65+1.2*u
   k=sin(pi*u)**.55
   petal((x,y,0),a*(1.25-2.3*u),.26*k,.105*k,[3,4,4] if j%3 else [0,1,2],.16,u*4,True)
   bead(x*.78,y,.06,.04*k,1)
 else:
  for j in range(10):
   u=min(1,max(0,t*1.7-j%5*.08))
   if not 0<u<1:continue
   a=j*tau/10;r=.52*(1-(1-u)**2);k=sin(pi*u)
   petal((r*cos(a),r*sin(a),0),a-pi/2,.34*k,.055*k,[10,10],.1,0,True)
render('T_GroveCasts',16)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'GroveMotion.blend'))
