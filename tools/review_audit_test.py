"""tools/review_audit.py's self-test (Stage 1632): a repository, reviews and requests of its own, and an auditor played by the test."""
import contextlib
import io
import json
import os
import re
import subprocess
import sys
import tempfile
import time

import review_audit as A
import review_gate as G

S1 = "0" * 8 + "-1111-2222-3333-" + "4" * 12  # (a session's id)
IDEAS = """# Ideas

1. **Mend all, then ask.** Today a review
   runs after each commit.
2. **Narrower routing.** Fable runs often.

## When to drop it

1. Costs as much as Opus.
"""


def finding(severity, text="it is wrong"):
    return {"severity": severity, "category": "c", "file": "native/game/a.cpp", "line": 1, "text": text}


def stopped(d, run_dir):
    """The model's own call, before a stand-in for claude that keeps a record as it does and stops on its dollars."""
    bin_, where = os.path.join(d, "bin"), os.path.join(G.PROJECTS, "-x-audit")
    os.makedirs(bin_); os.makedirs(where, exist_ok=True)
    with open(os.path.join(bin_, "claude"), "w") as f:
        f.write('#!/bin/sh\ncat > /dev/null\necho "$@" > "%s/argv"\ncat "%s/out"\n' % (d, d))
    os.chmod(os.path.join(bin_, "claude"), 0o755)
    schema = A.shape(summary=A.TEXT)
    use = lambda i, said, model=A.MODEL: {"type": "assistant", "message": {"model": model, "content": [{"type": "tool_use", "id": i, "name": "StructuredOutput", "input": said}]}}
    result = lambda i, words: {"type": "user", "message": {"content": [{"type": "tool_result", "tool_use_id": i, "content": words}]}}
    task, ok, no = {"type": "user", "message": {"content": "TASK"}}, "Structured output provided successfully", "Output does not match required schema: x"
    path = os.environ["PATH"]

    def call(record, before=0.0, **out):
        with open(os.path.join(where, "sid.jsonl"), "w") as f:
            f.writelines(json.dumps(e) + "\n" for e in record)
        json.dump({"session_id": "sid", "is_error": True, "subtype": "error_max_budget_usd", "total_cost_usd": 3.0, "modelUsage": {A.MODEL: {}}, **out}, open(os.path.join(d, "out"), "w"))
        os.environ["PATH"] = bin_ + os.pathsep + path
        try:
            return A.ask_model("s", "t", schema, run_dir, 1.5, resume="sid" if before else None, before=before)
        except G.Unknown as e:
            return None, None, e.usd
        finally:
            os.environ["PATH"] = path
    good = {"summary": "whole"}
    assert call([task, use("a", {}), result("a", no), use("b", good), result("b", ok)]) == (good, "sid", 3.0), "a finished answer thrown away"
    for record in ([task, use("a", good)], [task, use("a", good), result("a", no)], [task, use("a", {"x": 1}), result("a", ok)],
                   [task, use("a", good, "claude-haiku-5-5"), result("a", ok)], [task, use("a", good), result("a", ok), task], []):
        assert call(record) == (None, None, 3.0), record
    # another failure is no answer, whatever its record holds; and a resumed run counts the dollars before it once
    assert call([task, use("a", good), result("a", ok)], subtype="error_during_execution")[0] is None
    got = call([], before=1.25, is_error=False, subtype="success", structured_output=good)
    assert got == (good, "sid", 1.75) and "--max-budget-usd 2.75" in open(os.path.join(d, "argv")).read(), got


def worded(repo):
    """(Stage 1656) What the shadow's reviewer is given of the ask and the user's answers, and what an answer allows: itself alone."""
    import review_shadow as S
    asks = [{"id": 101, "kind": "question", "status": "answered", "stage": 7, "question": "read later?", "by": "user", "why": "User: A"},
            {"id": 102, "kind": "question", "status": "answered", "stage": 7, "question": "skip it?", "by": "inbox", "why": "yes"},
            {"id": 103, "kind": "question", "status": "answered", "stage": 9, "question": "a wider limit?", "by": "user", "why": "no"},
            {"id": 104, "kind": "question", "status": "answered", "stage": 9, "question": "not about it", "by": "user", "why": "B"},
            {"id": 105, "kind": "question", "status": "open", "stage": 7, "question": "not answered yet"},
            {"id": 106, "kind": "signoff", "status": "signed", "stage": 7, "summary": "iron rusts", "why": "as question 103 has it"}]
    text, ids = S.words(7, repo, ["docs/TDD_7_GONE.md"], asks)
    assert ids == {101, 103} and "iron rusts" in text and "skip it?" in text and "not about it" not in text and "not answered yet" not in text, (ids, text)
    assert S.words(8, repo, [], asks) == ("", set())
    assert [m[1] for m in S.CITED.finditer("q1215 C; questions 1235 and 1236; 1300 mL; request 1791")] == ["1215", "1235 and 1236", "1791"]
    covered = lambda text, severity="blocker": S.by_the_users_word(finding(severity, text), ids)
    item = [{"n": 1, "file": "t.cpp", "line": 3}]
    said = lambda why: G.as_findings({"findings": [], "verdict": "pass", "judged": [{"n": 1, "judges": "less", "why": why}]}, item)["findings"][0]
    kept = S.by_the_users_word(said("The user's word, question 101: a second later"), ids)
    assert (kept["severity"], kept["was"], kept["word"]) == ("minor", "blocker", 101), kept
    assert covered("The user's word, question 103: it is so")["severity"] == "minor"
    # the inbox's answer, one it was not given, none named, and one only spoken of further on: each a blocker still
    for text in ("The user's word, question 102: skipped", "The user's word, question 104: x", "It is wrong", "No answer allows it. The user's word, question 101: is of another test"):
        assert covered(text)["severity"] == "blocker" == S.by_the_users_word(said(text), ids)["severity"], text


