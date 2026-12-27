import csv
from pathlib import Path
import unittest
class HorizonCatalog(unittest.TestCase):
    def read(self,name):
        with Path('assets/txtdata/items',name).open() as f:
            return list(csv.DictReader(f,delimiter='\t'))
    def test_catalog(self):
        tiers=self.read('two_fronts_horizon.tsv'); uniques=self.read('two_fronts_horizon_unique.tsv')
        self.assertEqual(len(tiers),3); self.assertEqual(len(uniques),6)
        self.assertEqual({r['name'] for r in tiers},{'Horizon'})
        self.assertEqual({r['cursorGraphic'] for r in tiers},{'244'})
        self.assertEqual({r['itemType'] for r in tiers},{'Shield'})
        b=[r['uniqueBaseItem'] for r in tiers]; self.assertEqual(len(set(b)),3)
        self.assertEqual([r['uniqueBaseItem'] for r in uniques],b+b)
        self.assertEqual([r['name'] for r in uniques], ['Helys Event Horizon']*3+['Helys Guardian Horizon']*3)
        self.assertTrue(all(None not in row for row in tiers+uniques))
        for i,row in enumerate(uniques):
            for k,p in enumerate(['ARMOR','STATS','BLOCK','ENERGY']):
                self.assertEqual(row[f'power{k}'],'TF_HORIZON_'+p)
                self.assertEqual(row[f'power{k}.value1'],str(i//3))
    def test_native_cursor(self):
        import re
        text=Path('Source/items.cpp').read_text(); body=text.split('int8_t ItemCAnimTbl[] = {',1)[1].split('};',1)[0]
        vals=[int(x) for x in re.findall(r'\b\d+\b',body)]
        self.assertEqual(len(vals),245); self.assertEqual(vals[244],7)
        self.assertTrue(Path('assets/two_fronts/event_horizon/inventory.clx').is_file())
if __name__=='__main__':unittest.main()
