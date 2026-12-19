"""An independent judge (docs/roadmap/SMELL.md §7, E6 and E10): Claude, shown pictures, choosing one of two.

For evaluation only, never a training signal (the user, 2026-12-19). Three kinds of trial, each asked twice with
the pictures' order swapped, so a judge that favours a place scores a half:

- **fits**: a panel smell's name and words, and one candidate's picture of it beside its picture of another smell:
  which was made for this smell? (how readable a candidate is; a random map scores a half)
- **better**: a smell by two candidates: which shows it better? (Bradley and Terry's strengths, as the verdict's)
- **glance**: which of two is stronger, by opacity alone and with the gauge; which is more pleasant, by each mark.

`trials` deals them from a seed and `estimate` says what they would cost, both without a network. `send` renders the
pictures, sends one batch (half price) and keeps its id; `take` reads the answers when the batch has ended and
`score` ranks them. The key is the environment's (an `ant auth login` profile or ANTHROPIC_API_KEY), never a file's.
A request carries pictures and a smell's name and words, and nothing else.
"""

from __future__ import annotations

import base64
import io
import json
from collections import Counter, defaultdict
from itertools import combinations

import numpy as np

from . import cache, final, verdict

MODEL = "claude-opus-5-5"
EFFORT = "medium"
MAX_TOKENS = 16000
PRICE = {"in": 4.0, "out": 20.0}  # dollars a million tokens (Claude Opus 5.5, as published 2026-11); a batch: half
BATCH_SHARE = 0.5
PATCH = 28  # an image is counted at about one token a 28x28 patch
OUT_TOKENS = (150, 500, 1200)  # an answer with its thinking: least, likely, most (a guess until the first batch says)
JUDGED = ["V3:M4", "V3:M2", "V3:M5", "V7:M2", "V1:M2", "V5:M4", "V3:M0r"]  # the leaderboard's six, and the null
FOILS, BETTER_SMELLS, GLANCE_EACH = 2, 12, 20
FRAME, GLYPH = 192, (640, 320)
BENCH = (0.85, 0.83, 0.78)
MARKS = verdict.MARKS

SYSTEM = (
    "You are judging abstract pictures that stand for smells, for a research evaluation of a visualization. "
    "Each question shows two pictures, A then B, and asks you to choose one. Judge by what a person would see at a "
    "glance: colour, lightness, shape, texture, and any mark or gauge drawn beside the picture. There is no trick "
    "and both pictures are always valid; when neither is clearly better, choose the nearer. Answer with the letter."
)
SCHEMA = {"type": "object", "properties": {"choice": {"type": "string", "enum": ["A", "B"]}}, "required": ["choice"], "additionalProperties": False}
ASK = {
    "fits": "Each picture is four frames of an abstract animation. One of them was made for this smell:\n{smell}\nWhich picture was made for this smell?",
    "better": "Each picture is four frames of an abstract animation, and each was made for this smell:\n{smell}\nWhich picture shows this smell better?",
    "stronger": "Each picture stands for a smell in the air. Which smell is stronger?",
    "pleasant": "Each picture stands for a smell in the air. Which smell is more pleasant?",
}


def _short(words: str) -> str:
    return ", ".join(words.split(";")[0].split(".")[0].split(",")[:6]).strip()


