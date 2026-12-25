"""First Light. A potting bench in the morning sun. Run in Blender 5.3 with -- preview or -- movie."""
from pathlib import Path
tools=Path(__file__).resolve().parent
base=(tools/'lantern_orchard.py').read_text()
exec(base.split('bpy.ops.object.camera_add')[0].replace("'Orchard'","'FirstLight'"))
bpy.data.objects.remove(spade,do_unlink=True)
s.render.image_settings.quality=88
s.render.filepath=str(out/'dawn_')
s.render.engine='BLENDER_EEVEE'
s.eevee.taa_render_samples=36
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.view_settings.exposure=.3
s.world=bpy.data.worlds.new('Sky')
s.world.color=(.22,.32,.48)
bpy.ops.object.camera_add()
cam=s.camera=bpy.context.object
cam.data.lens=45
cam.data.dof.use_dof=True
cam.data.dof.aperture_fstop=.42
cam.data.dof.aperture_blades=7
def area(pos,power,size,hue,at=(0,.96,1)):
 bpy.ops.object.light_add(type='AREA',location=pos)
 light=bpy.context.object
 light.data.energy=power;light.data.shape='DISK';light.data.size=size;light.data.color=hue
 light.rotation_euler=(Vector(at)-light.location).to_track_quat('-Z','Y').to_euler()
area((3,-1.4,3.5),249,3,(1,.85,.62))
area((1.6,3,1.8),102,2.3,(.46,.75,1))
area((-2,-1,3.85),650,2.25,(1,.77,.29))
area((-2,3,2.7),310,1.8,(.4,1,.86))
def curve(c,pts,w,par=None):
 d=bpy.data.curves.new('Vine','CURVE');d.dimensions='3D';d.resolution_u=6;d.bevel_depth=w;d.bevel_resolution=2
 q=d.splines.new('BEZIER');q.bezier_points.add(len(pts)-1)
 for v,p in zip(q.bezier_points,pts):
  v.co=p;v.handle_left_type=v.handle_right_type='AUTO'
 o=bpy.data.objects.new('Vine',d);s.collection.objects.link(o);d.materials.append(mat(c));o.parent=par
 return o
def leaf(c,p,size,angle,par=None,rib=True):
 o=group('Folded leaf',p,par)
 verts=[];faces=[]
 for j in range(10):
  t=j/9;w=sin(t*pi)**.76*(1.25-.57*t)*.27
  for k in (-1,0,1):verts.append((t*.21+.105*sin(t*pi)-.036*abs(k),w*k,t))
  if j:
   for k in (0,1):
    a=(j-1)*3+k;faces.append((a,a+1,a+4,a+3))
 mesh=bpy.data.meshes.new('Blade');mesh.from_pydata(verts,[],faces);mesh.update()
 for f in mesh.polygons:f.use_smooth=True
 blade=bpy.data.objects.new('Blade',mesh);s.collection.objects.link(blade);blade.parent=o;mesh.materials.append(mat(c))
 if rib:curve('b5db54',[(.006,0,0),(.112,0,.22),(.21,0,.5),(.246,0,.79)],.009,o)
 o.rotation_euler=(angle,r(-.45,.32),r(-.8,.8));o.scale=(size,)*3
 return o
# Sun breaking through a vaulted woodland. Layered trunks and foliage at different focus distances.
ball('ffe9a2',(-14,-1,2),(1,20,12))
for depth in range(3):
 x=-10+depth*3.1
 for j in range(14):
  y=-7+j*1.05+r(-.4,.4)
  if -1.9<y<.45 and j%2:continue
  col=['9abd89','598e79','385d57'][depth]
  curve(col,[(x,y,-2),(x+.15,y+.3,1),(x,y+r(-1.2,1.2),6)],r(.16,.46))
 for j in range(75):
  y=r(-7,7);z=r(-1,5)
  if z>1 and z<3.4 and -1.8<y<.45:continue
  c=pick([('d2e779','8acd88','cdeaa0'),('68aa63','94cf58','448c70'),('185853','146762','388245')][depth])
  ball(c,(x+r(-.65,.6),y,z),(.65,r(.36,1.22),r(.36,.77)))
for j in range(128):
 x=r(-6.2,-2.35);y=r(-5,4.5);z=r(.1,3.25)
 ball(pick(('fff5af','ffdd75','e7ff9f')),(x,y,z),(r(.014,.076),)*3)
for j in range(96):
 x=r(-2.5,-1.1);y=r(-4,4)
 leaf(pick(('196557','219369','8bbf34','34884e')),(x,y,-.22),r(.58,1.33),r(-.95,.95),rib=False)
