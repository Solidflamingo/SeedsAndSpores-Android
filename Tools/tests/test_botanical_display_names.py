import json
import unittest
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SOURCE_DATA_PATH = PROJECT_ROOT / "Content" / "Data" / "Gem TD v7.9 data.json"
DISPLAY_DATA_PATH = PROJECT_ROOT / "Content" / "Data" / "Botanical Display Names.json"

EXPECTED_GRADE_LABELS = [
    "Chipped",
    "Flawed",
    "Normal",
    "Flawless",
    "Perfect",
    "Great",
]

DISPLAY_GRADES = dict(zip(EXPECTED_GRADE_LABELS, ["Tiny", "Fertile", "Verdant", "Exalted", "Ancient", "Primordial"]))

EXPECTED_RECIPE_NAMES = {
    "h015": "Black Bat Flower",
    "h01O": "Bloodroot",
    "h01N": "Black Hellebore",
    "h01B": "American Lotus",
    "h018": "Jade Vine",
    "h03X": "Green Hellebore",
    "h040": "Blue Passionflower",
    "h017": "Panicle Hydrangea",
    "h029": "Red Spider Lily",
    "h01A": "Silver Ragwort",
    "h016": "Blood Lily",
    "h019": "Night-blooming Cereus",
    "h014": "Yellow Lady's-slipper",
    "n000": "Bird of Paradise",
    "n00C": "Crown of Thorns",
    "n002": "Purple Passionflower",
    "n004": "Bearded Iris",
    "n008": "Monkshood",
    "n00E": "Trumpet Creeper",
    "n001": "Round-leaved Sundew",
    "n009": "Moonflower",
    "n003": "Southern Magnolia",
    "n00A": "Common Elderflower",
    "n00F": "Viper's Bugloss",
    "n005": "Ghost Orchid",
}


def load_display_names():
    source = json.loads(SOURCE_DATA_PATH.read_text(encoding="utf-8"))
    display_data = json.loads(DISPLAY_DATA_PATH.read_text(encoding="utf-8"))
    names = {}
    scientific_names = {}

    for tower_id, tower in source["towers"].items():
        family = tower.get("family", "")
        if family:
            family_data = display_data["families"][family]
            family_name = family_data["display_name"]
            grade = tower["grade"]
            names[tower_id] = f"{DISPLAY_GRADES[grade]} {family_name} Seed"
            scientific_names[tower_id] = family_data["scientific_name"]
        else:
            entry = display_data["towers"][tower_id]
            names[tower_id] = entry["display_name"]
            if "scientific_name" in entry:
                scientific_names[tower_id] = entry["scientific_name"]

    return source, display_data, names, scientific_names


