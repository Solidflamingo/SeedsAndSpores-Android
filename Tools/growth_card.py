"""Garden growth card. A small carved relief rendered once for the mobile HUD."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'leaf_keys.py').read_text().split('for i,(face,hi,shade,trim)')[0])
xx=yy=0

def face(points,z,color):
    relief('Inlay',[(x,y,z) for x,y in points],[tuple(range(len(points)))],[color])
def oval(x,y,r,z,col):
    face([(x+r*cos(i*pi/12),y+r*sin(i*pi/12)) for i in range(24)],z,col)
def plaque(inset,z,col,dy=0):
    pts=[]
    for k,(a,b) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        r=(46 if k%2 else 20)-inset
        for j in range(18):
            t=pi/2*(k+j/17)
            pts.append((a*(550-inset-r)+r*cos(t),b*(186-inset-r)+r*sin(t)+dy))
    face(pts,z,col)
# Walnut edge, gilt lip and two fine bevels around a dark enamel well.
for i,(d,c,h) in enumerate(((0,'071b20',-3),(2,'69402a',-2),(4,'ffdd91',0),
    (7,'b78549',1),(9,'1d392e',1),(11,'33634d',1),(13,'102b2b',1))):
    plaque(d,i,c,h)

def curl(p,w,z,col):
    a,b,c,d=p
    edge=[]
    for i in range(42):
        t=i/41; u=1-t
        x,y=[u**3*a[n]+3*u*u*t*b[n]+3*u*t*t*c[n]+t**3*d[n] for n in (0,1)]
        dx,dy=[u*u*(b[n]-a[n])+2*u*t*(c[n]-b[n])+t*t*(d[n]-c[n]) for n in (0,1)]
        r=w*(1-.76*t)/(dx*dx+dy*dy)**.5
        edge.extend([(x+dy*r,y-dx*r,z),(x-dy*r,y+dx*r,z)])
    relief('Stem',edge,[(i,i+1,i+3,i+2) for i in range(0,len(edge)-2,2)],[col]*41)

def blossom(x,y,r):
    for i in range(5):
        a=i*pi*.4
        oval(x+.57*r*cos(a),y+.57*r*sin(a),.41*r,16+i*.1,'ffedba')
    oval(x,y,.41*r,18,'d17822')
    oval(x-1,y+1,.31*r,19,'ffcd51')

# Foliage follows the outer seam. Keep the inside clear for multi-line traits.
for pts in [
    ((-525,-166),(-465,-124),(-394,-211),(-216,-171)),
    ((-523,-163),(-475,-192),(-393,-111),(-362,-168)),
    ((-520,-164),(-569,-123),(-515,-66),(-546,31)),
    ((523,170),(450,187),(424,147),(337,176)),
    ((517,166),(550,172),(537,115),(543,51))]:
    curl(pts,6,8,'14332c')
    curl(pts,3.4,9,'a1c65d')
for x,y,a,l in [(-530,-156,1.9,46),(-531,-158,1.16,60),(-526,-159,.55,68),(-524,-164,.09,54),
    (-509,-170,-.41,45),(-467,-159,.49,36),(-435,-165,-.45,38),(-403,-169,.32,26),
    (-532,-88,1.09,26),(505,168,3.53,35),(516,165,2.49,30),(523,160,4.95,32),(464,171,3.28,26)]:
    bud(x,y,a,l,l*.23,'3b8750','a8d755' if l%2==0 else '74b341')
blossom(-516,-158,18)
blossom(-481,-159,10)
blossom(516,165,10)
bpy.ops.object.camera_add(location=(0,0,130))
cam=scene.camera=bpy.context.object
cam.data.type='ORTHO';cam.data.ortho_scale=1120;cam.data.clip_end=450
scene.render.engine='CYCLES';scene.cycles.samples=8;scene.cycles.use_denoising=False
scene.render.film_transparent=True;scene.view_settings.view_transform='Standard'
scene.render.resolution_x=1120;scene.render.resolution_y=400;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
root=tools.parents[1]
scene.render.filepath=str(root/'Exports'/'GroveUI'/'T_GrowthCard.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'GrowthCard.blend'))
bpy.ops.render.render(write_still=True)
