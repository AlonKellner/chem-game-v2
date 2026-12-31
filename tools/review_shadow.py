#!/usr/bin/env python3
"""(Stage 1642, docs/TDD_1642_THE_SHADOW.md; the first audit's decision, the inbox's yes, request 1778) The shadow: would a review of an
Opus stage be worth its cost? The next 20 game stages an Opus session wrote, that landed with no review, are each read by Opus as a
reviewed stage is (the "full" route), after they are on main. It blocks nothing: its records are in reviews/shadow.jsonl, where the
review gate does not look. A blocker is a row in the error ledger for Watch, who reads the code before its owner hears of it; the
day's audit says of each whether it was right.

    review_shadow.py run        # those landed since the last call, 3 at most (make review-shadow, hourly from the inbox's wake.sh)
    review_shadow.py show       # how far it is, and each stage's findings
    review_shadow.py --self-test

At 17 read (20 until Stage 1788) the audit is asked for its answer: 6 or more stages with a confirmed blocker, recommended to the user for required.json (his
file); 2 or fewer, dropped.
"""
import fcntl
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import review_audit as A  # noqa: E402
import review_gate as G  # noqa: E402

START = 1798369200          # 2026-12-27 11:00 UTC: the order's hour; a landing before it is not one of the twenty
STAGES, MOST_USD = 17, 35.0  # (the decision's own; Stage 1788: ended at 17, not 20: every stage is read after its land now, by review_landed.py) none is begun past either
AT_ONCE = 3
ROUTE = "full"
GAME = ("native/core/", "native/game/", "native/capi/", "native/hosts/", "native/tables/", "native/datagen/", "engines/", "data/")
FOR, AGAINST = 6, 2
CITED = re.compile(r"\b(?:questions?|requests?|q)\s*#?(\d{3,5}(?:(?:\s*,\s*|\s+and\s+)\d{3,5})*)", re.I)
LESS = "cited in the ask. "      # (what G.weighed puts before the reviewer's own words)
COVERED = re.compile(r"(?:^|" + re.escape(LESS) + r")\W*the user's word, question (\d+)\s*:", re.I)
WORDS_MOST, QUESTIONS_MOST = 20000, 20


def path():
    return os.path.join(G.folder(), "shadow.jsonl")


def due(read, now=None, start=START):
    """The landings to read, the oldest first: a game stage's, an Opus session's, with no review."""
    asks, rows, have = A.requests(), A.runs(), {r["stage"] for r in read}
    reviewed = {A.number(r["branch"]) for r in rows if r.get("verdict")}
    out = []
    for x in reversed(A.landings(start)):
        if x["n"] in have or x["n"] in reviewed or x["kind"] != "game" or x["at"] < start or A.written_by(x["n"], asks)[0] != "claude-opus":
            continue
        if any(f.startswith(GAME) for f in G.git("diff", "--name-only", f"{x['sha']}^1", x["sha"]).splitlines()):
            out.append(x)
    return out


def words(stage, tree, papers, asks):
    """(Stage 1656; the inbox, 2026-12-27) What the reviewer of STAGE is given beside the diff: its last ask as it was signed, and every
    question that the stage (or one whose TDD it carries) asked, or that the ask or its TDDs cite, with who answered. The second: the ids of
    those the user answered; no other word covers a check that judges less."""
    ask = next((e for e in reversed(asks) if e.get("stage") == stage and e.get("kind") == "signoff" and e.get("status") == "signed"), None)
    said = json.dumps({k: ask.get(k) for k in ("why", "question", "summary", "evidence")}, ensure_ascii=False, indent=1) if ask else ""
    about, stages = said, {stage}
    for p in papers:
        stages.add(A.number(os.path.basename(p)))
        try:
            with open(os.path.join(tree, p), encoding="utf-8") as f:
                about += f.read()
        except OSError:
            pass
    cited = {int(n) for m in CITED.finditer(about) for n in re.findall(r"\d+", m[1])}
    asked = [e for e in asks if e.get("kind") == "question" and e.get("status") == "answered" and (e.get("stage") in stages or e.get("id") in cited)]
    out = []
    if ask:
        out.append(f"The stage's ask, which the inbox signed (request {ask['id']}). It is the author's account and the inbox's word, not the user's:\n{said[:WORDS_MOST]}")
    if asked:
        out.append("Questions the stage asked or cites, and their answers:\n" + json.dumps(
            [{"id": e["id"], "asked": (e.get("question") or "")[:1500], "answered_by": e.get("by"), "answer": (e.get("why") or "")[:1500]} for e in asked[-QUESTIONS_MOST:]],
            ensure_ascii=False, indent=1))
    if asked:
        out.append("Judge every check as you would without these. Where an answer BY THE USER above allows exactly what you find (that check, that change, no "
                   "more), still list it, and begin its `why` or `text` with \"The user's word, question N:\". An answer by the inbox, or one about "
                   "something near it, allows nothing.")
    return "\n\n".join(out), {e["id"] for e in asked[-QUESTIONS_MOST:] if e.get("by") == "user"}


def by_the_users_word(finding, ids):
    """A finding the reviewer says the user's own answer allows, where that answer was given to it: kept, and a minor one."""
    m = COVERED.search(finding["text"])
    if finding["severity"] != "blocker" or not m or int(m[1]) not in ids:
        return finding
    return {**finding, "severity": "minor", "was": "blocker", "word": int(m[1])}


def ask_model(route, system, text, tree):
    r = subprocess.run(G.command(route, system), cwd=tree, input=text, capture_output=True, text=True, env=G.clean_env(), timeout=G.RUN_MOST_S)
    try:
        return json.loads(r.stdout)
    except ValueError:
        return {"is_error": True, "subtype": f"ended {r.returncode}: {(r.stderr or r.stdout).strip()[-200:]}"}


