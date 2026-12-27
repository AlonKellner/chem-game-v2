#!/usr/bin/env python3
"""(Stage 1438, docs/TDD_1438_EVERY_GESTURE.md; the user, 2026-12-25: "make sure that every single hand gesture feature is
tested by a playtester of Playtest using the hand gesture CLI") The gestures a player has still to try.

data/gestures.json holds a row a gesture, a line each: its script is played by CI (lab_tests, test_gestures*.cpp); its
`played` is a beginner's, given the aim and never the gesture, on a build of main. A row is owed until it is played since
the stage that made or last changed it (`since`), and from the day that row reached main, which git says. Owed never fails a
gate; past OWED_DAYS (the list's first rows: BACK_FILL_DAYS) it is an error of the ledger (tools/errors.py gesture_owed), Playtest's.

  gestures.py [owed]      (make gestures) what is owed, the oldest first, and the last plays that failed
  gestures.py played IDS RESULT [--main SHA] [--note TEXT]   RESULT passed or failed (NOTE: the finding and its stage)
  gestures.py why IDS TEXT                                   why they are owed still ("" takes it back)
  gestures.py --self-test
"""
import argparse
import datetime
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILE = "data/gestures.json"
OWED_DAYS = 3  # (the Inbox, 2026-12-25)
BACK_FILL_DAYS = 7  # the rows the list first landed with, of gestures made before it (the Inbox, request 1544)
DAY = 86400


def written(d):
	"""The file's text: a row a line, so that two stages' rows merge."""
	head = {k: v for k, v in d.items() if k != "rows"}
	text = json.dumps(head, indent="\t", ensure_ascii=False)[:-2]
	return text + ',\n\t"rows": [\n' + ",\n".join("\t\t" + json.dumps(r, ensure_ascii=False) for r in d["rows"]) + "\n\t]\n}\n"


def wrong(d):
	"""What of the rows' plays is not as it is written, a line each."""
	out = []
	for r in d["rows"]:
		p = r.get("played")
		if p is None:
			continue
		if not isinstance(p, dict) or not isinstance(p.get("since"), int) or p.get("result") not in ("passed", "failed") or not p.get("date") or not p.get("main"):
			out.append(f"{r['id']}: played is since, date, main and result (passed or failed): {p}")
		elif p["since"] > r["since"]:
			out.append(f"{r['id']}: played as of Stage {p['since']}, later than its own {r['since']}")
		elif p["result"] == "failed" and not p.get("note"):
			out.append(f"{r['id']}: failed with no note of what was found")
	return out


def is_owed(r):
	return not r.get("played") or r["played"]["since"] < r["since"]


def landed(texts):
	"""{(id, since): when} each row first stood on main, of TEXTS: [(when, the file's text then)], any order."""
	first = {}
	for when, text in texts:
		try:
			rows = json.loads(text)["rows"]
		except (ValueError, KeyError):
			continue
		for r in rows:
			k = (r["id"], r["since"])
			first[k] = min(first.get(k, when), when)
	return first


def owed(d, first):
	"""[(row, since when)] owed, the oldest first; a row not on main yet is owed by no one."""
	return sorted(((r, first[(r["id"], r["since"])]) for r in d["rows"] if is_owed(r) and (r["id"], r["since"]) in first), key=lambda x: (x[1], x[0]["id"]))


def late(d, first, now):
	began = min(first.values(), default=now)  # the list's own land: its first rows, still as they were, are the back-fill
	return [(r, t) for r, t in owed(d, first) if now - t > (BACK_FILL_DAYS if t == began else OWED_DAYS) * DAY]


def git(*args, cwd=REPO):
	return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True).stdout


def on_main(ref="origin/main"):
	"""(the list as main has it, landed() of it), or (None, {}) before it is there."""
	log = git("log", "--first-parent", "-m", "--format=%H %ct", ref, "--", FILE).split("\n")
	texts = [(int(t), git("show", f"{h}:{FILE}")) for h, t in (line.split() for line in log if line)]
	return (json.loads(git("show", f"{ref}:{FILE}")), landed(texts)) if texts else (None, {})


