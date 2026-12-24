"""Low leaf collar and open soil for a seed at any rarity."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_mesh.py').read_text().split('# Oversized')[0])
palette[:]=(out/'palette.txt').read_text().split()
# Use the same shape and six small ceramic inlays keyed to the rarity colors.
for i,hue in enumerate(['716c53','97bb40','ffcf69','ebabff','e29855','ed3024']):
    random.seed(97)
    ring('183e30',0,60,4,n=24)
    ring('743919',3.5,57,4,n=24)
    ring('474632',7,55,1.1,n=24)
    for j in range(22):
        a=j*tau/22
        c=random.choice(['407437','6b9732','385824','97bb40','988363'])
        piece(c,(50*cos(a),50*sin(a),9),[(-3,.62),(0,1),(3,.74),(4.5,.31)],6,(6.6,10,1),(0,.13,a+.32),.14)
    for j in range(10):
        a=j*tau/10
        piece('716c53',(39*cos(a),39*sin(a),8),[(0,2.4),(1.3,1.4)],5)
    ring(hue,5.7,59,1.8 if i==0 else 3.6,n=24)
    # Warm loam fades into darker soil at the roots, with broken clumps near the rim.
    piece('743919',(0,0,8),[(0,51),(1.3,49),(1.9,23)],24,rough=.035)
    piece('2c2022',(0,0,10),[(-.6,23),(.4,19)],13,rough=.1)
    for j in range(26):
        a=j*2.3999
        r=random.uniform(25,44);b=random.uniform(1,3)
        piece(random.choice(['716c53','474632','2c2022','988363']),(r*cos(a),r*sin(a),9.6),[(-.6,b),(.9,b*.88),(1.4,b*.49)],5,(1.26,.81,1),(0,0,a))
    # Uncommon sprouts a pair of leaves, Rare opens a second pair.
    if i in (1,2):
        for sign in ([-1] if i==1 else [-1,1]):
            for k in (-1,1):
                oval('97bb40' if k==1 else '6b9732',(-18+k*4,32*sign,16),(4.5,5.5,12),(sign*.55,k*.8,0),n=6)

    for j in range(i):
        a=(j-(i-1)*.5)*.27
        piece(hue,(51*cos(a),51*sin(a),12),[(-2,6),(1,6),(4,3)],6)
    name='SM_BedSoil'+(str(i) if i else '')
    save(name)
    bpy.data.objects[name].location=(i*1.4,0,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'SeedBed.blend'))
