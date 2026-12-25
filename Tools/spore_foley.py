from fusion_foley import cues,make,ThreadPoolExecutor
spores={
'CapTamp':(.52,'Close garden spade pats a seed into soft damp soil with a playful rubbery thunk, a crisp dirt crunch and a tiny hollow plop'),
'CapBurrow':(.72,'Tiny roots wriggle rapidly underground, sinking bubbling cartoon suction and soft muffled dirt crackle'),
'CapThread':(1.65,'Magical mycelium energy races through an underground network. Glassy electric ripples, bright liquid clicks zip together with a powerful resonant vacuum whoosh'),
'CapCrown':(1.8,'Giant fantasy mushroom erupts from the ground with a huge deep woody pop, radiant glass glitter and a long shower of airy spores'),
'CapCoral':(1.15,'A cluster of fire coral bursts into life. Crunchy fiery crackles and rising molten bubbles pop in a bright shower'),
'CapCage':(1.1,'Hollow lattice of brittle twigs springs open with a rubbery twang and fizzy sparkling droplets'),
'CapWeb':(1.22,'A sticky web unfurls with elastic plucks and a bright silky spray of droplets'),
'CapFan':(1.2,'Several leathery mushroom fans snapping open in a rapid flutter ending with a woody snap and gentle hiss'),
'CapVenom':(1.25,'Deep swamp bubble erupts with a venomous juicy hiss and many smaller fizzing bubble pops'),
'CapFlute':(1.12,'Trumpet mushroom pops like a champagne cork, a rush of air through a hollow stalk and tiny seed rattles'),
'CapRuby':(1.35,'Ruby glass bowl bursts out of the dirt, crystal clinks and a dazzling shower of sparkling red glass beads'),
'CapStar':(1.4,'An enormous seedpod splits apart in a bright radial burst with sharp sparkling crackle over a bass thump'),
'CapMane':(1.27,'A fluffy mushroom shakes out its mane with a soft snowball puff and cascading droplets like tiny rain'),
'CapPuff':(1.25,'Huge playful puffball mushroom explodes into a thick airy cloud with deep hollow boff and fizzing pollen'),
'CapFrost':(1.4,'Ice crystals sprout rapidly out of the ground, crisp frosty crack and several glassy splinters tinkling'),
'CapSpirit':(1.55,'Ghostly mushroom appears with an ethereal air suction, spectral rippling glass shimmer and a soft bass impact')
}
if __name__=='__main__':
    cues.update({k:(d,v+'. Isolated game sound effect, no music, no vocals.') for k,(d,v) in spores.items()})
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(make,spores))
