"""Run in Nursery.blend. Measure the shell first, then verify full model growth."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Tools'))
from bloom_tiers import tiers
from crown_profiles import profiles
data=json.loads((root/'Content/Data/Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))
d=data['towers']
s=bpy.context.scene
for o in s.objects:
 o.hide_render=True
 if o.name.startswith('SM_Crown'):
  o.rotation_euler=(0,0,-.08)
  o.scale=(1,1,1)
bpy.context.view_layer.update()
# Project each Blender mesh with the 77 degree world yaw and the original 51 degree sizing reference
# and the full idle sway. Size the crown independently of the pot, without stretching.
from math import sqrt, radians, sin, cos
pitch=radians(51)
tall=set('h01O h02U h016 h05E h029 e006 h01B h02W h05D h01N h05B h052 h040 h019 h058 h02Q h05F h050 h051 hatw h04U h05G h02R'.split())
limits={}
grades='Chipped Flawed Normal Flawless Perfect Great'.split()
for k,u in d.items():
 if k.startswith('n') and k!='n00H':continue
 verts=[tuple(v.co) for v in s.objects['SM_Crown'+k].data.vertices]
 width,depth,z=[max(p[i] for p in verts)-min(p[i] for p in verts) for i in (0,1,2)]
 def project(yaw):
  c,b=cos(radians(yaw)),sin(radians(yaw))
  xs=[x*b+y*c for x,y,h in verts]
  ys=[h/math.tan(pitch)-(x*c-y*b) for x,y,h in verts]
  return max(xs)-min(xs),max(ys),-min(ys),max(max(xs),-min(xs))
 w,t,b,_=project(13)
 h=t+b
 poses=[project(a) for a in (9,13,17)]
 side=max(p[3] for p in poses)
 seed=bool(u['family'])
 # The upper leaves may rise above the bed. Keep the lower rim clear.
 cap=min((.493 if seed else .507)/side,(1.09 if k=="h030" else 1.06 if k=="h04V" else .97 if seed else 1.02)/h,
         (1.17 if seed else 1.35)/z)
 if k in tall:cap=min(.635/side,1.24/h,1.86/z)
 limits[k]=(max(width,depth),z,w,h,t,b,cap)
# Give every plant reached through an Ancient upgrade enough room for that
# lineage. A small end form would otherwise shrink every earlier stage.
legacy={k for k,r in d.items() if r['grade']=='Great'}
while True:
 more={l['target'] for l in data['upgrade_links'] if l['source'] in legacy}-legacy
 if not more:break
 legacy.update(more)
sizes={}
def fit(k,scale):
 width,z,w,h,top,bottom,cap=limits[k]
 height=(14 if d[k]['family'] else 12)/128
 shift=max(0,min(.30 if k in tall else .39,(top-bottom)*scale*.5+height/math.tan(pitch)-.085,
                       .40+height/math.tan(pitch)-bottom*scale))
 sizes[k]=(width*scale,z*scale,shift)
 return w*scale,h*scale,z*scale
visual={}
# Size the visible crown, independently of the circular bed or square planter.
# Increase each form uniformly. Reserve a little overhang for mature canopies.
for k in limits:
 width,z,pw,ph,top,bottom,cap=limits[k]
 if d[k]['family']:
  tier=grades.index(d[k]['grade'])
  target=(.468,.595,.868,1.04,1.51,2.16)[tier]
  # Ancient canopies spread over neighbouring beds. The root stays on its tile.
  capw,caph,capz=(1.64,2.85,3.05) if tier==5 else (1.25,2.18,2.34)
  scale=min(target/sqrt(pw*ph),capw/pw,caph/ph,capz/z)
 else:
  t=tiers[k]
  # Keep the starter recipes compact and grow the larger, late upgrades.
  boost=1. if k in {'h01A','h02O','h03X','h016'} else 1.145+.024*t
  if k in legacy:boost*=1.135
  target=(1.16+.028*t)*boost
  scale=min(target/sqrt(pw*ph),min(1.91 if k in legacy else 1.76,1.33*boost)/pw,1.94*boost/ph,2.26*boost/z)
 visual[k]=fit(k,scale)
# Work backwards through upgrades to guarantee readable progression even when
# the next form is tall and narrow. Compare silhouette envelopes in camera space.
edges=[(l['source'],l['target'],1.03) for l in data['upgrade_links']]
for family in sorted({u['family'] for u in d.values() if u['family']}):
 q=[next(k for k,t in d.items() if t['family']==family and t['grade']==g) for g in grades]
 edges.extend((x,y,1.25 if y==q[-1] else 1.164) for x,y in zip(q,q[1:]))
def span(k):return sqrt(visual[k][0]*visual[k][1])
for i in range(len(sizes)):
 changed=False
 for k,j,m in edges:
  ratio=span(j)/(m*span(k))
  if d[k]['family'] and d[j]['family']:
   ratio=min(ratio,visual[j][2]/(visual[k][2]*1.07),visual[j][0]/(visual[k][0]*1.045))
  if ratio<.999999:
   visual[k]=fit(k,sizes[k][0]/limits[k][0]*ratio)
   changed=True
 if not changed:break
assert len(sizes)==107
def footprint(k):
 w,h,_=visual[k]
 return w*h
for family in {u['family'] for u in d.values() if u['family']}:
 sequence=[next(k for k,u in d.items() if u['family']==family and u['grade']==g) for g in grades]
 for a,b in zip(sequence,sequence[1:]):
  assert footprint(b)>1.21*footprint(a),(a,b)
  assert visual[b][2]>visual[a][2],('Height regression',a,b)
for link in data['upgrade_links']:
 a,b=link['source'],link['target']
 assert footprint(b)>1.05*footprint(a),(a,b)
print('Verified 40 seed transitions and',len(data['upgrade_links']),'upgrade links')

for k,(w,h,z) in visual.items():
 assert 0<w<=(1.911 if not d[k]["family"] else 1.641) and h>0 and z>0,k
dest=root/'Source/SeedsAndSpores/Private/SeedSporeGrowth.inl'
dest.write_bytes(('// Blender Tools/growth_check.py. Uniform width, forward offset, projected width and height, actual height in tiles.\n'+''.join(
 '    {TEXT("%s"),{%.6ff,%.6ff,%.6ff,%.6ff,%.6ff}},\n'%(k,w,shift,*visual[k]) for k,(w,h,shift) in sorted(sizes.items()))).encode())
print('Fitted',len(sizes),'crowns. Prickly Pear:',visual['h03Y'])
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
  a=sizes[k][0]*180/x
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
