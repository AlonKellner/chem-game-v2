"""E0 and the axes' measurements, with no encoder read: the regions, the rule and the measures on planted answers."""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import axes, e0, looks, render


def test_every_pair_names_a_region_and_a_source():
    k = e0.known()
    for family in ("colour", "shape"):
        for pair in k[family]:
            assert pair["expect"] in k["regions"], pair
            assert pair["source"] and pair["words"]
            assert ("harshness_min" in k["regions"][pair["expect"]] or "harshness_max" in k["regions"][pair["expect"]]) == (family == "shape")
    assert all("{}" in t for t in k["templates"])
    assert k["templates"][0] == "An abstract representation of a smell. {}."  # the user's own prompt


def test_each_colour_region_is_some_of_the_grid_and_not_most():
    k = e0.known()
    lab = e0.lab_of(e0.colour_grid())
    for name in {p["expect"] for p in k["colour"]}:
        share = e0.inside(k["regions"][name], lab=lab).mean()
        assert 0.02 <= share <= 0.25, (name, share)


def test_a_hue_region_may_cross_zero():
    lab = np.array([[0.7, 0.15, 0.0], [0.7, 0.14, -0.04], [0.7, -0.15, 0.0], [0.7, 0.0, 0.15]])
    assert e0.inside({"hue": [340, 40]}, lab=lab).tolist() == [True, True, False, False]


def test_the_colour_a_region_reads_is_the_colour_shown():
    """lab_of is the swatch's own colour: common.glsl's, its chroma drawn in to what the screen shows."""
    grid = e0.colour_grid()[::37]
    lab = e0.lab_of(grid)
    r = render.Renderer("V0", (8, 8))
    for point, want in zip(grid, lab):
        got = axes._oklab(r.frame(point)[None])[0].mean(axis=(0, 1))
        assert np.abs(got - want).max() < 0.012, (point, got, want)


def test_a_shape_grid_runs_its_look_s_harshness_in_its_own_sense():
    for entry in looks.looks():
        ch = looks.channels(entry["id"])
        at = [i for i, (name, _) in enumerate(ch) if name == "harshness"]
        if not at:
            continue
        points, harsh = e0.shape_grid(entry["id"])
        sense = ch[at[0]][1]
        assert np.allclose(points[:, at[0]], harsh if sense > 0 else 1.0 - harsh)
        assert (harsh >= 0.65).sum() == (harsh <= 0.35).sum() > 10


def _planted(noise: float, seed: int = 0):
    rng = np.random.default_rng(seed)
    regions = [np.arange(200) % 8 == i for i in range(8)]
    sims = np.array([r.astype(float) for r in regions]) + noise * rng.standard_normal((8, 200))
    return sims, regions


def test_the_rule_passes_a_planted_match_and_fails_none():
    sims, regions = _planted(0.5)
    found = e0._family(sims, regions)
    assert found["passes"] and found["auroc"] > 0.9 and found["p"] < 0.01
    sims, regions = _planted(0.5)
    nothing = e0._family(np.random.default_rng(1).standard_normal(sims.shape), regions)
    assert not nothing["passes"] and abs(nothing["auroc"] - 0.5) < 0.1
    # the right words on the wrong regions: the dealings do as well, so it does not pass
    dealt = e0._family(sims[[1, 2, 3, 4, 5, 6, 7, 0]], regions)
    assert not dealt["passes"] and dealt["auroc"] < 0.55


def test_a_dealing_never_gives_a_pair_a_region_equal_to_its_own():
    sims, regions = _planted(0.5)
    regions[1] = regions[0]  # two pairs of one region, as two words for "dark" are
    sims[1] = sims[0]
    found = e0._family(sims, regions)
    assert found["null_mean"] < 0.6 and found["passes"]


class _Planted:
    """An 'encoder' that sees one parameter of the swatch alone: its lightness, as the picture's mean."""

    name, size = "planted", 16

    def clips(self, clips, batch=32):
        mean = clips.astype(np.float64).mean(axis=(1, 2, 3, 4)) / 255.0
        z = np.stack([np.cos(2.0 * mean), np.sin(2.0 * mean)], axis=1)
        return z / np.linalg.norm(z, axis=1, keepdims=True)


def test_the_axes_measure_finds_the_parameter_a_planted_encoder_sees(tmp_path, monkeypatch):
    monkeypatch.setenv("SMELL_CACHE", str(tmp_path))
    m = axes.measure("V0", _Planted(), n=96)
    assert m["params"][0] == "lightness"
    assert m["seen"][0] > 0.6 and max(m["seen"][1:]) < 0.25
    # (the bytes' mean moves a little with hue at one lightness, so the other axes are not at nothing)
    assert m["even"][0]["encoder_length"] > 3 * m["even"][1]["encoder_length"]
    assert m["even"][0]["eye_length"] > m["even"][1]["eye_length"] > 0.0


def test_grey_is_no_colour_to_the_eye_s_stand_in():
    grey = np.full((1, 8, 8, 3), 128, dtype=np.uint8)
    lab = axes._oklab(grey)
    assert np.abs(lab[..., 1:]).max() < 1e-3 and 0.55 < lab[..., 0].mean() < 0.65


def test_the_record_holds_the_go_and_the_rule():
    import json

    record = json.loads((Path(__file__).resolve().parents[3] / "bench/smell/e0.json").read_text(encoding="utf-8"))
    assert record["format"] == "smell-e0/1"
    for name, report in record["encoders"].items():
        assert report["pass_rule"] == {"auroc": e0.PASS_AUROC, "p": e0.PASS_P}
        assert report["go"] == report["colour"]["passes"]
        assert len(report["colour"]["each"]) == len(e0.known()["colour"])
        for v in report["shape"]["looks"].values():
            assert v["passes"] == (v["auroc"] >= e0.PASS_AUROC and min(v["each"]) > 0.5)
