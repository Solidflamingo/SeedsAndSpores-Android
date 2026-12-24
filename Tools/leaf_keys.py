"""Render sculpted, unlabelled control faces as one RGBA sheet for the mobile HUD."""
from pathlib import Path
import bpy, math
from math import cos,sin,pi
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
def paint(color):
    if color in bpy.data.materials:return bpy.data.materials[color]
    m=bpy.data.materials.new(color);m.use_nodes=True
    rgba=tuple(((int(color[k:k+2],16)/255+.055)/1.055)**2.4 for k in [0,2,4])+(1,)
    m.diffuse_color=rgba
    node=m.node_tree.nodes.new('ShaderNodeEmission');node.inputs[0].default_value=rgba
    m.node_tree.links.new(node.outputs[0],m.node_tree.nodes['Material Output'].inputs[0])
    return m
def relief(name,p,polys,ink):
    m=bpy.data.meshes.new(name);m.from_pydata(p,[],polys)
    for c in dict.fromkeys(ink):m.materials.append(paint(c))
    for f,c in zip(m.polygons,ink):f.material_index=m.materials.find(c)
    ob=bpy.data.objects.new(name,m);scene.collection.objects.link(ob)
    ob.location=(xx,yy,0)
def panel(inset,z,c,dy=0):
    w,h=249-inset,118-inset
    r=51-inset
    p=[]
    for j,(a,b) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]):
        for i in range(13):
            t=pi*(j+i/12)/2
            p.append((a*(w-r)+r*cos(t),dy+b*(h-r)+r*sin(t),z))
    relief('Bevel',p,[tuple(range(len(p)))],[c])
def bud(x,y,a,l,w,co,lo):
    p=[(x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a),11+z) for u,v,z in [(0,0,0),(.33*l,-w,1),(.65*l,-w*.9,1),(l,0,1),(.63*l,w*.92,1),(.35*l,w,1),(.54*l,0,3)]]
    relief('Folded leaf',p,[(j,(j+1)%6,6) for j in range(6)],[lo]*3+[co]*3)
for i,(face,hi,shade,trim) in enumerate([
 ('155444','26826a','0a3033','8abc7a'),('743f29','aa6440','442134','ebac4d'),
 ('177451','39a96b','0e463a','e4bb5d'),('ffcf63','fff1ac','cf7525','ffdf80'),
 ('176264','309188','0f3945','9ada99'),('67318c','9953b0','351e56','e7a9fc'),
 ('193d38','26574d','10272a','b48a51'),('402e31','684c35','271b28','c6a269')]):
    xx=(i%2-.5)*512;yy=(1.5-i//2)*256
    panel(0,0,'0e2528',-4)
    panel(3,1,'573824',-1)
    panel(4,2,'ffe9a0',3)
    panel(5,3,trim,0)
    panel(9,4,'432a29')
    panel(12,5,shade,1)
    panel(14,6,hi,4)
    panel(15,7,face,0)
    for u in (-1,1):
        # Paired corner flourishes stay behind the label.
        x,y=u*216,81
        bud(x,y,pi-.27 if u>0 else .27,45,7,trim,hi)
        bud(x,y,-1.33 if u>0 else -1.81,38,7,hi,trim)
        bud(-x,-y,-.22 if u>0 else pi+.22,30,5,shade,hi)
bpy.ops.object.camera_add(location=(0,0,130))
cam=scene.camera=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=1024;cam.data.clip_end=450
scene.render.engine='CYCLES';scene.cycles.samples=5;scene.cycles.use_denoising=False
scene.render.film_transparent=True;scene.view_settings.view_transform='Standard'
scene.render.resolution_x=scene.render.resolution_y=1024;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
root=Path(__file__).resolve().parents[2]
scene.render.filepath=str(root/'Exports'/'GroveUI'/'T_LeafKeys.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'LeafKeys.blend'))
bpy.ops.render.render(write_still=True)
