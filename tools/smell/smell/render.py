"""The looks rendered offline, from the same GLSL the page shows (docs/roadmap/SMELL.md §5).

A standalone GL context (no window); a frame comes back as sRGB bytes, top row first. `frame` draws one, `clip` the
frames of an animation, `sheet` a row or a grid of them as one picture.
"""

from __future__ import annotations

import numpy as np

from . import looks

GREY = (0.47, 0.47, 0.47)


class Renderer:
    """One look's program at one frame size."""

    _ctx = None

    def __init__(self, look_id: str, size: tuple[int, int] = (128, 128)):
        import moderngl

        if Renderer._ctx is None:
            Renderer._ctx = moderngl.create_standalone_context()
        ctx = Renderer._ctx
        self.look_id, self.size = look_id, size
        self.prog = ctx.program(vertex_shader=looks.vertex(), fragment_shader=looks.source(look_id))
        quad = ctx.buffer(np.array([-1, -1, 1, -1, -1, 1, 1, 1], dtype="f4").tobytes())
        self.vao = ctx.vertex_array(self.prog, [(quad, "2f", "corner")])
        self.fbo = ctx.simple_framebuffer(size, components=3)

    def _set(self, name: str, value) -> None:
        if name in self.prog:  # a uniform a look does not read is compiled away
            self.prog[name].value = value

    def frame(
        self,
        params,
        phase: float = 0.0,
        presence: float = 1.0,
        h: float = 0.0,
        mark: int = 0,
        gauge: bool = False,
        glyph: bool = False,
        bg: tuple[float, float, float] = GREY,
        extent: float = 1.5,
        to_params=None,
        to_presence: float | None = None,
    ) -> np.ndarray:
        """One frame. With `to_params` (and `to_presence`) a field: the parameters run from `params` at the left
        edge to `to_params` at the right, as the overlay's vary over the screen."""
        import moderngl

        full = np.zeros(looks.P_MAX, dtype="f4")
        full[: len(params)] = np.clip(np.asarray(params, dtype="f4"), 0.0, 1.0)
        if to_params is not None:
            other = np.zeros(looks.P_MAX, dtype="f4")
            other[: len(to_params)] = np.clip(np.asarray(to_params, dtype="f4"), 0.0, 1.0)
            self._set("u_params_b", [float(v) for v in other])
            self._set("u_presence_b", float(presence if to_presence is None else to_presence))
        self._set("u_size", tuple(float(v) for v in self.size))
        self._set("u_phase", float(phase))
        self._set("u_presence", float(presence))
        self._set("u_params", [float(v) for v in full])
        self._set("u_h", float(h))
        self._set("u_mark", int(mark))
        self._set("u_gauge", int(bool(gauge)))
        self._set("u_mode", 2 if to_params is not None else int(bool(glyph)))
        self._set("u_bg", tuple(float(v) for v in bg))
        self._set("u_extent", float(extent))
        self.fbo.use()
        self.vao.render(moderngl.TRIANGLE_STRIP)
        raw = np.frombuffer(self.fbo.read(components=3, alignment=1), dtype=np.uint8)
        return raw.reshape(self.size[1], self.size[0], 3)[::-1].copy()

    def clip(self, params, frames: int = 8, step: float = 0.4, **kw) -> np.ndarray:
        """`frames` frames, the phase advancing by `step` between them."""
        return np.stack([self.frame(params, phase=i * step, **kw) for i in range(frames)])


def cost(look_id: str, size: tuple[int, int] = (1920, 1080), frames: int = 60, seed: int = 0) -> dict:
    """What a look costs the GPU over a whole screen: milliseconds a frame as a field (the overlay: the parameters
    varying across it, the dearest case), each frame finished before the next. The device is this machine's; a
    look's cost beside another's is what is read."""
    import time

    import moderngl

    r = Renderer(look_id, size)
    rng = np.random.default_rng(seed)
    a, b = rng.uniform(0.0, 1.0, (2, looks.width(look_id)))
    r.frame(a, to_params=b)  # the program compiled and warm
    full = np.zeros((2, looks.P_MAX), dtype="f4")
    full[0, : len(a)], full[1, : len(b)] = a, b
    times = []
    for i in range(frames):
        r._set("u_phase", 0.1 * i)
        Renderer._ctx.finish()
        t0 = time.perf_counter()
        r.vao.render(moderngl.TRIANGLE_STRIP)
        Renderer._ctx.finish()
        times.append(time.perf_counter() - t0)
    times = np.sort(np.array(times)) * 1e3
    return {"size": list(size), "median_ms": round(float(np.median(times)), 3), "least_ms": round(float(times[0]), 3)}


def sheet(rows: list[list[np.ndarray]], gap: int = 4, ground: int = 255) -> np.ndarray:
    """Pictures of one size as a grid, a row a list."""
    h, w = rows[0][0].shape[:2]
    cols = max(len(r) for r in rows)
    out = np.full((len(rows) * (h + gap) + gap, cols * (w + gap) + gap, 3), ground, dtype=np.uint8)
    for j, row in enumerate(rows):
        for i, pic in enumerate(row):
            y, x = gap + j * (h + gap), gap + i * (w + gap)
            out[y : y + h, x : x + w] = pic
    return out


def save(picture: np.ndarray, path: str) -> None:
    from PIL import Image

    Image.fromarray(picture).save(path)
