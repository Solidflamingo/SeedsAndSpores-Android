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
 for poly,idx in zip(mesh.polygons,ns['inks']):
  poly.material_index=idx
  poly.use_smooth=name!='Spade' and len(poly.vertices)==4
 obj=bpy.data.objects.new(name,mesh);s.collection.objects.link(obj)
 for k in ['verts','faces','inks']:ns[k].clear()
 return obj
body=g[g.index('piece(teal,'):g.index("save('SM_Keeper')")]
arms=body[body.index('for k in [-1,1]:'):body.index("oval('e29855'")]
coat=make('Coat',body.split(arms)[0])
face=body.split(arms)[1]
head=make('Head',face.split('# Keeper hat.')[0].split('for k in')[0]+face[face.index('for side in (-1,1):'):face.index('# Keeper hat.')]+'''
for k in [-1,1]:oval(cream,(33,k*12,94),(12,16,8),(k*.25,0,0))''',(0,0,.89))
head.parent=coat;head.location=(0,0,.89)
hat=make('Hat',face[face.index('# Keeper hat.'):],(0,0,1.18))
hat.parent=head
extras=[head,hat]
def dot(parent,color):
 o=ball(color,(0,0,0),(.01,)*3);o.parent=parent;extras.append(o);return o
eyes=[]
for k in [-1,1]:
 eyes.append([dot(head,c) for c in ('29191f','fffdeb','773a21')])
mouth=dot(head,'411f29');tongue=dot(head,'ff9078')
sprig=[ball(c,(0,0,0),(.01,)*3) for c in ['539426','97d429','b9ec49','ffbb21']+['fff3ac']*7+['ffdc4c']*10]
extras.extend(sprig)
gloves=[]
limbs=[]
for k in [-1,1]:
 ns['k']=k
 glove=make('Mitten','oval(leather,(0,0,0),(12,11,12));oval(leather,(8,2,3),(6,7,8));ring(gold,-11,10,4)')
 gloves.append(glove);extras.append(glove)
 limbs.append(make('Arm','oval(teal,(0,0,0),(17,17,11));rod(cream,(0,0,0),(0,0,33),11,9)'))
 limbs.append(make('Boot','oval(dark,(7,0,12),(27,14,12));rod(leather,(0,0,10),(0,0,42),13,11);ring(gold,21,14,4)',(0,0,.39)))
spade=make('Spade',arms[arms.index('rod(leather,(30'):],(.205,-.49,.956))
# Keep the sculpted expressions. The group turns and springs back on impact.
shadow=ball('31562e',(1.25,.86,.013),(.4,.5,.04))
marks=[(ball('ffcf38',(0,0,0),(.01,)*3),ball('fff8c8',(0,0,0),(.01,)*3)) for i in range(4)]
dirt=[ball(rng.choice(['b27539','edca83','86b23c']),(0,0,0),(.05,)*3) for i in range(22)]
def ease(a,b,t):
 u=max(0,min(1,(t-a)/(b-a)))
 return u*u*(3-2*u)
