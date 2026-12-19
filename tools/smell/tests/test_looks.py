"""The candidate looks: declared as they are written, valid as WebGL's GLSL, and keeping the contract when drawn."""

from __future__ import annotations

import re
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import looks  # noqa: E402

IDS = [entry["id"] for entry in looks.looks()]


def test_eight_looks_three_marks_and_the_floors():
    d = looks.declared()
    assert IDS == [f"V{i}" for i in range(8)]
    assert [m["id"] for m in d["marks"]] == ["H0", "H1", "H2", "H3"]
    assert [g["id"] for g in d["intensity"]] == ["D0", "D1"]


@pytest.mark.parametrize("look_id", IDS)
def test_a_look_is_declared_as_it_is_written(look_id):
    entry = looks.look(look_id)
    text = (looks.VIZ / entry["file"]).read_text(encoding="utf-8")
    assert int(re.search(r"const int P = (\d+);", text).group(1)) == looks.width(look_id) <= looks.P_MAX
    # every look has a colour, its first three parameters
    assert [c for c, _ in looks.channels(look_id)][:3] == ["lightness", "green_red", "blue_yellow"]
    assert all(c in looks.declared()["channels"] and s in (1, -1) for c, s in looks.channels(look_id))
    # no parameter past its width is read, and none of the things a field cannot keep is used
    read = {int(i) for i in re.findall(r"(?<!float )params\[(\d+)\]", text)}
    assert read == set(range(looks.width(look_id)))
    assert "texture" not in text and "while" not in text


@pytest.mark.skipif(shutil.which("glslangValidator") is None, reason="glslangValidator is not installed")
@pytest.mark.parametrize("look_id", IDS)
def test_a_look_is_valid_glsl_es_300(look_id, tmp_path):
    frag = tmp_path / f"{look_id}.frag"
    frag.write_text(looks.source(look_id, es=True), encoding="utf-8")
    done = subprocess.run(["glslangValidator", str(frag)], capture_output=True, text=True)
    assert done.returncode == 0, done.stdout
    vert = tmp_path / "quad.vert"
    vert.write_text(looks.vertex(es=True), encoding="utf-8")
    assert subprocess.run(["glslangValidator", str(vert)], capture_output=True, text=True).returncode == 0


def _renderer(look_id, size=(64, 64)):
    try:
        from smell import render

        return render.Renderer(look_id, size)
    except Exception as error:  # no GL context here (a runner with no display)
        pytest.skip(f"no GL context: {error}")


def _oklab_to_srgb(lab):
    """The reference for the shader's colour: OKLab to sRGB bytes, for a colour the screen can show."""
    lightness, a, b = lab
    l_ = (lightness + 0.3963377774 * a + 0.2158037573 * b) ** 3
    m_ = (lightness - 0.1055613458 * a - 0.0638541728 * b) ** 3
    s_ = (lightness - 0.0894841775 * a - 1.2914855480 * b) ** 3
    lin = np.array([
        4.0767416621 * l_ - 3.3077115913 * m_ + 0.2309699292 * s_,
        -1.2684380046 * l_ + 2.6097574011 * m_ - 0.3413193965 * s_,
        -0.0041960863 * l_ - 0.7034186147 * m_ + 1.7076147010 * s_,
    ])  # fmt: skip
    assert lin.min() >= 0.0 and lin.max() <= 1.0
    srgb = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * lin ** (1 / 2.4) - 0.055)
    return np.round(srgb * 255)


@pytest.mark.parametrize("c", [(0.5, 0.5, 0.5), (0.8, 0.45, 0.6), (0.3, 0.55, 0.4), (0.6, 0.6, 0.55)])
def test_the_swatch_is_the_oklab_colour(c):
    frame = _renderer("V0", (8, 8)).frame(c)
    want = _oklab_to_srgb(looks.colour_lab(c)[0])
    assert np.abs(frame[4, 4].astype(float) - want).max() <= 1.0


def test_grey_is_the_middle_and_the_square_s_edge_is_the_screen_s_own():
    """Stage 598: the colour parameters span what the screen shows at each lightness and hue."""
    assert np.allclose(looks.colour_lab((0.5, 0.5, 0.5))[0], (0.625, 0.0, 0.0))
    rng = np.random.default_rng(0)
    edge = rng.uniform(0.0, 1.0, (200, 3))
    edge[np.arange(200), 1 + rng.integers(0, 2, 200)] = rng.integers(0, 2, 200)  # one chroma parameter at an end
    lin = looks._linear(looks.colour_lab(edge))
    assert lin.min() >= -0.001 and lin.max() <= 1.001  # shown
    past = looks.colour_lab(edge)
    past[:, 1:] *= 1.03
    out = looks._linear(past)
    assert ((out.min(axis=1) < -0.0005) | (out.max(axis=1) > 1.0005)).mean() > 0.97  # and no further could be


