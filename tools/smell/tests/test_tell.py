"""Whether smells are told apart by their looks (Stage 639): each measure fires on what is planted for it."""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np
import pytest

torch = pytest.importorskip("torch")

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import cache, learned, procedural, tell  # noqa: E402

has_minilm = cache.path_of("minilm", "config.json").exists()
MIDDLE = np.array([procedural.MIDDLE[k] for k in procedural.KNOBS["bands"]], dtype=np.float32)
PALE, BLUE, RUST = (0.93, 0.90, 0.84), (0.16, 0.30, 0.42), (0.62, 0.30, 0.16)


def looks(*each) -> dict:
    """Looks by hand: each a dict of knobs by name, and its two colours."""
    knobs = np.tile(MIDDLE, (len(each), 1))
    for i, (changed, _) in enumerate(each):
        for k, v in changed.items():
            knobs[i, procedural.KNOBS["bands"].index(k)] = v
    return {"knobs": knobs, "colours": np.array([c for _, c in each], dtype=np.float32)}


def plain(colour, n: int = 1, size: int = 64) -> np.ndarray:
    return np.tile((np.array(colour) * 255.0 + 0.5).astype(np.uint8), (n, size, size, 1))


class Pooled:
    """An eye for the tests: a picture as its pixels pooled to 8 by 8, unit length."""

    name, size = "pooled", 64

    def images(self, frames: np.ndarray) -> np.ndarray:
        f = frames.astype(np.float32) / 255.0
        k = f.shape[1] // 8
        z = f[:, : 8 * k, : 8 * k].reshape(len(f), 8, k, 8, k, 3).mean(axis=(2, 4)).reshape(len(f), -1)
        return z / np.linalg.norm(z, axis=1, keepdims=True)


# ---- the eye's stand-in


def test_two_plain_colours_are_their_own_difference_apart_and_a_heap_is_none_from_itself():
    a, b = plain(PALE), plain(BLUE)
    truth = float(np.linalg.norm(tell.axes._oklab(a)[0, 0, 0] - tell.axes._oklab(b)[0, 0, 0]))
    far = tell.colour_far(tell.heaps(np.concatenate([a, b])))
    assert far[0, 0] == 0.0 and far[1, 1] == 0.0
    assert 0.8 * truth <= far[0, 1] <= truth + 1e-9
    assert far[0, 1] == pytest.approx(far[1, 0])


def test_colour_does_not_count_where_in_the_picture_it_is():
    one = looks(({}, (PALE, BLUE)), ({"scale": 0.2, "curl": 0.8}, (PALE, BLUE)))
    heap = lambda lk, seed: tell.heaps(tell.pictures(lk, None, 4, 224, seed).reshape(len(lk["knobs"]), -1, 224, 3))  # noqa: E731
    again = np.diag(tell.colour_far(heap(one, 0), heap(one, 5)))  # each look at four moments, and at four others
    assert again.max() < 0.25 * tell.JND  # the same colours, moved: the measure's own noise
    other = looks(({}, (PALE, RUST)))
    assert tell.colour_far(heap(one, 0), heap(other, 0)).min() > 3 * tell.JND


def test_form_does_not_count_where_a_band_is_and_counts_how_wide_and_which_way():
    straight = {"curl": 0.0, "rough": 0.0, "wiggle": 0.0, "breakup": 0.0}
    a = tell.pictures(looks((straight | {"scale": 0.5, "direction": 0.0}, (PALE, BLUE))), None, 4, 128)[0]
    fa = tell.forms(a)
    assert tell.form_far(fa).max() < 0.1  # the same bands, moved
    wide = tell.forms(tell.pictures(looks((straight | {"scale": 0.25, "direction": 0.0}, (PALE, BLUE))), None, 1, 128)[0])
    turned = tell.forms(tell.pictures(looks((straight | {"scale": 0.5, "direction": 0.5}, (PALE, BLUE))), None, 1, 128)[0])
    assert tell.form_far(fa, wide).min() > 0.5 and tell.form_far(fa, turned).min() > 0.5
    recoloured = tell.forms(tell.pictures(looks((straight | {"scale": 0.5, "direction": 0.0}, (BLUE, RUST))), None, 1, 128)[0])
    assert tell.form_far(fa[:1], recoloured)[0, 0] < 0.1  # which two colours does not count


