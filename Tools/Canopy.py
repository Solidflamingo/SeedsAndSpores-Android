import numpy as np,wave
from pathlib import Path
sr=48000
beat=60/123
n=round(64*beat*sr)
out=np.zeros((n,2))
rng=np.random.default_rng(17)
tau=np.pi*2
def time(sec):return np.arange(round(sec*sr))/sr
def hz(key):return 440*2**((key-69)/12)
def add(b,a,pan=0,echo=0):
    a=a*np.minimum(1,np.arange(len(a))[::-1]/250)
    for i in range(4 if echo else 1):
        idx=(round((b+.75*i)*beat*sr)+np.arange(len(a)))%n
        p=pan if not i else (-1)**i*.56
        out[idx]+=a[:,None]*np.sqrt([1-p,1+p])*(echo**i)
def noise(t,k=1):
    z=rng.normal(size=len(t))
    return (z-np.roll(z,k))*.6
for i in range(64):
    t=time(.46)
    a=np.sin(tau*(50*t+3.6*(1-np.exp(-39*t))+.21*(1-np.exp(-430*t))))
    add(i,.93*np.tanh(a*1.55)*np.exp(-8.8*t)+noise(t)*np.exp(-630*t)*.13)
    if i%2:
        t=time(.28)
        z=noise(t,6)
        add(i,.13*z*(np.exp(-17*t)+sum(np.exp(-220*np.maximum(0,t-q))*(t>=q) for q in (0,.009,.017,.03)))+.13*np.sin(tau*194*t)*np.exp(-41*t))
    for s in range(1,4):
        t=time(.19 if s==2 else .052)
        add(i+s*.25+(.014 if s!=2 else 0),noise(t)*(.087 if s==2 else .037)*np.exp(-t*(24 if s==2 else 86)),.26 if s==2 else -.4)
    if i%4==3:
        t=time(.14)
        add(i+.76,.085*np.sin(tau*(390*t+.45*(1-np.exp(-60*t))))*np.exp(-33*t),.35,.27)
# Two eight-bar phrases. Repeat the hook, answer it, and resolve A7 into D minor.
theme=[(38,[53,57,60,64]),(34,[53,57,62,65]),(41,[52,57,60,67]),(36,[52,55,62,64])]
bars=theme*2+[
    (38,[53,57,60,65]),(34,[53,57,62,65]),(41,[52,57,60,67]),(36,[52,55,62,67]),
    (34,[53,57,62,65]),(36,[52,55,60,64]),(38,[53,57,60,64]),(33,[52,55,61,64])]
for j,(root,notes) in enumerate(bars):
    for pos,offset,dur in [(.0,0,.42),(.55,12,.28),(.995,0,.38),(1.5,7,.34),(1.82,10,.16),(2,0,.40),(2.53,12,.32),(3.25,7,.22),(3.5,12,.36)]:
        if j==15 and pos==3.5: offset=16
        t=time(dur*beat)
        x=tau*hz(root+offset)*t
        add(4*j+pos,.36*(np.sin(x)+.34*np.sin(2*x)+.14*np.sin(3*x))*np.minimum(t*180,1)*np.exp(-4*t)*np.minimum(1,(t[-1]-t)*58)*(.66 if offset else 1))
    for pos in [0,.75,1.5,2.5,3.5]:
        t=time(.73)
        for k,key in enumerate(notes):
            x=tau*hz(key)*t
            tone=np.sin(x+.8*np.sin(2*x)*np.exp(-12*t))+.26*np.sin(x*2.004)+.13*np.sin(x*3)
            add(j*4+pos+k*.008,.084*tone*(1-np.exp(-190*t))*np.exp(-6.5*t),-.52+k*.33,.18)
    for k,key in enumerate(notes):
        t=time(beat*4)
        x=tau*hz(key+12)*t
        add(j*4,.029*(np.sin(x*.997)+np.sin(x*1.003))*(1-np.exp(-7*t))*np.minimum(1,(t[-1]-t)*6)*(.25+.75*np.sin(np.pi*t/beat)**2),(-1)**k*.64)
    for m,(pos,idx) in enumerate([(.5,2),(1.25,3),(1.75,1),(2.75,0),(3.25,1)]):
        if j%2 and m==2: continue
        if j>=8: idx=[3,2,1,0,2][m]
        if j==15 and pos>2: continue
        t=time(.71)
        x=tau*hz(notes[idx]+12+(12 if j==6 and m==1 else 0))*t
        add(j*4+pos,.067*(np.sin(x)+.34*np.sin(x*2.01)*np.exp(-11*t)+.12*np.sin(x*4.03))*(1-np.exp(-490*t))*np.exp(-7*t),(-1)**m*.23,.32)
# Offbeat plucked bamboo, a breathing string line and seed shaker.
for bar,(root,notes) in enumerate(bars):
    for pos,idx in [(0.25,0),(.75,1),(1.5,3),(2.25,1),(2.75,2),(3.5,1)]:
        if bar==15 and pos>2: continue
        t=time(.34)
        x=tau*hz(notes[idx]+(12 if bar%4==3 else 0))*(t+.00048*(1-np.exp(-100*t)))
        add(bar*4+pos,.14*(np.sin(x)+.38*np.sin(2.78*x)*np.exp(-47*t)+.21*np.sin(4*x)*np.exp(-30*t))*np.exp(-15*t)*(1-np.exp(-550*t)),.38*np.cos(pos*3),.19)
    for idx,pitch in enumerate(notes[1:]):
        t=time(4*beat)
        phase=tau*hz(pitch+12)*t+.13*np.sin(tau*5*t)
        a=sum(np.sin(phase*h)/h**1.45 for h in range(1,7))
        pump=(.12+.88*np.sin(np.pi*t/beat)**2)*np.minimum(1,t*9)*np.minimum(1,(t[-1]-t)*8)
        add(4*bar,.044*a*pump,(-1)**idx*.55)
    for step in range(16):
        t=time(.084)
        add(4*bar+step*.25+.016,noise(t)*.027*np.sin(np.pi*t/.084)**2, .62*np.sin(step*1.6))
    if bar%2 and bar!=15:
        for j in range(2):
            t=time(.118)
            x=tau*hz(86+j*3)*(t+.0027*np.sin(29*t))
            add(4*bar+3.25+j*.23,.057*np.sin(x)*np.sin(np.pi*t/.118)**2,.47,.22)
# Pickup ends on C sharp, answered by the opening D. Echoes wrap through add().
for pos,key,level in [(62.5,76,.105),(63,74,.09),(63.5,73,.10),(63.75,69,.075)]:
    t=time(.51)
    phase=tau*hz(key)*t
    add(pos,level*(np.sin(phase)+.25*np.sin(2*phase))*np.exp(-9*t)*(1-np.exp(-420*t)),.15,.24)
# Carry the common tone through the seam, without fading the groove out.
t=time(beat*1.6)
add(63.25,.062*np.sin(tau*hz(69)*t)*np.sin(np.pi*t/t[-1])**2,-.28)
out=np.tanh(out*1.16)*.87
with wave.open(str(Path(__file__).resolve().parents[2]/'Exports'/'Menu18'/'Canopy.wav'),'wb') as w:
    w.setparams((2,2,sr,n,'NONE','none'))
    w.writeframes((out*32767).astype('<i2').tobytes())
