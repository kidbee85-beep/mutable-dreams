"""Regression: quantization must respect actual peak headroom and the ID binding."""
from pathlib import Path
import sys
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from gen_biome_trim import trims_from_rows


def row(ident, lufs=-40, peak=-20):
    return {"id": str(ident), "lufs": str(lufs), "tp_db": str(peak)}


class TrimGenerator(unittest.TestCase):
    def test_rounding_at_peak_bound(self):
        # Old nearest rounding: .26 dB headroom became +.5 dB, exceeding the cap.
        self.assertEqual(trims_from_rows([row(0, peak=-14.71)], -27, -14.45, 16), [0])
        self.assertEqual(trims_from_rows([row(0, peak=-14.95)], -27, -14.45, 16), [1])

    def test_dense_peak_and_gain_bounds(self):
        for headroom in range(3201):
            h = headroom / 100
            peak = -14.45 - h
            result = trims_from_rows([row(0, -60, peak)], -27, -14.45, 15.26)[0] * .5
            self.assertLessEqual(result, h + 1e-9)
            self.assertLessEqual(result, 15.26)
            self.assertGreaterEqual(result, 0)

    def test_silence_hot_sources_and_target(self):
        data = [row(0, -200, -200), row(1, -40, -10), row(2, -26, -20), row(3, -28.26, -30)]
        self.assertEqual(trims_from_rows(data, -27, -14.45, 16), [0, 0, 0, 3])

    def test_order_does_not_change_id_binding(self):
        self.assertEqual(trims_from_rows([row(1, -28, -30), row(0, -27, -30)], -27, -14, 16), [0, 2])

    def test_bad_inventory_rejected(self):
        for data, count in [([], None), ([row(1)], None), ([row(0), row(0)], None),
                            ([row(-1)], None), ([row(0)], 2), ([row(0)], 0)]:
            with self.assertRaises(ValueError):
                trims_from_rows(data, -27, -14, 16, count)

    def test_nonfinite_or_overflow_rejected(self):
        for value in (float("nan"), float("inf"), -float("inf")):
            for data in ([row(0, value)], [row(0, peak=value)]):
                with self.assertRaises(ValueError):
                    trims_from_rows(data, -27, -14, 16)
            with self.assertRaises(ValueError):
                trims_from_rows([row(0)], value, -14, 16)
        for maximum in (-1, 64, float("nan")):
            with self.assertRaises(ValueError):
                trims_from_rows([row(0)], -27, -14, maximum)


if __name__ == "__main__":
    unittest.main()
