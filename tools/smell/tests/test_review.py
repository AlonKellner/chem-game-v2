"""The bands as a shader, the review page's answers and the store's most (Stage 658)."""

import json
import os
import re
import time

import numpy as np
import pytest

from smell import cache, procedural, review, shader


def _looks(n: int = 6, seed: int = 0):
    rng = np.random.default_rng(seed)
    return rng.uniform(0.05, 0.95, (n, 9)).astype(np.float32), rng.uniform(0.0, 1.0, (n, 2, 3)).astype(np.float32), rng


def _drawn():
    pytest.importorskip("moderngl")
    try:
        return shader.Drawn((96, 96))
    except Exception as e:  # a machine with no GL context to give: the shader is not drawn there
        pytest.skip(f"no GL context: {e}")


def test_the_shader_draws_the_python_s_pictures():
    """The glyph by `viz/bands.glsl` is `procedural.glyph`'s to a byte's rounding: as it stands, moved, under its
    tint at a pulse's top and half way with its face; and a field of one look is `bands_field`'s."""
    import torch

    _drawn()
    q, c, rng = _looks()
    pleasant = rng.uniform(-1, 1, len(q)).astype(np.float32)
    moved = rng.uniform(0, 4, (len(q), 2)).astype(np.float32)
    for kw in ({}, {"shift": moved}, {"pleasantness": pleasant, "shift": moved}, {"pleasantness": pleasant, "level": 0.5}):
        a = procedural.glyph(q, c, size=96, **kw).astype(np.float32)
        b = shader.glyph(q, c, size=96, **kw).astype(np.float32)
        assert np.abs(a - b).mean() < 0.3, kw
        assert (np.abs(a - b).max(axis=-1) > 12).mean() < 0.002, kw
    d = shader.Drawn((160, 100))
    unit, centre = 40.0, (0.3, -0.2)
    xs = (torch.arange(160, dtype=torch.float32) + 0.5 - 80) / unit + centre[0]
    ys = (torch.arange(100, dtype=torch.float32) + 0.5 - 50) / unit + centre[1]
    y, x = torch.meshgrid(ys, xs, indexing="ij")
    for i in range(len(q)):
        m = procedural.bands_field([torch.tensor(float(v)) for v in q[i]], x, y, shift=(float(moved[i, 0]), float(moved[i, 1])))[..., None]
        a = (torch.tensor(c[i, 0]) * (1 - m) + torch.tensor(c[i, 1]) * m).clamp(0, 1).numpy() * 255.0
        b = d.frame(q[i], c[i], unit=unit, u_mode=1, u_centre=centre, u_shift=tuple(float(v) for v in moved[i]))[..., :3].astype(np.float32)
        assert np.abs(a - b).mean() < 1.5, i


def test_an_edge_is_a_pixel_wide_at_any_size_and_bands_too_thin_are_their_mean():
    """`procedural.edge`: drawn twice as large, a soft edge covers four times the pixels and a pixel-wide one
    twice (it is a line, not an area); bands thinner than a pixel are the pattern's cover, not a shimmer; and
    the shader's pixel-wide edge is the Python's away from an edge."""
    import torch

    q = torch.tensor([[0.3, 0.3, 0.1, 0.2, 0.4, 0.4, 0.1, 0.0, 0.5]])
    between = lambda m: float(((m > 0.02) & (m < 0.98)).float().mean())  # noqa: E731
    soft = [between(procedural.bands(q, s)) * s * s for s in (128, 256)]
    sharp = [between(procedural.bands(q, s, sharp=True)) * s * s for s in (128, 256)]
    assert 3.3 < soft[1] / soft[0] < 4.7
    assert 1.6 < sharp[1] / sharp[0] < 2.6
    fine = torch.tensor([[1.0, 0.5, 0.1, 0.0, 0.0, 0.3, 0.0, 0.0, 0.35]])  # 16 bands across a glyph of 12 pixels
    m = procedural.bands(fine, 12, sharp=True)
    assert float((m - 0.35).abs().max()) < 1e-6
    assert float(procedural.bands(fine, 12).std()) > 0.2  # the soft one at that size is another pattern: a shimmer when it moves
    assert float(procedural.thin(0.25)) == 0.0 and float(procedural.thin(0.5)) == 1.0
    teeth = torch.tensor([[0.2, 1.0, 0.1, 0.0, 0.8, 0.5, 0.6, 0.0, 0.5]])  # teeth too thin for 24 pixels, bands that are not
    plain = torch.tensor([[0.2, 1.0, 0.1, 0.0, 0.0, 0.5, 0.0, 0.0, 0.5]])
    assert float((procedural.bands(teeth, 24, sharp=True) - procedural.bands(plain, 24, sharp=True)).abs().max()) < 1e-6

    _drawn()
    knobs, _, _ = _looks(4, seed=1)
    black_white = np.tile(np.array([[[0.0, 0.0, 0.0], [1.0, 1.0, 1.0]]], dtype=np.float32), (len(knobs), 1, 1))
    assert np.abs(shader.glyph(fine.numpy(), black_white[:1], size=12, sharp=True).astype(np.float32) - 0.35 * 255).max() <= 1.0  # the shader's too
    a = procedural.glyph(knobs, black_white, size=96, sharp=True)[..., 0].astype(np.float32)
    b = shader.glyph(knobs, black_white, size=96, sharp=True)[..., 0].astype(np.float32)
    flat = torch.nn.functional.max_pool2d(torch.tensor(a)[:, None], 5, 1, 2)[:, 0].numpy() - -torch.nn.functional.max_pool2d(-torch.tensor(a)[:, None], 5, 1, 2)[:, 0].numpy() < 2
    assert flat.mean() > 0.2  # there is ground away from an edge to compare
    assert (np.abs(a - b)[flat] > 6).mean() < 0.02
    assert abs(a.mean() - b.mean()) < 6  # and the two cover as much


