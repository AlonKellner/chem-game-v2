"""The looks on a page (docs/roadmap/SMELL.md §5): one self-contained HTML file, the candidates' own GLSL in WebGL 2.

The page's shaders are `looks.source(id, es=True)`: the text the offline renderer compiles, with WebGL's first lines.
Its sliders are the canonical channels (colour, harshness, fineness, a second colour), each look reading the ones its
parameters are declared as (`viz/looks.json`), beside the two direct channels, intensity and pleasantness.
"""

from __future__ import annotations

import json
from pathlib import Path

from . import looks

HTML = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smell looks</title>
<style>
:root { --ground: #f4f1ea; --ink: #1f1c19; --soft: #6b655c; --line: #d8d2c6; --panel: #fbf9f4; }
* { box-sizing: border-box; }
body { margin: 0; background: var(--ground); color: var(--ink); font: 14px/1.45 system-ui, sans-serif; }
header { padding: 20px 24px 8px; max-width: 1280px; margin: 0 auto; }
h1 { font-size: 20px; margin: 0 0 4px; font-weight: 650; }
header p { margin: 0; color: var(--soft); max-width: 78ch; }
main { display: grid; grid-template-columns: 300px 1fr; gap: 20px; padding: 12px 24px 32px; max-width: 1280px; margin: 0 auto; }
@media (max-width: 860px) { main { grid-template-columns: 1fr; } }
form { background: var(--panel); border: 1px solid var(--line); border-radius: 10px; padding: 14px 16px; align-self: start; position: sticky; top: 12px; }
fieldset { border: 0; padding: 0; margin: 0 0 14px; }
legend { font-weight: 650; padding: 0; margin-bottom: 6px; }
label { display: grid; grid-template-columns: 112px 1fr 38px; align-items: center; gap: 8px; margin: 3px 0; color: var(--soft); }
label output { font-variant-numeric: tabular-nums; text-align: right; color: var(--ink); }
input[type=range] { width: 100%; accent-color: #5d6b3a; }
.choices { display: flex; flex-wrap: wrap; gap: 6px; }
.choices label { display: inline-flex; gap: 4px; margin: 0; color: var(--ink); }
#grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 14px; }
figure { margin: 0; background: var(--panel); border: 1px solid var(--line); border-radius: 10px; overflow: hidden; }
figure canvas { display: block; width: 100%; aspect-ratio: 2 / 1; }
figcaption { padding: 8px 12px 10px; }
figcaption b { font-weight: 650; }
figcaption span { color: var(--soft); display: block; font-size: 13px; }
.note { color: var(--soft); font-size: 13px; margin: 8px 0 0; }
</style>
</head>
<body>
<header>
<h1>Smell looks: the candidates</h1>
<p>Each look draws one smell. Intensity is the look's opacity (with a ring gauge, if on); pleasantness is the mark
beside it. The other sliders are what a trained mapping will set from the smell's character: a colour, how harsh,
how fine. Nothing here is mapped from a real smell yet.</p>
</header>
<main>
<form id="controls" onsubmit="return false">
<fieldset><legend>Read at a glance</legend>
<label>Intensity <input type="range" id="presence" min="0" max="1" step="0.01" value="0.85"><output></output></label>
<label>Pleasantness <input type="range" id="h" min="-1" max="1" step="0.01" value="0.3"><output></output></label>
</fieldset>
<fieldset><legend>Character (to be learned)</legend>
<label>Lightness <input type="range" id="lightness" min="0" max="1" step="0.01" value="0.7"><output></output></label>
<label>Green to red <input type="range" id="green_red" min="0" max="1" step="0.01" value="0.4"><output></output></label>
<label>Blue to yellow <input type="range" id="blue_yellow" min="0" max="1" step="0.01" value="0.8"><output></output></label>
<label>Harshness <input type="range" id="harshness" min="0" max="1" step="0.01" value="0.3"><output></output></label>
<label>Fineness <input type="range" id="fineness" min="0" max="1" step="0.01" value="0.4"><output></output></label>
</fieldset>
<fieldset><legend>Second colour (the flow alone)</legend>
<label>Lightness <input type="range" id="lightness_2" min="0" max="1" step="0.01" value="0.45"><output></output></label>
<label>Green to red <input type="range" id="green_red_2" min="0" max="1" step="0.01" value="0.7"><output></output></label>
<label>Blue to yellow <input type="range" id="blue_yellow_2" min="0" max="1" step="0.01" value="0.3"><output></output></label>
</fieldset>
<fieldset><legend>Pleasantness mark</legend>
<div class="choices" id="marks"></div>
</fieldset>
<fieldset><legend>Showing</legend>
<div class="choices">
<label><input type="checkbox" id="gauge" checked> gauge</label>
<label><input type="checkbox" id="glyph" checked> as the cursor's glyph</label>
<label><input type="checkbox" id="moving" checked> moving</label>
</div>
<label style="margin-top:8px">Tempo <input type="range" id="tempo" min="0" max="3" step="0.01" value="1"><output></output></label>
<div class="choices" id="grounds" style="margin-top:8px"></div>
</fieldset>
<p class="note">The tempo will follow a compound's volatility. A change of tempo never jumps: the look reads an
integrated phase.</p>
</form>
<div id="grid"></div>
</main>
<script>
const DATA = __DATA__;
const GROUNDS = [["pale wall", [0.85, 0.83, 0.78]], ["dark bench", [0.12, 0.11, 0.10]], ["mid grey", [0.47, 0.47, 0.47]]];
const $ = id => document.getElementById(id);
const state = { mark: 1, ground: 0, phase: 0 };

function choices(host, name, entries, pick) {
  entries.forEach(([text, value], i) => {
    const label = document.createElement("label");
    const input = Object.assign(document.createElement("input"), { type: "radio", name, checked: value === state[name] });
    input.addEventListener("change", () => { state[name] = value; });
    label.append(input, " " + text);
    host.append(label);
  });
}
choices($("marks"), "mark", DATA.marks.map(m => [m.id + " " + m.what.split(":")[0], m.mark]));
choices($("grounds"), "ground", GROUNDS.map((g, i) => [g[0], i]));
for (const input of document.querySelectorAll("label input[type=range]")) {
  const show = () => { input.nextElementSibling.textContent = Number(input.value).toFixed(2); };
  input.addEventListener("input", show); show();
}

function build(look) {
  const figure = document.createElement("figure");
  const canvas = document.createElement("canvas");
  const caption = document.createElement("figcaption");
  caption.innerHTML = "<b>" + look.id + " " + look.name + "</b><span>" + look.what + "</span>";
  figure.append(canvas, caption);
  $("grid").append(figure);
  const gl = canvas.getContext("webgl2", { antialias: false, preserveDrawingBuffer: false });
  if (!gl) { caption.innerHTML += "<span>WebGL 2 is not available here.</span>"; return null; }
  const compile = (type, text) => {
    const shader = gl.createShader(type);
    gl.shaderSource(shader, text); gl.compileShader(shader);
    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(look.id + ": " + gl.getShaderInfoLog(shader));
    return shader;
  };
  const program = gl.createProgram();
  gl.attachShader(program, compile(gl.VERTEX_SHADER, DATA.vertex));
  gl.attachShader(program, compile(gl.FRAGMENT_SHADER, look.source));
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(look.id + ": " + gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const buffer = gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 1, -1, -1, 1, 1, 1]), gl.STATIC_DRAW);
  const corner = gl.getAttribLocation(program, "corner");
  gl.enableVertexAttribArray(corner);
  gl.vertexAttribPointer(corner, 2, gl.FLOAT, false, 0, 0);
  const at = name => gl.getUniformLocation(program, name);
  return { look, canvas, gl, at };
}

