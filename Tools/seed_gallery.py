"""Render the actual forty-eight Nursery crowns with their in-game scale and beds."""
import bpy,json,math,sys
from pathlib import Path
from mathutils import Vector as V
root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
towers=json.loads((root/'Content/Data/Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']
names=json.loads((root/'Content/Data/Botanical Display Names.json').read_text(encoding='utf-8-sig'))['families']
fit=json.loads((root/'Saved/GroveSize.json').read_text())
for o in scene.objects:o.hide_render=True
with bpy.data.libraries.load(str(root.parent/'Source/SeedBed.blend')) as (files,assets):
    assets.objects=[n for n in files.objects if n.startswith('SM_BedSoil')]
def pigment(title,hexcode):
    m=bpy.data.materials.new(title)
    m.diffuse_color=tuple((int(hexcode[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
    m.use_nodes=True
    m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=m.diffuse_color
    return m
palette=[pigment('Soil'+c,c) for c in (root.parent/'Exports/Garden/palette.txt').read_text().split()]
beds={}
for b in assets.objects:
    beds[b.name]=b
    mesh=b.data
    for m in palette:mesh.materials.append(m)
    for poly in mesh.polygons:
        u,v=mesh.uv_layers[0].data[poly.loop_start].uv
        poly.material_index=int(u*16)+16*int((1-v)*16)
bpy.ops.mesh.primitive_plane_add(size=60,location=(0,0,0))
bpy.context.object.data.materials.append(pigment('Slate','264c41'))
bpy.ops.object.light_add(type='SUN',location=(6,-3,7))
sun=bpy.context.object;sun.rotation_euler=(-sun.location).to_track_quat('-Z','Y').to_euler()
sun.data.energy=3.0;sun.data.angle=.24
for loc in [(0,0,7),(-6,0,8)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    bpy.context.object.data.energy=360;bpy.context.object.data.size=8
bpy.ops.object.camera_add(location=(16,0,13))
cam=scene.camera=bpy.context.object
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
font=bpy.data.fonts.load(str(root/'Content/Data/Type/BreeSerif.ttf'))
ink=pigment('Type','fff4cf')
def label(msg,x,y,size):
    bpy.ops.object.text_add(location=(-y/.63059,x,.49))
    o=bpy.context.object;o.rotation_euler=cam.rotation_euler;o.visible_shadow=False
    tx=o.data;tx.body=msg;tx.align_x='CENTER';tx.align_y='CENTER';tx.size=size;tx.font=font;tx.materials.append(ink)
scene.cycles.samples=7
scene.render.film_transparent=False
scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
grades='Chipped Flawed Normal Flawless Perfect Great'.split()
order=['Topaz','Emerald','Ruby','Sapphire','Opal','Aquamarine','Diamond','Amethyst']
for j,name in enumerate('Common Uncommon Rare Epic Mythic Ancient'.split()):
    label(name,1.71*(j-2.5)+.89,9.13,.25)
for i,family in enumerate(order):
    x=(i-3.5)*3.45+1.05
    label(names[family]['display_name'].replace(' ','\n'),-5.22,.21-x*.63059,.244)
    for j,g in enumerate(grades):
        k=next(k for k,d in towers.items() if d['family']==family and d['grade']==g)
        o=scene.objects['SM_Crown'+k]
        o.hide_render=False
        o.rotation_euler=(0,0,-.085)
        y=1.71*(j-2.5)+.89
        o.location=(x,y,.14)
        o.scale=(fit[k][2]*1.28/max(.01,max(v.co.z for v in o.data.vertices)),)*3
        b=beds['SM_BedSoil'+(str(j) if j else '')].copy()
        scene.collection.objects.link(b)
        b.location=(x,y,0)
def render(file,w,h,span):
    cam.data.ortho_scale=span
    scene.render.resolution_x=w;scene.render.resolution_y=h
    scene.render.filepath=str(root.parent/'Previews'/(file+'.png'))
    bpy.ops.render.render(write_still=True)
if '--quick' in sys.argv:
    scene.cycles.samples=2
    render('SeedReview',1100,1650,19.8)
else:
    render('Garden-Evolutions',2320,3480,19.8)
    for o in scene.objects:
        if o.type=='FONT':o.hide_render=True
    cam.location+=V((-12.16,0.89,0))
    render('Sun-Shrine',2400,566,10.5)
