"""Low relief planter collars for combination plants. Reuse the garden palette."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
for idx,(name,n,edge,trim,top) in enumerate([
 ('BedRoot',14,'743919','d39135','407437'),
 ('BedClay',10,'b23c21','edb54e','d97847'),
 ('BedLily',16,'183e30','19c1b3','187c77')]):
 ring('243f26',.2,58,3,n=n)
 ring(edge,2.6,57,4.4,n=n)
 ring(trim,6.5,56,1.1,n=n)
 ring('474632',7.45,50,1,n=n)
 for i in range(n):
    a=i*tau/n
    def at(r,z):return (r*cos(a),r*sin(a),z)
    if idx==1:
        piece(top,at(49,8),[(0,1),(2,1),(4,.73)],6,(9,12,1),(0,0,a))
        if i%2==0:oval('ffcf69',at(52,12),(3,3,1.7),n=6)
    else:
        oval(top if i%2==0 else ('6b9732' if idx==0 else '407437'),at(48,8),
             (12,7,3),(0,-.27,a+(.61 if idx==0 else .13)),n=7)
        if i%4==0:oval('edb54e' if idx==0 else 'bed5cf',at(46,11),(3,3,2.4),n=6)
 save('SM_'+name)
 bpy.data.objects['SM_'+name].location=(idx*1.48,0,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'Grove beds.blend'))
