"""Trimmed evergreen maze block. Shares the garden swatches."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
random.seed(34)
def canopy(colors,bands):
    start=len(verts)
    piece(colors[0],(0,0,0),bands,16)
    for i,(z,r) in enumerate(bands):
        for j in range(16):
            a=j*tau/16
            def coord(n):return math.copysign(abs(n)**.46,n)
            verts[start+i*16+j]=Vector((r*coord(cos(a)),r*coord(sin(a)),z))*.01
    for i,c in enumerate(colors):
        for j in range(16):inks[-1-len(colors)*16+i*16+j]=palette.index(c)
    inks[-1]=palette.index(colors[-1])
canopy([dark,leather],[(0,31),(7,37),(21,29)])
for i in range(8):
    a=tau*(i+.3)/8
    rod(leather,(17*cos(a),17*sin(a),19),(43*cos(a),43*sin(a),3),8,3,n=6)
canopy(['183e30','27472a','385824','407437','6b9732'],[(10,37),(19,47),(33,48),(49,46),(58,40),(61,31)])
for i in range(12):
    a=i*tau/12
    r=39/max(abs(cos(a)),abs(sin(a)))
    oval('407437',(r*cos(a),r*sin(a),43+3*sin(3*a)),(10,14,11),(0,-.2,a),n=6)
for i in range(13):
    a=i*2.4
    r=math.sqrt(i)*9.5
    x,y=r*cos(a),r*sin(a)
    oval('6b9732' if i%3 else '407437',(x,y,60-r*.05),(14,15,6),(0,.14,a),n=6)
for x,y,a in [(21,15,.66),(-22,-12,2.5),(-11,24,1.6)]:
    for side in (-1,1):
        t=a+side*.63
        oval(lime,(x+cos(t)*6,y+sin(t)*6,67),(9,4,2),(0,-.37,t),n=6)
assert len(palette)==len((out/'palette.txt').read_text().split())
save('SM_MazeHedge')
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'MazeHedge.blend'))
