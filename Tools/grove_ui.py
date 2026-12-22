"""Draw the garden's enamel, hammered brass and painted action symbols."""
from PIL import Image,ImageDraw,ImageColor,ImageFilter
from pathlib import Path
import numpy as np
from math import sin,cos,pi
out=Path(__file__).resolve().parents[2]/'Exports'/'GroveUI'
out.mkdir(exist_ok=True)
rng=np.random.default_rng(382)
def init(w,h,s=3):
    global im,d,S,W,H
    W=w;H=h;S=s
    im=Image.new('RGBA',(w*s,h*s));d=ImageDraw.Draw(im)
def save(name):
    im.save(out/('T_'+name+'.png'))
def pts(points):return [(int(x*S),int(y*S)) for x,y in points]
def line(p,c,w=1):d.line(pts(p),'#'+c,max(1,int(w*S)),joint='curve')
def circle(x,y,r,c):d.ellipse(pts([(x-r,y-r),(x+r,y+r)]),'#'+c)
def poly(p,c):d.polygon(pts(p),'#'+c)
def leaf(x,y,x2,y2,r,c):
    a=x2-x;b=y2-y;l=max(1,(a*a+b*b)**.5)
    def pt(u,v):return x+u*a+v*b*r/l,y+u*b-v*a*r/l
    poly([pt(u,v) for u,v in [(0,0),(.22,.82),(.51,1),(.78,.66),(1,0),(.64,-.72),(.37,-.83)]],c)
    line([(x,y),pt(.77,.1)],'e0e883',.8)
def panel(name,w,h,r,top,bot,deco=False,s=3,thin=False):
    init(w,h,s)
    def bevel(i,c):
        d.rounded_rectangle(pts([(i,i),(w-i-.5,h-i-.5)]),radius=max(1,(r-i)*S),fill=c)
    for i,col in enumerate(['#101f24','#765137','#ffe7a0','#ad793f','#361f21']):
        bevel(i*(.5 if thin else 1),col)
    a=2.5 if thin else 5
    y,x=np.mgrid[0:h*S,0:w*S]
    t=(.5*(1-np.cos(y/(h*S)*pi))*.95+np.sin(x/(w*S)*pi)*.12)
    start=np.array(ImageColor.getrgb('#'+top))
    end=np.array(ImageColor.getrgb('#'+bot))
    v=start+(end-start)*t[:,:,None]+rng.normal(0,2.2,(*y.shape,1))
    v+=np.exp(-((y/S-a)/1.7)**2)[:,:,None]*34
    v+=np.exp(-((y/S-h+a)/2.3)**2)[:,:,None]*14
    mask=Image.new('L',im.size);ImageDraw.Draw(mask).rounded_rectangle(pts([(a,a),(w-a-.5,h-a-.5)]),max(1,(r-a)*S),255)
    im.paste(Image.fromarray(v.clip(0,255).astype('uint8')),(0,0),mask)
    if deco:
        for j in [1,-1]:
            b=6 if j==1 else w-6
            for k in range(3):
                leaf(b+j*5,h-10,b+j*(11+k*12),h-42+k*14,5+k,['437953','659647','99b95e'][k])
            circle(b+j*7,h-11,4,'864936');circle(b+j*7,h-12,3,'ffc95e')
    save(name)
for n,w,h,r in [('Dock',354,98,17),('Summary',310,96,18),('Strip',244,44,21),('Map',116,116,13),('Journal',988,592,27),('Inset',288,441,17),('Toast',376,34,16)]:
    panel(n,w,h,r,'2b5350' if n!='Map' else '457158','112633' if n!='Map' else '224942',n in ['Journal','Inset'],1 if n=='Journal' else 2, h<60)
for n,a,b in [('Pine','426560','183736'),('Bud','83b951','277348'),('Honey','d9953c','9c4c27'),('Soil','193e39','11272c')]:
    panel(n,114,36,11,a,b,thin=True)
