"""Master the original First Light title cue and place the first lift at menu entry."""
from pathlib import Path
import wave
import numpy as np
folder=Path(__file__).resolve().parents[2]/'Exports'
with wave.open(str(folder/'music-72s-b0be15de4f83.wav'),'rb') as f:
    params=f.getparams()
    sr=f.getframerate()
    x=np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2)/32768.
assert sr==48000 and len(x)==72*sr
# Carry the horn into the quieter pizzicato phrase. Keep the join in the middle of a phrase.
n=2*sr
w=np.linspace(0,np.pi/2,n)[:,None]
overlap=x[-n:]*np.cos(w)+x[:n]*np.sin(w)
i=round(23.48*sr)
y=np.concatenate([x[i:-n],overlap,x[n:i]])
y=np.tanh(y*3.45)
with wave.open(str(folder/'FirstLight.wav'),'wb') as f:
    f.setparams(params)
    f.writeframes(np.round(32767*y).astype('<i2').tobytes())
print('loop seconds',len(y)/sr,'peak',abs(y).max(),'seam delta',max(abs(y[-1]-y[0])))
