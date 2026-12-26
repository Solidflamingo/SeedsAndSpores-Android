from attack_foley import request, folder, project
import wave, sys, numpy as np
cues={
    'SeedHappy':(.54,'Instant bright wooden pop with a tiny springy upward glass ping and crisp leafy rustle, satisfying tactile confirmation, no voice'),
    'CanRain':(.62,'Tiny metal watering can pours a quick distinctive liquid trickle onto moist soil, several clear splishy drops'),
    'HeelPop':(.5,'Immediate close thwack of a leather boot kicking a round rubber ball, low punch with a springy cartoon pop'),
    'ForgeStrike':(.81,'Huge heavy shovel slams rich earth, deep sharp WHUMP, crunchy dirt cascades, bright metallic ring'),
    'LeafFlick':(.8,'Rapid crisp fluttering of two soft leaves waving in a gust of wind, three quick papery flaps')
}
for key,(seconds,prompt) in cues.items():
    if len(sys.argv)>1 and key not in sys.argv[1:]:continue
    request((key,prompt), seconds)
    with wave.open(str(folder/(key+'.wav'))) as src:
        rate=src.getframerate()
        a=np.frombuffer(src.readframes(src.getnframes()),dtype='<i2').reshape(-1,src.getnchannels()).mean(axis=1)
    start=max(0,np.argmax(abs(a)>abs(a).max()*.09)-160)
    a=a[start:]
    a*=min(26500/max(1,abs(a).max()),4800/max(1,np.sqrt(np.mean(a*a))))
    a[:64]*=np.linspace(0,1,64)
    a[-380:]*=np.linspace(1,0,380)
    with wave.open(str(project.parent/'Exports'/'Menu18'/(key+'.wav')),'wb') as dst:
        dst.setparams((1,2,rate,0,'NONE','not compressed'))
        dst.writeframes(a.astype('<i2').tobytes())