for i in range(3):
 y=[-2.47,2.54,3.2][i]
 curve('583646',[(-1.5,y,-1),(-1.42,y+.21,1.72),(-1.69,y-.42,4.9)],.33)
for j in range(86):
 y=r(-4.1,4.1)
 leaf(pick(('174f4a','37723e','5c9124','a8d447')),(-1.4,y,2.9+.3*cos(y*1.7)),r(.38,.94),pi+r(-1,1),rib=False)
# A hand turned earthenware flower pot with a rolled lip and painted slip.
def lathe(name,x,y,z,profile,colors):
 verts=[];faces=[]
 for j,(radius,h) in enumerate(profile):
  for k in range(64):
   a=tau*k/64
   verts.append((x+radius*cos(a),y+radius*sin(a),z+h))
   if j:
    b=(j-1)*64;f=b+k;l=b+(k+1)%64
    faces.append((f,l,l+64,f+64))
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
 o=bpy.data.objects.new(name,mesh);s.collection.objects.link(o)
 for col in colors:mesh.materials.append(mat(col))
 for f in mesh.polygons:f.material_index=f.index//64;f.use_smooth=True
def pot(x,y,z,w):
 lathe('Terracotta',x,y,z,[(a*w,b*w) for a,b in [(.58,0),(.68,.09),(.83,.68),(.86,.77),(.96,.78),(1,.84),(1,.98),(.95,1.03),(.84,1.02),(.81,.87)]],
 ['743829','c5532c','ffe18a','a93f24','d77939','d45b30','ff9a4b','dc743b','7a3322'])
 ball('482132',(x,y,z+w*.91),(w*.82,w*.82,.04))
 for j in range(52):
  a=r(0,tau);d=r(.08,.78)*w
  ball(pick(('744334','472537','9f6248')),(x+d*cos(a),y+d*sin(a),z+w*.946),(.024,.021,.022))
 for j in range(14):
  a=tau*j/14
  ball('ffba65',(x+.77*w*cos(a),y+.77*w*sin(a),z+.455*w),(.021,.021,.021))
for j in range(6):
 bpy.ops.mesh.primitive_cube_add(size=1,location=(.514+j*.295,0,.087))
 p=bpy.context.object;p.dimensions=(.291,6,.144);bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 p.data.materials.append(mat(pick(('784130','985332','ad6840'))))
 b=p.modifiers.new('Worn edge','BEVEL');b.width=.012;b.segments=3
pot(.86,.28,.16,.318)
pot(.81,1.89,.16,.365)
pot(.54,-.68,.16,.288)
for j in range(4):
 y=[-.49,2.17,1.03,-1][j]
 for k in range(7):leaf(pick(('379749','8cb429','45b952','228367')),(1.27,y,.162),r(.13,.33),r(-1.6,1.6))
# The actual characters, without tile plinths, in the same swatches as gameplay.
cast=['h03T','h005','h001','h03X','h00A','e004']
with bpy.data.libraries.load(str(root/'Source'/'Nursery.blend')) as (src,dst):
 dst.objects=['SM_Crown'+k for k in cast]
pal=(root/'Exports'/'Nursery'/'palette.txt').read_text().split()
def actor(obj,pos,h,angle=0):
 s.collection.objects.link(obj);obj.hide_render=False;obj.hide_viewport=False;obj.hide_set(False)
 mesh=obj.data;mesh.materials.clear()
 inds={}
 for f in mesh.polygons:
  u,v=mesh.uv_layers[0].data[f.loop_start].uv
  ix=int(u*16)+16*int((1-v)*16)
  c=pal[ix]
  if c not in inds:inds[c]=len(inds);mesh.materials.append(mat(c))
  f.material_index=inds[c];f.use_smooth=True
 lo=min(v.co.z for v in mesh.vertices)
 for v in mesh.vertices:v.co.z-=lo
 sc=h/max(v.co.z for v in mesh.vertices)
 obj.location=pos;obj.rotation_euler=(0,0,angle);obj.scale=(sc,)*3
 return obj,Vector(pos),sc,angle
actors=[actor(o,*layout) for o,layout in zip(dst.objects,[
 ((.86,.28,.49),.485,.14),((1.015,1.295,.162),.402,-.29),((1.12,-.164,.16),.407,.31),((.81,1.89,.519),.94,-.42),((.54,-.68,.452),.52,.12),((-.76,-1.05,.15),2.18,.29)])]
