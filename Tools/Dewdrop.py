import bpy,math,random,os,sys
from math import pi,cos,sin,tau
from mathutils import Vector
from pathlib import Path
rng=random.Random(78)
out=Path(bpy.data.filepath).parents[1]/'Previews'/'Dewdrop'
out.mkdir(exist_ok=True)
s=bpy.context.scene
cast=['h00R','h008','h00L','h009','h01B','h02O','h029','h00H','h03S','e002']
actors={k:bpy.data.objects['SM_Crown'+k] for k in cast}
for o in list(bpy.data.objects):
 if o not in actors.values():bpy.data.objects.remove(o,do_unlink=True)
s.render.engine='BLENDER_WORKBENCH'
sh=s.display.shading
sh.light='STUDIO';sh.studio_light='paint.sl';sh.color_type='MATERIAL'
sh.show_cavity=True;sh.cavity_type='BOTH';sh.cavity_ridge_factor=.65;sh.cavity_valley_factor=1.15
sh.curvature_ridge_factor=.7;sh.curvature_valley_factor=1.1
sh.show_shadows=True;sh.shadow_intensity=.42;sh.show_specular_highlight=True
s.display.render_aa='5';s.display.light_direction=(.37,-.48,.78)
s.view_settings.view_transform='Standard'
s.render.resolution_x=1280;s.render.resolution_y=720;s.render.resolution_percentage=100
s.render.fps=62;s.render.fps_base=62/61.5;s.frame_start=1;s.frame_end=960
s.render.image_settings.file_format='PNG';s.render.image_settings.compression=12
s.render.filepath=str(out/'kick_')
if 'gameframes' in sys.argv:
 s.frame_step=1;s.frame_end=960;s.render.fps=62;s.render.fps_base=62/61.5
 s.render.resolution_x=1024;s.render.resolution_y=576
 s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=83
 s.render.filepath=str(out/'grove_')
