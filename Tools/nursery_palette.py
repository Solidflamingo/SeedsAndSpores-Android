"""Pigment atlas for the projected UVs on the full botanical cast."""
from pathlib import Path
import numpy as np
from PIL import Image
folder=Path(__file__).resolve().parents[2]/"Exports"/"Nursery"
colors=(folder/"palette.txt").read_text().split()
assert 0<len(colors)<=256
N=128
y,x=np.mgrid[-1:1:N*1j,-1:1:N*1j]
atlas=np.zeros((16*N,16*N,3),dtype=np.uint8)
rng=np.random.default_rng(71)
for i,c in enumerate(colors):
    base=np.array([int(c[k:k+2],16) for k in (0,2,4)])
    r,g,b=base
    hue=rng.uniform(0,6.28)
    line=x+.062*np.sin(5*y+hue)+.024*np.sin(15*y+4*x)
    grain=rng.normal(0,.013,x.shape)
    if g>r and g>b:
        grain+=.027*np.cos(63*(abs(line)+.73*y))+.016*np.cos(154*line)
    elif r>g*1.21 and b<.66*g:
        grain+=.028*np.cos(65*line)+.015*np.cos(101*line+4*y)
    else:grain+=.017*np.sin(21*line+3*y)*np.sin(28*y+4*x)
    wash=1.02-.115*y-.088*x*x+grain
    swatch=base*wash[:,:,None]+np.maximum(0,-y[:,:,None])*[8,5,0]
    a=(i//16)*N;b=(i%16)*N
    atlas[a:a+N,b:b+N]=np.clip(swatch,0,255)
Image.fromarray(atlas).save(folder/"T_KernelPalette.png")