particles=[]
breeze=[]
for k in range(37):
 y=pick([r(-2.8,-.83),r(1.76,3.4)])
 x=r(-1.1,-.3);h=r(.25,1.29)
 curve('6caf36',[(x,y,.07),(x,y-.09,h*.65),(x,y,h)],.012)
 l=group('Cosmos',(x,y,h))
 c=pick(['fff7e6','ffad19','ff7391','fff3ac'])
 for i in range(8):
  a=i*tau/8
  ball(c,(0,cos(a)*.104,sin(a)*.104),(.036,.095,.048),a,l)
 ball('ffa61b',(.042,0,0),(.036,.054,.054),0,l)
 l.rotation_euler=(r(-.5,.5),r(-.65,-.1),r(-.74,.74))
 l.scale=(r(.33,.88),)*3;breeze.append((l,l.rotation_euler.x))
for j in range(34):
 particles.append(ball(pick(('fff5af','ffdd75','e7ff9f')),(0,0,0),(.009,)*3))
bpy.ops.object.light_add(type='POINT',location=(.97,.28,.86))
light=bpy.context.object
light.data.color=(.11,1,.63);light.data.shadow_soft_size=.32
for c,m in mats.items():
 rgb=m.diffuse_color
 m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF')
 p.inputs['Base Color'].default_value=rgb
 p.inputs['Roughness'].default_value=.49 if c not in ('29191f','25182b') else .21
 if c in ('784130','985332','ad6840','583646','d45b30','c5532c','743829'):
  nodes=m.node_tree.nodes;wires=m.node_tree.links
  t=nodes.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=29;t.inputs['Detail'].default_value=3
  mp=nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(2,.11,1) if c in ('784130','985332','ad6840') else (1,1,.48)
  uv=nodes.new('ShaderNodeTexCoord');wires.new(uv.outputs['Generated'],mp.inputs[0]);wires.new(mp.outputs[0],t.inputs[0])
  ramp=nodes.new('ShaderNodeValToRGB');ramp.color_ramp.elements[0].color=tuple(.56*v for v in rgb[:3])+(1,);ramp.color_ramp.elements[1].color=tuple(1.31*v for v in rgb[:3])+(1,)
  wires.new(t.outputs[0],ramp.inputs[0]);wires.new(ramp.outputs[0],p.inputs['Base Color'])
  bump=nodes.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.17;bump.inputs['Distance'].default_value=.008
  wires.new(t.outputs[0],bump.inputs['Height']);wires.new(bump.outputs[0],p.inputs['Normal'])
 if c in ('fff5af','ffdd75','e7ff9f','ffe9a2'):
  p.inputs['Emission Color'].default_value=rgb
  p.inputs['Emission Strength'].default_value=5 if c!='ffe9a2' else 1.35
def ease(a,b,t):
 v=max(0,min(1,(t-a)/(b-a)));return v*v*(3-2*v)
