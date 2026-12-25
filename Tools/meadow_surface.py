"""Bake a tileable ground colour in Blender. Units and garden beds remain separate."""
import bpy, numpy as np
from pathlib import Path
rng=np.random.default_rng(73)
N=2048
def wash(freq):
    grid=rng.standard_normal((freq,freq),dtype='f')
    x=np.arange(N)*freq/N
    i=x.astype(int)
    j=(i+1)%freq
    t=(x-i).astype('f')
    t=t*t*(3-2*t)
    stripes=grid[:,i]*(1-t)+grid[:,j]*t
    return stripes[i]*(1-t[:,None])+stripes[j]*t[:,None]
def mix(a,b,t):
    return (1-t[...,None])*np.array(a,'f')+t[...,None]*np.array(b,'f')
v=wash(6)*.51+wash(14)*.31+wash(37)*.16+wash(80)*.075+wash(141)*.031
m=np.clip(.13+v*1.17+wash(7)*.17,0,1)
m=m*m*(3-2*m)
grass=mix((63,108,68),(137,161,86),np.clip(.46+v*.81+wash(10)*.16,0,1))
earth=mix((113,68,46),(176,112,72),np.clip(.68+wash(12)*.24,0,1))
paint=mix(grass,earth,m)
paint*=(1+wash(3)*.026+wash(39)*.027+wash(134)*.022+wash(482)*.014)[...,None]
def dab(x,y,rx,ry,a,col,w):
    r=int(max(rx,ry))+2
    x,y=int(x),int(y)
    b,c=np.ogrid[-r:r+1,-r:r+1]
    f,g=np.cos(a),np.sin(a)
    d=((c*f+b*g)/rx)**2+((c*g-b*f)/ry)**2
    i,j=np.where(d<1)
    part=w*(1-d[i,j,None]**2)
    z=((i-r+y)%N,(j-r+x)%N)
    paint[z]+=(col-paint[z])*part
# Subtle banks of directional brushwork under clover and seed heads.
grain=wash(18)
for i in range(3400):
    x,y=rng.integers(0,N,2)
    a=grain[y,x]*.5+.27
    c=paint[y,x].copy()
    w=rng.uniform(12,38)
    dab(x,y,w,6,a,c*np.array([1.08,1.08,1.02]),.62)
    dab(x,y+6,w*.74,3,a,c*.87,.48)
for k in range(1050):
    x,y=rng.integers(0,N,2)
    col=paint[y,x].copy()
    for t in range(3):
        dx,dy=rng.normal(0,17,2)
        a=rng.uniform(.6,2.55)
        u,v=x+dx,y+dy
        if m[y,x]>.64:
            dab(u,v,8,3.7,.2,col*.72,.65)
            dab(u,v+2,7,2.5,.2,col*1.21,.66)
        else:
            dab(u,v,10,6,.1,col*.62,.63)
            for o in range(3):
                ang=a+o*2.094
                px,py=u+np.cos(ang)*5,v+np.sin(ang)*4
                dab(px,py,6,3.9,ang,col*np.array([1.19,1.15,.96]),.94)
            if k%19==3:
                for o in range(5):
                    a=o*1.257
                    dab(u+np.cos(a)*4,v+np.sin(a)*4,4,3,a,[223,215,154],.94)
                dab(u,v,3,3,0,[253,161,45],1)
# Comb the surface into wool tufts and stitch scattered pairs of folded leaves.
felt=wash(311)*.034+wash(611)*.039+wash(887)*.02
paint*=(1+felt)[...,None]
for k in range(172):
    x,y=rng.integers(0,N,2)
    if m[y,x]>.52:continue
    col=paint[y,x].copy()
    twist=rng.uniform(-.85,.85)
    for angle in (twist+.8,twist+2.32):
        u,v=np.cos(angle),np.sin(angle)
        size=rng.uniform(11,21)
        a,b=x+u*size,y+v*size
        dab(a+2,b-3,size+3,8,angle,col*.48,.75)
        dab(a,b,size,7,angle,col*[1.18,1.19,.88],.94)
        dab(a-v*2,b+u*2,size,3,angle,col*[1.37,1.33,.99],.92)
        for j in (-.5,.24):
            dab(a+j*size*u,b+j*size*v,4,1.85,angle,[218,217,139],.68)
rgba=np.ones((N,N,4),np.float32)
rgba[:,:,:3]=((np.clip(paint,0,255)/255+.055)/1.055)**2.4
img=bpy.data.images.new("T_GroveLawn",N,N,alpha=False,float_buffer=True)
img.pixels.foreach_set(rgba.ravel())
img.filepath_raw=str(Path(__file__).resolve().parents[2]/'Exports/Garden/T_GroveLawn.png')
img.file_format='PNG'
scene=bpy.context.scene
scene.view_settings.view_transform='Standard'
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_depth='8'
scene.render.image_settings.color_mode='RGB'
img.save_render(img.filepath_raw,scene=scene)