panel('Entry',122,116,15,'355b4e','1b3433',thin=True,s=2)
panel('Pick',122,116,15,'8b9d53','305949',thin=False,s=2)
panel('Medal',96,96,48,'709553','224441')
panel('Socket',60,60,30,'142a33','325247',thin=True)
panel('Chosen',60,60,30,'d99c45','6a502c')
init(64,64,4)
for i in range(14):
    a=i*pi/7
    leaf(32+18*cos(a),32+18*sin(a),32+31*cos(a),32+31*sin(a),4,'ffbb41')
circle(32,32,20,'9f5927');circle(32,32,18,'ffdb71');circle(32,32,14,'ec922a')
leaf(33,42,19,28,6,'17634d');leaf(31,41,45,19,7,'539533')
save('Sun')
for name in ['Heart','Gold','Bug','Sprig','Book','Seed','Spade','Sparkle','Mallet','Cap','Petal','Arrow']:
    init(32,32,5)
    if name=='Gold':
        for r,c in [(14,'884621'),(13,'ffe297'),(11,'f9ab27'),(9,'c87523'),(7,'ed9232')]:circle(16,16,r,c)
        poly([(16,6),(22,16),(16,26),(10,16)],'ffed8b')
    if name=='Heart':
        for x in [10,22]:circle(x,12,8,'ff6857')
        poly([(2,13),(30,13),(28,18),(16,30),(4,18)],'ff6857')
        poly([(4,17),(17,24),(29,16),(16,30)],'ce3841');circle(7,10,2,'ffcf95')
    if name=='Bug':
        for j in [1,-1]:
            line([(16,12),(16+9*j,3)],'f9cf76',2)
            for y in [12,17,22]:line([(16,y),(16+14*j,y+3)],'ffde98',2)
        circle(16,11,8,'161f28');circle(16,19,11,'ff9352')
        line([(16,8),(16,30)],'442329',2)
        for x in [11,21]:circle(x,16,2,'412635');circle(x,23,2,'412635')
    if name=='Book':
        for j in [1,-1]:
            poly([(16,9),(16+14*j,4),(16+14*j,25),(16,29)],'af592d')
            poly([(16,7),(16+12*j,3),(16+12*j,22),(16,26)],'ffe3a2')
            for y in [10,14,18]:line([(16+3*j,y),(16+9*j,y-2)],'995736',1)
        line([(16,7),(16,27)],'875328',1.4);line([(21,5),(21,14)],'e85746',3)
    if name=='Sprig':
        leaf(15,21,1,9,6,'99ca61');leaf(15,22,30,3,7,'c7eb74');line([(15,28),(15,18)],'93c651',3)
    if name=='Seed':
        leaf(8,25,25,6,8,'487766')
    if name=='Spade':
        line([(7,25),(24,8)],'ebb34e',4)
        line([(19,5),(24,3),(29,9),(26,14),(19,5)],'ffdb8d',3)
        poly([(2,29),(4,18),(9,14),(18,23),(14,28)],'d1eddd')
        line([(4,28),(13,19)],'568488',2)
    if name=='Sparkle':
        poly([(16,1),(20,12),(30,16),(20,20),(16,31),(12,20),(1,16),(12,12)],'ffd166');circle(16,16,4,'fff4ae')
    if name=='Mallet':
        line([(7,27),(21,10)],'f9b650',5)
        poly([(9,7),(15,1),(30,15),(24,22)],'9bc3c2')
    if name=='Cap':
        circle(15,21,7,'fff4c3');circle(15,14,12,'ed6a4f');d.rectangle(pts([(2,14),(29,18)]),'#ffe2a3')
        for x,y in [(8,11),(16,7),(22,12)]:circle(x,y,2,'fff3ce')
    if name=='Petal':
        for i in range(5):circle(16+9*sin(i*1.256),16-9*cos(i*1.256),6,'ff977b')
        circle(16,16,6,'ffe184')
    if name=='Arrow':line([(4,16),(27,16),(17,7),(27,16),(17,26)],'ffe198',3)
    save(name)

exec(Path(__file__).with_name("grove_frames.py").read_text())