def test_two_smells_given_one_look_fail_and_alike_smells_may_share_one():
    same = ({"scale": 0.4}, (PALE, BLUE))
    pics = tell.pictures(looks(same, same, ({"scale": 0.4}, (PALE, RUST)), ({"scale": 0.8, "curl": 0.0}, (PALE, BLUE))), None, 4, 128)
    apart = np.array([[0.0, 0.8, 0.9, 0.9], [0.8, 0.0, 0.9, 0.9], [0.9, 0.9, 0.0, 0.9], [0.9, 0.9, 0.9, 0.0]])
    got = tell.same_to_the_eye(pics, apart, ["a", "b", "other colour", "other form"])
    assert [(p["a"], p["b"]) for p in got["pairs"]] == [("a", "b")]  # the planted pair and no other
    assert len(got["failures"]) == 1 and got["failures"][0]["smells_apart"] == 0.8
    apart[0, 1] = apart[1, 0] = 0.1  # the two smells alike: the same look is allowed them
    got = tell.same_to_the_eye(pics, apart, ["a", "b", "other colour", "other form"])
    assert len(got["pairs"]) == 1 and got["failures"] == []


def test_another_eye_loses_red_against_green_and_grey_loses_every_hue():
    red, green = plain((0.80, 0.25, 0.20)), plain((0.42, 0.55, 0.12))
    far = lambda a, b: float(tell.colour_far(tell.heaps(a), tell.heaps(b))[0, 0])  # noqa: E731
    assert far(tell.as_seen(red, "deutan"), tell.as_seen(green, "deutan")) < 0.5 * far(red, green)
    assert far(tell.as_seen(red, "protan"), tell.as_seen(green, "protan")) < 0.6 * far(red, green)
    grey = tell.as_seen(red, "grey")
    assert (grey[..., 0] == grey[..., 1]).all() and (grey[..., 1] == grey[..., 2]).all()
    white = plain((1.0, 1.0, 1.0))
    for eye in ("protan", "deutan", "grey"):
        assert np.abs(tell.as_seen(white, eye).astype(int) - 255).max() <= 1  # white stays white


# ---- recognised, tracked, in use, grouped


def test_recognised_is_whole_for_looks_that_differ_and_chance_for_a_mapping_that_ignores_the_smell():
    rng = np.random.default_rng(0)
    known = rng.normal(size=(20, 64))
    own = np.repeat(np.arange(20), 5)
    seen = known[own] + 0.2 * rng.normal(size=(100, 64))
    got = tell.recognised(known, seen, own)
    assert got["top1"] == 1.0 and got["taken_for"] == {}
    ignores = np.tile(known[:1], (20, 1)) + 1e-3 * rng.normal(size=(20, 64))  # every smell one look
    got = tell.recognised(ignores, ignores[own] + 0.2 * rng.normal(size=(100, 64)), own)
    assert got["top1"] < 0.2 and got["chance"] == pytest.approx(0.05)
    assert set(got["taken_for"]) <= set(range(20)) and len(got["taken_for"]) >= 15


def test_a_sighting_is_a_part_turned_at_half_opacity_over_the_wall_or_the_bench():
    pics = plain(BLUE, 4, 64)
    seen = tell.sightings(pics, 0, 64).astype(np.float64) / 255.0
    for k, ground in enumerate((tell.WALL, tell.BENCH, tell.WALL, tell.BENCH)):
        assert np.abs(seen[k] - (0.5 * np.array(BLUE) + 0.5 * np.array(ground))).max() < 0.01


def test_looking_apart_tracks_smelling_apart_where_it_does_and_not_where_looks_are_dealt():
    rng = np.random.default_rng(0)
    x = rng.normal(size=(60, 5))
    smells = np.linalg.norm(x[:, None] - x[None], axis=2)
    assert tell.tracks(smells, smells**2) == pytest.approx(1.0)
    dealt = rng.permutation(60)
    assert abs(tell.tracks(smells, smells[np.ix_(dealt, dealt)])) < 0.15


