#!/usr/bin/env python3
"""(Stage 1750, docs/TDD_1750_WRITTEN_AND_SHIPPED.md; the user, 2026-12-29: "Why were there puzzles which were not implemented or implemented in a wrong
way?") Every puzzle of docs/roadmap/PUZZLE_WALKTHROUGHS.md, the numbered and the mystery ones, is shipped (data/puzzles.json) or has a reason, an owner and a date; every one
shipped is stamped: its written text (Asked and Bench) and its bench (goals, items, tools, limits, set-up) as they were when someone compared them.

docs/roadmap/puzzles_written.json: {"unbuilt": {number: {reason, owner, until}}, "shipped": {number: {id, text, bench, says}}}. `says` "same", or "differs"
with what differs, and either who allowed it (`allowed`) or who is to settle it, by when (`owner`, `until`).

  written_puzzles.py --check          (ctest written_puzzles) a puzzle missing, or a text or a bench changed since its stamp: fails. A date passed is said
                                      and does not fail (it would stop every other stage's land): the ledger has it red (tools/errors.py, puzzle_late)
  written_puzzles.py show N           the text beside the bench, to compare
  written_puzzles.py stamp N same
  written_puzzles.py stamp N differs "what differs" --allowed "who, when"     (or --owner WHO --until YYYY-MM-DD: open)
  written_puzzles.py unbuilt N "why" --owner WHO --until YYYY-MM-DD
  written_puzzles.py late             what is past its date
  written_puzzles.py --self-test
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXT, KEPT, PUZZLES = "docs/roadmap/PUZZLE_WALKTHROUGHS.md", "docs/roadmap/puzzles_written.json", "data/puzzles.json"
DATE = re.compile(r"^\d{4}-\d\d-\d\d$")
WORDS_LEAST = 12  # letters of what differs, of who allowed it and of a reason
LOOKS = ("at", "size")  # of an item: where it stands is no part of what was asked


def written(root=ROOT):
    """{number: its Asked and Bench text, spaces made one}. A numbered puzzle without one: "". A mystery puzzle has no number: its row of their
    table (After, Form, Asked, What it uses) counts by where it comes and its form's name: M14-identify-the-powder. Shipped, its `number` is that."""
    out = {}
    with open(os.path.join(root, TEXT), encoding="utf-8") as f:
        text = f.read()
    for m in re.finditer(r"^### (\d+[a-z]?)\. [^\n]*\n(.*?)(?=^#{1,3} |\Z)", text, re.M | re.S):
        asked = re.search(r"\*\*Asked:?\*\*(.*?)(?=\n\*\*|\Z)", m[2], re.S)
        out[m[1]] = " ".join(asked[1].split()) if asked else ""
    part = re.search(r"^# Mystery puzzles.*?(?=^# |\Z)", text, re.M | re.S)
    for m in re.finditer(r"^\| *(\d+[a-z]?) *\| *([^|\n]+?) *\| *([^|\n]+?) *\| *([^|\n]+?) *\|", part[0] if part else "", re.M):
        n = f"M{m[1]}-" + re.sub(r"\W+", "-", m[2].lower()).strip("-")
        if n in out:
            raise ValueError(f"two mystery puzzles are {n} in {TEXT}: name them apart")
        out[n] = f"{m[2]}: {m[3]} ({m[4]})"
    return out


def shipped(root=ROOT):
    """{number: (id, its bench without its note and where things stand)}."""
    out = {}
    with open(os.path.join(root, PUZZLES), encoding="utf-8") as f:
        entries = json.load(f)["experiments"]
    for e in entries:
        with open(os.path.join(root, "data", e["bench"]), encoding="utf-8") as f:
            bench = json.load(f)
        items = [{k: v for k, v in i.items() if k not in LOOKS} for i in bench.get("items", [])]
        out[str(e["number"])] = (e["id"], {**{k: v for k, v in bench.items() if k not in ("format", "note", "grid")}, "items": items})
    return out


def mark(what):
    return hashlib.sha256(json.dumps(what, sort_keys=True, ensure_ascii=False).encode()).hexdigest()[:16]


def kept(root=ROOT):
    with open(os.path.join(root, KEPT), encoding="utf-8") as f:
        return json.load(f)


