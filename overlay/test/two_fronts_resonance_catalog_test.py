import csv
import struct
from pathlib import Path
import unittest
class ResonanceCatalog(unittest.TestCase):
    def read(self,name):
        with Path('assets/txtdata/items',name).open() as f:
            return list(csv.DictReader(f,delimiter='\t'))
    def test_ring(self):
        base=self.read('two_fronts_resonance.tsv')
        unique=self.read('two_fronts_resonance_unique.tsv')
        self.assertEqual(len(base),1)
        self.assertEqual(len(unique),1)
        self.assertEqual(base[0]['equipType'],'Ring')
        self.assertEqual(base[0]['cursorGraphic'],'245')
        self.assertEqual(unique[0]['uniqueBaseItem'],base[0]['uniqueBaseItem'])
        self.assertEqual(unique[0]['power0'],'TF_RESONANCE')
    def test_defense(self):
        base=self.read('two_fronts_defense.tsv')
        unique=self.read('two_fronts_defense_unique.tsv')
        self.assertEqual(len(base),5)
        self.assertEqual(len(unique),5)
        self.assertEqual([r['uniqueBaseItem'] for r in base],[r['uniqueBaseItem'] for r in unique])
        self.assertEqual([r['power0.value1'] for r in unique],list(map(str,range(5))))
        self.assertTrue(all(None not in row for row in base+unique))
    def test_thrusters(self):
        path=Path('assets/two_fronts/resonance/thrusters.clx')
        data=path.read_bytes()
        self.assertEqual(struct.unpack_from('<I',data)[0],8)
        offsets=struct.unpack_from('<9I',data,4)
        self.assertEqual(offsets[-1],len(data))
        self.assertTrue(all(a<b for a,b in zip(offsets,offsets[1:])))
if __name__=='__main__':unittest.main()