def test_a_parameter_no_smell_moves_shows_in_its_spread_and_in_the_directions_filled():
    rng = np.random.default_rng(0)
    full = rng.uniform(0, 1, (400, 4))
    got = tell.in_use(full, ["a", "b", "c", "d"])
    assert all(0.27 < v < 0.31 for v in got["spread"].values()) and got["dims"] > 0.95
    flat = full.copy()
    flat[:, 2:] = 0.5 + 0.01 * (flat[:, 2:] - 0.5)
    got = tell.in_use(flat, ["a", "b", "c", "d"])
    assert got["spread"]["c"] < 0.01 and got["dims"] < 0.55


def test_the_groups_nearest_looks():
    group = ["foul"] * 4 + ["sweet"] * 4 + ["game"] * 3
    at = np.array([0.0, 0.1, 0.2, 0.3, 5.0, 5.1, 5.2, 5.3, 9.0, 0.05, 5.05])
    got = tell.nearest_own(np.abs(at[:, None] - at[None]), group)
    assert got["looks"] == 8 and got["nearest_is_own_group"] == 1.0  # the game's looks between them do not count
    mixed = np.array([0.0, 5.0, 0.2, 5.2, 0.1, 5.1, 0.3, 5.3, 9.0, 9.1, 9.2])
    assert tell.nearest_own(np.abs(mixed[:, None] - mixed[None]), group)["nearest_is_own_group"] == 0.0
    assert 0.3 < got["chance"] < 0.5


# ---- mixtures


def test_a_walk_in_even_steps_is_in_order_and_a_walk_with_a_jump_is_caught():
    at = np.linspace(0.0, 1.0, 17)
    even = tell.between(np.abs(at[:, None] - at[None]))
    assert even["in_order"] == pytest.approx(1.0) and even["largest_step"] == pytest.approx(1 / 16)
    jump = np.where(at < 0.5, 0.02 * at, 1.0 - 0.02 * (1.0 - at))  # nearly the whole change in one step
    got = tell.between(np.abs(jump[:, None] - jump[None]))
    assert got["largest_step"] > 0.9
    back = np.sin(np.pi * at)  # leaves the first look and comes back to it
    assert tell.between(np.abs(back[:, None] - back[None]) + 1e-3 * np.abs(at[:, None] - at[None]))["in_order"] < 0.5


# ---- the tint, the face, the motion


def test_the_tint_pulses_smoothly_and_is_nothing_between_pulses_and_at_no_pleasantness():
    at = torch.linspace(0.0, 9.0, 901)
    level = procedural.pulse(at)
    assert float(level.min()) == 0.0 and float(level.max()) == pytest.approx(1.0, abs=1e-4)
    assert float((level[1:] - level[:-1]).abs().max()) < 0.04  # a hundredth of a second moves it little: no step (SM1)
    assert float((level == 0).float().mean()) > 0.6  # the look is its own most of the time
    assert torch.allclose(procedural.pulse(at), procedural.pulse(at + procedural.PERIOD), atol=1e-4)
    grey = torch.full((4, 4, 3), 0.5)
    assert torch.equal(procedural.tinted(grey, 0.0), grey) and torch.equal(procedural.tinted(grey, 0.8, 0.0), grey)
    assert float((procedural.tinted(grey, 1e-6) - grey).abs().max()) < 1e-3  # it grows from nothing
    k = [float(procedural.tint_strength(m)) for m in (0.1, 0.3, 0.6, 1.0)]
    assert k[0] < k[1] < k[2] < k[3] == pytest.approx(procedural.PEAK, abs=1e-5)
    fair, foul = procedural.tinted(grey, 1.0), procedural.tinted(grey, -1.0)
    assert tell.luminance(fair[0, 0].numpy()) > tell.luminance(grey[0, 0].numpy()) > tell.luminance(foul[0, 0].numpy())  # lighter, darker
    assert float(fair[0, 0, 2] - fair[0, 0, 0]) > 0.1 and float(foul[0, 0, 0] - foul[0, 0, 2]) > 0.1  # toward blue, toward orange


