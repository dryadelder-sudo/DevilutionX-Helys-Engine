import csv
from pathlib import Path
import unittest
class HorizonCatalog(unittest.TestCase):
    def read(self,name):
        with Path('assets/txtdata/items',name).open() as f:
            return list(csv.DictReader(f,delimiter='\t'))
    def test_catalog(self):
        tiers=self.read('two_fronts_horizon.tsv'); uniques=self.read('two_fronts_horizon_unique.tsv')
        self.assertEqual(len(tiers),3); self.assertEqual(len(uniques),2)
        self.assertEqual({r['name'] for r in tiers},{'Horizon'})
        self.assertEqual({r['cursorGraphic'] for r in tiers},{'244'})
        self.assertEqual({r['itemType'] for r in tiers},{'Shield'})
        b=[r['uniqueBaseItem'] for r in tiers]; self.assertEqual(len(set(b)),3)
        self.assertEqual([r['uniqueBaseItem'] for r in uniques],[b[2],b[2]])
        self.assertEqual([r['name'] for r in uniques], ['Helys Event Horizon','Helys Guardian Horizon'])
        self.assertTrue(all(None not in row for row in tiers+uniques))
        for i,row in enumerate(uniques):
            for k,p in enumerate(['ARMOR','STATS','BLOCK','ENERGY']):
                self.assertEqual(row[f'power{k}'],'TF_HORIZON_'+p)
                self.assertEqual(row[f'power{k}.value1'],str(i))
    def test_native_cursor(self):
        import re
        text=Path('Source/items.cpp').read_text(); body=text.split('int8_t ItemCAnimTbl[] = {',1)[1].split('};',1)[0]
        vals=[int(x) for x in re.findall(r'\b\d+\b',body)]
        self.assertEqual(len(vals),249); self.assertEqual(vals[244],7)
        self.assertEqual(vals[245:249],[12,17,17,12])
        self.assertTrue(Path('assets/two_fronts/event_horizon/inventory.clx').is_file())
    def test_direction_frames(self):
        import struct
        b=Path('assets/two_fronts/event_horizon/field_directions.clx').read_bytes()
        n=struct.unpack_from('<I',b)[0]; self.assertEqual(n,72)
        offsets=struct.unpack_from('<73I',b,4)
        self.assertEqual(offsets[-1],len(b))
        for d in range(8):
            for state in range(9):
                at=offsets[d*9+state]; h,w,height=struct.unpack_from('<HHH',b,at)
                self.assertEqual(h,6); self.assertEqual(height,42+(144-42)*state//8)
                self.assertGreater(w,0)
                self.assertGreater(offsets[d*9+state+1],at+h)
    def test_direct_color_route(self):
        source=Path('Source/engine/render/first_person_vulkan_probe.cpp').read_text()
        body=source.split('const auto packet = DirectUi.Append',1)[1]
        self.assertLess(body.index('world.uiFirstVertex=world.vertices.size()'),body.index('AppendDirectWeapon(world,q'))
        shader=Path('Source/engine/render/shaders/fp_ui.frag').read_text()
        self.assertIn('unpackUnorm4x8(rgba)',shader)
        self.assertIn('meta.w&64u',shader)
        renderer=Path('Source/engine/render/first_person.cpp').read_text()
        self.assertIn('HorizonViewScale(maxWidth,maxHeight)',renderer)
        self.assertNotIn('std::min(maxWidth/128.,maxHeight/192.)',renderer)
    def test_original_guard_routes(self):
        player=Path('Source/player.h').read_text().split('ClxSprite equipmentRenderSprite() const',1)[1].split('getRenderingOffset',1)[0]
        self.assertIn('player_graphic::Stand',player)
        self.assertNotIn('player_graphic::Attack',player)
        self.assertNotIn('IsTwoFrontsMarine()',player)
        self.assertIn('EmitHorizonGuard',Path('Source/engine/render/scrollrt.cpp').read_text())
        self.assertIn('EmitHorizonGuard',Path('Source/engine/render/first_person.cpp').read_text())
    def test_tier3_only_unique_routing(self):
        src=Path('Source/two_fronts/native_items.hpp').read_text()
        self.assertIn('HorizonUniqueItem = HorizonItemBase + 2',src)
        self.assertIn('HorizonUniqueCount = 2',src)
        self.assertIn('idx != HorizonUniqueItem',src)
        self.assertIn('idx!=two_fronts::HorizonUniqueItem',Path('Source/items.cpp').read_text())
if __name__=='__main__':unittest.main()
