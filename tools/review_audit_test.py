"""tools/review_audit.py's self-test (Stage 1632): a repository, reviews and requests of its own, and an auditor played by the test."""
import contextlib
import io
import json
import os
import subprocess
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
    return {"severity": severity, "category": "c", "file": "a.cpp", "line": 1, "text": text}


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


def self_test():
    saved = {k: getattr(G, k) for k in ("ROOT", "REPO", "PROJECTS", "MAIN")}, os.environ.get("CHEM_INBOX")
    with tempfile.TemporaryDirectory() as d:
        repo, box = os.path.join(d, "repo"), os.path.join(d, "inbox")
        os.makedirs(os.path.join(repo, "tools", "review")); os.makedirs(os.path.join(box, "requests")); os.makedirs(os.path.join(box, "reviews"))
        g = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=repo, check=True, capture_output=True, text=True).stdout.strip()
        try:
            os.environ["CHEM_INBOX"] = box
            G.ROOT = G.REPO = repo
            G.PROJECTS, G.MAIN = os.path.join(d, "projects"), "main"
            assert A.inbox_root() == box, (A.inbox_root(), box)
            now = time.time()
            write = lambda name, text: open(os.path.join(repo, name), "w", encoding="utf-8").write(text)
            write("a.cpp", "0\n"); write("tools/review/" + A.PROMPT, "audit well\n")
            write("tools/review/required.json", '{"whose": "the user"}')
            write("tools/review/routing.json", json.dumps({"order": ["full"], "routes": {}, "default": "full", "rules": [], "not_read": []}))
            g("init", "-q", "-b", "main"); g("add", "-A"); g("commit", "-qm", "base")
            shas = {}

            def land(n, subject, commits=1):
                g("checkout", "-qb", f"stage-{n}")
                for k in range(commits):
                    write("a.cpp", f"{n} {k}\n"); g("commit", "-qam", f"Stage {n}: {k}")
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
            load, G.load = G.load, lambda sha: loads.get(sha)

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
            answered("-x-chem-game-v2", f"{S1}.jsonl", "b", "claude-sonnet-5-5", now - 90000, output_tokens=1_000_000)  # before any author was kept
            answered("-x-chem-game-v2", "s3.jsonl", "c", "claude-opus-5-6", now - 5000, output_tokens=1_000_000)   # landed tools alone
            answered("-x-chem-game-v2-inbox-reviews-tree-1", "r.jsonl", "d", "claude-opus-5-6", now - 5000, output_tokens=1_000_000)
            got = A.answers(now - 6000)
            assert [(s, round(c, 2)) for _, s, _, c in got] == [(S1, 10.0), ("s3", 20.0)], got
            open(os.path.join(G.PROJECTS, "-x-chem-game-v2", f"{S1}.jsonl"), "a").write(json.dumps({"type": "x", "customTitle": "Year1"}) + "\n")
            price = lambda m, *n: round(sum(a * p for a, p in zip(n, A.PRICES[m])) / 1e6, 6)
            assert price("claude-opus", 4, 0, 3887, 12154, 801) == 0.049563, "the price of a run in runs.jsonl"  # ($0.0495628)
            assert price("claude-fable", 28, 0, 133556, 1434623, 24910) == 3.420445, price("claude-fable", 28, 0, 133556, 1434623, 24910)

            b, = A.blocks(spent=A.answers(0))
            assert (b["changed"], b["rounds_to_pass"], b["reviews_to_pass_usd"], b["author_usd_at_most"], b["other_findings"]) == (["a.cpp"], 1, 0.5, 10.0, 1), b
            c = A.card(now)
            s, o = c["by_model"]["claude-sonnet"], c["by_model"]["claude-opus"]
            assert (s["game"], s["author_usd"], s["review_usd"], s["usd_per_game_landing"]) == (2, 10.0, 3.5, 6.75), s
            assert (o["game"], o["fix"], o["tooling"], o["author_usd"], o["escapes_per_100"]) == (0, 1, 1, 0, 50.0), o
            assert c["hours"] < 3 and "not judged 1" in A.card_text(c), A.card_text(c)

            lands = A.landings(now - 9000)
            assert {x["n"]: x["kind"] for x in lands} == {1: "game", 2: "fix", 3: "tooling", 4: "game"}, lands
            order = A.sample(lands, A.runs(), A.requests(), 7)
            assert {x["n"] for x, _ in order[:2]} == {2, 4} and [x["n"] for x, _ in order[2:]] == [1], order  # must: 2 broke main, 4 large with no finding
            assert order == A.sample(lands, A.runs(), A.requests(), 7) and [x["n"] for x, _ in A.sample(lands, A.runs(), A.requests(), 7, {2, 4})] == [1]

            # the audit whole: the ideas' file is what it is given, its decisions are marked there and asked of the inbox
            asked, answers = [], {
                "decisions": [{"idea": 1, "title": "Mend all", "decision": "implement", "how": "refuse a round\nwith no mend", "numbers": "4 rounds", "users_word": False},
                              {"idea": 0, "title": "Fewer sessions", "decision": "shadow", "how": "drop a name from required.json", "numbers": "1 case", "users_word": False}],
                "look_at": [1], "budget_usd": 9.5, "note": "follow the trains",
                "outcomes": [{"sha": shas[1, 0], "outcome": "confirmed", "why": "true"}, {"sha": "f" * 40, "outcome": "petty", "why": "not in the list"}],
                "summary": "They work."}
            fails, given = set(), {}
            open(os.path.join(box, "efficiency.log"), "w").write("usage on pace\n")

            def auditor(system, text, schema, cwd, most, resume=None, before=0.0):
                task = text.split()[1].strip(".")
                asked.append((task, text, most, resume, os.path.exists(os.path.join(cwd, "a.cpp")), before))
                if task == "DAY":
                    given.update({n: open(os.path.join(cwd, "AUDIT", n), encoding="utf-8").read() for n in os.listdir(os.path.join(cwd, "AUDIT")) if n != "reviews"})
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
            assert "\tYear1\tclaude-sonnet-5-5\t10.00" in given["spending.tsv"] and "\t1\tgame\tclaude-sonnet\t" in given["landings.tsv"], given
            assert "none, this is the first" in asked[-1][1]
            words, = put
            for part in ("They work.", "idea 1, Mend all: IMPLEMENT", "FOR THE USER, AT ONCE", "nobody said it", "right 100%"):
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
            assert [A.budget(said_(*u)) for u in ((), (9, 9), (9, 9, 9), (9, 9, 1), (9, 9, 99))] == [15, 15, 9, 5, 2 * A.PCT_USD / 7]
            assert A.budget([{"said": {}}] * 3) == 15 and "for the next it asks $9.50" in words
            import fcntl
            with open(os.path.join(G.folder(), "audit.lock"), "w") as held, contextlib.redirect_stdout(io.StringIO()) as said:
                fcntl.flock(held, fcntl.LOCK_EX)
                assert run() == 0 and "one is running" in said.getvalue() and len(put) == 1
            d_ = {"title": "x", "how": "a lighter route in routing.json", "decision": "implement", "users_word": False}
            assert not A.held(d_) and A.held({**d_, "users_word": True}) and A.held({**d_, "how": "required.json"}) and not A.held({**d_, "users_word": True, "decision": "reject"})
            # the next audit: its own note comes back, and the stage it asked for is looked at first, though looked at before
            asked.clear()
            with contextlib.redirect_stdout(io.StringIO()):
                assert A.run(ask_one=auditor, put=lambda words: 78, now=now + 86400) == 0
            assert "Stage 1 as it landed" in asked[0][1] and "follow the trains" in asked[-1][1], [a[1][:60] for a in asked]
            assert not [n for n in os.listdir(G.folder()) if n.startswith("tree-")] and len(g("worktree", "list").splitlines()) == 1
        finally:
            for k, v in saved[0].items():
                setattr(G, k, v)
            if "load" in locals():
                G.load = load
            os.environ.pop("CHEM_INBOX") if saved[1] is None else os.environ.__setitem__("CHEM_INBOX", saved[1])
    print("review_audit: self-test ok")
    return 0