const views = [];
for (const look of DATA.looks) {
  try { const view = build(look); if (view) views.push(view); }
  catch (error) { console.error(error); const p = document.createElement("p"); p.className = "note"; p.textContent = String(error); $("grid").append(p); }
}

function draw(view) {
  const { look, canvas, gl, at } = view;
  const ratio = Math.min(window.devicePixelRatio || 1, 2);
  const w = Math.round(canvas.clientWidth * ratio), h = Math.round(canvas.clientHeight * ratio);
  if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
  gl.viewport(0, 0, w, h);
  const params = new Float32Array(8);
  look.channels.forEach(([channel, sense], i) => {
    const v = Number($(channel).value);
    params[i] = sense < 0 ? 1 - v : v;
  });
  gl.uniform2f(at("u_size"), w, h);
  gl.uniform1f(at("u_phase"), state.phase);
  gl.uniform1f(at("u_presence"), Number($("presence").value));
  gl.uniform1fv(at("u_params"), params);
  gl.uniform1f(at("u_h"), Number($("h").value));
  gl.uniform1i(at("u_mark"), state.mark);
  gl.uniform1i(at("u_gauge"), $("gauge").checked ? 1 : 0);
  gl.uniform1i(at("u_mode"), $("glyph").checked ? 1 : 0);
  gl.uniform3fv(at("u_bg"), GROUNDS[state.ground][1]);
  gl.uniform1f(at("u_extent"), 1.5);
  gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
}

let last = performance.now();
function frame(now) {
  const dt = Math.min(0.1, (now - last) / 1000); last = now;
  const still = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  if ($("moving").checked && !still) state.phase += dt * Number($("tempo").value);
  views.forEach(draw);
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);
</script>
</body>
</html>
"""


def html() -> str:
    d = looks.declared()
    data = {
        "vertex": looks.vertex(es=True),
        "looks": [
            {
                "id": entry["id"], "name": entry["name"], "what": entry["what"],
                "channels": [list(c) for c in looks.channels(entry["id"])],
                "source": looks.source(entry["id"], es=True),
            }
            for entry in d["looks"]
        ],
        "marks": d["marks"],
    }  # fmt: skip
    return HTML.replace("__DATA__", json.dumps(data).replace("</", "<\\/"))


def write(path: str) -> Path:
    out = Path(path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(html(), encoding="utf-8")
    return out
