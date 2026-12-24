"""Synchronized, isolated ElevenLabs garden foley. Cache takes in the project sound library."""
from seed_rewards import prompts, source, dest, np, wave
from concurrent.futures import ThreadPoolExecutor
cues={
'GroveLost':(2.4,'Fantasy garden game defeat sound effect, single weighty hollow wood thud then a descending magical wilt, soft crackle of collapsing leaves and a trail of drooping glass drops. Sad, expressive. No speech, no music'),
'SpadeDrop':(.75,'A small steel shovel drops onto garden dirt with a very clear metal clink, dry handle clatter and a short bounce in grass'),
'LastPaws':(1.1,'One adorable tiny startled woodland animal squeak followed by frantic little scurrying footsteps in dry leaves, running away'),
'KeeperUp':(1.15,'Whimsical cartoon gardener springs to his feet, wood handle swish and a satisfying twangy leaf pop, determined and cheerful'),
'GroveReady':(1.65,'Tiny garden hut door pops open with a wooden click, joyous airy rush of tumbling spring leaves and a cascade of magical glass dew drops, bright playful game start sound effect, no music, no voice'),
'ShovelCast':(.62,'A light wooden handle swings fast through air, playful rising swoop ending with a tiny metallic shovel flick'),
'PetalVolley':(1.4,'A magical handful of big seed pods leaps free in three staggered juicy pops then a liquid shower of petals sparkling and scattering'),
'AncientAwaken':(2.4,'Extraordinary gigantic ancient tree breaking through the ground, deep bass wood crack rolls into a massive resonant crystalline explosion surrounded by rushing wind, long majestic sparkling decay, punchy on mobile'),
'BudSpring':(.82,'Small juicy bud springs open with a warm rubbery pop followed by two delicate tiny dew drops in quick succession'),
'SpadeBite':(.52,'One small steel garden spade bites into damp soil immediately, gritty sharp crunch then a brief wooden handle creak'),
'RootVault':(.81,'Elastic garden roots pull free with a weighty rubbery cork POP and launch straight upward, a rapid climbing swish of rustling leaves'),
'SeedRecall':(1.36,'Magical rushing leaves spiral down from above and accelerate into a short vacuum suck at the very end, silky sweeping air, building anticipation'),
'SoilBurst':(.83,'Deep satisfying earthy THUMP ejecting a soft cloud of dusty soil, gritty little clods raining back to the ground'),
'CanopyOpen':(1.74,'An enormous flower bursts into bloom, rich rounded woody impact, opening springy leaves snapping rapidly outward and sparkling dew scattering into a brilliant long crystalline shimmer')
}
layers={
'RootVault':('VaultWind','A close continuous swishing sound traveling rapidly upward, rising flutter of several leafy fronds whipping through air, smooth crescendo, sustains for one second',1.1,.09,.58),
'SeedRecall':('RecallWind','One sustained continuous rushing swirl of little leaves in wind accelerating for the entire length, sweeping downward. Airy suction crescendo building to the very end. A single smooth reverse whoosh',1.72,0.,1.12),
'CanopyOpen':('BloomDew','A continuous spray of hundreds of tiny twinkling magical glass dew drops and sparkling fizz, shimmering and cascading for two seconds, sustained fairy dust sound',2.1,.18,.68)}
def make(name):
    duration,prompts[name]=cues[name]
    sr,x=source(name,duration)
    if name in layers:
        from attack_foley import folder,request
        layer,text,length,delay,volume=layers[name]
        request((layer,text),length)
        with wave.open(str(folder/(layer+'.wav')),'rb') as w:
            assert w.getframerate()==sr
            y=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').reshape(-1,w.getnchannels()).astype(float).mean(axis=1)
        y-=y.mean()
        y/=np.abs(y).max()
        if name=='SeedRecall':
            y=y[-int(1.47*sr):]
            x*=.37
        elif name=='RootVault':y=y[int(.15*sr):]
        else:
            # Stretch the generated dew trail over the full name reveal.
            y=np.interp(np.arange(int(1.86*sr))*.84,np.arange(len(y)),y)
        mix=np.zeros(max(len(x),int(delay*sr)+len(y)))
        mix[:len(x)]+=x
        mix[int(delay*sr):]+=volume*y
        x=mix
    x[:48]*=np.linspace(0,1,48)
    x[-740:]*=np.linspace(1,0,740)
    x*=min(.89/np.abs(x).max(),.164/np.sqrt((x*x).mean()))
    with wave.open(str(dest/(name+'.wav')),'wb') as w:
        w.setparams((1,2,sr,0,'NONE','not compressed'))
        w.writeframes((x*32767).astype('<i2').tobytes())
if __name__=='__main__':
    make('GroveLost')
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(make,list(cues)[1:]))
