"""Lantern Orchard. 12 seconds at 60 fps. Blender 5.3, no external assets."""
import bpy,math,random,sys
from math import pi,tau,sin,cos,exp
from mathutils import Vector,Matrix
from pathlib import Path
tools=Path(__file__).resolve().parent
root=tools.parents[1]
out=root/'Previews'/'Orchard'
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.engine='BLENDER_WORKBENCH'
sh=s.display.shading
sh.light='STUDIO';sh.studio_light='paint.sl';sh.color_type='MATERIAL'
sh.show_cavity=True;sh.cavity_type='BOTH';sh.cavity_ridge_factor=.51;sh.cavity_valley_factor=1.02
sh.curvature_ridge_factor=.46;sh.curvature_valley_factor=.75
sh.show_shadows=False;sh.show_specular_highlight=True
s.display.render_aa='8'
s.view_settings.view_transform='Standard'
s.render.resolution_x=1440;s.render.resolution_y=810;s.render.resolution_percentage=100
s.render.fps=60;s.render.fps_base=1;s.frame_start=1;s.frame_end=720
s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=89
s.render.filepath=str(out/'orchard_')
mats={}
def mat(c):
 if c not in mats:
  m=bpy.data.materials.new(c)
  m.diffuse_color=tuple((int(c[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
  mats[c]=m
 return mats[c]
bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=10,radius=1)
geo=bpy.context.object.data
for p in geo.polygons:p.use_smooth=True
bpy.data.objects.remove(bpy.context.object,do_unlink=True)
models={}
def ball(c,p,r,tilt=0,parent=None):
 if c not in models:
  data=geo.copy();data.materials.append(mat(c));models[c]=data
 o=bpy.data.objects.new('Bud',models[c]);s.collection.objects.link(o)
 o.parent=parent;o.location=p;o.scale=r;o.rotation_euler.x=tilt
 return o
def group(name,p=(0,0,0),parent=None):
 o=bpy.data.objects.new(name,None);s.collection.objects.link(o);o.parent=parent;o.location=p;return o
def stick(c,p,q,w,parent=None):
 a=Vector(p);v=Vector(q)-a
 o=ball(c,a+v*.5,(w,w,v.length*.56),0,parent)
 o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
 return o
# Keep the in-game stitching and facial proportions. Rebuild the eyes, hands and armature separately.
old=(tools/'GroveLanding.py').read_text()
exec(old[old.index('g=(tools/'):old.index('sprig=[')])
exec(old[old.index('gloves=[]'):old.index('# Keep the sculpted')])
rng=random.Random(618)
r=rng.uniform
pick=rng.choice
bpy.ops.object.camera_add(location=(10,0,3.45))
cam=s.camera=bpy.context.object
cam.data.type='ORTHO'
# The distant hills are cooler and lower contrast than the clearing.
ball('93dfcc',(-9,0,1),(1,14,9))
for j in range(52):
 x=r(-6.6,-3.9);y=r(-4,4)
 ball(pick(('67bba6','6cbfa2','589da1','72b59e')),(x,y,r(-1.9,-1.2)),(.8,r(.7,1.3),r(1,1.7)))
 if j%3==0:
  ball('4a958b',(x,y,.15),(.13,.13,4),r(-.13,.13))
for j in range(48):
 x=r(-3.4,-2.35);y=r(-4,4)
 ball(pick(('277a77','348674','4b9870','409078')),(x,y,r(-1.12,-.73)),(.68,.54,r(.49,.96)))
 if j%5==0:
  ball('225762',(x,y,1.15),(.12,.11,3.4),r(-.16,.16))
for side in (-1,1):
 stick('3f3a45',(-1.6,side*2.67,-1.2),(-1.6,side*2.32,4),.41)
 stick('433d49',(-1.6,side*2.55,.73),(-1.5,side*1.33,2.32),.14)
for j in range(50):
 x=r(-2.9,-.9);y=r(-3.9,3.9)
 z=r(1.68,2.55)+.54*(1.-min(1,abs(y)*.44))
 ball(pick(('114c53','226255','2e7455','397f51','286d60')),(x,y,z),(.62,.61,.54))
# Paired fronds soften the dark canopy.
for j in range(92):
 y=r(-3.22,3.12);z=1.82+(.38 if abs(y)<1.4 else .02)+r(-.15,.32)
 ball(pick(('357e55','458c47','51a046','296757')),(-.84,y,z),(.073,.18,.092),r(-1.4,1.4))
for j in range(90):
 y=r(-3,3);x=r(-1.9,-1.3)
 ball(pick(('1b5c4c','1d6452','33784d','275e54')),(x,y,r(-.27,.21)),(.48,.3,.31))
ball('6ca342',(0,1,-1.52),(2.54,4.6,1.56))
for j in range(350):
 x=r(-1.33,1.53);y=r(-3.1,3.1)
 z=.021-.13*x*x-.045*(y-1)**2
 for sign in (-1,1):
  ball(pick(('358052','62a645','96c93a','489445','5ca041')),(x,y+.038*sign,z),(.042,.037,r(.06,.175)),sign*.56)
def flower(x,y,z,size,ink):
 o=group('Meadow',(x,y,z))
 for j in range(7):
  a=j*tau/7
  ball(ink,(0,.095*cos(a),.095*sin(a)),(.044,.093,.051),a,o)
 ball('ffbf3f',(.05,0,0),(.068,.073,.073),0,o)
 o.rotation_euler.y=-.35;o.scale=(size,)*3
 return o
for j in range(71):
 x=r(-1.26,1.24);y=r(-2.5,3)
 if -.4<x<1.25 and -.18<y<2.07:continue
 flower(x,y,.14-.12*x*x-.04*(y-1)**2,r(.17,.43),pick(('fff8d4','ffaf5a','ff7360','ffde50','c3a1ff')))
for j in range(44):
 y=r(-3,3);x=r(1.2,2.1)
 if -.32<y<1.88:continue
 ball(pick(('134a47','16574a','1c6946','286648')),(x,y,-.11),(.08,.12,r(.29,.55)),r(-1,1))
# A string of hand-painted acorn lanterns.
lanterns=[]
for j in range(36):
 def wire(t):return (-1.12,-3.6+t*7.2,2.33-.91*sin(t*pi)**2)
 stick('624132',wire(j/36),wire((j+1)/36),.012)
for j in (6,9,12,15,24,27,30):
 x,y,z=wire(j/36)
 l=group('Acorn lantern',(x,y,z))
 stick('643539',(0,0,.02),(0,0,-.19),.012,l)
 for c,h,w,b in [('9d4427',-.34,.118,.152),('ffa733',-.338,.126,.132),('fff49f',-.332,.13,.107),('97552a',-.192,.135,.055),('703d23',-.152,.081,.052),('fb8c32',-.493,.033,.033)]:ball(c,(0,0,h),(w,w,b),0,l)
 for side in (-1,1):ball('6eb244',(0,side*.08,-.143),(.05,.106,.036),side*.39,l)
 l.scale=(r(.78,1.15),)*3;lanterns.append(l)
for i in range(18):
 x=r(.79,1.32);y=r(.41,1.71)
 flower(x,y,.126-.13*x*x,r(.155,.295),pick(('fff5b2','ffb526','fff2dd')))
# Fly agarics growing through blue-green leaves.
for x,y,h,c in [(1.01,2.02,.59,'d74742'),(.99,1.74,.32,'ff7751'),(.72,-.1,.55,'7357c0'),(.83,.206,.32,'a36cdd'),(1.11,-.32,.28,'d263a7')]:
 ball('ffdf9f',(x,y,.34*h),(.18*h,.17*h,.43*h))
 ball('ffe6aa',(x,y,.65*h),(.52*h,.51*h,.13*h))
 ball(c,(x,y,.77*h),(.55*h,.54*h,.34*h))
 for j in range(11):
  a=tau*j/11;d=.32+.127*cos(j*3.8)
  ball('fffbbd',(x+d*h*cos(a),y+d*h*sin(a),(.765+.34*math.sqrt(1-(d/.55)**2))*h),(.076*h,)*3)
for x,y,size in [(.86,.06,.75),(.92,1.82,.8),(.58,2.,1.12),(.69,-.38,.72)]:
 for j in range(7):
  a=tau*j/7
  o=ball(pick(('3a9556','2e995a','178077','6ab347')),(x+.18*cos(a),y+.18*sin(a),.055),(.26*size,.073,.03))
  o.rotation_euler=(0,-.36,a)
# The visitor lands on the mitten. Its wings, face, feelers and feet are independent.
bee=group('Honey courier')
for c,x,w,h in [('63332f',-.04,.183,.143),('ffac24',-.102,.113,.14),('4a2734',-.059,.084,.146),('ffb928',.028,.136,.16),('ffca43',.096,.115,.134)]:
 ball(c,(x,0,0),(w,h,h),0,bee)
wings=[]
for sign in [-1,1]:
 wing=group('Wing',(0,.05*sign,.11),bee);wings.append(wing)
 ball('cbfff7',(-.038,.092*sign,.063),(.068,.128,.036),.58*sign,wing)
 ball('fffdeb',(-.068,.138*sign,.102),(.044,.048,.02),.58*sign,wing)
 ball('3f1b2b',(.177,.067*sign,.022),(.028,.026,.041),0,bee)
 ball('ffffea',(.197,.069*sign,.038),(.011,)*3,0,bee)
 ball('fc7052',(.177,.093*sign,-.015),(.021,)*3,0,bee)
 stick('432536',(.105,.042*sign,.088),(.132,.086*sign,.187),.009,bee)
 ball('532636',(.132,.086*sign,.187),(.018,)*3,0,bee)
 for x in (.092,-.04):ball('643336',(x,.062*sign,-.132),(.04,.018,.027),0,bee)
ball('371831',(.205,0,-.019),(.01,.027,.012),0,bee)
# Shadows on the moss and fireflies under the canopy.
for y in (.855,1.295):ball('254b32',(.065,y,.037),(.41,.214,.025))
ball('3e682f',(.024,1.05,.031),(.48,.586,.029))
motes=[]
for j in range(50):
 x=r(-1.35,.54);y=r(-2.7,2.8);z=r(.2,2.36)
 if .38<y<1.95 and x>-.2:continue
 motes.append((ball(pick(('fff8a2','ffd537','ceff8b')),(x,y,z),(.01,)*3),x,y,z))
def ease(a,b,t):
 u=max(0,min(1,(t-a)/(b-a)))
 return u*u*(3-2*u)
def pose(f):
 t=(f-1)/60;u=tau*t/12
 def bell(c,d):return exp(-((t-c)/d)**2)
 look=ease(.54,2.6,t)-ease(8.24,10.5,t)
 giggle=bell(6.09,.72)*sin(16*t)
 raisehand=ease(1.67,3.41,t)-ease(7.61,9.93,t)
 rest=ease(3.16,4.36,t)-ease(6.69,7.21,t)
 cam.location=(10,.104*sin(u),3.18+.10*cos(u))
 cam.rotation_euler=(Vector((0,.118+.032*sin(u),1.006+.03*cos(u)))-cam.location).to_track_quat('-Z','Y').to_euler()
 cam.data.ortho_scale=5.33+.165*cos(u)
 breath=sin(3*u)
 coat.location=(.02,1.08+.027*sin(2*u),.044+.023*breath+.034*giggle)
 coat.scale=(1.24,)*3
 coat.rotation_euler=(.037*sin(2*u)+.054*look,.025+.045*look+.04*giggle,-.28-.145*look+.072*sin(2*u))
 head.rotation_euler=(-.09*sin(2*u)-.17*bell(4.78,.7),-.105+.082*look-.23*bell(7.87,.92)+.07*giggle+.031*breath,.22-.23*look+.091*sin(3*u))
 hat.location=(0,0,.32+.024*giggle);hat.rotation_euler=(.017*breath,-.086+.014*breath+.024*giggle,.024*sin(3*u))
 grin=.55+.52*raisehand+.18*giggle
 mouth.location=(.395,0,-.042);mouth.scale=(.023,.046+.048*grin,.020+.027*grin)
 tongue.location=(.414,0,-.064);tongue.scale=(.012,.031*grin,.016*grin)
 for n,(eye,glint,brow) in enumerate(eyes):
  k=n*2-1
  blink=max(.06,1-.97*sum(bell(at,.072) for at in (1.31,3.74,5.91,6.19,8.79,10.89)))
  eye.location=(.28,k*.127-.017*look,.214+.012*bell(7.87,.77));eye.scale=(.045,.052,.069*blink)
  glint.location=eye.location+Vector((.04,-.012,.023*blink));glint.scale=(.014,.014,.014*blink)
  brow.location=(.27,k*.118,.309+.018*look+.039*bell(4.49,.72)*n);brow.scale=(.026,.072,.019);brow.rotation_euler.x=k*(-.04+.08*look)
 R=coat.rotation_euler.to_matrix()
 for j,o in enumerate(limbs):
  side=-1 if j<2 else 1
  if j%2:
   o.location=(.065,1.075+.22*side,.51)
   o.rotation_euler=(0,0,side*.2-.32);o.scale=(1.24,)*3
   continue
  shoulder=coat.location+R@Vector((0,.395*side,.916))
  if side<0:
   palm=Vector((.17,.392-.26*raisehand,.66+.50*raisehand+.031*breath+.025*giggle))
   hand=palm
  else:hand=Vector((.53,1.712,.89+.027*breath))
  v=hand-shoulder
  o.location=shoulder;o.scale=(1.15,1.15,v.length/.33);o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
  glove=gloves[j//2];glove.location=hand;glove.scale=(1.25,)*3;glove.rotation_euler=o.rotation_euler
 spade.rotation_euler=(Matrix.Rotation(-.075,3,'X')@Matrix.Rotation(1.57,3,'Z')).to_euler()
 spade.location=(.52,1.73,.971)
 flight=Vector((.40+.099*cos(2*u),-.126+.209*sin(2*u+.1)-.16*bell(7.8,.74),1.32+.29*sin(3*u)+.093*sin(11*u)))
 flight.z+=.40*bell(7.47,.82)
 bee.location=flight.lerp(palm+Vector((.019,0,.297)),rest)
 bee.rotation_euler=(.16*cos(5*u)*(1-rest),.123*sin(8*u)*(1-rest),.78+.48*sin(2*u)+.3*look)
 for j,w in enumerate(wings):w.rotation_euler.x=(j*2-1)*(.49+(.106+.91*(1-rest))*sin(96*u))
 for j,o in enumerate(lanterns):o.rotation_euler.x=.095*sin(u*2+j*.9)
 for j,(o,x,y,z) in enumerate(motes):
  o.location=(x+.086*sin(3*u+j),y+.13*sin(u+j),z+.136*cos(2*u+j))
  o.scale=(.003+.015*(.5+.5*cos(u*(2+j%4)+j*2.34)),)*3
s.render.engine='BLENDER_EEVEE'
s.eevee.taa_render_samples=20

s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.world=bpy.data.worlds.new("Dusk")
s.world.color=(.24,.32,.43)
s.view_settings.exposure=.65
for c,m in mats.items():
 rgb=m.diffuse_color
 m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF')
 p.inputs['Base Color'].default_value=rgb
 p.inputs['Roughness'].default_value=.55
 if c in ('fff49f','fff8a2','ffd537','ceff8b','ffa733','93dfcc'):
  p.inputs['Emission Color'].default_value=rgb
  p.inputs['Emission Strength'].default_value=3.4 if c!='93dfcc' else .65
def area(pos,power,size,hue):
 bpy.ops.object.light_add(type='AREA',location=pos)
 light=bpy.context.object
 light.data.energy=power;light.data.shape='DISK';light.data.size=size;light.data.color=hue
 light.rotation_euler=(Vector((0,.95,.81))-light.location).to_track_quat('-Z','Y').to_euler()
area((3,-1.5,4),277,3,(1,.78,.45))
area((2.5,3,1.7),88,2.5,(.43,.78,1))
area((-1.41,.5,3.11),345,2,(1,.73,.26))
cam.data.dof.use_dof=True
cam.data.dof.focus_distance=9.74;cam.data.dof.aperture_fstop=1.36

if 'preview' in sys.argv:
 for f in (1,132,286,468,535,641):
  pose(f);s.render.filepath=str(out/f'test{f}.jpg');bpy.ops.render.render(write_still=True)
else:
 for f in range(1,722,1):
  pose(f)
  if f%3==1:
   for o in [cam,coat,head,hat,mouth,tongue,bee,*[v for eye in eyes for v in eye],*gloves,*limbs,*lanterns,*[i[0] for i in motes]]:
    for k in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=k,frame=f)
   cam.data.keyframe_insert(data_path='ortho_scale',frame=f)
  for w in wings:w.keyframe_insert(data_path='rotation_euler',frame=f)
 s.frame_set(1)
 bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'LanternOrchard.blend'),compress=True)
 bpy.ops.render.render(animation=True)
