"""Portable catalog regression for the independent firearm affix pool."""
import csv
from pathlib import Path
import unittest

class FirearmAffixTest(unittest.TestCase):
    def test_tables(self):
        for root in ("assets", "mods/hf"):
            for kind in ("prefixes", "suffixes"):
                with Path(root, "txtdata/items", f"item_{kind}.tsv").open() as f:
                    rows = list(csv.DictReader(f, delimiter="\t"))
                for row in rows:
                    self.assertNotIn(None,row)
                    types = row["itemTypes"].split(",")
                    self.assertEqual(types.count("Firearm"), int("Bow" in types or row["power"] in {"TARGAC","INDESTRUCTIBLE","STEALMANA","STEALLIFE","FASTATTACK","DUR"}))
                if kind == "suffixes":
                    bashing = next(r for r in rows if r["name"] == "bashing")
                    self.assertEqual(set(bashing["itemTypes"].split(",")), {"Weapon","Firearm"})
                    for name in ("piercing","puncturing","swiftness","the ages","vampires"):
                        self.assertIn("Firearm",next(r for r in rows if r["name"]==name)["itemTypes"].split(","))
    def test_catalog(self):
        with Path("assets/txtdata/items/two_fronts_sono.tsv").open() as f:
            items=list(csv.DictReader(f,delimiter="\t"))
        self.assertEqual(len(items),15)
        self.assertTrue(all(i["itemType"]=="Firearm" for i in items))

if __name__ == "__main__":
    unittest.main()