class BotanicalDisplayNamesTests(unittest.TestCase):
    def test_every_tower_record_has_one_display_name(self):
        source, display_data, names, _ = load_display_names()
        non_family_ids = {
            tower_id
            for tower_id, tower in source["towers"].items()
            if not tower.get("family")
        }

        self.assertEqual(len(source["towers"]), 119)
        self.assertEqual(set(names), set(source["towers"]))
        self.assertEqual(set(display_data["towers"]), non_family_ids)

    def test_family_grade_labels_are_preserved_in_source_order(self):
        source, display_data, names, _ = load_display_names()

        for family, family_data in display_data["families"].items():
            records = [
                (tower_id, tower)
                for tower_id, tower in source["towers"].items()
                if tower.get("family") == family
            ]
            self.assertEqual(
                [tower["grade"] for _, tower in records],
                EXPECTED_GRADE_LABELS,
                family,
            )
            expected_names = [
                f"{DISPLAY_GRADES[grade]} {family_data['display_name']} Seed"
                for grade in EXPECTED_GRADE_LABELS
            ]
            self.assertEqual([names[tower_id] for tower_id, _ in records], expected_names)

    def test_recipe_outputs_use_the_requested_botanical_names(self):
        source, _, names, _ = load_display_names()

        for tower_id, expected_name in EXPECTED_RECIPE_NAMES.items():
            self.assertEqual(names[tower_id], expected_name, tower_id)

        self.assertEqual(names["h04A"], "Rafflesia")
        self.assertEqual(names["n00H"], "Garden Keeper")

    def test_scientific_names_are_available_as_separate_metadata(self):
        _, _, _, scientific_names = load_display_names()

        self.assertEqual(scientific_names["h00M"], "Papaver rhoeas")
        self.assertEqual(scientific_names["h015"], "Tacca chantrieri")
        self.assertEqual(scientific_names["h04A"], "Rafflesia arnoldi")

    def test_playable_starters_use_their_botanical_meshes(self):
        source, display_data, names, _ = load_display_names()
        mesh_assets = display_data["mesh_assets"]

        self.assertEqual(mesh_assets, {
            "h00T": "SM_Tower_Poppy",
            "h00H": "SM_Tower_Amethyst_Deceiver",
        })
        self.assertEqual(display_data["family_mesh_assets"], {
            "Ruby": "SM_Tower_Poppy",
            "Amethyst": "SM_Tower_Amethyst_Deceiver",
        })
        self.assertEqual(display_data["default_mesh_asset"], "SM_Tower_Botanical")
        self.assertEqual(names["h00T"], "Ancient Poppy Seed")
        self.assertEqual(names["h00H"], "Verdant Amethyst Deceiver Seed")
        self.assertEqual(source["towers"]["h00T"]["family"], "Ruby")
        self.assertEqual(source["towers"]["h00H"]["family"], "Amethyst")

    def test_gameplay_tables_reference_complete_source_records(self):
        source = json.loads(SOURCE_DATA_PATH.read_text(encoding="utf-8"))
        tower_ids = set(source["towers"])

        self.assertEqual(len(source["quality"]), 9)
        for level, quality in enumerate(source["quality"]):
            self.assertEqual(quality["level"], level)
            self.assertEqual(len(quality["ordinary_outcomes_1_to_80"]), 80)
            self.assertTrue(set(quality["ordinary_outcomes_1_to_80"]) <= tower_ids)
            self.assertAlmostEqual(sum(quality["percent"].values()), 100.0)

        self.assertEqual(
            [(entry["eligible_outcomes"], entry["roll_count"]) for entry in source["extra_chance"]],
            [(3, 83), (4, 84), (5, 85), (6, 86), (7, 87), (8, 88)],
        )
        for merge_table in source["equal_gem_merges"].values():
            self.assertTrue(set(merge_table) <= tower_ids)
            self.assertTrue(set(merge_table.values()) <= tower_ids)

        for recipe in source["recipes"]:
            self.assertIn(recipe["id"], tower_ids)
            self.assertTrue(set(recipe["required"]) <= tower_ids)
            self.assertTrue(set(recipe.get("plus_one_of", [])) <= tower_ids)
        for link in source["upgrade_links"]:
            self.assertIn(link["source"], tower_ids)
            self.assertIn(link["target"], tower_ids)
            self.assertGreaterEqual(link["gold"], 0)

    def test_waves_tests_and_routes_support_both_source_modes(self):
        source = json.loads(SOURCE_DATA_PATH.read_text(encoding="utf-8"))
        self.assertEqual(source["modes"]["Classic"]["final_wave"], 42)
        self.assertEqual(source["modes"]["Race"]["final_wave"], 50)
        self.assertEqual(len(source["waves"]), 50)
        self.assertEqual(len(source["routes"]), 8)

        for wave in source["waves"]:
            if wave["wave"] <= 42:
                self.assertIn("Classic", wave["modes"])
            self.assertIn("Race", wave["modes"])
            self.assertTrue(wave["standard"]["name"])
        for test in source["tests"]:
            self.assertIn(test["mode"], source["modes"])
            self.assertIn(test["after"], source["modes"][test["mode"]]["tests"])
            self.assertTrue(test["unit"]["name"])
        for route in source["routes"]:
            self.assertGreaterEqual(len(route["waypoints"]), 2)


if __name__ == "__main__":
    unittest.main()
