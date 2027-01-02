#!/usr/bin/env python3
"""(Stage 1627, docs/TDD_1627_THE_GATE_LOOKED_FOR.md; the inbox's yes, 2026-12-27) Whether a gate passed on what a sign-off asks,
looked for by the tool. Request 1760 said "Branch gate passed"; none had, it was signed on the sentence, and its train failed on a
check of seconds.

    ask_gate.py [COMMIT]       # what is found for COMMIT (HEAD): exit 1 where no gate passed
    ask_gate.py --self-test

look(tip) is asked twice: by make ask (none passed: refused, or INCOMPLETE with the reason; words that say one passed: refused, whatever
INCOMPLETE says) and by the inbox's signature (none passed: its why names the gate). A gate counts as the train counts it (train.own_gate),
on the commit asked or an earlier one where all that follows is main merged by itself, documents (GAME_SPEC.md too: its version
line meets main's at nearly every merge) or generated files. The Mac's own
make gate keeps no commit, so it is not found here.
"""
import os
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BACK_MOST = 12  # commits looked back over
CLAIM = re.compile(r"\bgates?\b(?!-)[^\n]{0,80}?\b(pass(?:ed|es)?|green|ok)\b|\b(pass(?:ed|es)?|green)\b[^\n]{0,30}?\b(?:the|its|a|branch|full) (?:\w+ )?gate\b", re.I)
# (Stage 1748) the hand's, the pour's and the frame's rounds
HAND = re.compile(r"native/game/src/(ui|ui_controls|hand|hand_player|lab_pouring)\.cpp$")
DENIED = re.compile(r"\b(no|not|none|never|without|before|until|when|once|where|if)\b|\breview gate", re.I)
# (Stage 1947) a commit cut to nine letters is digits alone once in 70: a word git knows as a commit is one, whatever its letters
RUN, SHA = re.compile(r"\b\d{9,}\b"), re.compile(r"\b(?=[0-9a-f]*\d)[0-9a-f]{7,40}\b")


