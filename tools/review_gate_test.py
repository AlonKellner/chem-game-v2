"""The self-test of tools/review_gate.py (Stage 1591): a repository, an inbox and sessions' records of its own; the locks asked are
the real ones, inbox.decide, land.signed_off and the train's unreviewed."""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import review_gate as R  # noqa: E402

SONNET, OPUS, FABLE = "claude-sonnet-5-5", "claude-opus-5-6", "claude-fable-5-2"
BY = {SONNET: "Claude Sonnet 5.5", OPUS: "Claude Opus 5.6", FABLE: "Claude Fable 5.2"}
FLOW, CHEM, RUN = ("11111111-1111-1111-1111-111111111111", "22222222-2222-2222-2222-222222222222",
                   "33333333-3333-3333-3333-33333333333")


class Bench:
    def __init__(self, d):
        self.d, self.repo = d, os.path.join(d, "repo")
        self.projects = os.path.join(d, "projects")
        os.makedirs(os.path.join(self.projects, "p"))
        os.makedirs(self.repo)
        os.makedirs(os.path.join(d, "inbox"))
        self.runs, self.clock, self.stage = 0, int(time.time()) - 5000, 0
        self.git("init", "-q", "-b", "main")
        self.put("start", {"native/core/a.cpp": "1\n", "tools/x.py": "1\n", "data/puzzles/p.json": "{}\n"}, OPUS)
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")
        with open(os.path.join(d, "inbox", "sessions.tsv"), "w") as f:
            f.write(f"Flow\t{FLOW}\nChem\t{CHEM}\n")
        self.session(FLOW, SONNET)
        self.session(CHEM, OPUS)

    def git(self, *a, ok=(0,)):
        when = f"{self.clock} +0000"
        r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false", *a], cwd=self.repo,
                           capture_output=True, text=True, env=dict(os.environ, GIT_AUTHOR_DATE=when, GIT_COMMITTER_DATE=when))
        assert r.returncode in ok, (a, r.stderr)
        return r.stdout.strip()

    def put(self, message, files, model=SONNET):
        self.clock += 10
        for f, text in files.items():
            os.makedirs(os.path.dirname(os.path.join(self.repo, f)), exist_ok=True)
            with open(os.path.join(self.repo, f), "w") as o:
                o.write(text)
        self.git("add", "-A")
        self.git("commit", "-q", "--allow-empty", "-m", message + (f"\n\nCo-Authored-By: {BY[model]} <noreply@anthropic.com>" if model else ""))
        return self.git("rev-parse", "HEAD")

    def main(self, message, files):
        """A commit put on main; the branch checked out again."""
        here = self.git("rev-parse", "--abbrev-ref", "HEAD")
        self.git("checkout", "-q", "main")
        self.put(message, files, OPUS)
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")
        self.git("checkout", "-q", here)

    def session(self, sid, model, text="", n=3):
        with open(os.path.join(self.projects, "p", f"{sid}.jsonl"), "a") as f:
            for _ in range(n):
                f.write(json.dumps({"type": "assistant", "timestamp": time.strftime("%Y-%m-%dT%H:%M:%S.000Z", time.gmtime()),
                                    "message": {"model": model, "content": text}}, separators=(",", ":")) + "\n")

    def branch(self, files, model=SONNET):
        self.stage += 1
        self.git("checkout", "-q", "-b", f"stage-{self.stage}", "main")
        return self.put(f"Stage {self.stage}: x", files, model)

    def reviewed(self, tip, verdict="pass", findings=(), since="", route=None, model=None, said=True, **over):
        """The record a run of make review would keep for TIP."""
        self.runs += 1
        sid = f"{RUN}{self.runs % 10}"[:36] if self.runs < 10 else f"44444444-4444-4444-4444-4444444444{self.runs:02d}"
        routing = R.rules("routing.json")
        route = route or R.route_of(R.changed(since or over.get("on", ""), tip), routing)
        if not over.get("final") and not over.pop("as_before", False):  # (as_before: from before Stage 1734, the route's own model each round)
            route = R.by_round(route, routing)
        model = model or routing["routes"][route]["model"]
        if said:
            self.session(sid, model, f"the commit {tip}")
        rec = {"format": 1, "sha": tip, "branch": f"stage-{self.stage}", "base": "b", "since": since, "verdict": verdict, "summary": "s", "findings": list(findings),
               "prompt": "v1", "prompt_sha256": R.prompts()["v1"][0], "route": route, "model": model, "effort": "high", "session": sid,
               "usage": {}, "cost_usd": 1.0, "duration_s": 60.0, "at": time.time(), **over}
        R.save(rec)
        return rec

    def ask(self, session=FLOW, **over):
        import inbox
        tip = self.git("rev-parse", "HEAD")
        e = {"id": inbox.next_id(), "at": time.time(), "kind": "signoff", "status": "open", "history": [], "stage": self.stage,
             "branch": f"stage-{self.stage}", "head": tip[:9], "summary": "s", "author": R.author(tip, inbox.root(), {"CLAUDE_CODE_SESSION_ID": session}), **over}
        inbox.save(e)
        return e


THIRD = "another thing is tested here than how many reads there are"  # (Stage 1767)
BLOCKER = {"severity": "blocker", "category": "correctness", "file": "a", "line": 1, "text": "wrong"}


CLAUDE = """#!/usr/bin/env python3
import json, os, sys
args, told = sys.argv[1:], sys.stdin.read()
at = lambda k: args[args.index(k) + 1]
here = os.path.dirname(os.path.abspath(__file__))
n = len([f for f in os.listdir(here) if f.startswith("told")])
open(os.path.join(here, f"told{n}"), "w").write(told)
said = json.load(open(os.path.join(here, "answers.json")))[n]
assert "judged" in json.loads(at("--json-schema"))["required"]
sid = f"66666666-6666-6666-6666-66666666{n:04d}"
with open(os.path.join(here, "projects", "p", sid + ".jsonl"), "w") as f:
    f.write(json.dumps({"type": "assistant", "timestamp": "2099-01-01T00:00:00.000Z", "message": {"model": at("--model"), "content": told}}, separators=(",", ":")) + "\\n")
print(json.dumps({"structured_output": {"summary": "s", "findings": [], "verdict": "pass", **said}, "modelUsage": {at("--model"): {}}, "session_id": sid,
                  "total_cost_usd": 0.5, "usage": {}, "subtype": "success"}))
"""


def own_lines(t):
    """(Stage 1668; the user, 2026-12-27) A stage's own test, never on main, may go where no cover is lost; main's never so."""
    routing = R.rules("routing.json")
    base = t.main("two tests", {"native/tests/m.cpp": "CHECK(a < 0.1);\n// between\nCHECK(b);\n"})
    mine = "CHECK(a < 0.1);\n// between\nCHECK(b);\n// mine\nCHECK(c == 7);\n"
    first = t.branch({"native/tests/m.cpp": mine, "tools/x.py": "5\n"})
    base = R.git("merge-base", R.MAIN, first)

    def places(files, since=first, frm=None):
        t.git("checkout", "-q", "-B", f"stage-{t.stage}", since)
        tip = t.put("next", files)
        return R.to_judge(since, base, R.own_tree(since, tip), tip, f"stage-{t.stage}", routing)

    def verdict(items, *said):
        return "less" if R.weighed({"verdict": "pass", "findings": [], "judged": [{"n": n + 1, "why": "w", **s} for n, s in enumerate(said)]}, items)[0] else "pass"
    less = {"judges": "less"}
    # its own case dropped: passes on the reviewer's word that no cover is lost, on nothing less
    dropped = places({"native/tests/m.cpp": "CHECK(a < 0.1);\n// between\nCHECK(b);\n"})
    assert [(i["was"], i.get("own")) for i in dropped] == [(["// mine", "CHECK(c == 7);"], True)], dropped
    assert verdict(dropped, {**less, "cover_lost": False}) == "pass"
    assert verdict(dropped, less) == verdict(dropped, {**less, "cover_lost": True}) == "less"
    # a case of main's dropped, alone or in one piece with its own: blocked whatever is said of cover
    for files in ({"native/tests/m.cpp": mine.replace("CHECK(b);\n", "")}, {"native/tests/m.cpp": "CHECK(a < 0.1);\n// between\n"}):
        gone = places(files)
        assert len(gone) == 1 and "CHECK(b);" in gone[0]["was"] and not gone[0].get("own"), gone
        assert verdict(gone, {**less, "cover_lost": False}) == "less"
    # its own limit made wider, or a weaker check put for its own, there or further on: not taken out, so blocked whatever is said of cover
    lim = t.put("a limit", {"native/tests/m.cpp": mine + "CHECK(d < 0.05);\n"}) if t.git("checkout", "-q", "-B", f"stage-{t.stage}", first) == "" else ""
    for text in (mine + "CHECK(d < 0.09);\n", mine + "CHECK(d);\n", "CHECK(d < 0.09);\n" + mine):
        wider = places({"native/tests/m.cpp": text}, since=lim)
        assert wider and all("CHECK(d < 0.05);" in i["was"] and not i.get("own") for i in wider), wider
        assert verdict(wider, {**less, "cover_lost": False}) == "less"
    assert [i.get("own") for i in places({"native/tests/m.cpp": mine}, since=lim)] == [True]
    # main's limit made stricter and reviewed, then wider than main had it, or taken out: blocked
    tight = t.put("tight", {"native/tests/m.cpp": mine.replace("0.1", "0.05")}) if t.git("checkout", "-q", "-B", f"stage-{t.stage}", first) == "" else ""
    wide = places({"native/tests/m.cpp": mine.replace("0.1", "0.9")}, since=tight)
    assert [(i["was"], i.get("own")) for i in wide] == [(["CHECK(a < 0.05);"], None)] and verdict(wide, {**less, "cover_lost": False}) == "less", wide
    out = places({"native/tests/m.cpp": mine.replace("CHECK(a < 0.1);\n", "")}, since=tight)
    assert [(i["was"], i.get("own"), i.get("against")) for i in out] == [(["CHECK(a < 0.1);"], None, "main"), (["CHECK(a < 0.05);"], True, None)], out
    assert verdict(out, less, {**less, "cover_lost": False}) == "less"
    # main's case moved by the stage, then its copy dropped: main's own is missed
    moved = places({"native/tests/m.cpp": "CHECK(a < 0.1);\n"}, since=t.put("moved", {"native/tests/m.cpp": "CHECK(a < 0.1);\n// here now\nCHECK(b);\n"}))
    assert any("CHECK(b);" in i["was"] and not i.get("own") for i in moved), moved
    # another stage's lines, held and not landed, are never this one's own; nor is anything in a whole review
    other, R.stands_on = R.stands_on, lambda sha, branch: ("a" * 40, [])
    try:
        assert not any(i.get("own") for i in places({"native/tests/m.cpp": "CHECK(a < 0.1);\n// between\nCHECK(b);\n"}))
    finally:
        R.stands_on = other
    tip = t.git("rev-parse", "HEAD")
    assert R.to_judge("", base, base, tip, f"stage-{t.stage}", routing) == R.judging(base, tip, routing)
    t.git("checkout", "-q", "main")


def asks_of(t):
    import inbox
    return [e for e in inbox.requests() if e.get("kind") == "judge" and e["branch"] == f"stage-{t.stage}"]


