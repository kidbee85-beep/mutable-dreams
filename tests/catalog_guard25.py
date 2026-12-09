"""Catch the actual 2.5 generator drift and ensure the exception cannot hide other changes."""
from pathlib import Path
from copy import deepcopy
import sys
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from check_catalog_append import baseline,check,REVOICES

class CatalogGuard(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.old=baseline()
        cls.reviewed=deepcopy(cls.old)
        for i,fix in REVOICES.items():
            cls.reviewed['tones'][i].update(fix)

    def test_published_baseline(self):
        self.assertEqual(check(self.old,self.old)['reviewed_tone_changes'],[])

    def test_exact_reviewed_revoices(self):
        result=check(self.old,self.reviewed)
        self.assertEqual(result['reviewed_tone_changes'],[204,205,206,207])
        self.assertEqual(result['preserved_biomes'],300)

    def test_actual_pool_drift_example_rejected(self):
        value=deepcopy(self.reviewed)
        # Actual 69a/15a regression: Pollen Cathedral's Satin changed from313 to222.
        track=value['biomes'][109]['tracks'][5]
        track.update(tone=860,harm=80,decay=760,attack=450,shape=520,cutoff=800,breathe=120)
        value['biomes'][109]['tones'][5]=222
        with self.assertRaisesRegex(ValueError,'old Biomes changed'):
            check(self.old,value)

    def test_reviewed_tone_has_no_blanket_exception(self):
        value=deepcopy(self.reviewed);value['tones'][204]['resonance']+=1
        with self.assertRaisesRegex(ValueError,'unreviewed Tone'):
            check(self.old,value)

    def test_other_tone_identity_stays(self):
        value=deepcopy(self.reviewed);value['tones'][200]['name']='Changed'
        with self.assertRaisesRegex(ValueError,'unreviewed Tone'):
            check(self.old,value)

    def test_family_and_wheel_stay(self):
        value=deepcopy(self.reviewed);value['families'][0]='Changed'
        with self.assertRaisesRegex(ValueError,'families'):
            check(self.old,value)
        value=deepcopy(self.reviewed);value['browse_order'][0:2]=reversed(value['browse_order'][0:2])
        with self.assertRaisesRegex(ValueError,'wheel order'):
            check(self.old,value)

    def test_appended_biome_is_allowed(self):
        value=deepcopy(self.reviewed);b=deepcopy(value['biomes'][64]);b.update(id=300,name='New test Biome');value['biomes'].append(b);value['browse_order'].append(300)
        self.assertEqual(check(self.old,value)['appended_biomes'],1)

    def test_frozen_25_night_world_cannot_drift(self):
        frozen=baseline(Path(__file__).resolve().parents[1]/'presets/catalog.json')
        value=deepcopy(frozen);value['biomes'][305]['rule_fx'][1]-=1
        with self.assertRaisesRegex(ValueError,'old Biomes changed'):
            check(frozen,value)

    def test_frozen_25_revoice_cannot_revert(self):
        frozen=baseline(Path(__file__).resolve().parents[1]/'presets/catalog.json')
        value=deepcopy(frozen);value['tones'][204]=deepcopy(self.old['tones'][204])
        with self.assertRaisesRegex(ValueError,'unreviewed Tone'):
            check(frozen,value)

if __name__=='__main__':unittest.main()
