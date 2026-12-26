#!/usr/bin/env python3
"""(Stage 1477, docs/TDD_1477_QUICK_CHECKS_FIRST.md) The checks of the commit gate that need no build, run on this machine
before a session asks for the gate (tools/commit_gate.py ask_here), beside each other, in seconds.

Of 136 gates that followed another on the same branch (2026-12-25, 01:00 to 21:00 UTC, the branches of four gates or more), 20
followed one that had failed on such checks alone: 16 runner-hours. Ten of these, run on the 20 commits, name the fault in 18.
The gate runs every one of them still: nothing here stands for it.

Which they are is read from ctest's own list (native/CMakeLists.txt): every entry that runs a script on the sources with no
built program, less LEFT, each with its reason. An entry added or renamed there is run here with no change to this file.

    quick_checks.py [--times]     # each check on the files as they stand; exit 1 where one fails
    quick_checks.py --at REV      # on REV merged with main as its gate would merge it, in a checkout of its own
    quick_checks.py --self-test
"""
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIPPED = 77  # (ctest's SKIP_RETURN_CODE: the check says it cannot run here)
MOST_S = 60  # a check that takes longer is left to the gate, and said
AT_ONCE = 4
# entries of the same form that are not run here, and why
LEFT = {
    "land_refresh": "the land tool's self-test under another word, 22 s",
    "godot_api_matches_binary": "reads a file that the build fetches",
}
# how a fault is mended, where the check's own words do not say it
MEND = {
    "credits_drift": "python3 -I tools/credits.py --write, then commit data/CREDITS.md",
    "simplifications_drift": "python3 -I tools/simplifications.py --write, then commit GAME_SPEC.md",
}


def entries(root=ROOT):
    """({name: command}, {name: why not}) of ctest's entries that run a script and are no tool's self-test."""
    text = re.sub(r"(?m)^\s*#.*$", "", open(os.path.join(root, "native", "CMakeLists.txt")).read())
    run, not_run = {}, {}
    for m in re.finditer(r"add_test\(\s*NAME\s+(\S+)\s+COMMAND\s+", text):
        name, words, i = m[1], [], m.end()
        while True:  # the command's words, quoted or not, to the call's closing bracket
            w = re.compile(r'\s*(?:"((?:[^"\\]|\\.)*)"|([^\s()"]+(?:\([^)]*\))?)|(\)))').match(text, i)
            if not w or w[3]:
                break
            words.append(re.sub(r"\\(.)", r"\1", w[1]) if w[1] is not None else w[2])
            i = w.end()
        script = next((x for x in words if x.endswith((".py", ".cmake"))), None)
        if not script or name.endswith("_self_test") or "--self-test" in words or os.path.basename(script).startswith("test_"):
            continue
        cmd = [x.replace("${CMAKE_COMMAND}", "cmake").replace("${CHEM_REPO_ROOT}", root)
               .replace("${CMAKE_SOURCE_DIR}", os.path.join(root, "native")) for x in words]
        if cmd[0] == "Python3::Interpreter":
            cmd[0] = sys.executable
        if name in LEFT:
            not_run[name] = LEFT[name]
        elif "$" in name or any("${" in x or "$<" in x for x in cmd):
            not_run[name] = "needs the build"
        else:
            run[name] = cmd
    return run, not_run


def one(cmd, root, most=MOST_S):
    """CMD's (state, its words, seconds): 'passed', 'failed', or 'not run' (no tool, too long, or it says it cannot here)."""
    began = time.time()
    script = next((c for c in cmd if c.endswith((".py", ".cmake"))), None)
    if script and not os.path.exists(script):
        return "not run", f"no {os.path.relpath(script, root)} here", 0.0
    try:
        r = subprocess.run(cmd, cwd=root, capture_output=True, text=True, timeout=most)
    except subprocess.TimeoutExpired:
        return "not run", f"over {most} s", time.time() - began
    except OSError as e:
        return "not run", str(e), time.time() - began
    out = (r.stdout + r.stderr).strip()
    return {0: "passed", SKIPPED: "not run"}.get(r.returncode, "failed"), out, time.time() - began


def results(root=ROOT, checks=None, most=MOST_S):
    """{name: (state, its words, seconds)} on ROOT's files as they stand."""
    checks = entries(root)[0] if checks is None else checks
    with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
        return dict(zip(checks, pool.map(lambda c: one(c, root, most), checks.values())))


MARKS = ("golden_rerecord", "budget_rewrite", "records_remake")  # what a merge driver leaves in the git directory it runs in


