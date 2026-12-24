"""Blender projectile wakes. Each row is one material, with the tip at 90%."""
from pathlib import Path
exec((Path(__file__).parent/'splash_film.py').read_text().split('for i in range(240):')[0])
scene.render.resolution_x=scene.render.resolution_y=1024
for j,(base,body,tip) in enumerate([(22,11,12),(16,17,1),(8,0,2),(24,13,14),(6,5,10),(0,1,2),(15,12,10),(18,7,2)]):
 center=Vector((0,7-2*j,0))
 # Ribbon, twisting secondary wisps, and split glowing tips.
 for strand in range(3):
  rings=[]
  for m in range(20):
   t=m/19
   r=.49*(t**1.3)*(.36 if strand else 1.)
   bend=(1-t)*.24*sin(8*t+j)
   if strand:bend+=(1 if strand==1 else -1)*(.43+.13*sin(t*10+j))*sin(t*pi)
   rings.append((-7.7+13.8*t+strand*.21,r+.012,r*.44,0,bend))
  shape((0,0,.23*strand),(0,0,-pi/2),rings,6,[base]*7+[body]*7+[tip]*5)
 for k in range(8):
  x=-6.9+k*1.39
  y=(1 if k%2 else -1)*(.58+.16*sin(j+k))
  if j in (0,2,5):tongue((x,y,.51),pi/2,1.2,.105,[tip,body,base],.3)
  else:bead(x,y,.52,.08+k*.009,tip)
render('T_GroveWakes',8)
