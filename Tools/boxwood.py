"""Five rounded boxwood crowns with a continuous, recessed evergreen skirt."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
def puff(x,y,z,r,h,green,highlight):
    j=len(inks)
    piece('27472a',(x,y,z),[(-h*.89,r*.48),(-h*.26,r*.97),(h*.21,r),(h*.64,r*.81),(h*.91,r*.48),(h,r*.14)],9,rough=.072)
    for t in range(j+1,len(inks)):
        b=(t-j-1)//9
        inks[t]=palette.index(['27472a','385824','407437',green,highlight,highlight][b])
for i in range(5):
    random.seed(1052+i)
    # The skirts form the continuous barrier. Only the top has individual lobes.
    for z,r,c in [(1,54,'183e30'),(12,55,'27472a'),(24,49,'385824')]:
        a=pi/8
        piece(c,(0,0,z),[(0,r*1.01),(13,r*1.04)],8,rot=(0,0,a))
    for n in range(10):
        a=n*tau/10+.1*i
        puff(42*cos(a),42*sin(a),23+random.uniform(-3,4),19,20,'407437','6b9732')
    # Different layouts, not one mesh stretched to span a row.
    groups=[[(0,0,38)], [(-17,3,30),(20,-4,26)], [(-11,13,26),(18,9,26),(2,-21,23)],
        [(-8,-9,33),(23,14,22),(-24,21,17)], [(0,14,31),(6,-21,24)]][i]
    for n in range(7):
        a=n*tau/7+.47*i
        puff(33*cos(a),33*sin(a),38+random.uniform(-5,5),random.uniform(20,25),20,'6b9732','6b9732')
    for x,y,r in groups:
        puff(x,y,46,r,23,'407437' if i==1 else '6b9732','97bb40' if i in (0,3) else '6b9732')
        for j in range(3):
            a=j*tau/3+.5*i
            puff(x+r*.57*cos(a),y+r*.57*sin(a),58,11,8,'6b9732','97bb40' if j==i%3 else '6b9732')
    if i in (1,3):
        for x,y in [(-19,-21),(21,18)]:
            for n in range(3):
                a=n*tau/3
                piece('d97847' if i==1 else 'fff0be',(x+5*cos(a),y+5*sin(a),62),[(-4,2),(0,4),(4,2.7)],6)
    assert len(palette)==len((out/'palette.txt').read_text().split())
    name='SM_Boxwood'+str(i)
    save(name)
    bpy.data.objects[name].location.x=i*1.36
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'Boxwood.blend'))
