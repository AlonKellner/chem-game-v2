"""The bands as a shader (Stage 658): `viz/bands.glsl`, the text the review page draws in WebGL 2 and this module
draws offline, held to `procedural.py`'s pictures by a test.

The user, 2026-12-21: the look "should support any zoom scale, and have anti-aliasing or something to make sure it's
not pixelated"; "bands growing with the zoom, sharp at every level". A look is a formula (a field cut at a level),
so it is drawn at the screen's own pixels at any zoom: `u_unit` is the zoom, and with `sharp` the edge is the field
over its own slope on the screen, a pixel wide (`procedural.edge`). Nothing is a picture made larger.

Three modes: the cursor's glyph (`procedural.bands_at`), a field of one look (`bands_field`: a swirl a cell, a
face a cell) and a field of two plumes whose looks are mixed by how much of each is there (`mixture.py`'s rule at
every point), its opacity by its strength.
"""

from __future__ import annotations

from functools import lru_cache
from pathlib import Path

import numpy as np

from . import looks, procedural

FILE = Path(__file__).resolve().parent.parent / "viz" / "bands.glsl"


def waves() -> str:
    """The noise's three fields as the shader's constants: each wave's two wave numbers, its phase and its
    strength, from the numbers `procedural._noise` sums."""
    out = []
    for k, (seed, least, most) in enumerate(procedural.NOISES):
        f, a, phase = procedural.waves_of(seed, least, most)
        norm = float(np.sqrt((0.5 / f**2).sum()))
        rows = [f"vec4({2 * np.pi * f[i] * np.cos(a[i]):.9g}, {2 * np.pi * f[i] * np.sin(a[i]):.9g}, {phase[i]:.9g}, {1.0 / f[i] / norm:.9g})" for i in range(len(f))]
        out.append(f"const vec4 W{k + 1}[{len(f)}] = vec4[{len(f)}](\n\t" + ",\n\t".join(rows) + ");\n")
    return "".join(out)


@lru_cache(maxsize=2)
def source(es: bool = False) -> str:
    return (looks.ES if es else looks.GL) + waves() + FILE.read_text(encoding="utf-8")


def vertex(es: bool = False) -> str:
    return looks.vertex(es)


DEFAULTS = {
    "u_centre": (0.0, 0.0), "u_mode": 0, "u_sharp": 0, "u_shift": (0.0, 0.0), "u_pleasant": 0.0, "u_pleasant_b": 0.0, "u_level": 0.0,
    "u_peak": procedural.PEAK, "u_face": 0.0, "u_dir": 0.15, "u_cell": 2.0, "u_plume_a": (0.0, 0.0, 1.0, 0.0), "u_plume_b": (0.0, 0.0, 1.0, 0.0),
    "u_gain": 0.0, "u_alpha": 1.0, "u_soft": 0.0, "u_after": 0.0,
}  # fmt: skip


class Drawn:
    """The shader's program at one picture size, offline (a standalone GL context, no window)."""

    _ctx = None

    def __init__(self, size: tuple[int, int] = (224, 224)):
        import moderngl

        if Drawn._ctx is None:
            Drawn._ctx = moderngl.create_standalone_context()
        ctx = Drawn._ctx
        self.size = size
        self.prog = ctx.program(vertex_shader=vertex(), fragment_shader=source())
        quad = ctx.buffer(np.array([-1, -1, 1, -1, -1, 1, 1, 1], dtype="f4").tobytes())
        self.vao = ctx.vertex_array(self.prog, [(quad, "2f", "corner")])
        self.fbo = ctx.simple_framebuffer(size, components=4)

    def frame(self, knobs, colours, unit: float | None = None, knobs_b=None, colours_b=None, **uniforms) -> np.ndarray:
        """One picture (h, w, 4) of bytes, top row first: the look of `knobs` (9) between `colours` (2, 3: the
        background's, the foreground's), `unit` pixels a unit of the look (none: a glyph that fills the picture's
        height); the other uniforms by their names (`DEFAULTS`)."""
        import moderngl

        values = dict(DEFAULTS) | uniforms
        values["u_res"] = tuple(float(v) for v in self.size)
        values["u_unit"] = float(self.size[1] / 2.0 if unit is None else unit)
        values["u_a"] = [float(v) for v in knobs]
        values["u_b"] = [float(v) for v in (knobs if knobs_b is None else knobs_b)]
        for name, c in (("u_a", colours), ("u_b", colours if colours_b is None else colours_b)):
            values[name + "_bg"], values[name + "_fg"] = tuple(float(v) for v in c[0]), tuple(float(v) for v in c[1])
        for name, v in values.items():
            if name in self.prog:  # a uniform no mode reads is compiled away
                self.prog[name].value = v if isinstance(v, (int, float, list)) else tuple(v)
        self.fbo.use()
        self.fbo.clear(0.0, 0.0, 0.0, 0.0)
        self.vao.render(moderngl.TRIANGLE_STRIP)
        raw = np.frombuffer(self.fbo.read(components=4, alignment=1), dtype=np.uint8)
        return raw.reshape(self.size[1], self.size[0], 4)[::-1].copy()


def glyph(q, colours, pleasantness=None, shift=None, size: int = procedural.SIZE, level: float = 1.0, sharp: bool = False) -> np.ndarray:
    """`procedural.glyph` by the shader: pictures (n, size, size, 3) of bytes."""
    d = Drawn((size, size))
    out = []
    for i in range(len(q)):
        more = {} if pleasantness is None else {"u_pleasant": float(pleasantness[i]), "u_level": float(level), "u_face": procedural.FACE}
        out.append(d.frame(q[i], colours[i], u_shift=(0.0, 0.0) if shift is None else tuple(float(v) for v in shift[i]), u_sharp=int(sharp), **more)[..., :3])
    return np.stack(out)
