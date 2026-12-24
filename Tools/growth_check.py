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
# Bake a uniform width and a screen-centering offset for each playable crown.
# Coordinates here are fractions of a tile. The camera sees the +X side of the FBX.
from math import sqrt, tan, radians, sin, cos
cot=1/tan(radians(51))
limits={}
for k in d:
 if k.startswith('n') and k!='n00H':continue
 verts=[tuple(v.co) for v in s.objects['SM_Crown'+k].data.vertices]
 width,z=[max(p[i] for p in verts)-min(p[i] for p in verts) for i in (0,2)]
 width=max(width,max(p[1] for p in verts)-min(p[1] for p in verts))
 radius=max(math.hypot(x,y) for x,y,h in verts)
 # Sample both sides of the idle yaw range. Allow some margin for breathing.
 poses=[(cos(radians(a)),sin(radians(a))) for a in (-17,-10,10,17)]
 top=max(h*cot-x*c-y*b for c,b in poses for x,y,h in verts)
 bottom=max(x*c+y*b-h*cot for c,b in poses for x,y,h in verts)
 height=top+bottom
 limits[k]=(width,z,top,bottom,min(.47/radius,1.145/height,.96/top,1.13/z))
sizes={}
def fit(k,target,successors,seed=False):
 width,z,top,bottom,cap=limits[k]
 scale=min(cap,target/sqrt(width*z))
 # Keep the perceived size increasing even when a flower opens sideways.
 for successor in successors:
  w,h,_=sizes[successor]
  scale=min(scale,sqrt(w*h/(width*z))/(1.105 if seed else 1.032))
  if seed: scale=min(scale,w/(width*(1.19 if d[k]["grade"]=="Chipped" else 1.105)),h/(z*1.015))
 shift=max(0,min(.32, .5*(top-bottom)*scale))
 assert top*scale-shift<=.645 and bottom*scale+shift<=.575,k
 sizes[k]=(width*scale,z*scale,shift)
grades='Chipped Flawed Normal Flawless Perfect Great'.split()
for family in sorted({v['family'] for v in d.values() if v['family']}):
 nxt=[]
 for g,target in reversed(list(zip(grades,[.325,.455,.565,.685,.815,.96]))):
  k=next(k for k,v in d.items() if v['grade']==g and v['family']==family)
  fit(k,target,nxt,True)
  nxt=[k]
for k,t in sorted(tiers.items(),key=lambda p:-p[1]):
 if k not in limits: continue
 fit(k,.685+.029*t,[r['target'] for r in data['upgrade_links'] if r['source']==k and r['target'] in limits])
assert len(sizes)==107
dest=root/'Source/SeedsAndSpores/Private/SeedSporeGrowth.inl'
dest.write_bytes(('// Blender Tools/growth_check.py. Uniform width and forward offset in tiles.\n'+''.join(
 '    {TEXT("%s"),{%.6ff,%.6ff}},\n'%(k,w,shift) for k,(w,h,shift) in sorted(sizes.items()))).encode())
print('Fitted',len(sizes),'crowns. Smallest hybrid:',min((w*h,k) for k,(w,h,_) in sizes.items() if k in tiers))
# Contact sheet scale at the in-game 51 degree view, independent of portrait crop.
visual={}
for k,(w,z,shift) in sizes.items():
    vs=[v.co for v in s.objects['SM_Crown'+k].data.vertices]
    values=[v.z*cos(radians(51))-v.x*sin(radians(51)) for v in vs]
    width=max(v.y for v in vs)-min(v.y for v in vs)
    scale=w/limits[k][0]
    visual[k]=[scale*width,scale*(max(values)-min(values)),z]
(root/'Saved/GroveSize.json').write_text(json.dumps(visual))
if '--fit-only' in sys.argv: sys.exit(0)
gallery={}
def dims(k):
 x,y,z=s.objects['SM_Crown'+k].dimensions
 return max(x,y)*100,z*100
def place(k,a,row,i):
 x,z=dims(k)
 gallery[k]=(x*a,z*a)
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
  place(k,a,row,i);prev=gallery[k]
  print(f,g,round(x*a),round(z*a),round(a*[58,68,78,86,96,90][i]))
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
