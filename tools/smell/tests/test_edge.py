"""The edge's two softnesses, the finder's pins and its L1 term, the knobs' panel (Stage 659)."""

import sys
from pathlib import Path

import numpy as np
import pytest
import torch

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import learned, procedural, review, shader  # noqa: E402


class Critic:
    size, enc = 32, None

    def __call__(self, img):
        z = torch.nn.functional.avg_pool2d(img, 4).flatten(1)
        return torch.nn.functional.normalize(z - z.mean(dim=1, keepdim=True), dim=1)


def _knobs(**change):
    base = {"scale": 0.5, "teeth": 0.5, "direction": 0.15, "curl": 0.0, "wiggle": 0.0, "point": 0.33, "breakup": 0.0, "rough": 0.0, "cover": 0.5} | change
    return [base[n] for n in procedural.KNOBS["bands"]]


def _widths(q, size: int = 320):
    """An edge's widths in pixels where the mask is at its middle (a smoothstep's slope there is 1.5 over its width)."""
    m = procedural.bands(torch.tensor([q], dtype=torch.float32), size)[0]
    gy, gx = torch.gradient(m)
    at = (m > 0.47) & (m < 0.53)
    return (1.5 / torch.sqrt(gx * gx + gy * gy)[at].clamp_min(1e-4)).numpy()


def test_no_softness_is_the_pixel_and_each_softness_widens_the_edge_by_its_own():
    """Both at nothing: the edge a pixel wide, to the bit. Each alone widens it, the two together more: neither is
    behind the other (the user, 2026-12-21: "each always has an effect, and one is not gated behind the other")."""
    q = torch.tensor(np.random.default_rng(0).uniform(0.1, 0.9, (5, 9)), dtype=torch.float32)
    pixel = procedural.bands(q, 128, sharp=True)

    def drawn(before, after):
        return procedural.bands(torch.cat([q, torch.full((5, 1), before), torch.full((5, 1), after)], dim=1), 128)

    assert torch.equal(drawn(0.0, 0.0), pixel)
    assert torch.equal(procedural.bands(torch.cat([q, torch.zeros(5, 1)], dim=1), 128), pixel)  # ten numbers: the first softness alone
    one, other, both = (float((drawn(b, a) - pixel).abs().mean()) for b, a in ((0.4, 0.0), (0.0, 0.4), (0.4, 0.4)))
    assert one > 0.005 and other > 0.005 and both > max(one, other)
    for row in ((0.2, 0.0), (0.0, 0.2), (0.03, 0.03)):  # and each is told which way to go wherever the other is, at a finding's start too
        x = torch.tensor([row], dtype=torch.float32).expand(5, 2).clone().requires_grad_(True)
        img = procedural.bands(torch.cat([q, x], dim=1), 128)
        (img * torch.linspace(0, 1, 128)[None, None, :]).sum().backward()
        assert (x.grad.abs().sum(dim=0) > 0).all(), row


def test_a_softness_set_before_the_morph_varies_in_a_picture_and_one_laid_on_after_does_not():
    """A swirl stretches and presses the bands: the softness set before it is then wider and narrower with them,
    the one laid on after it as wide everywhere ("after the morph the edge width is variable in a single image")."""
    for change in ({"curl": 0.6}, {"rough": 0.6}):
        before = _widths(_knobs(**change) + [0.45, 0.0])
        after = _widths(_knobs(**change) + [0.0, 0.45])
        assert np.quantile(before, 0.9) / np.quantile(before, 0.1) > 2.0, change
        assert np.quantile(after, 0.9) / np.quantile(after, 0.1) < 1.15, change
    plain = [_widths(_knobs() + s) for s in ([0.45, 0.0], [0.0, 0.45])]  # on a band nothing has bent the two are the same width
    assert abs(np.median(plain[0]) / np.median(plain[1]) - 1.0) < 0.05


