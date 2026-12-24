"""Botanical HUD reliefs. Pixel-space atlas coordinates match the Canvas UVs."""
from pathlib import Path
from math import tau
tools=Path(__file__).resolve().parent
exec((tools/'leaf_keys.py').read_text().split('for i,(face,hi,shade,trim)')[0])
def origin(x,y):
    global xx,yy
    xx=x-1024;yy=512-y
def fill(p,z,c):
    relief('Inlay',[(x,y,z) for x,y in p],[tuple(range(len(p)))],[c])
def ellipse(x,y,w,h,z,c,n=48):
    fill([(x+cos(i*tau/n)*w,y+sin(i*tau/n)*h) for i in range(n)],z,c)
shadow='091a21';gold='e5ab56';cream='ffe5a1';top='2a5143';ink='102b2b'
def sprig(x,y,s=1,d=1):
    for k,(a,w,b,c) in enumerate([(.3,53,'5b983d','abd354'),(.97,40,'2d7347','79b946'),(-.43,30,'3a7b45','8ebe49')]):
        bud(x,y,a if d==1 else pi-a,w*s,10*s,b,c)
    ellipse(x,y,5*s,5*s,16,gold)
    ellipse(x,y+1*s,3*s,3*s,17,cream)
def leafpanel(w,h,r,tones,stagger=0):
    for z,(delta,col) in enumerate(tones):
        a=w-delta;b=h-delta
        p=[]
        for k,(q,t) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]):
            rad=r*(1 if k%2 else .42)-delta*.32
            for j in range(16):
                an=pi*.5*(k+j/15)
                p.append((q*(a-rad)+rad*cos(an),t*(b-rad)+rad*sin(an)+(.8*z-2)+stagger*q))
        fill(p,z,col)
# A scalloped collar with radial facets, used as a tintable rarity rim.
for n in range(4):
    origin(128+n*256,128)
    if n in (0,1,3):
        for z,(r,col) in enumerate(([(121,'ffffff'),(115,'adadad'),(111,'ffffff')] if not n else
              [(105,'081c20'),(100,'40604b'),(97,'193833'),(87,'14302e'),(72,'102b2c')] if n==1 else
              [(112,'0d2424'),(105,'917443'),(101,'204739'),(91,'16342d')])):
            p=[]
            for j in range(128):
                a=tau*j/128
                rad=r*(1+.025*cos(8*a))
                p.append((cos(a)*rad,sin(a)*rad))
            fill(p,z,col)
        if n==3:sprig(-72,-69,.66)
    if n==2:
        for d in [-1,1]:
            for j in range(5):
                a=d*(.2+j*.26)
                x=100*sin(a);y=-100*cos(a)
                bud(x,y,pi/2-d*(1.6-j*.27),36,10,'3b8042','bdda6c')
        ellipse(0,-103,11,11,16,cream)
# A softly ridged stem for the five seed sockets.
origin(1104,480)
for j in range(72):
    y=440-j*12.4;x=10*sin(j*pi/9)
    ellipse(x,y,9,15,1,'16372d',10);ellipse(x,y,5,13,2,'629447',10)
    if j%18==9:
        bud(x,y,.46,63,13,'45763c','b2ce51');bud(x,y,3.33,47,10,'31663b','8cb445')
# Right-pointing leaf labels, with a finial on the stem.
origin(1456,68)
for i,(w,h,c) in enumerate([(257,59,shadow),(252,55,'ffffff'),(247,51,'c3c3c3')]):
    fill([(w,0),(w-60,h-3),(0,h),(-w+72,h),(-w+25,h*.76),(-w,0),(-w+25,-h*.76),(-w+72,-h),(w-55,-h+3)],i,c)
origin(1456,210)
leafpanel(250,57,52,[(0,shadow),(4,'c2944b'),(7,'456844'),(12,'183932')])

# Long wave and resource carved surrounds.
tones=[(0,shadow),(3,'8b5736'),(6,'f3c878'),(9,'443426'),(11,'2a6249'),(15,'12332e')]
for j in range(2):
    origin(512,335+j*152)
    leafpanel(501,68,64 if j==0 else 95,tones)
    if j==1:
        for d in [-1,1]:bud(d*472,10,3.4 if d==1 else -.25,30,6,'af7939','ffda80')
# Plant information card, backing for the menu, seed shop and recipe book.
origin(512,791)
leafpanel(503,213,85,[(0,shadow),(4,'98623e'),(7,'edc982'),(11,'0c2028'),(14,'20403a'),(18,'102a2b')])
sprig(-474,-182,.69,1)
origin(1610,666)
leafpanel(426,333,88,[(0,'0c171c'),(4,'855537'),(6,'efd285'),(8,'3a2e29'),(12,'395c42'),(16,'123531')])
# The title row, controls and outer margins stay free of ornaments.
# Folded gold accent for the seed selector.
origin(1896,142)
for j in range(8):
    bud(0,0,j*pi/4,115,29,'e29737','ffd955')
ellipse(0,0,77,77,17,'6f4623')
ellipse(0,0,69,69,18,'ffd972')
bpy.ops.object.camera_add(location=(0,0,130))
cam=scene.camera=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=2048;cam.data.clip_end=450
scene.render.engine='CYCLES';scene.cycles.samples=12;scene.cycles.use_denoising=False
scene.render.film_transparent=True;scene.view_settings.view_transform='Standard'
scene.render.resolution_x=2048;scene.render.resolution_y=1024;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
root=Path(__file__).resolve().parents[2]
scene.render.filepath=str(root/'Exports'/'GroveUI'/'T_GroveTrims.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Source'/'GroveTrims.blend'))
bpy.ops.render.render(write_still=True)
