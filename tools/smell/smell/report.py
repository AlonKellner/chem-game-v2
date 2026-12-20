"""The leaderboard as a page (docs/roadmap/SMELL.md §7): `make smell-report` writes build/smell/leaderboard.html.

One table, a row a combination of a look and a mapping, in the ranking's order; each measure shaded between the
worst and the best of its column, the nulls' rows marked, so what a number is worth is read against them.
"""

from __future__ import annotations

import html
import json
from pathlib import Path

from . import looks, rank

COLUMNS = [
    ("words_read", "Words", "A held-out smell's picture against every other's description, the smell read from the structure (0.5: nothing)"),
    ("words", "(rows)", "The same with the smell as the rows say it: what the mapping can do"),
    ("labels_read", "Labels", "Each descriptor's AUROC, from the structure"),
    ("near_read", "Near", "Rank correlation: unlike descriptors, unlike pictures"),
    ("apart_read", "Apart", "Smells with nothing in common look less alike than smells that share most"),
    ("between", "Between", "A half-and-half mixture off the middle of its parts (0: straight between)"),
    ("steady", "Steady", "How far the structure's reading moves the picture, as a share of another smell's distance"),
    ("people_colour_read", "Colour", "The published colour matches, from the structure"),
    ("people_shape_read", "Shape", "The published shape matches, from the structure"),
    ("words_shape_read", "By shape", "Words again with every picture given one plain colour: only the shape tells a smell (0.5: the shape says nothing)"),
    ("words_colour_read", "By colour", "Words again with every shape parameter at its middle: the colour alone"),
    ("dims_read", "Dims", "The share of the look's parameters in use"),
]
MAPPINGS = {"M0r": "null: a random map", "M0s": "null: prompts dealt", "M1": "components", "M2": "the literature", "M3": "two steps",
            "M3n": "two steps, learned", "M4": "end to end", "M5": "literature + learned"}  # fmt: skip


def html_of(report: dict) -> str:
    rows = report["rows"]
    names = {e["id"]: e["name"] for e in looks.looks()}
    span = {}
    for key, _, _ in COLUMNS:
        v = [r[key][0] for r in rows if key in r]
        span[key] = (min(v), max(v))
    out = ["<!doctype html><html lang='en'><head><meta charset='utf-8'><title>Smell looks: the leaderboard</title><style>",
           "body{font:14px/1.45 system-ui,sans-serif;margin:28px auto;max-width:1180px;padding:0 16px;color:#1f1d1a;background:#f6f4ee}",
           "h1{font-size:20px;margin:0 0 4px}p{max-width:820px;color:#4a463f}table{border-collapse:collapse;width:100%;margin-top:14px;background:#fffdf8}",
           "th,td{padding:5px 8px;text-align:right;border-bottom:1px solid #e6e1d6;font-variant-numeric:tabular-nums;white-space:nowrap}",
           "th{font-weight:600;font-size:12px;color:#4a463f;position:sticky;top:0;background:#f6f4ee}td.l,th.l{text-align:left}",
           "tr.null td{color:#8a857b;font-style:italic}small{color:#8a857b}</style></head><body>",
           "<h1>Smell looks: the leaderboard</h1>",
           f"<p>{report['smells']} smells in five folds of molecules; a mapping fitted on four and asked of the fifth. Trained against "
           f"{html.escape(report['trained_on'])}, scored by {html.escape(report['scored_by'])} through each look's surrogate. The order is the mean rank over "
           f"the {len(rank.RANKED)} measures the ranking reads (all but the rows' own, the colour alone and the dimensions). The nulls' rows are each measure's zero.</p>",
           "<table><tr><th class='l'>#</th><th class='l'>Look</th><th class='l'>Mapping</th><th>P</th><th>Mean rank</th>"]  # fmt: skip
    for key, title, what in COLUMNS:
        out.append(f"<th title='{html.escape(what)}'>{title}</th>")
    out.append("</tr>")
    for i, r in enumerate(rows):
        null = r["mapping"].startswith("M0")
        out.append(f"<tr class='{'null' if null else ''}'><td class='l'>{i + 1}</td><td class='l'>{r['look']} {names[r['look']]}</td>"
                   f"<td class='l'>{r['mapping']} <small>{MAPPINGS[r['mapping']]}</small></td><td>{r['P']}</td><td><b>{r['mean_rank']:.2f}</b></td>")  # fmt: skip
        for key, _, _ in COLUMNS:
            if key not in r:
                out.append("<td>-</td>")
                continue
            lo, hi = span[key]
            share = (r[key][0] - lo) / max(hi - lo, 1e-9)
            if rank.RANKED.get(key, 1) < 0:
                share = 1.0 - share
            out.append(f"<td style='background:rgba(70,140,90,{0.42 * share:.2f})' title='sd over folds {r[key][1]:.3f}'>{r[key][0]:.3f}</td>")
        out.append("</tr>")
    out.append("</table><p><small>Hover a column's head for what it measures, a cell for its spread over the folds.</small></p></body></html>")
    return "\n".join(out)


def write(record: str, path: str) -> str:
    report = json.loads(Path(record).read_text(encoding="utf-8"))
    out = Path(path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(html_of(report), encoding="utf-8")
    return str(out)