def ruled_once(t, tip, refused, taken):
    """(Stage 1696; the inbox, request 1857) A place that judges less: asked of the inbox once, allowed by words the user is on record with alone,
    for its exact text; an override is no way round it."""
    import inbox
    import review_rulings as W
    branch, (e,) = f"stage-{t.stage}", asks_of(t)
    assert "PLACE 1: native/tests/a.cpp" in e["summary"] and "CHECK(x < 0.9);" in e["summary"] and "0.1" in e["summary"], e["summary"]
    waits = "waits for the inbox's ruling (request"
    refused(t.ask(), waits)
    refused(t.ask(), waits, review_override="in a hurry, and it is only a limit")
    try:
        inbox.decide(e["id"], "answered", "fine by me")
        raise SystemExit("answered with a place not ruled on")
    except ValueError as err:
        assert "places [1] wait" in str(err), err
    words = os.path.join(inbox.root(), "user_words.md")
    with open(words, "w") as f:
        f.write('# words\n\nThe limit may be 0.9 says nobody\n- 2026-12-28T07:44Z [q9] "The limit of x\nmay be 0.9; this limit may be 0.5, the \"wide\" one" (answering: "may every limit go now?")\n'
                '- 2026-12-28T07:50Z [bars; every topic is mine] verbatim below\n    yes, the bars may be wider.\n    - \"No room\" may be dropped from the list\n'
                "- 2026-12-28T07:51Z [notes, verbatim below]\n    - the third note stands\nthe Front adds this remark itself\n- 2026-12-28T07:52Z [q10] a remark and no word of theirs\n")
    with open(os.path.join(inbox.root(), "taste.md"), "w") as f:
        f.write('# taste\n## 2026-12-20\n- 2026-12-20T01:00Z [q3] "a wider reading is fine"\n14:02 the user: "wider tests are fine here"\n')
    inbox.record({"id": 5}, "inbox", "answered", "the inbox says it may be wider")
    inbox.record({"id": 7}, "user", "signed", inbox.UNSAID)
    inbox.record({"id": 6}, "user", "answered", "yes, let it be wider there")
    assert [W.words_in(w) for w in ("let it be wider there", 'this limit may be 0.5, the "wide" one', "yes, the bars may be wider.", '"No room" may be dropped', "the third note stands")] == [
        "verdicts.jsonl, the user on request 6", "user_words.md, 2026-12-28T07:44Z", "user_words.md, 2026-12-28T07:50Z", "user_words.md, 2026-12-28T07:50Z",
        "user_words.md, 2026-12-28T07:51Z"]
    for lie in ("", "0.9", "The limit of x may be 0.8", "says nobody and more", "the user's verdict", "may every limit go now?", "every topic is mine", "verbatim below", "the Front adds this remark", "a remark and no word of theirs", "a wider reading is fine", "the inbox says it may be wider", "wider tests are fine here", "The limit may be 0.9 says nobody"):
        try:
            inbox.rule(e["id"], 1, "allowed", lie)
            raise SystemExit(f"allowed by {lie!r}")
        except ValueError as err:
            assert "not allowed" in str(err), err
    refused(t.ask(), waits)
    bare_words(e, words, W)
    kept = open(W.path(branch)).read()
    with open(W.path(branch), "w") as f:
        f.write(kept.replace('"pending"', '"allowed"'))
    refused(t.ask(), "were changed since")
    with open(W.path(branch), "w") as f:
        f.write(kept)
    p, done = inbox.rule(e["id"], 1, "allowed", "The limit of x may be 0.9")
    assert done and p["words_in"] == "user_words.md, 2026-12-28T07:44Z" and inbox.load(e["id"])["status"] == "answered"
    assert R.run(after_pass=THIRD) == 0 and len(asks_of(t)) == 1
    taken(t.ask())
    # its text changed: the ruling is of another; asked again at the next make review, before anything is spent
    t.reviewed(t.put("wider still", {"native/tests/a.cpp": "CHECK(x < 0.95);\nCHECK(y);\nCHECK(z);\n"}), since=tip)
    refused(t.ask(), "changed since it was ruled on")
    no_less()
    R.settle(branch, t.git("rev-parse", "HEAD"), None, R.rules("routing.json"))
    assert len(asks_of(t)) == 2 and "0.95" in asks_of(t)[1]["summary"]
    beside = asks_of(t)[1]["summary"]  # (Stage 1748) the ruling it had, and the text that was of, beside the text now
    assert f"ALLOWED before (request {e['id']}, as place 1): The limit of x may be 0.9" in beside and "0.9)" in beside.split("it stood then as:")[1], beside
    assert W.load(branch)[1]["ruling"] == "pending", "a ruling before allows nothing now"
    for why, ok in (("no", False), ("the reading is good to 0.1, nobody asked for more", True)):
        try:
            inbox.rule(asks_of(t)[1]["id"], 2, "refused", why=why)
            assert ok, "refused with no reason"
        except ValueError:
            assert not ok
    refused(t.ask(), "refused by the inbox: the reading is good to 0.1", review_override="the inbox itself may not go round it")
    assert R.run(after_pass=THIRD) == 2, "a review spent on a place refused"
    asked_again(t, branch, refused)
    # put back: nothing is in the way of it
    back = t.put("back", {"native/tests/a.cpp": "CHECK(x < 0.1);\nCHECK(y);\nCHECK(z);\n"})
    assert R.places_at(branch, back) == []
    grouped(branch)


def grouped(branch):
    """(Stage 1748; the Judge, 2026-12-29) One ruling on several places: each held to it, none touched where one waits for no ruling here."""
    import inbox
    import review_rulings as W
    assert W.numbers("7, 11-13,12") == [7, 11, 12, 13]
    for bad in ("", "7,", "13-11", "a", "1-", "-3"):
        try:
            raise SystemExit(f"{bad!r} read as {W.numbers(bad)}")
        except ValueError:
            pass
    first = len(W.load(branch)) + 1
    n = W.pend(branch, [{"file": f"native/tests/g{k}.cpp", "line": 1, "was": ["CHECK(a);"], "now": [], "hunk": W.key(f"native/tests/g{k}.cpp", ["CHECK(a);"], []), "basis": "main"} for k in range(3)],
               lambda put: inbox.ask("RULING asked: three of one removal", kind="judge", cwd=R.REPO))
    how = lambda: [p["ruling"] for p in W.load(branch)[first - 1:]]
    for places, ruling, words, said in ((f"{first}-{first + 3}", "allowed", "The limit of x may be 0.9", "nothing ruled"), (f"{first}-{first + 1}", "allowed", "nobody said this of it", "not allowed"),
                                        (f"{first}-{first + 1}", "refused", "", "says why")):
        try:
            inbox.rule_each(n, places, ruling, words)
            raise SystemExit(f"ruled {ruling} on {places}")
        except ValueError as err:
            assert said in str(err) and how() == ["pending"] * 3, (err, how())
    assert inbox.rule_each(n, f"{first},{first + 2}", "refused", why="put the three checks back in this case") == 0 and how() == ["refused", "pending", "refused"]
    assert inbox.load(n)["status"] == "open"
    assert inbox.rule_each(n, str(first + 1), "allowed", "The limit of x may be 0.9") == 0 and inbox.load(n)["status"] == "answered"


def no_less():
    """(Stage 1705; the user's rule, by the Judge) A test only moved or reworded, ruled to judge no less by the inbox's reason: never where a number, a
    comparison, a wait or a check went, whatever the reason; told to the user once a week."""
    import inbox
    import review_rulings as W
    # (the first of each pair on main, the second the stage's: from the rulings of Stages 1685, 1689 and 1699)
    looser = [(["CHECK(x < 0.1);"], ["CHECK(x < 0.9);"]), (["CHECK(h < 299.0);"], ["CHECK(h >= 299.0); // as one"]), (["b.frames(2, x, y);"], ["b.frames(20, x, y); // the crossing"]),
              (["CHECK(a == doctest::Approx(b).epsilon(0.02));"], ["CHECK(a2 == doctest::Approx(b).epsilon(0.2));"]), (["for (int k = 0; k < 60; ++k) {"], ["for (int j = 0; j < 600; ++j) {"]),
              (["constexpr double kTol = 0.5;"], ["constexpr double kTol = 5e1;"]), (["CHECK(x < 0.1);"], ["CHECK_MESSAGE(x < kWide * 0.1, x);"]), (["p.x = 760.0f;"], ["p.x = -760.0f;"]),
              (["level = level || (std::fabs(y - t) < 0.01f && w <= left + 28.0f);"], ["level = level || (y >= foot - 300.0f && w <= left + 64.0f);"]),
              (["CHECK(a);", "CHECK(b);"], ["CHECK(a && b_or_so);"]), (["REQUIRE_MESSAGE(one > two, \"they differ\");"], ["// they are alike"]), (["assert n == 3"], ["assert n == 4"]),
              (["run(wait_s(60));"], ["run(wait_s(600), again);"]), (['"timeout": 90,'], ['"timeout": 900,'])]
    for was, now in looser:
        assert W.loosens(was, now), (was, now)
    alike = [(["const float x0 = jar->x - 253.0f, y0 = jar->y + 0.45f * jar->h;", 'show("jar", x0, y0, 20.0f, 600.0f);'], ["const float x0 = jar->x + 153.0f, y0 = jar->y + 85.0f;", 'show("the flask", x0, y0, 20.0f, 900.0f, long_run);']),
             (['CHECK(at(lx, ly) == "item:jar");'], ['CHECK(at(lx, ly) == "item:flask");']), (["CHECK(b.y < 5.0); // 3 px"], ["CHECK(b.y < 5.0); // 4 px, by the TDD"]),
             (['REQUIRE_MESSAGE(in(x, y), "over 1 jar");'], ['REQUIRE_MESSAGE(in(x, y), "over 2 jars: " << c->x << "," << c->y);']), (["hold(600, p.fx, to);"], ["hold(600, p.mx(), to);"]),
             (["CHECK(ml == doctest::Approx(0.5 * pores).epsilon(0.02));"], ["CHECK(ml - ml0 == doctest::Approx(0.5 * pores).epsilon(0.02));"])]
    for was, now in alike:
        assert W.loosens(was, now) == "", (was, now, W.loosens(was, now))
    moved = "CHECK(jar.stands());"
    assert W.loosens([moved], []) and W.loosens([moved], [], [moved].__contains__) == "", "a check moved within its file"
    put = [{"file": "native/tests/m.cpp", "line": k, "was": was, "now": now, "hunk": str(k), "basis": "main", "why": "flagged"} for k, (was, now) in enumerate((alike[1], looser[0]), 1)]
    W.pend("stage-77", put, lambda asked: 700)
    why = "The jar's part was looked for beside the card; the flask's is now, by the same search and the same check."
    env, listed = os.environ.pop("CLAUDE_CODE_SESSION_ID", None), os.path.join(inbox.root(), "sessions.tsv")
    was = open(listed).read()
    with open(listed, "a") as f:
        f.write("Judge\ts-judge\nPuzzle\ts-other\n")
    judge, other = (W.caller({"CLAUDE_CODE_SESSION_ID": s}) for s in ("s-judge", "s-other"))
    assert judge["name"] == "Judge" and other["name"] == "Puzzle" and W.caller({})["name"] == ""
    W.save("stage-77", [{**p, "asked_by": "s-other"} for p in W.load("stage-77")])
    for n, said, text, by in ((1, "it is the same", "60 letters", judge), (2, why, "not no_less: a number", judge), (1, why, "Judge's alone to give: this is Puzzle", other),
                              (1, why, "a session not in the list", W.caller({"CLAUDE_CODE_SESSION_ID": "s-new"})), (1, why, "a session not in the list", None),
                              (1, why, "its own place", {**judge, "session": "s-other"})):
        try:
            W.rule("stage-77", 700, n, "no_less", why=said, by=by)
            raise SystemExit("no_less, where it may not be")
        except ValueError as err:
            assert text in str(err), err
    os.environ["CLAUDE_CODE_SESSION_ID"] = "s-judge"
    assert W.rule("stage-77", 700, 1, "no_less", why=why)["ruled_by"] == judge  # (read from the environment, as the command does)
    del os.environ["CLAUDE_CODE_SESSION_ID"]
    if env is not None:
        os.environ["CLAUDE_CODE_SESSION_ID"] = env
    with open(listed, "w") as f:
        f.write(was)
    places = W.load("stage-77")
    assert W.in_the_way([(places[0], True)]) == "" and "changed since" in W.in_the_way([(places[0], False)]) and "waits" in W.in_the_way([(places[1], True)])
    # the week's list: once, on Saturday or the first run after it, and none of last week's again
    user, sat = os.path.join(inbox.root(), "for_user.md"), 1798848000 + 7200  # (2027-01-02, a Saturday, 02:00 UTC)
    assert time.gmtime(sat).tm_wday == 5
    places[0]["ruled_at"] = sat - 86400
    W.save("stage-77", places)
    assert W.weekly(sat) == 1 and W.weekly(sat + 3600) is None and W.weekly(sat + 6 * 86400) is None
    text = open(user).read()
    assert text.count("stage-77, place 1") == 1 and why in text and f"by Judge in {os.path.basename(os.getcwd())}" in text and '"item:jar"' in text and '"item:flask"' in text and "place 2" not in text, text
    assert W.weekly(sat + 8 * 86400) == 0 and open(user).read() == text, "a week with none"
    os.remove(W.path("stage-77"))


def asked_again(t, branch, refused):
    """(Stage 1703; the Judge) Place 2, refused, its mend made in another file: asked once more for a line that a later commit of this branch wrote,
    and waiting like any other; nothing else asks it again, and the author allows nothing."""
    import inbox
    import review_rulings as W
    why, was = "the limit is held in b.cpp now", asks_of(t)[1]
    older = t.git("rev-parse", "HEAD")
    said = io.StringIO()

    def no(text, places="2", at="native/tests/b2.cpp:2", commit="HEAD", why=why):
        said.seek(0), said.truncate()
        with contextlib.redirect_stdout(said):
            assert R.main(["again", places, at, commit, why]) == 2, "asked again"
        assert text in said.getvalue() and len(asks_of(t)) == 2 and W.load(branch)[1]["ruling"] == "refused", (text, said.getvalue())
    clock, t.clock = t.clock, int(time.time()) + 60  # (the mend, a minute after the refusal)
    mend = t.put("the mend", {"native/tests/b2.cpp": "// b2\nCHECK(x < 0.1);\n"})
    t.put("beside it", {"native/tests/b3.cpp": "CHECK(w);\n"})
    t.clock = clock
    refused(t.ask(), "make review-again PLACE=2")
    no("was written by", commit="HEAD")
    no("not one of this branch's own", commit="origin/main")
    no("is older than the refusal", at="native/tests/a.cpp:1", commit=older)
    no("a file and a line", at="native/tests/b2.cpp")
    no("git blame", at="native/tests/b2.cpp:99", commit=mend)
    no("how the mend answers", commit=mend, why="done")
    no("does not stand", places="2,7", commit=mend)
    no("does not stand", places="1", commit=mend)  # (allowed, and its text has gone)
    no("make review-again PLACE", places="all", commit=mend)
    with contextlib.redirect_stdout(said):
        assert R.main(["again", "2", "native/tests/b2.cpp:2", mend, why]) == 0, said.getvalue()
    e, p = asks_of(t)[2], W.load(branch)[1]
    assert p["ruling"] == "pending" and p["request"] == e["id"] != was["id"] and "ruled_why" not in p and p["earlier"][-1]["request"] == was["id"], p
    for part in ("REFUSED before", "the reading is good to 0.1", f"native/tests/b2.cpp:2, of {mend[:9]}: CHECK(x < 0.1);", why):
        assert part in e["summary"], (part, e["summary"])
    refused(t.ask(), "waits for the inbox's ruling (request", review_override="the mend is there, the author says")
    said.seek(0), said.truncate()
    with contextlib.redirect_stdout(said):
        assert R.main(["again", "2", "native/tests/b2.cpp:2", mend, why]) == 2 and "only one refused" in said.getvalue()  # (it waits already)
    try:
        inbox.rule(e["id"], 2, "allowed", "the mend is good enough for me")
        raise SystemExit("allowed without the user's words")
    except ValueError as err:
        assert "not allowed" in str(err), err
    inbox.rule(e["id"], 2, "refused", why="b2.cpp checks another reading")
    try:  # the same mend is not asked of twice: it is older than its refusal
        W.again(branch, [2], {"commit": mend, "file": "f", "line": 1, "text": "", "why": why, "at": W.load(branch)[1]["ruled_at"] - 1}, lambda put: 1)
        raise SystemExit("the same mend asked of twice")
    except ValueError as err:
        assert "older than the refusal" in str(err), err
    assert R.main(["check"]) in (0, 1) and inbox.load(e["id"])["status"] == "answered"
    refused(t.ask(), "refused by the inbox: b2.cpp checks another reading")


