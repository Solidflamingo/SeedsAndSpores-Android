"""Two ElevenLabs character foley takes for each playable seed family."""
from fusion_foley import cues,make
voices={
'Amethyst':'a tiny sleepy mushroom creature, soft breathy rubbery little nasal squeak with a rounded boing',
'Aquamarine':'a little aquatic sprite, very bubbly high liquid bloop with a cute squeaky chirp',
'Diamond':'a tiny fluffy white owlet, soft pure high peep with a breathy coo',
'Emerald':'a chubby acorn creature, warm hollow low chipmunk chirrup with a woody little pop',
'Opal':'a little bunny carrot creature doing a bright bouncy nasal squeak with a little hiccup',
'Ruby':'a cheeky red flower sprite with a high quick squeaky giggle and a tiny pop',
'Sapphire':'a tiny bluebell sprite with a delicate bell-like bird whistle and a bright peep',
'Topaz':'a sunny little sunflower chick chirring like an excited baby songbird'}
for family,tone in voices.items():
    cues['Pick'+family]=(.63,'One adorable nonverbal animal call from '+tone+'. Curious short rising inflection, as if asking a question. Dry and clean.')
    cues['Fuse'+family]=(.86,'Joyful nonverbal creature exclamation from '+tone+'. Two excited little squeals leaping up in pitch and resolving to a happy trill. Dry and clean.')
if __name__=='__main__':
    for family in voices:
        for action in ('Pick','Fuse'):
            make(action+family)
