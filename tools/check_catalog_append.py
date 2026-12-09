#!/usr/bin/env python3
"""Guard the published 2.4 catalog while allowing the four reviewed 2.5 Hearth revoices.

Uses the immutable public 2.4 commit by default; --baseline supplies its catalog
for a source export without Git history. Old Biomes and family/wheel order stay
exact. Updating a Tone must not reshuffle model pools in historical generators.
"""
import argparse
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASE = 'ad083fd5ea5907646b953834255b4c72c27fee3e'
# Final2.5 recipes frozen by Claude in70cc7a4, after all historical colour passes.
REVOICES = {
    204: dict(model=11, tone=700, harm=640, shape=420, attack=140, decay=820, cutoff=540, resonance=30, filter=2, breathe=160),
    205: dict(model=10, tone=480, harm=420, shape=560, attack=380, decay=900, cutoff=600, resonance=0, filter=2, breathe=240),
    206: dict(model=18, tone=340, harm=480, shape=500, attack=520, decay=930, cutoff=620, resonance=0, filter=2, breathe=220),
    207: dict(model=7, tone=360, harm=520, shape=430, attack=650, decay=940, cutoff=640, resonance=0, filter=2, breathe=260),
}


def baseline(path=None):
    if path:
        return json.loads(Path(path).read_text())
    try:
        return json.loads(subprocess.check_output(['git', 'show', BASE + ':presets/catalog.json'], cwd=ROOT, stderr=subprocess.PIPE))
    except subprocess.CalledProcessError as e:
        raise ValueError('Public 2.4 Git object unavailable; supply --baseline PATH/to/v2.4/catalog.json') from e


def check(old, new):
    changed = []
    for key in ('tones', 'biomes'):
        if len(new[key]) < len(old[key]):
            raise ValueError(f'{key}: published entries removed')
        if [x['id'] for x in new[key]] != list(range(len(new[key]))):
            raise ValueError(f'{key}: IDs must stay contiguous and ordered')
    for i, original in enumerate(old['tones']):
        actual = new['tones'][i]
        if actual == original:
            continue
        if i not in REVOICES or actual != dict(original, **REVOICES[i]):
            raise ValueError(f'unreviewed Tone change: {i} {original["name"]}')
        changed.append(i)
    altered = [b['id'] for b in old['biomes'] if new['biomes'][b['id']] != b]
    if altered:
        raise ValueError(f'{len(altered)} old Biomes changed: {altered}; historical model pools must remain stable')
    for key in ('families', 'family_short', 'tone_fields'):
        if new[key][:len(old[key])] != old[key]:
            raise ValueError(f'{key}: published meanings moved')
    if [i for i in new['browse_order'] if i < len(old['biomes'])] != old['browse_order']:
        raise ValueError('the published Biome wheel order changed')
    if sorted(new['browse_order']) != list(range(len(new['biomes']))):
        raise ValueError('the wheel misses or repeats a Biome')
    for key in ('tones', 'biomes'):
        old_names = {x['name'] for x in old[key]}
        added = [x['name'] for x in new[key][len(old[key]):]]
        if len(set(added)) != len(added) or set(added) & old_names:
            raise ValueError(f'{key}: an appended name is not new')
    return dict(preserved_biomes=len(old['biomes']), reviewed_tone_changes=changed,
                appended_tones=len(new['tones'])-len(old['tones']), appended_biomes=len(new['biomes'])-len(old['biomes']))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--baseline', type=Path)
    ap.add_argument('--catalog', type=Path, default=ROOT/'presets/catalog.json')
    ap.add_argument('--frozen-baseline', type=Path, help='Also preserve every Tone and Biome in an already reviewed 2.5 catalog')
    a = ap.parse_args()
    try:
        catalog = json.loads(a.catalog.read_text())
        result = check(baseline(a.baseline), catalog)
        if a.frozen_baseline:
            frozen = baseline(a.frozen_baseline)
            extra = check(frozen, catalog)
            if extra['reviewed_tone_changes']:
                raise ValueError('the frozen catalog permits no further Tone changes')
            result['frozen_baseline'] = extra
    except (ValueError, KeyError) as e:
        ap.error(str(e))
    print('PASS published Biomes/families/wheel preserved; only exact reviewed Tone changes: ' + json.dumps(result))


if __name__ == '__main__':
    main()
