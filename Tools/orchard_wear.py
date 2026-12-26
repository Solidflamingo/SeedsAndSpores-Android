import bpy,numpy as np
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'Exports'/'Garden'
rng=np.random.default_rng(3224)
N=1024
def field(c):
    a=rng.normal(size=(c,c))
    p=np.arange(N)*(c/N)
    k=p.astype(int)
    t=p-k;t=t*t*(3-2*t)
    for _ in range(2):
        a=(a[:,k]*(1-t)+a[:,(k+1)%c]*t).T
    return (a-a.mean())/a.std()
def ease(t):
    t=np.clip(t,0,1)
    return t*t*(3-2*t)
wide=field(9)
fine=field(60)*.18+field(120)*.12+field(240)*.08+field(490)*.058+field(N)*.045
soil=.6*wide+.65*field(17)+.40*field(32)+fine
mask=ease((soil-.64)/1.13)
print('cover',mask.mean(),(mask>.8).mean())
m=np.ones((N,N,4),np.float32)
m[:,:,0]=mask
m[:,:,1]=np.clip(.5+.13*field(12)+.12*field(24)+.08*field(65)+.2*fine,0,1)
m[:,:,2]=np.clip(.5+.19*field(50)+.5*fine,0,1)
im=bpy.data.images.new("T_OrchardWear",N,N,alpha=False,float_buffer=True,is_data=True)
im.pixels.foreach_set(m.ravel())
im.filepath_raw=str(out/'T_OrchardWear.png')
im.file_format='PNG'
im.save()
