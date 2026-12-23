"""Export just the keeper's head and coat, preserving the existing limb pivots."""
from pathlib import Path
import numpy as np
tools=Path(__file__).resolve().parent
exec((tools/'garden_trails.py').read_text().split("part('Coat',(0,0,0))")[0])
part('Coat',(0,0,0))

# The original colours stay flat. Weave two directions of thread into the new canvas.
N=1024
rgba=np.ones((N,N,4),np.float32)
gy,gx=np.mgrid[0:64,0:64]
loom=1+.095*np.sin((gx+gy)*1.15)+.065*np.sin((gx-gy)*.78)+.055*np.cos(gy*.5)
for idx,c in enumerate(palette):
    x=64*(idx%16)
    y=64*(15-idx//16)
    col=np.array([int(c[i:i+2],16)/255. for i in (0,2,4)])
    canvas=c in ('b74717','d45b1e','813318','ec8038')
    rgba[y:y+64,x:x+64,:3]=np.clip(((col+.055)/1.055)**2.4 * (loom[...,None] if canvas else 1),0,1)
img=bpy.data.images.new("T_RangerLoom",N,N,alpha=False,float_buffer=True)
img.pixels.foreach_set(rgba.ravel())
scene=bpy.context.scene
scene.view_settings.view_transform='Standard'
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_depth='8'
scene.render.image_settings.color_mode='RGB'
img.save_render(str(out.parent/'Garden'/'T_RangerLoom.png'),scene=scene)
bpy.ops.wm.save_as_mainfile(filepath=str(out.parents[1]/'Source'/'RangerCoat.blend'))