mats={}
def mat(c):
 if c not in mats:
  m=bpy.data.materials.new(c);m.diffuse_color=tuple((int(c[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,);mats[c]=m
 return mats[c]
def ball(c,p,r,tilt=0):
 bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=1,location=p)
 o=bpy.context.object;o.scale=r;o.rotation_euler.x=tilt;o.data.materials.append(mat(c))
 for f in o.data.polygons:f.use_smooth=True
 return o
bpy.ops.object.camera_add(location=(10,0,5))
cam=s.camera=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=9
def aim():
 cam.rotation_euler=(Vector((0,0,1.22))-cam.location).to_track_quat('-Z','Y').to_euler()
aim()
ball('43834d',(0,0,-.87),(10,12,.85))
ball('80bc56',(-.45,1.65,-1.85),(3.65,3.2,2.02))
for i in range(40):
 y=-8+i*.41
 ball(rng.choice(['1c5544','164244','184c42','1c6655']),(-5,y,.35),(1.7,1.5,rng.uniform(1.65,4.4)))
for i in range(32):
 y=-6+i*.38
 ball(rng.choice(['30714b','30684f','245643']),(-3.7,y,.15),(.9,.75,rng.uniform(.44,1.1)))
for i in range(65):
 x=rng.uniform(-3,4);y=rng.uniform(-5,5)
 if -2<x<2 and -1<y<4:continue
 ball(rng.choice(['71a741','8ac750','579544']),(x,y,.01),(.07,.19,.035),rng.uniform(-.35,.35))
for i in range(48):
 y=rng.uniform(-5.5,5.5);x=rng.uniform(3.3,4.5)
 if abs(y)<3.4:x+=1.55
 ball(rng.choice(['195544','257044','339349','4a9b4c']),(x,y,-.1),(.65,.69,rng.uniform(.46,1.18)))
for i in range(36):
 y=rng.choice([-1,1])*rng.uniform(3.7,5.3)
 x=rng.uniform(-3,3)
 ball(rng.choice(['439449','9dce4d','256941','3a9458']),(x,y,.19),(.27,.29,.92),rng.uniform(-1,1))
for i in range(24):
 y=rng.uniform(-5,5);x=rng.choice([rng.uniform(-3,-2.8),rng.uniform(2.9,3.5)])
 z=.22 if x>0 else .77
 c=rng.choice(['ffb742','fff3c1','ff8285']);r=rng.uniform(.045,.113)
 for j in range(5):
  a=tau*j/5
  ball(c,(x,y+cos(a)*r,z+sin(a)*r),(.4*r,.74*r,.74*r))
 ball('e89527',(x+.06,y,z),(.6*r,.6*r,.6*r))
placements=[(1.15,1.34,1.22),(.69,.04,1.04),(.94,2.68,1.05),(.05,3.54,1.23),(-.89,1.59,2.86),(-.86,-.19,1.88),(-1.2,3.18,2.19),(.03,-3.82,1.36),(2,-2.87,.77),(1.97,3.5,.89)]
roots=[]
shadows=[]
for k,(x,y,h) in zip(cast,placements):
 o=actors[k];sc=h/o.dimensions.z
 base=min(v.co.z for v in o.data.vertices)
 for v in o.data.vertices:v.co.z-=base
 ground=max(-.02,-1.85+2.02*math.sqrt(max(0,1-((x+.45)/3.65)**2-((y-1.65)/3.2)**2)))
 o.scale=(sc,)*3;o.location=(x,y,ground+.04)
 shade=ball('31562e',(x,y,ground+.006),(.32,.38,.05))
 shadows.append((shade,min(.78,h*.35)))
 roots.append((o,o.location.copy(),sc))
motes=[]
for i in range(42):
 x=rng.uniform(-2.6,2.3);y=rng.uniform(-4.7,4.7);z=rng.uniform(.42,3.85)
 o=ball('ffe892',(x,y,z),(.03,)*3)
 motes.append((o,x,y,z,rng.uniform(0,tau),rng.uniform(.014,.039)))
# Bend the flower heads on a curved stem, leaving the lower leaves planted.
bends={}
for i in (4,5,6):
 o=roots[i][0]
 o.shape_key_add(name='Rest')
 key=o.shape_key_add(name='Stem sway')
 key.slider_min=-1
 h=max(v.co.z for v in o.data.vertices)
 for v in key.data:
  y,z=v.co.y,v.co.z
  a=.145*max(0,min(1,(z/h-.14)/.46))
  v.co.y=y*cos(a)-(z-.14*h)*sin(a)
  v.co.z=.14*h+y*sin(a)+(z-.14*h)*cos(a)
 bends[i]=key
def key_bends(f):
 for key in bends.values():key.keyframe_insert(data_path='value',frame=f)
def pose(scene):
 b=(scene.frame_current-1)/30
 t=b*tau/32
 cam.location=(10+.32*sin(t),.64*sin(t*2),5+.19*cos(t));aim()
 cam.data.ortho_scale=9-.085*sin(t)
 for i,(o,p,sc) in enumerate(roots):
  # Ballistic hops with an eight percent contact hold; every footfall is on a kick.
  u=b%1;v=min(1,max(0,(u-.08)/.92));jump=sin(pi*v)**1.6
  accent=1 if (int(b)+i)%4==0 else .38
  rise=.38*accent*jump
  lean=.09*sin(pi*b+i*pi)*(.35+jump)
  nod=.025*sin(tau*b)
  turn=-.063*p.y+.17*cos(pi*b*.5+i)
  drift=0
  squash=.107*max(0,cos(tau*u))**5-.041*sin(pi*v)
  if i==0: # Poppy spins on the fourth bar, then sticks the landing.
   phase=b%16
   if 14<=phase<15:
    rise=.54*jump
    turn+=tau*v*v*(3-2*v)
   turn+=tau*(int(b//16)+(1 if phase>=15 else 0))
   lean+=.105*sin(pi*b)
  elif i==1: # Edelweiss answers with two quick skips.
   if int(b)%4==1:
    q=(2*u)%1
    rise=.205*sin(pi*q)**1.6
    squash=.085*cos(tau*q)
   drift=-.115*sin(pi*b)*jump
   turn+=.25*sin(pi*b/2)
  elif i==2: # Bluebell dips left and right like a pendulum.
   rise*=.43
   lean=.23*sin(pi*b/2)
   nod+=.12*sin(pi*b)*jump
  elif i==3: # Oak rocks on its heels and bows.
   rise*=.26
   nod+=.22*(.5-.5*cos(pi*b/2))
   turn+=.2*sin(pi*b/4)
  elif i in bends:
   rise=0
   lean=0
   squash*=.32
   speed=(.5,1,.5)[i-4]
   bends[i].value=.77*sin(pi*b*speed+i*2)+.17*sin(tau*b-.8)
   nod+=.065*sin(pi*b+i)
   turn+=.12*cos(pi*b/2+i)
  else:
   # A travelling wave around the outside of the group.
   lead=(b-(i-7)*.5)%4
   wave=sin(pi*min(1,lead))**2
   rise=.055*jump+.21*wave
   lean+=.17*wave*(1 if i==8 else -1)
   turn+=.24*sin(pi*b/2+i)
  shade,w=shadows[i];w*=1-rise*.68;shade.scale=(w*.87,w,.046)
  shade.location.y=p.y+drift
  o.location=p+Vector((0,drift,rise))
  o.scale=(sc*(1+squash*.55),sc*(1+squash*.55),sc*(1-squash))
  o.rotation_euler=(lean,nod,turn)
 for o,x,y,z,a,r in motes:
  o.location=(x+.22*sin(2*t+a),y+.32*cos(t+a),z+.26*sin(3*t+a))
  d=r*(.8+.38*sin(4*t+a)+.22*cos(tau*b));o.scale=(d,)*3
bpy.app.handlers.frame_change_pre.append(pose)
s.frame_set(1)
if 'preview' in sys.argv:
 s.render.filepath=str(out/'poster.png');bpy.ops.render.render(write_still=True)
else:
 for f in range(1,s.frame_end+2):
  from types import SimpleNamespace
  pose(SimpleNamespace(frame_current=f))
  key_bends(f)
  for obj in [cam]+[o[0] for o in roots+shadows+motes]:
   for attr in ['location','scale','rotation_euler']:obj.keyframe_insert(data_path=attr,frame=f)
  cam.data.keyframe_insert(data_path='ortho_scale',frame=f)
 bpy.app.handlers.frame_change_pre.remove(pose)
 s.frame_set(1)
 bpy.ops.wm.save_as_mainfile(filepath=str(out/'Dewdrop.blend'))
 bpy.ops.render.render(animation=True)

