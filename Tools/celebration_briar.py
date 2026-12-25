"""Render a flowering briar for both sides of the result preview."""
import bpy,math,random
from math import pi,tau,sin,cos
from mathutils import Vector
from pathlib import Path
tools=Path(__file__).resolve().parent
# Share the potting bench's curved leaf mesh and its colours.
sun=(tools/'Sunrise.py').read_text()
exec(sun[:sun.index('bpy.data.objects.remove(spade')].replace("exec(base.split('bpy.ops.object.camera_add')","exec(base.split('# Keep the in-game')"))
bpy.ops.object.camera_add(location=(10,0,0))
cam=s.camera=bpy.context.object
cam.data.type='ORTHO';cam.data.ortho_scale=10;cam.rotation_euler=(Vector((0,0,0))-cam.location).to_track_quat('-Z','Y').to_euler()
rng=random.Random(817);r=rng.uniform;pick=rng.choice
exec(sun[sun.index('def area('):sun.index('# Sun breaking')])
s.render.engine='BLENDER_EEVEE';s.eevee.taa_render_samples=40
s.render.resolution_x=420;s.render.resolution_y=1440
s.render.film_transparent=True;s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
s.world=bpy.data.worlds.new("Forest");s.world.color=(.18,.25,.36)
def point(z):return Vector((.1*cos(3*z),-.75+.29*sin(1.8*z)+.14*cos(3.7*z),z))
for k in range(2):
 pts=[point(j*.2-5.6)+Vector((.08*cos(j*.56),.11*sin(j*.67)*k,0)) for j in range(57)]
 curve(['497821','9aae31'][k],pts,.061-.033*k)
for j in range(34):
 z=-4.95+j*.297
 a=point(z);sign=(-1)**j
 tip=a+Vector((.05,sign*r(.17,.26),r(-.06,.12)))
 curve('799229',[a,tip],.019)
 leaf(pick(('459549','1d7554','639f23','93bd2b')),tip,r(.5,.92),-sign*r(.73,2.51))
for z in (-4.25,-2.1,.34,2.37,4.54):
 a=point(z)
 curve('94bc43',[a,a+Vector((.13,.26,.03)),a+Vector((.14,.65,-.32)),a+Vector((.12,.9,-.25)),a+Vector((.15,.8,-.13))],.018)
 for i in range(3):
  b=a+Vector((.32,.15+.25*i,-.13+i*.17))
  ball('ffb732',b,(.098,)*3)
  ball('ffef94',b+Vector((.079,0,.034)),(.026,)*3)
 for j in range(2):
  l=group("Wood anemone",a+Vector((.5,.55*j,.23-j*.16)))
  for k in range(6):
   u=k*tau/6
   ball('fff6ca' if not j else 'ffc249',(0,.17*cos(u),.17*sin(u)),(.065,.173,.098),u,l)
  ball('e79720',(.088,0,0),(.09,.127,.127),0,l)
  l.scale=(1.04-j*.3,)*3
  l.rotation_euler=(r(-1,1),r(-.28,.28),r(-.38,.38))
for c,m in mats.items():
 m.use_nodes=True
 m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=m.diffuse_color
s.render.filepath=str(tools.parent/'Content/Data/Type/Briar.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'CelebrationBriar.blend'),compress=True)
bpy.ops.render.render(write_still=True)
