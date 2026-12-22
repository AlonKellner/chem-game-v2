"""The review page (Stage 658; the plan's step 3): one self-contained HTML file in which the user looks over the
smells' looks and says what to change, nothing forced.

Every look on it is drawn in the browser by `viz/bands.glsl` (`shader.py`: the text held to `procedural.py`'s
pictures), at the screen's own pixels, so the page shows what a picture cannot: the motion, the tint's pulse and
its face, any zoom with the edge a pixel wide, a compound with no row at any strength of its alteration, a mixture
at any share, and a made-up scene at three standard levels. Its parts:

  the lab's smells      each row's look, its words, what its sources say, its nearest look to the eye; a verdict
                        (none chosen at first) and a note a row
  the wide table        every distinct words' look, alike words beside each other; a note for any
  the same to the eye   the pairs the eye's stand-in cannot tell apart though their words differ
  mixtures              any two of the lab's smells across their shares
  with no row           the lab's rows as if they had none: its own look, the one given, its relative's
  pleasantness, motion  the tint's pulse and its face, with their design values as sliders
  any zoom              a look over the bench at a zoom, its bands growing, its edge a pixel wide
  how strong            two plumes at three standard levels: the strength shown, as the frame's brightness is

The answers stay in the browser and are saved to a file (`smell_review.json`); `read` says what they hold.
"""

from __future__ import annotations

import base64
import io
import json
from pathlib import Path

import numpy as np

from . import lab, learned, mixture, procedural, shader, tell

FORMAT = "smell-review/1"
LEVELS = (0.2, 0.33, 0.5)  # the three standard room smell levels shown: a smell 10, 100 and 1000 times over its threshold
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
VERDICTS = ("fine", "the words are off", "the look is off")
CHOICES = ("standard_level", "pulse", "speeds", "edge", "go")  # what the page asks; the no-row rule's values are decided (SMELL.md §9, 20)


def _list(a, places: int = 5):
    return np.round(np.asarray(a, dtype=np.float64), places).tolist()


def backdrop(path: str, box: tuple[int, int, int, int] | None = None, wide: int = 1120) -> dict:
    """A picture of the game's bench for the looks to lie over (not committed: read from where it is), cut to
    `box` (left, top, right, bottom) and made `wide` pixels across: a JPEG as a data address, and its size."""
    from PIL import Image

    im = Image.open(path).convert("RGB")
    if box:
        im = im.crop(box)
    if im.size[0] > wide:
        im = im.resize((wide, round(im.size[1] * wide / im.size[0])), Image.LANCZOS)
    held = io.BytesIO()
    im.save(held, "JPEG", quality=88)
    return {"address": "data:image/jpeg;base64," + base64.b64encode(held.getvalue()).decode("ascii"), "size": list(im.size)}


def nearest_to_the_eye(looks: dict, ids: list[str], size: int = 64) -> list[dict]:
    """Each look's nearest other one by the eye's stand-in: by colour (in just-noticeable differences) and by
    form."""
    pics = procedural.glyph(looks["knobs"], looks["colours"], size=size)
    colour = tell.colour_far(tell.heaps(pics)) / tell.JND
    form = tell.form_far(tell.forms(pics))
    out = []
    for i in range(len(ids)):
        c, f = colour[i].copy(), form[i].copy()
        c[i] = f[i] = np.inf
        out.append({"colour": ids[int(c.argmin())], "colour_jnd": round(float(c.min()), 1), "form": ids[int(f.argmin())], "form_far": round(float(f.min()), 3)})
    return out


