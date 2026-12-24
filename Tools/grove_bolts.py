"""Three silhouettes for each seed family. +X points downrange, local YZ is width."""
from pathlib import Path
exec((Path(__file__).parent/'nectar.py').read_text().split('for name,body')[0])
for style,dark,mid,hot in [
 ('Chime','6053cc',blue,ice),('Sun','b60936','ff9b14',yellow),
 ('Fluff','6053cc','86cfff',ivory),('Pearl','4c185e',lilac,ivory),
 ('Acorn','6d3017','67c338',citron),('Dew','6053cc',aqua,ice),
 ('Cap','4c185e',violet,lilac),('Poppy',berry,coral,yellow)]:
 for stage in range(3):
  def axis(x,r,a):return Vector((x,r*cos(a),r*sin(a)))
  def ray(a,x,r,end,w,col):rod(col,axis(x,r,a),axis(*end,a),w,.6,6)
  # A dark back, coloured body and bright nose keep each pod readable against grass.
  oval(dark,(-5,0,0),(19,21,21),n=9)
  oval(mid,(4,0,0),(20,20,20),n=10)
  if style=='Chime':
   for j in range(6):
    a=j*tau/6
    ray(a,1,13,(36,0),7,ice if j%2 else aqua)
    if stage:ray(a,-4,14,(-21-stage*6,20+3*stage),6,blue if j%2 else ice)
  elif style=='Sun':
   for j in range(6+stage*2):
    a=j*tau/(6+stage*2)
    oval(hot if j%2 else mid,axis(-2,19,a),(11,9+stage*2,5),(a,0,0),6)
   oval('6d3017',(20,0,0),(7,14,14),n=8)
  elif style=='Fluff':
   for j in range(4+stage*2):
    a=j*tau/(4+stage*2)
    oval(hot,axis(-8,16,a),(17,8,7),(a,0,-.45),6)
  elif style=='Cap':
   oval(mid,(11,0,0),(15,23,23),n=10)
   for j in range(4+stage):bead(hot,axis(20,16,j*tau/(4+stage)),5)
  elif style=='Acorn':
   oval('bf5923',(-11,0,0),(13,22,22),n=9)
   for j in range(3+stage):ray(j*tau/(3+stage),-9,14,(-30,18+stage*3),8,hot)
  elif style=='Dew':
   rod(mid,(-8,0,0),(-36,0,0),17,1,9)
   for j in range(2+stage):bead(ice,axis(-19,15,j*tau/(2+stage)),5)
  elif style=='Pearl':
   oval(ivory,(9,0,0),(17,18,18),n=10)
   for j in range(3+stage):
    a=j*tau/(3+stage)
    oval(lilac,axis(-7,17,a),(16,6,9),(a,0,-.52),7)
  else:
   for j in range(5):
    a=j*tau/5
    oval(coral,axis(-5,16,a),(16,7,10),(a,0,-.33),7)
    bead('392132',axis(15,15,a),3)
  bead(ivory,(14,-10,11),5)
  if stage and style!='Chime':
   for j in range(3):ray(j*tau/3,-7,13,(-28,23),5,hot)
  if stage==2:
   for j in range(3):
    a=j*tau/3+.6
    ray(a,-11,10,(-41,12),7,hot)
    bead(ivory,axis(-30,25,a),4)
  emit('Bolt'+style+str(stage))
assert len(palette)==colors
bpy.ops.wm.save_as_mainfile(filepath=str(tools.parents[1]/'Source'/'GroveBolts.blend'),compress=True)