def trials(seed: int = 0, shown: dict | None = None) -> list[dict]:
    """Every trial, each a question, two pictures' specifications and what is right (`right`: 0 or 1) or which
    candidates are compared (`names`). The second of each pair is the first with its pictures swapped."""
    d = shown or final.shown()
    rng = np.random.default_rng(seed)
    told = [i for i, s in enumerate(d["smells"]) if s["described"] and not s["odourless"]]
    out: list[dict] = []

    def both(kind: str, tag: str, text: str, a: dict, b: dict, **more) -> None:
        for swap in (0, 1):
            t = {"id": f"{kind}-{len(out):05d}", "kind": kind, "tag": tag, "text": text, "pictures": [b, a] if swap else [a, b], "swap": swap}
            if "right" in more:
                t["right"] = 1 - more["right"] if swap else more["right"]
            if "names" in more:
                t["names"] = more["names"][::-1] if swap else more["names"]
            out.append(t)

    for cand in JUDGED:
        for i in told:
            s = d["smells"][i]
            for j in rng.choice([k for k in told if k != i], FOILS, replace=False):
                text = ASK["fits"].format(smell=f"{s['name']}: {_short(s['words'])}")
                both("fits", cand, text, {"cand": cand, "params": d["params"][cand][i]}, {"cand": cand, "params": d["params"][cand][int(j)]}, right=0)
    for a, b in combinations(JUDGED, 2):
        for i in rng.choice(told, min(BETTER_SMELLS, len(told)), replace=False):
            s = d["smells"][int(i)]
            text = ASK["better"].format(smell=f"{s['name']}: {_short(s['words'])}")
            both("better", f"{a} {b}", text, {"cand": a, "params": d["params"][a][int(i)]}, {"cand": b, "params": d["params"][b][int(i)]}, names=[a, b])
    looks_of = [c for c in JUDGED if not c.endswith("M0r")]
    for ask, mark, gauge in [("stronger", 1, False), ("stronger", 1, True)] + [("pleasant", m, False) for m in (0, 1, 2, 3)]:
        for _ in range(GLANCE_EACH):
            cand, i = looks_of[int(rng.integers(len(looks_of)))], int(rng.choice(told))
            p = d["params"][cand][i]
            if ask == "stronger":
                base, step = float(rng.uniform(0.15, 0.65)), float(rng.choice([0.1, 0.2, 0.3]))
                lo, hi = ({"cand": cand, "params": p, "glyph": True, "mark": mark, "gauge": gauge, "h": 0.2, "presence": v} for v in (base, base + step))
                tag = f"stronger: {'with' if gauge else 'without'} the gauge"
            else:
                h0, step = float(rng.uniform(-0.9, 0.3)), float(rng.choice([0.2, 0.4, 0.6]))

                def of(h: float) -> dict:
                    q = list(p)
                    if mark == 0:  # H0: no mark, the pleasantness folded into the look's lightness
                        q[0] = float(np.clip(0.5 + 0.45 * h, 0, 1))
                    return {"cand": cand, "params": q, "glyph": True, "mark": mark, "gauge": False, "h": h, "presence": 0.8}

                lo, hi = of(h0), of(h0 + step)
                tag = f"pleasant: {MARKS[mark]}"
            both(ask, tag, ASK[ask], hi, lo, right=0, step=step)
            out[-1]["step"] = out[-2]["step"] = round(step, 2)
    return out


def size_of(picture: dict) -> tuple[int, int]:
    return GLYPH if picture.get("glyph") else (2 * FRAME + 12, 2 * FRAME + 12)


