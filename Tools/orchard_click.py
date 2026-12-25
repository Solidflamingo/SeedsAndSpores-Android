"""One continuous, softly reverberant ElevenLabs confirmation."""
from fusion_foley import cues,make
cues['OrchardEnter']=(1.95,'Fantasy game new adventure confirmation, very immediate crisp little carved wooden button click with an instantly blooming single luminous glass chime and a smooth airy sparkling reverb tail that fades into silence. Warm and delicate.')
if __name__=='__main__':make('OrchardEnter')
cues['BootThock']=(.54,'Punchy cartoon soccer boot kicking a rubber seed, fast air swish and immediate satisfying bouncy THWACK. Close dry sound, no music or voices.')
cues['PollenPoof']=(.81,'Cartoon seed landing with a magical cloud burst, crisp pop into a big soft compressed poof of pollen. Fast and punchy, no music or voices.')
cues['CrownGoal']=(1.21,'Jackpot impact, chunky cartoon rubber smash with a brilliant sparkling glass cascade and a rush of petals. Exuberant, crisp. No music or voices.')
if __name__=='__main__':
    for key in ('BootThock','PollenPoof','CrownGoal'):make(key)
