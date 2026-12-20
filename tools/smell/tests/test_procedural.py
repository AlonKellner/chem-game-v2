"""The looks made by a procedure of a few knobs (Stage 619)."""

import numpy as np
import pytest

torch = pytest.importorskip("torch")

from smell import procedural  # noqa: E402

MIDDLE = np.array([[procedural.MIDDLE[k] for k in procedural.KNOBS["bands"]]], dtype=np.float32)


def _with(**knobs):
    q = MIDDLE.copy()
    for k, v in knobs.items():
        q[0, procedural.KNOBS["bands"].index(k)] = v
    return q


def test_the_bands_are_a_mask_every_knob_reaches():
    q = torch.tensor(np.random.default_rng(0).uniform(0.2, 0.8, (3, 9)).astype(np.float32), requires_grad=True)
    m = procedural.bands(q, 48)
    assert m.shape == (3, 48, 48) and float(m.detach().min()) >= 0.0 and float(m.detach().max()) <= 1.0
    (m * torch.linspace(0, 1, 48)[None, :, None]).sum().backward()
    assert (q.grad.abs().sum(dim=0) > 0).all()  # no knob without an effect


def test_each_knob_does_what_it_is_named_for():
    bands = lambda **k: procedural.masks("bands", _with(**k), 96)[0]  # noqa: E731
    assert bands(cover=0.85).mean() > bands(cover=0.5).mean() > bands(cover=0.15).mean()
    straight = bands(wiggle=0.0)
    assert np.abs(straight - straight[:1]).max() < 1e-4  # no swing: bands the same all the way down
    assert np.abs(bands(wiggle=0.6) - bands(wiggle=0.6)[:1]).max() > 0.5

    def crossings(m):  # how many times a row goes from one side to the other
        return int((np.diff((m > 0.5).astype(int), axis=1) != 0).sum())

    assert crossings(bands(wiggle=0.0, scale=0.9)) > 2 * crossings(bands(wiggle=0.0, scale=0.2))  # finer: more bands

    def swings(m):  # how many times down the picture its columns come again, most strongly
        f = np.abs(np.fft.rfft(m - m.mean(axis=0), axis=0)).sum(axis=1)
        return int(f[1:].argmax()) + 1

    assert swings(bands(wiggle=0.4, teeth=0.9)) > 2 * swings(bands(wiggle=0.4, teeth=0.3))  # finer teeth
    one = bands(scale=0.0, wiggle=0.0)
    assert crossings(one) <= 2 * one.shape[0]  # the coarsest: one band across, so one region with its edges
    for knob in ("curl", "rough", "breakup", "point", "direction"):
        assert np.abs(bands(**{knob: 0.9}) - bands(**{knob: 0.1})).mean() > 0.02, knob


def test_a_swing_goes_from_steps_to_a_sine_to_a_triangle_to_thorns():
    t = torch.linspace(0, 1, 201)
    step = procedural.swing(t, torch.tensor(0.0))
    assert float(step[10]) > 0.8 and float(step[90]) > 0.8 and float(step[110]) < -0.8  # flat tops, a sheer side
    assert torch.allclose(procedural.swing(t, torch.tensor(1 / 3)), torch.sin(2 * np.pi * t), atol=2e-3)
    tri = procedural.swing(t, torch.tensor(2 / 3))
    assert abs(float(tri[50]) - 1.0) < 1e-4 and abs(float(tri[25]) - 0.5) < 1e-3  # a straight rise to its peak
    thorn = procedural.swing(t, torch.tensor(1.0))
    assert abs(float(thorn[50]) - 1.0) < 1e-4 and abs(float(thorn[25])) < 0.05  # its peak kept, its flanks flat
    for a, b in ((0.3, 0.36), (0.63, 0.7)):  # no jump where one form hands over to the next
        assert float((procedural.swing(t, torch.tensor(a)) - procedural.swing(t, torch.tensor(b))).abs().max()) < 0.25


