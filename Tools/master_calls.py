"""Level ElevenLabs takes. Mix a shared family transient under each seed."""
from species_calls import prompts,folder,project,records,grades
from attack_cast import forms
import numpy as np
import wave
dest=project.parent/'Exports'/'SpeciesCalls'
dest.mkdir(exist_ok=True)
rate=22050
def read(name):
 with wave.open(str(folder/(name+'.wav')),'rb') as f:
  assert f.getframerate()==rate and f.getsampwidth()==2
  a=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').astype(float).reshape(-1,f.getnchannels()).mean(axis=1)
 a-=a.mean()
 assert np.max(abs(a))>24,name
 a/=np.max(abs(a))
 return a[max(0,np.flatnonzero(abs(a)>.087)[0]-82):]
def save(path,x):
 with wave.open(str(path),'wb') as f:
  f.setparams((1,2,rate,0,'NONE','not compressed'))
  f.writeframes((x*32767).astype('<i2').tobytes())
assert len(set(k.lower() for k in prompts))==len(prompts)
sounds={}
for k in sorted(prompts):
 v=records[k]
 family=v['family']
 tier=list(grades).index(v['grade']) if family else 3
 y=read('Cast109_'+k)[:int(rate*(.27+.033*tier))]
 if family:
  stem=read(forms[family]+'0')
  t=np.arange(len(y))*(1.12-.045*tier)
  y=.76*y+.46*np.interp(t,np.arange(len(stem)),stem,right=0)
 y=np.tanh(y*.22/max(.002,np.sqrt(np.mean(y*y))))
 y*=np.minimum(1,np.arange(len(y))/42)*np.minimum(1,np.arange(len(y))[::-1]/1460)**2
 y*=min(.86/max(abs(y)),.132/np.sqrt(np.mean(y*y)))
 assert len(y)>.06*rate and np.sqrt(np.mean(y*y))>.021,k
 save(dest/('SFX_Call_'+k+'.wav'),y)
 sounds[k]=y
assert len(set(y.tobytes() for y in sounds.values()))==len(prompts)
keys=sorted([k for k,v in records.items() if v['family']=='Emerald'],key=lambda k:list(grades).index(records[k]['grade']))+['h016','h02O','h01O','h015','h018','h05E']
save(project.parent/'Previews'/'Calls109.wav',np.concatenate([np.r_[sounds[k],np.zeros(5300)] for k in keys]))
(project/'Source/SeedsAndSpores/Private/SeedSporeCalls.inl').write_bytes(''.join(f'GROVE_CALL({k})\n' for k in sorted(prompts)).encode())
print(len(sounds),'unique clips')
