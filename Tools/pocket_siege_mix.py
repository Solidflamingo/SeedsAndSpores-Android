"""Prepare the garden jig and mux a proof of the animation with its in-game ElevenLabs cues."""
from pathlib import Path
import sys, wave, subprocess
import numpy as np
root=Path(__file__).resolve().parents[2]
folder=root/'Exports'
with wave.open(str(folder/'music-74s-b0ffb18a4724.wav'),'rb') as f:
    sr=f.getframerate()
    x=np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2)/32768.
assert sr==48000 and len(x)==74*sr
# Six passes of the animation, 48 bars at 160 bpm. Cross the seam on matching beats.
n=int(.75*sr)
w=np.linspace(0,1,n)[:,None]
y=x[:72*sr].copy()
y[:n]=x[72*sr:72*sr+n]*np.cos(w*np.pi/2)+x[:n]*np.sin(w*np.pi/2)
y=np.tanh(y*1.52)
with wave.open(str(folder/'PocketSiege.wav'),'wb') as f:
    f.setparams((2,2,sr,0,'NONE','not compressed'))
    f.writeframes(np.round(32767*y).astype('<i2').tobytes())
print('loop seconds',len(y)/sr,'peak',abs(y).max(),'seam delta',max(abs(y[-1]-y[0])))
if len(sys.argv)>1:
    dest=root/'Previews'/'PocketSiege'
    cmd=[sys.argv[1],'-y','-v','error','-framerate','60','-i',str(dest/'garden_%04d.jpg'),'-i',str(folder/'PocketSiege.wav')]
    chain=['[1:a]atrim=0:12,volume=.70[m]']
    events=[('BootThock',1.125+i*.75,.38, .94+i*.07) for i in range(4)]
    events += [('SpadeSlam',3.97,.32,1.07),('AncientAwaken',4.14,.32,1.17),('PetalVolley',7.1,.42,1.1),('PollenPoof',7.5,.5,.86),('BudSpring',8.86,.26,1.24)]
    for i,(name,when,gain,rate) in enumerate(events):
        cmd+=['-i',str(folder/'BotanicalFX'/(name+'.wav'))]
        chain.append(f'[{i+2}:a]aresample=48000,asetrate={round(48000*rate)},aresample=48000,volume={gain},adelay={round(when*1000)}:all=1[c{i}]')
    chain.append('[m]'+''.join(f'[c{i}]' for i in range(len(events)))+f'amix=inputs={1+len(events)}:normalize=0:duration=first[a]')
    subprocess.run(cmd+['-filter_complex',';'.join(chain),'-map','0:v','-map','[a]','-c:v','libx264','-preset','fast','-crf','16','-pix_fmt','yuv420p','-c:a','aac','-b:a','224k','-movflags','+faststart',str(dest/'Pocket-Siege.mp4')],check=True)
