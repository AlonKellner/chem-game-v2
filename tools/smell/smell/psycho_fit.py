"""What of the mixture rule's constants the rows can fit (docs/roadmap/SMELL.md §3).

Keller & Vosshall 2016 had 55 people rate each of 476 molecules at two dilutions in paraffin oil, a hundredfold
apart. Over a dilute solution the vapour's concentration follows the liquid's (Henry's law), so the step in the air
is the same hundredfold, whatever each molecule's own vapour pressure. With a Hill growth,
`I / (1 - I) = (c / c_half)^n`, the two ratings give the exponent with no threshold needed:

    n = (logit I_high - logit I_low) / (ln 10 * log10(c_high / c_low))

`growth()` is its median over the molecules whose two ratings both lie in the middle of the scale (where neither
the floor, people rating a blank above nothing, nor the ceiling bends it).

What the rows cannot fit stays a design value: where on the odour-activity scale half intensity lies (no vapour
concentration is given), the detection curve's steepness (a share of "I smell something" answers has a guessing
floor of a fifth and more), and the mixture's overshadowing and norm (no public mixture set has unequal intensities,
SMELL.md §2.3).
"""

from __future__ import annotations

import numpy as np

from . import datasets


def _logit(p):
    p = np.clip(p, 1e-3, 1.0 - 1e-3)
    return np.log(p / (1.0 - p))


def growth(lo: float = 0.15, hi: float = 0.85) -> dict:
    k = datasets.keller()
    step = np.log10(k["dilution_high"].astype(float)) - np.log10(k["dilution_low"].astype(float))
    high, low = k["intensity_high"] / 100.0, k["intensity_low"] / 100.0
    n = (_logit(high) - _logit(low)) / (np.log(10.0) * step)
    mid = (step > 0) & (low > lo) & (high < hi) & (high > low)
    return {
        "growth": float(n[mid].median()),
        "quartiles": [float(n[mid].quantile(0.25)), float(n[mid].quantile(0.75))],
        "molecules": int(mid.sum()),
        "all_molecules": float(n[step > 0].median()),
    }
