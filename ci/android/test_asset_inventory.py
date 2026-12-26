import tempfile
import unittest
from pathlib import Path

from check_asset_inventory import check_inventory


class AssetInventoryTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.path = "two_fronts/sono_laser/impact0.clx"
        a = self.root / "assets" / self.path
        a.parent.mkdir(parents=True)
        a.write_bytes(b"test")
        self.cmake = self.root / "CMake/Assets.cmake"
        self.cmake.parent.mkdir()

    def test_correct(self):
        self.cmake.write_text(f"set(devilutionx_assets\n  {self.path}\n)\n")
        self.assertEqual(check_inventory(self.root), 1)

    def test_missing_impact(self):
        self.cmake.write_text("set(devilutionx_assets\n)\n")
        with self.assertRaisesRegex(ValueError, "impact0.clx"):
            check_inventory(self.root)

    def test_duplicate_and_stale(self):
        self.cmake.write_text(f"  {self.path}\n  {self.path}\n  two_fronts/stale.wav\n")
        with self.assertRaisesRegex(ValueError, "duplicates=.*impact0.clx"):
            check_inventory(self.root)
