"""Original nonmusical seed and transplant foley from ElevenLabs."""
from attack_foley import request, folder, project
from concurrent.futures import ThreadPoolExecutor
import wave
import numpy as np
prompts={
'KeepCommon':'A single tiny seed clicks into a soft seed pouch, light dry woody pip',
'KeepUncommon':'A sprouting bean cracks and pops with a tiny bright dewdrop flick at the end',
'KeepRare':'Silky snap of a bud opening, quickly lifting into a glassy dewdrop sparkle, a rewarding little punch',
'KeepEpic':'A large magical flower springs open with an immediate round deep pop, upward rush of leaves and a crisp glittering crest',
'KeepMythic':'Powerful magical seed awakening, thick woody bass impact into a rising spiral of rushing vines that ends in a brilliant crystalline burst, very rewarding',
'KeepAncient':'Huge rich bloom of ancient forest magic, a booming resonant root crack followed by an accelerating upward gust of golden leaves, cascading glass sparks',
'MergeUncommon':'Two hollow acorns knocking together then a tiny crunchy leaf burst',
'MergeRare':'Two elastic bud snaps merging into a larger bright bubbly sprout pop and a shimmering dew drop',
'MergeEpic':'Two thick magical seed impacts in rapid succession fuse in a swirl of living leaves, brilliant bloom with satisfying bass',
'MergeMythic':'Two powerful seed cores slam together, deep resonant wood clack, a vine whip surges upwards into a big crystal flower shatter, punchy fantasy reward',
'MergeAncient':'Two mythic seeds collide with a huge majestic low double boom, towering twisting forest growth surges upwards with a rush of leaves exploding in sunlit crystalline particles',
'VineLift':'A knotted root ball being pulled out of damp loose earth, tension, sharp stringy tearing pop with a whip of vines rising',
'PullEpic':'Epic purple gacha seed reveal. A tight pressurized pod snaps open with a punchy hollow pop, an accelerating flurry of tiny glass seed beads shoots upward, then a bright sharply defined crystal snap and glitter scattering into silence. Playful tactile and surprising, strong midrange on phone speakers',
'PullMythic':'Mythic radiant gacha reveal, spectacular two stage impact. Abrupt powerful woody KRAK, an intense short vacuum suck as the seed pulls energy inward, then a much bigger explosive magical flower bloom with a dense bright rush of sparkling fragments and a weighty bass punch audible on small speakers',
'PullAncient':'Ultimate ancient golden seed gacha reveal. Massive resonant root splits instantly, time seems to pause, a swirling leaf vortex erupts into a huge magical canopy burst. Thunderous layered organic impact, long waterfall of tiny amber crystals scattering into silence',
'HutRattle':'Tiny hollow wooden garden cottage shutters rattling twice as a beetle rushes through, soft woody clack-cluck, brief loose wooden roof tile chatter, light and playful, quiet dry close-up knock, ends quickly',
'VineLand':'A heavy plant landing into a soft garden bed, rich earthy pumph followed by fast crunchy little tendrils burrowing down and leaves settling'}
dest=project.parent/'Exports/BotanicalFX'
def source(name,duration=None):
    take=name+('Bloom' if duration else '')
    request((take,prompts[name]),duration)
    with wave.open(str(folder/(take+'.wav')),'rb') as f:
        rate=f.getframerate()
        x=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').reshape(-1,f.getnchannels()).astype(float).mean(axis=1)
    x-=x.mean()
    peak=np.abs(x).max()
    assert peak>0
    x=x[max(0,np.flatnonzero(np.abs(x)>peak*.058)[0]-100):]
    return rate, x/peak
def make(name):
    rate,x=source(name,{"PullEpic":1.05,"PullMythic":1.46,"PullAncient":1.94}.get(name))
    if name in ('PullEpic','PullMythic'):
        high=name=='PullMythic'
        layer='MythicSurge' if high else 'EpicSurge'
        prompts[layer]=('Super rare magical reward. A whirlwind of shimmering magic accelerates steeply upward, bursts into a wide bright shower of tiny resonating glass droplets. Surreal powerful energy, sparkling trailing decay' if high else 'Bright magical fantasy loot reveal. Exaggerated cartoon energy whoosh rising rapidly into a huge juicy bubble burst and a long radiant spray of sparkling fairy dust. Rich punchy game UI sound design')
        sr,y=source(layer,1.45 if high else 1.15)
        assert sr==rate
        delay=int((.065 if high else .045)*rate)
        result=np.zeros(max(delay+len(y),len(x)))
        result[:len(x)]+=x*(1 if high else .62)
        result[delay:delay+len(y)]+=y*(.53 if high else 1)
        x=result
    tails={'KeepEpic':1.12,'KeepMythic':1.48,'KeepAncient':1.95,
           'MergeEpic':1.32,'MergeMythic':1.75,'MergeAncient':2.18}
    if name in tails:
        sr,y=source(name,tails[name])
        assert sr==rate
        delay=int((.12 if name.startswith('Merge') else .054)*rate)
        result=np.zeros(max(delay+len(y),len(x)))
        result[:len(x)]+=.70*x
        result[delay:delay+len(y)]+=y
        x=result
    if name=='VineLift':
        x=x[:int(.43*rate)]
    x[-500:]*=np.linspace(1,0,500)
    x[:25]*=np.linspace(0,1,25)
    x*=min(.86/np.max(np.abs(x)),.15/np.sqrt((x*x).mean()))
    with wave.open(str(dest/(name+'.wav')),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','not compressed'))
        f.writeframes((x*32767).astype('<i2').tobytes())
if __name__=='__main__':
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(make,prompts))
