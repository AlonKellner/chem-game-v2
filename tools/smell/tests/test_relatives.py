"""A compound with no row takes its relatives' smell, altered as relatives' smells differ (Stage 639)."""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import relatives  # noqa: E402

WIDTH, K = relatives.HASHED + 96, 6
QUIET, LOUD = 0.05, 0.6  # the directions relatives share, and the ones they differ in


def families(n_fam: int = 60, each: int = 8, seed: int = 0):
    """Planted: families of molecules (a family's own neighbourhoods, a member some changed), a family's smell, a
    member's shifted by what of its structure changed (a law the same in every family) and spread about that:
    little in the first three directions, much in the last three."""
    rng = np.random.default_rng(seed)
    law = rng.normal(size=(96, K)) * 0.25
    sigma = np.array([QUIET] * 3 + [LOUD] * 3)
    f, x, fam = [], [], []
    for a in range(n_fam):
        proto = (rng.random(96) < 0.12) * rng.integers(1, 4, 96)
        centre = 3.0 * rng.normal(size=K)
        for _ in range(each):
            change = (rng.random(96) < 0.04) * rng.integers(-1, 2, 96)
            row = np.zeros(WIDTH, dtype=np.float32)
            row[relatives.HASHED :] = np.maximum(proto + change, 0)
            f.append(row)
            x.append(centre + (row[relatives.HASHED :] - proto) @ law + sigma * rng.normal(size=K))
            fam.append(a)
    return np.array(f), np.array(x), np.array(fam)


def split(f, x, fam, every: int = 5):
    held = np.arange(len(f)) % every == 0
    return (f[~held], x[~held]), (f[held], x[held], [1000 + int(i) for i in np.flatnonzero(held)])


def test_likeness_is_one_for_the_same_surroundings_none_for_none_shared_and_the_same_both_ways():
    a = np.zeros((3, WIDTH), dtype=np.float32)
    a[0, relatives.HASHED : relatives.HASHED + 4] = [2, 1, 0, 3]
    a[1, relatives.HASHED : relatives.HASHED + 4] = [2, 1, 0, 3]
    a[2, relatives.HASHED + 10 : relatives.HASHED + 12] = [1, 1]
    like = relatives.likeness(a)
    assert like[0, 1] == pytest.approx(1.0) and like[0, 2] == pytest.approx(0.0) and np.allclose(like, like.T)
    a[1, relatives.HASHED] = 1  # one of six surroundings fewer: five shared of six
    assert relatives.likeness(a)[0, 1] == pytest.approx(5 / 6)
    a[1, :relatives.HASHED] = 7.0  # the counts by element are not surroundings
    assert relatives.likeness(a)[0, 1] == pytest.approx(5 / 6)


def test_the_dice_are_the_same_everywhere_of_unit_spread_and_another_compound_s_are_others():
    assert relatives.key_of("CCO") == relatives.key_of("CCO") != relatives.key_of("CCN")
    first = relatives.dice(relatives.key_of("CCO"), 4)
    assert np.array_equal(first, relatives.dice(relatives.key_of("CCO"), 4))
    # held to the numbers themselves: what the tables layer must draw too
    assert relatives.key_of("CCO") == 0x1C8339AEBCD0988A
    assert first.tolist() == [-0.6677333116531372, -2.5536720156669617, -1.0757821202278137, -0.014742851257324219]
    many = np.concatenate([relatives.dice(k, 8) for k in range(1, 600)])
    assert abs(many.mean()) < 0.05 and 0.95 < many.std() < 1.05 and np.abs(many).max() < 6.0
    assert not np.array_equal(first, relatives.dice(relatives.key_of("CCN"), 4))


def test_planted_families_are_found_their_law_learned_and_their_spread_by_direction():
    f, x, fam = families()
    (ft, xt), (fh, xh, keys) = split(f, x, fam)
    model = relatives.fit(ft, xt)
    got = relatives.score(model, fh, xh, keys, strength=1.0)
    assert got["nearer"]["a random row"] == pytest.approx(0.5, abs=0.06)  # one that ignores the relatives
    assert got["nearer"]["the relatives"] > 0.9 and got["nearer"]["with the shift"] >= got["nearer"]["the relatives"]
    near = model.spread[-2:].mean(axis=0)  # among near relatives: which directions are shared and which wander
    assert near[:3].max() < 0.5 * near[3:].min()
    assert got["directions"] > 0.8
    assert 0.75 < got["apart"]["ratio_in_full"] < 1.3  # as far from its relative as true relatives are
    assert got["apart"]["ratio_of_a_copy"] < 0.75 * got["apart"]["ratio_in_full"]  # a copy is caught: too near
    assert got["again"] and got["two_differ"]


