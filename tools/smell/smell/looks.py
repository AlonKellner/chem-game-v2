"""The candidate looks as their GLSL text (docs/roadmap/SMELL.md §5; tools/smell/viz/).

One text serves the offline renderer (desktop GL) and the page (WebGL 2): only the first line and the precision
statements differ. `source(look_id, es)` is a whole fragment shader: the shared helpers, one look, the marks and the
frame that shows them.
"""

from __future__ import annotations

import json
from functools import lru_cache
from pathlib import Path

VIZ = Path(__file__).resolve().parent.parent / "viz"
P_MAX = 8
GL = "#version 410 core\n"
ES = "#version 300 es\nprecision highp float;\nprecision highp int;\n"
VERTEX = "in vec2 corner;\nvoid main() {\n\tgl_Position = vec4(corner, 0.0, 1.0);\n}\n"


@lru_cache(maxsize=1)
def declared() -> dict:
    return json.loads((VIZ / "looks.json").read_text(encoding="utf-8"))


def looks() -> list[dict]:
    return declared()["looks"]


def look(look_id: str) -> dict:
    for entry in looks():
        if entry["id"] == look_id:
            return entry
    raise KeyError(look_id)


def width(look_id: str) -> int:
    """How many parameters a look reads."""
    return len(look(look_id)["params"])


def channels(look_id: str) -> list[tuple[str, int]]:
    """Each parameter's canonical channel and its sense: -1 where the parameter falls as the channel rises."""
    return [(p[1], p[2] if len(p) > 2 else 1) for p in look(look_id)["params"]]


def _text(name: str) -> str:
    return (VIZ / name).read_text(encoding="utf-8")


def source(look_id: str, es: bool = False) -> str:
    parts = [ES if es else GL, _text("common.glsl"), _text(look(look_id)["file"]), _text("marks.glsl"), _text("frame.glsl")]
    return "\n".join(parts)


def vertex(es: bool = False) -> str:
    return (ES if es else GL) + VERTEX


def _linear(lab):
    import numpy as np

    l_ = (lab[:, 0] + 0.3963377774 * lab[:, 1] + 0.2158037573 * lab[:, 2]) ** 3
    m_ = (lab[:, 0] - 0.1055613458 * lab[:, 1] - 0.0638541728 * lab[:, 2]) ** 3
    s_ = (lab[:, 0] - 0.0894841775 * lab[:, 1] - 1.2914855480 * lab[:, 2]) ** 3
    return np.stack([
        4.0767416621 * l_ - 3.3077115913 * m_ + 0.2309699292 * s_,
        -1.2684380046 * l_ + 2.6097574011 * m_ - 0.3413193965 * s_,
        -0.0041960863 * l_ - 0.7034186147 * m_ + 1.7076147010 * s_,
    ], axis=1)  # fmt: skip


def colour_lab(c):
    """The three colour parameters (n, 3) as the OKLab colour shown: viz/common.glsl's colour_lab, step for step
    (the chroma a share of what the screen shows at that lightness and hue, found by its nine halvings)."""
    import numpy as np

    c = np.atleast_2d(np.asarray(c, dtype=np.float64))
    lightness = 0.30 + 0.65 * c[:, 0]
    d = c[:, 1:3] * 2.0 - 1.0
    share = np.abs(d).max(axis=1)
    norm = np.maximum(np.linalg.norm(d, axis=1), 1e-12)
    unit = d / norm[:, None]
    lo, hi = np.zeros(len(c)), np.full(len(c), 0.4)
    for _ in range(9):
        mid = 0.5 * (lo + hi)
        lin = _linear(np.column_stack([lightness, unit * mid[:, None]]))
        ok = (lin >= -0.0005).all(axis=1) & (lin <= 1.0005).all(axis=1)
        lo, hi = np.where(ok, mid, lo), np.where(ok, hi, mid)
    chroma = np.where(share < 1e-4, 0.0, lo * share)
    return np.column_stack([lightness, unit * chroma[:, None]])


def oklab_of_srgb(rgb):
    """sRGB (n, 3) in 0 to 1 as OKLab."""
    import numpy as np

    rgb = np.atleast_2d(np.asarray(rgb, dtype=np.float64))
    lin = np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055) ** 2.4)
    l_ = np.cbrt(0.4122214708 * lin[:, 0] + 0.5363325363 * lin[:, 1] + 0.0514459929 * lin[:, 2])
    m_ = np.cbrt(0.2119034982 * lin[:, 0] + 0.6806995451 * lin[:, 1] + 0.1073969566 * lin[:, 2])
    s_ = np.cbrt(0.0883024619 * lin[:, 0] + 0.2817188376 * lin[:, 1] + 0.6299787005 * lin[:, 2])
    return np.stack([
        0.2104542553 * l_ + 0.7936177850 * m_ - 0.0040720468 * s_,
        1.9779984951 * l_ - 2.4285922050 * m_ + 0.4505937099 * s_,
        0.0259040371 * l_ + 0.7827717662 * m_ - 0.8086757660 * s_,
    ], axis=1)  # fmt: skip


def colour_params(lab):
    """`colour_lab` the other way: an OKLab colour (n, 3) as the three colour parameters that show it (a colour
    lighter, darker or more vivid than the parameters reach is the nearest they do)."""
    import numpy as np

    lab = np.atleast_2d(np.asarray(lab, dtype=np.float64))
    c0 = np.clip((lab[:, 0] - 0.30) / 0.65, 0.0, 1.0)
    lightness = 0.30 + 0.65 * c0
    chroma = np.linalg.norm(lab[:, 1:], axis=1)
    unit = lab[:, 1:] / np.maximum(chroma, 1e-12)[:, None]
    lo, hi = np.zeros(len(lab)), np.full(len(lab), 0.4)
    for _ in range(9):
        mid = 0.5 * (lo + hi)
        lin = _linear(np.column_stack([lightness, unit * mid[:, None]]))
        ok = (lin >= -0.0005).all(axis=1) & (lin <= 1.0005).all(axis=1)
        lo, hi = np.where(ok, mid, lo), np.where(ok, hi, mid)
    share = np.where(chroma < 1e-6, 0.0, np.clip(chroma / np.maximum(lo, 1e-6), 0.0, 1.0))
    d = unit * (share / np.maximum(np.abs(unit).max(axis=1), 1e-12))[:, None]
    return np.column_stack([c0, 0.5 + 0.5 * d[:, 0], 0.5 + 0.5 * d[:, 1]])