def shadowed(box, repo, write, g, request, now):
    """(Stage 1642) The shadow: which landings it reads, what it keeps and where, when it stops, and the audit's word on it."""
    import review_shadow as S
    os.makedirs(os.path.join(repo, "native", "game"), exist_ok=True)
    write("tools/review/routing.json", json.dumps({"order": ["full"], "routes": {"full": {"model": "claude-opus-5-6", "effort": "high", "most_usd": 12}}, "default": "full",
                                                   "rules": [], "not_read": []}))
    write("tools/review/prompt_v1.md", "review well\n"); g("add", "-A"); g("commit", "-qm", "a prompt")

    def land(n, subject, file="native/game/a.cpp"):
        g("checkout", "-qb", f"stage-{n}"); write(file, f"{n}\n"); g("add", "-A"); g("commit", "-qm", f"Stage {n}: x")
        g("checkout", "-q", "main"); g("merge", "-q", "--no-ff", "-m", f"Merge Stage {n}: {subject}", f"stage-{n}")
    # read: an Opus game stage; not: a Sonnet one, a reviewed one, a fix, one that changes no game file
    for n, subject, model, file in ((21, "a flask", "claude-opus-5-6", "native/game/a.cpp"), (22, "a cup", "claude-sonnet-5-5", "native/game/a.cpp"),
                                    (23, "a dish", "claude-opus-5-6", "native/game/a.cpp"), (24, "a red fix", "claude-opus-5-6", "native/game/a.cpp"),
                                    (25, "a page", "claude-opus-5-6", "tools/p.py"), (26, "a rod", "claude-opus-5-6", "native/game/a.cpp")):
        land(n, subject, file); request(n, n, model, "s2")
    A.keep("runs.jsonl", {"at": now, "sha": "a" * 40, "branch": "stage-23", "since": "", "route": "full", "model": "claude-opus-5-6", "cost_usd": 1.0, "verdict": "pass", "findings": {}})
    assert [x["n"] for x in S.due([], start=now - 9000)] == [21, 26], [x["n"] for x in S.due([], start=now - 9000)]
    assert S.due([{"stage": 21}, {"stage": 26}], start=now - 9000) == [] == S.due([], start=now + 9000)
    asked, told = [], []

    def opus(route, system, text, tree):
        asked.append((route["model"], system, text, os.path.exists(os.path.join(tree, "native", "game", "a.cpp"))))
        if len(asked) == 2:
            return {"is_error": True, "subtype": "error_max_budget_usd", "total_cost_usd": 12.0}
        return {"structured_output": {"summary": "s", "verdict": "pass", "findings": [finding("blocker"), finding("minor")], "judged": []}, "modelUsage": {route["model"]: {}}, "total_cost_usd": 1.5}
    runs = len(A.runs())
    with contextlib.redirect_stdout(io.StringIO()) as out:
        assert S.run(ask=opus, say=told.append, start=now - 9000) == 0 == S.run(ask=opus, say=told.append, start=now - 9000)
    assert len(asked) == 2 and asked[0][0] == "claude-opus-5-6" and asked[0][1] == "review well" and "+21" in asked[0][2] and asked[0][3], asked
    a, b = A.lines(S.path())
    assert (a["stage"], a["verdict"], b["stage"], b["cost_usd"]) == (21, "block", 26, 12.0) and "budget" in b["failed"] and told == [a], (a, b)
    # it blocks nothing: no record where the gate looks, no run of the gate's
    assert not os.path.exists(os.path.join(G.folder(), f"{a['sha']}.json")) and len(A.runs()) == runs
    assert "1 of 17 read, $13.50 of $35; 1 with a blocker, 0 confirmed, 1 not judged" in out.getvalue(), out.getvalue()
    assert not [n for n in os.listdir(G.folder()) if n.startswith("tree-")]
    # the audit is given it to judge, and its word is kept
    said = {"outcomes": [{"sha": a["sha"], "outcome": "confirmed", "why": "read"}], "decisions": [], "look_at": [], "budget_usd": 9, "note": "", "summary": "s", "areas": [], "deep": "stages", "deep_found": "", "gains": [], "no_less": [], "strategies": [], "trend": {"shows": "", "causes": []}}
    words, texts = [], []

    def auditor(system, text, schema, cwd, most, resume=None, before=0.0):
        texts.append(text)
        return (said, "x", 1.0) if text.startswith("TASK: DAY") else ({"summary": "", "findings": [], "missed": [], "wrong": [], "grade": "good", "why": ""}, "x", 9.0)
    with contextlib.redirect_stdout(io.StringIO()):
        assert A.run(ask_one=auditor, put=lambda w: words.append(w) or 79, now=now + 200000) == 0
    assert a["sha"] in texts[-1] and "the shadow of unreviewed Opus stages: 1 of 17 read" in texts[-1] and "1 of 17 read" in open(re.search(r"THE WHOLE, \d+ lines: (\S+)", words[0])[1], encoding="utf-8").read(), texts[-1][-900:]
    assert S.blocks()[0]["outcome"] == "confirmed" and "1 confirmed, 0 not judged" in S.line()
    assert "confirmed 1" in A.card_text(A.card(now)), "the shadow counted among the gate's own blocks"
    # it stops at seventeen, and at its dollars; what it then says
    row = lambda n, **k: {"at": now, "stage": n, "sha": f"{n:040d}", "model": "m", "cost_usd": 1.0, "verdict": "pass", "findings": [], **k}
    assert not S.over([row(n) for n in range(16)]) and S.over([row(n) for n in range(17)]) and S.over([row(1, cost_usd=35.0)])
    assert not S.over([row(n, failed="x") for n in range(30)]) and "so it is dropped" in S.line([row(n) for n in range(17)])
    with contextlib.redirect_stdout(io.StringIO()):
        for n in range(17):
            A.keep("shadow.jsonl", row(100 + n))
        land(27, "a tap"); request(27, 27, "claude-opus-5-6", "s2")
        assert S.run(ask=opus, start=now - 9000) == 0 and len(asked) == 2, "read past its end"