def save(rec, root=ROOT):
    order = lambda n: (n.startswith("M"), int(re.search(r"\d+", n)[0]), n)
    rec = {**rec, **{k: {n: rec[k][n] for n in sorted(rec[k], key=order)} for k in ("unbuilt", "shipped")}}
    with open(os.path.join(root, KEPT) + ".tmp", "w", encoding="utf-8") as f:
        f.write(json.dumps(rec, indent=1, ensure_ascii=False) + "\n")
    os.replace(os.path.join(root, KEPT) + ".tmp", os.path.join(root, KEPT))


def day(text):
    """A date of the calendar, or ValueError."""
    if not DATE.match(text or ""):
        raise ValueError(f"a date is YYYY-MM-DD: not {text!r}")
    return datetime.date.fromisoformat(text)


def owned(row):
    """Why ROW, a thing still open, does not say who settles it and when; "" where it does."""
    try:
        day(row.get("until"))
    except ValueError as e:
        return str(e)
    return "" if row.get("owner", "").strip() else "no owner"


def wrong(root=ROOT):
    """What fails the check: [words]."""
    texts, benches, rec, out = written(root), shipped(root), kept(root), []
    enough = lambda s: len(re.sub(r"\W", "", s or "")) >= WORDS_LEAST
    if not texts:
        return [f"{TEXT}: no numbered puzzle was read"]
    for n in texts:
        if n in benches:
            continue
        row = rec["unbuilt"].get(n)
        if row is None:
            out.append(f"puzzle {n} is written and neither shipped nor given a reason: tools/written_puzzles.py unbuilt {n} 'why' --owner WHO --until YYYY-MM-DD")
        elif bad := owned(row) or ("" if enough(row.get("reason")) else "no reason"):
            out.append(f"puzzle {n}, not built: {bad}")
    for n, (name, bench) in benches.items():
        row, to = rec["shipped"].get(n), f"compare them (tools/written_puzzles.py show {n}), then stamp {n} same, or differs 'what'"
        if n not in texts:
            out.append(f"puzzle {n} ({name}) is shipped and not written in {TEXT}")
        elif row is None:
            out.append(f"puzzle {n} ({name}) is shipped and was never compared with its text: {to}")
        else:
            moved = [what for what, now in (("text", mark(texts[n])), ("bench", mark(bench))) if row.get(what) != now]
            if moved or row.get("id") != name:
                out.append(f"puzzle {n} ({name}): its {' and its '.join(moved) or 'id'} changed since it was compared: {to}")
            elif row.get("says") != "same" and (row.get("says") != "differs" or not enough(row.get("differs"))):
                out.append(f"puzzle {n} ({name}): its stamp says neither same nor what differs")
            elif row["says"] == "differs" and not enough(row.get("allowed")) and (bad := owned(row)):
                out.append(f"puzzle {n} ({name}) differs, and neither who allowed it nor who settles it, by when, is said: {bad}")
    out += [f"{KEPT} has puzzle {n} as {'not built' if k == 'unbuilt' else 'shipped'}, which it is not: take the row out"
            for k in ("unbuilt", "shipped") for n in rec[k] if (n not in texts or n in benches if k == "unbuilt" else n not in benches)]
    return out


def late(rec, today):
    """[(number, owner, until, what)] past its date at TODAY."""
    rows = [(n, r, "not built: " + r.get("reason", "")) for n, r in rec["unbuilt"].items()]
    rows += [(n, r, "differs from its text: " + r.get("differs", "")) for n, r in rec["shipped"].items() if r.get("says") == "differs" and "until" in r]
    return [(n, r.get("owner", ""), r["until"], what) for n, r, what in rows if day(r["until"]) < today]


def differing(root=ROOT, main="origin/main"):
    """What this branch's stamps say differs that main's do not: for make ask, in words; "" where nothing."""
    r = subprocess.run(["git", "show", f"{main}:{KEPT}"], cwd=root, capture_output=True, text=True)
    try:
        was, now = json.loads(r.stdout)["shipped"] if r.returncode == 0 else {}, kept(root)["shipped"]
    except (OSError, ValueError, KeyError):
        return ""
    new = [f"puzzle {n} ({p['id']}): {p['differs']} [{'allowed: ' + p['allowed'] if p.get('allowed') else 'open, ' + p.get('owner', '?') + ' by ' + p.get('until', '?')}]"
           for n, p in now.items() if p.get("says") == "differs" and p != was.get(n)]
    return ("PUZZLES THAT DIFFER FROM WHAT IS WRITTEN, for the user to be told: " + "; ".join(new) + ".") if new else ""


