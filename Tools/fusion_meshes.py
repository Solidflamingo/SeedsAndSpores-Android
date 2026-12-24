"""Blender meshes for the keeper's root lift and sprouting sequence. 100 cm per cell."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
out=tools.parents[1]/'Exports'/'BotanicalFX'
palette[:]=(out.parent/'Nursery'/'palette.txt').read_text().split()
size=len(palette)
def branch(c,points,start,end):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        d=(end-start)/(len(points)-1)
        rod(c,a,b,start+d*i,start+d*(i+1),7)

# A braided taproot with dangling, broken rootlets. The origin meets the stem.
oval('60341f',(0,0,-4),(14,13,8),n=10,rough=.13)
for i in range(7):
    a=tau*i/7
    pts=[(r*cos(a+j*.39),r*sin(a+j*.39),z) for j,(r,z) in enumerate(((10,0),(12,-6),(6,-13),(9,-18),(7,-22-6*(i%3))))]
    branch('bc8043' if i%2 else '94512b',pts,2.6,.24)
    branch('d39456',[pts[2],(14*cos(a),14*sin(a),-15),(19*cos(a),19*sin(a),-22)],1.1,.2)
save('SM_FusionRoot')
# An unfurling tendril. Offset base, tangent-aligned leaf pairs, curls back at the tip.
def curl(f):
    a=f*2.35
    radius=12+20*sin(f*2.2)
    return Vector((radius*cos(a),radius*sin(a),f*72))
branch('188363',[curl(i/16) for i in range(17)],3.2,.48)
for j in range(6):
    f=.21+.135*j
    start=curl(f)
    a=f*2.35+(j%2)*pi+.46
    axis=Vector((cos(a),sin(a),.61)).normalized()
    r=axis.to_track_quat('Z','Y')
    piece(['23834e','69bd52','afdd45'][j//2],start,[(0,.05),(6,5),(11,6),(16,4),(21,.1)],7,(1,.37,1),r)
    rod('afdd45',start,start+axis*18,.8,.18,5)
oval('ffdc62',curl(1),(2.5,2.5,3),n=7)
save('SM_FusionShoot')
oval('743919',(0,0,0),(5,4,4.1),n=6,rough=.24)
oval('bc8043',(1,1,2),(3,2,2),n=5,rough=.14)
save('SM_FusionClod')
for pos,r in [((0,0,0),15),((10,3,-2),10),((-7,8,2),10),((-5,-9,-2),10)]:
    oval('d39456',pos,(r,r,r*.85),n=9,rough=.06)
save('SM_FusionDust')
piece('afdd45',(0,0,0),[(-10,.1),(-5,5),(1,6),(7,3),(12,.1)],7,(1,.28,1))
rod('fff6cd',(0,0,-10),(0,-1.8,7),.6,.13,5)
save('SM_FusionLeaf')
assert size==len(palette)
for i,ob in enumerate(bpy.context.scene.objects):ob.location.y=i*1.3
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'Fusion.blend'),compress=True)