def test_a_fit_finds_knobs_whose_picture_a_made_up_eye_takes_for_the_target():
    def eye(pictures):  # how striped a picture is each way, and how much of it is light
        x = pictures.astype(np.float64).mean(axis=-1) / 255.0
        v = np.stack([np.abs(np.diff(x, axis=2)).mean(axis=(1, 2)), np.abs(np.diff(x, axis=1)).mean(axis=(1, 2)), x.mean(axis=(1, 2)) * 0.2, np.full(len(x), 0.02)], axis=1)
        return v / np.linalg.norm(v, axis=1, keepdims=True)

    want = np.array([[0.7, 0.5, 0.0, 0.0, 0.0, 0.2, 0.0, 0.0, 0.5], [0.4, 0.5, 0.5, 0.0, 0.0, 0.2, 0.0, 0.0, 0.5]], dtype=np.float32)
    targets = procedural.masks("bands", want)
    got = procedural.fit(targets, "bands", None, eye, n=256, seed=1)
    assert got["q"].shape == (2, 9) and (got["q"] >= 0).all() and (got["q"] <= 1).all()
    assert (got["near"] > 0.93).all()
    fitted = procedural.masks("bands", got["q"])
    across = lambda m: np.abs(np.diff(m, axis=1)).mean() - np.abs(np.diff(m, axis=0)).mean()  # noqa: E731
    assert across(fitted[0]) > 0 > across(fitted[1])  # upright bands for the first, lying ones for the second


def test_knobs_found_for_words_say_them_to_a_made_up_critic():
    from smell import dream

    class _MeanColour:  # a made-up critic: a picture's vector is its mean colour away from grey, beside a constant
        class enc:
            device = "cpu"

        def __call__(self, img):
            v = img.mean(dim=(2, 3)) - 0.5
            return torch.nn.functional.normalize(torch.cat([v, 0.5 * torch.ones(len(v), 1)], dim=1), dim=-1)

    t_ = torch.tensor([[1.0, 0.0, 0.0, 0.0], [0.0, 1.0, 0.0, 0.0], [0.0, 0.0, 1.0, 0.0]])
    old, procedural.SIZE = procedural.SIZE, 32
    try:
        got = procedural.speak([_MeanColour()], [t_], [0, 1, 2], table=16, steps=40, n_views=2, pictures=8)
    finally:
        procedural.SIZE = old
    assert got["q"].shape == (3, 9) and got["pictures"].shape == (3, 32, 32, 3) and got["mask"].shape == (3, 32, 32)
    mean = got["pictures"].reshape(3, -1, 3).mean(axis=1)
    assert (mean.argmax(axis=1) == np.arange(3)).all()  # each smell's picture mostly its own colour
    assert dream.edge_of(torch.tensor(got["mask"])).shape == (3,)


def test_the_bands_are_a_look_a_mapping_is_trained_to():
    from smell import learned

    drawn = learned.look(kind="bands")
    assert drawn.P == 15 and drawn.code == 9 and drawn.two and not list(drawn.parameters())
    params = torch.tensor(np.random.default_rng(1).uniform(0.2, 0.8, (2, 15)).astype(np.float32), requires_grad=True)
    img = drawn(params)
    assert img.shape == (2, 3, 112, 112) and drawn.at(params, 64).shape == (2, 3, 64, 64)
    img.sum().backward()
    assert float(params.grad[:, :6].abs().sum()) > 0  # its colours are reached too
    model = learned.Learned(None, None, drawn, {"kind": "bands"})
    pics = model.pictures(params.detach().numpy(), size=96)
    assert pics.shape == (2, 96, 96, 3) and pics.dtype == np.uint8


def test_a_spread_takes_the_far_points_before_a_crowd_s():
    from smell import learned

    rng = np.random.default_rng(0)
    crowd = rng.normal(0, 0.01, (200, 2))
    far = np.array([[5.0, 0.0], [-5.0, 0.0], [0.0, 5.0]])
    pick = learned.spread(np.concatenate([crowd, far]), 4)
    assert {200, 201, 202} <= set(pick.tolist()) and len(set(pick.tolist())) == 4


def test_a_field_s_bands_stay_where_they_are_when_a_knob_changes_across_it():
    """What the overlay needs: a knob that changes with the place moves no band far from where it changes."""
    at = (torch.arange(400, dtype=torch.float32) + 0.5) / 400 * 16.0 - 8.0  # eight glyphs across
    y, x = torch.meshgrid(at[:100], at, indexing="ij")
    flat = lambda v: torch.full_like(x, v)  # noqa: E731
    ramp = 0.3 + 0.4 * (x + 8.0) / 16.0  # the scale, rising left to right
    knobs = lambda scale: [scale, flat(0.5), flat(0.0), flat(0.0), flat(0.0), flat(0.33), flat(0.0), flat(0.0), flat(0.5)]  # noqa: E731

    def edges(m):  # how many band edges the left quarter of the middle row crosses
        return int((np.diff((m[50, :100].numpy() > 0.5).astype(int)) != 0).sum())

    f = 0.5 * 2.0 ** (4.0 * ramp[50, :100])
    due = 2.0 * float(f.mean()) * 4.0  # two edges a band, by the scale there
    naive = edges(procedural.bands_at(knobs(ramp), x, y))
    made = edges(procedural.bands_field(knobs(ramp), x, y, direction=0.0))
    assert naive < 0.75 * due  # as they are: the far bands stretched by the ramp itself
    assert 0.75 * due < made < 1.3 * due
    same = procedural.bands_field(knobs(flat(0.5)), x, y, direction=0.0)
    assert float((same - procedural.bands_at(knobs(flat(0.5)), x, y)).abs().max()) < 1e-3  # a doubling itself: as the glyph