def wider(repo, write, g, land, now):
    """(Stage 1702) What an earlier decision brought, whose turn the deep look is, and the records of the whole setup."""
    import audit_records as R
    day = A.lines(os.path.join(G.folder(), "audits.jsonl"))[0]["day"]
    os.makedirs(os.path.join(repo, "docs"))
    write("docs/TDD_5_MEND_ALL.md", f"# Stage 5\n\nTooling: the {A.called({'day': day}, 1)}.\n"); g("add", "-A"); g("commit", "-qm", "its document")
    land(5, "docs/TDD_5_MEND_ALL.md. Mend all, then ask"); land(6, "a dish")
    before, lands = A.lines(os.path.join(G.folder(), "audits.jsonl")), A.landings(now - 9000)
    got = A.built(before[:1], lands, A.lines(os.path.join(G.folder(), "scorecard.jsonl")), dict(A.card(now), rounds={"a": 1}))
    assert [d["title"] for d in got] == ["Mend all", "Fewer sessions"] and got[0]["landed"] == [f"5 on {R.day(lands[0]['at'])}"] and not got[1]["landed"], got
    assert (got[0]["expected_a_week"], got[0]["on_the_day"], got[0]["now"], got[1]["now"]) == (3, 1.5, 1.0, ""), got
    # one of the first form: its request alone, and said so; "request 7" is not "request 77"
    old = {"day": "2026-12-27", "at": 1, "asked": 7, "said": {"decisions": [{"title": "t", "decision": "implement", "numbers": "n"}]}}
    A.HEADS.update({lands[0]["sha"]: "request 77", lands[1]["sha"]: "(request 7)"})
    row, = A.built([old], lands, [], {})
    assert len(row["landed"]) == 1 and row["landed"][0].startswith(f"{lands[1]['n']} on") and "not this decision's alone" in row["landed_note"], row
    empty = {"hours": 0, "by_model": {}, "rounds": {}, "precision": None, "review_usd": 0}
    assert {A.figure(n, empty) for n in A.FIGURES} == {""}, "a figure made up of an empty card"
    # the deep look: free at first; whatever is picked, no group waits more than DEEP_DAYS, a day being missed now and then or not
    import random
    for seed in range(200):
        rng, past = random.Random(seed), []
        favourite = rng.choice(list(A.AREAS))
        for at in range(60):
            may, since = A.deep(past, at * 86400.0)
            assert at or len(may) == len(A.AREAS)
            assert all(d is None or d <= A.DEEP_DAYS for d in since.values()), (seed, at, since)
            past.append({"at": at * 86400.0, "said": {"deep": favourite if favourite in may else rng.choice(may)}})
            assert at < A.DEEP_DAYS or {a["said"]["deep"] for a in past[-A.DEEP_DAYS - 1:]} == set(A.AREAS), (seed, at)
    # the tables, each from a record of its own
    cache = os.path.dirname(A.inbox_root())

    def put(name, *rows):
        os.makedirs(os.path.dirname(os.path.join(cache, name)), exist_ok=True)
        open(os.path.join(cache, name), "w").write("\n".join(json.dumps(r) for r in rows))
    x = lambda n, kind, h, subject="s": {"n": n, "sha": str(n), "at": now - h * 3600, "kind": kind, "subject": subject}
    four = [x(1204, "fix", 1, "mends 1201's rim, in 1202 s"), x(1203, "fix", 2, "Stages 1201 and 1202: put right"), x(1202, "game", 3), x(1201, "game", 5)]
    said = [r.split("\t") for r in R.fixes(four, lambda f: f["subject"], {1201: 9}).splitlines()]
    assert [(r[1], r[2], r[3], r[4]) for r in said[1:]] == [("1202", "1", "1203(+1h)", ""), ("1201", "2", "1203(+3h) 1204(+4h)", "9")], said
    assert R.gates(cache, now) == "" == R.slots(cache, now) == R.alarms(cache, now) == R.failures(cache, now) == R.sessions(cache)
    at = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(now))
    put("ci_usage/cost-1.json", {"at": at, "conclusion": "success", "wall_min": 10, "runner_min": 30, "waited_min": 1, "by_kind": {"shard": 20}})
    put("ci_usage/cost-2.json", {"at": at, "conclusion": "failure", "wall_min": 20, "runner_min": 40, "by_kind": {"build": 5}})
    assert R.gates(cache, now).splitlines()[1].split("\t")[1:] == ["2", "1", "15.0", "70", "1", "5", "20"], R.gates(cache, now)
    put("ci_failures/1.json", {"entries": {"core": ["a", "b"], "asan": ["a"]}, "v": 2}); put("ci_failures/2.json", {"entries": {"core": ["a"]}})
    assert [r.split("\t")[:2] for r in R.failures(cache, now).splitlines()[1:]] == [["a", "2"], ["b", "1"]]
    put("slots/history.jsonl", *({"at": now, "kind": "test", "rc": rc, "wait_s": w, "run_s": 3600, "peak_gb": 2} for rc, w in ((0, 0), (1, 100), (75, 0))), {"at": now - 9 * 86400, "kind": "test", "rc": 0})
    assert R.slots(cache, now).splitlines()[1].split("\t")[1:] == ["test", "2", "1", "1", "50", "100", "0.0", "3.0", "2"], R.slots(cache, now)
    put("errors/closed.jsonl", {"key": "k:1", "kind": "k", "at": now - 7200, "seen": now - 7200, "told": now - 3600, "fixed": now})
    put("errors/ledger.json", {"open": {"k:2": {"kind": "k", "at": now}}})
    assert R.alarms(cache, now).splitlines()[1] == "k\t1\t1\t1.0\t2.0", R.alarms(cache, now)
    asks = [{"id": 1, "at": now, "stage": 1201, "summary": "Stage 1201 (Playtest\nfound it)"}, {"id": 2, "at": now, "stage": 1202, "summary": "x"}]
    assert [r.split("\t")[1:3] for r in R.playtest(asks, four).splitlines()[1:]] == [["1", "1201"]]
    assert R.clean("/x a.b@mail.example.org AdaLove, adalove", ["AdaLove"]) == "/x (an address) (the user), (the user)"
    # a record whose form changed is a table missing, said so, and no audit lost; a person's address does not get in
    put("slots/history.jsonl", {"at": "never"}); put("inbox/fresh_start.sh", "ask someone@example.org")
    with tempfile.TemporaryDirectory() as d:
        # (Stage 1705) its own command, from another folder: what it imports is found with nothing else on the path
        with tempfile.TemporaryDirectory() as there:
            subprocess.run(["git", "update-ref", "refs/remotes/origin/main", "HEAD"], cwd=repo, check=True)  # (this repository's own may have none, as a train's checkout)
            alone = subprocess.run([sys.executable, "-I", R.__file__, os.path.join(there, "out")], cwd=there, capture_output=True, text=True, env=dict(os.environ, CHEM_REVIEW_REPO=repo))
            assert alone.returncode == 0 and "prompts.tsv" in os.listdir(os.path.join(there, "out")), alone.stderr[-600:]
        without = R.write(d, A.inbox_root(), repo, G.PROJECTS, four, asks, {}, lambda f: f["subject"], now)
        assert "TypeError" in without["slots.tsv"] and "sessions.txt" in without and sorted(os.listdir(d)) == sorted(["prompts", *(set(R.TABLES) - set(without))]), without
        assert open(os.path.join(d, "prompts", "fresh_start.sh")).read() == '"ask (an address)"'