def data(lab_table: str = "lab_d8", wide_table: str = "wide", behind: dict | None = None, records: str = "bench/smell", made: str = "") -> dict:
    """What the page is given: the rows, their looks' numbers, the shader's text, the design values."""
    doc = lab.load()
    model = learned.found_table(lab_table)
    smells = tell.lab_smells(doc)
    params = model.of(tell.keys(model, smells))
    looks = tell.looks_from(model, params)
    rows = {r["id"]: r for r in doc["rows"]}
    near = nearest_to_the_eye(looks, smells["ids"])
    of_lab = []
    for k, i in enumerate(smells["ids"]):
        r = rows[i]
        of_lab.append({
            "id": i, "group": r["group"], "words": r["words"], "params": _list(params[k]), "knobs": _list(looks["knobs"][k]), "colours": _list(looks["colours"][k]),
            "pleasantness": float(r["pleasantness"]["value"]), "pleasantness_basis": r["pleasantness"].get("basis", ""), "threshold_ppm": float(r["threshold"]["ppm"]),
            "threshold_kind": r["threshold"].get("kind", ""), "threshold_source": r["threshold"].get("source", ""), "irritant": bool(r.get("irritant")), "note": r.get("note", ""),
            "said": [{"text": s.get("text") or s.get("says", ""), "reference": s.get("reference", "")[:160], "address": s.get("address", "")} for s in r.get("said", [])], "nearest": near[k],
        })  # fmt: skip
    others = [{"id": r["id"], "decision": r.get("decision"), "note": r.get("note", "")} for r in doc["rows"] if r.get("decision") != "described"]

    wide = learned.found_table(wide_table)
    of_words = tell.of_words(wide)
    order = tell.alike_beside(of_words["apart"])
    wide_params = wide.of(of_words["ids"])
    of_wide = [{"words": of_words["ids"][i], "params": _list(wide_params[i]), "names": of_words["names"][i], "count": int(of_words["count"][i]),
                "pleasantness": round(float(of_words["pleasantness"][i]), 2), "group": of_words["group"][i]} for i in order]  # fmt: skip
    at = {w["words"]: k for k, w in enumerate(of_wide)}

    same, numbers = [], {}
    for name, path in (("tell", "tell.json"), ("relatives", "relatives_rows.json")):
        p = Path(records) / path
        if p.exists():
            numbers[name] = json.loads(p.read_text(encoding="utf-8"))
    said = {}
    if "tell" in numbers:
        runs = numbers["tell"].get("runs", {})
        run_of = lambda name: runs.get(f"table:{name}:sharp") or runs.get(f"table:{name}")  # noqa: E731  (as the page draws them: an edge a pixel wide, where measured so)
        for key, run in (("lab", run_of(lab_table)), ("wide", run_of(wide_table))):
            if run:
                said[key] = {"d1": run["d1"].get("top1"), "s1": (run.get("s1_lab") or {}).get("words"), "same": (run.get("d2") or {}).get("failures")}
        d2 = (run_of(wide_table) or {}).get("d2") or {}
        same = [{"a": at[f["a"]], "b": at[f["b"]], "smells_apart": f["smells_apart"], "colour_jnd": round(f["colour"] / tell.JND, 2), "form": f["form"]}
                for f in d2.get("failures_farthest", []) if f["a"] in at and f["b"] in at]  # fmt: skip
    if "relatives" in numbers:
        r = numbers["relatives"]
        said["no_row"] = {"with_a_relative": r.get("with_a_relative"), "pictures": r.get("pictures"), "from_its_nearest_relative": r.get("from_its_nearest_relative"), "more": r.get("more")}

    held = tell.held_out(wide)
    ids = [r["id"] for r in held["rows"]]
    where = {i: k for k, i in enumerate(ids)}
    each, each5 = held["each"], held["each5"]
    no_row = []
    for i in smells["ids"]:
        if i not in where:
            continue
        k = where[i]
        j = int(each["first"][k])
        no_row.append({
            "id": i, "alike": round(float(each5["top"][k]), 3), "relative": ids[j], "relative_words": held["rows"][j]["words"],
            "relative_params": _list(held["numbers"][j]), "given_params": _list(each["given"][k]), "strength": tell.ALTERED,
            "pleasantness": [round(float(held["more"][k, 0]), 2), round(float(each5["more"][k, 0]), 2)],
            "threshold_ppm": [float(f"{10 ** held['more'][k, 1]:.3g}"), float(f"{10 ** each5['more'][k, 1]:.3g}")],
        })  # fmt: skip

    psycho = mixture.Psycho()
    oavs = [0.1, 1.0, 10.0, 100.0, 1e3, 1e4, 1e6]
    a, b = of_lab[0], of_lab[min(7, len(of_lab) - 1)]
    check = {
        "row": 0, "size": 64,
        "glyph": base64.b64encode(procedural.glyph(looks["knobs"][:1], looks["colours"][:1], size=64)[0].tobytes()).decode("ascii"),
        "blend": {"a": a["id"], "b": b["id"], "w": 0.35, "params": _list(model.blended(tell.keys(model, smells)[0], tell.keys(model, smells)[min(7, len(of_lab) - 1)], np.array([0.35]))[0])},
        "intensity": {"oav": oavs, "is": _list(mixture.intensity_of(np.array(oavs), psycho), 6)},
    }  # fmt: skip
    names = procedural.KNOBS["bands"]
    return {
        "format": FORMAT, "made": made, "tables": {"lab": lab_table, "wide": wide_table},
        "design": {"period": procedural.PERIOD, "up": procedural.UP, "peak": procedural.PEAK, "face": procedural.FACE, "speeds": list(procedural.SPEEDS), "most": procedural.MOST,
                   "altered": tell.ALTERED, "floor": tell.FLOOR, "dir": 0.15, "cell": 2.0, "levels": list(LEVELS), "wall": list(tell.WALL), "bench": list(tell.BENCH),
                   "psycho": {"detect_slope": psycho.detect_slope, "growth": psycho.growth, "half": psycho.half}},
        "knobs": names, "fixed": {str(names.index(k)): float(v) for k, v in (model.look.fixed or {}).items()},
        "groups": {"foul": "Foul and pungent", "sharp": "Sharp, chemical, solvent", "sweet": "Sweet, minty, pleasant", "game": "The game's own gases and vapours", "classic": "Other classic lab smells"},
        "verdicts": list(VERDICTS), "lab": of_lab, "others": others, "wide": of_wide, "same": same, "no_row": no_row, "said": said, "check": check, "backdrop": behind,
        "shader": {"vertex": shader.vertex(es=True), "fragment": shader.source(es=True)},
    }  # fmt: skip