def test_two_plumes_are_mixed_by_how_much_of_each_is_there():
    """The field of two plumes: at one's middle, far from the other, the picture is that look's own field at the
    opacity its strength gives; nothing where there is no smell (a neutral room is untouched: opacity 0)."""
    d = _drawn()
    q, c, _ = _looks(2, seed=2)
    kw = {"unit": 24.0, "knobs_b": q[1], "colours_b": c[1], "u_mode": 2, "u_alpha": 0.5, "u_gain": 0.5 / 0.4}
    both = d.frame(q[0], c[0], u_plume_a=(-1.5, 0.0, 0.5, 0.2), u_plume_b=(1.5, 0.0, 0.5, 0.0), **kw)
    alone = d.frame(q[0], c[0], unit=24.0, u_mode=1)
    mid = (slice(40, 56), slice(4, 20))  # about the first plume's middle (x -1.5 is pixel 12)
    assert np.abs(both[mid][..., :3].astype(int) - alone[mid][..., :3].astype(int)).mean() < 1.0
    assert abs(int(both[48, 12, 3]) - round(255 * 0.5 * 0.2 / 0.4)) <= 2
    assert both[48, 84, 3] == 0  # the second plume's middle: no strength, nothing drawn
    none = d.frame(q[0], c[0], u_plume_a=(-1.5, 0.0, 0.5, 0.0), u_plume_b=(1.5, 0.0, 0.5, 0.0), **kw)
    assert int(none[..., 3].max()) == 0


def test_saved_answers_are_read_and_nothing_is_forced():
    """`review.read`: a row counts where it has a verdict or a note; a choice not made is said as not chosen, not
    as an answer; another file is refused."""
    doc = {"format": review.FORMAT, "made": "now", "saved": "then",
           "rows": {"ammonia": {"verdict": "the words are off", "note": "more pungent"}, "acetone": {"verdict": None, "note": "  "}, "ethanol": {"note": "fine by me"}},
           "wide": {"sweet; ethereal": {"verdict": "fine"}}, "pairs": {},
           "choices": {"standard_level": {"value": 0.33}, "go": {"said": "after the words"}, "something else": {"value": 1}}, "notes": " hello "}  # fmt: skip
    v = review.read(doc)
    assert set(v["rows"]) == {"ammonia", "ethanol"} and set(v["wide"]) == {"sweet; ethereal"} and v["pairs"] == {}
    assert v["choices"] == {"standard_level": {"value": 0.33}, "go": {"said": "after the words"}}
    assert v["not_chosen"] == ["pulse", "speeds", "edge"] and v["notes"] == "hello"
    said = review.said(v)
    assert "ammonia: the words are off  [more pungent]" in said and "not chosen (no preference said): pulse, speeds, edge" in said
    with pytest.raises(ValueError):
        review.read({"format": "gallery/1"})


def test_the_page_holds_its_data_whatever_a_row_says():
    """A row's text cannot end the page's data early: what is read back from the page is what was put in."""
    d = {"format": review.FORMAT, "lab": [{"id": "x", "note": "</script><script>alert(1)</script> é"}]}
    page = review.html(d)
    assert page.count("</script>") == 2  # the data's own end, and the page's script's
    found = re.search(r'<script id="data" type="application/json">(.*?)</script>', page, re.S)
    assert json.loads(found.group(1)) == d
    assert "#version 300 es" in shader.source(es=True) and "const vec4 W3[10]" in shader.source(es=True)


def test_the_store_is_held_to_its_most(tmp_path):
    """`cache.bound`: past its most, what is made goes, the longest unused first; never a download, never a kept
    table; where those alone are past the most it says so and removes no more; `dry` removes nothing."""
    def put(rel: str, size: int, age: float):
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(b"x" * size)
        at = time.time() - age
        os.utime(p, (at, at))
        return p

    data = put("data/model/weights.bin", 4000, 900)
    kept = put("made/learned/table_wide.npz", 500, 800)
    old = put("made/frames/a.npy", 3000, 700)
    mid = put("made/frames/b.npy", 3000, 300)
    new = put("made/texts/c.npy", 1000, 10)
    put("venv/lib/x.py", 50_000, 5)  # the interpreter is no part of the most
    assert cache.sizes(tmp_path)["bounded"] == 11500
    assert cache.bound(12e-6, tmp_path)["removed"] == 0  # 12,000 bytes: under it
    would = cache.bound(9e-6, tmp_path, dry=True)
    assert would["removed"] == 1 and old.exists()
    got = cache.bound(9e-6, tmp_path)
    assert got["removed"] == 1 and got["freed"] == 3000 and not old.exists() and mid.exists() and not got["over"]
    got = cache.bound(4.2e-6, tmp_path)  # the download and the kept table are 4,500 alone
    assert not mid.exists() and not new.exists() and data.exists() and kept.exists() and got["over"]
    assert "past its most" in cache.said_of(got)
