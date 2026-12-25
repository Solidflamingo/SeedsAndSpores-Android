"""Render the HUD badges from the same three marker meshes used in the world."""
import bpy
from pathlib import Path
from mathutils import Vector
base=Path(__file__).resolve().parents[2]
bpy.ops.wm.open_mainfile(filepath=str(base/'Source'/'RollMarkers.blend'))
out=base/'Exports'/'GroveUI'
out.mkdir(exist_ok=True,parents=True)
s=bpy.context.scene
pal=(base/'Exports'/'Nursery'/'palette.txt').read_text().split()
def color(h):
    return tuple(((x/255+.055)/1.055)**2.4 if x>10 else x/3294.6 for x in bytes.fromhex(h))+(1,)
def mat(h):
    m=bpy.data.materials.get(h)
    if not m:
        m=bpy.data.materials.new(h)
        m.diffuse_color=color(h)
        m.use_nodes=True
        b=m.node_tree.nodes.get('Principled BSDF')
        b.inputs['Base Color'].default_value=m.diffuse_color
        b.inputs['Roughness'].default_value=.43
        b.inputs['Specular IOR Level'].default_value=.26
    return m
for i,key in enumerate(['Spore','Bloom','Twins']):
    ob=bpy.data.objects['SM_Roll'+key]
    ob.location=(0,0,0)
    ob.rotation_euler.z=(-.1,.27,0)[i]
    mesh=ob.data
    uv=mesh.uv_layers.active.data
    ids={}
    for face in mesh.polygons:
        u,v=uv[face.loop_start].uv
        h=pal[16*int((1-v)*16)+int(u*16)]
        if h not in ids:
            ids[h]=len(mesh.materials)
            mesh.materials.append(mat(h))
        face.material_index=ids[h]
def aim(ob,target):
    ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(0,-6,3.45))
cam=s.camera=bpy.context.object
aim(cam,(0,0,.02))
cam.data.type='ORTHO'
cam.data.ortho_scale=.96
for xyz,power,d,tint in [((-2,-3,4.5),390,3.2,(1,.925,.82)),((3,-1,2.5),155,3,(.77,.86,1)),((0,2.8,3),310,2.8,(.77,1,.93))]:
    bpy.ops.object.light_add(type='AREA',location=xyz)
    a=bpy.context.object
    aim(a,(0,0,0))
    a.data.energy=power
    a.data.size=d
    a.data.color=tint
s.world=bpy.data.worlds.new('Garden')
s.world.color=(.28,.34,.42)
s.render.engine='CYCLES'
s.cycles.samples=14
s.cycles.use_denoising=True
s.render.resolution_x=s.render.resolution_y=192
s.render.resolution_percentage=100
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.render.film_transparent=True
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
for key in ('Spore','Bloom','Twins'):
    for ob in s.objects:
        if ob.type=='MESH':
            ob.hide_render=ob.name!='SM_Roll'+key
    s.render.filepath=str(out/('T_Roll'+key+'.png'))
    bpy.ops.render.render(write_still=True)
