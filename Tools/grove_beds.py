"""Low relief planter collars for combination plants. Reuse the garden palette."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
exec((tools/'bed_soil.py').read_text())
palette[:]=(out/'palette.txt').read_text().split()
for idx,(name,n,edge,trim,top) in enumerate([
 ('BedRoot',14,'743919','d39135','407437'),
 ('BedClay',10,'b23c21','edb54e','d97847'),
 ('BedLily',16,'183e30','19c1b3','187c77')]):
 # A stepped, clipped-square plinth separates rooted plants from round seed dishes.
 def plinth(c,z,b,r):
    off=len(verts)
    if c not in palette:palette.append(c)
    for h,width in ((z,r-1),(z+b,r)):
        for x,y in ((1,.65),(.65,1),(-.65,1),(-1,.65),(-1,-.65),(-.65,-1),(.65,-1),(1,-.65)):
            verts.append(Vector((x*width,y*width,h))*.01)
    for i in range(8):
        j=(i+1)%8
        faces.append((off+i,off+j,off+j+8,off+i+8));inks.append(palette.index(c))
    faces.append(tuple(range(off+8,off+16)));inks.append(palette.index(c))
 plinth('183e30',0,4,60)
 plinth(edge,4,5,58)
 plinth(trim,9,2,55)
 plinth('243f26',11,1,49)
 for j in range(4):
    a=(j+.5)*tau/4
    def at(r,z):return (r*cos(a),r*sin(a),z)
    piece(edge,at(61,11),[(0,1),(3,.87)],6,(7,12,1),(0,0,a))
    piece('fff0be',at(61,14),[(0,5),(2,3)],4,rot=(0,0,a))
    for side in (-1,1):
        b=a+side*.25
        piece(top,(49*cos(b),49*sin(b),11),[(0,.8),(2,1),(5,.33)],6,(6,12,1),(0,.25,b+side*.48))
 creeping_soil(idx+6)
 save('SM_'+name)
 bpy.data.objects['SM_'+name].location=(idx*1.48,0,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'Grove beds.blend'))