def test_the_shader_draws_the_softnesses():
    """`viz/bands.glsl` with `u_soft` and `u_after` against `procedural.glyph` of eleven numbers. Not to a byte: the
    two take a field's slope by other differences, and a soft edge is many pixels of it."""
    pytest.importorskip("moderngl")
    try:
        d = shader.Drawn((128, 128))
    except Exception as e:
        pytest.skip(f"no GL context: {e}")
    rng = np.random.default_rng(1)
    cols = np.array([[0.1, 0.1, 0.1], [0.9, 0.9, 0.9]], np.float32)
    for before, after in ((0.4, 0.0), (0.0, 0.4), (0.3, 0.3)) * 4:
        k = rng.uniform(0.1, 0.55, 9).astype(np.float32)  # calm looks: a busy one's thinnest bands are faded by the slope, which the two take otherwise
        got = d.frame(k, cols, u_sharp=1, u_soft=float(procedural.soft_of(before)), u_after=float(procedural.soft_of(after)))[..., :3].astype(np.float32)
        want = procedural.glyph(np.concatenate([k, [before, after]]).astype(np.float32)[None], cols[None], size=128)[0].astype(np.float32)
        assert np.abs(got - want).mean() < 10.0, (before, after)  # of 255 (measured: 2.8, 6.2 and 4.9 at worst)
        assert (np.abs(got - want).max(axis=-1) > 48).mean() < 0.04, (before, after)


def test_a_finding_keeps_its_pins_and_pays_only_for_a_forms_numbers_that_have_a_nothing():
    """A look that learns its edge has sixteen numbers; a pinned one is the same for every row; the L1 term is paid
    by the form's numbers that have a nothing and by no colour (the user: "only on shape knobs"), and brings them
    nearer it."""
    drawn = learned.look(kind="bands", fixed={"direction": 0.15}, edge="two")
    names = learned.numbers_of(drawn)
    assert drawn.P == 16 and names[-2:] == ["soft before", "soft after"] and drawn.side == 224
    assert set(learned.NOTHING) <= set(names) and not any("colour" in n or "lightness" in n for n in learned.NOTHING)
    assert learned.look(kind="bands", fixed={"direction": 0.15}, edge="two", side=64).side == 64
    drawn = learned.look(kind="bands", fixed={"direction": 0.15}, edge="two", side=64)
    rng = np.random.default_rng(0)
    q = (rng.normal(size=(8, 3)) @ rng.normal(size=(3, 64)) + 0.2 * rng.normal(size=(8, 64))).astype(np.float32)
    qs = q - q.mean(axis=0)
    qs /= np.linalg.norm(qs, axis=1, keepdims=True)
    t = np.ones((8, 192), dtype=np.float32) / np.sqrt(192)
    pin = {names.index("curl"): 0.0, names.index("front lightness"): 0.8}
    args = dict(steps=30, tell=2.0, table=32)
    free = learned.found_together(drawn, [Critic()], [t], qs, np.random.default_rng(1), **args)
    assert free.shape == (8, 16) and (free[:, 14:] < 0.5).all()  # the softnesses begin at the pixel
    held = learned.found_together(drawn, [Critic()], [t], qs, np.random.default_rng(1), pin=pin, **args)
    assert np.allclose(held[:, names.index("curl")], 0.0) and np.allclose(held[:, names.index("front lightness")], 0.8)
    paid = learned.found_together(drawn, [Critic()], [t], qs, np.random.default_rng(1), l1=30.0, **args)
    cols = [names.index(n) for n in learned.NOTHING]
    assert paid[:, cols].mean() < 0.85 * free[:, cols].mean()
    first = rng.uniform(0.2, 0.8, (8, 16)).astype(np.float32)
    first[:, 0], first[:, 3] = 0.8, 0.3
    near = learned.found_together(drawn, [Critic()], [t], qs, np.random.default_rng(1), steps=2, tell=2.0, first=first, rate=0.001)
    assert np.abs(near - first).max() < 0.01  # polished from the rows it is given, in small steps


