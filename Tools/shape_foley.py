"""Trim, mix and master the game sounds. Preserve the raw ElevenLabs takes."""
from pathlib import Path
import numpy as np, wave
from attack_foley import takes,folder,project
from PIL import Image,ImageDraw
dest=project.parent/'Exports'/'BotanicalFX'
rate=22050
rng=np.random.default_rng(6347)
def wav(path,y):
    with wave.open(str(path),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','not compressed'))
        f.writeframes((np.clip(y,-1,1)*32767).astype('<i2').tobytes())
def ingest(name):
    with wave.open(str(folder/(name+'.wav')),'rb') as f:
        assert f.getframerate()==rate and f.getsampwidth()==2
        y=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').astype(float).reshape(-1,f.getnchannels()).mean(axis=1)
    y-=y.mean()
    y=y/(np.abs(y).max()+1e-8)
    # Start at the first deliberate transient and keep up to 6 ms of pre-roll.
    start=max(0,np.flatnonzero(np.abs(y)>.105)[0]-130)
    return y[start:]
def produce(name,hit,variation):
    death=name.startswith('Fade')
    y=ingest(name+str(variation if death else hit))
    length=.23 if death else .29 if hit else .365
    if name in ('Chime','Ring','Dew'):length+=.085
    t=np.arange(round(rate*length))/rate
    speed=1 if variation==0 else rng.uniform(1.08,1.2)
    x=np.interp(t*speed*rate,np.arange(len(y)),y,right=0)
    def note(at,hz,tail,level,bend=0,wood=False):
        u=np.maximum(0,t-at)
        angle=np.pi*2*(hz*u+bend*.027*(1-np.exp(-u/.027)))
        sig=np.sin(angle)+.29*np.sin(angle*(2.72 if wood else 2.01))
        x[:]+=level*sig*np.exp(-u/tail)*(1-np.exp(-u/.002))
    if death:
        # Soft rounded tail. No reward jingle or character voice.
        note(0,125+variation*32,.035,.25,120)
    elif name in ('Acorn','Root','Vine'):
        note(.002,142 if hit else 282,.055,.64,80,True)
        note(.022+variation*.023,315 if hit else 432,.026,.23,45,True)
    elif name in ('Dew','Puff','Pearl','Cap'):
        for i in range(2+variation):
            note(i*.054,490+i*220 if hit else 780+i*170,.032,.55/(1+i*.45),-350)
    elif name in ('Chime','Sun','Ring','Fluff'):
        hz=(523 if hit else 784)*(1 if not variation else 1.25)
        note(0,hz,.115,.27,3)
        note(.035,hz*1.5,.088,.12)
    elif name in ('Poppy','Bloom','Ember'):
        for j in range(3+variation):
            note(j*.021,175+j*105,.018,.63,380 if hit else -118)
    elif name in ('Silver','Wing'):
        # Modulate the rustle like fluttering leaves.
        if name=='Silver':
            x[:]=np.convolve(x,[.15,.22,.26,.22,.15],mode='same')
        x*=.65+.34*np.cos(t*np.pi*(30+variation*11))
        note(.01,870 if name=='Silver' else 230,.044,.115,130,True)
    x*=np.minimum(t/.002,1)*np.minimum((length-t)/.066,1)**2*np.exp(-t*2.6)
    x=np.tanh(x*(.14 if death else .19)/max(.012,np.sqrt(np.mean(x*x))))
    x*=min(.85/(np.abs(x).max()+.0001),(.093 if death else .14)/np.sqrt(np.mean(x*x)))
    return x
preview=[]
for name in takes:
    for hit in range(1 if name.startswith('Fade') else 2):
        for variant in range(2):
            x=produce(name,hit,variant)
            stem='SFX_'+name+('Hit' if hit else 'Cast')+str(variant)
            wav(dest/(stem+'.wav'),x)
            if variant==0 or name.startswith('Fade'):preview.extend((x,np.zeros(2205)))
wav(project/'Saved'/'CombatReel.wav',np.concatenate(preview))
tex=Image.new('RGB',(256,256))
d=ImageDraw.Draw(tex)
for i,c in enumerate((dest/'palette.txt').read_text().split()):
    x,y=i%16*16,i//16*16
    d.rectangle((x,y,x+15,y+15),'#'+c)
tex.save(dest/'T_Botany.png')
print(len(list(dest.glob('*.wav'))),'game cues')