def pose(f):
 t=(f-1)/60;u=t*tau/12
 def pulse(t0,w):return exp(-((t-t0)/w)**2)
 magic=ease(1.65,4.06,t)-ease(7.22,9.75,t)
 watch=ease(.4,1.85,t)-ease(9.38,11.5,t)
 reach=ease(.54,2.15,t)-ease(8.88,10.84,t)
 lead=ease(1.55,3.38,t)-ease(7.09,9.59,t)
 joy=pulse(4.33,.48)+pulse(6.99,.48)
 laugh=pulse(9.96,.64)*sin(t*14)
 cam.location=(6.94-.26*magic,.42*sin(u),1.57+.18*cos(u))
 focus=Vector((.52,.065+.13*magic,1.028+.034*magic))
 cam.rotation_euler=(focus-cam.location).to_track_quat('-Z','Y').to_euler()
 cam.data.dof.focus_distance=(focus-cam.location).length
 breath=sin(u*3)
 coat.location=(-.205,.997-.06*watch,-.194+.02*breath-.105*reach+.11*lead+.043*laugh)
 coat.scale=(1.33,)*3
 coat.rotation_euler=(.04*sin(2*u)+.085*watch,.079+.149*reach-.152*lead-.04*joy,-.38-.11*watch+.039*sin(2*u))
 head.rotation_euler=(.053*sin(u*3)-.166*joy,.027+.239*watch-.31*magic+.05*laugh+.026*breath,.27-.46*watch+.09*sin(2*u))
 hat.location=(0,0,.306+.022*laugh+.045*joy);hat.rotation_euler=(.022*breath,-.121+.018*breath-.086*joy,.024*sin(3*u))
 grin=.53+.49*magic+.17*laugh
 mouth.location=(.395,0,-.042);mouth.scale=(.023,.046+.048*grin,.020+.027*grin)
 tongue.location=(.414,0,-.064);tongue.scale=(.012,.031*grin,.016*grin)
 for n,(eye,glint,brow) in enumerate(eyes):
  k=n*2-1
  blink=max(.04,1-.99*sum(pulse(at,.073) for at in (.83,2.44,4.02,7.62,9.68,10.02,11.5)))
  eye.location=(.28,k*.127-.018*watch,.213+.011*joy);eye.scale=(.045,.052,.069*blink)
  glint.location=eye.location+Vector((.04,-.012,.023*blink));glint.scale=(.014,.014,.014*blink)
  brow.location=(.27,k*.118,.308+.019*watch+.044*joy*n);brow.scale=(.026,.072,.019);brow.rotation_euler.x=k*(-.04+.12*joy)
 R=coat.rotation_euler.to_matrix()
 for j,o in enumerate(limbs):
  side=-1 if j<2 else 1
  if j%2:
   o.location=(-.235,.96+.22*side,.26);o.rotation_euler=(0,0,side*.2-.32);o.scale=(1.29,)*3;continue
  shoulder=coat.location+R@Vector((0,.407*side,.956))
  if side<0: hand=Vector((.406+.114*reach+.293*lead,-.057-.16*reach+.345*lead+.12*sin(2*u)*lead,.42+.13*reach+.415*lead+.080*sin(4*u)*lead+.02*breath))
  else:hand=Vector((.59+.093*reach,1.479-.103*reach,.394+.036*breath+.115*joy))
  if side<0:
   cradle=ease(2.2,3.99,t)-ease(7.28,9.06,t)
   hover=Vector((.82+.058*cos(3*u),.123+.123*sin(2*u),.49+magic*(.627+.115*sin(4*u))-.153))
   hand=hand.lerp(hover,cradle)
  v=hand-shoulder
  o.location=shoulder;o.scale=(1.24,1.24,v.length/.33);o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
  glove=gloves[j//2];glove.location=hand;glove.scale=(1.39,)*3;glove.rotation_euler=o.rotation_euler
 for i,(o,p,sc,a) in enumerate(actors):
  p=p.copy()
  lean=.034*sin(3*u+i*1.9)
  if i==0:
   p.z+=magic*(.627+.115*sin(4*u))+.013*(1+sin(5*u))
   p.y+=magic*(-.157+.123*sin(2*u))
   p.x+=magic*(.058*cos(3*u))
   lean+=.118*sin(4*u)*magic
   a+=tau*ease(4.36,6.72,t)+.12*magic
  if i in (1,2,4):
   hop=pulse(2.96+.39*i,.19)+pulse(8.51+.17*i,.23)
   p.z+=.116*hop
   lean+=.153*hop*(-1)**i
  o.location=p;o.rotation_euler=(lean,-.069+.048*sin(4*u+i),a+.072*sin(3*u+i))
  v=.024*sin(4*u+i)+(.076*magic if not i else 0)
  o.scale=(sc*(1-.3*v),sc*(1-.3*v),sc*(1+v))
 light.data.energy=1.1+magic*5.3+.85*sin(u*5)
 light.location=(.99,.24,.72+.33*magic)
 for j,(o,angle) in enumerate(breeze):o.rotation_euler.x=angle+.21*sin(3*u+o.location.y*1.8)+.06*cos(u*6+j)
 for j,o in enumerate(particles):
  a=j*2.4+u*(2+j%3);d=.23+.16*sin(j*41)**2
  w=(j*.618033+t/4)%1
  o.location=(.82+cos(a)*d,.26+sin(a)*d-.08*magic,.48+w*(.62+magic*.79))
  o.scale=(.009*sin(pi*w)**2*(.38+.74*magic),)*3
if 'preview' in sys.argv:
 for f in [1,288,414]:
  pose(f);s.render.filepath=str(out/f'test{f}.jpg');bpy.ops.render.render(write_still=True)
else:
 moving=[*[v[0] for v in breeze],cam,coat,head,hat,mouth,tongue,*[a for eye in eyes for a in eye],*limbs,*gloves,*particles,*[v[0] for v in actors],light]
 for f in range(1,722,2):
  pose(f)
  for o in moving:
   for k in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=k,frame=f)
  cam.data.dof.keyframe_insert(data_path='focus_distance',frame=f)
  light.data.keyframe_insert(data_path='energy',frame=f)
 s.frame_set(1)
 bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'FirstLight.blend'),compress=True)
 bpy.ops.render.render(animation=True)