def test_the_knobs_panel_holds_every_number_of_a_row(tmp_path, monkeypatch):
    """A kept table's rows as seventeen numbers each for the panel: the colours, the nine knobs with the held one
    in its place, the two softnesses (nothing where a table has none)."""
    drawn = learned.look(kind="bands", fixed={"direction": 0.15}, edge="two", side=64)
    ids = ["ammonia", "acetone", "ethanol"]
    rows = np.random.default_rng(0).uniform(0.1, 0.9, (3, 16)).astype(np.float32)
    tables = {"with": learned.Found(ids, rows, config={"fixed": {"direction": 0.15}, "edge": "two"}),
              "without": learned.Found(ids, rows[:, :14], config={"fixed": {"direction": 0.15}})}  # fmt: skip
    monkeypatch.setattr(learned, "found_table", lambda name: tables.get(name))
    monkeypatch.setattr(review.tell, "lab_smells", lambda doc=None: {"ids": ids, "words": ["a", "b", "c"], "pleasantness": np.zeros(3)})
    d = review.knobs_data({"with": "with its softnesses", "without": "without", "missing": "not kept"})
    assert list(d["tables"]) == ["with", "without"] and len(d["names"]) == 17 and len(d["said"]) == 17
    got = np.array(d["tables"]["with"]["rows"])
    assert got.shape == (3, 17) and np.allclose(got[:, 8], 0.15) and np.allclose(got[:, 15:], rows[:, 14:], atol=1e-4) and np.allclose(got[:, :6], rows[:, :6], atol=1e-4)
    assert np.allclose(np.array(d["tables"]["without"]["rows"])[:, 15:], 0.0)
    path = review.knobs_write(str(tmp_path / "knobs.html"), {"with": "with its softnesses"})
    text = open(path, encoding="utf-8").read()
    assert "__DATA__" not in text and "u_after" in text and "soft before" in text


def test_the_middle_of_several_starts_is_a_rows_most_central_finding_and_ignores_one_astray():
    rng = np.random.default_rng(0)
    true = rng.uniform(0.2, 0.8, (7, 16)).astype(np.float32)
    starts = np.stack([np.clip(true + rng.normal(0, 0.02, true.shape), 0, 1) for _ in range(5)]).astype(np.float32)
    starts[3, 2] = rng.uniform(0, 1, 16)  # one start's finding of one row gone astray
    rows, which = learned.middle_of(starts)
    assert all((rows[i] == starts[which[i], i]).all() for i in range(7))  # every row is a finding, whole
    assert which[2] != 3 and np.abs(rows - true).max() < 0.08
    median, none = learned.middle_of(starts, "median")
    assert (none == -1).all() and np.abs(median - true).max() < 0.05
    same = learned.agree(rows, starts[0])
    dealt = learned.agree(rows, starts[0][rng.permutation(7)])
    assert same["knobs"] > 0.9 and same["nearer"] == 1.0 and dealt["nearer"] < 0.7


def test_a_number_is_put_at_rest_only_where_the_eye_sees_no_change():
    from smell import tell

    model = learned.Found(["a", "b", "c"], np.zeros((3, 16), np.float32), config={"fixed": {"direction": 0.15}, "edge": "two"})
    names = learned.numbers_of(model.look)
    at = {n: k for k, n in enumerate(names)}
    rows = np.tile(np.array([0.8, 0.5, 0.5, 0.3, 0.5, 0.5] + [0.5] * 8 + [0.0, 0.0], np.float32), (3, 1))
    for n in ("curl", "wiggle", "breakup", "rough"):
        rows[:, at[n]] = 0.0
    rows[0, at["soft before"]] = 0.6  # an edge plainly soft: seen close up, whatever the glyph's size hides
    rows[1, at["curl"]] = 0.8  # a swirl anyone sees
    rows[2, at["soft after"]] = 0.004  # a softness of a hundredth of a pixel
    out, report = tell.at_rest(model, rows, size=96)
    assert out[0, at["soft before"]] == rows[0, at["soft before"]] and out[1, at["curl"]] == rows[1, at["curl"]]  # what is seen stays
    assert out[2, at["soft after"]] == 0.0 and report["numbers"]["soft after"]["at_rest"] == 1  # what is not seen goes to nothing
    assert (out[:, :6] == rows[:, :6]).all() and (out[:, at["scale"]] == rows[:, at["scale"]]).all()  # the colours and the numbers with no nothing are never touched
    none, _ = tell.at_rest(model, rows, seen=0.0, size=96)
    assert (none == rows).all()  # no pixel may change: nothing put at rest
    loose, _ = tell.at_rest(model, rows, size=96, kind=True)
    assert loose[2, at["soft after"]] == 0.0 and (loose[:, :6] == rows[:, :6]).all()  # the looser reading puts at rest at least what the stricter does
    both, _ = tell.at_rest(model, rows, size=96, kind=("curl", "wiggle", "breakup", "rough"))
    assert both[0, at["soft before"]] == rows[0, at["soft before"]] and both[2, at["soft after"]] == 0.0  # the form in kind, a softness still pixel by pixel
    same = tell.pictures(tell.looks_from(model, rows), None, 2, 96, 0)
    assert (tell.changed(same, same) == 0).all() and (tell.changed(same, 255 - same) > 0.9).all()


