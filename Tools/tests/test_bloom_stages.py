"""The display scale must keep pace with the actual upgrade graph."""
import json
from pathlib import Path
import re
import runpy
import unittest

tools = Path(__file__).resolve().parents[1]
private = tools.parent / 'Source' / 'SeedsAndSpores' / 'Private'
data = json.loads((tools.parent / 'Content' / 'Data' / 'Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))
stages = runpy.run_path(str(tools / 'bloom_tiers.py'))


class BloomStages(unittest.TestCase):
    def test_runtime_and_blender_match(self):
        lookup = (private / 'SeedSporeBloomTiers.inl').read_text()
        entries = re.findall(r'TEXT\("(\w+)"\), (\d+)', lookup)
        runtime = {code: int(stage) for code, stage in entries}
        self.assertEqual(len(runtime), len(entries))
        self.assertEqual(runtime, stages['tiers'])
        self.assertEqual(set(runtime), {key for key, row in data['towers'].items() if not row['family']})

    def test_upgrades_increase_both_dimensions(self):
        source = (private / 'SeedSporeDefenseActors.cpp').read_text()
        def values(name):
            content = re.search(name + r'\[\]\s*=\s*\{([^}]+)\}', source).group(1)
            return list(map(float, content.split(',')))
        width, height = values('Spans'), values('Statures')
        self.assertEqual(len(width), len(stages['levels']))
        self.assertEqual(len(height), len(width))
        tiers = stages['tiers']
        for link in data['upgrade_links']:
            start, end = link['source'], link['target']
            if start in tiers and end in tiers:
                a, b = tiers[start], tiers[end]
                with self.subTest(start=start, end=end):
                    self.assertGreater(width[b], width[a])
                    # Species may lean toward the natural mesh aspect by up to 2.5 percent.
                    self.assertGreater(height[b] * .975, height[a] * 1.025)

    def test_screenshots_cover_every_combination(self):
        script = (private / 'SeedSporeGardenAudit.cpp').read_text()
        shown = {row['id'] for row in data['recipes']}
        for group in ['Routes', 'Forms']:
            block = re.search(group + r'\[\]=\{([^}]+)\}', script).group(1)
            shown.update(re.findall(r'TEXT\("(\w+)"\)', block))
        self.assertEqual(shown, set(stages['tiers']))