def test_an_alteration_is_the_compound_s_own_and_keeps_what_relatives_share():
    f, x, fam = families()
    (ft, xt), (fh, xh, keys) = split(f, x, fam)
    model = relatives.fit(ft, xt)
    a = relatives.altered(model, fh[:30], keys[:30])
    b = relatives.altered(model, fh[:30], keys[:30])
    assert np.array_equal(a["x"], b["x"])  # the same every time
    other = relatives.altered(model, fh[:30], [k + 7 for k in keys[:30]])
    moved = np.abs(other["x"] - a["x"]).mean(axis=0)
    assert moved[:3].max() < 0.5 * moved[3:].min()  # another compound of the same relatives: apart where relatives differ
    none = relatives.altered(model, fh[:30], keys[:30], strength=0.0)
    assert np.allclose(none["x"], none["moved"])
    half, full = relatives.altered(model, fh[:30], keys[:30], strength=0.5), relatives.altered(model, fh[:30], keys[:30], strength=1.0)
    assert np.allclose(half["x"] - half["moved"], 0.5 * (full["x"] - full["moved"]))


def test_relatives_a_person_names_are_the_ones_used():
    f, x, fam = families()
    model = relatives.fit(f, x)
    got = relatives.altered(model, f[:1], [5], strength=0.0, shift=False, named=[[40, 41]])
    w = got["like"][0, :2] ** relatives.POWER
    assert got["idx"][0, :2].tolist() == [40, 41] and (got["like"][0, 2:] == 0.0).all()
    assert np.allclose(got["x"][0], (w[0] * x[40] + w[1] * x[41]) / w.sum(), atol=1e-5)


def test_strangers_are_no_relatives_a_floor_is_found():
    """Where the nearest known molecule shares little, its smell says nothing: the floor is over that likeness."""
    rng = np.random.default_rng(1)
    f = np.zeros((400, WIDTH), dtype=np.float32)
    f[:, relatives.HASHED :] = (rng.random((400, 96)) < 0.1) * rng.integers(1, 4, (400, 96))  # no families: every one a stranger
    x = rng.normal(size=(400, K))
    model = relatives.fit(f, x)
    assert model.floor >= 0.3
    got = relatives.altered(model, f[:50] + 0.0, list(range(50)), like=np.where(np.eye(400, dtype=bool)[:50], -1.0, relatives.likeness(f[:50], f)))
    assert not got["is_relative"].any()


def test_on_a_table_s_own_rows_a_held_out_row_is_given_its_family_s_look_and_what_else_a_row_says_with_no_dice():
    """Stage 654: the rule on a table's rows (parameters in 0 to 1): rows held out by fold are nearer their own
    than another's, altered but not a copy; what is no part of the look (the last numbers) follows the relatives
    and is the same for two compounds of the same relatives; the numbers come back through `units`."""
    f, x, fam = families()
    rows = (1.0 / (1.0 + np.exp(-0.5 * x))).astype(np.float32)
    back, by = relatives.units(rows)
    assert np.allclose(relatives.rows_of(back, by), rows, atol=1e-5) and np.allclose(back.std(axis=0), 1.0, atol=1e-3)
    more = np.column_stack([np.repeat(np.random.default_rng(3).normal(size=60), 8), 0.0 * fam + 1.0])  # a family's own number, and one that says nothing
    more[:, 1] += np.random.default_rng(4).normal(size=len(fam))
    keys = list(range(100, 100 + len(f)))
    got, each = relatives.of_rows(f, rows, keys, more=more)
    assert got["rows"] == len(f) and got["folds"] == 5 and got["again"] and got["two_differ"]
    assert got["nearer"]["altered"] > 0.9 > 0.6 > got["nearer"]["a random row"]
    assert 0.2 < got["apart"]["ratio"] < got["apart"]["ratio_in_full"] and got["apart"]["ratio_of_a_copy"] < got["apart"]["ratio"]
    assert got["more"][0]["r"] > 0.9 and got["more"][0]["off"] < 0.5 * got["more"][0]["off_of_the_mean"]  # the family's number is its relatives'
    assert abs(got["more"][1]["r"]) < 0.25  # and nothing is made of one that says nothing
    assert each["given"].shape == rows.shape and (each["given"] > 0).all() and (each["given"] < 1).all()
    assert (fam[each["first"]] == fam).mean() > 0.95 and not (each["first"] == np.arange(len(f))).any()  # a relative of its family, never itself
    assert np.abs(each["given"] - each["plain"]).max() > 1e-3 and np.abs(each["full"] - each["plain"]).mean() > np.abs(each["given"] - each["plain"]).mean()
    other, twin = relatives.of_rows(f, rows, [k + 1 for k in keys], more=more)
    assert np.array_equal(twin["more"], each["more"]) and not np.array_equal(twin["given"], each["given"]) and np.array_equal(twin["plain"], each["plain"])
    quiet, loud = np.array(got["wanders"]["0.75"])[:3].mean(), np.array(got["wanders"]["0.75"])[3:].mean()
    assert loud > 1.5 * quiet  # which of a look's numbers relatives share and which wander
