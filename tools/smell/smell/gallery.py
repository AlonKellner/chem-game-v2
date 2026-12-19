"""The blind gallery (docs/roadmap/SMELL.md §7, E11): `make smell-gallery` writes build/smell/gallery.html.

One page, the finalists' own GLSL in WebGL 2, their names hidden behind letters dealt by the page's seed. Five parts:
(1) a smell's words and two pictures by one candidate, one of them another smell's: which fits? (how readable a
candidate is); (2) a smell by two candidates: which shows it better? (3) at a glance: which is stronger, which more
pleasant, by mark and by gauge; (4) the lab panel side by side; (5) strips: a smell growing stronger, one smell
mixing into another. Every choice is kept in the browser and saved as a file that `run.py verdict` ranks.
"""

from __future__ import annotations

import json
from pathlib import Path

from . import final, looks

PAGE = r"""<!doctype html><html lang="en"><head><meta charset="utf-8"><title>Smell looks: the blind gallery</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
:root{--ink:#1f1d1a;--soft:#5b564d;--line:#ddd7ca;--paper:#f4f1ea;--card:#fbf9f4;--go:#5d6b3a}
body{font:15px/1.5 system-ui,sans-serif;margin:0;background:var(--paper);color:var(--ink)}
main{max-width:1320px;margin:0 auto;padding:22px 18px 60px}
h1{font-size:20px;margin:0 0 4px}p{color:var(--soft);max-width:760px;margin:6px 0}
nav{display:flex;gap:6px;flex-wrap:wrap;margin:14px 0}
nav button,.act{font:inherit;padding:6px 12px;border:1px solid var(--line);background:var(--card);border-radius:8px;cursor:pointer;color:var(--ink)}
nav button[aria-pressed=true]{background:var(--ink);color:#fff;border-color:var(--ink)}
.act{background:var(--go);color:#fff;border-color:var(--go)}
section{display:none}section.on{display:block}
.ask{font-size:17px;margin:14px 0 4px}.words{font-size:19px;font-weight:600;margin:2px 0 12px}
.pair{display:flex;gap:18px;flex-wrap:wrap}
.pick{border:2px solid var(--line);border-radius:12px;padding:8px;background:var(--card);cursor:pointer}
.pick:hover,.pick:focus{border-color:var(--go);outline:none}
canvas{display:block;border-radius:8px}
.count{color:var(--soft);font-size:13px;margin-top:10px}
table{border-collapse:collapse}td,th{padding:3px 5px;text-align:center;font-size:12px;color:var(--soft)}th.l,td.l{text-align:left;white-space:nowrap}
.strip{display:flex;gap:4px;align-items:center;margin:4px 0}.strip b{width:22px}
label{margin-right:12px;color:var(--soft)}
</style></head><body><main>
<h1>Smell looks: the blind gallery</h1>
<p>Each candidate is a look and a way of mapping a smell to it. Their names are hidden behind letters. Choose by eye; there are no right answers in parts 2, 4 and 5. Your choices stay in this browser until you save them.</p>
<nav id="nav"></nav>
<section id="s1"><div class="ask">Which picture is this smell?</div><div class="words" id="w1"></div><div class="pair" id="p1"></div><div class="count" id="c1"></div></section>
<section id="s2"><div class="ask">Which shows this smell better?</div><div class="words" id="w2"></div><div class="pair" id="p2"></div><div class="count" id="c2"></div></section>
<section id="s3"><div class="ask" id="q3"></div><div class="pair" id="p3"></div><div class="count" id="c3"></div></section>
<section id="s4"><p>The lab panel by every candidate (a column each). An odourless gas shows nothing.
<label><input type="checkbox" id="read"> as read from the structure alone (a compound never seen)</label>
<label>mark <select id="mark4"><option value="1">a face</option><option value="2">a nose</option><option value="3">a face whose nose wrinkles</option><option value="0">none</option></select></label>
<label><input type="checkbox" id="dark"> dark bench</label></p>
<div id="t4"></div><p>Which column do you like best? <span id="f4"></span></p></section>
<section id="s5"><p>One smell growing stronger, then one smell mixing into another, by every candidate. Which row changes most evenly and stays readable?</p><div id="t5"></div><p><button class="act" id="n5">another pair</button></p></section>
<section id="s6"><p id="tally"></p><p><button class="act" id="save">save my choices as a file</button> <button class="act" id="clear" style="background:#8a4a3a;border-color:#8a4a3a">start again</button></p>
<p>Then: <code>make smell-verdict FILE=&lt;the saved file&gt;</code> ranks the candidates and shows which letter was which.</p></section>
</main>
<script>
const DATA = __DATA__;
const KEY = "smell-gallery-1";
const store = JSON.parse(localStorage.getItem(KEY) || "null") || { format: "smell-verdict/1", seed: Math.floor(Math.random() * 1e9), choices: [] };
const keep = () => localStorage.setItem(KEY, JSON.stringify(store));
function rng(seed) { let a = seed >>> 0; return () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; }
const rand = rng(store.seed + store.choices.length * 7919);
const pickOf = list => list[Math.floor(rand() * list.length)];
// the candidates' letters, dealt by the seed
const order = DATA.finalists.map((c, i) => i); { const r = rng(store.seed); for (let i = order.length - 1; i > 0; i--) { const j = Math.floor(r() * (i + 1)); [order[i], order[j]] = [order[j], order[i]]; } }
const letter = i => String.fromCharCode(65 + order.indexOf(i));
store.key = Object.fromEntries(DATA.finalists.map((c, i) => [letter(i), c]));
const told = DATA.smells.map((s, i) => i).filter(i => DATA.smells[i].described && !DATA.smells[i].odourless);
const short = text => text.split(/[;.]/)[0].split(",").slice(0, 6).join(", ");

// one hidden WebGL canvas draws every tile; a tile is a 2D canvas it is copied to
const glc = document.createElement("canvas"); const gl = glc.getContext("webgl2", { antialias: false, preserveDrawingBuffer: true });
const progs = {};
if (gl) for (const [id, text] of Object.entries(DATA.sources)) {
  const sh = (type, src) => { const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(id + ": " + gl.getShaderInfoLog(s)); return s; };
  const p = gl.createProgram(); gl.attachShader(p, sh(gl.VERTEX_SHADER, DATA.vertex)); gl.attachShader(p, sh(gl.FRAGMENT_SHADER, text)); gl.bindAttribLocation(p, 0, "corner"); gl.linkProgram(p);
  progs[id] = { p, at: {} };
}
if (gl) { const b = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 1, -1, -1, 1, 1, 1]), gl.STATIC_DRAW); gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0); }
let tiles = [], phase = 0;
function tile(host, w, h, spec) {
  const c = document.createElement("canvas"); c.width = w; c.height = h; c.style.width = w / 2 + "px"; c.style.height = h / 2 + "px";
  host.append(c); tiles.push({ c, ctx: c.getContext("2d"), spec }); return c;
}
function paint(t) {
  const s = typeof t.spec === "function" ? t.spec() : t.spec, look = s.cand.split(":")[0], g = progs[look];
  const w = t.c.width, h = t.c.height; if (glc.width < w) glc.width = w; if (glc.height < h) glc.height = h;
  gl.viewport(0, 0, w, h); gl.useProgram(g.p);
  const at = n => g.at[n] ?? (g.at[n] = gl.getUniformLocation(g.p, n));
  const params = new Float32Array(8); params.set(s.params);
  gl.uniform2f(at("u_size"), w, h); gl.uniform1f(at("u_phase"), phase); gl.uniform1f(at("u_presence"), s.presence ?? 0.9);
  gl.uniform1fv(at("u_params"), params); gl.uniform1f(at("u_h"), s.h ?? 0); gl.uniform1i(at("u_mark"), s.mark ?? 0);
  gl.uniform1i(at("u_gauge"), s.gauge ? 1 : 0); gl.uniform1i(at("u_mode"), s.glyph ? 1 : 0);
  gl.uniform3fv(at("u_bg"), s.dark ? [0.12, 0.11, 0.10] : [0.85, 0.83, 0.78]); gl.uniform1f(at("u_extent"), 1.5);
  gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
  t.ctx.drawImage(glc, 0, glc.height - h, w, h, 0, 0, w, h);
}
let last = performance.now();
function frame(now) { const dt = Math.min(0.1, (now - last) / 1000); last = now; if (!matchMedia("(prefers-reduced-motion: reduce)").matches) phase += dt; if (gl) tiles.forEach(paint); requestAnimationFrame(frame); }
requestAnimationFrame(frame);

const $ = id => document.getElementById(id);
const count = n => store.choices.filter(c => c.part === n).length;
function choose(host, specs, done) {
  host.replaceChildren();
  specs.forEach((spec, k) => { const b = document.createElement("div"); b.className = "pick"; b.tabIndex = 0; tile(b, spec.glyph ? 640 : 400, spec.glyph ? 320 : 400, spec);
    const go = () => done(k); b.addEventListener("click", go); b.addEventListener("keydown", e => { if (e.key === "Enter" || e.key === " ") go(); }); host.append(b); });
}
const parts = {
  1() { // a candidate's own picture of the smell against its picture of another
    const cand = pickOf(DATA.finalists), a = pickOf(told); let b = pickOf(told); while (b === a) b = pickOf(told);
    const first = rand() < 0.5, pair = first ? [a, b] : [b, a];
    $("w1").textContent = DATA.smells[a].name + ": " + short(DATA.smells[a].words);
    choose($("p1"), pair.map(i => ({ cand, params: DATA.params[cand][i] })), k => { store.choices.push({ part: 1, cand, smell: DATA.smells[a].name, other: DATA.smells[b].name, right: pair[k] === a }); keep(); show(1); });
    $("c1").textContent = count(1) + " chosen (40 is plenty)";
  },
  2() { // one smell by two candidates
    const a = pickOf(DATA.finalists); let b = pickOf(DATA.finalists); while (b === a) b = pickOf(DATA.finalists); const i = pickOf(told);
    $("w2").textContent = DATA.smells[i].name + ": " + short(DATA.smells[i].words);
    choose($("p2"), [a, b].map(cand => ({ cand, params: DATA.params[cand][i] })), k => { store.choices.push({ part: 2, a, b, smell: DATA.smells[i].name, pick: [a, b][k] }); keep(); show(2); });
    $("c2").textContent = count(2) + " chosen (60 is plenty)";
  },
  3() { // which is stronger, which more pleasant: by mark, by gauge
    const strength = rand() < 0.5, cand = pickOf(DATA.finalists.filter(c => !c.endsWith("M0r"))), mark = strength ? pickOf([1, 2, 3]) : pickOf([1, 2, 3, 0]), gauge = rand() < 0.5;
    const i = pickOf(told), base = 0.15 + rand() * 0.6, step = pickOf([0.1, 0.2, 0.3]), h0 = -0.9 + rand() * 1.4, hs = pickOf([0.2, 0.4, 0.6]);
    const first = rand() < 0.5, hi = first ? 0 : 1;
    const params = j => { const p = DATA.params[cand][i].slice(); if (mark === 0 && !strength) p[0] = Math.min(1, Math.max(0, 0.5 + 0.45 * (j === hi ? h0 + hs : h0))); return p; };
    $("q3").textContent = strength ? "Which smell is stronger?" : "Which smell is more pleasant?";
    choose($("p3"), [0, 1].map(j => ({ cand, glyph: true, mark, gauge, params: params(j), presence: strength ? (j === hi ? base + step : base) : 0.8, h: strength ? 0.2 : (j === hi ? h0 + hs : h0) })),
      k => { store.choices.push({ part: 3, ask: strength ? "stronger" : "pleasant", mark, gauge, step: strength ? step : hs, right: k === hi }); keep(); show(3); });
    $("c3").textContent = count(3) + " chosen (60 is plenty)";
  },
  4() {
    const host = $("t4"), table = document.createElement("table"), read = () => $("read").checked;
    const head = table.insertRow(); head.insertCell();
    DATA.finalists.forEach((c, i) => { const th = document.createElement("th"); th.textContent = letter(i); head.append(th); });
    DATA.smells.forEach((s, i) => { const row = table.insertRow(); const name = row.insertCell(); name.className = "l"; name.textContent = s.name; name.title = s.words;
      DATA.finalists.forEach(cand => tile(row.insertCell(), 248, 124, () => ({ cand, glyph: true, mark: s.odourless ? 0 : Number($("mark4").value), dark: $("dark").checked, h: s.h, presence: s.odourless ? 0 : 0.85, params: (read() ? DATA.params_read : DATA.params)[cand][i] }))); });
    host.replaceChildren(table);
    const f = $("f4"); f.replaceChildren();
    DATA.finalists.forEach((cand, i) => { const b = document.createElement("button"); b.className = "act"; b.style.marginRight = "4px"; b.textContent = letter(i);
      b.addEventListener("click", () => { store.choices.push({ part: 4, pick: cand, read: read() }); keep(); b.textContent = letter(i) + " ✓"; }); f.append(b); });
  },
  5() {
    const host = $("t5"); host.replaceChildren(); const n = Number(host.dataset.n || 0), pair = DATA.pairs[n % DATA.pairs.length], a = DATA.smells[pair[0]], b = DATA.smells[pair[1]];
    const title = document.createElement("p"); title.innerHTML = "<b>" + a.name + "</b> growing stronger, then mixing into <b>" + b.name + "</b>"; host.append(title);
    DATA.finalists.forEach((cand, i) => { const row = document.createElement("div"); row.className = "strip"; const l = document.createElement("b"); l.textContent = letter(i); row.append(l);
      [0.1, 0.25, 0.45, 0.7, 1].forEach(presence => tile(row, 150, 150, { cand, presence, params: DATA.mixes[cand][n % DATA.pairs.length][0] }));
      const gap = document.createElement("span"); gap.style.width = "14px"; row.append(gap);
      DATA.mixes[cand][n % DATA.pairs.length].forEach(params => tile(row, 150, 150, { cand, params }));
      const pick = document.createElement("button"); pick.className = "act"; pick.textContent = "this one"; pick.addEventListener("click", () => { store.choices.push({ part: 5, pick: cand, pair: [a.name, b.name] }); keep(); pick.textContent = "✓"; }); row.append(pick);
      host.append(row); });
  },
  6() { $("tally").textContent = [1, 2, 3, 4, 5].map(n => "part " + n + ": " + count(n)).join("; ") + " choices kept."; },
};
function show(n) { tiles = []; for (let k = 1; k <= 6; k++) { $("s" + k).classList.toggle("on", k === n); $("b" + k).setAttribute("aria-pressed", String(k === n)); } parts[n](); }
["1 Which fits?", "2 Which is better?", "3 At a glance", "4 The lab panel", "5 Strips", "Save"].forEach((text, k) => { const b = document.createElement("button"); b.id = "b" + (k + 1); b.textContent = text; b.addEventListener("click", () => show(k + 1)); $("nav").append(b); });
$("n5").addEventListener("click", () => { $("t5").dataset.n = Number($("t5").dataset.n || 0) + 1; show(5); });
$("save").addEventListener("click", () => { const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([JSON.stringify(store, null, 1)], { type: "application/json" })); a.download = "smell-verdict.json"; a.click(); });
$("clear").addEventListener("click", () => { if (confirm("Forget every choice made here?")) { localStorage.removeItem(KEY); location.reload(); } });
if (!gl) document.querySelector("main").insertAdjacentHTML("afterbegin", "<p><b>WebGL 2 is not available in this browser.</b></p>");
show(Math.min(6, Math.max(1, Number(location.hash.slice(1)) || 1)));
if (location.hash === "#selftest") { // the page walks itself: some choices in every part, and whether anything was drawn
  store.choices = [];
  const drawn = {};
  for (const n of [1, 2, 3]) for (let k = 0; k < 4; k++) { show(n); if (gl) { tiles.forEach(paint); const t = tiles[0], d = t.ctx.getImageData(0, 0, t.c.width, t.c.height).data; const seen = new Set(); for (let i = 0; i < d.length; i += 4 * 97) seen.add(d[i] << 16 | d[i + 1] << 8 | d[i + 2]); drawn[n] = Math.max(drawn[n] || 0, seen.size); } document.querySelector("#p" + n + " .pick").click(); }
  show(4); document.querySelector("#f4 button").click(); const panel = tiles.length;
  show(5); document.querySelector("#t5 .strip button").click(); const strips = tiles.length;
  show(6);
  const pre = document.createElement("pre"); pre.id = "selftest"; pre.textContent = JSON.stringify({ store, drawn, panel, strips, programs: Object.keys(progs).length }); document.body.append(pre);
}
</script></body></html>
"""