def test_a_pulse_is_seen_over_a_look_and_which_way_it_goes_is_read_by_every_eye():
    some = np.array([[PALE, BLUE], [(0.5, 0.5, 0.5), (0.45, 0.5, 0.55)], [(0.2, 0.3, 0.1), (0.8, 0.7, 0.2)], [(0.9, 0.5, 0.7), (0.3, 0.1, 0.3)]])
    got = tell.tint_reads(some, np.array([0.8, -0.5, 0.3, 0.0]))
    assert got["grows_with_magnitude"]
    assert got["seen"]["pleasant 1.0"]["median"] > 3.0 and got["seen"]["unpleasant 1.0"]["median"] > 3.0
    assert all(got["told"][eye]["1.0"] == 1.0 for eye in ("usual", "protan", "deutan", "grey"))
    assert got["own"]["smells"] == 3 and got["own"]["least"] > 1.0
    white = tell.tint_reads(np.array([[(1.0, 1.0, 1.0), (1.0, 1.0, 1.0)]]))  # a white look cannot be lighter or bluer: little to see
    assert white["seen"]["pleasant 1.0"]["least"] < 0.5 < white["seen"]["unpleasant 1.0"]["least"]
    two = torch.tensor([[0.3, 0.4, 0.5], [0.6, 0.5, 0.4]])
    kept = procedural.tinted(two, -0.9)
    assert torch.allclose(kept[1] - kept[0], two[1] - two[0], atol=1e-6)  # a shift: a look's two colours stay as far apart


def test_a_glyph_is_tinted_whole_at_a_pulse_top_and_not_without_a_pleasantness():
    one = looks(({}, (PALE, BLUE)))
    bare = procedural.glyph(one["knobs"], one["colours"], None, None, 96)
    assert (bare == procedural.glyph(one["knobs"], one["colours"], np.array([0.0], dtype=np.float32), None, 96)).all()
    assert (bare == procedural.glyph(one["knobs"], one["colours"], np.array([0.8], dtype=np.float32), None, 96, 0.0)).all()  # between pulses
    worn = procedural.glyph(one["knobs"], one["colours"], np.array([-0.8], dtype=np.float32), None, 96)
    assert (bare != worn).any(axis=-1).mean() > 0.95  # the whole look, not a mark on it
    assert worn.astype(int).sum() < bare.astype(int).sum()  # an unpleasant smell's pulse darkens
    head = (procedural.scale_colour(-0.8).numpy() * 255.0 + 0.5).astype(np.uint8)
    assert np.abs(worn[0, 32:35, 46:50].astype(int) - head).max() <= 1  # at the top its face is there in full, in the scale's colour (its forehead)
    assert np.abs(worn[0, :10].astype(int) - head).max() > 20  # and only at the middle
    half = procedural.glyph(one["knobs"], one["colours"], np.array([-0.8], dtype=np.float32), None, 96, 0.5)
    plain = (procedural.tinted(torch.tensor(bare[0] / 255.0, dtype=torch.float32), -0.8, 0.5).numpy() * 255.0 + 0.5).astype(np.uint8)
    seen = np.abs(half[0, 32:35, 46:50].astype(int) - plain[32:35, 46:50]).max() / max(np.abs(worn[0, 32:35, 46:50].astype(int) - plain[32:35, 46:50]).max(), 1)
    assert 0.05 < seen < 0.6  # halfway up the pulse it is faint: it comes from nothing and goes back
    assert float(procedural.flash(0.0, -0.8)) == 0.0 and float(procedural.flash(1.0, -0.8)) == 1.0 and float(procedural.flash(1.0, 0.0)) == 0.0
    assert float(procedural.flash(1.0, 0.01)) < 0.02  # no face at once for a smell hardly pleasant
    x, y = procedural._grid(48)
    fx, fy = procedural.faces_field(3 * x, 3 * y)
    assert float(fx.abs().max()) <= 1.0 and float(fy.abs().max()) <= 1.0  # a face a cell


