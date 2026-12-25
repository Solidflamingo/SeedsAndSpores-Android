"""Honeylight. Original 24-bar orchard theme, two dotted beats per bar, 72 bpm.
Render the room around the loop seam so the last harp resonance carries through.
"""
from pathlib import Path
import wave
import numpy as np
sr=44100
eighth=sr*5//18
bars=24
N=bars*6*eighth
bus=np.zeros((N,2))
rng=np.random.default_rng(571)
def play(at,n,amp,voice,duration=1,pan=0):
    f=440*2**((n-69)/12)
    start=round(eighth*at+rng.normal()*117)
    hold=duration*eighth/sr
    t=np.arange(round(sr*(hold+1.21)))/sr
    phase=2*np.pi*f*t
    y=np.zeros_like(t)
    env=np.exp(-np.maximum(0,t-hold)*(6 if voice=='silk' else 9))
    if voice=='silk':
        for df in [-.003,-.0011,.0012,.0027]:
            p=phase*(1+df)+rng.uniform(0,6.28)+.074*np.sin(t*30+rng.uniform(0,6))
            y+=.39*(np.sin(p)+.28*np.sin(2*p)+.13*np.sin(3*p)+.06*np.sin(4*p))
        env*=np.minimum(1,t/.54)**1.6*(1+.16*np.sin(3*t))
    elif voice=='flute':
        p=phase+.21*np.sin(31*t)*np.minimum(1,3*t)+.73*np.exp(-48*t)
        y=np.sin(p)+.21*np.sin(2*p)+.058*np.sin(3*p)+.027*np.sin(4*p)
        y+=.016*np.convolve(rng.normal(size=len(t)),np.ones(7),'same')
        env*=(1-np.exp(-25*t))*(.75+.25*np.cos(t*3.4))*np.exp(-.16*t)
    elif voice=='chime':
        y=np.sin(phase)+.28*np.sin(phase*3.984)*np.exp(-6*t)+.12*np.sin(phase*5.46)*np.exp(-7*t)
        env*=(1-np.exp(-152*t))*np.exp(-2.6*t)
    elif voice=='drum':
        y=np.sin(t*396-6*np.exp(-42*t))*np.exp(-11*t)
        env*=1-np.exp(-490*t)
    elif voice=='brush':
        noise=rng.normal(size=len(t))
        y=np.diff(noise,prepend=0)*np.exp(-31*t)
        env*=np.minimum(1,t*100)
    else:
        bass=voice=='bass'
        rate=1.85 if bass else 2.1 if voice=='harp' else 1.37
        for k,a in enumerate((1,.49,.21,.13,.078,.086,.025,.03),1):
            p=phase*k*(1+.000077*k*k)
            y+=a*(.64*np.sin(p)+.36*np.sin(p*1.0017+.27))*np.exp(-rate*t*(.71+.25*k))
        env*=1-np.exp(-t*(69 if bass else 119))
    env[-1024:]*=np.linspace(1,0,1024)
    ix=(start+np.arange(len(t)))%N
    bus[ix]+=amp*rng.uniform(.91,1.03)*(y*env)[:,None]*np.sqrt([1-pan,1+pan])
# Bass and open voicings. The middle eight move into the shade under the trees.
a=[(38,57,61,64,66),(45,57,59,64,68),(47,54,59,62,69),(42,54,57,61,64),
   (43,55,59,62,69),(38,54,57,62,66),(40,55,59,62,66),(45,55,59,61,64)]
b=[(47,54,57,62,66),(42,54,57,61,68),(43,55,59,62,66),(45,57,61,64,69),
   (40,55,59,64,67),(42,54,57,61,66),(43,55,59,62,69),(45,52,57,62,64)]
mel=[
[(0,69,2),(2,73,1),(3,74,2.7)],[(1,76,1.5),(3,71,2),(5,69,1)],
[(0,66,2),(2,69,1),(3,73,1),(4,74,2)],[(0,73,3.4)],
[(0,71,1.8),(2,74,1),(3,78,2.8)],[(.5,76,1),(1.5,74,1),(3,69,2.6)],
[(0,67,1.6),(2,66,.83),(3,64,2.8)],[(1,64,1),(2,69,1),(3,71,1.6),(5,73,1)],
[(0,74,2.7),(3,78,2),(5,81,1)],[(0,80,1.9),(2,78,1),(3,76,2.7)],
[(0,74,3),(3,71,1.5),(5,74,1)],[(0,73,3.8),(4,69,1),(5,68,.9)],
[(0,67,1),(1,71,2),(3,76,2.6)],[(0,73,2),(2,69,1),(3,66,2.6)],
[(0,67,2),(2,69,1),(3,74,2),(5,78,.95)],[(0,76,3),(3,74,1.5),(5,73,.9)],
[(0,69,2),(2,73,1),(3,74,2.7)],[(0,76,1),(1,80,2),(3,81,2.75)],
[(0,78,1.7),(2,74,1),(3,73,1),(4,74,2)],[(0,69,3.7),(4,66,1),(5,69,.92)],
[(0,71,1.8),(2,74,1),(3,78,2.8)],[(0,76,1),(1,74,1.8),(3,69,2.6)],
[(0,67,2),(2,66,.9),(3,64,2.7)],[(0,64,1),(1,69,1),(2,71,1),(3,73,2.7)]]
for i,ch in enumerate(a+b+a):
    u=i*6
    play(u,ch[0],.28,'bass',3.4)
    play(u+3,ch[0]+7,.115,'bass',2.1)
    for j,v in enumerate([1,2,3,4,3,2] if i%2==0 else [1,3,4,2,4,3]):
        play(u+j,ch[v],.104 if j%3 else .139,'harp',3,-.38)
    for j,n in enumerate(ch[1:4]):play(u-.5,n,.041 if i<4 else .065,'silk',5.85,.31-j*.28)
    for j,(offset,n,d) in enumerate(mel[i]):
        play(u+offset,n,.205 if i>=8 else .247,'flute' if 8<=i<16 else 'felt',d,.14)
        if (j==0 and i%2==0) or (i>=16 and d>2.5):play(u+offset+.02,n+12,.056,'chime',5,.45)
        if 16<=i<22 and d>=1.6: play(u+offset+.13,n-12,.099,'flute',d,-.23)
    if 3<=i<23:
        play(u,38,.132,'drum')
        play(u+3,38,.085,'drum')
        for j in (1.5,2,4.5,5):play(u+j,60,.014 if j%1 else .023,'brush',.32,.42)
# Circular stereo impulse response with early reflections.
for k in range(2):
    t=np.arange(sr*2)/sr
    impulse=np.zeros(N)
    impulse[:len(t)]=.011*rng.normal(size=len(t))*np.exp(-3.1*t)*np.minimum(1,t*28)
    for delay,level in [(.033,.135),(.083,.11),(.278,.10),(.554,.061)]:impulse[int((delay+.008*k)*sr)]+=level
    room=np.fft.irfft(np.fft.rfft(impulse)*np.fft.rfft(bus[:,k]),n=N)
    bus[:,k]+=room*.35
bus=np.tanh(bus*1.04)
bus*=min(.91/abs(bus).max(),.156/np.sqrt((bus*bus).mean()))
with wave.open(str(Path(__file__).resolve().parents[2]/'Exports'/'Honeylight.wav'),'wb') as w:
    w.setparams((2,2,sr,0,'NONE','not compressed'))
    w.writeframes((32767*bus).astype('<i2').tobytes())
