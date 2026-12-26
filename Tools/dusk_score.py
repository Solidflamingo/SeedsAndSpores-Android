# Original 10-second defeat cadence. Felt keys, bowed bass and glass harmonics.
import numpy as np, wave
from pathlib import Path
sr=44100
mix=np.zeros((11*sr,2))
def voice(start,note,amp,kind,pan):
    dst=mix[round(start*sr):]
    t=np.arange(len(dst))/sr
    f=440*2**((note-69)/12)
    x=2*np.pi*f*t
    if kind=='bow':
        y=sum(np.sin(k*(x+.18*np.sin(31*t)))/k**1.6 for k in range(1,8))
        y*=np.minimum(1,t/.42)*np.exp(-.54*t)
    else:
        y=sum(g*np.sin(x*h)*np.exp(-t*r) for h,g,r in ((1,1,.91),(2.003,.37,1.62),(3.01,.17,2.9),(5.2,.06,5)))
        y*=(1-np.exp(-t*105))
    dst+=amp*y[:,None]*np.sqrt([1-pan,1+pan])
for i,(start,chord) in enumerate([(0,[38,53,57,64]),(1.85,[34,53,57,62]),(3.54,[31,50,58,65]),(4.93,[33,52,55,61]),(6.09,[26,50,57,65,76])]):
    for j,n in enumerate(chord):voice(start+j*.058,n,.34 if j==0 else .21,'bow' if j==0 else 'key',(-1)**j*.24)
for i,(beat,n) in enumerate([(0.56,81),(1.31,76),(2.23,77),(2.93,72),(3.76,74),(4.31,69),(5.18,67),(6.13,65),(6.85,62),(7.33,69)]):
    voice(beat,n,.23 if i<9 else .09,'key',.33*np.cos(i))
for sec in [.079,.123,.159,.203,.273]:
    k=int(sr*sec)
    mix[k:]+=mix[:-k,::-1]*.146
mix*=np.clip((11-np.arange(len(mix))/sr)/1.4,0,1)[:,None]
with wave.open(str(Path(__file__).resolve().parents[2]/'Exports/Bench/DuskAtTheGrove.wav'),'wb') as w:
    w.setparams((2,2,sr,0,'NONE',''))
    w.writeframes((mix*29000/abs(mix).max()).astype('<i2').tobytes())
