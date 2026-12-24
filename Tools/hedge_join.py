"""Loose boxwood leaves at touching corners. No straight rail or solid connecting strip."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'hedge_variants.py').read_text().split('# Low, shadowed heart')[0])
orchard=(tools/'orchard.py').read_text()
exec(orchard[orchard.index('def blade('):orchard.index('def leaves(')])
for j,sign in enumerate((-1,1)):
    random.seed(7418+j)
    # Off-centre lobes hug the hedge feet. A few folded leaves trail across the soil.
    for x,y,z,r in [(-24,-26,33,20),(-13,-7,23,16),(-5,-14,21,12),
                    (17,19,29,21),(23,3,20,14),(9,8,15,12)]:
        x,y=sign*(x+random.uniform(-4,4)),y+random.uniform(-4,4)
        yy=-(y+.81*z)
        spray(x,yy,z,r,17,['27472a','385824','407437'])
        for k in range(4):
            ang=random.uniform(0,tau)
            blade((x,yy,z+12),ang,random.uniform(13,24),random.uniform(5,9),
                  random.choice([leaf,'6b9732',leaf,lime]),random.uniform(3,12))
    for x,y in [(-18,15),(-22,22),(11,-19)]:
        blade((sign*x,-y-7,9),random.uniform(0,tau),12,5,'6b9732',4)
    save('SM_HedgeJoin'+str(j))
    bpy.data.objects['SM_HedgeJoin'+str(j)].location=(j,0,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'HedgeJoin.blend'))
