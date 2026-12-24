"""Low leaf collar and open soil for a seed at any rarity."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
exec((tools/'bed_soil.py').read_text())
palette[:]=(out/'palette.txt').read_text().split()
# A continuous glazed band stays legible at a distance. The front stones count grades.
for i,(hue,rim) in enumerate([('ece1b5','bed5cf'),('97bb40','407437'),('ffd020','d39135'),
                              ('ebabff','994ed4'),('e29855','d97847'),('ed3024','b23c21')]):
    random.seed(97)
    piece('183e30',(0,0,0),[(0,57),(3,62),(8,62)],32)
    piece(rim,(0,0,8),[(0,61),(2.5,60)],32)
    piece(hue,(0,0,10.5),[(0,60),(1.4,58.5)],32)
    piece('2c2022',(0,0,12),[(0,50),(1,49)],32)
    piece('743919',(0,0,13),[(0,47),(1,45)],24,rough=.022)
    for j in range(14):
        a=j*2.3999
        r=random.uniform(26,42)
        piece(random.choice(['716c53','2c2022','988363']),(r*cos(a),r*sin(a),14),[(0,2.3),(.9,1.6)],5)
    for a in [2.1,2.45,3.8,4.15]:
        piece('407437' if a in (2.1,3.8) else '6b9732',(42*cos(a),42*sin(a),14),
              [(-1,.82),(1,1),(3,.25)],6,(4,9,1),(0,.22,a+.3))
    for j in range(i+1):
        a=(j-i*.5)*.217
        for color,z,r in [('183e30',12.1,6.1),('fff5cf',13.7,3.8)]:
            piece(color,(54*cos(a),54*sin(a),z),[(0,r),(1.5,r*.85)],4,rot=(0,0,a))
    creeping_soil(i)
    name='SM_BedSoil'+(str(i) if i else '')
    save(name)
    bpy.data.objects[name].location=(i*1.4,0,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'SeedBed.blend'))
