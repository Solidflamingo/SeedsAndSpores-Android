"""Build two connecting reaches of brook and an arched garden footbridge in Blender."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'garden_village.py').read_text().split("# The Keeper's cottage")[0])
U=128*1.323*1.05*1.15
# Both reaches have the same endpoint widths and tangents.
for style in range(2):
    random.seed(752+style)
    def channel(t):
        a=t*tau
        return U*(.89*sin(a)+(.31 if style else -.27)*sin(a)**2*sin(3*a)),U*(.93+.16*sin(2*a)+.085*sin(5*a))
    for i in range(65):
        t=i/64
        cx,w=channel(t)
        idx=len(verts)
        y=U*14*(t-.5)
        for x,z in [(-1.36,0),(-1.16,12),(-1.04,15),(-.96,7),(-.82,6),(-.60,6),(.57,6),(.81,6),(.96,7),(1.04,15),(1.16,12),(1.36,0)]:
            wobble=0 if i in (0,64) else random.uniform(-.042,.042)
            verts.append(Vector((cx+(x+wobble)*w,y,z))*.01)
        if i:
            for k,c in enumerate(['6b9732','385824','918269','187c77','19c1b3','187c77','19c1b3','187c77','918269','385824','6b9732']):
                j=idx+k
                faces.append((j-12,j-11,j+1,j));inks.append(palette.index(c))
    for i in range(94):
        t=random.uniform(.015,.985)
        cx,w=channel(t)
        y=U*14*(t-.5)
        side=random.choice([-1,1])
        x=cx+w*side*random.uniform(.98,1.24)
        if i%3==0:
            cobble(x,y,11,random.uniform(16,42),random.choice([stone,'716c53','988363']))
        elif i%3==1:
            leaves((x,y,10),random.uniform(32,66),7)
            if i%4==0:flower(x,y,35,19,cream)
        else:
            box((cx+w*random.uniform(-.73,.73),y,8),(random.uniform(10,29),2,.5),'bed5cf',(0,0,-.35*cos(tau*t)))
        if i%10==0:
            for j in range(3):
                piece(leaf if j else green,(cx+side*w*(.68-.14*j),y+19*j,9),[(0,21),(1,20)],8)
            flower(cx+side*w*.57,y+15,16,19,lilac)
    finish('GroveBrook'+str(style),style*9,0)
def deck(x):return 23+55*cos(x*pi/620)
for i in range(-9,10):
    x=i*33
    box((x,0,deck(x)),(16,94+random.random()*7,9),[leather,'d97847','d39135','d97847'][i%4],(0,.28*sin(x*pi/620),0))
for side in (-1,1):
    y=side*82
    for i in range(-3,4):
        x=i*99
        rod(leather,(x,y,1),(x,y,deck(x)+84),13,n=7)
        pip((x,y,deck(x)+88),16,gold)
        if i<3:
            for z,col in [(71,'b23c21'),(36,leather),(-10,leather)]:
                rod(col,(x,y,deck(x)+z),(x+99,y,deck(x+99)+z),11 if z==71 else 8,n=6)
finish('BrookBridge',0,19)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'GroveBrook.blend'))
