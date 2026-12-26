from attack_foley import request,folder,project
import numpy as np
import wave
for name,prompt in [('GardenFlourish','Rewarding crisp wood button click followed immediately by a rising sparkle of tiny popping flower buds and a bright glassy dew drop ping'),('KeeperLeap','Tiny boots spring upward, quick rising air zip with a crisp little flutter of leaves'),('KeeperTouchdown','Two miniature boots land together with a plump felt thump and a little crisp grassy crunch')]:
    request((name,prompt),.5)
    with wave.open(str(folder/(name+'.wav')),'rb') as f:
        rate=f.getframerate()
        x=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').astype(float).reshape(-1,f.getnchannels()).mean(axis=1)
    x=x[max(0,np.argmax(abs(x)>.08*max(abs(x)))-150):]
    y=np.interp(np.linspace(0,len(x)-1,int(rate*.32)),np.arange(len(x)),x)
    y*=21500/max(abs(y))
    y[:70]*=np.linspace(0,1,70)
    y[-900:]*=np.linspace(1,0,900)
    with wave.open(str(project.parent/'Exports'/'BotanicalFX'/(name+'.wav')),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','not compressed'))
        f.writeframes(y.astype('<i2').tobytes())
    print(name,'peak ms',round(np.argmax(abs(y))*1000/rate))