def test_stamps_are_glyphs_of_their_own_and_fade_at_their_edges():
    at = (torch.arange(220, dtype=torch.float32) + 0.5) / 220 * 4.4 - 2.2
    y, x = torch.meshgrid(at, at, indexing="ij")
    q = [torch.full_like(x, v) for v in (0.5, 0.5, 0.2, 0.6, 0.4, 0.5, 0.0, 0.0, 0.5)]
    m, shown = procedural.bands_stamps(q, x, y)
    assert m.shape == x.shape and float(shown.max()) == 1.0 and float(shown.min()) == 0.0
    assert float(shown[0, 0]) == 0.0 or float(shown[110, 110]) == 0.0  # between stamps nothing is shown
    a, b = m[110:220, 0:110], m[110:220, 110:220]  # the lower row's two cells: one glyph twice
    assert float((a - b).abs().max()) < 1e-3


class _Colours:
    """A made-up critic: a picture's vector is its mean colour away from grey beside a constant."""

    size = 32

    def __call__(self, img):
        v = img.mean(dim=(2, 3)) - 0.5
        return torch.nn.functional.normalize(torch.cat([v, 0.2 * torch.ones(len(v), 1)], dim=1), dim=-1)


def _made_up_smells(n=96):
    from smell import mappings

    rng = np.random.default_rng(3)
    q = rng.normal(size=(n, mappings.K + 4)).astype(np.float32)
    x = mappings.Reduce().fit(q)(q)
    t = np.column_stack([np.tanh(x[:, 0]), np.tanh(x[:, 1]), np.tanh(x[:, 2]), np.zeros(n)]).astype(np.float32)
    return q, t - t.mean(axis=0)


def test_parameters_found_for_words_alone_have_the_lighter_colour_in_front():
    from smell import learned, mappings

    q, t = _made_up_smells()
    drawn = learned.look(kind="bands")
    drawn.side = 32
    ts = [torch.tensor(mappings._unit(t))]
    got = learned.found(drawn, [_Colours()], ts, np.arange(24), np.random.default_rng(0), table=32, steps=25, chunk=12)
    assert got.shape == (24, 15) and (got > 0).all() and (got < 1).all()
    assert (got[:, 0] >= got[:, 3]).all()  # one answer a smell: the lighter colour the foreground's
    pics = learned.Learned(None, None, drawn, {}).pictures(got, size=32).astype(np.float32) / 255.0
    z = _Colours()(torch.tensor(pics).permute(0, 3, 1, 2))
    z = torch.nn.functional.normalize(z - z.mean(dim=0, keepdim=True), dim=1).numpy()
    sim = z @ mappings._unit(t[:24]).T
    assert (sim.argmax(axis=1) == np.arange(24)).mean() > 0.3  # a picture says its own words best of the 24 (1 in 24 by chance)


def test_a_mapping_is_linear_when_asked_and_a_warm_one_starts_from_the_found_parameters(tmp_path, monkeypatch):
    from smell import cache, learned

    monkeypatch.setattr(cache, "made", lambda kind, name: tmp_path / name)
    q, t = _made_up_smells()
    plain = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], steps=2, batch=16, kind="bands", linear=True)
    assert len(list(plain.net.parameters())) == 2 and plain.config["linear"] and plain.look.P == 15
    learned.keep(plain, "linear")
    back = learned.kept("linear")
    assert np.allclose(back.params(q[:5], np.zeros(5)), plain.params(q[:5], np.zeros(5)), atol=1e-6)
    said = []
    warm = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], steps=1, batch=16, kind="bands", warm=24, said=said.append)
    which, goal = warm.found
    assert len(which) == 24 and goal.shape == (24, 15) and warm.config["warm"] == 24
    assert any(line.startswith("taught 24") for line in said)
    start = warm.params(q[which], np.zeros(24))
    cold = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], steps=1, batch=16, kind="bands").params(q[which], np.zeros(24))
    assert np.abs(start - goal).mean() < 0.6 * np.abs(cold - goal).mean()  # taught: nearer the found than a cold start