def bare_words(e, words, W):
    """(Stage 1700; the Judge, request 1868) Words that name nothing themselves count where they were said of this request or its stage alone."""
    import inbox
    ok, n, stage = "Recommendation approved", e["id"], e["stage"]
    was = open(words).read()
    at = lambda *entries: open(words, "w").write(was + "".join(f'- 2026-12-28T{h}Z [{topic}] "{said}"\n' for h, topic, said in entries))

    def no(said):
        try:
            inbox.rule(n, 1, "allowed", said)
            raise SystemExit(f"allowed by {said!r}, said of another matter")
        except ValueError as err:
            assert "name nothing themselves" in str(err), err
    # of another request, of the stage whose number is this request's, of a longer number, in a date, in part of an entry that names its matter
    at(("08:00", f"q{n + 1}", ok), ("08:01", f"Stage {n}", ok), ("08:02", f"q{n}1", ok), ("08:03", f"q{stage}", ok), ("08:04", f"notes of {stage}-12-28", ok),
       ("08:05", "the bars", f"The bars: {ok}"))
    no(ok)
    no("yes, option 2 is fine")
    assert W.words_in(f"The bars: {ok}", n, stage) == "user_words.md, 2026-12-28T08:05Z", "words that name their matter stand anywhere, as before"
    inbox.record(e, "user", "note", ok)
    no(ok)  # (a note is not the user's verdict)
    inbox.record({"id": n + 1, "stage": stage + 1}, "user", "answered", ok)
    no(ok)
    inbox.record({"id": n + 1, "stage": stage}, "user", "answered", ok)
    assert W.words_in(ok, n, stage) == f"verdicts.jsonl, the user on request {n + 1}"
    at(("08:00", "q1", ok), ("08:01", f"stage-{stage}: the limit", ok), ("08:02", f"Torch {stage} the limit", ok), ("08:03", "q2", ok))
    assert W.words_in(ok, n, stage) == "user_words.md, 2026-12-28T08:02Z", "its stage, the latest"
    at(("08:00", "q1", ok), ("08:01", f"q{n}", ok), ("08:02", f"Stage {stage}", ok))
    assert W.words_in(ok, n, stage) == "user_words.md, 2026-12-28T08:01Z", "its request before its stage"
    at(("08:00", "q1", "a limit of 0.9 it is"), ("08:01", f"request {n}", "a limit of 0.9 it is"))
    assert W.words_in("a limit of 0.9 it is", n, stage) == "user_words.md, 2026-12-28T08:01Z", "this request's before an older one's"
    assert [W.bare(w) for w in ("Recommendation approved.", "Yes, go ahead with option b", "The limit may be 0.9", "Leak test: approved")] == [True, True, False, False]
    # the Front keeps the user's answer on a request with places left: a note, the ruling still the Judge's
    said = io.StringIO()
    with contextlib.redirect_stdout(said), contextlib.redirect_stderr(said):
        assert inbox.main(["user", str(n), "answered"]) == 1 and inbox.main(["user", str(n), "answered", "--note", ok]) == 0
    assert "is the Judge's" in said.getvalue() and inbox.load(n)["status"] == "open" and inbox.unruled_of(inbox.load(n)) == [1], said.getvalue()
    with open(words, "w") as f:
        f.write(was)


def places_of_an_older_review(t, refused, taken):
    """(Stage 1696) What a review before it blocked as judging less becomes a place at the next make review; what it blocked besides stays. And a
    place in the stage's own lines, never on main."""
    import inbox
    import review_rulings as W
    routing = R.rules("routing.json")
    t.main("a check", {"native/tests/o.cpp": "// o\nCHECK(o < 0.1);\n"})
    tip = t.branch({"native/tests/o.cpp": "// o\nCHECK(o < 0.2);\n"})
    branch = f"stage-{t.stage}"
    old = {"severity": "blocker", "category": "judges less", "file": "native/tests/o.cpp", "line": 2, "text": R.LESS + " Twice as wide."}
    before = t.reviewed(tip, "block", [old, BLOCKER])
    assert R.blocked_rounds(branch) == 1
    stands, left = R.settle(branch, tip, before, routing)
    assert left["findings"] == [BLOCKER] and [(p["why"], p["ruling"], h) for p, h in stands] == [("Twice as wide.", "pending", True)], (stands, left)
    assert R.settle(branch, tip, before, routing)[1]["findings"] == [BLOCKER] and len(asks_of(t)) == 1, "asked twice"
    t.reviewed(tip, "block", [old])
    assert R.blocked_rounds(branch) == 0, "a round blocked by such a place alone"
    # its own limit, reviewed, then wider: no hunk of main's
    a = t.put("own", {"native/tests/own.cpp": "CHECK(q < 0.1);\n"})
    b = t.put("own wider", {"native/tests/own.cpp": "CHECK(q < 0.3);\n"})
    item, = R.hunks(a, b, routing)
    p = W.place(item, R.hunks(R.git("merge-base", R.MAIN, b), b, routing), R.judges)
    assert p["basis"] == "own"
    R.ask_ruling(branch, [{**p, "why": "w"}])
    own = lambda sha: [(p["now"], h) for p, h in R.places_at(branch, sha) if p["basis"] == "own"]
    assert own(b) == [(["CHECK(q < 0.3);"], True)] and own(a) == []
    assert own(t.put("own wider", {"native/tests/own.cpp": "CHECK(q < 0.5);\n"})) == [(["CHECK(q < 0.5);"], False)]


def changed_since_ruled(t, refused, taken):
    """(Stage 1748; the Judge, 2026-12-29, request 1989) A place in the stage's own lines whose text changed after its ruling comes with what
    stands there now, so no_less compares it; where that is not found, no_less is refused and says so."""
    import inbox
    import review_rulings as W
    routing, judge = R.rules("routing.json"), {"session": "j", "name": W.RULER, "worktree": "w"}
    why = "It checked the loop's forty frames and it checks as many now, so nothing that was seen before is lost."
    body = lambda loop, top="": top + "int a;\n" + loop + "ui.frame();\nint z;\n"
    f = "native/tests/loop.cpp"
    a = t.branch({f: body("for (int k = 0; k < 60; ++k)\n")})
    b = t.put("fewer", {f: body("for (int k = 0; k < 40; ++k)\n")})
    branch = f"stage-{t.stage}"
    item, = R.hunks(a, b, routing)
    first = R.ask_ruling(branch, [{**W.place(item, [], R.judges), "why": "w"}])
    W.rule(branch, first, 1, "refused", why="It looks for fewer frames than it did.")
    # the loop made two, further down the file: both lines, and only they, and where they stand
    c = t.put("two loops", {f: body("for (int k = 0; k < 24; ++k)\nui.go();\nfor (int k = 0; k < 40 + 1; ++k)\n", "int top;\n" * 5)})
    (now, holds), = R.places_at(branch, c, routing)
    assert not holds and now["now"] == ["for (int k = 0; k < 24; ++k)", "ui.go();", "for (int k = 0; k < 40 + 1; ++k)"] and now["line"] == 7, now
    R.settle(branch, c, None, routing)
    second = W.load(branch)[1]
    assert "k < 24" in W.told(second) and second["why"] == W.CHANGED
    try:
        W.rule(branch, second["request"], 2, "no_less", why=why, by=judge)
        assert False, "a loop of other frames passed as no less"
    except ValueError as e:
        assert "a number or a comparison alone changed" in str(e), e
    W.rule(branch, second["request"], 2, "refused", why="It looks for fewer frames than it did.")
    # changed once more: one place, the later one followed; and the same text again is the same place
    d = t.put("sixty again, in words", {f: body("for (int k = 0; k < FRAMES; ++k)\n", "int top;\n" * 5)})
    assert [(p["now"], h) for p, h in R.places_at(branch, d, routing)] == [(["for (int k = 0; k < FRAMES; ++k)"], False)]
    # where it stood is not known (its request is gone): nothing to compare, so no_less is refused, and what the Judge reads says so
    os.remove(os.path.join(inbox.root(), "requests", f"{second['request']}.json"))
    R.settle(branch, d, None, routing)
    lost = W.load(branch)[-1]
    assert lost["now"] == [] and W.unseen(lost) and "not found" in W.told(lost), lost
    try:
        W.rule(branch, lost["request"], lost["n"], "no_less", why=why, by=judge)
        assert False, "what was not found passed as no less"
    except ValueError as e:
        assert "was not found" in str(e), e
    # taken out whole is found, and is judged as any line taken out
    assert W.present({"now": ["b"], "line": 2}, ["a", "b", "c"], ["a", "c"]) == [] and W.present({"now": ["b"], "line": 9}, ["b", "b"], ["b"]) is None


