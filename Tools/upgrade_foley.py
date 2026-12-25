"""Cache separate ElevenLabs sounds for the first stir and two strengths of upgrade."""
from fusion_foley import cues,make
growth={
    'BudSparkle':(1.24,'Dazzling bright magic pixie reward effect. A crisp glass ping explodes into a fast upward glittering cascade of tiny luminous dewdrop chimes with a silvery airy trail. Immediately bright and sparkling, no voices or music'),
    'BudShiver':(.55,'Cartoon plant winding up to spring, quick tightly spaced wet leaf rustles and an elastic rising rubbery woody creak, very short anticipation, close and tactile'),
    'BudBreak':(1.45,'A plump magical bud bursts open with a punchy cork pop, thick warm woody impact, a rush of unfolding leaves and sparkling little dew drops cascading away. Exuberant whimsical garden upgrade, clear on a phone speaker'),
    'CrownBreak':(1.85,'Huge enchanted tree bursts into full bloom. One powerful rounded woody thwump with a crisp snapping pod, spray of bright crystal dew and wind through hundreds of rapidly unfurling leaves. Rich and uplifting, a big fantasy game upgrade reward')
}
if __name__=='__main__':
    cues.update(growth)
    for name in growth:make(name)