def test_the_face_goes_from_disgust_to_joy_with_no_part_appearing_at_once():
    x, y = procedural._grid(96)
    line = lambda p: procedural.face_at(1.1 * x, -1.1 * y, torch.tensor(p))[1]  # noqa: E731
    mouth = lambda p: (line(p)[50:78, 27:69] > 0.5).nonzero()[:, 0].float()  # noqa: E731  # rows of the mouth's ink (under the eyes, inside the rim)
    middle = lambda p: float((line(p)[50:78, 44:52] > 0.5).nonzero()[:, 0].float().mean())  # noqa: E731
    ends = lambda p: float((line(p)[50:78, 27:31] > 0.5).nonzero()[:, 0].float().mean())  # noqa: E731
    assert middle(1.0) > ends(1.0) + 3 and middle(-1.0) < ends(-1.0) - 3  # a smile hangs in the middle, a frown rises there
    assert len(mouth(0.0)) > 0 and abs(middle(0.0) - ends(0.0)) < 1.5  # a level mouth at neutral
    for p in (-1.0, -0.4, 0.0, 0.5):  # a little pleasantness moves the face a little
        assert float((line(p + 0.02) - line(p)).abs().mean()) < 0.01
    assert tell.luminance(procedural.scale_colour(1.0).numpy()) > tell.luminance(procedural.scale_colour(0.0).numpy()) > tell.luminance(procedural.scale_colour(-1.0).numpy())
    assert procedural.face(0.7, 48).shape == (48, 48, 3) and procedural.scale(240, 40).shape == (40, 240, 3)
    for p in (-1.0, 0.0, 1.0):  # the line reads on the head at both ends
        assert tell.contrast(procedural.scale_colour(p).numpy(), procedural.INK) >= 3.0


def test_the_bands_move_by_their_shift_and_a_whole_period_brings_them_back():
    q = torch.tensor(MIDDLE[None].copy())
    for name, v in (("curl", 0.0), ("rough", 0.0), ("direction", 0.0)):
        q[0, procedural.KNOBS["bands"].index(name)] = v
    still = procedural.bands(q, 64)
    assert torch.equal(still, procedural.bands(q, 64, shift=torch.zeros(1, 2)))
    f = 0.5 * 2.0 ** (4.0 * float(q[0, 0]))
    part = procedural.bands(q, 64, shift=torch.tensor([[0.37 / f, 0.0]]))
    assert float((part - still).abs().mean()) > 0.1  # moved
    assert torch.allclose(procedural.bands(q, 64, shift=torch.tensor([[1.0 / f, 0.0]])), still, atol=1e-3)  # a whole band on
    assert procedural.moved((0.5, 0.25), 2.0, (0.1, 0.05)) == pytest.approx((0.7, 0.35))
    x, y = procedural._grid(48)
    knobs = [torch.full_like(x, float(v)) for v in MIDDLE]
    assert torch.equal(procedural.bands_field(knobs, 3 * x, 3 * y), procedural.bands_field(knobs, 3 * x, 3 * y, shift=(0.0, 0.0)))
    assert float((procedural.bands_field(knobs, 3 * x, 3 * y, shift=(0.2, 0.1)) - procedural.bands_field(knobs, 3 * x, 3 * y)).abs().mean()) > 0.05


def test_a_little_shift_moves_the_picture_a_little():
    """SM1's kind: the motion has no jump in it."""
    q = torch.tensor(MIDDLE[None].copy())
    still = procedural.bands(q, 96)
    by = [float((procedural.bands(q, 96, shift=torch.tensor([[0.004 * k, 0.003 * k]])) - still).abs().mean()) for k in (1, 2, 4)]
    assert by[0] < 0.05 and by[0] < by[1] < by[2] < 4.5 * by[0]  # half the shift, about half the change


# ---- the mapping's two askings


class Critic:
    size, enc = 32, None

    def __call__(self, img):
        z = torch.nn.functional.avg_pool2d(img, 4).flatten(1)
        return torch.nn.functional.normalize(z - z.mean(dim=1, keepdim=True), dim=1)