def estimate(ts: list[dict]) -> dict:
    """What the trials would cost, without asking anything: tokens in from the pictures' areas and the texts'
    lengths, tokens out as a range (an answer is a letter; its thinking is what is paid for)."""
    tokens_in = 0
    for t in ts:
        tokens_in += sum(-(-w // PATCH) * -(-h // PATCH) for w, h in map(size_of, t["pictures"]))
        tokens_in += (len(SYSTEM) + len(t["text"]) + 40) // 3 + 30  # some three characters a token, and the frame's own
    cost = lambda out: (tokens_in * PRICE["in"] + len(ts) * out * PRICE["out"]) / 1e6 * BATCH_SHARE  # noqa: E731
    return {
        "model": MODEL, "effort": EFFORT, "requests": len(ts), "by_kind": dict(Counter(t["kind"] for t in ts)),
        "tokens_in": tokens_in, "tokens_out_each": list(OUT_TOKENS),
        "dollars": {"least": round(cost(OUT_TOKENS[0]), 2), "likely": round(cost(OUT_TOKENS[1]), 2), "most": round(cost(OUT_TOKENS[2]), 2)},
        "dollars_without_batch_most": round(cost(OUT_TOKENS[2]) / BATCH_SHARE, 2),
    }  # fmt: skip


def picture(renderers: dict, spec: dict) -> bytes:
    """A specification's picture as PNG bytes: the look's four frames as one sheet, or one frame of the glyph."""
    from PIL import Image

    from . import render

    look_id = spec["cand"].split(":")[0]
    if spec.get("glyph"):
        r = renderers.setdefault((look_id, GLYPH), render.Renderer(look_id, GLYPH))
        pic = r.frame(spec["params"], phase=0.6, presence=spec["presence"], h=spec["h"], mark=spec["mark"], gauge=spec["gauge"], glyph=True, bg=BENCH)
    else:
        r = renderers.setdefault((look_id, FRAME), render.Renderer(look_id, (FRAME, FRAME)))
        f = [r.frame(spec["params"], phase=0.8 * k, presence=0.9, bg=BENCH) for k in range(4)]
        pic = render.sheet([f[:2], f[2:]])
    buf = io.BytesIO()
    Image.fromarray(pic).save(buf, format="PNG", optimize=True)
    return buf.getvalue()


def request(t: dict, pictures: list[bytes]) -> dict:
    """A trial's Messages request: the two pictures, lettered, then the question; the answer held to a letter."""
    content: list[dict] = []
    for letter, png in zip("AB", pictures):
        content.append({"type": "text", "text": f"Picture {letter}:"})
        content.append({"type": "image", "source": {"type": "base64", "media_type": "image/png", "data": base64.standard_b64encode(png).decode("ascii")}})
    content.append({"type": "text", "text": t["text"]})
    return {
        "model": MODEL, "max_tokens": MAX_TOKENS, "system": SYSTEM, "messages": [{"role": "user", "content": content}],
        "output_config": {"effort": EFFORT, "format": {"type": "json_schema", "schema": SCHEMA}},
    }  # fmt: skip


def _kept(seed: int):
    return cache.made("judge", f"batch_{seed}_{MODEL}.json")


def send(seed: int = 0, only: int | None = None) -> dict:
    """The pictures rendered and one batch sent; its id kept in the cache. `only`: the first so many of each kind
    (a small paid trial that says what an answer costs before the whole is sent)."""
    import anthropic
    from anthropic.types.message_create_params import MessageCreateParamsNonStreaming
    from anthropic.types.messages.batch_create_params import Request

    ts = trials(seed)
    if only is not None:
        seen: Counter = Counter()
        ts = [t for t in ts if (seen.update([t["kind"]]) or True) and seen[t["kind"]] <= only]
    renderers: dict = {}
    requests = [Request(custom_id=t["id"], params=MessageCreateParamsNonStreaming(**request(t, [picture(renderers, p) for p in t["pictures"]]))) for t in ts]
    batch = anthropic.Anthropic().messages.batches.create(requests=requests)
    doc = {"batch": batch.id, "requests": len(requests), "only": only, "seed": seed}
    _kept(seed).write_text(json.dumps(doc), encoding="utf-8")
    return doc


def take(seed: int = 0) -> dict | None:
    """The batch's answers, once it has ended (None before): a letter a trial, and what was paid for in tokens."""
    import anthropic

    doc = json.loads(_kept(seed).read_text(encoding="utf-8"))
    client = anthropic.Anthropic()
    batch = client.messages.batches.retrieve(doc["batch"])
    if batch.processing_status != "ended":
        return None
    answers, usage, failed = {}, Counter(), Counter()
    for r in client.messages.batches.results(doc["batch"]):
        if r.result.type != "succeeded":
            failed[r.result.type] += 1
            continue
        msg = r.result.message
        usage["in"] += msg.usage.input_tokens
        usage["out"] += msg.usage.output_tokens
        text = next((b.text for b in msg.content if b.type == "text"), None)
        if msg.stop_reason != "end_turn" or text is None:
            failed[str(msg.stop_reason)] += 1
            continue
        try:
            answers[r.custom_id] = "AB".index(json.loads(text)["choice"])
        except (ValueError, KeyError, TypeError):
            failed["unread"] += 1
    return {"answers": answers, "usage": dict(usage), "failed": dict(failed), "only": doc.get("only"),
            "dollars": round((usage["in"] * PRICE["in"] + usage["out"] * PRICE["out"]) / 1e6 * BATCH_SHARE, 2)}  # fmt: skip


def score(ts: list[dict], answers: dict[str, int], leaderboard: dict | None = None) -> dict:
    """The answers read: `fits` and the glances as shares right (Wilson's interval), `better` as strengths; how
    often the first picture was chosen (a half for a judge with no favoured place)."""
    asked = [t for t in ts if t["id"] in answers]
    fits, glance, wins = defaultdict(lambda: [0, 0]), defaultdict(lambda: [0, 0]), Counter()
    for t in asked:
        a = answers[t["id"]]
        if t["kind"] == "fits":
            fits[t["tag"]][0] += a == t["right"]
            fits[t["tag"]][1] += 1
        elif t["kind"] == "better":
            wins[(t["names"][a], t["names"][1 - a])] += 1
        else:
            glance[t["tag"]][0] += a == t["right"]
            glance[t["tag"]][1] += 1
    share = lambda d: {k: {"right": int(r), "of": n, "share": round(r / n, 3), "interval": [round(v, 2) for v in verdict.wilson(int(r), n)]} for k, (r, n) in sorted(d.items())}  # noqa: E731
    out = {"format": "smell-judge/1", "model": MODEL, "effort": EFFORT, "asked": len(ts), "answered": len(asked),
           "first_chosen": round(float(np.mean([answers[t["id"]] == 0 for t in asked])), 3) if asked else None,
           "fits": share(fits), "glance": share(glance)}  # fmt: skip
    names = sorted({n for t in ts if t["kind"] == "better" for n in t["names"]})
    strength = verdict.bradley_terry(names, wins) if names else {}
    out["better"] = sorted(({"candidate": n, "strength": round(s, 3), "chosen": sum(v for (a, _), v in wins.items() if a == n),
                             "shown": sum(v for (a, b), v in wins.items() if n in (a, b))} for n, s in strength.items()), key=lambda r: -r["strength"])  # fmt: skip
    if leaderboard and sum(wins.values()) >= 10:
        from scipy.stats import kendalltau

        by = {f"{r['look']}:{r['mapping']}": r["mean_rank"] for r in leaderboard["rows"]}
        both = [n for n in names if n in by]
        out["agreement"] = {"kendall_tau": round(float(kendalltau([-strength[n] for n in both], [by[n] for n in both]).statistic), 2), "candidates": len(both)}
    return out


def table_of(v: dict) -> str:
    lines = [f"{v['model']} (effort {v['effort']}): {v['answered']} of {v['asked']} answered; the first picture chosen {v['first_chosen']}"]
    lines.append("fits (a smell's picture told from another smell's; a half is chance):")
    lines += [f"  {k:<8} {d['share']:.2f}  ({d['interval'][0]:.2f} to {d['interval'][1]:.2f}; {d['of']})" for k, d in v["fits"].items()]
    lines.append("better (strength: 1 is the mean):")
    lines += [f"  {r['strength']:>6.2f}  {r['candidate']:<8} chosen {r['chosen']} of {r['shown']}" for r in v["better"]]
    lines.append("at a glance:")
    lines += [f"  {k:<44} {d['share']:.2f}  ({d['interval'][0]:.2f} to {d['interval'][1]:.2f}; {d['of']})" for k, d in v["glance"].items()]
    if "agreement" in v:
        lines.append(f"the measures' order against the judge's (Kendall's tau over {v['agreement']['candidates']}): {v['agreement']['kendall_tau']}")
    return "\n".join(lines)
