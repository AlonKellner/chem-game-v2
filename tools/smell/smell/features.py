"""The student's features (docs/roadmap/SMELL.md §4): what a small model the game runs itself reads of a molecule.

Everything here is counted from a `Graph` alone (elements, charges, hydrogens, bonds), by integer arithmetic, so the
tables layer can count the same from a `chemdata::Molecule`, the same on every platform:

- **counts**: atoms by element, hydrogens, bonds, rings, charges, pieces, mass;
- **neighbourhoods**: each atom's surroundings out to a radius, hashed (as a circular fingerprint is) and counted
  into buckets.

Two spellings of one molecule give the same features: no feature reads a bond's order directly, only whether an atom
has a multiple (or aromatic) bond at all, so benzene written with alternating bonds or as an aromatic ring is one.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from .graph import Graph, components, ring_bonds

# the elements counted by name; any other is "other" (a metal, a noble gas)
ELEMENTS = ["C", "N", "O", "S", "P", "F", "Cl", "Br", "I", "B", "Si", "Se"]
# standard atomic masses, g/mol (IUPAC 2021 abridged), for a molecule's mass as a feature
MASS = {
    "H": 1.008, "C": 12.011, "N": 14.007, "O": 15.999, "S": 32.06, "P": 30.974, "F": 18.998, "Cl": 35.45,
    "Br": 79.904, "I": 126.90, "B": 10.81, "Si": 28.085, "Se": 78.971,
}  # fmt: skip
OTHER_MASS = 60.0  # an element not named: a round weight, the feature only says it is heavy

COUNTS = (
    [f"n_{e}" for e in ELEMENTS]
    + ["n_other", "n_H", "heavy", "bonds", "rings", "ring_atoms", "unsaturated", "triple", "plus", "minus", "pieces"]
    + ["donor_H", "mass", "log_heavy"]
)


@dataclass(frozen=True)
class Shape:
    """How wide the features are: the hashed part's radius and buckets."""

    radius: int = 2
    buckets: int = 256

    @property
    def width(self) -> int:
        return len(COUNTS) + (self.radius + 1) * self.buckets

    def names(self) -> list[str]:
        return COUNTS + [f"r{r}_{b}" for r in range(self.radius + 1) for b in range(self.buckets)]


_MASK = (1 << 64) - 1
_FNV_OFFSET = 14695981039346656037
_FNV_PRIME = 1099511628211


def fnv(values: list[int]) -> int:
    """FNV-1a, 64 bits, over each value's eight bytes, low byte first: the same in any language."""
    h = _FNV_OFFSET
    for v in values:
        v &= _MASK
        for _ in range(8):
            h = ((h ^ (v & 0xFF)) * _FNV_PRIME) & _MASK
            v >>= 8
    return h


def atom_marks(g: Graph) -> tuple[list[int], list[int], list[int]]:
    """Each atom's heavy neighbours, whether it is in a ring, and its unsaturation (0, 1 double or aromatic, 2 triple)."""
    degree = [0] * len(g)
    in_ring = [0] * len(g)
    unsat = [0] * len(g)
    for (a, b, order), ringed in zip(g.bonds, ring_bonds(g)):
        degree[a] += 1
        degree[b] += 1
        if ringed:
            in_ring[a] = in_ring[b] = 1
        level = 2 if order == 3 else (1 if order in (0, 2) else 0)
        unsat[a] = max(unsat[a], level)
        unsat[b] = max(unsat[b], level)
    return degree, in_ring, unsat


def neighbourhoods(g: Graph, radius: int) -> list[list[int]]:
    """Each atom's identifier at each radius: at 0 what it is, further out what it is and what is around it."""
    degree, in_ring, unsat = atom_marks(g)
    ids = [
        fnv([0, g.number[a], degree[a], g.hydrogens[a], g.charge[a] + 8, in_ring[a], unsat[a]]) for a in range(len(g))
    ]
    out = [ids]
    nb = g.neighbours()
    for r in range(1, radius + 1):
        ids = [fnv([r, ids[a]] + sorted(ids[b] for b in nb[a])) for a in range(len(g))]
        out.append(ids)
    return out


def features_of(g: Graph, shape: Shape = Shape()) -> np.ndarray:
    x = np.zeros(shape.width, dtype=np.float32)
    degree, in_ring, unsat = atom_marks(g)
    at = {name: i for i, name in enumerate(COUNTS)}
    mass = 0.0
    for a in range(len(g)):
        s = g.symbol[a]
        x[at[f"n_{s}"] if s in ELEMENTS else at["n_other"]] += 1
        x[at["n_H"]] += g.hydrogens[a]
        mass += MASS.get(s, OTHER_MASS) + MASS["H"] * g.hydrogens[a]
        if g.charge[a] > 0:
            x[at["plus"]] += g.charge[a]
        elif g.charge[a] < 0:
            x[at["minus"]] -= g.charge[a]
        if s in ("N", "O", "S"):
            x[at["donor_H"]] += g.hydrogens[a]
    pieces = components(g)
    x[at["heavy"]] = len(g)
    x[at["bonds"]] = len(g.bonds)
    x[at["rings"]] = len(g.bonds) - len(g) + pieces  # the cyclomatic number: independent rings
    x[at["ring_atoms"]] = sum(in_ring)
    x[at["unsaturated"]] = sum(1 for u in unsat if u >= 1)
    x[at["triple"]] = sum(1 for u in unsat if u == 2)
    x[at["pieces"]] = pieces
    x[at["mass"]] = mass / 100.0
    x[at["log_heavy"]] = np.log1p(len(g))
    base = len(COUNTS)
    for r, ids in enumerate(neighbourhoods(g, shape.radius)):
        for i in ids:
            x[base + r * shape.buckets + i % shape.buckets] += 1
    return x
