from pathlib import Path
import json, wave, unittest, runpy, re
from array import array

root=Path(__file__).resolve().parents[2]
export=root.parent/'Exports'/'BotanicalFX'
assets=root/'Content'/'Art'/'Gameplay'/'BotanicalFX'
cast=runpy.run_path(str(root/'Tools'/'attack_cast.py'))
characters=json.loads((root/'Content'/'Data'/'Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']

class TestCombat(unittest.TestCase):
    def test_cast_complete(self):
        table=(root/'Source'/'SeedsAndSpores'/'Private'/'SeedSporeAttackCast.inl').read_text()
        expected={r['family'] or k for k,r in characters.items()}
        self.assertEqual(set(cast['forms']),expected)
        mesh_ids=set()
        for category,ids in cast['groups'].items():
            for idx,(key,pair) in enumerate(zip(ids.split(),cast['shapes'][category].split(),strict=True)):
                head,part=pair.split(':')
                if head=='.': head=category
                self.assertIn(f'BOTANICAL_CAST({key},{category},{head},{part},{idx})',table)
                mesh_ids.update((head,part))
        for name in mesh_ids:
            self.assertTrue((assets/('SM_'+name+'.uasset')).is_file(),name)
            self.assertTrue((export/('SM_'+name+'.fbx')).is_file(),name)
        for key,record in characters.items():
            style=cast['forms'][record['family'] or key]
            self.assertEqual(style in ('Puff','Ring'),'A02J' in record['abilities'])
        self.assertEqual(8,len({cast['forms'][r['family']] for r in characters.values() if r['family']}))

    def test_cast_and_hit_variations(self):
        for style in list(cast['groups'])+['FadeBug','FadeWing','FadeGrub']:
            for part in ['Cast'] if style.startswith('Fade') else ['Cast','Hit']:
                variants=[]
                for n in [0,1]:
                    key=f'SFX_{style}{part}{n}'
                    self.assertTrue((assets/(key+'.uasset')).is_file())
                    with wave.open(str(export/(key+'.wav')),'rb') as w:
                        self.assertEqual((w.getnchannels(),w.getframerate(),w.getsampwidth()),(1,22050,2))
                        samples=array('h',w.readframes(w.getnframes()))
                        self.assertTrue(2000<max(map(abs,samples))<31000)
                        self.assertLess(len(samples),22050*.5)
                        variants.append(samples)
                self.assertNotEqual(variants[0],variants[1])