def _smells(n: int = 120):
    """Made-up smells that lie in families, as real ones do (points dealt evenly over 384 directions would all be
    as far from each other: nothing to follow), and prompts that say nothing of them."""
    rng = np.random.default_rng(0)
    q = (rng.normal(size=(n, 3)) @ rng.normal(size=(3, 384)) + 0.3 * rng.normal(size=(n, 384))).astype(np.float32)
    return q / np.linalg.norm(q, axis=1, keepdims=True), np.ones((n, 3 * 8 * 8), dtype=np.float32)


def test_seven_knobs_hold_the_two_a_smell_does_not_decide():
    q, t = _smells()
    model = learned.fit(q, np.zeros(len(q)), [t], [Critic()], steps=2, batch=8, kind="bands", fixed=dict(learned.FIXED), linear=True)
    assert model.look.P == 13 and model.look.code == 7
    got = tell.looks_of(model, q[:6], np.zeros(6, dtype=np.float32))
    names = procedural.KNOBS["bands"]
    assert got["knobs"].shape == (6, 9) and got["colours"].shape == (6, 2, 3)
    assert np.allclose(got["knobs"][:, names.index("direction")], 0.15) and np.allclose(got["knobs"][:, names.index("cover")], 0.5)
    assert model.pictures(got["params"], 48).shape == (6, 48, 48, 3)


def test_the_term_that_spreads_looks_as_smells_spreads_them():
    """With the term, in a few steps, looks lie apart more as their smells do than without it (a made-up eye, and
    every smell the same prompt: the contrast has nothing to go by)."""
    q, t = _smells()
    spread = {}
    for tell_weight in (0.0, 2.0):
        model = learned.fit(q, np.zeros(len(q)), [t], [Critic()], steps=150, batch=32, kind="bands", tell=tell_weight, linear=True)
        got = tell.looks_of(model, q, np.zeros(len(q), dtype=np.float32))
        z = Pooled().images(procedural.glyph(got["knobs"], got["colours"], size=64))
        qc = q - q.mean(axis=0)
        qc /= np.linalg.norm(qc, axis=1, keepdims=True)
        spread[tell_weight] = tell.tracks(1.0 - qc @ qc.T, tell.far_of(z))
    assert spread[2.0] > spread[0.0] + 0.15


@pytest.mark.skipif(not has_minilm, reason="the sentence encoder is not in the cache")
def test_every_measure_of_a_mapping_is_made_for_the_labs_own_smells():
    from smell import lab

    doc = lab.load()
    doc = {"format": doc["format"], "rows": [r for r in doc["rows"] if r.get("decision") == "described"][:12]}
    q, t = _smells()
    model = learned.fit(q, np.zeros(len(q)), [t], [Critic()], steps=2, batch=8, kind="bands", linear=True)
    held = {"q": q[:30], "irritant": np.zeros(30, dtype=np.float32)}
    bare = tell.measure(model, None, held, doc)
    assert bare["smells"] == 12 and set(bare) >= {"d2", "d4", "d5_lab", "d5_held", "p1", "looks"} and "d1" not in bare
    assert set(bare["d4"]) == {"protan", "deutan", "grey"}
    got = tell.measure(model, Pooled(), held, doc)
    assert set(got) >= {"d1", "d3", "d3_lab", "m", "p2", "s2"}
    assert 0.0 <= got["d1"]["top1"] <= 1.0 and got["d1"]["chance"] == pytest.approx(1 / 12, abs=1e-4)
    assert got["m"]["largest_step_worst"] < 0.6  # a mapping with no hidden layer walks without a jump
    assert set(got["looks"]) == {r["id"] for r in doc["rows"]}


has_rows = has_minilm and cache.path_of("keller_2016", "behavior.csv").exists() and cache.path_of("pubchem_odor", "odor_p1.json").exists()


