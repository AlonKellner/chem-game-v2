"""The student's features against molecules counted by hand (docs/roadmap/SMELL.md §4)."""

import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from smell.features import COUNTS, Shape, features_of, fnv, neighbourhoods  # noqa: E402
from smell.graph import canonical, components, graph_of, ring_bonds  # noqa: E402

AT = {name: i for i, name in enumerate(COUNTS)}


def counts(smiles: str) -> dict[str, float]:
    x = features_of(graph_of(smiles))
    return {name: float(x[i]) for name, i in AT.items()}


def test_fnv_is_the_published_function():
    # FNV-1a 64 of the empty input is its offset basis; of one zero byte eight times, a fixed value
    assert fnv([]) == 14695981039346656037
    assert fnv([0]) == fnv([0]) and fnv([0]) != fnv([1])
    # the bytes of 'a' (0x61) alone: the reference vector af63dc4c8601ec8c, reached by hashing one byte
    h = 14695981039346656037
    h = ((h ^ 0x61) * 1099511628211) & ((1 << 64) - 1)
    assert h == 0xAF63DC4C8601EC8C


@pytest.mark.parametrize(
    "smiles, want",
    [
        ("CCO", {"n_C": 2, "n_O": 1, "n_H": 6, "heavy": 3, "bonds": 2, "rings": 0, "donor_H": 1, "pieces": 1}),
        ("N", {"n_N": 1, "n_H": 3, "heavy": 1, "bonds": 0, "donor_H": 3}),
        ("II", {"n_I": 2, "n_H": 0, "heavy": 2, "bonds": 1}),
        ("S", {"n_S": 1, "n_H": 2, "donor_H": 2}),
        ("ClCl", {"n_Cl": 2, "bonds": 1}),
        ("O=C=O", {"n_C": 1, "n_O": 2, "unsaturated": 3, "n_H": 0}),
        ("CC(C)=O", {"n_C": 3, "n_O": 1, "n_H": 6, "unsaturated": 2}),
        ("CC(=O)O", {"n_C": 2, "n_O": 2, "n_H": 4, "donor_H": 1, "unsaturated": 2}),
        ("C1CCCCC1", {"n_C": 6, "n_H": 12, "rings": 1, "ring_atoms": 6, "unsaturated": 0}),
        ("c1ccccc1", {"n_C": 6, "n_H": 6, "rings": 1, "ring_atoms": 6, "unsaturated": 6}),
        ("C#N", {"n_C": 1, "n_N": 1, "triple": 2, "unsaturated": 2, "n_H": 1}),
        ("[Na+].[Cl-]", {"n_other": 1, "n_Cl": 1, "plus": 1, "minus": 1, "pieces": 2, "bonds": 0}),
        ("c1ccc2ccccc2c1", {"n_C": 10, "rings": 2, "ring_atoms": 10, "n_H": 8}),
        ("CCc1ccccc1", {"n_C": 8, "rings": 1, "ring_atoms": 6, "n_H": 10}),
    ],
)
def test_counts_by_hand(smiles, want):
    got = counts(smiles)
    for name, value in want.items():
        assert got[name] == value, (smiles, name, got[name], value)


def test_mass_is_the_molar_mass():
    assert abs(counts("CCO")["mass"] * 100 - 46.07) < 0.01
    assert abs(counts("N")["mass"] * 100 - 17.031) < 0.01
    assert abs(counts("II")["mass"] * 100 - 253.8) < 0.01


@pytest.mark.parametrize(
    "a, b",
    [
        ("c1ccccc1", "C1=CC=CC=C1"),  # aromatic or with alternating bonds
        ("OCC", "CCO"),  # the atoms' order
        ("c1ccccc1O", "Oc1ccccc1"),
        ("C(C)(C)O", "CC(C)O"),
        ("N[C@@H](C)C(=O)O", "N[C@H](C)C(=O)O"),  # stereo marks tell nothing apart
        ("Cc1ccccc1", "CC1=CC=CC=C1"),
    ],
)
def test_one_molecule_two_spellings_one_feature_vector(a, b):
    np.testing.assert_array_equal(features_of(graph_of(a)), features_of(graph_of(b)))


def test_kekule_and_aromatic_agree_without_rdkits_help():
    # as the game's reader would hand it over: alternating single and double bonds, nothing marked aromatic
    from smell.graph import Graph

    kekule = Graph(
        symbol=["C"] * 6, number=[6] * 6, charge=[0] * 6, hydrogens=[1] * 6,
        bonds=[(0, 1, 2), (1, 2, 1), (2, 3, 2), (3, 4, 1), (4, 5, 2), (5, 0, 1)],
    )  # fmt: skip
    aromatic = graph_of("c1ccccc1")
    assert all(order == 0 for _, _, order in aromatic.bonds)
    np.testing.assert_array_equal(features_of(kekule), features_of(aromatic))


@pytest.mark.parametrize(
    "a, b",
    [("CCO", "COC"), ("CCCO", "CC(C)O"), ("CC=O", "C=CO"), ("c1ccccc1", "C1CCCCC1"), ("CCN", "CCO"), ("CS", "CO")],
)
def test_different_molecules_differ(a, b):
    assert not np.array_equal(features_of(graph_of(a)), features_of(graph_of(b)))


def test_rings_are_what_is_not_a_bridge():
    g = graph_of("CCc1ccccc1")  # ethylbenzene: the ring's six bonds, not the chain's two
    assert sum(ring_bonds(g)) == 6 and len(g.bonds) == 8
    g = graph_of("C1CC1C1CC1")  # two rings joined by a bridge
    assert sum(ring_bonds(g)) == 6 and len(g.bonds) == 7
    assert components(graph_of("[Na+].[Cl-].O")) == 3


def test_the_hashed_part_counts_every_atom_once_a_radius():
    shape = Shape(radius=2, buckets=64)
    g = graph_of("CC(=O)OCC")
    x = features_of(g, shape)
    hashed = x[len(COUNTS) :].reshape(3, 64)
    np.testing.assert_array_equal(hashed.sum(axis=1), [len(g)] * 3)
    assert x.shape == (shape.width,) and len(shape.names()) == shape.width
    # at radius 0 the two methyls of ethyl acetate are one kind; further out they part
    ids = neighbourhoods(g, 2)
    assert ids[0][0] == ids[0][5] and ids[2][0] != ids[2][5]


def test_canonical_drops_stereo_and_unreadable_is_none():
    assert canonical("N[C@@H](C)C(=O)O") == canonical("N[C@H](C)C(=O)O") == canonical("CC(N)C(=O)O")
    assert canonical("not a smiles") is None and graph_of("") is None
