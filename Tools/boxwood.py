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
    # Shared dark skirt, five different silhouettes above it. Accents are placed
    # above the lobes so they do not disappear inside a neighbouring puff.
    body,light=[('6b9732','97bb40'),('407437','6b9732'),('385824','407437'),
                ('6b9732','97bb40'),('407437','6b9732')][i]
    lobes=[8,7,6,9,7][i]
    for n in range(lobes):
        a=n*tau/lobes+.1*i
        puff(37*cos(a),37*sin(a),28+random.uniform(-4,4),24,23,body,light)
    groups=[
        [(0,0,41,29),(-21,15,24,21),(18,-17,21,19)],
        [(-19,-6,33,28),(20,5,34,26),(0,25,19,15)],
        [(-21,14,28,23),(21,10,31,28),(1,-21,30,24)],
        [(6,-8,39,28),(21,20,20,17),(-23,17,23,21)],
        [(-7,21,32,22),(12,-16,36,31),(-21,-10,22,21)]][i]
    for j,(x,y,r,h) in enumerate(groups):
        puff(x,y,44,r,h,body,light if j!=1 else body)
        for t in range(3):
            a=t*tau/3+.4*i
            p=(x+r*.49*cos(a),y+r*.49*sin(a),43+h*.92)
            piece(body if t==2 else light,p,[(-5,.75),(1,1),(5,.6)],6,(12,8,1),(0,.22,a))
    if i==1: # copper berries in a pair of uneven bunches
        for x,y,z in [(-22,-5,74),(21,7,72)]:
            for n in range(3):
                a=n*tau/3
                piece('e29855' if n==0 else 'd97847',(x+7*cos(a),y+7*sin(a),z),[(-6,4),(1,7),(6,4)],7)
    if i==2: # fern tips on the darker evergreen
        for x,y,z in [(-20,13,69),(21,10,74),(2,-21,70)]:
            for side in (-1,1):
                piece('6b9732',(x+side*5,y,z),[(-4,.5),(1,1),(5,.36)],5,(7,14,1),(.22,0,side*.72))
    if i==3: # small pale blossoms
        for x,y,z in [(10,-8,74),(-24,17,67)]:
            for n in range(5):
                a=n*tau/5
                piece('fff0be',(x+9*cos(a),y+9*sin(a),z),[(-3,.66),(0,1),(3,.73)],6,(7,6,1),(0,0,a))
            piece('d39135',(x,y,z+3),[(-3,6),(2,5)],7)
    if i==4: # young bronze leaves on the higher crest
        for j in range(4):
            a=tau*j/4+.2
            piece('97bb40' if j%2 else 'edb54e',(12+10*cos(a),-16+10*sin(a),76),
                  [(-4,.75),(1,1),(4,.42)],6,(12,7,1),(0,.38,a))
    assert len(palette)==len((out/'palette.txt').read_text().split())
    name='SM_Boxwood'+str(i)
    save(name)
    bpy.data.objects[name].location.x=i*1.36
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'Boxwood.blend'))
