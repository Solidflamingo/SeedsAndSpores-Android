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
coat=make('Coat',body.split(arms)[0])
face=body.split(arms)[1]
head=make('Head',face.split('piece(straw')[0].split('for k in')[0]+face[face.index("oval('d97847'"):face.index('piece(straw')]+'''
for k in [-1,1]:oval(cream,(33,k*12,94),(12,16,8),(k*.25,0,0))''',(0,0,.89))
head.parent=coat;head.location=(0,0,.89)
hat=make('Hat',face[face.index('piece(straw'):],(0,0,1.18))
hat.parent=head
extras=[head,hat]
def dot(parent,color):
 o=ball(color,(0,0,0),(.01,)*3);o.parent=parent;extras.append(o);return o
eyes=[]
for k in [-1,1]:
 eyes.append([dot(head,c) for c in ('29191f','fffdeb','773a21')])
limbs=[]
for k in [-1,1]:
 ns['k']=k
 limbs.append(make('Arm','oval(teal,(0,0,0),(17,17,17));rod(cream,(0,0,0),(0,0,33),11,9);oval(leather,(0,0,34),(11,11,11))'))
 limbs.append(make('Boot','oval(dark,(7,0,12),(27,14,12));rod(leather,(0,0,10),(0,0,42),13,11);ring(gold,21,14,4)',(0,0,.39)))
spade=make('Spade',arms[arms.index('rod(leather,(30'):],(.25,-.46,.54))
# Original closed eyelids lift into brows, with new tracking eyes underneath.
reactions=[]
for idx,x,y,z in [(1,.255,.02,.695),(2,.284,.02,.757),(4,.53,.014,1.306)]:
 actor=roots[idx][0]
 reactions.append((idx,x,y,z,[[dot(actor,c) for c in ('331c29','fff2bf','311d29','ffffff')] for k in range(2)],dot(actor,'391c28')))
shadow=ball('31562e',(1.25,.86,.013),(.4,.5,.04))
marks=[(ball('ffcf38',(0,0,0),(.01,)*3),ball('fff8c8',(0,0,0),(.01,)*3)) for i in range(4)]
dirt=[ball(rng.choice(['b27539','edca83','86b23c']),(0,0,0),(.05,)*3) for i in range(22)]
def ease(a,b,t):
 u=max(0,min(1,(t-a)/(b-a)))
 return u*u*(3-2*u)
