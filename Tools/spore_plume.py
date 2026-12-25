"""Blender world-space mycelium strand, cloud and luminous pollen grains."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'fusion_meshes.py').read_text().split('# A braided')[0])
# A unit strand along +X. Ends taper into the next glowing knot.
rod('fff6cd',(0,0,0),(100,0,0),1.9,1.65,8)
save('SM_Hypha')
oval('fff6cd',(0,0,0),(3.5,3.5,5.2),n=8)
save('SM_SporePearl')
for x,y,z,r in [(0,0,0,16),(-9,2,2,9),(8,4,6,9),(3,-8,-2,11),(-3,-3,11,6)]:
    oval('fff6cd',(x,y,z),(r,r,r*.85),n=9,rough=.08)
save('SM_MistCap')
for i,ob in enumerate(bpy.context.scene.objects):ob.location.y=i*1.3
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'SporePlume.blend'),compress=True)