def html() -> str:
    d = final.shown()
    used = sorted({c.split(":")[0] for c in d["finalists"]})
    data = {
        "finalists": d["finalists"], "smells": d["smells"], "pairs": d["pairs"], "params": d["params"], "params_read": d["params_read"],
        "mixes": d["mixes"], "vertex": looks.vertex(es=True), "sources": {look_id: looks.source(look_id, es=True) for look_id in used},
    }  # fmt: skip
    return PAGE.replace("__DATA__", json.dumps(data).replace("</", "<\\/"))


CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"


def selftest(path: str, seconds: int = 60) -> dict:
    """The page opened by a headless Chrome, walking itself through every part; what it chose, read by the verdict.
    Bounded: the browser is ended after `seconds`."""
    import re
    import subprocess
    import tempfile

    from . import verdict

    with tempfile.TemporaryDirectory() as profile:
        cmd = [CHROME, "--headless=new", "--use-angle=metal", f"--user-data-dir={profile}", "--virtual-time-budget=4000", "--dump-dom", f"file://{Path(path).resolve()}#selftest"]
        dom = subprocess.run(cmd, capture_output=True, text=True, timeout=seconds, check=False).stdout
    found = re.search(r'<pre id="selftest">(.*?)</pre>', dom, re.S)
    if not found:
        raise RuntimeError("the page did not finish its walk")
    import html as html_text

    doc = json.loads(html_text.unescape(found.group(1)))
    v = verdict.read(doc["store"])
    return {"choices": v["choices"], "drawn": doc["drawn"], "panel_tiles": doc["panel"], "strip_tiles": doc["strips"], "programs": doc["programs"],
            "parts": dict(sorted(__import__("collections").Counter(c["part"] for c in doc["store"]["choices"]).items())), "letters": len(doc["store"]["key"])}  # fmt: skip


def write(path: str) -> str:
    out = Path(path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(html(), encoding="utf-8")
    return str(out)
