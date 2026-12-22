"""Check the shipped Unreal plants and their matching Blender exports."""
from pathlib import Path
import json
import unittest

project = Path(__file__).resolve().parents[2]
source = project.parent / 'Exports' / 'Nursery'
art = project / 'Content' / 'Art' / 'Gameplay' / 'Nursery'
records = json.loads((project / 'Content' / 'Data' / 'Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']
plants = set(records)


class PlantArtTests(unittest.TestCase):
    def test_each_record_has_both_stages(self):
        for code in sorted(plants):
            for stage in ['Kernel', 'Crown']:
                for prefix, ext in [('SM_', '.fbx'), ('T_Icon', '.png')]:
                    stem = prefix + stage + code
                    with self.subTest(stem=stem):
                        self.assertGreater((source / (stem + ext)).stat().st_size, 0)
                        self.assertGreater((art / (stem + '.uasset')).stat().st_size, 0)

    def test_portraits_are_distinct(self):
        from PIL import Image
        from hashlib import sha256
        assigned = {}
        for code in sorted(plants):
            for stage in ['Kernel', 'Crown']:
                name = stage + code
                with Image.open(source / ('T_Icon' + name + '.png')) as icon:
                    pixels = icon.convert('RGBA')
                    self.assertEqual(pixels.size, (192, 192))
                    self.assertEqual(pixels.getextrema()[-1], (0, 255))
                    digest = sha256(pixels.tobytes()).digest()
                    self.assertNotIn(digest, assigned, f"{name} duplicates {assigned.get(digest)}")
                    assigned[digest] = name

    def test_rank_selection_keeps_the_species(self):
        rows = [v for v in records.values() if v['family']]
        for grade in ['Chipped', 'Flawed', 'Normal', 'Flawless', 'Perfect', 'Great']:
            group = [row['family'] for row in rows if row['grade'] == grade]
            self.assertEqual(len(group), 8)
            self.assertEqual(set(group), {row['family'] for row in rows})

