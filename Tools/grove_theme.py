"""Bramble Waltz. Original 32 bar loop with plucked strings, flute and soft mallets."""
from pathlib import Path
import numpy as np,wave
rate=44100
beat=2/3
size=rate*64
bus=np.zeros((size,2))
rng=np.random.default_rng(45)
def note(at,n,g,voice,beats=1):
    f=440*2**((n-69)/12)
    hold=beat*beats
    t=np.arange(int(rate*(hold+1.4)))/rate
    p=2*np.pi*f*t
    if voice=='wind':
        p+=.12*np.sin(31*t)*np.minimum(t*3,1)
        y=(np.sin(p)+.18*np.sin(2*p)+.08*np.sin(3*p))*(1-np.exp(-t*13))*np.exp(-2*t/(hold+1))*np.exp(-np.maximum(t-hold,0)*7)
    elif voice=='bow':
        y=sum(np.sin(p*(1+q)) for q in [-.002,.002])*.48+.19*np.sin(2*p)
        y*=np.minimum(t*2,1)*np.exp(-np.maximum(t-hold+.4,0)*2)
    else:
        k=4.01 if voice=='bell' else 2.001
        y=(np.sin(p)+.42*np.sin(k*p)*np.exp(-6*t)+.16*np.sin(3*p)*np.exp(-11*t))
        y*=(1-np.exp(-t*180))*np.exp(-t*(3 if voice=='bell' else 4.8)/beats)
    y*=g*np.clip((t[-1]-t)*6,0,1)
    pan={'wind':.08,'bow':-.1,'bell':.35,'harp':-.29}[voice]+rng.uniform(-.13,.13)
    bus[(int(at*beat*rate)+np.arange(len(t)))%size]+=y[:,None]*[1-pan,1+pan]
chords=[(50,57,62,66),(47,54,62,66),(43,55,59,62),(45,52,61,64),
 (50,57,62,66),(42,54,57,61),(43,55,59,62),(45,57,62,64),
 (47,54,59,62),(42,54,57,61),(43,50,59,62),(50,57,62,66),
 (40,52,59,64),(43,55,59,62),(45,52,61,64),(50,57,62,66)]
mel=[(69,74,76),(78,76,74),(71,69,67),(69,), (66,69,74),(73,69),(71,74,78),(76,),
 (78,81,78),(76,73),(74,71,69),(66,), (67,71,76),(74,71),(73,76,69),(74,)]
for i in range(32):
    q=i%16
    a,b,c,d=chords[q]
    at=i*3
    note(at,a,.21,'harp',2)
    for n in [b,c,d]:note(at,n,.046,'bow',2.9)
    for j,n in enumerate([b,d,c,b]):note(at+[.5,1,1.5,2][j],n,.083,'harp',1.15)
    if i%8 in [3,7]:note(at+2.5,d+12,.049,'bell',1.2)
    if i in [0,1,6,7,20,21,30,31]: continue
    line=mel[q]
    for j,n in enumerate(line):
        start=[0,1.5,2][j]
        note(at+start,n,.106 if i<16 else .089,'wind' if i<16 or q>7 else 'bell',([0,1.5,2,3][j+1] if j+1<len(line) else 2.85)-start-.1)
for lag,g in [(.069,.16),(.159,.12),(.324,.1),(.486,.08),(.73,.06)]:
    bus+=g*np.roll(bus[:,::-1],int(rate*lag),axis=0)
bus*=.112/np.sqrt(np.mean(bus**2))
out=Path(__file__).resolve().parents[2]/'Exports'/'BrambleWaltz.wav'
with wave.open(str(out),'wb') as w:
    w.setparams((2,2,rate,0,'NONE',''))
    w.writeframes((np.tanh(bus)*32767).astype('<i2').tobytes())
