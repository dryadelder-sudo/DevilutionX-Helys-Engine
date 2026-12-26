#!/usr/bin/env python3
import tempfile
import unittest
import zipfile
from pathlib import Path

from apk_package import compare, payload, prepare


class ApkPackageTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.original = self.root / "debug.apk"
        self.unsigned = self.root / "unsigned-package.bin"
        with zipfile.ZipFile(self.original, "w") as z:
            z.writestr("AndroidManifest.xml", b"fixture")
            z.writestr("resources.arsc", b"resource")
            z.writestr("lib/arm64-v8a/libdevilutionx.so", b"native", compress_type=zipfile.ZIP_DEFLATED)
            z.writestr("META-INF/MANIFEST.MF", b"old signature")
            z.writestr("META-INF/DEBUG.SF", b"old signature")
            z.writestr("META-INF/DEBUG.RSA", b"old certificate")
            z.writestr("META-INF/com/android/build/gradle/app-metadata.properties", b"preserve")
            z.writestr("assets/LICENSE", b"preserve notice")

    def test_strips_only_signature_members(self):
        prepare(self.original, self.unsigned)
        compare(self.original, self.unsigned, require_unsigned=True)
        with zipfile.ZipFile(self.unsigned) as z:
            self.assertNotIn("META-INF/DEBUG.RSA", z.namelist())
            self.assertIn("META-INF/com/android/build/gradle/app-metadata.properties", z.namelist())
            self.assertIn("assets/LICENSE", z.namelist())

    def test_rejects_signed_input(self):
        with self.assertRaisesRegex(ValueError, "JAR signatures"):
            payload(self.original, require_unsigned=True)

    def test_rejects_changed_payload(self):
        prepare(self.original, self.unsigned)
        with zipfile.ZipFile(self.unsigned, "a") as z:
            z.writestr("assets/unexpected", b"wrong")
        with self.assertRaisesRegex(ValueError, "payload changed"):
            compare(self.original, self.unsigned)

    def test_rejects_in_place_staging(self):
        with self.assertRaisesRegex(ValueError, "different"):
            prepare(self.original, self.original)


if __name__ == "__main__":
    unittest.main()
