"""tools/review_landed.py's self-test (Stage 1788): a repository, its runs, requests and claims of its own, and a reviewer played by the test."""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import time

import peers
import review_audit as A
import review_gate as G
import review_landed as L

OPUS = "claude-opus-5-6"
H = 3600


def self_test():
    saved = {k: getattr(G, k) for k in ("ROOT", "REPO", "MAIN")}, {k: os.environ.get(k) for k in ("CHEM_INBOX", "PEERS_DIR", "CLAUDE_CODE_SESSION_ID")}
    with tempfile.TemporaryDirectory() as d:
        try:
            os.environ.update(CHEM_INBOX=os.path.join(d, "inbox"), PEERS_DIR=os.path.join(d, "peers"), CLAUDE_CODE_SESSION_ID="s-flow")
            G.ROOT = G.REPO = os.path.join(d, "repo")
            G.MAIN = "main"
            tested(d, G.REPO, os.environ["CHEM_INBOX"])
        finally:
            for k, v in saved[0].items():
                setattr(G, k, v)
            for k, v in saved[1].items():
                os.environ.pop(k, None) if v is None else os.environ.__setitem__(k, v)
    print("review_landed: self-test ok")
    return 0


def tested(d, repo, box):
    for p in (os.path.join(box, "requests"), os.path.join(box, "reviews"), os.path.join(repo, "tools", "review"), os.path.join(repo, "native", "game"), os.path.join(repo, "docs")):
        os.makedirs(p)
    clock = [time.time() - 100 * H]

    def g(*a):
        clock[0] += 60
        when = f"@{int(clock[0])} +0000"
        return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=repo, check=True, capture_output=True, text=True,
                              env={**os.environ, "GIT_COMMITTER_DATE": when, "GIT_AUTHOR_DATE": when}).stdout.strip()

    def write(name, text):
        with open(os.path.join(repo, name), "w", encoding="utf-8") as f:
            f.write(text)
    write("tools/review/required.json", '{"_": "x",\n "before_landing": true}')
    write("tools/review/routing.json", json.dumps({"order": ["full"], "routes": {"full": {"model": OPUS, "effort": "high", "most_usd": 12}}, "default": "full", "rules": [], "not_read": []}))
    write("tools/review/prompt_v1.md", "review well\n")
    g("init", "-q", "-b", "main"); g("add", "-A"); g("commit", "-qm", "base")

    def land(n, subject, who, files=None, summary=""):
        g("checkout", "-qb", f"stage-{n}")
        os.makedirs(os.path.join(repo, "native", "core"), exist_ok=True)
        for name, text in (files or {f"native/game/{n}.cpp": f"{n}\n"}).items():
            write(name, text)
        g("add", "-A"); g("commit", "-qm", f"Stage {n}: x")
        g("checkout", "-q", "main"); g("merge", "-q", "--no-ff", "-m", f"Merge Stage {n}: {subject}", f"stage-{n}")
        with open(os.path.join(box, "requests", f"{n}.json"), "w") as f:
            json.dump({"id": n, "at": clock[0], "stage": n, "kind": "signoff", "status": "signed", "why": "ok", "summary": summary or f"what {n} does", "author": {"session": "s", "name": who, "models": {OPUS: 1}}}, f)
        return g("rev-parse", "HEAD")
    asked, told, plan = [], [], []

    def ask(route, system, text, tree):
        asked.append((route["model"], system, text, sorted(os.listdir(os.path.join(tree, "native", "game")))))
        got = plan.pop(0) if plan else []
        return got if isinstance(got, dict) else {"structured_output": {"summary": "s", "verdict": "pass", "findings": got, "judged": []}, "modelUsage": {route["model"]: {}}, "total_cost_usd": 2.0}
    finding = lambda severity, stage, text="it is wrong": {"severity": severity, "category": "c", "file": f"native/game/{stage}.cpp", "line": 1, "text": text, "stage": stage}
    runs = {w: [] for w in L.WORKFLOWS}
    ended = lambda w, sha, conclusion="failure", status="completed": runs[w].append({"status": status, "conclusion": conclusion, "headSha": sha, "createdAt": f"{len(runs[w]):04d}"})

    def go(at=None):
        with contextlib.redirect_stdout(io.StringIO()) as out:
            assert L.run(ask=ask, say=lambda who, what: told.append((who, what)), runs_of=runs.get, now=at) == 0
        return out.getvalue()
    # while main asks for a review before a landing nothing is read
    first = land(1, "a cup", "Flow")
    for w in L.WORKFLOWS:
        ended(w, first)
    assert L.start() is None and "still reviewed" in go() and not asked
    off = land(2, "no review before landing", "Watch", {"tools/review/required.json": '{"_": "x",\n "before_landing": false}'})
    # the older of the two workflows' newest finished commits; one cancelled or under way is no report
    three, four, five = land(3, "a flask", "Flow"), land(4, "a new tap", "Year1"), land(5, "a rod", "Flow")
    assert L.reported(runs.get) == first and "0 stages read" in go() and not asked, "read before main reported on it"
    ended("main.yml", five); ended("verify-main.yml", five, "cancelled"); ended("verify-main.yml", five, "", "in_progress")
    assert L.reported(runs.get) == first
    ended("verify-main.yml", four, "success")
    assert L.reported(runs.get) == four and L.reported({**runs, "main.yml": []}.get) == ""
    # a round: each session's stages together, on main as it was reported; 1 landed before the rule, 5 after what was reported
    plan += [[], [finding("major", 3), finding("blocker", 3, "a drop is lost"), finding("minor", 77)], {"is_error": True, "subtype": "error_max_budget_usd", "total_cost_usd": 12.0}]
    said = go()
    assert [r["stages"] for r in A.lines(L.at(L.READS))] == [[2], [3], [4]] and "2 stages read for $16.00" in said, (said, A.lines(L.at(L.READS)))
    model, system, text, there = asked[1]
    assert model == OPUS and system == "review well" and "have LANDED" in text and "+3" in text and "what 3 does" in text and there == ["1.cpp", "3.cpp", "4.cpp"], (text, there)
    found = L.ledger()
    assert [(i, f["severity"], f["stage"], f["owner"]) for i, f in found.items()] == [("F1", "major", 3, "Flow"), ("F2", "blocker", 3, "Flow"), ("F3", "minor", 3, "Flow")], found
    assert len(told) == 1 and told[0][0] == "Flow" and told[0][1].index("F2 blocker") < told[0][1].index("F1 major") and "F3" not in told[0][1], told
    assert not [n for n in os.listdir(G.folder()) if n.startswith("tree-")]
    # once in six hours; then what is new and what gave no answer; past TRIES it is left, and Watch told once
    ended("verify-main.yml", five)
    assert "at most" in go() and len(asked) == 3
    now = time.time()
    plan += [{"is_error": True, "total_cost_usd": 1.0}, []]
    go(now + 7 * H)
    assert [r["stages"] for r in A.lines(L.at(L.READS))][3:] == [[4], [5]] and len(told) == 1
    later = A.lines(L.at(L.READS))
    plan += [{"is_error": True, "subtype": "x", "total_cost_usd": 1.0}]
    go(now + 14 * H)
    assert [w for w, _ in told] == ["Flow", "Watch"] and "Stage 4" in told[1][1] and L.unread(L.start(), five, A.lines(L.at(L.READS)))[0] == [], (told, len(later))
    n = len(asked)
    go(now + 21 * H)
    assert len(asked) == n and len(told) == 2, "read past its tries"
    # (Stage 1871) the model not reached is no try: nothing is told, the round ends, and the stage is read by the next; one left unread is read once Watch says so
    reads = A.lines(L.at(L.READS))
    fails = [{"at": now + k, "stages": [5], "shas": ["five"], "cost_usd": 0, "failed": "limit"} for k in range(9)]
    held_lands, A.landings = A.landings, lambda since: [{"n": 5, "sha": "five", "at": since + 1}]
    held_under, G.under = G.under, lambda a, b: True
    try:
        assert [x["n"] for x in L.unread(0, five, fails)[0]] == [5], "a model not reached counted as a try"
        assert [x["n"] for x in L.unread(0, five, [{**f, "cost_usd": 1} for f in fails])[1]] == [5] and [x["n"] for x in L.unread(0, five, [{**f, "slow": True} for f in fails])[1]] == [5]
    finally:
        A.landings, G.under = held_lands, held_under
    assert reads == A.lines(L.at(L.READS))
    # no new stage for an owner with an open blocker: by the name given or the session's own; a repair passes, and tools
    with open(os.path.join(box, "sessions.tsv"), "w") as f:
        f.write("Flow\ts-flow\nYear1\ts-year1\nWatch\ts-watch\n")
    os.chdir(d)

    def claim(*a, session="s-flow"):
        os.environ["CLAUDE_CODE_SESSION_ID"] = session
        with contextlib.redirect_stdout(io.StringIO()) as out, contextlib.redirect_stderr(out):
            code = peers.main(["claim", *a])
        return code, out.getvalue()
    held, peers.taken_in_repo = peers.taken_in_repo, lambda cwd=None: {k: "landed" for k in range(6)}
    landed_there, peers.own_stage = peers.own_stage, lambda cwd=None: None
    try:
        code, out = claim("--topic", "a new cup")
        assert code == 1 and "a drop is lost" in out and "REPAIR=F2" in out and "F1" not in out, out
        assert claim("--topic", "a new cup", "--who", "Flow", session="s-other")[0] == 1
        assert claim("--topic", "a spoon", session="s-year1") [0] == 0 and claim("--topic", "a tool", "--kind", "tooling")[0] == 0
        assert claim("--topic", "x", "--repair", "F9")[0] == 1 and claim("--topic", "the drop kept", "--repair", "F2, F1")[0] == 0
        assert (peers.read_json(peers.path("claims.json"), [])[-1]["n"], peers.read_json(peers.path("claims.json"), [])[-1]["repairs"]) == (8, ["F2", "F1"])
        assert claim("--topic", "a new cup")[0] == 1, "the repair is claimed, not landed"
        # the ledger unreadable refuses nobody, and says so
        good, L.ledger = L.ledger, lambda *a: 1 / 0
        code, out = claim("--topic", "a bowl")
        L.ledger = good
        assert code == 0 and "was not asked" in out, out
        # its landing mends both; the reviewer is told what it says it mends
        clock[0] = time.time() + 60
        eight = land(8, "the drop kept: a fix of Stage 3", "Flow")
        found = L.ledger()
        assert found["F2"]["mended_by"] == 8 == found["F1"]["mended_by"] and L.is_open(found["F3"]) and claim("--topic", "a new cup")[0] == 0
        for w in L.WORKFLOWS:
            ended(w, eight)
        plan += [[finding("blocker", 8, "The drop is lost still")]]
        go(now + 30 * H)
        assert "It says it mends this finding" in asked[-1][2] and "a drop is lost" in asked[-1][2] and claim("--topic", "a lid")[0] == 1
        # a stage before the repair, landed after the finding, mends nothing; refuted by Watch alone, with why
        def by(session, *a):
            os.environ["CLAUDE_CODE_SESSION_ID"] = session
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()) as err:
                return L.main(list(a)), err.getvalue()
        assert by("s-flow", "refute", "F4", "it is no fault at all, read again")[0] == 1 and by("s-watch", "refute", "F4", "no")[0] == 1 and by("s-watch", "refute", "F9", "it is no fault at all, read")[0] == 1
        assert by("s-watch", "refute", "F4", "it is no fault: the drop is counted above")[0] == 0 and claim("--topic", "a lid")[0] == 0
        # (Stage 1871) said by Watch or the Judge alone; a stage that landed before a finding mends nothing of it
        assert by("s-flow", "own", "F3", "Year1")[0] == 1 and by("s-flow", "mended", "F3", "8")[0] == 1 and by("s-flow", "again", "4")[0] == 1 and L.is_open(L.ledger()["F3"])
        code, said = by("s-watch", "mended", "F3", "3")
        assert code == 1 and "landed before" in said and L.is_open(L.ledger()["F3"]), said
        assert by("s-watch", "own", "F3", "Year1")[0] == 0 and L.ledger()["F3"]["owner"] == "Year1" and by("s-watch", "mended", "F3", "77")[0] == 1
        assert by("s-watch", "mended", "F3", "8")[0] == 0 and L.ledger()["F3"]["mended_by"] == 8
        # (Stage 1871) as make runs it, with -I: the ledger is asked, of the test's own repository (a runner's checkout has no origin/main); the
        # second line finds review_gate by what peers.py put on the path, or fails
        asks = "\n".join([f"import runpy; m = runpy.run_path({peers.__file__!r})", f"import review_gate as G; G.MAIN, G.REPO = {G.MAIN!r}, {str(G.REPO)!r}",
                          "print(repr(m['blocked']({'Nobody'})))"])
        r = subprocess.run([sys.executable, "-I", "-c", asks], capture_output=True, text=True, cwd=d)
        assert r.returncode == 0 and "was not asked" not in r.stderr, r.stderr
    finally:
        peers.taken_in_repo, peers.own_stage = held, landed_there
    # a look stage (SHOW_FIRST.md): a crash holds its session, called minor or not; any other blocker is kept and holds nobody, nor is it told; one
    # that touches the kernel is none, whatever its ask says
    clock[0] = time.time() + 120
    nine = land(9, "a bigger label", "Screen", summary="LOOK: a bigger label")
    ten = land(10, "a bigger boil", "Puzzle", {"native/core/boil.cpp": "10\n"}, summary="LOOK: a bigger boil")
    for w in L.WORKFLOWS:
        ended(w, ten)
    before, off_look = len(told), lambda severity, n, what="": {**finding(severity, n), "never_put_off": what}
    plan += [[off_look("blocker", 9), off_look("minor", 9, "a crash")], [off_look("blocker", 10)]]
    go(now + 40 * H)
    new = [f for f in L.ledger().values() if f["stage"] in (9, 10)]
    assert [(f["stage"], f["severity"], bool(f.get("look"))) for f in new] == [(9, "major", True), (9, "blocker", False), (10, "blocker", False)], new
    assert ["This is a look stage" in a[2] for a in asked[-2:]] == [True, False] and "a look (holds nobody)" in L.told(new[0]), asked[-2:]
    assert [w for w, _ in told[before:]] == ["Screen", "Puzzle"] and new[0]["id"] not in told[before][1], told[before:]
    assert [f["id"] for f in L.open_blockers(["Screen"])] == [new[1]["id"]] and L.is_look({"n": 9, "sha": nine}, A.requests())
    # the audit's word on a block is by the stage that landed it
    assert [(b["branch"], b["sha"]) for b in L.blocks()] == [("stage-3", three), ("stage-8", eight), ("stage-9", nine), ("stage-10", ten)] and "outcome" not in L.blocks()[0]
    A.keep("outcomes.jsonl", {"sha": three, "outcome": "confirmed", "why": "read"})
    assert L.blocks()[0]["outcome"] == "confirmed"
    # the trial's figures, and each stop
    base = 1_000_000_000
    lands = [{"n": 912, "sha": "c", "at": base + 100 * H, "kind": "game", "subject": "new"}, {"n": 911, "sha": "b", "at": base + 10 * H, "kind": "fix", "subject": "Stage 910 mended"},
             {"n": 910, "sha": "a", "at": base, "kind": "game", "subject": "a cup"}, {"n": 909, "sha": "z", "at": base - H, "kind": "game", "subject": "before"}]
    f = lambda hours, severity="major", **more: {"id": "F", "at": base + hours * H, "severity": severity, "stage": 10, **more}
    head, A.head_of = A.head_of, lambda x: x["subject"]
    try:
        figure = lambda found, notes=(): [(value, stop) for _, value, _, stop in L.figures(base + 101 * H, base, lands, found, notes, "2.0")]
        rows = figure([f(1), f(1, mended_at=base + 9 * H), f(60), f(1, "minor"), f(1, refuted="x"), f(1, look=True)])
        assert rows == [("2.0", False), ("1 of 1", False), ("1 of 4", False), ("1", False), ("0", False), ("0", False)], rows
        assert not figure([f(1)] * 10)[3][1] and figure([f(1)] * 11)[3] == ("11", True)
        assert not figure([], [{"note": "red", "hours": 12}])[4][1] and figure([], [{"note": "red", "hours": 12}, {"note": "red", "hours": 0.5}])[4] == ("12.5", True)
        assert figure([], [{"note": "save"}])[5] == ("1", True)
    finally:
        A.head_of = head
    # a session with much landed has several reads; an unknown author's stage is Watch's
    many = [{"n": 100 + k, "sha": three, "at": 0} for k in range(L.STAGES_MOST + 1)]
    routing = G.rules("routing.json")
    assert [(w, len(p)) for w, p in L.groups(many, [], routing)] == [("Watch", L.STAGES_MOST), ("Watch", 1)]
    most, L.LINES_MOST = L.LINES_MOST, 1
    assert [len(p) for _, p in L.groups(many[:3], [], routing)] == [1, 1, 1]
    L.LINES_MOST = most
    assert off and "stage" in L.schema()["properties"]["findings"]["items"]["required"] and "stage" not in G.SCHEMA["properties"]["findings"]["items"]["required"]
