from pathlib import Path
exec(Path(__file__).with_name('grove_motion.py').read_text().split('for i in range(256):')[0])
for key,rgba in [('bark',(.28,.085,.014,1)),('loam',(.12,.043,.014,1)),('root',(.7,.34,.085,1))]:
 m=bpy.data.materials.new(key);m.use_nodes=True
 m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=rgba
 mats.append(m)
for i in range(64):
 center=Vector((2*(i%8)-7,7-2*(i//8),0))
 u=(i%32)/31;up=i<32
 h=(sin(min(1,u*1.38)*pi*.5) if up else max(0,1-u*1.52)**2)
 for j in range(-3,4):
  k=.16*j
  rings=[]
  for n in range(13):
   fraction=n/12
   r=.041*(1-.95*fraction)
   x=k*(.3+fraction*.61)+.053*sin(8*fraction+2*j+u*4)*fraction
   rings.append((h*.61*(1-fraction*.91),r,r,0,x))
  if h>.025:shape((0,0,0),(0,0,0),rings,7,[18]*6+[16])
 for j in range(19):
  t=(u if up else (u-.33)*1.5)-.032*(j%4)
  if 0<t<1:
   x=(-1)**j*(.06+(.47+.27*sin(j*23)**2)*t)
   y=(.15+.24*sin(5*j)**2)*sin(pi*t)+.11*cos(j*47)*t
   r=(.047+.024*cos(j*5))*sin(t*pi)**.65
   bead(x,y,.12,r,16+j%2)
   if j%4==1:petal((x,y,.18),j+t*7,r*3,r*1.2,[3,4],.31,.58,True)
scene.render.resolution_x=scene.render.resolution_y=1024
render('T_RootMotion',8)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'RootMotion.blend'))
