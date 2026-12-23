"""Render individual transparent portraits from the same rigs as the wave actors."""
import bpy, csv, re
from mathutils import Vector
from pathlib import Path
root=Path(__file__).resolve().parents[2]
out=root/'Exports/GrovePests/Portraits'
out.mkdir(exist_ok=True)
rows=list(csv.DictReader((root/'Source/GrovePests/AssetMap.csv').open()))
models={int(r['Wave']) if r['Variant']!='test' else 42+int(r['Wave'])//14:r['Collection'] for r in rows}
assert sorted(models)==list(range(1,46))
sc=bpy.context.scene
sc.render.engine='CYCLES'
sc.cycles.samples=10
sc.cycles.max_bounces=3
sc.cycles.use_denoising=True
sc.render.resolution_x=sc.render.resolution_y=448
sc.render.resolution_percentage=100
sc.render.film_transparent=True
sc.render.image_settings.file_format='PNG'
sc.render.image_settings.color_mode='RGBA'
sc.view_settings.view_transform='Khronos PBR Neutral'
world=bpy.data.worlds.new('Daylight')
world.use_nodes=True
world.node_tree.nodes.get('Background').inputs[0].default_value=(.48,.55,.68,1)
sc.world=world
for mat in bpy.data.materials:
    c=mat.diffuse_color
    mat.use_nodes=True
    bs=mat.node_tree.nodes.get('Principled BSDF')
    if bs:
        bs.inputs['Base Color'].default_value=c
        bs.inputs['Roughness'].default_value=.33
def add(ob):
    inst=bpy.data.objects.new(ob.name,ob)
    sc.collection.objects.link(inst)
    return inst
camera=sc.camera=add(bpy.data.cameras.new('Front view'))
camera.data.type='ORTHO'
direction=Vector((1,-.77,.55)).normalized()
camera.rotation_euler=(-direction).to_track_quat('-Z','Y').to_euler()
for pos,power,color in [((2,-4,6),3.0,(1,.89,.73)),((-4,3,2),4.2,(1,.85,.48)),((1,4,3),1.6,(.63,.9,1))]:
    sun=add(bpy.data.lights.new('Light','SUN'))
    sun.data.energy=power
    sun.data.angle=.42
    sun.data.color=color
    sun.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
names=[]
sc.frame_set(4)
for i,key in sorted(models.items()):
    for col in sc.collection.children:col.hide_render=col.name!=key
    col=sc.collection.children[key]
    objects=[o for o in col.objects if o.type=='MESH']
    for o in objects:o.hide_render=False
    rot=camera.rotation_euler.to_matrix()
    pts=[rot.transposed()@(o.matrix_world@v.co) for o in objects for v in o.data.vertices]
    low=Vector(min(p[k] for p in pts) for k in range(3))
    high=Vector(max(p[k] for p in pts) for k in range(3))
    camera.location=rot@((low+high)*.5)+direction*9
    camera.data.ortho_scale=max((high-low)[:2])*1.09
    sc.render.filepath=str(out/f'T_PestFace{i:02}.png')
    bpy.ops.render.render(write_still=True)
    names.append('    TEXT("'+re.sub(r'(?<=[a-z])(?=[A-Z])',' ',key.split('_')[1])+'"),')
(root/'Project/Source/SeedsAndSpores/Private/SeedSporePestNames.inl').write_bytes(('\n'.join(names)+'\n').encode())
