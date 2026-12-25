"""Run in Blender. Sample pupil geometry before the nursery applies its floor offset.
Export each catchlight as a separate camera-facing cross so nonhuman faces still fit."""
from pathlib import Path
import json
tools=Path(__file__).resolve().parent
exec((tools/'kick_fx.py').read_text().split("save('SM_KickEyes')")[0].replace('(-11,11)','(0,)'))
save('SM_KickEye')
units=json.loads((tools.parent/'Content/Data/Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']
sockets=[]
def record(col,point,dims,*args,**kwargs):
    if col in ('1f1933','0e0b15','331d47'):
        sockets.append((Vector(point),max(dims)))
    oval(col,point,dims,*args,**kwargs)
env=dict(piece=piece,oval=record,rod=rod,ring=ring,verts=verts)
exec((tools/'seed_evolution.py').read_text().replace('for v in verts[start:]:v.z-=floor','global offset;offset=floor*100'),env)
exec((tools/'ancient_forms.py').read_text(),env)
lines=['// Tools/kick_sockets.py. Crown-local eye centres and radii in centimetres.']
for key,u in units.items():
    f=u['family']
    if not f:continue
    rank='Chipped Flawed Normal Flawless Perfect Great'.split().index(u['grade'])
    if rank==5:continue
    sockets.clear()
    for ar in [verts,faces,inks]:ar.clear()
    env['build'](f,rank)
    floor=env['offset']
    if f=='Topaz' and rank>=1 or f=='Amethyst' and rank==4:sockets.clear()
    if f=='Emerald':del sockets[2:] # keep the nose clear
    if not sockets:
        # Faceless bells, shrine and flower heads get a temporary expression at their focal point.
        x,z={'Topaz':[(0,0),(10,57),(8,84),(4,117),(5,152)],
             'Sapphire':[(0,0),(0,0),(17,43),(10,67),(10,95)],
             'Ruby':[(0,0),(0,0),(9,60),(20,86)],
             'Diamond':[(0,0),(0,0),(6,59)],'Amethyst':[(0,0)]*4+[(16,78)]}[f][rank]
        w=[0,5,7,9,10][rank]
        sockets.extend((Vector((x,s*w,z)),w*.56) for s in (-1,1))
    print(f,rank,key,[(tuple(round(i) for i in q),round(r,1)) for q,r in sockets])
    data=','.join('{%.4f,%.4f,%.4f,%.4f}'%(v.x,-v.y,v.z-floor,r) for v,r in sockets)
    lines.append('    {TEXT("%s"),{%s}},'%(key,data))
assert len(lines)==41
(tools.parent/'Source/SeedsAndSpores/Private/SeedSporeKickSockets.inl').write_bytes(('\n'.join(lines)+'\n').encode())