def goes_on(t, d, refused, taken):
    """(Stage 1619) A re-review: over a conflict with main, whole again where it must be, and a test that judges less."""
    routing = R.rules("routing.json")
    many = "".join(f"line {i}\n" for i in range(9))
    t.main("a spec, a test", {"SPEC.md": "Version 1\n" + many, "native/tests/a.cpp": "CHECK(x < 0.1);\nCHECK(y);\n", "tools/z.py": "1\n"})
    first = t.branch({"SPEC.md": "Version 2\n" + many, "tools/x.py": "20\n"})
    t.reviewed(first)
    t.main("another stage", {"SPEC.md": "Version 3\n" + many, "tools/x.py": "3\n", "tools/z.py": "2\n"})
    t.git("merge", "-q", "--no-commit", "origin/main", ok=(0, 1))
    met = t.put(f"Stage {t.stage}: main merged", {"SPEC.md": "Version 4\n" + many, "tools/x.py": "20\n"})
    # the conflict's own files alone, both sides shown; main's other file is main's
    assert R.merged(first, met)[1] == ["SPEC.md", "tools/x.py"] and R.changed(first, met) == ["SPEC.md", "tools/x.py"]
    diff = R.git("diff", R.own_tree(first, met), met, "--", "SPEC.md")
    assert all(f"-Version {n}" in diff for n in (2, 3)) and "+Version 4" in diff, diff
    refused(t.ask(), "stale")
    t.reviewed(met, since=first)
    taken(t.ask())
    # what must be read whole, whatever its record says
    for files, word in (({"tools/x.py": "1\n" * 400}, "over 300"), ({"native/tests/known_wrongs.json": "{}\n"}, "known_wrongs.json changed")):
        t.git("checkout", "-q", "-B", f"stage-{t.stage}", met)
        tip = t.put("more", files)
        assert word in R.whole_for(met, tip, routing), R.whole_for(met, tip, routing)
        t.reviewed(tip, since=met, prompt="v2", prompt_sha256=R.prompts()["v2"][0])
        refused(t.ask(), word)
        t.reviewed(tip)
        taken(t.ask())
    t.git("checkout", "-q", "-B", f"stage-{t.stage}", met)
    tip = t.put("records", {"data/pace.json": "1\n" * 400, "tools/x.py": "21\n"})
    assert R.whole_for(met, tip, routing) == "", "records are not counted"
    # the places that judge: a limit widened, a check gone, a skip put in; not a new check, not a document
    tip = t.put("tests", {"native/tests/a.cpp": "CHECK(x < 0.5);\nCHECK(y);\nCHECK(z);\n", "native/tests/b.cpp": "TEST_CASE(\"b\" * doctest::skip()) {\n",
                          "docs/a.md": "CHECK\n"})
    items = R.judging(R.own_tree(met, tip), tip, routing)
    assert [(i["file"], i["line"], i["was"][:1]) for i in items] == [("native/tests/a.cpp", 1, ["CHECK(x < 0.1);"]), ("native/tests/b.cpp", 1, [])], items
    j = lambda *how: {"verdict": "pass", "findings": [], "judged": [{"n": n + 1, "judges": h, "why": "w"} for n, h in enumerate(how)]}
    assert R.weighed(j("less", "same"), items) == ({1: "w"}, []) and R.weighed(j("stricter", "same"), items) == ({}, [])
    assert R.weighed(j("less", "less"), [{**items[0], "ruled": "allowed"}, items[1]]) == ({2: "w"}, []), "ruled on: not raised again"
    assert [i["n"] for i in R.weighed(j("same"), items)[1]] == [2] and [i["n"] for i in R.weighed(j("cannot_tell", "same"), items)[1]] == [1]
    assert R.weighed({**j("less"), "judged": j("less")["judged"] + j("same")["judged"]}, items[:1])[1], "said two ways"

    # make review itself, with a stand-in for the reviewer: goes on; where it cannot tell, the stage whole; less: blocked
    with open(os.path.join(d, "claude"), "w") as f:
        f.write(CLAUDE)
    os.chmod(os.path.join(d, "claude"), 0o755)
    with open(os.path.join(d, "answers.json"), "w") as f:
        json.dump([j("cannot_tell", "same"), {}, {**j("less"), "judged": [{"n": 1, "judges": "less", "why": "w", "cover_lost": False}]}, {**j("less"), "judged": [{"n": 1, "judges": "less", "why": "Noise; the TDD says so."}]}], f)
    path, os.environ["PATH"] = os.environ["PATH"], d + os.pathsep + os.environ["PATH"]
    out = io.StringIO()
    try:
        with contextlib.redirect_stdout(out):
            assert R.run(after_pass=THIRD) == 0, out.getvalue()
            not_yet(t, d, out)
            blocked = t.put("wider", {"native/tests/a.cpp": "CHECK(x < 0.9);\nCHECK(y);\nCHECK(z);\n"})
            assert R.run(after_pass=THIRD) == 2 and "not answered" in out.getvalue() and str(tip) in out.getvalue(), out.getvalue()
            kept = json.load(open(R.answers_path(tip)))
            json.dump([{**k, "answer": "refuted", "how": "the reading is measured, not chosen"} for k in kept], open(R.answers_path(tip), "w"))
            assert R.run(after_pass=THIRD) == 0, out.getvalue()
            ruled_once(t, blocked, refused, taken)
            # (Stage 1620) the same in a stage's first review, the reviewer's own verdict a pass and a reason written down
            reasoned = t.branch({"native/tests/a.cpp": "CHECK(x < 0.5);\nCHECK(y);\n", "docs/TDD_9.md": "The limit is 0.5: the reading is noisy.\n"})
            assert R.run() == 0, out.getvalue()
    finally:
        os.environ["PATH"] = path
    told = [open(os.path.join(d, f"told{n}")).read() for n in range(4)]
    assert "2 places changed a line that judges" in told[0] and "goes on from" not in told[1] and "1 places changed" in told[2] and "1 places changed" in told[3], out.getvalue()
    assert "The author's answers" in told[2] and "measured, not chosen" in told[2] and "The author's answers" not in told[0]
    rows = [json.loads(line) for line in open(os.path.join(R.folder(), "runs.jsonl"))][-4:]
    assert [(r["since"], bool(r["whole"]), r["unsure"], r["verdict"]) for r in rows] == [(met, False, 1, "pass"), ("", True, 2, "pass"), (tip, False, 0, "pass"),
                                                                              ("", True, 0, "pass")] and rows[-1]["pending"] == 1, rows
    assert all(r["files"] and r["lines"] for r in rows) and R.load(tip)["since"] == "" and R.load(blocked)["since"] == tip
    assert [f["severity"] for f in R.load(tip)["findings"]] == ["major", "major"], "read whole, and still not told: said"
    assert R.load(reasoned)["pending"][0]["why"] == "Noise; the TDD says so." and not R.load(reasoned)["findings"]
    e = t.ask()
    refused(e, "waits for the inbox's ruling (request")
    refused(e, "waits for the inbox's ruling (request", review_override="the user, 2026-12-27, request 9: this limit may be 0.5")
    import inbox
    inbox.rule(asks_of(t)[-1]["id"], 1, "allowed", "this limit may be 0.5")

    # (Stage 1621) a review by a branch's older tool, told main's rules and not asked of the places: refused; asked of them: taken
    told = {"prompt": "v3", "prompt_sha256": R.prompts()["v3"][0]}
    t.reviewed(reasoned, **told)
    refused(t.ask(), "not asked about 1 changed places")
    t.reviewed(reasoned, judged=[{"n": 1, "judges": "same", "why": "w"}], **told)
    taken(t.ask())
    # and make review runs main's own tool, on this worktree, where the branch has another
    t.main("a newer tool", {"tools/review_gate.py": "import os, sys\nopen(os.environ['CHEM_REVIEW_REPO'] + '/../ran', 'w').write(' '.join(sys.argv[1:]))\nsys.exit(7)\n"})
    with contextlib.redirect_stdout(io.StringIO()):
        assert R.run(again=True) == 7 and open(os.path.join(d, "ran")).read() == "run --again"
    t.main("taken back", {"tools/review_gate.py": ""})
    stacked(t, d, refused, taken)
    own_lines(t)
    places_of_an_older_review(t, refused, taken)
    changed_since_ruled(t, refused, taken)


def stacked(t, d, refused, taken):
    """(Stage 1641) A stage on another: read for what it adds, once the other's own review is a pass; and held to that at the signature."""
    below = t.branch({"tools/x.py": "below\n", "native/tests/b.cpp": "CHECK(b);\n"})
    lower = f"stage-{t.stage}"
    upper_tip = t.branch({"tools/y.py": "above\n"})
    upper = f"stage-{t.stage}"
    # a merge of the other's commit, as a stage takes another's work in: not on its first-parent line
    t.git("merge", "-q", "--no-edit", below)
    tip = t.git("rev-parse", "HEAD")
    assert R.stands_on(tip, upper) == ("", []), "a stage never reviewed is read with this one, as before"
    ran = lambda: len([f for f in os.listdir(d) if f.startswith("told")])
    path, os.environ["PATH"] = os.environ["PATH"], d + os.pathsep + os.environ["PATH"]
    out, said, n = io.StringIO(), json.load(open(os.path.join(d, "answers.json"))), ran()
    json.dump([*said[:n], {"judged": []}, {"judged": []}, {"judged": []}], open(os.path.join(d, "answers.json"), "w"))
    told = lambda k: open(os.path.join(d, f"told{k}")).read()
    try:
        with contextlib.redirect_stdout(out):
            t.reviewed(below, "block", [BLOCKER], branch=lower)
            assert R.stands_on(tip, upper) == ("", [(lower, below, "its review blocks it")])
            assert R.run() == 2 and ran() == n and f"{lower} at {below[:9]}: its review blocks it" in out.getvalue(), out.getvalue()
            # read now, by its author's word: the other's work with it
            assert R.run(again=True) == 0 and "tools/x.py" in told(n) and "stands on another" not in told(n) and "on" not in R.load(tip), out.getvalue()
            # passed: this one's own change alone
            os.remove(os.path.join(R.folder(), f"{tip}.json"))
            t.reviewed(below, branch=lower)
            assert R.run() == 0 and "+above" in told(n + 1) and "+below" not in told(n + 1) and f"{lower} at {below[:9]}" in told(n + 1), out.getvalue()
    finally:
        os.environ["PATH"] = path
    rec = R.load(tip)
    assert rec["on"] == below and not rec["since"]
    taken(t.ask())
    # the signature holds it to that, whatever was so when it was read
    t.reviewed(below, "block", [BLOCKER], branch=lower)
    refused(t.ask(), f"it stands on {lower} at {below[:9]}, and there: its review blocks it")
    t.reviewed(below, said=False, branch=lower)
    refused(t.ask(), "and there: no run of")
    os.remove(os.path.join(R.folder(), f"{below}.json"))
    refused(t.ask(), "is gone")
    t.reviewed(below, branch=upper)
    refused(t.ask(), "is its own")
    t.reviewed(below, branch=lower)
    taken(t.ask())
    for bad in (dict(on=upper_tip), dict(on=t.git("rev-parse", "main^")) if t.git("rev-parse", "main^") else {}):
        t.reviewed(tip, **{"route": rec["route"], **bad})
        refused(t.ask(), "is gone")
    # a commit of the other's that this one does not hold; the other's own last commit, mended after: this one still stands on the first
    t.git("checkout", "-q", lower)
    later = t.put("mended", {"tools/x.py": "below, mended\n"})
    t.reviewed(later, branch=lower)
    t.git("checkout", "-q", upper)
    assert R.stands_on(tip, upper) == (below, [])
    t.reviewed(tip, route=rec["route"], on=later)
    refused(t.ask(), "not under it")
    t.reviewed(tip, on=below)
    taken(t.ask())
    # the other lands, by a review that went on from an earlier one (nothing is left for it to have read): this one's still counts,
    # and so it does with that main merged in
    before = t.git("rev-parse", f"{below}^")
    t.reviewed(below, branch=lower, since=before, route="full")
    refused(t.ask(), "and there: ")
    t.git("checkout", "-q", "main")
    t.git("merge", "-q", "--no-ff", "-m", "Merge the other", lower)
    t.git("update-ref", "refs/remotes/origin/main", "main")
    t.git("checkout", "-q", upper)
    taken(t.ask())
    t.git("merge", "-q", "--no-edit", "main")
    assert R.changed(below, t.git("rev-parse", "HEAD")) == ["tools/y.py"]
    taken(t.ask())
    more = t.put("more of its own", {"tools/y.py": "above, and more\n"})
    refused(t.ask(), "stale")
    t.reviewed(more, since=tip)
    taken(t.ask())


def final_read(t, d, refused, taken):
    """(Stage 1734; the user, 2026-12-29: "Fable: C.") A science stage: Opus each round, Fable once on the final version, whole; both locks ask for it."""
    unread, final = f"{FABLE} has not read its final version", dict(final=True, route="science")
    tip = t.branch({"native/core/a.cpp": "1\n2\n", "tools/x.py": "f\n"})
    e = t.ask()
    refused(e, "it has no review")
    t.reviewed(tip)
    refused(e, unread)
    assert unread in R.brief(e)
    # Fable's pass alone is no round, and a round by another is no final read
    os.remove(R.kept_at(tip))
    t.reviewed(tip, **final)
    refused(e, "it has no review")
    t.reviewed(tip)
    taken(e)
    assert f"its final version read by {FABLE} at {tip[:9]}: pass" in R.brief(e)
    for bad, word in ((dict(model=OPUS), "its model is claude-opus-5-6"), (dict(route="full"), "which reads no final version"), (dict(said=False), "no run of"),
                      (dict(verdict="block", findings=[BLOCKER]), f"{FABLE} blocks its final version (1 blockers)"), (dict(findings=[BLOCKER]), "blocks its final version")):
        t.reviewed(tip, **{**final, **bad})
        refused(t.ask(), word)
    t.reviewed(tip, **final)
    # after it: documents, main merged, the sign-off's commit; nothing else, and not the science's alone
    on = t.put("words", {"docs/TDD_1.md": "words\n", "CHANGELOG.md": "words\n"})
    refused(t.ask(), "stale")
    t.reviewed(on, since=tip)
    taken(t.ask())
    t.main("main goes on", {"tools/z.py": "1\n", "native/core/z.cpp": "1\n"})
    t.git("merge", "-q", "--no-edit", "origin/main")
    t.put(f"Stage {t.stage}: signed off by the inbox, on the user's behalf (d; inbox request 1)", {}, None)
    taken(t.ask())
    before = t.git("rev-parse", "HEAD")
    for file in ("native/core/a.cpp", "tools/x.py", "GAME_SPEC.md"):
        later = t.put("changed after", {file: "1\n3\n"})
        t.reviewed(later, since=on)
        refused(t.ask(), f"{FABLE} read {tip[:9]}, not its final version ({file} changed since)")
        t.git("reset", "-q", "--hard", before)
    # the read of an older version, and a blocked one's mend: Fable's, going on from its own
    t.reviewed(tip, "block", [BLOCKER], **final)
    mend = t.put("the mend", {"native/core/a.cpp": "1\n4\n"})
    t.reviewed(mend, since=on)
    refused(t.ask(), "not its final version")
    t.reviewed(mend, since=tip, **final)
    taken(t.ask())
    with contextlib.redirect_stdout(io.StringIO()) as out:
        assert R.finals() == 0
    assert f"stage-{t.stage} {tip[:9]} block: 1 blockers" in out.getvalue() and "its author: not answered" in out.getvalue(), out.getvalue()
    assert f"the mend of {tip[:9]}" in out.getvalue() and "in 1 of them" in out.getvalue(), out.getvalue()
    # what Fable passed each round by the rule before this one stands
    tip = t.branch({"native/core/a.cpp": "1\n5\n"})
    t.reviewed(tip, as_before=True)
    refused(t.ask(), unread)
    t.reviewed(tip, as_before=True, at=R.final_since() - 60)
    taken(t.ask())
    # an ordinary stage asks nothing of Fable
    t.reviewed(t.branch({"tools/x.py": "plain\n"}))
    taken(t.ask())
    runs_final(t, d, refused, taken)


