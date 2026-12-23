"""Render the solo start vignette from the dancing garden and original Ranger parts."""
from pathlib import Path
from types import SimpleNamespace
tools=Path(__file__).parent
exec((tools/'Dewdrop.py').read_text().replace('out.mkdir(exist_ok=True)','').split('bpy.app.handlers.frame_change_pre.append')[0])
out=tools.resolve().parents[1]/'Previews'/'Dewdrop'
for actor,_,_ in roots:actor.animation_data_clear()
g=(tools/'garden_mesh.py').read_text()
ns={'__file__':__file__}
exec(g.split('# Oversized')[0].replace('bpy.ops.wm.read_factory_settings(use_empty=True)',''),ns)
def make(name,code,pivot=(0,0,0)):
 exec(code,ns)
 mesh=bpy.data.meshes.new(name)
 mesh.from_pydata([v-Vector(pivot) for v in ns['verts']],[],ns['faces'])
 mesh.update()
 for c in ns['palette']:mesh.materials.append(mat(c))
 for poly,idx in zip(mesh.polygons,ns['inks']):poly.material_index=idx
 obj=bpy.data.objects.new(name,mesh);s.collection.objects.link(obj)
 for k in ['verts','faces','inks']:ns[k].clear()
 return obj
body=g[g.index('piece(teal,'):g.index("save('SM_Keeper')")]
arms=body[body.index('for k in [-1,1]:'):body.index("oval('e29855'")]
coat=make('Coat',body.replace(arms,''))
arm=arms.split('rod(leather,(30')[0].replace('for k in [-1,1]:','if True:')
limbs=[]
for k in [-1,1]:
 ns['k']=k
 limbs.append(make('Arm',arm,(0,.32*k,.74)))
 limbs.append(make('Boot','oval(dark,(7,0,12),(27,14,12));rod(leather,(0,0,10),(0,0,42),13,11);ring(gold,21,14,4)',(0,0,.39)))
spade=make('Spade',arms[arms.index('rod(leather,(30'):],(.25,-.46,.54))
spade.parent=limbs[0];spade.location=(.25,-.14,-.20)
for o in limbs:o.parent=coat
shadow=ball('31562e',(1.25,.86,.013),(.4,.5,.04))
marks=[(ball('ffcf38',(0,0,0),(.01,)*3),ball('fff8c8',(0,0,0),(.01,)*3)) for i in range(4)]
dirt=[ball(rng.choice(['b27539','edca83','86b23c']),(0,0,0),(.05,)*3) for i in range(22)]
def ease(a,b,t):
 u=max(0,min(1,(t-a)/(b-a)))
 return u*u*(3-2*u)
def anim(f):
 t=(f-1)/24
 d=t-1.58
 pose(SimpleNamespace(frame_current=1+t*32.8))
 focus=ease(.15,1.6,t)
 hit=max(0,d)
 jump=sin(pi*min(1,hit/.5))
 cam.location=(10,.82*focus,5+.12*jump)
 cam.rotation_euler=(Vector((0,.82*focus,1.22-.25*focus+.10*jump*sin(33*d)))-cam.location).to_track_quat('-Z','Y').to_euler()
 cam.data.ortho_scale=9-2.8*focus-.45*ease(2.28,3.6,t)
 for i,(o,p,sc) in enumerate(roots):
  side=-1 if p.y<1 else 1
  shift=[1.13,-.62,.48,.23,0,-.45,0,0,0,0][i]*ease(.65,1.54,t)
  o.location.y+=shift+side*.16*jump
  o.location.z+=jump*(.42 if i<4 else .19)
  o.rotation_euler.x+=side*.26*jump
  o.rotation_euler.z-=side*.45*ease(1,1.8,t)
  shadows[i][0].location.y=o.location.y
  shadows[i][0].location.z=p.z-.03
  if i<4:
   a,b=marks[i]
   h=placements[i][2]
   mag=ease(0,.11,d)*(1-ease(.55,.83,d))
   a.location=o.location+Vector((.22,0,h+.36))
   b.location=a.location+Vector((0,0,-.26))
   a.scale=(.072*mag,.08*mag,.19*mag);b.scale=(.07*mag,)*3
 fall=1-min(1,max(0,(t-.85)/.73))**2
 bounce=.23*sin(pi*min(1,max(0,(d-.11)/.34)))
 squash=.32*ease(0,.09,d)*(1-ease(.09,.28,d))
 pull=ease(2.1,2.82,t)*(1-ease(2.82,3.09,t))
 spring=sin(max(0,t-2.96)*17)*math.exp(-max(0,t-2.96)*3)
 coat.location=(1.25,.86,.02+fall*5.3+bounce+.13*spring)
 coat.scale=(1.16+squash*.52,1.16+squash*.52,1.16-squash)
 coat.rotation_euler=(.37*fall-.21*pull+.19*spring,.08+.42*pull-.26*spring,.16-.46*pull)
 shadow.scale=(.41*(1-fall),.52*(1-fall),.04)
 for j,o in enumerate(limbs):
  side=-1 if j<2 else 1
  leg=j%2
  o.location=(0,side*(.16 if leg else .32),.39 if leg else .74)
  o.rotation_euler=(side*(fall+.14*jump),side*.55*fall if leg else -1.28*fall-.7*jump+.4*pull,0)
 limbs[0].rotation_euler.y-=1.12*ease(2.88,3.12,t)+.41*spring
 spade.scale=(ease(2.75,3.05,t),)*3
 from mathutils import Matrix
 spade.rotation_euler=(Matrix.Rotation(-limbs[0].rotation_euler.y,3,'Y') @ Matrix.Rotation(-2.41*ease(2.8,3.12,t)+.41*spring,3,'X') @ Matrix.Rotation(1.57,3,'Z')).to_euler()
 for j,o in enumerate(dirt):
  u=min(1,hit/(.45+.08*(j%4)))
  o.location=(1.25+cos(j*2.4)*u,.86+1.4*sin(j*2.4)*u,.08+u*(1-u)*(2+j%4))
  o.scale=(.078*sin(pi*u),)*3
s.render.resolution_x=1024;s.render.resolution_y=576
s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=94
s.render.filepath=str(out/'land_')
s.frame_start=1;s.frame_end=108
for f in range(1,109):
 anim(f)
 for ob in [cam,coat,spade,shadow]+limbs+dirt+[o for pair in marks for o in pair]+[o[0] for o in roots+shadows+motes]:
  for attr in ('location','scale','rotation_euler'):ob.keyframe_insert(data_path=attr,frame=f)
 cam.data.keyframe_insert(data_path='ortho_scale',frame=f)
bpy.ops.render.render(animation=True)