@pytest.mark.skipif(not has_rows, reason="the rows or the sentence encoder are not in the cache")
def test_a_lab_smell_as_if_it_had_no_row_is_made_of_other_rows_than_its_own():
    s = learned.smells("S3")
    model = learned.fit(s.q[:400], np.zeros(400), [np.ones((400, 192), dtype=np.float32)], [Critic()], steps=1, batch=8, kind="bands", linear=True)
    got = tell.as_relatives(model, s)
    assert len(got["ids"]) >= 40 and got["given"]["knobs"].shape == (len(got["ids"]), 9)
    assert (got["top"] < 0.999).all()  # never its own row
    at = got["ids"].index("butyric acid")
    assert got["is_relative"][at] and got["top"][at] > 0.6  # an acid among the rows' acids
    assert not got["is_relative"][got["ids"].index("hydrogen sulfide")]  # nothing like it among fragrance rows: no relative
    again = tell.as_relatives(model, s)
    assert np.array_equal(again["given"]["params"], got["given"]["params"])


def test_looks_found_together_lie_as_their_smells_and_a_row_added_later_moves_no_other():
    """A table with no mapping: found together, looks track their smells; a row found against the table as it
    stands leaves it as it stands, and its mixture with another is their parameters blended."""
    rng = np.random.default_rng(0)
    q = (rng.normal(size=(20, 3)) @ rng.normal(size=(3, 64)) + 0.2 * rng.normal(size=(20, 64))).astype(np.float32)
    qs = q - q.mean(axis=0)
    qs /= np.linalg.norm(qs, axis=1, keepdims=True)
    t = np.ones((20, 192), dtype=np.float32) / np.sqrt(192)  # every smell the same prompt: the contrast has nothing to go by
    drawn = learned.look(kind="bands")
    got = learned.found_together(drawn, [Critic()], [t[:18]], qs[:18], np.random.default_rng(1), steps=120, tell=4.0, table=64)
    assert got.shape == (18, 15) and (got[:, 0] >= got[:, 3]).all()  # the lighter colour the foreground's
    table = learned.Found([f"s{k}" for k in range(18)], got)
    pics = Pooled().images(procedural.glyph(tell.looks_from(table, got)["knobs"], tell.looks_from(table, got)["colours"], size=64))
    assert tell.tracks(1.0 - qs[:18] @ qs[:18].T, tell.far_of(pics)) > 0.3
    before = table.rows.copy()
    new = learned.found_together(drawn, [Critic()], [t[18:]], qs[18:], np.random.default_rng(2), steps=20, tell=4.0, table=64, frozen=(table.rows, [t[:18]], qs[:18]))
    assert new.shape == (2, 15) and np.array_equal(table.rows, before)
    held = learned.look(kind="bands", fixed={"direction": 0.15})
    fewer = learned.found_together(held, [Critic()], [t[:6]], qs[:6], np.random.default_rng(3), steps=4, tell=1.0, table=32)
    assert fewer.shape == (6, 14) and (fewer[:, 0] >= fewer[:, 3]).all()
    kept = learned.Found([f"s{k}" for k in range(6)], fewer, config={"fixed": {"direction": 0.15}})
    assert np.allclose(tell.looks_from(kept, fewer)["knobs"][:, procedural.KNOBS["bands"].index("direction")], 0.15)
    way = table.blended("s0", "s1", np.array([0.0, 0.5, 1.0]))
    assert np.allclose(way[0], got[0], atol=1e-3) and np.allclose(way[2], got[1], atol=1e-3)
    assert (way[1] >= np.minimum(got[0], got[1]) - 1e-6).all() and (way[1] <= np.maximum(got[0], got[1]) + 1e-6).all()


