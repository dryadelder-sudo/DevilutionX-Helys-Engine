import json
from pathlib import Path
import tempfile
import unittest

from source_pin import source_pin


class SourcePinTest(unittest.TestCase):
    def test_exact_sha(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / 'manifest.json'
            p.write_text(json.dumps({'public_commit': 'a' * 40}))
            self.assertEqual(source_pin(p), 'a' * 40)

    def test_reject_invalid_sha(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / 'manifest.json'
            for value in ('main', 'a' * 39, 'a' * 41, 'a' * 40 + '\n', 'G' * 40, None):
                with self.subTest(value=value):
                    p.write_text(json.dumps({'public_commit': value}))
                    with self.assertRaises(ValueError):
                        source_pin(p)

    def test_workflow_uses_manifest_for_all_source_references(self):
        root = Path(__file__).resolve().parents[2]
        workflow = (root / '.github/workflows/android-public.yml').read_text()
        self.assertIn('source_pin.py ci/android/manifest.json', workflow)
        self.assertIn('ref: ${{ steps.source-pin.outputs.sha }}', workflow)
        self.assertNotRegex(workflow, r'ref: [0-9a-f]{40}')
        self.assertIn('test "$(git -C public-overlay rev-parse HEAD)" = "$HELYS_PUBLIC_COMMIT"', workflow)
        self.assertIn('--source-sha "$HELYS_PUBLIC_COMMIT"', workflow)
        self.assertEqual(workflow.count('HELYS_PUBLIC_COMMIT: ${{ steps.source-pin.outputs.sha }}'), 2)
