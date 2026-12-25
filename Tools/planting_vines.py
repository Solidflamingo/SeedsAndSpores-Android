"""Pending planting marker. A small carved relief rendered once for the mobile HUD."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'leaf_keys.py').read_text().split('for i,(face,hi,shade,trim)')[0])
xx=yy=0

def face(points,z,color):
    relief('Inlay',[(x,y,z) for x,y in points],[tuple(range(len(points)))],[color])
def oval(x,y,r,z,col):
    face([(x+r*cos(i*pi/12),y+r*sin(i*pi/12)) for i in range(24)],z,col)

# A square bed with a braided rim. The sprout is animated separately.
def edge(t):
    c,s=cos(t),sin(t)
    k=(abs(c)**7+abs(s)**7)**(-1/7)
    return c*k,s*k
for i,(r,col) in enumerate([(115,'193a26'),(111,'ffe18a'),(106,'36733f'),(100,'5e4029'),(93,'452d24')]):
    face([(x*r,y*r) for x,y in (edge(j*pi/96) for j in range(192))],i,col)
for j in range(72):
    a=j*2.4; r=36+((j*17)%51)
    x,y=edge(a)
    oval(x*r,y*r,2+(j%4),5,'573625' if j%2 else '38291e')
for k in range(2):
    v=[]
    for j in range(257):
        a=j*pi/128
        x,y=edge(a)
        for w in (-3,3):
            r=99+sin(a*12+pi*k)*6+w
            v.append((x*r,y*r,7+k))
    relief('Twining stem',v,[(j,j+1,j+3,j+2) for j in range(0,512,2)],['8ab736' if k else 'd8c55c']*256)
for j in range(32):
    a=(j+.04)*pi/16
    x,y=edge(a)
    vx,vy=edge(a+.05)
    theta=math.atan2(vy-y,vx-x)
    bud(99*x,99*y,theta+(.55 if j%2 else -.42),30,9,'c2ec60' if j%3 else 'f5ea68','559d40')
for j in range(4):
    x,y=edge(pi/4+j*pi/2)
    for k in range(5):
        a=2*pi*k/5
        oval(102*x+9*cos(a),102*y+9*sin(a),6,18,'fff2b8')
    oval(102*x,102*y,6,19,'f9a423')
bpy.ops.object.camera_add(location=(0,0,130))
cam=scene.camera=bpy.context.object
cam.data.type='ORTHO';cam.data.ortho_scale=256;cam.data.clip_end=450
scene.render.engine='CYCLES';scene.cycles.samples=8;scene.cycles.use_denoising=False
scene.render.film_transparent=True;scene.view_settings.view_transform='Standard'
scene.render.resolution_x=256;scene.render.resolution_y=256;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
root=tools.parents[1]
scene.render.filepath=str(root/'Exports'/'GroveUI'/'T_PlantingVines.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'PlantingVines.blend'))
bpy.ops.render.render(write_still=True)
