"""The mixture rule's invariants (docs/roadmap/SMELL.md §3, R-SMELL-2): what holds whatever its constants are."""

import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from smell.mixture import Psycho, intensity_of, smell_point  # noqa: E402

INF = float("inf")


def world(seed: int, n: int = 5, width: int = 4):
    rng = np.random.default_rng(seed)
    c = 10.0 ** rng.uniform(-3, 4, n)
    odt = 10.0 ** rng.uniform(-4, 2, n)
    q = rng.normal(size=(n, width))
    h = rng.uniform(-1, 1, n)
    irr = 10.0 ** rng.uniform(0, 4, n)
    return c, odt, q, h, irr


def test_nothing_airborne_has_no_smell():
    p = smell_point(np.zeros(0), np.zeros(0), np.zeros((0, 3)), np.zeros(0))
    assert p.intensity == 0.0 and p.irritancy == 0.0 and p.pleasantness == 0.0
    c, odt, q, h, irr = world(1)
    p = smell_point(np.zeros_like(c), odt, q, h, irr)
    assert p.intensity == 0.0 and p.irritancy == 0.0 and not p.character.any()


@pytest.mark.parametrize("seed", range(20))
def test_an_odourless_gas_changes_nothing(seed):
    c, odt, q, h, irr = world(seed)
    base = smell_point(c, odt, q, h, irr)
    # nitrogen at any amount: no threshold, no irritation
    more = smell_point(
        np.append(c, 7.8e5), np.append(odt, INF), np.vstack([q, np.full(q.shape[1], 9.0)]), np.append(h, -1.0), np.append(irr, INF)
    )
    assert more.intensity == base.intensity and more.irritancy == base.irritancy
    assert more.pleasantness == base.pleasantness
    np.testing.assert_array_equal(more.character, base.character)
    assert more.weights[-1] == 0.0


def test_a_single_compounds_intensity_rises_with_its_amount():
    oav = 10.0 ** np.linspace(-6, 9, 400)
    i = intensity_of(oav)
    assert np.all(np.diff(i) > 0.0) and i[0] < 1e-9 and 0.95 < i[-1] < 1.0
    # at its threshold a compound is faint, far below it nothing, far above it strong
    assert intensity_of(np.array([1.0]))[0] < 0.1
    assert intensity_of(np.array([0.1]))[0] < 1e-3
    assert intensity_of(np.array([1e5]))[0] > 0.75


@pytest.mark.parametrize("seed", range(20))
def test_more_of_anything_never_smells_weaker(seed):
    c, odt, q, h, irr = world(seed)
    base = smell_point(c, odt, q, h, irr)
    for k in range(c.size):
        up = c.copy()
        up[k] *= 1.5
        p = smell_point(up, odt, q, h, irr)
        assert p.intensity >= base.intensity - 1e-12
        assert p.irritancy >= base.irritancy - 1e-12


@pytest.mark.parametrize("seed", range(20))
def test_a_mixture_lies_between_its_parts(seed):
    c, odt, q, h, irr = world(seed)
    p = smell_point(c, odt, q, h, irr)
    assert h.min() - 1e-12 <= p.pleasantness <= h.max() + 1e-12
    assert abs(p.weights.sum() - 1.0) < 1e-12 and np.all(p.weights >= 0.0)
    # the character is a weighted mean of its parts': inside their box
    assert np.all(p.character >= q.min(axis=0) - 1e-12) and np.all(p.character <= q.max(axis=0) + 1e-12)
    # and the mixture is never weaker than its strongest part, never stronger than their sum
    each = intensity_of(c / odt)
    assert each.max() - 1e-12 <= p.intensity <= min(1.0, each.sum()) + 1e-12


def test_two_equal_parts_meet_half_way():
    q = np.array([[1.0, 0.0], [0.0, 1.0]])
    p = smell_point(np.array([10.0, 10.0]), np.array([0.1, 0.1]), q, np.array([-0.5, 0.5]))
    np.testing.assert_allclose(p.character, [0.5, 0.5])
    assert abs(p.pleasantness) < 1e-12


def test_the_stronger_part_overshadows():
    q = np.array([[1.0, 0.0], [0.0, 1.0]])
    odt = np.array([0.1, 0.1])
    p = smell_point(np.array([1000.0, 10.0]), odt, q, np.zeros(2))
    each = intensity_of(np.array([1000.0, 10.0]) / odt)
    assert p.weights[0] > each[0] / each.sum()  # more than its plain share
    flat = smell_point(np.array([1000.0, 10.0]), odt, q, np.zeros(2), psycho=Psycho(overshadow=1.0))
    assert abs(flat.weights[0] - each[0] / each.sum()) < 1e-12


@pytest.mark.parametrize("seed", range(10))
def test_a_small_change_of_amount_is_a_small_change_of_smell(seed):
    c, odt, q, h, irr = world(seed)
    a = smell_point(c, odt, q, h, irr)
    b = smell_point(c * 1.001, odt, q, h, irr)
    assert abs(a.intensity - b.intensity) < 1e-3
    assert np.abs(a.character - b.character).max() < 1e-2
    assert abs(a.pleasantness - b.pleasantness) < 1e-2


def test_the_order_of_compounds_does_not_matter():
    c, odt, q, h, irr = world(3)
    a = smell_point(c, odt, q, h, irr)
    k = np.array([4, 2, 0, 1, 3])
    b = smell_point(c[k], odt[k], q[k], h[k], irr[k])
    np.testing.assert_allclose(a.character, b.character, atol=1e-12)
    assert abs(a.intensity - b.intensity) < 1e-12 and abs(a.pleasantness - b.pleasantness) < 1e-12
