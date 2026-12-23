"""Collect short, reusable ElevenLabs source takes. Only missing takes are generated."""
import json,sys,os,urllib.request,urllib.error
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from attack_cast import groups
project=Path(__file__).resolve().parents[1]
folder=project.parent/'Source'/'BotanicalFX'/'Foley'
folder.mkdir(parents=True,exist_ok=True)
takes={
'Acorn':('An oak acorn cork popping out of a hollow curled leaf, cheerful woody ponk','An acorn shell cracking open on moss, crunchy warm wooden double knock'),
'Poppy':('Dried poppy pod shaking three tiny seeds with a springy snap','Ripe red berry popping against a cluster of soft flower petals, wet little splat'),
'Silver':('A handful of crisp silver leaves flutter rapidly like fluttering paper wings','Small crisp leaves scuff and crumple together with a faint glassy sparkle'),
'Dew':('A round fat water bubble bouncing up with a liquid rising bloop','Small fresh pond splash with two bright dripping water drops'),
'Chime':('Tiny bluebell flower rings gently like a small ceramic bell with a short decay','Two soft resonant porcelain raindrops tapping a glass blossom'),
'Sun':('A sunflower blossoms with a bright warm shimmering sunny twinkle','A little spray of sunflower seeds pattering on wood, golden tinkling finish'),
'Fluff':('Dandelion puff releasing a little cloud of down, breathy and feathery','A handful of down settling with a soft frosted chinkle'),
'Cap':('A rubbery little mushroom cap springs up, squashy rounded boing','A damp plump mushroom bounces onto wet moss with a soft double squish'),
'Pearl':('Small pearls rattle inside a seashell, hollow warm clinks','One luminous pearl bouncing on a shell, soft and glassy'),
'Vine':('A green flexible stem rapidly uncoiling with crunchy leaf rustles','Flexible vine wrapping and squeezing, a taut twig creak and leafy slap'),
'Root':('Tree roots pushing through soil with a short gritty earthy rumble','Crunch of soil followed by a thick red sap droplet plopping on dirt'),
'Ember':('A little fire lily flares open, gentle ignition with tiny crackles','A brief burst of glowing embers sizzling in wet grass'),
'Wing':('Two little velvety bat wings flapping fast and close','Dusky flower petals fold shut, fluttering soft leathery thwap'),
'Bloom':('A flower bud unfurls in a quick succession of soft petal pops','A tiny bouquet bursting open, fluttery blossom shimmer'),
'Puff':('A mushroom puffball releases a single rounded dusty poof','Tiny bubbles of mushroom slime fizz and pop'),
'Ring':('A soft low magical mushroom pulse blooming out like a soft bass marimba','A ring of tiny glass seeds chattering like a rain stick'),
'FadeBug':('A tiny beetle disappears into grass, a muted shell tick and soft moss pat','Tiny dry seed husk softly tumbling twice into leaves'),
'FadeGrub':('Tiny soft jellybean gives a muted plup into damp soil','A little round pea falling into soft mud, low quiet squop'),
'FadeWing':('Little insect wings fold and settle with a single papery flutter','A tiny tuft of down vanishes with a small soft feathery puff')}
assert set(groups)==set(takes)-{'FadeBug','FadeWing','FadeGrub'}
def request(item, duration=None):
    name,text=item
    path=folder/(name+'.wav')
    if path.exists():return
    key=next((v.partition('=')[2].strip().strip(chr(34)+chr(39)) for v in (project/'.env').read_text(encoding='utf-8-sig').splitlines() if v.partition('=')[0].strip()=='ELEVENLABS_API_KEY'),os.getenv('ELEVENLABS_API_KEY'))
    body=dict(text=text+'. One immediate isolated miniature garden game sound effect. Dry close foley, gentle, short. No voice, weapon, arrow, music or ambience.',duration_seconds=.6 if name.startswith('Fade') else .75,model_id='eleven_text_to_sound_v3',prompt_influence=.65,loop=False)
    if duration is not None:
        body.update(text=text+". Single isolated fantasy game reward sound with an immediate strong onset and a clean resonant tail. No music, speech, weapon or ambience.",duration_seconds=duration)
    r=urllib.request.Request('https://api.elevenlabs.io/v1/sound-generation?output_format=wav_22050',headers={'xi-api-key':key,'Content-Type':'application/json'},data=json.dumps(body).encode())
    try:
        with urllib.request.urlopen(r,timeout=50) as src:data=src.read()
    except urllib.error.HTTPError as e:
        print(name,e.code,flush=True);raise
    assert data[:4]==b'RIFF' and len(data)>4096
    path.write_bytes(data)
    print(name,len(data),flush=True)
if __name__=='__main__':
    tasks=[(name+str(i),prompt) for name,prompts in takes.items() for i,prompt in enumerate(prompts)]
    if sys.argv[1:]:tasks=[p for p in tasks if p[0] in sys.argv[1:]]
    request(tasks[0])
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(request,tasks[1:]))