def test_a_wide_table_is_polished_a_part_at_a_time_against_every_other_row():
    rng = np.random.default_rng(0)
    drawn = learned.look(kind="bands", fixed={"direction": 0.15}, edge="two", side=32)
    n = 6
    t = rng.normal(size=(n, 192)).astype(np.float32)  # (the made-up critic's: 8 by 8 by 3)
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    rows = rng.uniform(0.2, 0.8, (n, drawn.P)).astype(np.float32)
    rows[:, 0], rows[:, 3] = 0.8, 0.3  # the lighter colour in front already, as every finding leaves it
    seen = []
    out, done = learned.found_by_parts(drawn, [Critic()], [t], t, rows, np.zeros(n, bool), np.arange(n), rng, part=4, steps=3, tell=0.0, most=8, table=8,
                                       kept=lambda r, d: seen.append(int(d.sum())), polish=0.01)  # fmt: skip
    assert done.all() and seen == [4, 6]
    assert np.abs(out - rows).max() < 0.1 and (out != rows).any()  # each row moved a little from its own numbers, not found anew


class Pooled:
    """A made-up encoder: a picture's vector is its pixels, pooled."""

    def images(self, pics):
        x = torch.tensor(np.asarray(pics, dtype=np.float32) / 255.0).permute(0, 3, 1, 2)
        z = torch.nn.functional.adaptive_avg_pool2d(x, 12).flatten(1)
        return torch.nn.functional.normalize(z, dim=1).numpy()


def test_a_table_at_rest_is_held_to_its_recognition():
    from smell import tell

    model = learned.Found(["a", "b", "c"], np.zeros((3, 16), np.float32), config={"fixed": {"direction": 0.15}, "edge": "two"})
    at = {n: k for k, n in enumerate(learned.numbers_of(model.look))}
    rows = np.tile(np.array([0.8, 0.5, 0.5, 0.3, 0.5, 0.5] + [0.5] * 8 + [0.004, 0.004], np.float32), (3, 1))
    rows[:, 0], rows[:, 1], rows[:, at["scale"]], rows[:, at["teeth"]] = [0.9, 0.7, 0.5], [0.2, 0.5, 0.8], [0.2, 0.5, 0.8], [0.2, 0.5, 0.8]
    for n in ("curl", "wiggle", "breakup", "rough"):
        rows[:, at[n]] = 0.0
    model.rows = rows
    lines = []
    out, report = tell.rested(model, Pooled(), said=lines.append, seeds=(0,), fresh=(5,))
    assert report["kept"] and report["recognised_after"] >= report["recognised_before"] - report["margin"]
    assert (out[:, [at["soft before"], at["soft after"]]] == 0.0).all() and report["numbers"]["soft after"]["at_rest"] == 3  # an unseen softness goes to nothing
    assert (out[:, :6] == rows[:, :6]).all() and len(lines) == 1