def runs_final(t, d, refused, taken):
    """make review itself: Opus; then, once the rounds have passed it and are answered, Fable once, told nothing of the rounds' findings."""
    ran = lambda: len([f for f in os.listdir(d) if f.startswith("told")])
    major = {"severity": "major", "category": "c", "file": "native/core/a.cpp", "line": 2, "text": "Opus says so"}
    fault = {"severity": "blocker", "category": "c", "file": "native/core/a.cpp", "line": 2, "text": "Fable says so"}
    tip = t.branch({"native/core/a.cpp": "1\n6\n"})
    n, said = ran(), json.load(open(os.path.join(d, "answers.json")))
    json.dump([*said[:n], {"judged": [], "findings": [major]}, {"judged": [], "findings": [fault]}, {"judged": []}, {"judged": []}, {"judged": []}],
              open(os.path.join(d, "answers.json"), "w"))
    told = lambda k: open(os.path.join(d, f"told{k}")).read()
    rows = lambda: [json.loads(line) for line in open(os.path.join(R.folder(), "runs.jsonl"))]
    path, os.environ["PATH"] = os.environ["PATH"], d + os.pathsep + os.environ["PATH"]
    out, long = io.StringIO(), "held by the test at line 9 now"

    def answer(rec):
        R.unanswered(rec)
        at = R.answers_path(rec["sha"], rec.get("final"))
        json.dump([{**a, "answer": "mended", "how": long} for a in json.load(open(at))], open(at, "w"))
    try:
        with contextlib.redirect_stdout(out):
            assert R.run() == 0 and R.load(tip)["model"] == OPUS and "once more" in out.getvalue(), out.getvalue()
            assert R.run() == 2 and ran() == n + 1 and "not answered" in out.getvalue(), "the final read is made once: after the rounds' findings are answered"
            answer(R.load(tip))
            assert R.run() == 1 and rows()[-1]["model"] == FABLE and rows()[-1]["final"] is True, out.getvalue()
            assert R.load(tip)["verdict"] == "pass" and R.load(tip, final=True)["verdict"] == "block" and not R.load(tip, final=True)["since"]
            assert "Opus says so" not in told(n + 1) and "+6" in told(n + 1), "Fable is told what Opus found: the count would be worth nothing"
            assert R.run() == 1 and ran() == n + 2, "a commit it blocked is read by it again"
            refused(t.ask(), "blocks its final version")
            mend = t.put("mended", {"native/core/a.cpp": "1\n7\n"})
            assert R.run() == 2 and ran() == n + 2 and f"final-{tip}" in out.getvalue(), out.getvalue()
            answer(R.load(tip, final=True))
            assert R.run() == 0 and rows()[-1]["model"] == OPUS and "final" not in rows()[-1], out.getvalue()
            assert R.run() == 0 and rows()[-1]["model"] == FABLE and rows()[-1]["since"] == tip and "Fable says so" in told(n + 3), out.getvalue()
            taken(t.ask())
            assert R.run() == 0 and ran() == n + 4, "a stage read at its final version is read again"
            # an ordinary stage: one run, by Opus
            t.branch({"tools/x.py": "an ordinary one\n"})
            assert R.run() == 0 and R.run() == 0, out.getvalue()[-1500:]
            assert ran() == n + 5 and rows()[-1]["model"] == OPUS
    finally:
        os.environ["PATH"] = path
    assert mend


def pass_ends(t, d, refused, taken):
    """(Stage 1767; audit 2026-12-30, decisions 1 and 2) Two passes in a row and no third read, but after a block, for documents, or with
    a reason, which is kept; Fable's final once; no lock asks less; the majors left are named in the ask; the branches that go on are told."""
    import inbox
    ran = lambda: len([f for f in os.listdir(d) if f.startswith("told")])
    rows = lambda: [json.loads(line) for line in open(os.path.join(R.folder(), "runs.jsonl"))]
    major = lambda text: {"severity": "major", "category": "c", "file": "tools/x.py", "line": 1, "text": text}
    fault = {"severity": "blocker", "category": "c", "file": "tools/x.py", "line": 1, "text": "it is wrong"}
    why, said = "the Judge asked for this change at the sign-off", json.load(open(os.path.join(d, "answers.json")))
    out = io.StringIO()

    def answer(rec, as_):
        R.unanswered(rec)
        at = R.answers_path(rec["sha"], rec.get("final"))
        json.dump([{**a, "answer": as_, "how": "said with its reason, by the test"} for a in json.load(open(at))], open(at, "w"))

    def run(want, *findings, file="tools/x.py", **how):
        """A commit, and make review on it: WANT its exit code; None: refused, nothing spent."""
        tip, n, sofar = t.put("on", {file: f"{t.clock}\n"}) if file else R.full("HEAD"), ran(), len(out.getvalue())
        json.dump([*said[:n], *[{}] * (n - len(said)), {"judged": [], "findings": list(findings)}], open(os.path.join(d, "answers.json"), "w"))
        code = R.run(**how)
        assert (code, ran() - n) == ((2, 0) if want is None else (want, 1)), (want, code, ran() - n, out.getvalue()[sofar:])
        return tip, out.getvalue()[sofar:]
    path, os.environ["PATH"] = os.environ["PATH"], d + os.pathsep + os.environ["PATH"]
    try:
        with contextlib.redirect_stdout(out):
            t.branch({"tools/x.py": "pass ends\n"})
            first, told = run(0, major("one\tthat stays"), major("one that is mended"))
            assert "in ONE commit mend each major that a player can meet" in told, told
            answer(R.load(first), "left")
            at = R.answers_path(first)
            kept = json.load(open(at))
            json.dump([kept[0], {**kept[1], "answer": "mended"}], open(at, "w"))
            second, told = run(0, major("one found late"))
            assert "no more reviews" in told and "'left'" in told, told
            # asked there: what was left is named, the last read's too, though nobody answered it; each once in the list
            e = taken(t.ask())
            left = R.keep_left(e)
            assert {m["text"] for m in left} == {"one found late", "one\tthat stays"} and len(left) == 2 and len(R.keep_left(e)) == 2, left
            assert {m["text"]: m["how"] for m in left}["one found late"] == "not answered"
            lines = open(os.path.join(inbox.root(), "left_majors.tsv")).read().splitlines()
            assert len(lines) == 2 and all(line.split("\t")[0:3] == [e["branch"], "tools/x.py", "1"] and len(line.split("\t")) == 6 for line in lines), lines
            assert "!! major left: tools/x.py:1: one found late" in inbox.brief({**e, "left_majors": left})
            assert R.keep_left({**e, "kind": "question"}) == []
            answer(R.load(second), "left")
            # a third is refused, and says how to go on; no lock asks less of the commit nobody read
            third, told = run(None)
            assert f"passed twice ({first[:9]}, {second[:9]}): make ask on {second[:9]}" in told and "read by nobody" in told, told
            refused(t.ask(), "stale")
            t.git("checkout", "-q", "-b", f"stage-{t.stage}-b", second)
            taken(t.ask(branch=f"stage-{t.stage}-b"))
            assert R.enough(second, f"stage-{t.stage}-b", R.rules("routing.json"), R.prompts()), "another name for the branch buys reviews"
            t.git("checkout", "-q", f"stage-{t.stage}")
            assert "passed twice" in run(None, file=None, after_pass="hurry")[1] and "passed twice" in run(None, file=None, again=True)[1]
            # documents are read all the same, and count for nothing
            t.git("reset", "-q", "--hard", second)
            run(0, file="docs/TDD_1.md")
            assert "passed twice" in run(None)[1], "a read of documents ends the row"
            # with a reason: one more, the reason kept; the next is refused again
            run(1, fault, file=None, after_pass=why)
            assert rows()[-1]["after_pass"] == why
            # a block starts a round: its mend is read with no reason, and one more after it
            answer(R.load(R.full("HEAD")), "mended")
            run(0, after_pass=why)
            assert "after_pass" not in rows()[-1], "a reason nobody asked for is counted by the audit"
            run(0)
            assert "passed twice" in run(None)[1]
            # another stage's passes are not this one's
            t.git("checkout", "-q", "-b", f"stage-{t.stage + 1}")
            t.stage += 1
            assert not R.enough(R.full("HEAD"), f"stage-{t.stage}", R.rules("routing.json"), R.prompts())
            # Fable's final: once, and after its pass neither it nor a round but with a reason; after its block both
            core = "native/core/a.cpp"
            t.branch({core: "1\n8\n"})
            run(0, file=None)
            run(1, fault, file=None)
            answer(R.load(R.full("HEAD"), final=True), "mended")
            run(0, file=core)
            assert rows()[-1]["model"] == OPUS
            _, told = run(0, file=None)
            assert rows()[-1]["model"] == FABLE and "passed: make ask" in told, told
            run(None, file=core)
            run(0, file=None, after_pass=why)
            assert rows()[-1]["model"] == OPUS and rows()[-1]["after_pass"] == why
            _, told = run(None, file=None)
            assert "its final version was read and passed at" in told, told
            refused(t.ask(), "not its final version")
            run(0, file=None, after_pass=why)
            assert rows()[-1]["model"] == FABLE and rows()[-1]["after_pass"] == why
            taken(t.ask())
    finally:
        os.environ["PATH"] = path
    # the branches that go on: past 8 reviews, or a day; not one landed, parked, or with no branch on origin
    now, tip, log = time.time(), R.full("HEAD"), os.path.join(R.folder(), "runs.jsonl")
    was = open(log).read()
    row = lambda branch, ago, verdict="pass": json.dumps({"branch": branch, "at": now - ago * 3600, "verdict": verdict, "cost_usd": 1.0}) + "\n"
    try:
        for name in ("many-901", "old-902", "few-903", "parked-904", "landed-905"):
            t.git("update-ref", f"refs/remotes/origin/{name}", tip)
        t.main("Merge Stage 905: landed (GAME_SPEC 0)", {"tools/w.py": "1\n"})
        with open(log, "w") as f:
            f.write("".join([row("many-901", 3)] * 8 + [row("many-901", 2, "block"), row("many-901", 1, None)] + [row("old-902", 25), row("old-902", 1)] + [row("few-903", 23)] * 8
                            + [row("parked-904", 90), row("parked-904", 49)] + [row(b, 1) for b in ("landed-905", "gone-906")] * 9))
        assert R.long_ones(now) == ["many-901: 9 reviews (1 blocked), $10.00, 3 h since the first", "old-902: 2 reviews (0 blocked), $2.00, 25 h since the first"], R.long_ones(now)
    finally:
        with open(log, "w") as f:
            f.write(was)


def not_yet(t, d, out):
    """(Stage 1639) A review is not spent before a gate has passed, nor on findings nobody answered."""
    import ask_gate
    sha, runs = R.git("rev-parse", "HEAD"), lambda: len(open(os.path.join(R.folder(), "runs.jsonl")).readlines())
    n, was = runs(), ask_gate.look
    finding = lambda severity, line: {"severity": severity, "category": "c", "file": "a", "line": line, "text": f"wrong {line}"}
    rec = {"sha": "e" * 40, "findings": [finding("blocker", 1), finding("major", 2), finding("minor", 3)]}
    path = R.answers_path(rec["sha"])
    try:
        ask_gate.look = lambda tip, root=None, **k: {"ok": False, "said": "no gate judges what is asked"} if (tip, root) == (sha, R.REPO) else 1 / 0
        assert R.run(again=True, after_pass=THIRD) == 2 and runs() == n and "nothing spent" in out.getvalue(), out.getvalue()
        assert len(R.not_ready(sha, None, "short")) == 1 and not R.not_ready(sha, None, "the pace-hold runs on the Mac alone")
    finally:
        ask_gate.look = was
    for name in ("budget_alone", "budget_owed"):  # (Stage 1726) nor on a branch whose passes' record is not its own, or is owed
        was = getattr(ask_gate, name)
        try:
            setattr(ask_gate, name, lambda tip, root=None, **k: "the record is not as it should be" if (tip, root) == (sha, R.REPO) else 1 / 0)
            assert R.not_ready(sha, None) == ["the record is not as it should be. Told here for nothing"], (name, R.not_ready(sha, None))
            assert R.run(again=True, after_pass=THIRD) == 2 and runs() == n, name
            assert not R.not_ready(sha, None, "the record is main's own, put right by its owner")
        finally:
            setattr(ask_gate, name, was)
    import fail_first
    lacks, fail_first.lacks = fail_first.lacks, lambda tip: ["1 of the 1 cases was not run on main"] if (tip, fail_first.ROOT) == (sha, R.REPO) else 1 / 0
    try:  # (Stage 1697) nor before its new tests were run on main; the same word goes past both
        assert R.not_ready(sha, None) == ["1 of the 1 cases was not run on main"] and not R.not_ready(sha, None, "the runners are down since the morning")
    finally:
        fail_first.lacks = lacks
    assert not R.not_ready(sha, None) and not R.not_ready(sha, {"sha": "d" * 40, "findings": [finding("minor", 1)]})
    why, = R.not_ready(sha, rec)
    assert path in why and "blocker a:1: not answered" in why and "major a:2: not answered" in why and "a:3" not in why, why
    kept = json.load(open(path))
    assert [(a["text"], a["answer"]) for a in kept] == [("wrong 1", ""), ("wrong 2", "")], kept

    def answer(*said):
        json.dump([{**a, "answer": s, "how": how} for a, (s, how) in zip(kept, said)], open(path, "w"))
        return R.unanswered(rec)
    long = "the test at line 9 holds it now"
    assert answer(("mended", long), ("left", long)) == [] and long in R.said_of(rec) and R.said_of({"sha": "c" * 40}) == ""
    assert answer(("left", long), ("refuted", "no")) == ["blocker a:1: a blocker is mended or refuted, not left", "major a:2: refuted, and not how or why"]
    # an answer to another finding is none; what is there is kept, what lacks is added
    json.dump([{**kept[0], "text": "another", "answer": "mended", "how": long}, {**kept[1], "answer": "mended", "how": long}], open(path, "w"))
    assert R.unanswered(rec) == ["blocker a:1: not answered"] and len(json.load(open(path))) == 3
    open(path, "w").write("{")
    assert "cannot be read" in R.unanswered(rec)[0] and open(path).read() == "{"


BEFORE = json.dumps({"sessions": ["Flow", "Puzzle", "Year1", "Speed"], "trusted_models": ["claude-opus-", "claude-fable-"]})


