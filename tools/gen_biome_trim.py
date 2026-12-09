#!/usr/bin/env python3
"""Generate raise-only factory Biome trims from a QA_LEVEL_MATCH=0 audio_qa `biomes` TSV.

The half-dB table approaches --target without exceeding --max-gain or the
measured --peak-cap headroom. It cannot lower an already hot source, or bound
unmeasured edits, random variations and Journey transitions. Re-measure after
sound changes; qualify the resulting mix separately, including the +6 dB output.
"""
import argparse
import csv
import math
from pathlib import Path
import sys


def trims_from_rows(rows, target, peak_cap, max_gain, count=None):
    if not all(math.isfinite(x) for x in (target, peak_cap, max_gain)):
        raise ValueError("target, peak cap and maximum gain must be finite")
    if not 0 <= max_gain <= 63.5:
        raise ValueError("maximum gain must fit the nonnegative int8 half-dB table (0..63.5 dB)")
    by_id = {}
    for row in rows:
        ident = int(row["id"])
        if ident < 0 or ident in by_id:
            raise ValueError(f"negative or duplicate Biome ID: {ident}")
        lufs, peak = float(row["lufs"]), float(row["tp_db"])
        if not math.isfinite(lufs) or not math.isfinite(peak):
            raise ValueError(f"nonfinite measurement at Biome {ident}")
        by_id[ident] = (lufs, peak)
    expected = len(by_id) if count is None else count
    if expected <= 0 or set(by_id) != set(range(expected)):
        raise ValueError(f"expected exactly Biome IDs 0..{expected - 1}")
    trims = []
    for ident in range(expected):
        lufs, peak = by_id[ident]
        if lufs < -100:  # Silent Blank; do not amplify measurement noise.
            trims.append(0)
            continue
        # Round toward the loudness target, but DOWN at both hard gain bounds.
        # Nearest-half-dB rounding alone can overshoot the measured peak cap by .25 dB.
        headroom = max(0.0, peak_cap - peak)
        steps = min(round(max(0.0, target - lufs) * 2),
                    math.floor(headroom * 2 + 1e-10),
                    math.floor(max_gain * 2 + 1e-10))
        trims.append(int(steps))
    return trims


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("tsv")
    ap.add_argument("out")
    ap.add_argument("--target", type=float, default=-27.0)
    ap.add_argument("--peak-cap", type=float, default=-13.7)
    ap.add_argument("--max-gain", type=float, default=16.0)
    ap.add_argument("--biomes", type=int, help="require the exact current MD_BIOMES count")
    a = ap.parse_args()
    try:
        with open(a.tsv, newline="") as f:
            trim = trims_from_rows(csv.DictReader(f, delimiter="\t"), a.target,
                                   a.peak_cap, a.max_gain, a.biomes)
    except (ValueError, KeyError) as e:
        ap.error(str(e))
    lines = ["/* SPDX-License-Identifier: MIT OR GPL-3.0-only",
             " * Factory loudness trim, half-dB steps, from tools/gen_biome_trim.py (untrimmed measurements).",
             f" * target {a.target} LUFS, measured peak cap {a.peak_cap} dBTP, at most +{a.max_gain} dB, raise only.",
             " * Peak/gain bounds round down; dynamic Journey hybrids and edited sounds need separate qualification.",
             " * Generated: do not edit. */",
             f"static const int8_t biome_trim[{len(trim)}]={{"]
    for i in range(0, len(trim), 24):
        lines.append(" " + ",".join(str(v) for v in trim[i:i+24]) + ("," if i+24 < len(trim) else ""))
    lines.append("};")
    Path(a.out).write_text("\n".join(lines) + "\n")
    nz = [t for t in trim if t]
    print(f"{len(trim)} Biomes, {len(nz)} raised, max +{max(trim)/2:.1f} dB, "
          f"mean of raised +{sum(nz)/max(1,len(nz))/2:.1f} dB", file=sys.stderr)


if __name__ == "__main__":
    main()
