"""Five transparent impact takes, 48 frames each. Order matches the combat HUD."""
from pathlib import Path
exec((Path(__file__).parent/'grove_motion.py').read_text().split('for i in range(256):')[0])
for col in ('be1532','fa394b','532138','3e4356','86869b','c0deff','1558bc','8623b9','427716'):
 m=mats[3].copy()
 m.name=col
 p=m.node_tree.nodes.get('Principled BSDF')
 rgb=tuple((int(col[j:j+2],16)/255)**2.2 for j in (0,2,4))+(1,)
 for key in ('Base Color','Emission Color'):p.inputs[key].default_value=rgb
 mats.append(m)
def puff(x,y,z,r,shade):
 for dx,dy,k in [(-.52,0,.61),(.44,.13,.66),(0,.45,.72),(0,0,.76)]:
  bead(x+r*dx,y+r*dy,z+.1*r*k,r*k,shade)
def tongue(pos,a,h,w,ink,bend):
 shape(pos,(0,0,a),[(u*h,w*r,.55*w*r,0,bend*w*sin(u*5)) for u,r in [(0,.12),(.23,.98),(.48,.7),(.75,.37),(1,.01)]],6,ink)
for i in range(240):
 center=Vector((2*(i%16)-15,15-2*(i//16),0))
 style=i//48
 t=(i%48+.5)/48
 rng=random.Random(318+style)
 # A coloured contact flash, then several independently timed groups.
 if t<.23:bead(0,0,.44,.22*sin(pi*(t+.05)/.28),[1,12,2,14,5][style],.8)
 for j in range(26):
  a=j*2.4+rng.uniform(-.22,.22)
  d=rng.uniform(.13,.36) if j in (2,5,9) else rng.uniform(.39,.82)
  u=(t-rng.uniform(0,.11))*rng.uniform(1.03,1.4)
  if not 0<u<1:continue
  k=sin(pi*u)**.55
  r=d*(1-(1-u)**5)
  x,y=r*cos(a),.76*r*sin(a)
  lift=.36*sin(pi*u)*(1.-u)
  if j<4 and style in (1,2,3):
   puff(x*.48+.12*u,y*.42+.35*u,-.55,.16*k,[0,21,20,15][style])
  if j>=12:
   bead(x,y+lift,.33,.034*k*(1+j%2*.45),[1 if j%2 else 16,10,9,14,5][style],1.45)
  elif style==0:
   petal((x*.62,y*.62+lift,.02*j),a-pi/2+.65*u,.32*k,.121*k,[16,17,17,8],.22,sin(j+u*7)*.8)
   bead(x*.54,y*.54,.28,.036*k,18)
  elif style==1:
   if j%2==0:puff(x*.62,y*.6+.18*u,-.24,.127*k,21)
   for tilt,h in [(0,1),(.58,.46),(-.58,.38)]:
    tongue((x*.53,y*.53,.014*j),a-pi/2+tilt,h*.39*k,.062*h*k,[22,11,12,10],0)
  elif style==2:
   puff(x*.78+.09*u,y*.62+.32*u,-.21,.144*k,19 if j%2 else 20)
   tongue((x*.78,y*.78-.08,.019*j),.18*cos(j),(.32+.12*sin(j))*(1-u*u),.105*k,[2,1,0,8],.53*cos(10*u+j))
  elif style==3:
   puff(x*.83,y*.8,-.15,.116*k,24 if j%2 else 15)
   b=.104*k*(1. if u<.65 else .18)
   bead(x*.88,y*.75+.33*u,.14,b,13)
   bead(x*.88-.27*b,y*.75+.33*u+.36*b,.14+.84*b,.24*b,2)
  else:
   a+=u*2.5
   x,y=r*cos(a),.77*r*sin(a)
   puff(x*.69,y*.69,-.24,.11*k,23)
   petal((x,y,.015*j),a,.29*k,.074*k,[6,7,5,10],.25,cos(j+u*6),True)
render('T_GroveSplashes',16)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'SplashFilm.blend'),compress=True)
