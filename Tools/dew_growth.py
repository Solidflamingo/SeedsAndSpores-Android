"""A 64 frame sprouting seed badge for growth and seed boosts. Run in Blender."""
from pathlib import Path
exec(Path(__file__).with_name('grove_motion.py').read_text().split('for i in range(256):')[0])
for i in range(64):
 center=Vector((2*(i%8)-7,7-2*(i//8),0))
 t=i/63
 pop=min(t*4,1)
 k=.1+.9*(1-(1-pop)**3)+.17*sin(pop*pi)
 y=-.12+.14*sin(pi*t)-.32*(1-pop)**2
 a=sin(tau*t)*.1
 for sign in [-1,1]:
  open=min(1,max(0,(t-.12)*2.8))
  length=.67*k*open
  if length>.001:
   angle=sign*(.42+open*.72+.17*sin(open*pi)+.14*sin(t*9))
   petal((0,y-.27,.02),angle,length,.20*open,[3,4,14],.28,.13*sign,True)
   petal((0,y-.26,.065),angle,length*.84,.025*open,[14,14,2],.28,.1*sign,True)
   petal((0,y-.25,-.04),angle*1.48,length*.74,.162*open,[3,15,4],.09,.14*sign,True)
 rings=[(h*k,w*k,.79*w*k,.12,0) for h,w in [(-.34,.003),(-.31,.14),(-.19,.27),(-.05,.31),(.10,.28),(.28,.17),(.46,.006)]]
 shape((0,y,.1),(0,0,a),rings,16,[0,0,0,1,1,1])
 bead(-.1*k,y+.083*k,.46,.051*k,2,1.64)
 bead(-.05*k,y+.19*k,.42,.021*k,2)
 if t>.25:
  for j in range(9):
   u=max(0,(t-.25-j%3*.039)*1.45)
   if 0<u<1:
    angle=tau*j/9+u*.31
    dist=.31+.53*(1-(1-u)**2)
    bead(dist*cos(angle),dist*sin(angle),.1,.044*sin(pi*u),[1,2,14][j%3])
scene.cycles.samples=8
scene.render.resolution_x=scene.render.resolution_y=1024
render('T_DewGrowth',8)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'DewGrowth.blend'))
