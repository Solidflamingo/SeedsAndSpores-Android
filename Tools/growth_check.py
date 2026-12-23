"""Run in Nursery.blend. Measure the shell first, then verify full model growth."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Tools'))
from bloom_tiers import tiers
data=json.loads((root/'Content/Data/Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))
d=data['towers']
s=bpy.context.scene
for o in s.objects:
 o.hide_render=True
 if o.name.startswith('SM_Crown'):
  o.rotation_euler=(0,0,-.08)
  o.scale=(1,1,1)
bpy.context.view_layer.update()
sizes={}
def dims(k):
 x,y,z=s.objects['SM_Crown'+k].dimensions
 return max(x,y)*100,z*100
def place(k,a,row,i):
 x,z=dims(k)
 sizes[k]=(x*a,z*a)
 o=s.objects['SM_Crown'+k]
 o.hide_render=False
 o.scale=(a,)*3
 o.location=(0,[-6.5,-4.7,-2.6,-.14,2.81,6.3][i],-row*4.36-min(v.co.z for v in o.data.vertices)*a)
for row,f in enumerate(['Emerald','Ruby','Sapphire','Aquamarine','Topaz','Diamond','Amethyst','Opal']):
 prev=(0,0)
 for i,g in enumerate('Chipped Flawed Normal Flawless Perfect Great'.split()):
  k=next(k for k,v in d.items() if v['grade']==g and v['family']==f)
  x,z=dims(k)
  # Match core shell diameters in grove_seeds.growing_seed, independent of leaf span.
  a=[39,57,78,103,134,166][i]/[58,68,78,86,96,90][i]
  a=max(a,prev[0]*1.105/x,prev[1]*1.105/z)
  place(k,a,row,i);prev=sizes[k]
  print(f,g,round(x*a),round(z*a),round(a*[58,68,78,86,96,90][i]))
for k,t in sorted(tiers.items(),key=lambda p:p[1]):
 if k.startswith('n') and k!='n00H':continue
 x,z=dims(k)
 w=[149,163,181,202,222,246,267,287,309,333,358,385][t]
 h=[183,203,228,259,289,323,352,383,416,453,490,529][t]
 a=math.sqrt(w*h/(x*z))
 for link in data['upgrade_links']:
  if link['target']==k and link['source'] in sizes:
   px,pz=sizes[link['source']]
   a=max(a,px*1.04/x,pz*1.04/z)
 sizes[k]=(a*x,a*z)
assert len(sizes)==107
(root/'Source/SeedsAndSpores/Private/SeedSporeGrowth.inl').write_bytes(('// Generated in Blender by Tools/growth_check.py\n'+''.join('    {TEXT("%s"),%.4ff},\n'%(k,x) for k,(x,z) in sorted(sizes.items()))).encode())
bpy.ops.object.camera_add(location=(12,0,-13.7))
cam=s.camera=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=35
cam.rotation_euler=(Vector((0,0,-13.7))-cam.location).to_track_quat('-Z','Y').to_euler()
s.render.engine='BLENDER_WORKBENCH'
sh=s.display.shading
sh.light='STUDIO';sh.studio_light='paint.sl';sh.color_type='MATERIAL'
sh.show_cavity=True;sh.cavity_type='BOTH'
s.world.color=(.013,.056,.044)
s.render.film_transparent=False
s.view_settings.view_transform='Standard'
s.render.resolution_x=1550;s.render.resolution_y=3200;s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.render.filepath=str(root.parent/'Previews'/'Growth109.png')
bpy.ops.render.render(write_still=True)