def looser(W, t, judge):
    """(Stage 1788; the user, 2026-12-31) A test made looser by the Judge's own word where that is plain, and what stays the user's."""
    files = {"native/tests/q.cpp": ['TEST_CASE("ui: a hint fades (Stage 9)") {', "\tCHECK(ms < 200);", "}", 'TEST_CASE("measured: salt dissolves (Stage 3)") {', "\tCHECK(g < 2);", "}",
                                    "constexpr double kSlack = 2;", 'TEST_CASE("lab: whole (Stage 4)") {', "\tCHECK(x < 2);", "}", 'TEST_CASE("lab: named by the spec (Stage 5)") {', "\tCHECK(x < 2);", "}"],
             "native/tests/ui.cpp": ['TEST_CASE("ui: a hint fades (Stage 9)") {', "\tCHECK(ms < 200);", "}"], "GAME_SPEC.md": ["the catalogue: `lab: named by", "  the spec`"]}
    text_of = lambda file: files.get(file, [])
    spoken = "\n".join(files["GAME_SPEC.md"])
    p = lambda line, file="native/tests/q.cpp", was=("CHECK(ms < 100);",), now=("CHECK(ms < 200);",), **more: {"file": file, "line": line, "was": list(was), "now": list(now), **more}
    for place, word in ((p(2), ""), (p(5), "measured: salt"), (p(7), "measured: salt"), (p(9), ""), (p(12), "named by the spec"), (p(2, record=True), "a record"), (p(1, W.KNOWN), "a known wrong"),
                        (p(2, "native/tests/test_invariants.cpp"), "to their word"), (p(2, "native/core/src/smooth_law.cpp"), "to their word"), (p(2, now=("CHECK(ms < 200);", "* doctest::may_fail()")), "aside"),
                        (p(2, was=('TEST_CASE("sweeps: heat (Stage 1)") {',), now=()), "sweeps: heat"), (p(2, was=("REQUIRE(check_C1(t).empty());",)), "check_C1"), (p(2, "native/tests/none.cpp"), "cannot be told")):
        got = W.users_own(place, text_of, spoken)
        assert (word in got) if word else got == "", (place, got)
    assert "cannot be told" in W.users_own(p(2), text_of, ""), "judged with no document to go by"
    # (Stage 1871) what the program calls put aside, or a way out, has no word of a skip in it, and is the user's all the same: by any of the three rulings
    offs = ("a test may be put aside: a condition or a block comment put in", "a way out put into a test", "a skip or a known wrong put in")
    for k, why in enumerate(offs):
        off = p(2, was=(), now=("if (slow) {", "return;", "}"), why=why, hunk=f"off{k}", basis="main")
        assert "aside" in W.users_own(off, text_of, spoken), why
        W.pend("stage-99998", [off], lambda put: 9997)
        for ruling in ("no_less", "stricter", "reasonable"):
            try:
                W.rule("stage-99998", 9997, k + 1, ruling, why="it was run before and it is run now, 1 and 2: nothing is lost, and what would fail before fails now as well, as anyone can see",
                       text_of=text_of, by=judge)
                raise SystemExit(f"{why}: ruled {ruling}")
            except ValueError as err:
                assert "aside" in str(err), (ruling, err)
    # (Stage 1924; the user, 2027-01-02) the drawing code's two budgets are the Judge's to raise where the drawing was measured no slower; no other record is
    size = "the shader needs 63 lines more for the boxed card, 11115 before and 11178 now, and the reason is in the stage's document; "
    for file, why, word in ((W.BUDGETS[0], size + "the frame was measured on the Mac, 4.1 ms before and 4.1 ms after: no slower", ""), (W.BUDGETS[1], size + "measured 120 fps and 120 fps, not slower", ""),
                            (W.BUDGETS[0], size + "nobody will notice it, and the drawing is surely no slower than it was before", "2027-01-02T09:20:14Z"),
                            (W.BUDGETS[0], size + "the frame was measured on the Mac, 4.1 ms before and 4.6 ms after: a little slower", "Anything slower is the user's"),
                            (W.BUDGETS[0], size + "measured to be no slower on the Mac, where it was played three times", "two figures"),
                            ("data/pace.json", size + "the frame was measured on the Mac, 4.1 ms before and 4.1 ms after: no slower", "a record")):
        W.pend("stage-99997", [p(1, file, was=("11115",), now=("11178",), record=True, hunk=f"{file} {why}", basis="main", why="a record")], lambda put: 9996)
        try:
            W.rule("stage-99997", 9996, 1, "reasonable", why=why, text_of=text_of, by=judge)
            said = ""
        except ValueError as err:
            said = str(err)
        assert (word in said) if word else not said, (file, why, said)
        os.remove(W.path("stage-99997"))
    os.remove(W.path("stage-99998"))
    # at one stage of its own: refused with half a reason and from another hand, then kept in its own list
    branch, places = "stage-99999", [p(2, "native/tests/ui.cpp", hunk="h1", basis="main", why="listed"), p(5, hunk="h2", basis="main", why="listed")]
    W.pend(branch, places, lambda put: 9998)
    whole = "it was held under 100 ms and is held under 200 ms now: a hint that fades in 150 ms no longer fails, which nobody can see, as the step before it takes 500"
    rule = lambda n, why=whole, by=judge: W.rule(branch, 9998, n, "reasonable", why=why, text_of=text_of, by=by)
    for n, how, word in ((1, {"why": "nobody can see it"}, "says what it checked"), (1, {"why": whole.replace("100 ms", "a tenth")}, "both figures"), (1, {"why": whole.replace("fails", "matters")}, "no longer fails"),
                         (1, {"why": "100 to 200: one of 150 no longer fails, and it is quite plain that it is so"}, "100 letters"), (1, {"by": {**judge, "name": "Flow"}}, "the Judge's alone"), (2, {}, "the user's own to allow")):
        try:
            rule(n, **how)
            raise SystemExit(f"ruled reasonable: {how}")
        except ValueError as err:
            assert word in str(err), (word, err)
    rule(1)
    (row,) = W.no_less(0, time.time() + 9, "reasonable")
    assert "ms < 100" in row and "ms < 200" in row and "why it is plain: it was held" in row and not [r for r in W.no_less(0, time.time() + 9) if branch in r], row
    os.remove(W.path(branch))


def after_landing(t, here, refused, taken):
    """(Stage 1786; the user, 2026-12-31) No stage needs a review before it lands; what one changes of main's tests waits for the Judge, each place."""
    import inbox
    import review_rulings as W
    now = {f: open(os.path.join(here, f), encoding="utf-8").read() for f in ("required.json", "places.json")}
    t.main("whole again", {f"{R.DIR}/routing.json": open(os.path.join(here, "routing.json"), encoding="utf-8").read(), R.REQUIRED: BEFORE})
    tip = t.branch({"tools/x.py": "after 1\n"})
    refused(t.ask(), "it has no review")
    # the user's file: by their own hand alone, whatever stands beside it
    t.branch({R.REQUIRED: now["required.json"]}, OPUS)
    refused(t.ask(CHEM), "the user alone signs it")
    t.main("no review before landing", {f"{R.DIR}/{f}": text for f, text in now.items()})
    for model, session in ((SONNET, FLOW), (OPUS, CHEM), (None, "nobody")):
        t.git("checkout", "-q", "main")
        t.branch({"tools/x.py": f"after {model}\n"}, model)
        taken(t.ask(session))
    was = "".join(f"CHECK(p{k} < 0.{k});\n// {k}\n" for k in range(1, 6))
    t.main("tests", {"native/tests/p.cpp": was, "bench/verify/p.jsonl": "1\n"})
    t.git("checkout", "-q", "main")
    t.branch({"native/tests/p.cpp": was.replace("0.1)", "0.9)").replace("0.2)", "0.02)").replace("CHECK(p3 < 0.3);\n", ""), "bench/verify/p.jsonl": "2\n"})
    branch = f"stage-{t.stage}"
    refused(t.ask(), "4 changed places of its tests are not asked of the Judge")
    refused(t.ask(), "not asked of the Judge", review_override="in a hurry, and it is only a limit")
    assert R.lock(dict(t.ask(), at=t.clock - 1000)) == "", "asked before the list came"
    assert R.lock(t.ask(), signing="inbox", asking=True) == "", "the sign-off itself may be asked beside them"
    n = R.ask_changed(branch, "HEAD")
    assert n and R.ask_changed(branch, "HEAD") is None, "asked once"
    e = inbox.load(n)
    assert e["kind"] == "judge" and all(w in e["summary"] for w in ("PLACE 4", "the program:", "CHECK(p1 < 0.9);")), e["summary"]
    refused(t.ask(), "4 changed places of its tests wait for the Judge's ruling")
    judge = {"session": "j", "name": W.RULER, "worktree": "/w"}
    at = {p["was"][0]: p["n"] for p in W.load(branch)}
    why = "it checked p2 under 0.2, it checks p2 under 0.02 now: a p2 between them fails now and passed before"
    rule = lambda k, ruling, **how: W.rule(branch, n, at[k], ruling, **{"by": judge, "why": why, **how})
    for k, ruling, how, word in (("CHECK(p1 < 0.1);", "no_less", {}, "a number or a comparison alone changed"), ("CHECK(p2 < 0.2);", "stricter", {"why": "tighter"}, "stricter says what"),
                                 ("CHECK(p2 < 0.2);", "stricter", {"why": "it is ten times tighter than it was, so that much more fails now than did"}, "has not both figures"),
                                 ("CHECK(p2 < 0.2);", "stricter", {"why": "it was held under 0.2 and it is held under 0.02 now, ten times tighter"}, "what would fail now"),
                                 ("CHECK(p1 < 0.1);", "stricter", {"why": "it was held under 0.1 and it is held under 0.9 now, and more would fail"}, "a limit made wider"),
                                 ("CHECK(p3 < 0.3);", "stricter", {}, "no line has a number alone changed"), ("1", "stricter", {}, "a record is not a line that judges"),
                                 ("CHECK(p2 < 0.2);", "stricter", {"by": {**judge, "name": "Flow"}}, "the Judge's alone"), ("CHECK(p1 < 0.1);", "allowed", {"words": "as you like it best"}, "not allowed")):
        try:
            rule(k, ruling, **how)
            raise SystemExit(f"ruled {ruling}: {k}")
        except ValueError as err:
            assert word in str(err), err
    rule("CHECK(p2 < 0.2);", "stricter")
    rule("1", "no_less", why="the record was made again: the reading moved within its resolution, all else is as it was")
    rule("CHECK(p3 < 0.3);", "refused")
    refused(t.ask(), "1 changed places of its tests are refused by the Judge")
    assert any("0.02" in line for line in W.no_less(0, time.time() + 9, "stricter")) and not any("0.02" in line for line in W.no_less(0, time.time() + 9)), "a list of its own"
    w = "2 before and 3 now, 0.2 before and 0.02 now, 100 and 5: more would fail"
    for stood, stands, word in ((["CHECK(a < 0.2);", "CHECK(b);"], ["CHECK(a < 0.02);"], "checks taken out"), (["CHECK(a >= 3);"], ["CHECK(a >= 2);"], "a limit made wider"),
                           (["for (int k = 0; k < 100; ++k)"], ["for (int k = 0; k < 5; ++k)"], "fewer turns"), (["CHECK(a < 0.2);", "CHECK(b > 3);"], ["CHECK(a < 0.02);", "CHECK(b > 2);"], "a limit made wider"),
                           (["CHECK(a < 3);"], ["CHECK(a <= 2);"], "no line has"), (["CHECK(a >= 2);"], ["CHECK(a >= 3);"], ""), (["CHECK(a > -2);"], ["CHECK(a > -3);"], "a limit made wider"),
                           (["CHECK(a == Approx(b).epsilon(0.02));"], ["CHECK(a == Approx(b).epsilon(0.2));"], "a limit made wider"), (["CHECK(a == Approx(b).epsilon(0.2));"], ["CHECK(a == Approx(b).epsilon(0.02));"], ""),
                           (["CHECK(2 > a);"], ["CHECK(3 > a);"], "a limit made wider"), (["CHECK(3 < a);"], ["CHECK(2 < a);"], "a limit made wider"), (["CHECK(2 < a);"], ["CHECK(3 < a);"], ""),
                           (["const double tolerance = 0.02;"], ["const double tolerance = 0.2;"], "a limit made wider"),
                           (["for (int k = 0; k < 5; ++k)"], ["for (int k = 0; k < 100; ++k)"], "")):
        got = W.not_stricter(stood, stands, w)
        assert (word in got) if word else got == "", (stood, stands, got)
    # (Stage 1915; request 2392) a new case put in right under a changed line of main's is none of what stands for that line
    had, line, case = ["CHECK(head(rest, kelvin) == 0.0);"], "CHECK(head(rest, moved, kelvin) == 0.0);", ['TEST_CASE("new") {', "if (x) {", "CHECK(a < -1e-9);", "}", "CHECK(b > 0.0);"]
    less = lambda a, b: (lambda own, new: W.elsewhere(a, own, new) or W.loosens(a, own))(*W.replacing(a, b))
    assert W.loosens(had, [line, "}", *case]) and less(had, [line, "}", *case]) == "", "a new case under the line is counted"
    assert less(had, [line, "}", *case, "}"]) == "" and W.replacing(had, [line, "}", *case, "}", "int k;"])[0] == [line, "}", "int k;"], "what follows the new case stands for main's"
    for then, word in (([line.replace("0.0", "0.1"), "}", *case], "what it is held to"), ([had[0].replace("0.0", "0.1"), "}", *case], "alone changed"), (["}", *case], "checks taken out"),
                      (["}", *case, had[0].replace("0.0", "0.1")], "alone changed"), (["}", *case, "}", had[0].replace("0.0", "0.1")], "alone changed")):
        assert word in less(had, then), (then, less(had, then))
    assert less(["const double most = 0.1;", *had], [line, "}", *case, "const double most = 0.5;"]), "a limit that stands in the new case alone, wider"
    assert less(['TEST_CASE("old") {', "CHECK(a < 1);"], ['TEST_CASE("new") {', "CHECK(a < 2);"]), "a case renamed, its limit wider"
    # a known wrong put in: the user's alone
    kept = open(W.path(branch)).read()
    k = W.pend(branch, [{"file": W.KNOWN, "line": 1, "was": [], "now": ["{x}"], "hunk": W.key(W.KNOWN, [], ["{x}"]), "basis": "main", "record": True, "why": "a record"}], lambda put: 9999)
    for ruling in ("no_less", "stricter"):
        try:
            W.rule(branch, k, max(p["n"] for p in W.load(branch)), ruling, why=why, by=judge)
            raise SystemExit(f"a known wrong ruled {ruling}")
        except ValueError as err:
            assert "the user's alone to accept" in str(err), err
    with open(W.path(branch), "w") as f:
        f.write(kept)
    looser(W, t, judge)
    # what was refused put back, and the loosened number too: nothing is in the way; changed once more: asked anew
    t.put("back", {"native/tests/p.cpp": was.replace("0.2)", "0.02)")})
    taken(t.ask())
    t.put("wider", {"native/tests/p.cpp": was.replace("0.2)", "0.5)")})
    refused(t.ask(), "1 changed places of its tests are not asked of the Judge")
    leaning(t, refused, taken, judge)
    alike(t, refused, taken, judge)
    in_hunks(t, refused, taken, judge)
    carried(t, refused, taken, judge)


