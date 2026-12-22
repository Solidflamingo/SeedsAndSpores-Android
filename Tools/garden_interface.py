"""Procedural game materials, command frames and short interface sounds."""
import math,random,wave
import numpy as np
from PIL import Image,ImageDraw
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'Exports'/'Edging'
random.seed(311)
rng=np.random.default_rng(5)
palette=Image.new('RGB',(256,256))
brush=ImageDraw.Draw(palette)
for i,c in enumerate((out/'palette.txt').read_text().split()):
    x=i%16*16;y=i//16*16
    brush.rectangle((x,y,x+15,y+15),fill='#'+c)
palette.save(out/'T_Border.png')
def sheet(name,w,h,base,grain,frame):
    y,x=np.mgrid[0:h,0:w]
    mask=np.sin(x*.008+np.sin(y*.04))*.9
    grain=(np.sin(y*.32+np.sin(x*.02)+mask)+.75*np.cos(.7*y+np.sin(x*.03+y*.1))+rng.normal(0,.7,(h,w)))*grain
    shade=1+grain+.19*np.cos(y/h*math.pi)-.37*(np.abs(y/h-.5)*2)**6
    pixels=np.uint8(np.clip(shade[:,:,None]*base,0,255))
    a=np.empty((h,w,4),dtype='uint8');a[:,:,:3]=pixels;a[:,:,3]=255
    i=Image.fromarray(a);d=ImageDraw.Draw(i)
    if frame:
        radius=19 if w>h else 14
        for p,c,line in [(0,'#160f10',7),(4,'#81502a',6),(6,'#d9a259',2),(9,'#502d1d',2),(11,'#241713',3)]:
            d.rounded_rectangle((p,p,w-p-1,h-p-1),radius-p,outline=c,width=line)
        d.line((18,4,w-18,4),'#ffe5a1',2)
        d.line((16,14,w-16,14),'#ffffff' if False else '#958153',1)
        for x in [10,w-11]:
            for y in [10,h-11]:
                d.ellipse((x-4,y-4,x+4,y+4),'#5d331b')
                d.ellipse((x-3,y-4,x+3,y+2),'#dcaa55')
                d.ellipse((x-2,y-3,x+1,y),'#ffe5a9')
        mask=Image.new('L',i.size,0)
        ImageDraw.Draw(mask).rounded_rectangle((0,0,w-1,h-1),radius,fill=255)
        i.putalpha(mask)
    else:
        for p,c,width in [(0,'#180d08',18),(4,'#92633c',10),(6,'#f6c577',3),(10,'#563728',4),(17,'#150e0b',2)]:
            d.line((0,p,w,p),c,width)
            d.line((0,h-p-1,w,h-p-1),c,width)
        for x in range(120,w,240):
            d.polygon([(x-11,8),(x,1),(x+11,8),(x,15)],'#fac875')
            d.polygon([(x-6,8),(x,3),(x+6,8),(x,13)],'#416350')
    i.save(out/('T_'+name+'.png'))
sheet('Chestnut',2048,256,[49,32,27],.061,False)
sheet('Canopy',2048,96,[28,44,38],.036,False)
sheet('Amber',336,114,[91,61,35],.036,True)
sheet('Fern',336,114,[39,102,67],.04,True)
sheet('Sunlit',336,114,[138,95,41],.05,True)
sheet('Slot',192,192,[30,33,32],.04,True)
sheet('Portrait',192,192,[43,86,75],.045,True)
# Radial particle mask
y,x=np.mgrid[-64:64,-64:64]
halo=np.full((128,128,4),255,dtype=np.uint8)
halo[:,:,3]=(np.maximum(0,1-np.sqrt(x*x+y*y)/64)**2.2*255).astype('uint8')
Image.fromarray(halo).save(out/'T_Glint.png')
# Damped wooden bells and soft dirt taps. No external credits required.
rate=32000
for name,notes in [('Choose',[540,810]),('Ready',[660,831,988]),('Step',[118]),('Tap',[330,495]),('Clear',[170,122,86])]:
    t=np.arange(int(rate*.74))/rate
    samples=np.zeros_like(t)
    for j,n in enumerate(notes):
        q=t-j*(.068 if name=='Ready' else .032)
        q=np.maximum(q,0)
        amp=(1-np.exp(-620*q))*np.exp(-q*(10 if name=='Ready' else 26))
        note=np.sin(np.pi*2*n*q)+.21*np.sin(np.pi*4.02*n*q)
        if name in ['Step','Clear']:
            note=.22*note+.78*np.convolve(rng.normal(0,1,len(q)),np.ones(9)/9,'same')
        samples+=amp*note
    with wave.open(str(out/('SFX_Garden'+name+'.wav')),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','NONE'))
        f.writeframes(np.int16(samples*9400).tobytes())

