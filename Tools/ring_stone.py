# Blender. A cut jewel and its soft halo share one emissive material.
from pathlib import Path
import bpy, math
out=Path(__file__).resolve().parents[2]/'Exports'/'Garden'
bpy.ops.wm.read_factory_settings(use_empty=True)
verts=[]
faces=[]
uvs=[]
def ring(r,z):
    return [(r*math.cos(i*math.pi/2),r*math.sin(i*math.pi/2),z) for i in range(4)]
def facet(points,uv):
    off=len(verts)
    verts.extend(tuple(v*.01 for v in pt) for pt in points)
    faces.append(tuple(range(off,len(verts))))
    uvs.extend(uv)
rim=ring(5.35,0)
table=ring(2.1,3.1)
for i in range(4):
    j=(i+1)%4
    facet([rim[i],rim[j],table[j],table[i]],[(.5+u,.5) for u in [.34,.26,.04,.12]] if i%2 else [(.55,.5)]*4)
    facet([rim[j],rim[i],(0,0,-2.6)],[(.78,.5)]*3)
facet(table,[(.5,.5)]*4)
# A feathered light pool on the glaze immediately under the rotating facets.
facet([(-12,-12,-.35),(12,-12,-.35),(12,12,-.35),(-12,12,-.35)],[(0,0),(1,0),(1,1),(0,1)])
m=bpy.data.meshes.new('SM_RingStone')
m.from_pydata(verts,[],faces)
m.update()
uv=m.uv_layers.new()
for i,v in enumerate(uvs):uv.data[i].uv=v
ob=bpy.data.objects.new(m.name,m)
bpy.context.collection.objects.link(ob)
ob.select_set(True)
bpy.context.view_layer.objects.active=ob
bpy.ops.export_scene.fbx(filepath=str(out/'SM_RingStone.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
