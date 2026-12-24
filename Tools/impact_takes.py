"""ElevenLabs dry transients. Reuse the stored WAV on every subsequent run."""
from attack_foley import request,ThreadPoolExecutor,groups
takes=dict(line.split(' ',1) for line in """Chime A thick icicle spears frozen glass and bursts into tinkling ice splinters
Silver Sharp frost snap, crunchy freezing fern crystals scattering across a pond
Acorn Poison seed cracks hard on bark and acidic sap spits with a hiss
Poppy A plump poppy capsule explodes in a juicy heavy splash and tiny seed rattle
Dew Pressurised droplet slaps a puddle, tight distinct liquid pop
Sun A fistful of sunflower kernels hitting a hollow shell with a crisp rolling crack
Fluff A hard snowy thwack muffled by soft flower down, powdery tail
Cap Elastic mushroom cap whacks a dry hollow log with a bouncy rubber knock
Pearl Snappy pea hits a shell and shatters into porcelain chips
Vine Coiled vine lashes a leaf with a green twig crack and swish
Root Thick tree root erupts under hard ground with a bassy woody crunch
Ember A fat fireball thumps into a log and fizzles into hot cinders
Wing Bat wing slaps fruit skin with a deep leathery flutter
Bloom Plump flower head bursts open with a round hollow pop then silky petals flutter
Puff Fat spore sack implodes with a dusty explosive puff and fizz
Ring Hollow mushroom pulse hits a beetle shell with two resonant glass clicks""".splitlines())
assert set(takes)==set(groups)
if __name__=='__main__':
 jobs=[('Strike_'+k,v) for k,v in takes.items()]
 request(jobs[0])
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(request,jobs[1:]))