def leaning(t, refused, taken, judge):
    """(Stage 1871) A ruling that leaned on a check the stage added elsewhere in the file holds while that check stands."""
    import review_rulings as W
    case = lambda name, *body: f'TEST_CASE("{name}") {{\n' + "".join(f"\t{line}\n" for line in body) + "}\n"
    was = case("a", "x();", "CHECK(kept(1));") + case("b", "y();")
    t.main("one to lean on", {"native/tests/lean.cpp": was})
    t.git("checkout", "-q", "main")
    moved = case("a", "x();") + case("b", "y();", "CHECK(kept(1));")
    t.branch({"native/tests/lean.cpp": moved})
    branch = f"stage-{t.stage}"
    n = R.ask_changed(branch, "HEAD")
    W.rule(branch, n, 1, "no_less", why="it checked kept(1) in the case a, it checks kept(1) in the case b now: the same call on the same thing",
           text_of=lambda file: R.git("show", f"HEAD:{file}").splitlines(), by=judge)
    assert W.load(branch)[0]["leans"] == ["CHECK(kept(1));"]
    taken(t.ask())
    t.put("the cover gone", {"native/tests/lean.cpp": case("a", "x();") + case("b", "y();")})
    refused(t.ask(), "1 changed places of its tests are not asked of the Judge")
    again = R.ask_changed(branch, "HEAD")
    assert again and [p["ruling"] for p in W.load(branch)] == ["lapsed", "pending"] and R.ask_changed(branch, "HEAD") is None, "asked anew, once"
    refused(t.ask(), "wait for the Judge's ruling")


def carried(t, refused, taken, judge):
    """(Stage 1924) The same lines on a branch that holds the commit ruled on take the ruling they had, a refusal too; without that commit, with one
    changed figure, a refusal since, a record, a check gone or a ruling taken back they are asked."""
    import review_rulings as W
    was = 'TEST_CASE("c") {\n\tx();\n\tCHECK(goals == 139);\n}\nTEST_CASE("d") {\n\ty();\n\tCHECK(kept(7));\n}\n'
    t.main("goals counted", {"native/tests/c.cpp": was, "bench/verify/c.jsonl": "1\n"})
    now = was.replace("139", "142")
    why = "goals were 139 and are 142 now, by three goals of a new puzzle: 139 no longer passes, and the count is of the data as it stands now"

    def stage(files, on=None):
        t.git("checkout", "-q", "main")
        t.branch({} if on else files)
        if on:
            t.git("reset", "-q", "--hard", on)
            t.put(f"Stage {t.stage}: x", files or {f"docs/{t.stage}.md": "x\n"}, SONNET)
        said = []
        return f"stage-{t.stage}", R.ask_changed(f"stage-{t.stage}", "HEAD", said), said

    def text(file):
        try:
            return R.git("show", f"HEAD:{file}").splitlines()
        except R.Unknown:
            return ["the rules"]  # (the bench has no GAME_SPEC.md)
    a, n, said = stage({"native/tests/c.cpp": now, "bench/verify/c.jsonl": "2\n"})
    assert n and not said
    for p in W.load(a):
        W.rule(a, n, p["n"], "no_less" if p.get("record") else "reasonable", why=why + " " * 3 + "a count of 142 no longer fails, which it did before, and one of 139 fails now", by=judge, text_of=text)
    _, m, said = stage({"native/tests/c.cpp": now})
    assert m and not said, "the same lines without the commit that was ruled on are asked"
    b, m, said = stage({"bench/verify/c.jsonl": "1\n"}, on=a)
    assert m is None and len(said) == 1 and f"carried from request {n} ({a})" in said[0], (m, said)
    taken(t.ask())
    assert R.ask_changed(b, "HEAD") is None and W.carried_on(b) == said, "asked nothing again, and said again"
    assert len([x for x in W.no_less(0, time.time() + 9, "reasonable") if "139" in x]) == 1, "named once on Saturday's list"
    assert [x for x, p in W.carried_since(0)] == [b] and not W.carried_since(time.time() + 9), "what the audit draws from"
    _, m, said = stage({}, on=b)
    assert m is None and f"({a})" in said[0], "carried from a carried one: the first is named"
    _, m, said = stage({"native/tests/c.cpp": was.replace("139", "141")}, on=a)
    assert m and not [x for x in said if "c.cpp" in x], "one changed figure is asked"
    _, m, said = stage({"native/tests/c.cpp": now.replace("142);", "142);\n\tz();")}, on=a)
    assert m and not said, "other lines beside it are asked"
    _, m, said = stage({}, on=a)
    assert m and len(said) == 1, "a record is asked, the lines beside it are not"
    # a ruling the Judge has taken back is not carried
    kept, W.WITHDRAWN = W.WITHDRAWN, (("native/tests/c.cpp", "CHECK(goals == 142);"),)
    try:
        _, m, said = stage({"bench/verify/c.jsonl": "1\n"}, on=a)
        assert m and not said, "taken back: asked"
    finally:
        W.WITHDRAWN = kept
    assert W.withdrawn({"file": kept[0][0], "now": ["\tCHECK(goals >= 143); // (Stage 1864: a floor)"]}) and W.withdrawn({"file": kept[1][0], "now": ["CHECK(bench >= 82);"]})
    assert not W.withdrawn({"file": kept[0][0], "now": ["CHECK(goals == 143);"]})
    # a refusal: carried as one; given since on a commit not held, the place is asked
    c, m, said = stage({"native/tests/c.cpp": now.replace("CHECK(kept(7));", "CHECK(kept(8));"), "bench/verify/c.jsonl": "1\n"}, on=a)
    assert m and len(said) == 1 and [p["ruling"] for p in W.load(c)] == ["reasonable", "pending"], "the one beside it alone is asked"
    W.rule(c, m, 2, "refused", why="kept(7) is what it checked, and no reason is given for 8", by=judge)
    f, m, said = stage({}, on=c)
    assert m is None and any(f"refused, carried from request" in x for x in said), (m, said)
    refused(t.ask(), "are refused by the Judge")
    _, m, said = stage({"native/tests/c.cpp": was.replace("CHECK(kept(7));", "CHECK(kept(8));")})
    assert m and not said, "refused elsewhere, its commit not held: asked"
    g, m, _ = stage({"native/tests/c.cpp": now})
    W.rule(g, m, 1, "refused", why="on this branch the third goal is not there, so the count is not what the data has", by=judge)
    _, m, said = stage({"bench/verify/c.jsonl": "1\n"}, on=a)
    assert m and not said, "refused since it was ruled, elsewhere: asked"
    # a ruling that leans on a check elsewhere in the file
    moved = was.replace("\tCHECK(goals == 139);\n", "").replace("\ty();\n", "\ty();\n\tCHECK(goals == 139);\n")
    d, n, _ = stage({"native/tests/c.cpp": moved})
    W.rule(d, n, 1, "no_less", why="it checked the goals in the case c, it checks the same goals in the case d now: nothing is lost", by=judge, text_of=text)
    _, m, said = stage({}, on=d)
    assert m is None and len(said) == 1, (m, said)
    _, m, said = stage({"native/tests/c.cpp": was.replace("\tCHECK(goals == 139);\n", "")}, on=d)
    assert m and not said, "what the ruling leaned on does not stand here"
    # what main has changed so since the branch left it (a landed stage's own lines, carried here) is no change of its; what it was before is
    mine = was.replace("139", "150")
    t.git("checkout", "-q", "main")
    e = t.branch({"native/tests/c.cpp": mine.replace("kept(7)", "kept(9)")})
    assert len(R.changed_tests_of(e)) == 2
    t.main("the goals of a landed stage", {"native/tests/c.cpp": mine})
    assert ["kept(9)" in str(p["now"]) for p in R.changed_tests_of(e)] == [True], "its own alone"
    t.main("taken back", {"native/tests/c.cpp": was})
    assert len(R.changed_tests_of(e)) == 2, "main has it no more: asked"


def alike(t, refused, taken, judge):
    """(Stage 1788) Two changes alike are two places, in one case or in two; a refused one may be asked again; a pattern of the list taken out."""
    import review_rulings as W
    case = lambda name: f'TEST_CASE("{name}") {{\n\tx();\n\tCHECK(same(1));\n\ty();\n\tCHECK(same(1));\n}}\n'
    whole = case("a") + case("b")
    t.main("two alike", {"native/tests/r.cpp": whole})
    t.git("checkout", "-q", "main")
    cut = whole.replace("\ty();\n\tCHECK(same(1));\n", "\ty();\n", 1)
    t.branch({"native/tests/r.cpp": cut})
    branch = f"stage-{t.stage}"
    n = R.ask_changed(branch, "HEAD")
    why = "it checked same(1) twice in the case, it checks it once now and the call between them changes nothing"
    W.rule(branch, n, 1, "refused", why=why, by=judge)
    refused(t.ask(), "refused by the Judge")
    W.save(branch, [{**p, "ruled_at": 1.0} for p in W.load(branch)])  # (the bench's commits are of an earlier day)
    t.put("the mend", {"tools/mended.py": "x = 1\n"})
    with contextlib.redirect_stdout(io.StringIO()):
        assert R.ask_again([1], "tools/mended.py:1", "HEAD", "the check stands in tools/mended.py now, on its first line") == 0
    refused(t.ask(), "wait for the Judge's ruling")
    # ruled on, as one asked before its key had its case; then the same line out of the other case: another place
    old = W.load(branch)
    W.save(branch, [{k: v for k, v in {**p, "ruling": "allowed", "hunk": p["text"]}.items() if k != "text"} for p in old])
    taken(t.ask())
    assert R.ask_changed(branch, "HEAD") is None, "asked again of what was ruled on under its old key"
    t.put("two", {"native/tests/r.cpp": whole.replace("\ty();\n\tCHECK(same(1));\n", "\ty();\n")})
    refused(t.ask(), "not asked of the Judge")
    W.save(branch, [{**p, "ruling": "allowed"} for p in old])
    refused(t.ask(), "1 changed places of its tests are not asked of the Judge")
    t.put("the other alone", {"native/tests/r.cpp": case("a") + cut[:len(cut) - len(case("b"))].replace('"a"', '"b"')})
    refused(t.ask(), "1 changed places of its tests are not asked of the Judge")
    t.git("checkout", "-q", "main")
    rules = json.loads(open(os.path.join(R.REPO, R.DIR, "places.json"), encoding="utf-8").read())
    t.branch({f"{R.DIR}/places.json": json.dumps({**rules, "tests": rules["tests"][1:], "more": ["x"]})})
    refused(t.ask(), "takes native/tests/* out of")
    t.git("checkout", "-q", "main")
    t.branch({f"{R.DIR}/places.json": "{"})
    refused(t.ask(), "takes every pattern out of")


def in_hunks(t, refused, taken, judge):
    """(Stage 1789; request 2131) A record file changed in several hunks is one place: asked, ruled on, signed. The older rulings' check read
    git's hunks and took the same ruling for one of a text changed since."""
    import review_rulings as W
    row = lambda k, most: f'  "p{k}": {{\n    "at_most": {most}\n  }}'
    name, whole = "native/tests/data/solved.json", lambda most: "{\n" + ",\n".join(row(k, most(k)) for k in range(9)) + "\n}\n"
    t.git("checkout", "-q", "main")
    t.main("a record", {name: whole(lambda k: 5)})
    t.git("checkout", "-q", "main")
    t.branch({name: whole(lambda k: 5 if k % 4 else 6)})
    branch = f"stage-{t.stage}"
    assert len([h for h in t.git("diff", "-U0", "main", "HEAD", "--", name).splitlines() if h.startswith("@@")]) == 3
    n = R.ask_changed(branch, "HEAD")
    assert [p["file"] for p in W.load(branch)] == [name], W.load(branch)
    refused(t.ask(), "wait for the Judge's ruling")
    W.rule(branch, n, 1, "no_less", why="before: nine rows; now: the same nine, three of them for another recipe; each is still held to its own", by=judge)
    taken(t.ask())
    t.put("a fourth hunk", {name: whole(lambda k: 5 if k % 2 else 6)})
    refused(t.ask(), "not asked of the Judge")


