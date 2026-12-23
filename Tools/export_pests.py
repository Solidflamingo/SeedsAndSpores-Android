import bpy,csv,struct,hashlib,shutil
from pathlib import Path
from mathutils import Matrix
project=Path(__file__).resolve().parents[1]
root=project.parent/'Source/GrovePests'
out=project.parent/'Exports/GrovePests'
out.mkdir(exist_ok=True)
scene=bpy.context.scene
palette=[];stored={}
rows=list(csv.DictReader((root/'AssetMap.csv').open()))
def wave(r):return int(r['Wave']) if r['Variant']!='test' else 42+int(r['Wave'])//14
models={wave(r):r for r in rows}
flip=Matrix.Diagonal((1,-1,1,1))
bpy.ops.object.select_all(action='DESELECT')
with (project/'Content/Data/Pests.bin').open('wb') as f:
 for i,r in sorted(models.items()):
  for suffix,key in [('Move','Motion cue'),('Pop','Defeat cue')]:
   shutil.copyfile(root/r[key],out/f'SFX_Pest{i:02}{suffix}.wav')
  col=scene.collection.children[r['Collection']]
  origin=next(o for o in col.objects if not o.parent)
  parts=[o for o in col.objects if o.type=='MESH']
  scene.frame_set(1)
  scale=origin.scale.x
  span=[(o.matrix_world@v.co) for o in parts for v in o.data.vertices]
  width=max(max(v[k] for v in span)-min(v[k] for v in span) for k in (0,1))
  factor=(1.46 if scale>1.1 else 1.19 if scale<.96 else 1.07)/width
  f.write(struct.pack('<ii',i,len(parts)))
  for o in parts:
   mesh=o.data.copy()
   uv=mesh.uv_layers.new()
   for face in mesh.polygons:
    c=tuple(round(v**(1/2.2)*255) for v in mesh.materials[face.material_index].diffuse_color[:3])
    if c not in palette:palette.append(c)
    j=palette.index(c)
    for k,l in enumerate(face.loop_indices):uv.data[l].uv=((j%16+.41+.15*(k%2))/16,1-(j//16+.41+.15*(k//2%2))/16)
    face.material_index=0
   mesh.materials.clear()
   sig=hashlib.sha256(str(([tuple(v.co) for v in mesh.vertices],[(tuple(p.vertices),p.use_smooth) for p in mesh.polygons],[tuple(d.uv) for d in uv.data])).encode()).digest()
   if sig not in stored:
    stored[sig]=len(stored)
    key='SM_Critter%03d'%stored[sig]
    obj=bpy.data.objects.new(key,mesh);scene.collection.objects.link(obj)
    obj.select_set(True);bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(out/(key+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
    bpy.data.objects.remove(obj,do_unlink=True)
   bpy.data.meshes.remove(mesh)
   f.write(struct.pack('<i',stored[sig]))
  for frame in range(1,25):
   scene.frame_set(frame)
   for o in parts:
    m=o.matrix_world.copy();m.translation-=origin.location
    loc,q,s=(flip@m@flip).decompose()
    f.write(struct.pack('<10f',*(loc*100*factor),q.x,q.y,q.z,q.w,*(s*factor)))
assert len(palette)<=256
(out/'palette.txt').write_text('\n'.join('%02x%02x%02x'%c for c in palette))
print(len(models),len(stored),len(palette))