def test_found_parameters_are_kept_by_name_and_taught_again_without_finding(tmp_path):
    from smell import learned

    q, t = _made_up_smells()
    names = [f"smell {i}" for i in range(len(q))]
    store = tmp_path / "found.npz"
    said = []
    first = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], steps=0, batch=16, kind="bands", warm=24, names=names, store=store, said=said.append)
    assert store.exists() and any(line.startswith("found for") for line in said)
    said.clear()
    again = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], steps=0, batch=16, kind="bands", warm=24, names=names, store=store, linear=True, said=said.append)
    assert not any(line.startswith("found for") for line in said)  # taken from the store
    assert set(again.found[0].tolist()) == set(first.found[0].tolist())
    a, b = dict(zip(first.found[0].tolist(), first.found[1])), dict(zip(again.found[0].tolist(), again.found[1]))
    assert all(np.allclose(a[i], b[i]) for i in a)
    assert "names" not in again.config and "store" not in again.config


def test_a_training_stopped_at_its_time_goes_on_from_its_step(tmp_path):
    import time

    from smell import learned

    q, t = _made_up_smells()
    names = [f"smell {i}" for i in range(len(q))]
    store, part = tmp_path / "found.npz", tmp_path / "run.part"
    ask = dict(steps=6, batch=16, kind="bands", warm=24, names=names, store=store, part=part)
    said = []
    late = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], until=time.monotonic() - 1.0, said=said.append, **ask)
    assert late.unfinished and "found" in late.unfinished and not store.exists() and not part.exists()  # nothing found yet

    class _Clock:  # a clock that is late from the third time it is asked
        def __init__(self, after):
            self.asked, self.after = 0, after

        def monotonic(self):
            self.asked += 1
            return 0.0 if self.asked <= self.after else 2.0

    real = time.monotonic
    try:
        time.monotonic = _Clock(4).monotonic  # one chunk of smells to find (asked once), then three steps
        some = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], until=1.0, said=said.append, **ask)
    finally:
        time.monotonic = real
    assert some.unfinished == "step 3 of 6" and part.exists() and store.exists()
    said.clear()
    whole = learned.fit(q, np.zeros(len(q)), [t], [_Colours()], said=said.append, **ask)
    assert whole.unfinished is None and not part.exists()
    assert "on from step 3 of 6" in said and not any(line.startswith("found for") for line in said)
    assert any(line.startswith("step 6 of 6") for line in said)


def test_what_a_point_tells_of_found_parameters_is_the_planted_part_and_under_its_ceiling():
    from types import SimpleNamespace

    from smell import learned, mappings

    rng = np.random.default_rng(7)
    n = 240
    q = rng.normal(size=(n, mappings.K + 4)).astype(np.float32)
    x = mappings.Reduce().fit(q)(q)
    y = rng.uniform(0.1, 0.9, (n, 15)).astype(np.float32)  # the knobs: nothing of the point's
    y[:, :6] = 1.0 / (1.0 + np.exp(-(x[:, :6] + 0.5 * x[:, 6:12])))  # the colours: planted in the point
    s = SimpleNamespace(smiles=[f"smell {i}" for i in range(n)], q=q, q_read=q + rng.normal(0, 0.05, q.shape).astype(np.float32),
                        irritant=np.zeros(n, dtype=np.float32), fold=np.arange(n) % 4 + 1)  # fmt: skip
    have = {s.smiles[i]: y[i] for i in range(n)}
    again = {s.smiles[i]: np.clip(y[i] + rng.normal(0, 0.05, 15), 0, 1).astype(np.float32) for i in range(0, n, 2)}
    got = learned.told(s, have, again=again)
    assert got["smells"] == n and got["folds"] == 4
    for way in ("ridge", "linear", "network"):
        assert got[way]["the colours"] > 0.7 and got[way]["the knobs"] < 0.1, way
        assert got[way + "_read"]["the colours"] > 0.6
    assert got["ceiling"]["the colours"] > 0.9 and got["ceiling"]["smells"] == n // 2
    assert set(got["ridge"]) == set(learned.PARTS) | {"scale", "teeth", "direction", "curl", "wiggle", "point", "breakup", "rough", "cover", "the colours", "the knobs"}