def anim(f):
 t=(f-1)/32
 d=t-1.58
 pose(SimpleNamespace(frame_current=1+min(t,.9756)*32.8))
 focus=ease(.15,1.6,t)
 hit=max(0,d)
 jump=sin(pi*min(1,hit/.50))
 free=max(0,t-3.34)
 kick=sin(14*free)*math.exp(-4.4*free)
 cam.location=(10,.82*focus,5+.12*jump)
 cam.rotation_euler=(Vector((0,.82*focus,1.22-.25*focus+.10*jump*sin(33*d)))-cam.location).to_track_quat('-Z','Y').to_euler()
 cam.data.ortho_scale=9-2.8*focus-.45*ease(2.28,3.6,t)
 for i,(o,p,sc) in enumerate(roots):
  side=-1 if p.y<1 else 1
  delay=(i%3)*.048
  watch=ease(.64+delay,1.11+delay,t)
  recoil=max(0,d-delay)
  shock=sin(pi*min(1,recoil/.44))**2
  settle=sin(16*recoil)*math.exp(-5*recoil)
  shift=[1.13,-.62,.48,.23,0,-.45,0,0,0,0][i]*ease(.73+delay,1.56,t)
  o.location.y+=shift+side*.12*shock
  o.location.z+=shock*(.28 if i<4 else .11)
  o.rotation_euler.x=o.rotation_euler.x*(1-watch)+side*(.25*shock-.08*settle+.08*kick)
  o.rotation_euler.y=-.29*watch+.39*ease(1.28,1.77,t)-.15*ease(3.31,3.62,t)
  o.rotation_euler.z=o.rotation_euler.z*(1-watch)-side*watch*(.36 if i!=4 else .18)
  o.scale=o.scale.lerp(Vector((sc,sc,sc)),watch)
  o.scale.z*=1-.16*settle
  shade,w=shadows[i]
  shade.location=(o.location.x,o.location.y,max(-.016,-1.85+2.02*math.sqrt(max(0,1-((o.location.x+.45)/3.65)**2-((o.location.y-1.65)/3.2)**2))))
  shade.scale=(w*.87,w,.022)
  if i<4:
   a,b=marks[i]
   h=placements[i][2]
   mag=ease(0,.11,d)*(1-ease(.55,.83,d))
   a.location=o.location+Vector((.22,0,h+.36))
   b.location=a.location+Vector((0,0,-.26))
   a.scale=(.072*mag,.08*mag,.19*mag);b.scale=(.07*mag,)*3
 def bell(center,width):return math.exp(-((t-center)/width)**2)
 for idx,x,y,z,pairs,mouth in reactions:
  show=ease(.84+idx*.04,1.04+idx*.04,t)
  blink=1-.95*bell(1.59+.016*idx,.056)-.96*bell(2.64+.09*idx,.06)
  for n,(rim,white,iris,glint) in enumerate(pairs):
   sign=2*n-1
   for part,offset,r in [(rim,0,.093),(white,.012,.079),(iris,.036,.042),(glint,.051,.014)]:
    tracking=part in (iris,glint)
    part.location=(x+offset,y+sign*.123+(.021*(1 if idx==1 else -1) if tracking else 0),z-.006+((.033-.058*ease(1.3,1.74,t)+.039*ease(3.34,3.54,t)) if tracking else 0)+(.018 if part==glint else 0))
    part.scale=Vector((r*.55,r,r*blink*(1+.28*jump)))*show
  mouth.location=(x+.066,y,z-.109)
  mouth.scale=Vector((.032,.055,.031+.042*jump-.023*ease(3.7,4.25,t)))*show
 fall=1-min(1,max(0,(t-.85)/.73))**2
 smash=bell(1.675,.089)
 recover=bell(1.89,.124)
 tug=.57*bell(2.72,.087)+bell(3.19,.16)
 grab=ease(2.16,2.51,t)*(1-ease(3.33,3.54,t))
 hop=sin(pi*min(1,free/.47))
 lift=ease(3.31,3.65,t)
 strain=grab*(.75+.25*sin(t*44))
 coat.location=(1.25,.86+.18*fall-.096*grab+.09*kick,.03+fall*5.3+.26*hop)
 coat.scale=(1.16+.12*smash,1.16+.14*smash,1.16-.34*smash+.08*recover-.15*grab-.1*bell(3.86,.08))
 coat.rotation_euler=(.44*fall+.14*grab-.17*kick,.05+.36*smash-.13*recover+.34*grab-.2*tug-.33*kick,.2*sin(7*fall)-.25*grab+.22*lift)
 head.rotation_euler=(.16*sin(t*6)*fall-.26*kick+.14*bell(4.39,.15),.25*bell(1.72,.1)-.23*recover-.17-.15*grab-.23*kick,.31*bell(2.04,.14)-.12*grab-.34*bell(4.09,.18)-.17*ease(4.13,4.38,t))
 hat.location=(0,0,.29+.16*bell(1.86,.13)+.12*bell(3.73,.14))
 hat.rotation_euler=(.23*bell(1.94,.18)+.18*kick,-.36*grab+.13*smash-.17*bell(3.77,.14),.07*lift)
 for n,(eye,glint,brow) in enumerate(eyes):
  k=n*2-1
  openeye=1-.95*bell(1.64,.11)-.77*strain-.94*bell(3.85,.055)+.45*hop-(.94*bell(4.39,.09) if n==0 else 0)
  eye.location=(.295,k*.115,.20);eye.scale=(.041,.044,.062*openeye)
  glint.location=(.33,k*.115-.012,.20+.02*openeye);glint.scale=(.014,.014,.014*openeye)
  brow.location=(.3,k*.12,.284-.035*strain+.022*hop);brow.scale=(.025,.072,.019);brow.rotation_euler.x=k*(.41*strain-.28*hop)
 shadow.scale=(.41*(1-fall),.52*(1-fall),.024)
 from mathutils import Matrix
 R=coat.rotation_euler.to_matrix()
 spade.location=Vector((1.87,.64,.51+.04*tug)).lerp(Vector((1.64,.23,1.13+.23*hop+.19*kick)),lift)
 spade.scale=(ease(1.51,1.63,t),)*3
 spade.rotation_euler=(Matrix.Rotation(-2.37*lift+.42*kick+.05*strain,3,'X') @ Matrix.Rotation(1.57,3,'Z')).to_euler()
 for j,o in enumerate(limbs):
  side=-1 if j<2 else 1
  if j%2:
   o.location=coat.location+Vector((.04,side*(.2+.09*smash),.45+.07*side*hop))
   o.rotation_euler=(side*.26*fall,side*(.92*fall+.61*hop),side*.18)
   o.scale=(1.16,)*3
  else:
   shoulder=coat.location+R@Vector((0,.32*side,.74*coat.scale.z))
   reach=ease(2.06+.065*side,2.48,t)*(1 if side<0 else 1-ease(3.32,3.57,t))
   hand=shoulder+Vector((.23,side*(.21+.24*fall+.27*hop),-.31+.74*fall+.6*hop+.19*recover))
   hand=hand.lerp(spade.location+Vector((0,0,.15 if side>0 else -.035)),reach)
   o.location=shoulder;o.rotation_euler=(hand-shoulder).to_track_quat('Z','Y').to_euler()
   o.scale=(1.1,1.1,(hand-shoulder).length/.34)
 for j,o in enumerate(dirt):
  u=min(1,hit/(.45+.08*(j%4)))
  o.location=(1.25+cos(j*2.4)*u,.86+1.4*sin(j*2.4)*u,.08+u*(1-u)*(2+j%4))
  o.scale=(.078*sin(pi*u),)*3
s.render.resolution_x=1024;s.render.resolution_y=576
s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=94
s.render.filepath=str(out/'land_')
s.frame_start=1;s.frame_end=176
for f in range(1,177):
 anim(f)
 for ob in [cam,coat,spade,shadow]+extras+limbs+dirt+[o for pair in marks for o in pair]+[o[0] for o in roots+shadows+motes]:
  for attr in ('location','scale','rotation_euler'):ob.keyframe_insert(data_path=attr,frame=f)
 cam.data.keyframe_insert(data_path='ortho_scale',frame=f)
bpy.ops.render.render(animation=True)