def read_one(x, routing, texts, ask):
    """The landing X read as a stage is before its ask, whole: its row."""
    sha, base, route = x["sha"], G.git("rev-parse", f"{x['sha']}^1"), routing["routes"][ROUTE]
    version = max(texts, key=lambda v: int(v[1:]))
    tree = os.path.join(G.folder(), f"tree-shadow-{sha[:9]}-{os.getpid()}")
    row = {"at": time.time(), "stage": x["n"], "sha": sha, "model": route["model"], "effort": route["effort"], "prompt": version, "cost_usd": 0}
    try:
        G.git("worktree", "add", "-q", "--detach", tree, sha)
        text = G.message(sha, f"stage-{x['n']}", base, "", base, None, routing, tree)
        papers = [f for f in G.git("diff", "--name-only", "--diff-filter=d", base, sha).splitlines() if re.match(r"docs/TDD_\d+", f)]
        given, ids = words(x["n"], tree, papers, A.requests())
        text, row["words"] = f"{text}\n\n{given}" if given else text, sorted(ids)
        items = G.judging(base, sha, routing)
        got = ask(route, texts[version][1], text, tree)
        row["cost_usd"], said = got.get("total_cost_usd") or 0, got.get("structured_output")
        if got.get("is_error") or not isinstance(said, dict) or route["model"] not in (got.get("modelUsage") or {}):
            return {**row, "failed": str(got.get("subtype") or "no answer")[:300]}
        if items:
            said = G.as_findings(said, items)
        findings = [by_the_users_word(f, ids) for f in said["findings"]]
        blocked = any(f["severity"] == "blocker" for f in findings)
        verdict = "block" if blocked else "pass" if any("word" in f for f in findings) else said["verdict"]
        return {**row, "verdict": verdict, "summary": said["summary"], "findings": findings}
    except (G.Unknown, OSError, subprocess.TimeoutExpired) as e:
        return {**row, "failed": str(e)[:300]}
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", tree], cwd=G.REPO, capture_output=True)
        shutil.rmtree(tree, ignore_errors=True)


def blockers(row):
    return [f for f in row.get("findings", []) if f["severity"] == "blocker"]


def tell(row):
    """A blocker of a landed stage in the error ledger, Watch's until it is read in the code."""
    found = blockers(row)
    what = (f"the shadow review of Stage {row['stage']}, landed, has {len(found)} blocker{'s' if len(found) > 1 else ''}, to be read in the code first: "
            + "; ".join(f"{f['file']}:{f['line']} {f['text'][:200]}" for f in found))
    subprocess.run([sys.executable, "-I", os.path.join(os.path.dirname(os.path.abspath(__file__)), "errors.py"), "report", what[:900], "Watch"], cwd=G.REPO, capture_output=True)


def run(ask=ask_model, say=tell, start=START):
    os.makedirs(G.folder(), exist_ok=True)
    with open(os.path.join(G.folder(), "shadow.lock"), "w") as f:
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            print("review-shadow: one is running")
            return 0
        G.git("fetch", "-q", "origin", "main", ok=(0, 1, 128))
        read = A.lines(path())
        routing, texts = G.rules("routing.json"), G.prompts()
        for x in due(read, start=start)[:AT_ONCE]:
            if over(read):
                break
            row = read_one(x, routing, texts, ask)
            A.keep("shadow.jsonl", row)
            read.append(row)
            if blockers(row):
                say(row)
        print("review-shadow: " + line(read))
    return 0


def over(read):
    return sum("failed" not in r for r in read) >= STAGES or sum(r["cost_usd"] for r in read) >= MOST_USD


def blocks():
    """The shadow's blocked stages as the audit's blocks are, for its word on each."""
    said = {o["sha"]: o for o in A.lines(os.path.join(G.folder(), "outcomes.jsonl"))}
    out = []
    for r in A.lines(path()):
        if found := blockers(r):
            o = said.get(r["sha"])
            out.append({"sha": r["sha"], "branch": f"stage-{r['stage']}", "at": r["at"], "route": "shadow: read after its land, blocking nothing", "model": r["model"],
                        "cost_usd": r["cost_usd"], "blockers": [{k: f[k] for k in ("category", "file", "line", "text")} for f in found],
                        **({"outcome": o["outcome"], "why": o["why"]} if o else {})})
    return out


def line(read=None):
    read = A.lines(path()) if read is None else read
    whole, got = [r for r in read if "failed" not in r], blocks()
    right = sum(b.get("outcome") == "confirmed" for b in got)
    unjudged = sum("outcome" not in b for b in got)
    said = (f"the shadow of unreviewed Opus stages: {len(whole)} of {STAGES} read, ${sum(r['cost_usd'] for r in read):.2f} of ${MOST_USD:.0f}; {len(got)} with a blocker, "
            f"{right} confirmed, {unjudged} not judged")
    if over(read):
        said += (". It is done" + ("" if unjudged else f": {right} confirmed, " + (
            "so recommend these stages' review to the user" if right >= FOR else "so it is dropped" if right <= AGAINST else "between the two limits: say what you would do")))
    return said


def show():
    for r in A.lines(path()):
        print(f"Stage {r['stage']} {r['sha'][:9]} ${r['cost_usd']:.2f}: {r.get('verdict') or 'no answer: ' + r['failed']} {r.get('summary', '')}")
        for f in sorted(r.get("findings", []), key=lambda f: G.SEVERITIES.index(f["severity"])):
            print(f"  - {f['severity']} {f['file']}:{f['line']}: {f['text']}")
    print(line())
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        import review_audit_test
        return review_audit_test.self_test()
    if argv[:1] == ["run"]:
        return run()
    if argv[:1] == ["show"]:
        return show()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
