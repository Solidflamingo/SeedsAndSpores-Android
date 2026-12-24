"""Blender relief for the eight perimeter pieces of a reflowable garden panel."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'leaf_keys.py').read_text().split('for i,(face,hi,shade,trim)')[0])
xx=yy=0
# The curled stem is tangent to each edge. Only the straight middle stretches.
for side in range(4):
    a=side*pi/2
    def xy(x,y):
        return (x*cos(a)-y*sin(a),x*sin(a)+y*cos(a))
    d,h=(1024,544) if side%2==0 else (544,1024)
    def strand(name,depth,offset,width,color):
        points=[]
        for j in range(33):
            angle=j*pi/64
            points.append(xy(d-32+(32-offset)*cos(angle),h-32+(32-offset)*sin(angle)))
        for j in range(1,481):
            t=j/480
            u=(d-32)*(1-2*t)
            wave=2.7*sin(2*pi*t*(8 if d>600 else 4))*sin(pi*t)**.5
            points.append(xy(u,h-offset+wave))
        curve=bpy.data.curves.new(name,'CURVE')
        curve.dimensions='3D';curve.bevel_depth=width;curve.bevel_resolution=2
        spl=curve.splines.new('POLY');spl.points.add(len(points)-1)
        for pt,(x,y) in zip(spl.points,points):pt.co=(x,y,depth,1)
        ob=bpy.data.objects.new(name,curve);scene.collection.objects.link(ob)
        curve.materials.append(paint(color))
    strand('Deep edge',1,14,3.4,'142f24')
    strand('Vine',5,13,2.45,'567341')
    strand('Light',8,12,.86,'aac35d')
    for sign in (-1,1):
        for j,(x,y,an,l,w) in enumerate([(41,13,.27,28,6),(67,14,-.28,22,5),(100,13,.27,18,4)]):
            u,v=xy(sign*(d-x),h-y)
            bud(u,v,a+(pi+an if sign==1 else -an),l,w,'4c8048','9eb854' if j!=1 else '72a94b')
bpy.ops.object.camera_add(location=(0,0,130))
cam=scene.camera=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=2048;cam.data.clip_end=450
scene.render.engine='CYCLES';scene.cycles.samples=12;scene.cycles.use_denoising=False
scene.render.film_transparent=True;scene.view_settings.view_transform='Standard'
scene.render.resolution_x=2048;scene.render.resolution_y=1088;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
scene.render.filepath=str(tools.parent/'Content/Data/Type/PanelVine.png')
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'PanelVine.blend'))
bpy.ops.render.render(write_still=True)