def git(*a, root):
    r = subprocess.run(["git", *a], cwd=root, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else ""


def adds(commit, root, main):
    """What COMMIT changes over its first parent that a gate judges: main's own part of a merge, documents and generated files aside."""
    import commit_gate
    import follow
    with tempfile.TemporaryDirectory(prefix="ask_gate.") as d:
        repo = follow.Repo(root, d)
        parents = git("log", "-1", "--format=%P", commit, root=root).split()
        if len(parents) == 1:
            was = parents[0]
        elif len(parents) == 2 and subprocess.run(["git", "merge-base", "--is-ancestor", parents[1], main], cwd=root).returncode == 0:
            was = follow.merged_again(repo, commit, parents)
        else:
            return ["a merge of what is not on main"]
        if not was:
            return ["a merge that cannot be made again"]
        return [f for f in follow.not_generated(repo, was, commit) if f != follow.SPEC and not commit_gate.documents([f])]


def look(tip="HEAD", root=ROOT, gate=None, main="origin/main"):
    """{"ok", "state", "sha", "run", "said"} of the gate that judges TIP."""
    import commit_gate
    if gate is None:
        import train
        gate = train.own_gate
    tip = git("rev-parse", "-q", "--verify", f"{tip}^{{commit}}", root=root)
    out = lambda ok, state, said, sha="", run="": {"ok": ok, "state": state, "sha": sha, "run": str(run or ""), "said": said}
    if not tip:
        return out(False, "unknown", "the commit asked is not in the repository")
    base = git("merge-base", main, tip, root=root)
    files = git("diff", "--name-only", base, tip, root=root).splitlines() if base else ["?"]
    if commit_gate.documents(files):
        return out(True, "documents", "Documents alone: no gate is needed.")
    line = [tip, *git("rev-list", "--first-parent", f"{base}..{tip}", root=root).split()[1:]][:BACK_MOST]
    for k, c in enumerate(line):
        v, sha, url, note = gate(c)
        if v is None and note:
            return out(False, "unknown", f"whether a gate passed is not known: {note}")
        if v is not None:
            run = commit_gate.run_number({"details_url": url or ""})
            on = f"{sha[:9]} (run {run})" + ("" if sha == tip else ", and what follows it is no code, no test and no data of the branch's")
            if v in ("passed", "main"):
                return out(True, v, f"Gate found by the tool: passed on {on}" + ("." if v == "passed" else f", but for main's own known failures ({note})."), sha, run)
            return out(False, v, {"running": f"its gate still runs on {on}", "records": f"its gate failed on records on {on}: {note}"}.get(
                v, f"its gate {v} on {on}" + (f": {note}" if note else "")), sha, run)
        new = adds(c, root, main)
        if new:
            return out(False, "none", f"no gate judges what is asked: {c[:9]} changes {', '.join(new[:3])}{' ...' if len(new) > 3 else ''}, "
                       "and none ran since (make remote-check on the pushed tip)")
    return out(False, "none", "no gate judges what is asked (make remote-check on the pushed tip)")


def passed_run(run):
    """Whether RUN is a gate that passed: a branch's, a train's or main's; a run of chosen tests is none."""
    import ask_runs
    got = ask_runs.view(run) or {}
    return got.get("conclusion") == "success" and any(n.startswith("gate (") for n in (j.get("name") or "" for j in got.get("jobs", [])))


def false_claim(text, root=ROOT, gate=None, run_ok=None):
    """The sentence of TEXT that says a gate passed and names neither a run nor a commit whose gate did; "" where there is none."""
    for said in re.split(r"(?<=[.;!?])\s+|\n+", text or ""):
        m = CLAIM.search(said)
        if not m or DENIED.search(said[max(0, m.start() - 40):m.end()]):
            continue
        if any((run_ok or passed_run)(r) for r in RUN.findall(said)):
            continue
        if any((look(s, root, gate)["ok"]) for s in SHA.findall(said) if git("rev-parse", "-q", "--verify", f"{s}^{{commit}}", root=root)):
            continue
        return said.strip()[:200]
    return ""


def heads_changed(tip="HEAD", root=ROOT, main="origin/main"):
    """(Stage 1640) What TIP changed of the two lines the land writes or the merges keep, by hand or by a merge gone wrong:
    GAME_SPEC.md's Version line is its main's (the merge base's), CHANGELOG.md's first is its title. "" where both stand."""
    base = git("merge-base", main, tip, root=root)
    version = lambda rev: next((l for l in git("show", f"{rev}:GAME_SPEC.md", root=root).splitlines() if re.match(r"Version \d", l)), "")
    out, was, now = [], version(base) if base else "", version(tip)
    if was and was != now:
        out.append(f"GAME_SPEC.md's Version line is {now[:16]!r}, and its main's ({base[:9]}) is {was[:16]!r}: the land writes it; put this back whole: {was}")
    title = "# GAME_SPEC version history"
    first = git("show", f"{tip}:CHANGELOG.md", root=root).split("\n")[0]
    if first and first != title:
        out.append(f"CHANGELOG.md begins with {first[:50]!r}: its first line is {title!r}, the stage's Unreleased entry under it")
    return "; ".join(out)


BUDGET = "tools/pass_budget.json"
PASSES_OF = ("native/game/shader/", "native/hosts/godot/optics_compute.", "tools/pass_compile.py")


def budget_alone(tip="HEAD", root=ROOT, main="origin/main"):
    """(Stage 1695) Why TIP's tools/pass_budget.json is not its own to change: the passes it counts are made of nothing the
    branch changed, so what moved is main's, and three stages were blocked in review for it. "" where all is well."""
    base = git("merge-base", main, tip, root=root)
    files = git("diff", "--name-only", base, tip, root=root).splitlines() if base else []
    if BUDGET not in files or any(f.startswith(PASSES_OF) for f in files):
        return ""
    return f"{BUDGET} is changed and nothing its passes are made of is: put main's back (git checkout {base[:9]} -- {BUDGET})"


def recorded(root):
    """(whether the tree at ROOT holds its passes' counts to the instruction, what was said); True where it cannot be told here."""
    try:
        r = subprocess.run([sys.executable, "-I", os.path.join(root, "tools", "pass_compile.py"), "--recorded"], cwd=root, capture_output=True, text=True, timeout=240)
    except (OSError, subprocess.SubprocessError) as e:
        return True, str(e)
    return r.returncode != 1, r.stdout.strip()[-300:]


def budget_owed(tip="HEAD", root=ROOT, main="origin/main", held=None):
    """(Stage 1726) The other half of budget_alone: a branch that changes what the passes are made of carries their record as it leaves
    them, or the next stage finds the change in its own (1710's was blocked in review as 1709's and 1713's). "" where all is well, or where
    the tree at ROOT is not TIP's."""
    base = git("merge-base", main, tip, root=root)
    files = git("diff", "--name-only", base, tip, root=root).splitlines() if base else []
    here = git("rev-parse", "HEAD", root=root) == git("rev-parse", tip, root=root)
    if not here or not any(f.startswith(PASSES_OF) for f in files):
        return ""
    ok, said = (held or recorded)(root)
    return "" if ok else f"the branch changes what the passes are made of, and {BUDGET} is not as it leaves them ({said}): python3 -I tools/pass_compile.py --write, and commit it"


def hand_said(run, tip="HEAD", root=ROOT, main="origin/main", left=None):
    """(Stage 1748; the inbox, 2026-12-29) "" or one line, a warning alone, of a stage that changes the hand, the pour or the frame's
    rounds (HAND): how many tests its gate (RUN) left out for their time. Stage 1673 broke three of those, found on main."""
    base = git("merge-base", main, tip, root=root)
    files = [f for f in git("diff", "--name-only", base, tip, root=root).splitlines() if HAND.match(f)] if base else []
    if not files or not run:
        return ""
    try:
        if left is None:
            import ci
            left = lambda r: ci.run_failures(r, newest=True).get("left") or {}
        n = len(left(run).get("limit") or ())
    except Exception as e:  # (a warning: GitHub away stops no ask)
        return f"it changes {', '.join(map(os.path.basename, files))}, and what its gate left out could not be read ({str(e)[:80]})"
    return n and (f"it changes {', '.join(map(os.path.basename, files))}, and {n} tests over the time limit were left out of its gate; run on purpose "
                  f"the ones that play what you changed, and name them here (python3 -I tools/ci.py left {run}; make remote-check RE='...')") or ""


def off_for_tests(ok=True):
    """The self-tests of the tools that ask this (their commits are made up)."""
    globals().update(look=lambda *a, **k: {"ok": ok, "state": "passed" if ok else "none", "sha": "", "run": "", "said": "" if ok else "no gate judges what is asked"},
                     false_claim=lambda *a, **k: "", heads_changed=lambda *a, **k: "", budget_alone=lambda *a, **k: "", budget_owed=lambda *a, **k: "",
                     hand_said=lambda *a, **k: "")


def self_test():
    with tempfile.TemporaryDirectory() as d:
        def run(*a):
            r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=d, capture_output=True, text=True)
            assert r.returncode == 0, (a, r.stderr)
            return r.stdout.strip()

        def put(f, text, words="x"):
            os.makedirs(os.path.dirname(os.path.join(d, f)) or d, exist_ok=True)
            with open(os.path.join(d, f), "w") as o:
                o.write(text)
            run("add", "-A")
            run("commit", "-q", "-m", words)
            return run("rev-parse", "HEAD")
        run("init", "-q", "-b", "main")
        put("native/a.cpp", "1\n")
        put("data/b.json", "{}\n")
        run("update-ref", "refs/remotes/origin/main", "HEAD")
        run("checkout", "-q", "-b", "stage-1")
        page = "https://github.com/o/r/actions/runs/{}/job/5"
        ends = {}
        gate = lambda c: (ends[c][0], c, page.format(ends[c][1]), ends[c][2]) if c in ends else (None, None, None, "")
        see = lambda tip="HEAD": look(tip, d, gate)
        put("docs/x.md", "words\n")
        assert see()["ok"] and see()["state"] == "documents"
        code = put("native/a.cpp", "2\n")
        got = see()
        assert not got["ok"] and "no gate judges" in got["said"] and "native/a.cpp" in got["said"], got
        for v, word in (("running", "still runs"), ("failed", "its gate failed"), ("records", "failed on records")):
            ends[code] = (v, 123456789, "lab_tests.x.1")
            assert not see()["ok"] and word in see()["said"] and "123456789" in see()["said"], see()
        ends[code] = ("main", 123456789, "known.1")
        assert see()["ok"] and "known failures (known.1)" in see()["said"]
        ends[code] = ("passed", 123456789, "")
        assert see()["ok"] and see()["run"] == "123456789" and "what follows" not in see()["said"], see()
        # what follows it: documents, and main merged by itself, are covered; a data file, a merge settled by hand in code, are not
        put("CHANGELOG.md", "x\n")
        put("GAME_SPEC.md", "Version 2\n")
        run("checkout", "-q", "main")
        put("native/c.cpp", "main's\n")
        put("native/a.cpp", "main's 2\n")
        run("update-ref", "refs/remotes/origin/main", "HEAD")
        run("checkout", "-q", "stage-1")
        run("merge", "-q", "--no-edit", "main~1")
        clean = run("rev-parse", "HEAD")
        assert see()["ok"] and see()["sha"] == code and "what follows it" in see()["said"], see()
        put("data/b.json", '{"x": 1}\n')
        assert not see()["ok"] and "data/b.json" in see()["said"], see()
        run("checkout", "-q", "-B", "stage-1", clean)
        subprocess.run(["git", "merge", "-q", "--no-commit", "main"], cwd=d, capture_output=True)
        put("native/a.cpp", "both\n", "main merged")
        assert not see()["ok"] and "native/a.cpp" in see()["said"], see()
        assert look("HEAD", d, lambda c: (None, None, None, "GitHub not answering"))["state"] == "unknown"
        # (Stage 1640) the Version line edited by hand, or taken wrong in a merge; a CHANGELOG that lost its first line
        run("checkout", "-q", "-B", "stage-2", "main")
        put("CHANGELOG.md", "# GAME_SPEC version history\n\n## Unreleased\n")
        put("GAME_SPEC.md", "# Spec\n\nVersion 0.7.0 (history).\n\n# A\n")
        run("update-ref", "refs/remotes/origin/main", "HEAD")
        put("GAME_SPEC.md", "# Spec\n\nVersion 0.7.0 (history).\n\n# A\n- mine\n")
        assert heads_changed("HEAD", d) == "", heads_changed("HEAD", d)
        put("GAME_SPEC.md", "# Spec\n\nVersion 0.8.0 (history).\n\n# A\n- mine\n")
        assert "put this back whole: Version 0.7.0 (history)." in heads_changed("HEAD", d), heads_changed("HEAD", d)
        put("GAME_SPEC.md", "# Spec\n\nVersion 0.7.0 (history).\n")
        put("CHANGELOG.md", "## Unreleased\n\n# GAME_SPEC version history\n")
        assert heads_changed("HEAD", d).startswith("CHANGELOG.md begins with '## Unreleased'"), heads_changed("HEAD", d)
        # (Stage 1695) the passes' budget changed alone, then with the shader, then main's taken in a merge
        run("checkout", "-q", "-B", "stage-3", "origin/main")
        put(BUDGET, "{1}\n")
        assert "nothing its passes are made of is: put main's back (git checkout" in budget_alone("HEAD", d), budget_alone("HEAD", d)
        put("native/game/shader/optics_pixel.glsl", "void f() {}\n")
        assert budget_alone("HEAD", d) == "", budget_alone("HEAD", d)
        # (Stage 1726) what the passes are made of changed: its record is as the branch leaves it; a branch that changed none is not asked
        no = lambda root: (False, "not the record's counts: BEAMS")
        assert "is not as it leaves them (not the record's counts: BEAMS): python3 -I tools/pass_compile.py --write" in budget_owed("HEAD", d, held=no), budget_owed("HEAD", d, held=no)
        assert budget_owed("HEAD", d, held=lambda root: (True, "")) == "" and budget_owed("HEAD~1", d, held=no) == ""
        os.makedirs(os.path.join(d, "tools"), exist_ok=True)
        for rc, ok in ((0, True), (1, False), (77, True)):
            with open(os.path.join(d, "tools", "pass_compile.py"), "w") as f:
                f.write(f"import sys\nprint('said', sys.argv[1:])\nsys.exit({rc})\n")
            assert recorded(d) == (ok, "said ['--recorded']"), (rc, recorded(d))
        os.remove(os.path.join(d, "tools", "pass_compile.py"))
        run("update-ref", "refs/remotes/origin/main", "HEAD")
        assert budget_owed("HEAD", d, held=no) == ""
        run("checkout", "-q", "-B", "stage-4", "HEAD~2")
        put("docs/y.md", "words\n")
        run("merge", "-q", "--no-edit", "origin/main")
        assert budget_alone("HEAD", d) == "", budget_alone("HEAD", d)
        run("checkout", "-q", "stage-1")
        # the words: a gate that passed is named by its run or its commit; else it is a false claim
        ran = lambda r: r == "123456789"
        lie = lambda text: false_claim(text, d, gate, ran)
        assert lie("A puzzle. Remote: 29/29. Branch gate passed; make review PASS on ecff24370.") == "Branch gate passed;"
        assert lie("The gate is green.") and lie("It passed the full gate.") and lie("Gate ok on the tip.") and lie("The gate passed (run 999999999).")
        for true in (f"The gate passed on {code[:9]}; since then the data changed.", "The gate on it (run 123456789) is green.", "No gate passed yet.",
                     "Asked before its gate passed.", "The review gate passed.", "The gated tests are ok.", "The flood gate is open."):
            assert lie(true) == "", (true, lie(true))
        # (Stage 1947) a commit whose first seven letters are digits alone is a commit all the same; digits git knows nothing of are none
        digits = next(c for c in (run("commit-tree", "stage-1^{tree}", "-p", "stage-1", "-m", str(k)) for k in range(2000)) if c[:7].isdigit())
        passed = lambda c: ("passed", c, "", "")
        assert false_claim(f"The gate passed on {digits[:7]}.", d, passed, ran) == "" and false_claim("The gate passed on 1234567.", d, passed, ran)
        # (Stage 1748) the hand's files changed: what the gate left out for its time is said; other files, no gate or nothing left: no word
        limit = lambda r: {"limit": ["lab_tests.kept.1", "lab_tests.kept.2"], "cover": ["x"]}
        run("checkout", "-q", "-B", "stage-5", "origin/main")
        put("native/game/src/ui_compose.cpp", "1\n")
        assert hand_said("77", "HEAD", d, left=limit) == ""
        put("native/game/src/ui_controls.cpp", "1\n")
        said = hand_said("77", "HEAD", d, left=limit)
        assert all(w in said for w in ("ui_controls.cpp", "2 tests over the time limit", "left 77")) and "ui_compose" not in said, said
        assert hand_said("", "HEAD", d, left=limit) == "" and hand_said("77", "HEAD", d, left=lambda r: {}) == ""
        away = lambda r: 1 / 0
        assert "could not be read" in hand_said("77", "HEAD", d, left=away)
    print("ask_gate: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    got = look(argv[0] if argv else "HEAD", os.getcwd())
    print(("" if got["ok"] else "!! ") + got["said"])
    return 0 if got["ok"] else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