@pytest.mark.parametrize("axis", [1, 2])
@pytest.mark.parametrize("lightness", [0.1, 0.5, 0.9])
def test_no_stretch_of_a_colour_axis_is_flat(axis, lightness):
    """As clipped to the gamut, a quarter of each axis changed nothing; now each step of an axis changes the colour."""
    r = _renderer("V0", (8, 8))
    walk = []
    for v in np.linspace(0.0, 1.0, 9):
        c = [lightness, 0.5, 0.5]
        c[axis] = v
        walk.append(r.frame(c)[4, 4].astype(float))
    steps = [np.abs(b - a).sum() for a, b in zip(walk, walk[1:])]
    # (the two halves of an axis are not alike: the screen shows more yellow than blue when pale, and the reverse
    # when dark, so a step is larger on the side the gamut reaches further)
    assert min(steps) >= 0.1 * max(steps) and min(steps) >= 4.0


def test_a_colour_the_screen_cannot_show_keeps_its_lightness_order():
    r = _renderer("V0", (8, 8))
    # the most saturated corners: drawn into the gamut, never clipped to a flat channel pile-up
    lum = [r.frame((t, 1.0, 0.0))[4, 4].astype(float) @ np.array([0.2126, 0.7152, 0.0722]) for t in np.linspace(0, 1, 9)]
    assert all(b > a for a, b in zip(lum, lum[1:]))


@pytest.mark.parametrize("look_id", IDS)
def test_presence_is_the_opacity(look_id):
    r = _renderer(look_id)
    rng = np.random.default_rng(int(look_id[1]))
    params = rng.uniform(0.1, 0.9, looks.width(look_id))
    bg = (0.2, 0.6, 0.4)
    ground = np.round(np.array(bg) * 255)
    # nothing smelled: the ground alone
    assert np.abs(r.frame(params, presence=0.0, bg=bg).astype(float) - ground).max() <= 1.0
    # more of it never shows less, pixel by pixel
    away = [np.abs(r.frame(params, presence=i, bg=bg).astype(float) - ground).sum(axis=2) for i in (0.25, 0.5, 0.75, 1.0)]
    for lower, higher in zip(away, away[1:]):
        assert (higher >= lower - 3.0).all()
    assert away[-1].mean() > away[0].mean() > 0.0


@pytest.mark.parametrize("look_id", IDS)
def test_a_look_reads_only_its_own_parameters_and_moves_smoothly(look_id):
    r = _renderer(look_id)
    n = looks.width(look_id)
    params = np.linspace(0.2, 0.8, looks.P_MAX)
    a = r.frame(params[:n], phase=1.0)
    other = params.copy()
    other[n:] = 1.0 - other[n:]
    assert (r.frame(other, phase=1.0) == a).all()
    # a small step of the phase is a small change of the picture
    step = np.abs(r.frame(params[:n], phase=1.01).astype(float) - a).mean()
    far = np.abs(r.frame(params[:n], phase=3.0).astype(float) - a).mean()
    assert step <= max(0.35 * far, 0.5)
    if look_id != "V0":
        assert far > 0.5  # it is animated
        # every parameter is seen
        for i in range(n):
            moved = params[:n].copy()
            moved[i] = 0.95 if moved[i] < 0.5 else 0.05
            assert np.abs(r.frame(moved, phase=1.0).astype(float) - a).mean() > 0.3, i


def test_a_field_meets_each_side(look_id="V2"):
    r = _renderer(look_id, (96, 32))
    a, b = [0.8, 0.3, 0.8, 0.2, 0.2], [0.4, 0.8, 0.4, 0.8, 0.8]
    field = r.frame(a, to_params=b, phase=0.5).astype(float)
    left, right = r.frame(a, phase=0.5).astype(float), r.frame(b, phase=0.5).astype(float)
    assert np.abs(field[:, :2] - left[:, :2]).mean() < 12.0
    assert np.abs(field[:, -2:] - right[:, -2:]).mean() < 12.0
    assert np.abs(field[:, :2] - right[:, :2]).mean() > np.abs(field[:, :2] - left[:, :2]).mean()


@pytest.mark.parametrize("mark", [1, 2, 3])
def test_a_mark_follows_pleasantness_and_nothing_else(mark):
    r = _renderer("V0", (128, 64))
    kw = dict(glyph=True, bg=(0.85, 0.83, 0.78))
    c = (0.6, 0.5, 0.5)
    box = (slice(0, 64), slice(88, 128))  # where the mark is drawn
    frames = [r.frame(c, h=h, mark=mark, **kw)[box].astype(float) for h in (-1.0, -0.5, 0.0, 0.5, 1.0)]
    # each step of pleasantness is seen, and the ends differ more than neighbours do
    steps = [np.abs(a - b).mean() for a, b in zip(frames, frames[1:])]
    assert min(steps) > 0.4
    assert np.abs(frames[0] - frames[-1]).mean() > max(steps)
    # the mark does not read the intensity or the colour
    same = r.frame((0.3, 0.7, 0.2), h=0.5, mark=mark, presence=0.2, **kw)[box].astype(float)
    assert np.abs(same - frames[3]).max() <= 1.0
    # and with no mark the disc is alone, centred
    none = r.frame(c, h=0.5, mark=0, **kw)
    assert np.abs(none[32, 64].astype(float) - _oklab_to_srgb((0.30 + 0.65 * 0.6, 0.0, 0.0))).max() <= 1.0


def test_the_page_holds_every_look():
    from smell import page

    text = page.html()
    for entry in looks.looks():
        assert f'"id": "{entry["id"]}"' in text
    assert "#version 300 es" in text and "__DATA__" not in text
    assert "</script>" in text and text.count("<script>") == 1