def html(d: dict) -> str:
    return (Path(__file__).resolve().parent.parent / "viz" / "review.html").read_text(encoding="utf-8").replace("__DATA__", json.dumps(d, ensure_ascii=False).replace("</", "<\\/"))


KNOBS_SAID = [
    "the front colour's lightness", "the front colour, green to red", "the front colour, blue to yellow",
    "the back colour's lightness", "the back colour, green to red", "the back colour, blue to yellow",
    "how many bands: half a band across a glyph to sixteen", "how many teeth along a band (they show with the wiggle or the breakup)",
    "which way the bands run (held at 0.15 in every table: the overlay draws one direction for the whole screen)",
    "how far the middle is turned into a swirl", "how far the teeth swing the bands' edges", "the teeth's shape: blocks, waves, zigzag, thorns",
    "how far the bands are broken across into pieces", "how rough: the bands bent and blotched by a slow noise", "how much of the picture is the front colour",
    "the edge's softness set before the morph: wider where the bands are stretched (0 none, 0.4 about the research's soft pictures, 1 no edge at all)",
    "the edge's softness laid on after the morph: as wide everywhere in the picture (the same scale)",
]  # fmt: skip


def knobs_data(tables: dict | None = None) -> dict:
    """(Stage 659; the user, 2026-12-21: "an interactive panel where I can play with all knobs freely and see their
    visual effects") What the knobs' panel holds: the shader's text and, a kept table a choice, the lab's rows as
    seventeen numbers each (six of colour, the nine knobs, the edge's softness set before the morph and laid on
    after it), with each number's middle over the table's rows (what a number taken out of the model would be)."""
    import torch

    from . import learned

    smells = tell.lab_smells()
    names = learned.PARTS + procedural.KNOBS["bands"] + ["soft before", "soft after"]
    out = {}
    for name, label in (tables or {"lab_d8": "today's table"}).items():
        model = learned.found_table(name)
        if model is None:
            continue
        ids = [i for i in smells["ids"] if i in model.ids]
        rows = model.of(ids)
        with torch.no_grad():
            knobs = model.look.knobs(torch.tensor(rows[:, 6:])).numpy()
        own = knobs.shape[1] - 9
        full = np.concatenate([rows[:, :6], knobs[:, :9], knobs[:, 9:10] if own else np.zeros((len(ids), 1), np.float32),
                               knobs[:, 10:11] if own > 1 else np.zeros((len(ids), 1), np.float32)], axis=1)  # fmt: skip
        out[name] = {"name": name, "label": label, "ids": ids, "rows": [_list(r) for r in full], "middle": _list(np.median(full, axis=0)), "edge": "own" if own else "pixel"}
    return {
        "names": names, "said": KNOBS_SAID, "tables": out, "soft_most": procedural.SOFT_MOST,
        "words": dict(zip(smells["ids"], smells["words"])), "pleasant": {i: round(float(v), 3) for i, v in zip(smells["ids"], smells["pleasantness"])},
        "design": {"period": procedural.PERIOD, "up": procedural.UP, "peak": procedural.PEAK, "face": procedural.FACE, "speeds": list(procedural.SPEEDS), "cell": 2.0},
        "shader": {"vertex": shader.vertex(es=True), "fragment": shader.source(es=True)},
    }  # fmt: skip


