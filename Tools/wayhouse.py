"""Run with Blender --background --python Wayhouse.py in the game's Source folder."""
from pathlib import Path
tools=Path(__file__).resolve().parent
here=tools.parents[1]/'Source'
exec((tools/'garden_village.py').read_text().split("# The Keeper's cottage.")[0])
random.seed(617)
# A potting shed grown from an acorn. The sun crest is visible from above.
piece('716c53',(0,0,0),[(0,69),(10,70),(15,61)],12)
piece('fff0be',(0,0,10),[(0,54),(49,56),(62,62),(69,62)],16)
ring(leather,14,56,8);ring(teal,22,56,4);ring(leather,62,60,10)
for j in range(8):
 a=tau*(j+.5)/8
 rod(leather,(54*cos(a),54*sin(a),18),(58*cos(a),58*sin(a),69),4,6,6)
# The four arches have a dark throat and a lit wooden sill under the eaves.
for side in range(4):
    start=len(verts)
    for depth,col,r in [(55,leather,26),(58,tan,23),(61,teal,21),(64,'2c2022',18)]:
        rod(col,(0,-depth,38),(0,-depth-3,38),r,n=20)
        box((0,-depth-1.5,25),(r,1.5,13),col)
    box((0,-65,15),(19,4,2),gold)
    for s in (-1,1):
        box((22*s,-62,26),(3,4,13),teal)
        pip((22*s,-66,36),3,honey)
    turn=Euler((0,0,side*pi*.5)).to_matrix()
    for i in range(start,len(verts)):
        verts[i]=turn@verts[i]
ring(teal,65,62,8)
for z in [8,14]:
 box((0,-84+z, z),(31,10,4),tan if z==14 else leather)
for sign in (-1,1):
 x=sign*42
 door(x,-37,44,11,True)
 leaves((x,-46,12),22,6)
 flower(x,-54,23,9,cream,5)
# A tilted mossy chimney.
rod(leather,(37,19,65),(53,22,129),12,9,8)
piece(rust,(53,22,124),[(0,14),(9,15),(13,12)],8)
ring(dark,137,9,1,(53,22))
# Golden scalloped eaves, dark brown dripline, leaf rosette on the roof.
piece(leather,(0,0,0),[(67,59),(74,72),(77,70),(112,30)],18)
slates((0,0,0),[(76,70),(93,52),(114,34),(124,10)],12,[coral,straw,'ffcf69',tan,straw,coral])
for s in (-1,1):
 box((s*14,-61,99),(21,22,5),teal,(0,s*.64,0))
 box((s*14,-81,99),(22,2,5),aqua,(0,s*.64,0))
box((0,-58,86),(20,14,11),leather)
door(0,-74,86,11,True)
for j in range(7):blade((0,0,131),tau*j/7,50,16,lime if j%2 else green,-25)
# Sunflower crest on the ridge, dark contrasting disk.
for j in range(10):
 a=tau*j/10
 piece('ffd020',(16*cos(a),16*sin(a),136),[(-4,.58),(0,1),(4,.8)],7,(16,8,1),(0,-.29,a))
piece(leather,(0,0,137),[(0,13),(6,14),(10,10)],11)
for j in range(6):
 pip((8*cos(j*1.047),8*sin(j*1.047),147),1.7,tan)
for i in range(8): blade((-52,7,10),i*tau/8,23,7,green if i%2 else leaf,14)
out=here.parent/'Exports'/'Garden'
out.mkdir(exist_ok=True)
# Paint the face palette into materials for the small Field Guide portrait.
colors=list(inks)
save('SM_GroveWayhouse')
ob=bpy.data.objects['SM_GroveWayhouse']
for code in palette:
    mat=bpy.data.materials.new(code)
    mat.diffuse_color=tuple((int(code[k:k+2],16)/255.)**2.2 for k in (0,2,4))+(1.,)
    ob.data.materials.append(mat)
for poly,idx in zip(ob.data.polygons,colors):poly.material_index=idx
src=(tools/'wave_portraits.py').read_text()
exec(src[src.index('sc=bpy.context.scene'):src.index('names=[]')].replace('1,-.77,.55','.42,-1,.78'))
rot=camera.rotation_euler.to_matrix()
pts=[rot.transposed()@v.co for v in ob.data.vertices]
low=Vector(min(p[k] for p in pts) for k in range(3))
high=Vector(max(p[k] for p in pts) for k in range(3))
camera.location=rot@((low+high)*.5)+direction*9
camera.data.ortho_scale=max((high-low)[:2])*1.07
sc.render.filepath=str(out/'T_Wayhouse.png')
bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(here/'GroveWayhouse.blend'))
