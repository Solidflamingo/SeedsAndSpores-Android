"""Export just the keeper's head and coat, preserving the existing limb pivots."""
from pathlib import Path
import numpy as np
tools=Path(__file__).resolve().parent
exec((tools/'garden_trails.py').read_text().split('# Reuse the hand built')[0])
# Long-haired field keeper. Face +X. The braid, loose fringe, copper bandanna and one bare
# shoulder are intentionally asymmetric so the silhouette reads even on a small screen.
palette.clear()
skin='be6842'; lit='eea063'; bronze='86442d'; dark='251728'; wine='49202b'; auburn='752f27'
jade='185652'; fern='398467'; saffron='ffb228'; copper='cc411a'; ochre='ef6321'
def strand(c,pts,rr,n=7):
    # Parallel-transport a tapered section through the lock instead of stacking spheres.
    points=list(map(Vector,pts))
    base=len(verts)
    prev=Vector((0,1,0))
    if c not in palette:palette.append(c)
    def f(seq):faces.append(seq);inks.append(palette.index(c))
    for i,p in enumerate(points):
        t=(points[min(i+1,len(pts)-1)]-points[max(i-1,0)]).normalized()
        across=prev-t.dot(prev)*t
        if across.length<.01:across=t.orthogonal()
        across.normalize();prev=across
        up=t.cross(across)
        for j in range(n):
            a=tau*j/n
            verts.append(.01*(p+rr[i]*(across*cos(a)+up*sin(a))))
            if i:
                q=base+i*n+j; nxt=q+1 if j+1<n else q+1-n
                f((q-n,nxt-n,nxt,q))
    f(tuple(reversed(range(base,base+n))))
    f(tuple(range(len(verts)-n,len(verts))))
def cord(c,a,b,r):rod(c,a,b,r,n=6)
def sculpt(c,levels,sides=12):
    # Cross sections define jaw, cheek planes, collar and chest.
    if c not in palette:palette.append(c)
    start=len(verts)
    for i,(z,x,rx,ry) in enumerate(levels):
        for j in range(sides):
            a=tau*j/sides
            verts.append(Vector((x+rx*cos(a),ry*sin(a),z))*.01)
            if i:
                a=start+i*sides+j;b=a+1 if j<sides-1 else a+1-sides
                faces.append((a-sides,b-sides,b,a));inks.append(palette.index(c))
    faces.append(tuple(reversed(range(start,start+sides))));inks.append(palette.index(c))
    faces.append(tuple(range(len(verts)-sides,len(verts))));inks.append(palette.index(c))
sculpt('293748',[(26,0,15,21),(39,0,17,25),(48,0,14,19)])
sculpt(jade,[(32,0,20,27),(53,1,14,21),(74,1,20,31),(85,-1,17,34),(92,0,12,17)])
sculpt(lit,[(65,16,5,4),(82,11,12,24),(92,4,13,24),(94,0,10,12)])
rod(skin,(0,0,85),(2,0,106),13,11,10)
for k in (-1,1):
    strand(fern,[(6,21*k,90),(20,15*k,81),(21,5*k,65),(17,3*k,47)],[6,6,4,3],6)
    cord('d69146',(10,23*k,88),(17,16*k,47),2)
    for z in (54,61,68):cord(cream,(19,11*k,z),(20,11*k,z+3),.94)
sculpt(leather,[(42,0,19,24),(46,0,20,26),(52,0,18,24)])
oval(gold,(20,0,47),(3,8,6));oval(dark,(22,0,47),(3,5,3))
oval('8b4027',(9,24,42),(12,9,12));oval(straw,(11,27,46),(12,9,6))
# Printed orange neckerchief, free end swept behind.
piece(copper,(0,0,88),[(0,17),(4,22),(12,15)],14,(1,1.17,1))
strand(ochre,[(-12,14,93),(-30,25,89),(-51,31,74),(-62,21,78)],[6,8,6,.6])
strand(saffron,[(2,21,93),(15,15,90),(22,4,87),(15,-16,90),(0,-20,95)],[2]*5)
# Angular cheeks and an upturned chin. Dark brows and a single crooked smile.
sculpt(skin,[(96,9,11,10),(100,7,17,14),(108,4,19,20),(121,2,21,22),(136,0,19,19),(141,0,12,13)],14)
sculpt(lit,[(100,18,7,10),(107,14,11,16),(114,14,10,18),(124,12,11,18),(131,12,8,15)],12)
for k in (-1,1):
    oval(skin,(1,21*k,111),(6,4,7),n=7)
    # Slim almond eyes set well back under the brow.
    strand(cream,[(23,5*k,115),(22,10*k,116),(20,15*k,117)],[.45,2.6,.65])
    oval('1a3637',(23,9.5*k,116),(1.7,2.5,2.6),n=7)
    strand(dark,[(24,4*k,119),(22.7,11*k,122),(19.5,17*k,122)],[1.7,2.2,.48])
    cord(bronze,(22,13*k,110),(19,16*k,112),.8)
    for i in range(4):cord(bronze,(23-i*.6,(3+i*2)*k,99+i*.55),(23-i*.6,(4+i*2)*k,101+i*.55),.56)