def self_test():
    import inbox
    import kernel_run
    import land
    import train
    here = os.path.join(R.ROOT, R.DIR)
    was = (R.REPO, R.PROJECTS, os.environ.get("CHEM_INBOX"))
    kernel_run.said = lambda *a, **k: (True, "")  # (Stage 1599: its own test's)
    import ask_gate
    ask_gate.off_for_tests()  # (Stage 1627: the same)
    import fail_first
    fail_first.off_for_tests()  # (Stage 1697: the same)
    with tempfile.TemporaryDirectory() as d:
        t = Bench(d)
        R.REPO, R.PROJECTS = t.repo, t.projects
        os.environ["CHEM_INBOX"] = os.path.join(d, "inbox")

        def refused(e, word, tip=None, **how):
            """Both locks refuse E for WORD: the inbox's hand, and the train, though its request says signed."""
            for provisional in ("", "go on"):
                try:
                    inbox.decide(e["id"], "escalated" if provisional else "signed", "good", provisional=provisional, **how)
                    raise SystemExit(f"signed: {word}")
                except ValueError as err:
                    assert word in str(err), (word, str(err))
            assert inbox.load(e["id"])["status"] == "open"
            forced = dict(inbox.load(e["id"]), status="signed", by="inbox")
            entry = {"branch": e["branch"], "tip": tip or R.full(e["head"])}
            got = train.unreviewed([entry], R.lock, lambda b: forced)
            assert got and word in got[0][1], (word, got)

        def taken(e, tip=None, **how):
            got = inbox.decide(e["id"], "signed", "good", **how)
            entry = {"branch": e["branch"], "tip": tip or R.full(e["head"])}
            assert train.unreviewed([entry], R.lock, R.newest) == [], R.lock(got, entry["tip"])
            return got
        try:
            # before the gate is on main it asks nothing
            t.branch({"tools/x.py": "2\n"})
            old = t.ask()
            assert R.lock(old) == "" and R.brief(old) == ""
            # (Stage 1786) the rule as it stood until the user's word of 2026-12-31, whom a review is asked of: what a review must be is held still
            t.main("the gate", {**{f"{R.DIR}/{f}": open(os.path.join(here, f), encoding="utf-8").read() for f in os.listdir(here) if f != "places.json"},
                                R.REQUIRED: BEFORE})
            t.git("checkout", "-q", "main")
            assert R.live() and R.lock(dict(old, at=t.clock - 100)) == "", "asked before the gate came"

            # a Sonnet session's stage: none, blocked, by the wrong model, by nobody, told another prompt, corrupted, stale: refused
            tip = t.branch({"tools/x.py": "3\n"})
            e = t.ask()
            assert "needs one" in R.brief(e)
            refused(e, "it has no review")
            t.reviewed(tip, "block", [BLOCKER])
            refused(e, "blocks it (1 blocker)")
            t.reviewed(tip, "pass", [BLOCKER])
            refused(e, "blocks it")
            t.reviewed(tip, model=SONNET)
            refused(e, "its model is claude-sonnet-5-5")
            t.reviewed(tip, said=False)
            refused(e, "no run of claude-opus-5-6 on this commit is found")
            t.reviewed(tip, session="")
            refused(e, "no run of")
            seen = t.reviewed(tip)["session"]
            with open(os.path.join(t.projects, "p", f"{seen}.jsonl"), "a") as f:
                f.write('{"attachment":{"type":"instructions","files":[{"path":"/x/MEMORY.md","type":"AutoMem","content":"- a"}]}}\n')
            refused(e, "not fresh: it was shown AutoMem")
            t.reviewed(tip, prompt_sha256="0" * 64)
            refused(e, "not as main has it")
            t.reviewed(tip, route="light")
            refused(e, "its files need full")
            t.reviewed(tip)
            path = os.path.join(R.folder(), f"{tip}.json")
            good = open(path).read()
            # (Stage 1675) a review kept is read-only: 1644's author wrote the answers into the record itself, and it read as corrupted
            assert os.stat(path).st_mode & 0o222 == 0, "a review kept can be written into"
            os.chmod(path, 0o644)  # (what is not whole is refused all the same)
            for bad, word in ((good.replace('"cost_usd": 1.0', '"cost_usd": 0.5'), "changed since it was made"), (good[:200], "corrupted"),
                              ("[]", "corrupted"), (good.replace('"verdict"', '"verdikt"'), "a field missing")):
                assert bad != good
                with open(path, "w") as f:
                    f.write(bad)
                refused(e, word)
            other = json.loads(good)
            other["sha"] = "0" * 40
            other["digest"] = R.digest(other)
            with open(path, "w") as f:
                json.dump(other, f)
            refused(e, "is of 000000000")
            with open(path, "w") as f:
                f.write(good)
            taken(e)
            assert "counts; pass by claude-opus-5-6 (full" in R.brief(e)
            # signed there; a change pushed after it is not landed; main merged, and the sign-off's own commit, are
            t.main("another", {"tools/y.py": "1\n"})
            t.git("merge", "-q", "--no-edit", "origin/main")
            t.put(f"Stage {t.stage}: signed off by the inbox, on the user's behalf (d; inbox request {e['id']})", {}, None)
            on = t.git("rev-parse", "HEAD")
            assert train.unreviewed([{"branch": e["branch"], "tip": on}], R.lock, R.newest) == []
            subject = f"Stage {t.stage}: signed off by the inbox, on the user's behalf (d; inbox request {e['id']})"
            assert land.signed_off(t.stage, e["branch"], subject) is None
            later = t.put(f"Stage {t.stage}: more", {"tools/x.py": "4\n"})
            assert "stale" in train.unreviewed([{"branch": e["branch"], "tip": later}], R.lock, R.newest)[0][1]
            assert "stale" in land.signed_off(t.stage, e["branch"], subject)
            e = t.ask()
            refused(e, "stale")
            # reviewed again from there: the new change alone, main's left out; its chain is looked at
            assert R.changed(tip, later) == ["tools/x.py"]
            t.reviewed(later, since=tip)
            taken(t.ask())
            os.unlink(path)
            assert "is gone" in R.lock(t.ask())
            with open(path, "w") as f:
                f.write(good)
            t.main("both change it", {"tools/x.py": "9\n"})
            assert R.own_tree(tip, later) is not None, "main is not merged in: read against the reviewed commit itself"
            goes_on(t, d, refused, taken)

            # who needs one: the session's name, its models, a commit's; not known, one is needed
            t.branch({"tools/x.py": "5\n"}, OPUS)
            assert R.required(t.ask(CHEM), "HEAD") == "" and taken(t.ask(CHEM))["status"] == "signed"
            t.session(FLOW, OPUS)
            for sid, model, word in ((FLOW, OPUS, "Flow's stages"), ("", OPUS, "not known"), (CHEM, SONNET, "a commit is claude-sonnet-5-5's"),
                                     (CHEM, None, "names no model")):
                t.branch({"tools/x.py": "6\n"}, model)
                e = t.ask(sid)
                assert word in R.required(e, "HEAD"), (word, R.required(e, "HEAD"))
                refused(e, "it has no review")
            new = "55555555-5555-5555-5555-555555555555"
            t.session(new, SONNET)
            t.branch({"tools/x.py": "7\n"}, OPUS)
            refused(t.ask(new), "the session that asked is claude-sonnet-5-5's")
            refused(t.ask(CHEM, author=None), "not known: asked with a branch's tools from before Stage 1591: merge main and ask again")

            # the kernel and the physics go to Fable at the end; what a puzzle's words need, to the light route; the strongest of a change's
            t.branch({"native/core/a.cpp": "2\n", "data/puzzles/p.json": "{1}\n"})
            tip = t.git("rev-parse", "HEAD")
            e = t.ask()
            t.reviewed(tip, route="light")
            refused(e, "its files need full")
            assert t.reviewed(tip)["model"] == OPUS
            refused(e, f"{FABLE} has not read its final version")
            assert t.reviewed(tip, final=True, route="science")["model"] == FABLE
            taken(e)
            routing = R.rules("routing.json")
            for files, want in ((["data/puzzles/p.json", "docs/TDD_1.md"], "light"), (["data/thermal.json"], "science"), (["native/game/src/ui.cpp"], "full"),
                                (["data/pace.json", "CHANGELOG.md"], "light"), (["new/thing"], "full"), (["data/schema/x.json"], "full"),
                                # (Stage 1695) the five by the user's word (q1857); the made record of the glass's modes is physics
                                *((["data/%s.json" % f], "full") for f in ("gestures", "about", "knobs", "palette", "structure_pictures")),
                                (["data/glass_modes.json"], "science"), (["data/palette.json", "data/thermal.json"], "science")):
                assert R.route_of(files, routing) == want, (files, want)

            final_read(t, d, refused, taken)
            pass_ends(t, d, refused, taken)

            # the inbox's override: with a reason, kept and said; for the commit it was given for alone
            t.branch({"tools/x.py": "8\n"})
            e = t.ask()
            try:
                inbox.decide(e["id"], "signed", "good", review_override="hurry")
                raise SystemExit("an override with no reason")
            except ValueError as err:
                assert "says why" in str(err)
            got = taken(e, review_override="main is red and this alone mends it; reviewed after")
            assert "REVIEW OVERRIDDEN" in got["why"] and got["review_override"]["by"] == "inbox"
            assert "REVIEW OVERRIDDEN" in open(os.path.join(d, "inbox", "verdicts.jsonl")).read()
            later = t.put("more", {"tools/x.py": "9\n"})
            assert "no review" in R.lock(inbox.load(e["id"]), later), "the override was for another commit"
            # the user's own signature stands; the user's file is signed by the user alone, whoever wrote it
            assert inbox.decide(t.ask()["id"], "signed", "", by="user")["status"] == "signed"
            t.branch({R.REQUIRED: json.dumps({"sessions": [], "trusted_models": ["claude-"]}) + "\n"}, OPUS)
            e = t.ask(CHEM)
            refused(e, "the user's file")
            inbox.decide(e["id"], "signed", "", by="user")
            assert R.lock(inbox.load(e["id"])) == ""

            # what cannot be read is refused; a question is none of its business
            assert "cannot tell" in R.lock(t.ask(head="123456789"))
            assert R.lock(dict(t.ask(), kind="question")) == ""
            t.main("a broken file", {f"{R.DIR}/routing.json": "{"})
            t.branch({"tools/x.py": "10\n"})
            e = t.ask()
            assert R.lock(e), "no review, and the rules cannot be read"

            # the run's own answer: a blocker blocks whatever its verdict; another model's, or none, is no review
            route = {"model": OPUS, "effort": "high", "most_usd": 1}
            said = {"structured_output": {"verdict": "pass", "summary": "s", "findings": [BLOCKER]}, "modelUsage": {OPUS: {}}, "session_id": "s",
                    "usage": {}, "total_cost_usd": 0.4}
            make = lambda got: R.record_of(got, tip, "b", "b", "", ("v1", "x"), "full", route, 3.0)
            assert make(said)["verdict"] == "block" and make({**said, "structured_output": {**said["structured_output"], "findings": []}})["verdict"] == "pass"
            for bad in ({**said, "modelUsage": {SONNET: {}}}, {**said, "is_error": True}, {"subtype": "error_max_budget_usd"}, {**said, "structured_output": None}):
                try:
                    make(bad)
                    raise SystemExit(f"a review made of {bad}")
                except R.Unknown:
                    pass
            for got in (said, {"subtype": "error_max_budget_usd", "total_cost_usd": 1.2}):  # (each run's cost, one with no review too)
                R.spent(tip, "b", "", "full", route, "v1", got, 60.0)
            rows = [json.loads(line) for line in open(os.path.join(R.folder(), "runs.jsonl"))][-2:]
            assert [(x["cost_usd"], x["verdict"], x["findings"]["blocker"]) for x in rows] == [(0.4, "pass", 1), (1.2, None, 0)], rows
            assert R.clean_env({"CLAUDE_CODE_SESSION_ID": "x", "CLAUDECODE": "1", "HOME": "/h", "GIT_DIR": "g"}) == {
                "HOME": "/h", "CLAUDE_CODE_DISABLE_AUTO_MEMORY": "1"}
            assert R.model_named("Claude Opus 5.6 <noreply@anthropic.com>") == "claude-opus-5-6" and R.model_named("A Person <a@b>") == ""
            after_landing(t, here, refused, taken)
        finally:
            R.REPO, R.PROJECTS = was[:2]
            os.environ.pop("CHEM_INBOX") if was[2] is None else os.environ.update(CHEM_INBOX=was[2])
    # (Stage 1614) check names the commit it judged
    ask = {"id": "7", "head": "abc123456"}
    assert R.judged("stage-1", ask, "abc123456" + "0" * 31) == " (of request 7, at abc123456)"
    assert "stage-1 is at def000000 now, NOT judged" in R.judged("stage-1", ask, "def" + "0" * 37)
    assert "no ask" in R.judged("stage-1", None, "def" + "0" * 37)
    # the rules as they stand here
    routing = json.load(open(os.path.join(here, "routing.json"), encoding="utf-8"))
    assert routing["rounds"] == {"science": "full"} and routing["routes"]["science"]["model"].startswith("claude-fable-"), "the user, 2026-12-29: \"Fable: C.\""
    assert set(routing["order"]) == set(routing["routes"]) and all(r["route"] in routing["order"] for r in routing["rules"])
    assert all(r["model"].startswith(("claude-opus-", "claude-fable-")) for r in routing["routes"].values()), "a reviewer weaker than the gate allows"
    print("review_gate: self-test ok")
    return 0
