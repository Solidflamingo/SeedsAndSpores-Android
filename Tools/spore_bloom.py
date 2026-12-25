"""Author tile-scale colony growth for both gameplay and the live tutorial."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'fusion_meshes.py').read_text().split('# A braided')[0])
# One irregular colony wedge. Branching veins extend from the impact point.
for i in range(3):
    y=(i-1)*10
    trail=[(0,0,0),(12,y*.33,.8),(23,y*.49+2,1),(38,y,1.35),(47+4*(i%2),y-3,1)]
    branch('fff6cd',trail,2.1,.48)
    for j in (2,3):
        x,v,h=trail[j]
        d=(-1)**(j+i)
        branch('fff6cd',[(x,v,h),(x+3,v+d*4,h),(x+9,v+d*6,1.7)],1.25,.18)
    oval('fff6cd',trail[-1],(2,1.6,1.9),n=6)
save('SM_MouldFan')
# Velvet pin mould. Fruit heads on translucent-seeming mint stalks.
for x,y,h,b in [(0,0,24,6),(3,7,14,3),(-3,-6,10,2)]:
    tip=(x+b,y,h)
    branch('96fff4',[(x,y,0),(x-1,y,h*.45),(x+b*.3,y,h*.82),tip],1.35,.75)
    oval('187c77',tip,(b,b,b*.94),n=8)
    oval('35cba1',(x+b,y,h+1.1),(b*.95,b*.93,b*.91),n=8)
    oval('fff0be',(x+b,y+b*.34,h+b*.91),(b*.48,b*.47,b*.32),n=7)
save('SM_PinMould')
# A single billowing shell with a scalloped edge. Smooth normals keep the
# Fresnel falloff soft without stacking intersecting spheres over the plant.
for i in range(11):
    a=pi*((i+.03)/10.06-.5)
    for j in range(18):
        t=tau*j/18
        r=23*cos(a)*(1+.14*sin(3*t+2*a)+.082*cos(5*t-a))
        verts.append(Vector((r*cos(t)+6*sin(a),r*sin(t),16*sin(a)+1.6*cos(3*t)*cos(a)))*.01)
        if i:
            v=i*18+j
            w=i*18+(j+1)%18
            faces.append((v-18,w-18,w,v))
            inks.append(0)
mesh=bpy.data.meshes.new('SM_MouldVapour')
mesh.from_pydata(verts,[],faces)
mesh.update()
for face in mesh.polygons:face.use_smooth=True
ob=bpy.data.objects.new(mesh.name,mesh)
bpy.context.collection.objects.link(ob)
ob.select_set(True)
bpy.context.view_layer.objects.active=ob
bpy.ops.export_scene.fbx(filepath=str(out/'SM_MouldVapour.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
assert len(palette)==size
for i,ob in enumerate(bpy.context.scene.objects):ob.location.y=i*.8
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'SporeBloom.blend'),compress=True)
