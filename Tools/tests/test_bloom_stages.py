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

    def test_projected_growth_across_upgrades(self):
        source = (private / 'SeedSporeGrowth.inl').read_text()
        entries = re.findall(r'TEXT\("(\w+)"\),\{([^}]+)\}', source)
        sizes = {k: [float(v.rstrip('f')) for v in a.split(',')] for k, a in entries}
        self.assertEqual(set(sizes), {k for k, u in data['towers'].items() if 'A02J' not in u['abilities']})
        def area(key):
            width, shift, x, y, height = sizes[key]
            self.assertGreater(min(x, y, width, height), 0)
            record = data['towers'][key]
            self.assertLessEqual(x, 1.91 if not record['family'] else 1.64 if record['grade']=='Great' else 1.25)
            return x*y
        for link in data['upgrade_links']:
            start, end = link['source'], link['target']
            if start in sizes:
                with self.subTest(start=start, end=end):
                    self.assertGreater(area(end), area(start)*1.05)
        for family in {r['family'] for r in data['towers'].values() if r['family']}:
            row = {r['grade']: k for k, r in data['towers'].items() if r['family'] == family}
            sequence = [row[g] for g in 'Chipped Flawed Normal Flawless Perfect Great'.split()]
            for a, b in zip(sequence, sequence[1:]):
                self.assertGreater(sizes[b][2], sizes[a][2]*1.04)
                self.assertGreater(sizes[b][4], sizes[a][4]*1.06)
            series = [area(key) for key in sequence]
            self.assertGreater(series[-1], series[-2]*1.56)
            for before, after in zip(series, series[1:]):
                self.assertGreater(after, before*1.35)

    def test_screenshots_cover_every_combination(self):
        script = (private / 'SeedSporeGardenAudit.cpp').read_text()
        shown = {row['id'] for row in data['recipes']}
        for group in ['Routes', 'Forms']:
            block = re.search(group + r'\[\]=\{([^}]+)\}', script).group(1)
            shown.update(re.findall(r'TEXT\("(\w+)"\)', block))
        self.assertEqual(shown, set(stages['tiers']))

