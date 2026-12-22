"""Generate a repeating painted ground material for the arena."""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np, random, math
out=Path(__file__).resolve().parents[2]/'Exports'/'Garden'
out.mkdir(exist_ok=True)
rng=np.random.default_rng(754)
random.seed(506)
N=2048
def noise(n):
    tile=rng.normal(size=(n,n)).astype('f')
    padded=np.pad(tile,2,mode='wrap')
    return np.asarray(Image.fromarray(padded).resize((N,N),Image.Resampling.BICUBIC,box=(2,2,n+2,n+2)))
# Broad washes with small botanical accents, leaving quiet space for the units.
soil=noise(5)*.54+noise(13)*.29+noise(30)*.12
t=np.clip(.58+soil*.63+noise(71)*.026,0,1)[:,:,None]
lum=noise(23)*.034+noise(95)*.024+noise(460)*.017
rgb=((1-t)*[92,125,64]+t*[166,126,78])*(1+lum[:,:,None])
im=Image.fromarray(np.uint8(np.clip(rgb,0,255)))
d=ImageDraw.Draw(im)
for i in range(1800):
    x,y=random.randrange(29,N-29),random.randrange(29,N-29)
    a=im.getpixel((x,y))
    def tint(f):return tuple(min(255,int(k*f)) for k in a)
    for j in range(random.randint(1,4)):
        u,v=x+random.randrange(-12,13),y+random.randrange(-10,11)
        r=random.randint(2,7)
        if i%4:
            d.ellipse((u-r,v-r//2,u+r,v+r//2),tint(.87))
            d.ellipse((u-r+1,v-r//2-1,u+r-1,v+1),tint(1.1))
        else:
            dx=random.choice([-1,1])*r
            d.polygon([(u,v),(u+dx,v-r*1.6),(u+dx*.9,v-r*.45)],tint(1.17))
            d.polygon([(u,v),(u-dx*.5,v-r),(u-dx*.5,v-r*.3)],tint(.86))
im.save(out/'T_Earth.png')