def anim(f):
 t=(f-1)/60
 d=t-1.58
 pose(SimpleNamespace(frame_current=1+min(t,.9756)*61.5))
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
  if i in bends:
   bends[i].value=bends[i].value*(1-watch)+side*.55*sin(15*hit)*math.exp(-4*hit)+.23*kick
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
  o.scale.z*=1-.16*settle+.12*shock
  o.scale.y*=1-.08*shock+.06*settle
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
 fall=1-min(1,max(0,(t-.85)/.73))**2
 smash=bell(1.675,.089)
 recover=bell(1.89,.124)
 tug=.57*bell(2.72,.087)+bell(3.19,.16)
 grab=ease(2.16,2.51,t)*(1-ease(3.33,3.54,t))
 hop=sin(pi*min(1,free/.47))
 lift=ease(3.31,3.65,t)
 strain=grab*(.75+.25*sin(t*44))
 coat.location=(1.25,.86+.18*fall+.028*grab+.09*kick,.03+fall*5.3+.26*hop)
 coat.scale=(1.16+.12*smash,1.16+.14*smash,1.16-.34*smash+.08*recover-.15*grab-.1*bell(3.86,.08))
 coat.rotation_euler=(.44*fall+.14*grab-.17*kick,.05+.36*smash-.13*recover+.34*grab-.2*tug-.33*kick,.2*sin(7*fall)-.22*grab+.22*lift)
 head.rotation_euler=(.16*sin(t*6)*fall-.26*kick+.14*bell(4.39,.15),.25*bell(1.72,.1)-.23*recover-.17-.15*grab-.23*kick,.31*bell(2.04,.14)-.12*grab-.34*bell(4.09,.18)-.17*ease(4.13,4.38,t))
 hat.location=(0,0,.29+.16*bell(1.86,.13)+.12*bell(3.73,.14))
 hat.rotation_euler=(.23*bell(1.94,.18)+.18*kick,-.36*grab+.13*smash-.17*bell(3.77,.14),.07*lift)
 bloom=ease(3.88,4.34,t)
 look=bell(4.21,.24)
 head.rotation_euler.z+=.68*look
 head.rotation_euler.x-=.24*look
 grin=ease(3.37,3.71,t)
 mouth.location=(.394,0,-.035)
 mouth.scale=(.028,.035+.052*grin,.012+.04*grin+.032*recover)
 tongue.location=(.418,0,-.053);tongue.scale=(.01*grin,.043*grin,.017*grin)
 for n,(eye,glint,brow) in enumerate(eyes):
  k=n*2-1
  openeye=1-.95*bell(1.64,.11)-.77*strain-.94*bell(3.85,.055)+.45*hop-(.98*bell(4.71,.092) if n==0 else 0)
  eye.location=(.299,k*.127+.024*look,.216);eye.scale=(.045,.052,.066*openeye)
  glint.location=(.338,k*.127-.012+.024*look,.216+.02*openeye);glint.scale=(.014,.014,.014*openeye)
  brow.location=(.3,k*.12,.312-.031*strain+.022*hop+.038*look*n);brow.scale=(.025,.072,.019);brow.rotation_euler.x=k*(.41*strain-.28*hop+.32*look)
 shadow.scale=(.41*(1-fall),.52*(1-fall),.024)
 from mathutils import Matrix
 R=coat.rotation_euler.to_matrix()
 spade.location=Vector((1.91,.105,.875+.04*tug)).lerp(Vector((1.67,.23,1.01+.23*hop+.19*kick)),lift)
 spade.scale=(ease(1.51,1.63,t),)*3
 spade.rotation_euler=(Matrix.Rotation(-2.21*lift+.29*kick+.05*strain,3,'X') @ Matrix.Rotation(1.57,3,'Z')).to_euler()
 for j,o in enumerate(limbs):
  side=-1 if j<2 else 1
  if j%2:
   o.location=coat.location+Vector((.04,side*(.2+.09*smash),.45+.07*side*hop))
   o.rotation_euler=(side*.26*fall,side*(.92*fall+.61*hop),side*.18)
   o.scale=(1.16,)*3
  else:
   shoulder=coat.location+R@Vector((0,.32*side,.74*coat.scale.z))
   reach=ease(2.0,2.48,t) if side<0 else 0
   hand=shoulder+Vector((.23,side*(.21+.24*fall+.27*hop),-.31+.74*fall+.6*hop+.19*recover))
   hand=hand.lerp(spade.location+Vector((0,0,-.017)),reach)
   if side>0:
    hand+=Vector((-.24,.31,.29+.12*tug))*grab
    hand+=Vector((.26,.23,.51))*ease(3.62,3.99,t)
    base=hand+Vector((0,0,.07))
    pop=bloom+.19*bell(4.37,.074)
    for m,b in enumerate(sprig):
     b.location=base.copy()
     b.scale=(.01*pop,)*3
     if m==0:
      b.location.z+=.23*pop;b.scale=(.03*pop,.03*pop,.25*pop)
     elif m<3:
      sign=2*m-3
      b.location+=Vector((0,.12*sign,.19+.06*m))*pop
      b.scale=(.067*pop,.165*pop,.068*pop);b.rotation_euler.x=sign*(.45+.23*sin(12*t))
     elif m<11:
      a=(m-4)*tau/7
      b.location+=Vector((.055 if m==3 else 0,0,.50))*pop
      b.scale=(.09*pop,)*3
      if m>3:
       b.location+=Vector((0,cos(a),sin(a)))*.13*pop
       b.scale=(.054*pop,.106*pop,.061*pop);b.rotation_euler.x=a
     else:
      u=ease(4.21+.022*(m%3),4.91,t)
      b.location+=Vector((.06,.49*cos(m*2.4)*u,.5+.49*sin(m*2.4)*u+.15*u))
      b.scale=(.022*sin(pi*u),)*2+(.055*sin(pi*u),)
   o.location=shoulder;o.rotation_euler=(hand-shoulder).to_track_quat('Z','Y').to_euler()
   o.scale=(1.1,1.1,(hand-shoulder).length/.34)
   gloves[j//2].location=hand
   gloves[j//2].rotation_euler=o.rotation_euler
 for j,o in enumerate(dirt):
  u=min(1,hit/(.45+.08*(j%4)))
  o.location=(1.25+cos(j*2.4)*u,.86+1.4*sin(j*2.4)*u,.08+u*(1-u)*(2+j%4))
  o.scale=(.078*sin(pi*u),)*3
for part in extras:
 for poly in part.data.polygons:poly.use_smooth=True
s.display.render_aa='8'
s.render.resolution_x=1024;s.render.resolution_y=576
s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=89
s.render.filepath=str(out/'land_')
s.frame_start=1;s.frame_end=330;s.render.fps=60;s.render.fps_base=1;s.frame_step=1
for f in range(1,331):
 anim(f)
 key_bends(f)
 for ob in [cam,coat,spade,shadow]+extras+limbs+dirt+[o for pair in marks for o in pair]+[o[0] for o in roots+shadows+motes]:
  for attr in ('location','scale','rotation_euler'):ob.keyframe_insert(data_path=attr,frame=f)
 cam.data.keyframe_insert(data_path='ortho_scale',frame=f)
bpy.ops.render.render(animation=True)
