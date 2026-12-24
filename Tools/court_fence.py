"""Cedar rails with low square posts. One segment per closed courtyard tile."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_village.py').read_text().split("# The Keeper's cottage.")[0])
for z in (12,24):
    box((0,0,z),(64,3,3),leather if z==12 else tan)
for x in (-55,0,55):
    box((x,0,17),(5,5,14),leather)
    box((x,0,30),(6,6,2),tan)
    box((x,0,32),(4,4,1),honey)
for j in range(4):
    blade((-24,1,6),j*1.6,16,5,lime if j%2 else green,13)
save('SM_CourtFence')
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'CourtFence.blend'))
