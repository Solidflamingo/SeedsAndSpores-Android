"""Generate and trim the ElevenLabs upgrade and fusion effects. Reuse cached source takes."""
import wave
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from attack_foley import folder, project, request

cues = {
    'Rush': (1.1, 'A fast spiraling intake of wind gathering loose leaves and tiny rattling seeds, rising to a tight magical suction pop'),
    'Burst': (.95, 'Plump magical flower bursting open with a punchy wooden thud then crisp scattering dewdrops'),
    'Nova': (1.65, 'Legendary giant nature evolution impact, immense warm woody boom, canopy unfurls in a brilliant shower of glittering crystal fragments'),
    'Splash': (.85, 'A cartoon gardener flings a bucket of water in a single quick arc, wet swoosh with a splash and tiny seed rattles'),
    'Tumble': (.62, 'Funny rubbery spring recoil followed by a soft little cartoon thump on grass'),
    'Vine': (.8, 'Taut green vines unwinding and snapping out with three quick wet leaf flaps'),
    'Frost': (.87, 'A little spray of icicles crystallizes instantly, scattered glassy ice chips tinkle'),
    'Ember': (.9, 'Sudden blooming puff of flame whooshes upward, tiny sparks crackle and scatter'),
    'Spore': (.75, 'Fleshy fantasy mushroom puffball pops with a cloud of fizzing soft dust bubbles'),
    'Petal': (.88, 'A royal orchid blooms with a flutter of silky petals, soft luminous fairy dust shimmer'),
    'Root': (.76, 'A thick old root erupts through earth, chunky soil crunch and a woody splitting crack'),
    'Zap': (.72, 'Sharp magical electric fizz, three rapid glittering high voltage snaps, playful'),
    'Honey': (.75, 'Cluster of glossy honey bubbles bouncing and popping in quick succession, cute sticky plips'),
    'Silver': (.8, 'Shimmering pinwheel of delicate silver fern fronds slices the air and spins to a halt'),
    'Spider': (.7, 'Rapid staccato plucking of tight tangling silk strings, glossy elastic zing'),
    'Bats': (.78, 'A tiny swarm of wings flaps up suddenly, little playful bat squeaks'),
    'Lotus': (.84, 'A pond ripple spreads in three clear watery glugs and a single opalescent plink'),
    'Hydrangea': (.85, 'A hydrangea head of hundreds of tiny flower buds popping in a rapid cascade like bubble wrap'),
    'Cereus': (.95, 'Night flower unfolds with a moonlit airy gasp of wind and silver star dust'),
    'Cannon': (.65, 'A cartoon hollow bamboo stalk launches three seeds with deep cork pops'),
    'Coral': (.8, 'A magical reef erupts with a short shower of sizzling underwater bubbles'),
    'Cage': (.68, 'Bamboo trap snapping together, many hollow wood clicks closing quickly'),
    'Webcap': (.79, 'Springy spider silk being stretched and released with a wet reverberant twang'),
    'Turkey': (.75, 'Stack of paper thin brittle mushroom fans opening with a crisp paper flutter and snap'),
    'Chanterelle': (.88, 'A single bright tiny fairy bell struck inside a hollow forest mushroom, hollow plink with sparkling resonance'),
    'Ruby': (.8, 'A glossy red crystal bursts with a rich brittle gemstone crunch and glittering fragments'),
    'Earthstar': (.98, 'A deep compact earthy thud then a starry spray of fast whistling comet trails'),
    'Mane': (.71, 'A puff of fluffy fur unfurls with a soft brushing swish and tiny pearls rattling'),
    'Puffball': (.81, 'Soft pressurized mushroom inflates and releases a funny airy bubbly poof'),
    'Ghost': (.96, 'Ethereal forest mist suddenly materializes with a breathy reverse wind rush and haunting glass shimmer'),
}


def bake(key):
    duration, prompt = cues[key]
    name = 'Evolve' + key
    request((name, prompt), duration)
    with wave.open(str(folder / (name + '.wav')), 'rb') as src:
        rate = src.getframerate()
        assert src.getsampwidth() == 2
        a = np.frombuffer(src.readframes(src.getnframes()), dtype='<i2').reshape(-1, src.getnchannels()).mean(axis=1)
    peak = abs(a).max()
    assert peak > 20
    active = np.flatnonzero(abs(a) > peak * .012)
    a = a[max(0, active[0]-rate//100):active[-1]+rate//15]
    n = min(len(a)//3, rate//25)
    a[-n:] *= np.linspace(1, 0, n)
    a[:32] *= np.linspace(0, 1, 32)
    a *= min(24500/peak, 3900/np.sqrt(np.mean(a*a)))
    out = project / 'Saved' / 'ElevenCrown'
    out.mkdir(parents=True, exist_ok=True)
    with wave.open(str(out / ('Crown' + key + '.wav')), 'wb') as dst:
        dst.setparams((1, 2, rate, 0, 'NONE', 'not compressed'))
        dst.writeframes(a.astype('<i2').tobytes())


if __name__ == '__main__':
    bake('Splash')
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(bake, [k for k in cues if k != 'Splash']))
