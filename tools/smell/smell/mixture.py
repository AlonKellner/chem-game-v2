"""A mixture's smell point from the airborne amounts (docs/roadmap/SMELL.md §3, R-SMELL-2).

True to the nose: each compound's strength is set by its concentration over its odour detection threshold (its odour
activity value), a compound with no odour adds nothing, and an irritant shows on a channel of its own.

No public model handles a mixture of unequal concentrations (SMELL.md §2.3), so this rule is an assumption, said as
one. Intensity's growth is fitted (psycho_fit.py: Keller's two dilutions); every other constant is a design value,
which no public set can fit:

- a compound's perceived intensity is a detection probability times a compressive (Hill) growth above threshold;
- the mixture's character is its parts' weighted by intensity to a power above one (the strongest overshadows);
- its pleasantness is its parts' weighted by intensity;
- its intensity is near its strongest part's (a p-norm: intensity adds to less than the sum);
- its irritancy is the same rule on the irritation thresholds.

Pure numpy and no state: what the game later computes in `lab/smell.hpp` is this, term for term.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np


@dataclass(frozen=True)
class Psycho:
    """How an amount over a threshold is perceived: `growth` fitted (psycho_fit.py), the others design values."""

    detect_slope: float = 2.0  # the psychometric function's steepness: half are detected at the threshold itself
    growth: float = 0.3  # the Hill exponent above threshold: Keller 2016's two dilutions, median of 253 molecules
    half: float = 1.0e3  # the odour activity value at half of the greatest intensity
    overshadow: float = 1.5  # the power of intensity a part's character is weighted by: above one
    norm: float = 3.0  # the p of the mixture's intensity: one is a sum, large is the strongest alone


@dataclass(frozen=True)
class SmellPoint:
    character: np.ndarray  # q: the parts' character, weighted; zeros where nothing smells
    pleasantness: float  # h in [-1, 1]; 0 where nothing smells
    intensity: float  # I in [0, 1]
    irritancy: float  # G in [0, 1]
    weights: np.ndarray  # each part's share of the character: sums to one, or all zero


def intensity_of(oav: np.ndarray, psycho: Psycho = Psycho()) -> np.ndarray:
    """A single compound's perceived intensity in [0, 1) at an odour activity value (concentration over threshold).

    Monotone, 0 at 0, and continuous: `oav / (1 + oav)` raised to the slope is the chance it is detected, the Hill
    term its growth once it is.
    """
    oav = np.maximum(np.asarray(oav, dtype=float), 0.0)
    with np.errstate(divide="ignore", invalid="ignore"):
        detect = np.where(oav > 0.0, 1.0 / (1.0 + oav ** (-psycho.detect_slope)), 0.0)
        grown = np.where(oav > 0.0, 1.0 / (1.0 + (psycho.half / oav) ** psycho.growth), 0.0)
    return detect * grown


def _together(parts: np.ndarray, p: float) -> float:
    """Several intensities as one: their p-norm, never past one."""
    if parts.size == 0:
        return 0.0
    return float(min(1.0, np.sum(parts**p) ** (1.0 / p)))


def smell_point(
    concentration: np.ndarray,
    threshold: np.ndarray,
    character: np.ndarray,
    pleasantness: np.ndarray,
    irritation: np.ndarray | None = None,
    psycho: Psycho = Psycho(),
) -> SmellPoint:
    """The smell of a mixture.

    concentration: each airborne compound's amount, in its threshold's unit (ppm by volume).
    threshold: each one's odour detection threshold; `inf` for a compound with no odour.
    character: a row a compound, the smell space's coordinates.
    pleasantness: each one's, in [-1, 1].
    irritation: each one's irritation threshold; `inf` (or None) where it does not irritate.
    """
    c = np.asarray(concentration, dtype=float)
    odt = np.asarray(threshold, dtype=float)
    q = np.atleast_2d(np.asarray(character, dtype=float))
    h = np.asarray(pleasantness, dtype=float)
    n = c.shape[0]
    if not (odt.shape[0] == n and h.shape[0] == n and (n == 0 or q.shape[0] == n)):
        raise ValueError("one row a compound in every argument")
    width = q.shape[1] if n else 0
    if n == 0:
        return SmellPoint(np.zeros(width), 0.0, 0.0, 0.0, np.zeros(0))

    with np.errstate(divide="ignore", invalid="ignore"):
        oav = np.where(np.isfinite(odt) & (odt > 0.0), c / odt, 0.0)
    each = intensity_of(oav, psycho)
    # only what is smelled is summed: a compound with no odour is not a term at all, so it changes no bit
    smelled = each > 0.0
    weights = np.zeros(n)
    if not smelled.any():
        point_q = np.zeros(width)
        point_h = 0.0
    else:
        some = each[smelled]
        share = some**psycho.overshadow
        weights[smelled] = share / share.sum()
        point_q = weights[smelled] @ q[smelled]
        point_h = float(some @ h[smelled] / some.sum())
    each = each[smelled]

    if irritation is None:
        irritancy = 0.0
    else:
        irr = np.asarray(irritation, dtype=float)
        with np.errstate(divide="ignore", invalid="ignore"):
            over = np.where(np.isfinite(irr) & (irr > 0.0), c / irr, 0.0)
        felt = intensity_of(over, psycho)
        irritancy = _together(felt[felt > 0.0], psycho.norm)

    return SmellPoint(point_q, point_h, _together(each, psycho.norm), irritancy, weights)
