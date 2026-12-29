"""(Stage 1747, the rendering guard's phase 1) What the fast frame (native/game/shader/fast_frame.glsl) costs this
machine's GPU over a whole 1080p screen: its program compiled (ms), then milliseconds a frame (each finished before the
next), at K bands, over a bench of N vessels of four layers each. The device is this machine's, through OpenGL (on macOS
4.1 core over Metal: Godot's Compatibility renderer's way to the GPU); the source as WebGL 2 reads it is checked by
glslangValidator as GLSL ES 3.00 first.

    python -I tools/guard/fast_cost.py [--bands 4,8,16] [--bodies 12,32] [--frames 120] [--json FILE]
(run under tools/slots.py gpu, with the smell venv's python: it has moderngl)
"""

import argparse
import json
import os
import subprocess
import sys
import tempfile
import time

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SOURCE = os.path.join(ROOT, "native/game/shader/fast_frame.glsl")
W, H = 1920, 1080
VERTEX = """#version 330
in vec2 at;
void main() { gl_Position = vec4(at, 0.0, 1.0); }
"""


def es_checked(k: int) -> bool:
    with tempfile.NamedTemporaryFile("w", suffix=".frag", delete=False) as f:
        f.write(f"#version 300 es\n#define K {k}\n" + open(SOURCE).read())
        path = f.name
    try:
        r = subprocess.run(["glslangValidator", "-S", "frag", path], capture_output=True, text=True)
        return r.returncode == 0
    finally:
        os.unlink(path)


def table(k: int, bodies: int, seed: int = 0) -> np.ndarray:
    """N vessels across the bench, back to front, each 4 layers; their outlines a beaker's and a flask's; every third turned
    (a pour's tilt), its liquid level along the room's up in its own frame."""
    rng = np.random.default_rng(seed)
    lt = 1 + k // 4
    width = 17 + 8 * lt
    t = np.zeros((bodies + 1, width, 4), dtype="f4")
    t[0, 0, 0] = bodies
    for b in range(bodies):
        w, h = rng.uniform(80, 220), rng.uniform(160, 420)
        x, y = rng.uniform(0, W - w), rng.uniform(H * 0.3, H - h)
        angle = rng.uniform(0.3, 1.5) if b % 3 == 2 else 0.0
        row = t[b + 1]
        grow = h * np.sin(angle) / 2
        row[0] = (x - grow, y - grow, w + 2 * grow, h + 2 * grow)
        row[1] = (x + w / 2, rng.uniform(20, 60), 1.0 if b % 7 == 6 else 0.0, 4)
        reach = np.full(32, w / 2, dtype="f4")
        if b % 2:
            reach[20:] = np.linspace(w / 2, w * 0.12, 12)  # a flask's neck, at its top
        row[2:10] = reach.reshape(8, 4)
        row[10:13] = rng.uniform(0.0, 0.2, (3, 4))
        row[13] = (*rng.uniform(0.0, 0.2, 3), 0.15)
        row[14] = (x + w / 2, y + h / 2, np.cos(angle), np.sin(angle))
        row[15] = (-np.sin(angle), np.cos(angle), 4.0, y + h)
        row[16] = (y, h, 0.0, 0.0)
        for l in range(4):
            lo = h * (0.05 + 0.12 * l)
            row[17 + l * lt] = (lo, lo + h * 0.12, rng.uniform(0, 0.2), 0.0)
            row[17 + l * lt + 1 : 17 + (l + 1) * lt] = rng.uniform(0.0, 3.0, (lt - 1, 4))
    return t


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--bands", default="4,8,16")
    ap.add_argument("--bodies", default="12,32")
    ap.add_argument("--frames", type=int, default=120)
    ap.add_argument("--json")
    a = ap.parse_args()
    import moderngl

    ctx = moderngl.create_standalone_context()
    fbo = ctx.framebuffer(color_attachments=[ctx.texture((W, H), 4, dtype="f1")])
    fbo.use()
    quad = ctx.buffer(np.array([-1, -1, 1, -1, -1, 1, 1, 1], dtype="f4").tobytes())
    rows = []
    print(f"fast_cost: {ctx.info['GL_RENDERER']}, {ctx.info['GL_VERSION']}")
    for k in [int(v) for v in a.bands.split(",")]:
        es = es_checked(k)
        text = open(SOURCE).read()
        t0 = time.perf_counter()
        prog = ctx.program(vertex_shader=VERTEX, fragment_shader=f"#version 330\n#define K {k}\n" + text)
        vao = ctx.vertex_array(prog, [(quad, "2f", "at")])
        vao.render(moderngl.TRIANGLE_STRIP)
        ctx.finish()
        compile_ms = (time.perf_counter() - t0) * 1e3
        wall = ctx.texture((W * k // 4, H), 4, data=np.random.default_rng(1).uniform(0.2, 0.9, (H, W * k // 4, 4)).astype("f4").tobytes(), dtype="f4")
        wall.filter = (moderngl.NEAREST, moderngl.NEAREST)
        prog["u_wall"] = 1
        prog["u_table"] = 0
        prog["u_exposure"] = 1.0
        prog["u_weight"].write(np.full((k, 3), 1.0 / k, dtype="f4").tobytes())
        for n in [int(v) for v in a.bodies.split(",")]:
            tb = table(k, n)
            tex = ctx.texture((tb.shape[1], tb.shape[0]), 4, data=tb.tobytes(), dtype="f4")
            tex.filter = (moderngl.NEAREST, moderngl.NEAREST)
            tex.use(0)
            wall.use(1)
            vao.render(moderngl.TRIANGLE_STRIP)
            ctx.finish()
            times = []
            for _ in range(a.frames):
                ctx.finish()
                t0 = time.perf_counter()
                vao.render(moderngl.TRIANGLE_STRIP)
                ctx.finish()
                times.append(time.perf_counter() - t0)
            ms = np.sort(np.array(times)) * 1e3
            row = {"bands": k, "bodies": n, "es300": es, "compile_ms": round(compile_ms, 1), "median_ms": round(float(np.median(ms)), 3),
                   "p95_ms": round(float(ms[int(0.95 * (len(ms) - 1))]), 3), "least_ms": round(float(ms[0]), 3), "table_bytes": int(tb.nbytes)}
            rows.append(row)
            print(f"fast_cost K={k} bodies={n}: compile {row['compile_ms']} ms; {row['median_ms']} ms a frame (p95 {row['p95_ms']}, least {row['least_ms']}); "
                  f"table {row['table_bytes']} bytes; GLSL ES 3.00 {'valid' if es else 'NOT valid'}")
            tex.release()
        wall.release()
    if a.json:
        with open(a.json, "w") as f:
            json.dump({"renderer": ctx.info["GL_RENDERER"], "rows": rows}, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