def at(sha, root=ROOT, checks=None, main="origin/main", fetch=True, only=None):
    """`results` on what SHA's gate runs them on (.github/actions/merge-main): SHA merged with main as it is now, or SHA
    alone where the merge conflicts or marks what is to be made again. Not SHA alone always, where main has moved on:
    `references` holds a branch to main's list of today (stage-1230's passed gate would have been refused so). In a
    checkout of its own, thrown away with the marks the merge leaves: not the files in hand, which may hold edits of no
    commit. ONLY: those names alone. None where git gives no checkout."""
    env = {k: v for k, v in os.environ.items() if not k.startswith(("GIT_", "CHEM_"))}
    git = lambda where, *a: subprocess.run(["git", "-C", where, *a], capture_output=True, text=True, env=env)
    if fetch:
        git(root, "fetch", "-q", "origin", "main")
    with tempfile.TemporaryDirectory(prefix="quick-checks-") as d:
        tree = os.path.join(os.path.realpath(d), "tree")
        try:
            if git(root, "worktree", "add", "-q", "--detach", tree, sha).returncode != 0:
                return None
            own = git(tree, "rev-parse", "--path-format=absolute", "--git-dir").stdout.strip()
            merged = git(tree, f"--attr-source={main}", "-c", "user.name=quick checks", "-c", "user.email=quick@checks.invalid",
                         "merge", "-q", "--no-edit", "--no-ff", "-m", "quick checks", main).returncode == 0
            if not merged or any(os.path.exists(os.path.join(own, m)) and os.path.getsize(os.path.join(own, m)) for m in MARKS):
                git(tree, "reset", "-q", "--hard", sha)
            if only is not None:
                checks = {n: c for n, c in (entries(tree)[0] if checks is None else checks).items() if n in only}
            return results(tree, checks)
        finally:
            git(root, "worktree", "remove", "--force", tree)


def mains(got, root=ROOT, checks=None, main="origin/main"):
    """(Stage 1507; Watch) The faults of GOT that main's own tip has too: no branch of main's can pass them."""
    bad = [n for n, r in got.items() if r[0] == "failed"]
    own = at(main, root, checks, main, fetch=False, only=bad) if bad else {}
    return [n for n in bad if (own or {}).get(n, ("",))[0] == "failed"]


def said(got, main=()):
    """(whether one fails, the lines to say): each fault with its words and its mend (MAIN: the names of those that are
    main's own), each check not run with why."""
    lines, bad = [], [n for n, r in got.items() if r[0] == "failed"]
    for n in bad:
        lines.append(f"{n} fails" + (" on main too: main's fault, not yours. Tell Watch, and ask again once main is mended:" if n in main else ":"))
        lines += ["    " + l for l in got[n][1].splitlines()[-8:]]
        if n in MEND and n not in main:
            lines.append(f"    mend: {MEND[n]}")
    lines += [f"{n} not run here, left to the gate: {(r[1].splitlines() or ['it says so'])[-1][:160]}" for n, r in got.items() if r[0] == "not run"]
    lines.append(f"quick checks: {len(bad)} of {len(got)} fail" if bad else f"quick checks: none of {len(got)} fails")
    return bool(bad), lines


