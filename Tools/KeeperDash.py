import bpy, math
from mathutils import Vector
from pathlib import Path
from math import sin,cos,tau
root=Path(__file__).resolve().parents[2]
colors=(root/'Exports/Garden/palette.txt').read_text().split()
s=bpy.context.scene
for o in list(s.objects):
 if not o.name.startswith('SM_Ranger'):bpy.data.objects.remove(o,do_unlink=True)
mats=[]
for c in colors:
 m=bpy.data.materials.new(c)
 m.diffuse_color=[(x/255)**2.2 for x in bytes.fromhex(c)]+[1]
 mats.append(m)
for o in list(s.objects):
 mesh=o.data
 mesh.materials.clear()
 for m in mats:mesh.materials.append(m)
 for f in mesh.polygons:
  u,v=mesh.uv_layers.active.data[f.loop_start].uv
  f.material_index=int(u*16)+16*int((1-v)*16)
boot=s.objects['SM_RangerBoot']
other=boot.copy()
s.collection.objects.link(other)
for i in range(16):
 t=tau*i/16
 for o in s.objects:
  k=-1 if o==boot or 'Spade' in o.name else 1
  leg='Boot' in o.name
  coat='Coat' in o.name
  o.location=(0,0 if coat else k*(.16 if leg else .32),.055*abs(sin(t))+(0 if coat else .39+.14*max(0,k*sin(t)) if leg else .74))
  o.rotation_euler=(.06*sin(t),.11 if coat else k*cos(t)*(.8 if leg else -.57),0)
  for p in ['location','rotation_euler']:o.keyframe_insert(data_path=p,frame=i+1)
bpy.ops.object.camera_add(location=(3,-7,2.9))
s.camera=bpy.context.object
s.camera.rotation_euler=(Vector((0,0,.85))-s.camera.location).to_track_quat('-Z','Y').to_euler()
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=2.25
s.render.engine='BLENDER_WORKBENCH'
sh=s.display.shading
sh.light='STUDIO';sh.studio_light='paint.sl';sh.color_type='MATERIAL';sh.show_cavity=True
s.view_settings.view_transform='Standard'
s.render.resolution_x=s.render.resolution_y=512
s.render.resolution_percentage=100
s.render.film_transparent=True
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
s.render.filepath=str(root/'Previews/Dewdrop/run_')
s.frame_start=1
s.frame_end=16
bpy.ops.render.render(animation=True)