strand(skin,[(23,0,117),(27,0,111),(25,0,110)],[1.4,3,2])
strand(wine,[(25,-6,106),(25.6,0,105),(25,6,107)],[.75,.95,.5])
oval(gold,(2,-23,106),(2.1,2.1,4.5),n=7)
# Long waved hair layered over the back and gathered to one side.
sculpt(dark,[(105,-9,18,18),(124,-4,25,24),(135,-2,24,24),(144,-3,15,15),(146,-5,7,7)])
for i in range(9):
    y=(i-4)*4.6
    strand([wine,dark,auburn,dark][i%4],[(15,y,133-abs(y)*.21),(-5,y*1.14,143-abs(y)*.22),(-21,y,131),(-27,y,115),(-30,y+7,95),(-42,y*.74+14,75),(-52,y*.45+23,64+i%3*6)],[4,6,6.6,6,7,5,.5])
for k in (-1,1):
    strand(wine,[(0,k*17,137),(12,k*21,124),(8,k*21,106),(14,k*21,98),(15,k*27,79)],[6,6,4,5,.45])
    strand(auburn,[(4,k*17,137),(13,k*20,127),(10,k*21,108),(14,k*21,101)],[3,3,1.3,.1])
# Wind-blown forelock and a woven saffron sash, visible from high camera angles.
for i in range(3):
    strand([dark,auburn,wine][i],[(2,12-i*5,141),(16,8-i*7,141),(24,-2-i*6,134),(22,-14-i*3,126),(18,-21,112-i*2)],[5,6,5,3,.3])
for z,r,c0 in [(130,7,copper),(133,4,ochre),(128,1.6,saffron)]:
    strand(c0,[(24*cos(t*.196),27*sin(t*.196),z-2*sin(t*.196)) for t in range(33)],[r]*33)
for i in range(9):
    t=(i-4)*.33
    cord(cream,(31*cos(t),34*sin(t),130),(31*cos(t+.08),34*sin(t+.08),132),1.)
oval(saffron,(-12,29,129),(7,7,5))
for j in [0,1]:
    strand(ochre,[(-12,28,128),(-29,35,121),(-50-j*8,34-j*7,124-j*21),(-66-j*5,25,111-j*18)],[4,6,5,1])
# Seat the keeper's stitched hat above the longer fringe. Preserve the brim's tilt
# so his face and loose hair stay visible as the shovel swings.
start_hat=len(verts)
exec(source[source.index('# Keeper hat.'):source.index("save('SM_Keeper')")])
for v in verts[start_hat:]:
    v*=.79
    v.z+=.415
part('Coat',(0,0,0))
for k in (-1,1):
    oval(fern,(0,31*k,78),(13,12,14))
    rod(cream,(2,32*k,72),(7,36*k,66),12,11,10)
    strand(lit,[(7,36*k,67),(14,41*k,56),(24,46*k,55)],[9,7,6])
    rod(leather,(14,42*k,55),(22,45*k,54),8,7)
    oval('783821',(25,47*k,54),(9,8,8))
    if k<0:
        rod('874421',(30,-50,9),(20,-49,100),3.6)
        piece('bed5cf',(30,-50,0),[(2,2),(18,14),(30,15),(32,5)],8,(1,.24,1))
        rod(gold,(28,-50,27),(27,-50,34),5)
        rod(leather,(20,-59,100),(20,-39,100),4)
        rod(saffron,(20,-56,100),(20,-42,100),4.4)
    part('Spade' if k<0 else 'Sleeve',(0,32*k,74))
oval(dark,(6,0,8),(19,10,8))
rod(leather,(0,0,6),(0,0,30),10,9)
rod('293748',(0,0,28),(0,0,42),10,12)
ring(straw,21,11,3)
part('Boot',(0,0,39))
# The original colours stay flat. Weave two directions of thread into the new canvas.
N=1024
rgba=np.ones((N,N,4),np.float32)
gy,gx=np.mgrid[0:64,0:64]
loom=1+.095*np.sin((gx+gy)*1.15)+.065*np.sin((gx-gy)*.78)+.055*np.cos(gy*.5)
for idx,c in enumerate(palette):
    x=64*(idx%16)
    y=64*(15-idx//16)
    col=np.array([int(c[i:i+2],16)/255. for i in (0,2,4)])
    canvas=c in (jade,fern,copper,ochre,saffron,hatRust,hatCopper,hatUmber,hatLight)
    rgba[y:y+64,x:x+64,:3]=np.clip(((col+.055)/1.055)**2.4 * (loom[...,None] if canvas else 1),0,1)
img=bpy.data.images.new("T_RangerLoom",N,N,alpha=False,float_buffer=True)
img.pixels.foreach_set(rgba.ravel())
scene=bpy.context.scene
scene.view_settings.view_transform='Standard'
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_depth='8'
scene.render.image_settings.color_mode='RGB'
img.save_render(str(out.parent/'Garden'/'T_RangerLoom.png'),scene=scene)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'RangerCoat.blend'))