def said(d, first, now):
	out = [f"{len([r for r in d['rows'] if not is_owed(r)])} of {len(d['rows'])} gestures played by a beginner since they last changed"]
	for r, t in owed(d, first):
		out.append(f"  owed {(now - t) / DAY:4.1f} days  {r['id']}: {r['does']} (at {r['at']}, Stage {r['since']})" + (f"; {r['owed_why']}" if r.get("owed_why") else ""))
	for r in d["rows"]:
		if r.get("played", None) and r["played"]["result"] == "failed" and not is_owed(r):
			out.append(f"  failed {r['played']['date']}  {r['id']}: {r['played']['note']}")
	out += [f"  no script yet  {i}: {why}" for i, why in d.get("no_script", {}).items()]
	return "\n".join(out)


def rows_of(d, ids):
	rows = [r for r in d["rows"] if r["id"] in ids]
	if missing := set(ids) - {r["id"] for r in rows}:
		sys.exit(f"gestures: no row {', '.join(sorted(missing))} in {FILE}")
	return rows


def self_test():
	now = 100 * DAY
	r = lambda i, since, **k: {"id": i, "since": since, "does": "do " + i, "at": "fizz", "marks": ["click item"], **k}
	p = lambda since, result="passed", **k: {"since": since, "date": "2026-12-26", "main": "abc", "result": result, **k}
	d = {"format": "chem-gestures/1", "rows": [r("new", 9), r("old", 5), r("done", 5, played=p(5)), r("changed", 9, played=p(5)), r("ahead", 9),
	                                           r("broke", 5, played=p(5, "failed", note="the label hides it (Stage 7)"))]}
	was = {"format": "chem-gestures/1", "rows": [r("old", 5), r("done", 5), r("changed", 5), r("broke", 5)]}
	first = landed([(now - DAY, json.dumps({"rows": [x for x in d["rows"] if x["id"] != "ahead"]})), (now - 9 * DAY, json.dumps(was)), (now - 5 * DAY, "not json")])
	assert [(x["id"], (now - t) // DAY) for x, t in owed(d, first)] == [("old", 9), ("changed", 1), ("new", 1)], "a changed gesture is owed from its change"
	assert [x["id"] for x, _ in late(d, first, now)] == ["old"], "late past three days alone"
	assert not late(d, first, now - 3 * DAY), "the list's first rows have their seven days"
	assert [x["id"] for x, _ in late(d, first, now + 3 * DAY)] == ["old", "changed", "new"], "a row since then, or changed since, has three"
	d["rows"][1]["played"] = p(5)
	assert not late(d, first, now), "a play clears it"
	assert "the label hides it" in said(d, first, now) and "owed  1.0 days  new" in said(d, first, now)
	assert "no script yet  pip: later" in said({**d, "no_script": {"pip": "later"}}, first, now)
	assert json.loads(written(d)) == d and written(d).count("\n\t\t{") == len(d["rows"]), "a line a row"
	assert not wrong(d)
	for bad in (p(6), p(5, "maybe"), p(5, "failed"), {"since": 5}):
		d["rows"][2]["played"] = bad
		assert len(wrong(d)) == 1, bad
	print("gestures: the self-test passes")


def main():
	a = argparse.ArgumentParser()
	a.add_argument("what", nargs="?", default="owed", choices=["owed", "played", "why", "check"])
	a.add_argument("ids", nargs="?", default="")
	a.add_argument("text", nargs="?", default="")
	a.add_argument("--main", default="")
	a.add_argument("--note", default="")
	a.add_argument("--self-test", action="store_true")
	o = a.parse_args()
	if o.self_test:
		return self_test()
	path = os.path.join(REPO, FILE)
	with open(path, encoding="utf-8") as f:
		text = f.read()
	d = json.loads(text)
	if o.what == "check":  # (ctest gestures_list)
		bad = wrong(d) + ([] if written(d) == text else [f"{FILE} is not as tools/gestures.py writes it, a row a line"])
		sys.exit("\n".join(bad) if bad else 0)
	if o.what == "owed":
		there, first = on_main()
		print(said(there, first, datetime.datetime.now().timestamp()) if there else f"{FILE} is not on main yet")
		return
	ids = [i for i in o.ids.replace(",", " ").split() if i]
	for r in rows_of(d, ids):
		if o.what == "why":
			r.pop("owed_why", None)
			if o.text:
				r["owed_why"] = o.text
			continue
		r["played"] = {"since": r["since"], "date": datetime.date.today().isoformat(), "main": o.main or git("rev-parse", "--short=9", "origin/main").strip(),
		               "result": o.text, **({"note": o.note} if o.note else {})}
		r.pop("owed_why", None)
	if bad := wrong(d):
		sys.exit("\n".join(bad))
	with open(path, "w", encoding="utf-8") as f:
		f.write(written(d))


if __name__ == "__main__":
	main()