def test_a_wide_table_is_found_a_part_at_a_time_and_goes_on_where_it_stopped():
    """Stage 654: rows found before a part are not moved by it; a finding stopped between parts and taken up again
    finds the rest; with more frozen rows than fit in a step, those nearest the part's smells are dealt with it."""
    rng = np.random.default_rng(0)
    q = (rng.normal(size=(20, 3)) @ rng.normal(size=(3, 64)) + 0.2 * rng.normal(size=(20, 64))).astype(np.float32)
    qs = q - q.mean(axis=0)
    qs /= np.linalg.norm(qs, axis=1, keepdims=True)
    t = np.ones((20, 192), dtype=np.float32) / np.sqrt(192)
    drawn = learned.look(kind="bands", fixed={"direction": 0.15})
    rows, done = np.zeros((20, 14), dtype=np.float32), np.zeros(20, dtype=bool)
    rows[:8] = learned.found_together(drawn, [Critic()], [t[:8]], qs[:8], np.random.default_rng(1), steps=3, tell=4.0, table=32)
    done[:8] = True
    before, order, seen, asked = rows[:8].copy(), np.random.default_rng(2).permutation(20), [], []

    def until():
        asked.append(len(asked))
        return len(asked) > 1  # one part, then the time is up

    args = dict(part=5, steps=3, tell=4.0, most=9, scales=(0.3, 1.0, 0.4), table=32)
    rows, done = learned.found_by_parts(drawn, [Critic()], [t], qs, rows, done, order, np.random.default_rng(3), until=until, kept=lambda r, d: seen.append(int(d.sum())), **args)
    assert done.sum() == 13 and seen == [13] and np.array_equal(rows[:8], before)
    first = [int(k) for k in order if k >= 8][:5]
    assert done[first].all() and (rows[first] > 0).all() and (rows[~done] == 0).all()  # the order's first five, and no other
    part = rows[first].copy()
    rows, done = learned.found_by_parts(drawn, [Critic()], [t], qs, rows, done, order, np.random.default_rng(4), kept=lambda r, d: seen.append(int(d.sum())), **args)
    assert done.all() and seen == [13, 18, 20] and np.array_equal(rows[:8], before) and np.array_equal(rows[first], part)
    table = learned.Found([f"words {k}" for k in range(20)], rows, config={"fixed": {"direction": 0.15}, "by": "words"})
    smells = {"ids": ["a", "b"], "words": ["words 3", "words 11"]}
    assert tell.keys(table, smells) == smells["words"] and np.array_equal(tell.lab_looks(table, smells)["params"], rows[[3, 11]])


def test_a_compound_as_if_it_had_no_row_is_given_its_nearest_relatives_look_altered(tmp_path):
    """Stage 654, on the lab's own rows under a made-up table: the look given is the nearest relative's, altered
    (not the same numbers, the same again when asked again), a row is never its own relative, what else a row
    says comes with it, and the sheet of three looks is drawn."""
    doc = tell.lab.load()
    rows = [r for r in doc["rows"] if r.get("decision") == "described"]
    table = learned.Found([r["id"] for r in rows], np.random.default_rng(0).uniform(0.1, 0.9, (len(rows), 14)), config={"fixed": {"direction": 0.15}})
    got, each = tell.of_table(table, doc, strength=0.3, size=32)
    assert got["rows"] == len(each["ids"]) >= 40 and got["numbers"]["k"] == 1 and not got["numbers"]["shift"] and got["numbers"]["again"]
    assert not (each["first"] == np.arange(len(each["ids"]))).any()
    theirs = each["true"]["params"][each["first"]]
    far = np.abs(each["given"]["params"] - theirs).max(axis=1)
    assert (far > 1e-4).all() and np.abs(each["given"]["params"] - theirs).mean() < np.abs(each["full"]["params"] - theirs).mean()
    assert each["more"].shape == (len(each["ids"]), 2) and set(got["more"]) == {"pleasantness", "threshold_decades"}
    assert set(got["pictures"]) == {"colour", "form"} and 0.0 <= got["pictures"]["colour"]["altered"] <= 1.0
    again, same = tell.of_table(table, doc, strength=0.3, size=32)
    assert np.array_equal(same["given"]["params"], each["given"]["params"])
    assert tell.nearer(np.array([[0.0, 1.0], [1.0, 0.0]])) == 1.0 and tell.nearer(np.array([[1.0, 0.0], [0.0, 1.0]])) == 0.0 and tell.nearer(np.ones((3, 3))) == 0.5
    assert Path(tell.no_row_sheet(each, each["ids"][:6], str(tmp_path / "no_row.png"))).stat().st_size > 1000
