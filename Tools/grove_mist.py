"""Periodic layered smoke density, baked with Blender noise onto two camera-facing strips."""
from pathlib import Path
import bpy, math, numpy as np
from mathutils import noise,Vector
out=Path(__file__).resolve().parents[2]/'Exports/Garden'
w,h=1024,256
rgba=np.empty((h,w,4),np.float32)
for x in range(w):
 a=math.tau*x/w
 for y in range(h):
  v=y/(h-1)
  p=Vector((math.cos(a)*2.8,math.sin(a)*2.8,v*3))
  swirl=noise.noise_vector(p*.76)
  q=p+swirl*.78
  n=noise.fractal(q,.72,2.05,5)
  k=min(1,max(0,.52+n*.43))
  d=min(1,max(0,(v-.08)+(.37*k-.17)*math.sin(math.pi*v)))
  rgba[y,x]=(.19+.54*k,.32+.55*k,.39+.44*k,d*d*(3-2*d)*(.50+.45*k))
for name,data in [('MistNorth',rgba),('MistWest',rgba[::-1].transpose(1,0,2))]:
 img=bpy.data.images.new(name,data.shape[1],data.shape[0],alpha=True,float_buffer=True)
 data=data.copy()
 data[:,:,:3]*=data[:,:,3:]
 img.pixels.foreach_set(data.ravel())
 img.filepath_raw=str(out/('T_'+name+'.png'))
 img.file_format='PNG'
 img.save()