def knobs_write(path: str, tables: dict | None = None) -> str:
    out = Path(path)
    out.parent.mkdir(parents=True, exist_ok=True)
    text = (Path(__file__).resolve().parent.parent / "viz" / "knobs.html").read_text(encoding="utf-8")
    out.write_text(text.replace("__DATA__", json.dumps(knobs_data(tables), ensure_ascii=False).replace("</", "<\\/")), encoding="utf-8")
    return str(out)


def write(path: str, **kw) -> str:
    out = Path(path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(html(data(**kw)), encoding="utf-8")
    return str(out)


def selftest(path: str, seconds: int = 90) -> dict:
    """The page opened by a headless Chrome, checking itself: its program compiled, its own arithmetic against
    this module's (a row's colours, a blend, a strength), its glyph against `procedural.glyph`'s bytes, every
    part drawn, and a set of answers as the file it would save. Bounded: the browser is ended after `seconds`."""
    import html as html_text
    import re
    import subprocess
    import tempfile

    with tempfile.TemporaryDirectory() as profile:
        cmd = [CHROME, "--headless=new", "--use-angle=metal", f"--user-data-dir={profile}", "--window-size=1400,1000", "--virtual-time-budget=6000", "--dump-dom",
               f"file://{Path(path).resolve()}#selftest"]  # fmt: skip
        dom = subprocess.run(cmd, capture_output=True, text=True, timeout=seconds, check=False).stdout
    found = re.search(r'<pre id="selftest">(.*?)</pre>', dom, re.S)
    if not found:
        raise RuntimeError("the page did not finish checking itself")
    return json.loads(html_text.unescape(found.group(1)))


def read(doc: dict) -> dict:
    """A saved file of answers as what it says: the rows with a verdict or a note, the choices made (one not made
    is not there: nothing was forced), the notes."""
    if doc.get("format") != FORMAT:
        raise ValueError(f"not a review's answers: its format is {doc.get('format')!r}")

    def held(store: dict) -> dict:
        return {k: v for k, v in (store or {}).items() if (v.get("verdict") or (v.get("note") or "").strip())}

    choices = {k: v for k, v in (doc.get("choices") or {}).items() if k in CHOICES and v not in (None, "", {})}
    return {"made": doc.get("made"), "saved": doc.get("saved"), "rows": held(doc.get("rows")), "wide": held(doc.get("wide")), "pairs": held(doc.get("pairs")),
            "choices": choices, "not_chosen": [k for k in CHOICES if k not in choices], "notes": (doc.get("notes") or "").strip()}  # fmt: skip


def said(v: dict) -> str:
    """`read`'s result in lines, for a person."""
    lines = [f"answers saved {v.get('saved') or '?'} on the page made {v.get('made') or '?'}"]
    for name, title in (("rows", "the lab's rows"), ("wide", "the wide table's words"), ("pairs", "the pairs the same to the eye")):
        lines.append(f"{title}: {len(v[name])} with a verdict or a note")
        for key, got in v[name].items():
            lines.append(f"  {key[:70]}: {got.get('verdict') or '-'}" + (f"  [{got['note'].strip()}]" if (got.get("note") or "").strip() else ""))
    lines.append("choices:")
    for key, got in v["choices"].items():
        lines.append(f"  {key}: {json.dumps(got, ensure_ascii=False)}")
    if v["not_chosen"]:
        lines.append("  not chosen (no preference said): " + ", ".join(v["not_chosen"]))
    if v["notes"]:
        lines.append("notes: " + v["notes"])
    return "\n".join(lines)