def stamp(n, says, differs="", allowed="", owner="", until="", root=ROOT):
    texts, benches, rec = written(root), shipped(root), kept(root)
    if n not in benches or n not in texts:
        raise ValueError(f"puzzle {n} is not both written and shipped")
    row = {"id": benches[n][0], "text": mark(texts[n]), "bench": mark(benches[n][1]), "says": says}
    if says == "differs":
        row.update({k: v for k, v in (("differs", differs), ("allowed", allowed), ("owner", owner), ("until", until)) if v})
    rec["shipped"][n] = row
    rec["unbuilt"].pop(n, None)
    save(rec, root)


def self_test():
    with tempfile.TemporaryDirectory() as d:
        def put(path, text):
            os.makedirs(os.path.dirname(os.path.join(d, path)), exist_ok=True)
            with open(os.path.join(d, path), "w", encoding="utf-8") as f:
                f.write(text if isinstance(text, str) else json.dumps(text))
        doc = ("# P\n### 1. One (I)\n**Asked:** both cups\nfull. *Bench: two cups.*\n**First:** a try.\n## Part\n### 2a. Two (R)\n**Asked:** the salt. *Bench: a jar.*\n"
               "**Run:** played.\n### 3. Three (T)\n**Asked:** later.\n")
        mystery = "# Mystery puzzles\nwords\n\n| After | Form | Asked | Uses |\n|---|---|---|---|\n| 14 | Identify the powder | which? | water |\n\n# Then\n| 9 | Not one | of | them |\n"
        bench = {"format": "b", "note": "n", "items": [{"id": "cup", "at": [1, 2]}], "goals": [{"id": "g", "value": 5}]}
        entries = [{"number": 1, "id": "one", "bench": "puzzles/one.json"}, {"number": "2a", "id": "two", "bench": "puzzles/two.json"}]
        put(TEXT, doc)
        put(PUZZLES, {"experiments": entries})
        put("data/puzzles/one.json", bench)
        put("data/puzzles/two.json", bench)
        put(KEPT, {"unbuilt": {"3": {"reason": "it needs the hood first", "owner": "Year1", "until": "2027-01-05"}}, "shipped": {}})
        assert written(d) == {"1": "both cups full. *Bench: two cups.*", "2a": "the salt. *Bench: a jar.*", "3": "later."}, written(d)
        assert len(wrong(d)) == 2 and all("never compared" in w for w in wrong(d)), wrong(d)
        stamp("1", "same", root=d)
        stamp("2a", "differs", "a jug in place of the jar", allowed="the user, 2026-12-25", root=d)
        assert wrong(d) == [], wrong(d)
        fails = lambda *words: (lambda got: len(got) == 1 and all(w in got[0] for w in words))(wrong(d)) or sys.exit(f"{words}: {wrong(d)}")
        # a changed goal; a thing only moved, and the note, are no change
        put("data/puzzles/one.json", {**bench, "goals": [{"id": "g", "value": 4}]})
        fails("puzzle 1 (one)", "its bench changed")
        put("data/puzzles/one.json", {**bench, "note": "other", "items": [{"id": "cup", "at": [9, 9]}]})
        assert wrong(d) == [], wrong(d)
        # a changed text, of what is asked or of the bench; what follows it (First, Run) and line breaks are not of it
        put(TEXT, doc.replace("a jar", "two jars"))
        fails("puzzle 2a (two)", "its text changed")
        put(TEXT, doc.replace("both cups\nfull", "both\ncups full").replace("a try", "another"))
        assert wrong(d) == [], wrong(d)
        # a puzzle written and not shipped, with no row; a row with no date, no owner or no reason; one of a puzzle that is not there
        put(TEXT, doc + "### 4. Four (S)\n**Asked:** more.\n")
        fails("puzzle 4", "neither shipped nor given a reason")
        put(TEXT, doc + mystery)
        assert list(written(d)) == ["1", "2a", "3", "M14-identify-the-powder"], written(d)
        fails("puzzle M14-identify-the-powder", "neither shipped nor given a reason")
        put(TEXT, doc)
        good = kept(d)
        for row, word in (({"until": "soon"}, "a date is"), ({"until": "2027-02-30"}, "puzzle 3"), ({"until": ""}, "a date is"), ({"owner": " "}, "no owner"), ({"reason": "later"}, "no reason")):
            save({**good, "unbuilt": {"3": {**good["unbuilt"]["3"], **row}}}, d)
            fails("puzzle 3", word)
        save({**good, "unbuilt": {**good["unbuilt"], "1": good["unbuilt"]["3"]}}, d)
        fails("puzzle 1 as not built")
        save({**good, "shipped": {**good["shipped"], "1": {**good["shipped"]["1"], "says": "differs", "differs": "three cups, not two"}}}, d)
        fails("puzzle 1 (one) differs", "neither who allowed it")
        # a date passed: late, and the check is not failed by it; a stamp open to a date is late as well
        save({**good, "shipped": {**good["shipped"], "1": {**good["shipped"]["1"], "says": "differs", "differs": "three cups, not two", "owner": "Puzzle", "until": "2027-01-02"}}}, d)
        at = lambda s: [(n, o) for n, o, _, _ in late(kept(d), day(s))]
        assert wrong(d) == [] and at("2027-01-02") == [] and at("2027-01-05") == [("1", "Puzzle")] and at("2027-01-06") == [("3", "Year1"), ("1", "Puzzle")], at("2027-01-06")
        # make ask: what the branch says differs, and main does not
        git = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=d, check=True, capture_output=True)
        git("init", "-q", "-b", "main")
        git("add", "-A")
        git("commit", "-qm", "x")
        assert differing(d, "main") == ""
        stamp("1", "differs", "four cups, not two", allowed="the user, 2026-12-29", root=d)
        said = differing(d, "main")
        assert "four cups, not two [allowed: the user, 2026-12-29]" in said and "2a" not in said, said
    print("written_puzzles: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if argv in ([], ["--check"]):
        for n, who, until, what in late(kept(), datetime.datetime.now(datetime.timezone.utc).date()):
            print(f"written_puzzles: past its date ({until}, {who}), which fails nothing here: puzzle {n}, {what}")
        found = wrong()
        for w in found:
            print(f"written_puzzles: {w}")
        rec = kept()
        if not found:
            print(f"written_puzzles: {len(written())} written: {len(rec['shipped'])} shipped ({sum(r['says'] == 'differs' for r in rec['shipped'].values())} say what differs), {len(rec['unbuilt'])} not built, each with a reason and a date")
        return 1 if found else 0
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("show", "stamp", "unbuilt", "late"):
        p = sub.add_parser(name)
        if name != "late":
            p.add_argument("n")
        if name == "stamp":
            p.add_argument("says", choices=("same", "differs"))
            p.add_argument("what", nargs="?", default="")
            p.add_argument("--allowed", default="")
        if name == "unbuilt":
            p.add_argument("why")
        if name in ("stamp", "unbuilt"):
            p.add_argument("--owner", default="")
            p.add_argument("--until", default="")
    a = ap.parse_args(argv)
    if a.cmd == "late":
        rows = late(kept(), datetime.datetime.now(datetime.timezone.utc).date())
        print("\n".join(f"puzzle {n} ({who}, {until}): {what}" for n, who, until, what in rows) or "written_puzzles: nothing past its date")
        return 0
    if a.cmd == "show":
        name, bench = shipped().get(a.n, ("not shipped", {}))
        print(f"puzzle {a.n} ({name})\nWRITTEN: {written().get(a.n, 'not written')}\nBENCH: {json.dumps(bench, indent=1, ensure_ascii=False)}")
        return 0
    if a.cmd == "stamp":
        stamp(a.n, a.says, a.what, a.allowed, a.owner, a.until)
    else:
        rec = kept()
        rec["unbuilt"][a.n] = {"reason": a.why, "owner": a.owner, "until": a.until}
        save(rec)
    mine = [w for w in wrong() if w.startswith(f"puzzle {a.n} ") or w.startswith(f"puzzle {a.n},")]
    print("\n".join(mine) or f"written_puzzles: puzzle {a.n} kept in {KEPT}")
    return 1 if mine else 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except ValueError as err:
        sys.exit(f"written_puzzles: {err}")