def self_test():
    bad, py = [], [sys.executable, "-I"]
    got = results(checks={"fine": [*py, "-c", "pass"], "credits_drift": [*py, "-c", "print('the fault'); raise SystemExit(1)"],
                          "skipped": [*py, "-c", "print('no compiler'); raise SystemExit(77)"],
                          "no tool": [*py, os.path.join(ROOT, "tools/no_such_tool.py")], "no program": ["no-such-program-here"]})
    if {n: r[0] for n, r in got.items()} != {"fine": "passed", "credits_drift": "failed", "skipped": "not run", "no tool": "not run",
                                             "no program": "not run"}:
        bad.append(f"results: {got}")
    fails, lines = said(got)
    words = "\n".join(lines)
    if not fails or "the fault" not in words or "tools/credits.py --write" not in words or "no compiler" not in words:
        bad.append(f"said: {lines}")
    if said({n: r for n, r in got.items() if r[0] != "failed"})[0]:
        bad.append("said: a check that could not run stops the ask")
    if one([*py, "-c", "import time; time.sleep(30)"], ROOT, 0.5)[0] != "not run":
        bad.append("a check over its time: not left to the gate")
    # what a gate of a tip runs them on: its merge with main, whatever the files in hand; a conflict: the tip alone
    with tempfile.TemporaryDirectory() as d:
        env = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t"}

        def git(*a):
            return subprocess.run(["git", "-C", d, *a], capture_output=True, text=True, env=env, check=True).stdout.strip()

        def put(name, words, branch):
            git("checkout", "-q", *(["--orphan"] if not git("branch", "--list", branch) else []), branch)
            with open(os.path.join(d, name), "w") as f:
                f.write(words)
            git("add", "-A")
            git("commit", "-q", "-m", name)
            return git("rev-parse", "HEAD")
        git("init", "-q", "-b", "first")
        git("config", "user.name", "t")
        git("config", "user.email", "t@t")
        put("list", "old", "main")
        git("branch", "work")
        tip = put("work.txt", "x", "work")
        put("list", "new", "main")
        git("checkout", "-q", "work")
        open(os.path.join(d, "list"), "w").write("an edit of no commit")
        reads = {"list": [*py, "-c", "import os; print(open('list').read(), os.path.exists('work.txt')); raise SystemExit(1)"]}
        got = at(tip, d, reads, "main", fetch=False)
        if not got or got["list"][1] != "new True":
            bad.append(f"at: a branch behind main: {got}")
        git("checkout", "-q", "--", "list")
        tip = put("list", "mine", "work")
        got = at(tip, d, reads, "main", fetch=False)
        if not got or got["list"][1] != "mine True":
            bad.append(f"at: a branch that conflicts with main: {got}")
        # (Stage 1507) a fault main has itself is main's; one the branch brings is not
        has = lambda word: [*py, "-c", f"raise SystemExit('{word}' in open('list').read())"]
        two = {"branch's": has("mine"), "both's": [*py, "-c", "raise SystemExit(1)"], "neither's": has("nothing")}
        got = at(tip, d, two, "main", fetch=False)
        theirs = mains(got, d, two, "main")
        words = "\n".join(said(got, theirs)[1])
        if theirs != ["both's"] or words.count("not yours") != 1 or "branch's fails:" not in words or not said(got, theirs)[0]:
            bad.append(f"mains: {got}, {theirs}, {words}")
        # a driver that marks what is to be made again: the tip alone, and no mark left where a session merges
        git("config", "merge.marks.driver", "echo list > \"$(git rev-parse --git-dir)/records_remake\"")
        git("checkout", "-q", "main")
        put(".gitattributes", "list merge=marks\n", "main")
        got = at(tip, d, reads, "main", fetch=False)
        if not got or got["list"][1] != "mine True" or os.path.exists(os.path.join(d, ".git", "records_remake")):
            bad.append(f"at: a merge that marks a record: {got}")
        if at("no-such-commit", d, reads, "main", fetch=False) is not None or len(git("worktree", "list").splitlines()) != 1:
            bad.append("at: no commit, or a checkout left behind")
    # ctest's list as it is: these are found with the options they have there (the reader itself not broken), each script is
    # there, and what is left out or mended by name is an entry still
    run, not_run = entries()
    for n in ("credits_drift", "references", "simplifications_drift", "smell_rows", "game_tables", "changelog_form", "shader_compiles",
              "lab_no_libm"):
        if n not in run:
            bad.append(f"{n}: not found among ctest's entries")
    if "--markers" not in run.get("no_conflict_markers", []) or not any(r"\.(cpp|hpp)$" in x for x in run.get("lab_no_libm", [])):
        bad.append("an entry's options lost")
    for n in [*LEFT, *MEND]:
        if n not in run and n not in not_run:
            bad.append(f"{n}: named here, no entry of ctest's")
    for n, cmd in run.items():
        script = next(c for c in cmd if c.endswith((".py", ".cmake")))
        if not os.path.exists(script):
            bad.append(f"{n}: {script} is not there")
    for b in bad:
        print(f"quick_checks self-test: {b}")
    print("quick_checks self-test: " + ("FAILED" if bad else "ok"))
    return 1 if bad else 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    got = at(argv[argv.index("--at") + 1]) if "--at" in argv else results()
    if got is None:
        print("quick checks: no such commit here")
        return 2
    if "--times" in argv:
        for n, r in sorted(got.items(), key=lambda x: -x[1][2]):
            print(f"{r[2]:6.1f} s  {r[0]:8} {n}")
        for n, why in entries()[1].items():
            print(f"     -    not here {n}: {why}")
    fails, lines = said(got, mains(got) if "--at" in argv else ())
    print("\n".join(lines))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
