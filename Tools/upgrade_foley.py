"""Cache separate ElevenLabs sounds for the first stir and two strengths of upgrade."""
from fusion_foley import cues,make
growth={
    'SpadeSlam':(.86,'Immediate powerful heavy garden spade slamming into packed damp earth, weighty THWACK, sharp metal blade clack on top of a low earthy punch and brief dirt scatter, very close and clear even on mobile speakers'),
    'MouldRise':(1.46,'Uncanny rapid mushroom colony growing, juicy plump hollow bubble pops climbing in quick succession, soft airy magical puff and delicate fizzy twinkles trailing off, charming garden game'),
    'SpadeWhip':(.52,'A close snappy swoosh as a shovel cuts down rapidly through the air, tight crisp whip of air, dry and isolated'),
    'SeedSurge':(1.18,'Huge enchanted leaves snapping open and swirling upward in a rising gust, a burst of magical amber seed sparkles scattering, one triumphant tactile fantasy power up'),
    'BudSparkle':(1.24,'Dazzling bright magic pixie reward effect. A crisp glass ping explodes into a fast upward glittering cascade of tiny luminous dewdrop chimes with a silvery airy trail. Immediately bright and sparkling, no voices or music'),
    'BudShiver':(.55,'Cartoon plant winding up to spring, quick tightly spaced wet leaf rustles and an elastic rising rubbery woody creak, very short anticipation, close and tactile'),
    'BudBreak':(1.45,'A plump magical bud bursts open with a punchy cork pop, thick warm woody impact, a rush of unfolding leaves and sparkling little dew drops cascading away. Exuberant whimsical garden upgrade, clear on a phone speaker'),
    'CrownBreak':(1.85,'Huge enchanted tree bursts into full bloom. One powerful rounded woody thwump with a crisp snapping pod, spray of bright crystal dew and wind through hundreds of rapidly unfurling leaves. Rich and uplifting, a big fantasy game upgrade reward')
}
if __name__=='__main__':
    cues.update(growth)
    for name in growth:make(name)