def read_since(now):
    """(Stage 1938) The read after a landing: given to the auditor of its stage with each finding's fate, and a line a stage in landed_reads.tsv."""
    import review_landed as L
    x = A.landings(now - 14 * 86400)[0]
    kept = {n: open(L.at(n)).read() if os.path.exists(L.at(n)) else None for n in (L.READS, L.LEDGER)}
    try:
        for n in kept:
            open(L.at(n), "w").close()
        assert A.read_after(x) == "none yet." and A.landed_reads() == ""
        A.keep(L.READS, {"at": 9e8, "tip": x["sha"], "owner": "Flow", "stages": [x["n"], x["n"]], "shas": [x["sha"], x["sha"]], "model": "m", "cost_usd": 3.0, "summary": "s"})
        for k, severity in enumerate(("major", "minor", "minor"), 1):
            A.keep(L.LEDGER, {"id": f"F{k}", "severity": severity, "category": "c", "file": "a", "line": k, "text": f"wrong {k}", "stage": x["n"], "at": 9e8, "owner": "Flow"})
        A.keep(L.LEDGER, {"ref": "F2", "at": 9e8 + 1, "by": "Flow", "refuted": "it is not"})
        said = A.read_after(x)
        assert said.startswith("3 findings") and said.count('"fate": "open"') == 2 and '"fate": "refuted"' in said and "wrong 3" in said, said
        row = A.landed_reads().splitlines()[1].split("\t")
        assert (row[1], row[2], row[5:]) == (str(x["n"]), "Flow", ["1.50", "read", "0", "1", "2", "2", "0", "1"]) and int(row[4]) > 0, row
    finally:
        for n, text in kept.items():
            os.remove(L.at(n)) if text is None else open(L.at(n), "w").write(text)


def drawn(now):
    """(Stage 1924) Three of the rulings carried since the last audit are given to it, whole, with how many there were."""
    import review_rulings as W
    kept = W.carried_since
    row = lambda k: (f"stage-{k}", {"file": "native/tests/c.cpp", "line": k, "was": ["a"], "now": ["b"], "ruling": "refused", "ruled_why": f"because {k}", "at": now, "carried": {"request": 7, "branch": "stage-1", "n": 1}})
    try:
        W.carried_since = lambda since: [row(k) for k in range(5)] if since < now else []
        many, three = A.carried_today(now - 9, 4)
        assert many == 5 and len({x["branch"] for x in three}) == A.CARRIED_A_DAY == 3 and A.carried_today(now - 9, 4) == (many, three) and A.carried_today(now, 4) == (0, [])
        text = lambda carried: A.decide_message(A.card(now), [], [], "", carried=carried)
        assert three[0]["ruled_why"] in text((many, three)) and "5 rulings of the Judge were carried" in text((many, three)) and "were carried" not in text((0, []))
    finally:
        W.carried_since = kept


def trended(now):
    head, A.head_of = A.head_of, lambda x: x["subject"]
    try:
        lands = [{"n": 1300 + k, "sha": str(k), "at": now - k, "kind": kind, "subject": s} for k, (kind, s) in enumerate((("fix", "mends Stage 1302's rim"), ("game", "a"), ("game", "b")))]
        assert A.mended_later(lands) == {1302}, A.mended_later(lands)
    finally:
        A.head_of = head
    trended_figures(now)


def trended_figures(now):
    """(Stage 1711) The trend: each figure by hand, on records made up for it; what the records do not say is left empty."""
    import audit_trend as T
    day = (int(now) // T.DAY - 6) * T.DAY  # (a day's start)
    h = 3600
    # usage: 1 % an hour for two days, then a half; a reset's fall in it takes nothing away
    pct, usage = 50, []
    for k in range(0, 97):
        usage.append((day + k * h, int(pct) if k < 30 else int(pct) - 80))
        pct += 1 if k < 48 else 0.5
    curve = T.Curve(usage)
    assert curve.between(day, day + 24 * h) == 24 and curve.between(day - 1, day + h) is None and curve.between(day, day + 200 * h) is None
    assert 22 <= curve.between(day + 24 * h, day + 48 * h) <= 24, "a reset counted as usage given back"
    x = lambda n, kind, at: {"n": n, "sha": str(n), "at": at, "kind": kind, "subject": f"s{n}"}
    lands = [x(n, "game", day + n * h) for n in range(1, 13)] + [x(20, "fix", day + 5 * h), x(21, "tooling", day + 6 * h), {**x(22, "game", day + 50 * h), "kind_before": "fix"}, {**x(23, "game", day + 60 * h), "words": True}]
    asks = [{"id": 1, "at": day + 48 * h, "stage": 22, "author": {"session": "s22"}, "history": [{"at": day + 46 * h, "verdict": "asked again"}]}, {"id": 2, "at": day + 59 * h, "stage": 23, "kind": "question"}]
    runs = [{"at": day + 49 * h, "cost_usd": 6.0}]
    f = T.figures(day, day + 24 * h, curve, lands, runs, asks)
    assert (f[T.MAIN], f[T.FIGURES[1]], f[T.FIGURES[2]], f[T.FIGURES[5]], f["fix"]) == (0.5, 14 / 24, 12, None, 1), f
    f = T.figures(day + 48 * h, day + 72 * h, curve, lands, runs, asks)
    assert (f[T.FIGURES[5]], f[T.FIGURES[6]], f[T.FIGURES[7]]) == (3.0, 4.0, 2), f  # (a question is no ask of a sign-off)
    assert T.figures(day, day + h, curve, lands, runs, asks)[T.MAIN] is None, "a figure of one per cent"
    # the forecast: the lower of its two ceilings, in the week it was made in
    at = T.RESET - 5 * T.WEEK + 100 * h
    ten = [x(n, "game", at - 50 * h) for n in range(10)] + [x(50, "game", at - T.WEEK), x(51, "fix", at - h)]
    assert T.forecast(at, [(at - h, 20)], ten) == 10 and T.forecast(at, [(at - h, 20)], ten + [x(60 + n, "game", at - h) for n in range(6)]) == 80
    assert T.forecast(at, [(at - h, 1)], ten) is None and T.forecast(at, [(at - 101 * h, 20)], ten) is None
    # the strategies: an audit's stage and those told by hand; before and since; what began with it; an end by the same words
    where = os.path.join(G.folder(), "trend")
    clock = lambda t: time.strftime("%Y-%m-%d %H:%M", time.gmtime(t))
    T.note(where, ["Reviews first", "--began", clock(day + 24 * h), "--by", "the user"]); T.note(where, ["Fewer  sessions", "--began", clock(day + 72 * h), "--figure", "asks a landing"])
    T.note(where, ["Reviews first", "--ended", clock(day + 48 * h)])
    with contextlib.redirect_stderr(io.StringIO()):
        for wrong in (["Reviews frist", "--ended"], ["x", "--figure", "luck"], ["x", "--began", "noon"]):
            try:
                T.note(where, wrong)
                raise AssertionError(f"kept: {wrong}")
            except SystemExit:
                pass
    every = T.strategies(where, [{"at": day + 30 * h, "what": "Stage 21: s21", "by": "audit 2026-12-27, decision 1", "figure": T.MAIN}])
    assert [(s["what"], bool(s.get("ended"))) for s in every] == [("Reviews first", True), ("Stage 21: s21", False), ("Fewer sessions", False)], every
    one, two, three = (T.effect(s, every, day + 96 * h, curve, lands, runs, asks) for s in every)
    assert (one["main_before"], one["main_since"], one["hours"], one["game"], one["with"]) == (0.5, 0.0, 24, (12, 0), ["Stage 21: s21"]), one
    assert two["with"] == ["Reviews first"] and three["with"] == [] and (three["before"], three["since"]) == (2, None), (two, three)
    # the tables whole; the monitor forgets its oldest readings, the copy does not; a day's dollars are kept once
    root = os.path.join(where, "root"); os.makedirs(root)
    state = lambda rows: json.dump({"usage": rows, "week_hist": [[usage[60][0], 300, 170]]}, open(os.path.join(root, "efficiency.json"), "w"))
    title = lambda s: {"j": "Judge", "s22": "Flow", "w": "Watch 2"}.get(s, "Year1")
    spent = [(day + 50 * h, "j", "m", 1.0), (day + 50 * h, "s22", "m", 20.0), (day + 51 * h, "idle", "m", 5.0), (day + 51 * h, "w", "m", 2.0), (day + 80 * h, "s22", "m", 7.0)]
    make = lambda s: T.tables(root, where, day + 96 * h, day + 40 * h, lands, runs, asks, s, title, (), {22, 21})
    state(usage); first = make(spent); state(usage[40:]); again = make([])
    assert first == again and first["trend.tsv"] and "until" in first["strategies.tsv"], "readings or dollars lost with the monitor's"
    row = next(r.split("\t") for r in first["trend.tsv"].splitlines() if r.startswith(time.strftime("%m-%d 00:00", time.gmtime(day + 48 * h))) and r.count("\t") > 8)
    assert row[3:5] == ["2", "1"] and row[7:9] == ["0", "0"] and row[11:] == ["4.0", "2.0", "25", "5", "6", "1", "0", "2", "3", "12.5", "3.0", "1.5", "2.8"], row
    assert row[5:7] == ["1", "1"], row  # (Stage 1938: words alone; by the rule before)
    assert T.split(day, [(day + h, "a", "m", 1.0)], lands, asks, [], title)["idle_usd"] is None, "told of a day before anyone kept who wrote a stage"
    assert "\t300\t170" in first["trend.tsv"] and T.tables(root + "x", where + "x", now, now, [], [], [], [], title) == {"trend.tsv": "", "strategies.tsv": ""}


def self_test():
    saved = {k: getattr(G, k) for k in ("ROOT", "REPO", "PROJECTS", "MAIN")}, os.environ.get("CHEM_INBOX")
    with tempfile.TemporaryDirectory() as d:
        repo, box = os.path.join(d, "repo"), os.path.join(d, "inbox")
        os.makedirs(os.path.join(repo, "tools", "review")); os.makedirs(os.path.join(repo, "native", "game")); os.makedirs(os.path.join(box, "requests")); os.makedirs(os.path.join(box, "reviews"))
        g = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=repo, check=True, capture_output=True, text=True).stdout.strip()
        try:
            os.environ["CHEM_INBOX"] = box
            G.ROOT = G.REPO = repo
            G.PROJECTS, G.MAIN = os.path.join(d, "projects"), "main"
            assert A.inbox_root() == box, (A.inbox_root(), box)
            now = time.time()
            write = lambda name, text: open(os.path.join(repo, name), "w", encoding="utf-8").write(text)
            write("native/game/a.cpp", "0\n"); write("tools/review/" + A.PROMPT, "audit well\n")
            write("tools/review/required.json", '{"whose": "the user"}')
            write("tools/review/routing.json", json.dumps({"order": ["full"], "routes": {}, "default": "full", "rules": [], "not_read": []}))
            g("init", "-q", "-b", "main"); g("add", "-A"); g("commit", "-qm", "base")
            shas = {}

            def land(n, subject, commits=1):
                g("checkout", "-qb", f"stage-{n}")
                for k in range(commits):
                    write("native/game/a.cpp", f"{n} {k}\n"); g("commit", "-qam", f"Stage {n}: {k}")
                    shas[n, k] = g("rev-parse", "HEAD")
                g("checkout", "-q", "main"); g("merge", "-q", "--no-ff", "-m", f"Merge Stage {n}: {subject}", f"stage-{n}")
            land(1, "a new puzzle", 2); land(2, "the pour made right: fix"); land(3, "tools only: x"); land(4, "a flask")

            def row(n, k, verdict, usd, at, **more):
                r = {"at": at, "sha": shas[n, k], "branch": f"stage-{n}", "since": "", "route": "full", "model": "claude-opus-5-6", "cost_usd": usd,
                     "duration_s": 60, "verdict": verdict, "findings": {"blocker": int(verdict == "block"), "major": 0, "minor": 0}, "lines": 10, **more}
                A.keep("runs.jsonl", r)
            row(1, 0, "block", 1.0, now - 7200)
            row(1, 1, "pass", 0.5, now - 3600, since=shas[1, 0])
            row(4, 0, "pass", 2.0, now - 3000, lines=A.LARGE + 1)
            loads = {shas[1, 0]: {"findings": [finding("blocker"), finding("minor")]}}
            load, G.load = G.load, lambda sha, final=False: loads.get(sha)

            def request(i, n, model, session, **more):
                json.dump({"id": i, "at": now - 8000 + i, "stage": n, "branch": f"stage-{n}", "summary": "", "author": {"session": session, "models": {model: 5}}, **more},
                          open(os.path.join(box, "requests", f"{i}.json"), "w"))
            request(11, 1, "claude-sonnet-5-5", S1); request(12, 2, "claude-opus-5-6", "s2"); request(13, 3, "claude-opus-5-6", "s3")
            request(14, 4, "claude-sonnet-5-5", S1)
            json.dump({"id": 15, "at": now, "stage": None, "branch": "", "summary": "ALARM: main fails x for 4 h. Owner: Stage 2 (Flow, worktree flow)."},
                      open(os.path.join(box, "requests", "15.json"), "w"))

            # what a session spent: each answer once, by its model's price; a reviewer's own run is left out
            def answered(where, name, i, model, at, **use):
                os.makedirs(os.path.join(G.PROJECTS, where), exist_ok=True)
                with open(os.path.join(G.PROJECTS, where, name), "a") as f:
                    f.write(json.dumps({"type": "assistant", "requestId": i, "timestamp": time.strftime("%Y-%m-%dT%H:%M:%S.000Z", time.gmtime(at)),
                                        "message": {"id": i, "model": model, "usage": use}}) + "\n")
            for _ in range(2):
                answered("-x-chem-game-v2", f"{S1}.jsonl", "a", "claude-sonnet-5-5", now - 5000, output_tokens=1_000_000)
            answered("-x-chem-game-v2", f"{S1}.jsonl", "b", "claude-sonnet-5-5", now - 5000 - 2 * 86400, output_tokens=1_000_000)  # before any author was kept; (Stage 1686) never on "a"'s day: the spending is by day
            answered("-x-chem-game-v2", "s3.jsonl", "c", "claude-opus-5-6", now - 5000, output_tokens=1_000_000)   # landed tools alone
            answered("-x-chem-game-v2-inbox-reviews-tree-1", "r.jsonl", "d", "claude-opus-5-6", now - 5000, output_tokens=1_000_000)
            got = A.answers(now - 6000)
            assert [(s, round(c, 2)) for _, s, _, c in got] == [(S1, 10.0), ("s3", 20.0)], got
            open(os.path.join(G.PROJECTS, "-x-chem-game-v2", f"{S1}.jsonl"), "a").write(json.dumps({"type": "x", "customTitle": "Year1"}) + "\n")
            price = lambda m, *n: round(sum(a * p for a, p in zip(n, A.PRICES[m])) / 1e6, 6)
            assert price("claude-opus", 4, 0, 3887, 12154, 801) == 0.049563, "the price of a run in runs.jsonl"  # ($0.0495628)
            assert price("claude-fable", 28, 0, 133556, 1434623, 24910) == 3.420445, price("claude-fable", 28, 0, 133556, 1434623, 24910)

            again = [dict(finding("blocker"), file="native/game/a.cpp", line=1)]  # (Stage 1696) said again of lines unchanged since; of others; and one more with it
            head = g("rev-parse", "HEAD")
            assert A.repeated(head, again, [("f" * 40, again), (head, again)]) == head and A.repeated(head, again, [(head, [dict(again[0], file="b")])]) == ""
            assert A.repeated(head, again + [dict(again[0], category="other")], [(head, again)]) == "" == A.repeated(head, [], [(head, again)])
            b, = A.blocks(spent=A.answers(0))
            assert (b["changed"], b["rounds_to_pass"], b["reviews_to_pass_usd"], b["author_usd_at_most"], b["other_findings"]) == (["native/game/a.cpp"], 1, 0.5, 10.0, 1), b
            c = A.card(now)
            s, o = c["by_model"]["claude-sonnet"], c["by_model"]["claude-opus"]
            assert (s["game"], s["author_usd"], s["review_usd"], s["usd_per_game_landing"]) == (2, 10.0, 3.5, 6.75), s
            per = A.meter.FIRST["per_usd"]  # (Stage 1726) each model's dollars by its own weight: Sonnet wrote, Opus reviewed
            assert abs(s["pct_per_game_landing"] - (10.0 * per["sonnet"][0] + 3.5 * per["opus"][0]) / 2) < 0.001, s
            assert abs(c["review_pct"] - 3.5 * per["opus"][0]) < 0.01, c["review_pct"]
            assert (o["game"], o["fix"], o["tooling"], o["author_usd"], o["escapes_per_100"]) == (0, 1, 1, 0, 50.0), o
            assert c["hours"] < 3 and "not judged 1" in A.card_text(c), A.card_text(c)

            lands = A.landings(now - 9000)
            assert {x["n"]: x["kind"] for x in lands} == {1: "game", 2: "fix", 3: "tooling", 4: "game"}, lands
            import landing_kind  # (Stage 1674) told by the files a merge changed: a subject of the game's with a test alone is tooling
            assert landing_kind.kind("Merge Stage 5: a dish", ["native/tests/game/test_a.cpp"]) == "tooling"
            order = A.sample(lands, A.runs(), A.requests(), 7)
            assert {x["n"] for x, _ in order[:2]} == {2, 4} and [x["n"] for x, _ in order[2:]] == [1], order  # must: 2 broke main, 4 large with no finding
            assert order == A.sample(lands, A.runs(), A.requests(), 7) and [x["n"] for x, _ in A.sample(lands, A.runs(), A.requests(), 7, {2, 4})] == [1]

            # the audit whole: the ideas' file is what it is given, its decisions are marked there and asked of the inbox
            asked, answers = [], {
                "decisions": [{"idea": 1, "title": "Mend all", "decision": "implement", "how": "refuse a round\nwith no mend", "numbers": "4 rounds", "users_word": False, "figure": "rounds a branch", "gain": 3},
                              {"idea": 0, "title": "Fewer sessions", "decision": "shadow", "how": "drop a name from required.json", "numbers": "1 case", "users_word": False, "figure": "another", "gain": 1.5}],
                "trend": {"shows": "It went down on 12-27.", "causes": [{"cause": "Two changes at once.", "sure": "a guess", "separates": "One ended for a day."}]},
                "strategies": [{"strategy": "Stage 3", "moved": "cannot tell", "why": "2 landings"}],
                "look_at": [1], "budget_usd": 9.5, "note": "follow the trains",
                "outcomes": [{"sha": shas[1, 0], "outcome": "confirmed", "why": "true"}, {"sha": "f" * 40, "outcome": "petty", "why": "not in the list"}],
                "summary": "They work.", "areas": [{"area": "CI", "said": "12 minutes a gate"}], "deep": "machines", "deep_found": "It waits.", "gains": [], "no_less": [{"place": "stage-9, place 1", "holds": False, "why": "an easier vessel"}]}
            fails, given = set(), {}
            open(os.path.join(box, "efficiency.log"), "w").write("usage on pace\n")

            def auditor(system, text, schema, cwd, most, resume=None, before=0.0):
                task = text.split()[1].strip(".")
                asked.append((task, text, most, resume, os.path.exists(os.path.join(cwd, "native/game/a.cpp")), before))
                if task == "DAY":
                    given.update({n: open(os.path.join(cwd, "AUDIT", n), encoding="utf-8").read() for n in os.listdir(os.path.join(cwd, "AUDIT")) if os.path.isfile(os.path.join(cwd, "AUDIT", n))})
                if task in fails:
                    e = G.Unknown("no answer"); e.usd = 0.25
                    raise e
                return {"BLIND": {"summary": "s", "findings": [finding("major", "BLINDLY")]}, "DAY": answers,
                        "COMPARE": {"missed": [finding("major", "nobody said it")], "wrong": [], "grade": "fair", "why": "so"}}[task], "sess", 1.0
            put = []
            run = lambda **k: A.run(ask_one=auditor, put=lambda words: put.append(words) or 77, now=now, **k)
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()) as err:
                assert run() == 2 and "input of every audit" in err.getvalue() and not asked, "gone on without the ideas"
                open(A.ideas_path(), "w", encoding="utf-8").write(IDEAS)
                fails.add("DAY")
                assert run() == 2 and not put and open(A.ideas_path(), encoding="utf-8").read() == IDEAS
                assert run(if_due=True) == 0 and [a[0] for a in asked].count("DAY") == 1, "a failed audit tried again at once"
                fails.clear(); os.remove(os.path.join(G.folder(), "audits.jsonl")); asked.clear()
                assert run(if_due=True) == 0
            tasks = [a[0] for a in asked]
            assert asked[1][5] == 1.0 and '"default": "full"' in asked[-1][1] and '"whose": "the user"' in asked[-1][1], "the day's decision without the rules it decides on"
            assert asked[-1][2] >= A.DECIDE_USD and f"${asked[-1][2]:.2f}" in asked[-1][1][:80], asked[-1][1][:80]
            assert tasks[-1] == "DAY" and tasks[:2] == ["BLIND", "COMPARE"] and asked[1][3] == "sess" and asked[0][4], tasks
            assert "it is wrong" not in asked[0][1] and "no finding" not in asked[0][1], "told of its reviews before it judged"
            assert "Mend all, then ask" in asked[-1][1] and "nobody said it" in asked[-1][1] and shas[1, 0] in asked[-1][1]
            assert sum(1.0 for _ in tasks) <= A.FIRST_USD, tasks
            text = open(A.ideas_path(), encoding="utf-8").read()
            assert "each commit.\n   - **" in text and "Fable: implement.** refuse a round with no mend Numbers: 4 rounds\n2. **Narrower" in text, text
            assert "3. **Fewer sessions.** (Fable's own" in text and text.index("3. **Fewer") < text.index("## When to drop it"), text
            assert "(Waits for the user's word.)" in text and text.endswith("1. Costs as much as Opus.\n"), text
            assert asked[-1][4] and given["efficiency.log"] == "usage on pace\n" and "- train.log" in given["README.md"] and "(none yet)" in given["README.md"], given.keys()
            assert "figure then and now\n" in given["README.md"] and "MISSING today: nothing kept" in given["README.md"] and "fixes.tsv" in given, given["README.md"]
            assert "\tYear1\tclaude-sonnet-5-5\t10.00" in given["spending.tsv"] and "\t1\tgame\tclaude-sonnet\t" in given["landings.tsv"], given
            assert "none, this is the first" in asked[-1][1]
            short, = put  # (Stage 1726) the request: every decision with its line in the whole, which is kept beside the reviews
            whole = os.path.join(G.folder(), f"audit_{time.strftime('%Y-%m-%d', time.gmtime(now))}.md")
            words = open(whole, encoding="utf-8").read()
            assert len(short) <= A.ASK_MOST and whole in short and "ALL 2 DECISIONS" in short and short.count("FOR THE USER, AT ONCE") == 1, short
            for k, made in enumerate(answers["decisions"], 1):
                line = int(re.search(rf"^{k}\. .*?, line (\d+)\.", short, re.M)[1])
                assert words.split("\n")[line - 1].startswith(f"{k}. ") and made["title"] in words.split("\n")[line - 1], (k, line, short)
            assert words.split("\n")[int(re.search(r"the trend line (\d+)", short)[1]) - 1].startswith("THE TREND."), short
            assert "The meter: list dollars in 1 % of a week" in words and "the mix of work it was fitted on" in words
            many = {**answers, "summary": "s" * 4000, "decisions": [{**answers["decisions"][0], "title": f"decision number {i}", "how": "words\n2. its own, not a decision " * 90} for i in range(9)]}
            long = A.in_short(A.told("d", many, [], A.card(now), 1.0, 1, 0, 9.0), "/kept", many)
            rows = A.told("d", many, [], A.card(now), 1.0, 1, 0, 9.0).split("\n")
            assert all(f"decision number {k - 1}: " in rows[int(n) - 1] for k, n in re.findall(r"^(\d)\. .*?, line (\d+)\.", long, re.M) for k in [int(k)]), long
            assert len(long) <= A.ASK_MOST and all(f"decision number {i}: " in long for i in range(9)) and "THE WHOLE, " in long, len(long)
            assert "trend.tsv" in given["README.md"] and "<trend.tsv>" in asked[-1][1] and "<strategies.tsv>" in asked[-1][1]  # (Stage 1711)
            for part in ("THE TREND. It went down on 12-27.", "- a guess: Two changes at once. What would separate it: One ended for a day.", "- Stage 3: cannot tell. 2 landings", "They work.", "idea 1, Mend all: IMPLEMENT", "FOR THE USER, AT ONCE", "nobody said it", "right 100%", "THE DEEP LOOK: machines (CI, the host machine). It waits.", "- CI: 12 minutes a gate", "- prompts: NOT LOOKED AT",
                         "Expected: +3 a week, by rounds a branch", "one of them is built at a time", "- none judged"):
                assert part in words, (part, words)
            out = A.lines(os.path.join(G.folder(), "outcomes.jsonl"))
            assert [(x["sha"], x["outcome"]) for x in out] == [(shas[1, 0], "confirmed")], out
            assert A.blocks()[0]["outcome"] == "confirmed" and A.card(now)["audit_usd"] > 0
            with contextlib.redirect_stdout(io.StringIO()) as said:
                assert run(if_due=True) == 0 and "not due" in said.getvalue() and len(put) == 1
            # a compare that fails leaves what was seen blind
            fails.add("COMPARE")
            one = A.looked_at(dict(lands[0]), "x", "s", A.runs(), auditor)
            fails.clear()
            assert one["failed"] and one["blind"]["findings"] and one["cost_usd"] == 1.25, one
            stopped(d, run_dir=repo)
            # its budget: the first three's, then its own word within the bounds; one at a time
            said_ = lambda *usd: [{"said": {"budget_usd": u}} for u in usd] + [{"failed": "x"}]
            assert [A.budget(said_(*u)) for u in ((), (9, 9), (9, 9, 9), (9, 9, 1), (9, 9, 99))] == [15, 15, 9, 5, 25]
            assert A.budget([{"said": {}}] * 3) == 15 and "for the next it asks $9.50" in words
            import fcntl
            with open(os.path.join(G.folder(), "audit.lock"), "w") as held, contextlib.redirect_stdout(io.StringIO()) as said:
                fcntl.flock(held, fcntl.LOCK_EX)
                assert run() == 0 and "one is running" in said.getvalue() and len(put) == 1
            d_ = {"title": "x", "how": "a lighter route in routing.json", "decision": "implement", "users_word": False}
            for own in ("cut CLAUDE.md to a page", "a hook refuses it", "loosen the pace test", "skip the tests of tools", "rewrite git history", "make a release each week", "a permission for push", "pay for more runners"):
                assert A.held({**d_, "how": own}), own
            for free in ("rest two sessions", "run the review after the gate", "a shorter handover", "add a test of the tool"):
                assert not A.held({**d_, "how": free}), free
            assert not A.held(d_) and A.held({**d_, "users_word": True}) and A.held({**d_, "how": "required.json"}) and not A.held({**d_, "users_word": True, "decision": "reject"})
            # the next audit: its own note comes back, and the stage it asked for is looked at first, though looked at before
            asked.clear()
            with contextlib.redirect_stdout(io.StringIO()):
                assert A.run(ask_one=auditor, put=lambda words: 78, now=now + 86400) == 0
            assert "Stage 1 as it landed" in asked[0][1] and "follow the trains" in asked[-1][1], [a[1][:60] for a in asked]
            wider(repo, write, g, land, now)
            drawn(now)
            read_since(now)
            assert not [n for n in os.listdir(G.folder()) if n.startswith("tree-")] and len(g("worktree", "list").splitlines()) == 1
            G.load = load
            A.keep("runs.jsonl", {"at": now, "sha": "b" * 40, "branch": "stage-9", "since": "", "route": "full", "model": "claude-opus-5-6", "cost_usd": 0, "without_gate": "the pace-hold is the Mac's"})
            assert "(WITHOUT_GATE): 1; stage-9: the pace-hold is the Mac's" in A.card_text(A.card(now)), A.card_text(A.card(now))
            worded(repo)
            trended(now)
            shadowed(box, repo, write, g, request, now)
        finally:
            for k, v in saved[0].items():
                setattr(G, k, v)
            if "load" in locals():
                G.load = load
            os.environ.pop("CHEM_INBOX") if saved[1] is None else os.environ.__setitem__("CHEM_INBOX", saved[1])
    print("review_audit: self-test ok")
    return 0
