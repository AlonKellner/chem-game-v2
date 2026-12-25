#!/usr/bin/env python3
"""(Stage 1385, docs/TDD_1385_ONCE_A_SOURCE.md) GitHub is asked through tools/ci.py alone, whose reader every session shares: its
cache, its pace and its backoff (Stage 626). On 2026-12-25 at 11:47 a session's own scripts, reading job lists straight
from GitHub eight at a time, met its limit, and every session and the conductor stood off for 16 minutes.

    gh_direct.py check          # every Python and shell script of the repository, and the Makefile: a call of gh or of
                                # api.github.com outside tools/ci.py is named, and fails (ctest gh_direct)
    gh_direct.py check FILE...  # these files (a session's own scripts, before they are run)
    gh_direct.py --self-test

ALLOWED holds what called gh itself before this check: downloads, and what changes something, which the reader never
answers from its cache. One is taken off as it moves to ci.py; none is added. Not looked at: the workflows (a runner's own
token, a limit of its own).
"""
import ast
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
READER = "tools/ci.py"
ALLOWED = {("tools/commit_gate.py", "workflow run"), ("tools/pace_arm.py", "run download"), ("tools/package.py", "run download"),
           ("tools/remote.py", "run download"), ("tools/smooth_blame.py", "run download"), ("tools/split_build.py", "run download"),
           ("tools/train.py", "run cancel"), ("tools/train.py", "run rerun")}
VERBS = "api|run|pr|workflow|release|issue|cache|variable|repo|secret|search"
SAID = re.compile(rf"(?:^|[;&|(`]|\$\()\s*(?:\w+=\S*\s+)*gh\s+({VERBS})\b(?:\s+([a-z-]+))?")
HOST = "api." + "github.com"
RUNS = {"run", "Popen", "call", "check_call", "check_output", "system", "popen", "getoutput"}


def python_calls(text):
    """[(line, "run download")] of a Python script: a command's list that begins with gh, a command given as one string to what
    runs it, and GitHub's own address."""
    got = []
    for node in ast.walk(ast.parse(text)):
        if isinstance(node, (ast.List, ast.Tuple)) and node.elts and isinstance(node.elts[0], ast.Constant) and node.elts[0].value == "gh":
            words = [e.value if isinstance(e, ast.Constant) and isinstance(e.value, str) else "?" for e in node.elts[1:3]]
            got.append((node.lineno, words[0] if words[:1] == ["api"] else " ".join(words) or "?"))
        elif isinstance(node, ast.Call) and (getattr(node.func, "attr", None) or getattr(node.func, "id", None)) in RUNS:
            for a in node.args[:1]:
                for c in ast.walk(a) if isinstance(a, (ast.Constant, ast.JoinedStr)) else ():
                    if isinstance(c, ast.Constant) and isinstance(c.value, str):
                        got += [(node.lineno, verb) for _, verb in shell_calls(c.value)]
        elif isinstance(node, ast.Constant) and isinstance(node.value, str) and re.search(rf"https?://{re.escape(HOST)}", node.value):
            got.append((node.lineno, HOST))
    return got


def shell_calls(text):
    got = []
    for n, line in enumerate(text.splitlines(), 1):
        bare = line.lstrip("\t @-")
        if bare.startswith("#"):
            continue
        for m in SAID.finditer(bare):
            got.append((n, m[1] if m[1] == "api" else f"{m[1]} {m[2] or '?'}"))
        if HOST in bare:
            got.append((n, HOST))
    return got


def calls_of(path, text):
    if path.endswith(".py"):
        try:
            return python_calls(text)
        except SyntaxError as e:
            return [(e.lineno or 0, "a script that does not parse")]
    return shell_calls(text)


def check(files, allowed=ALLOWED):
    """[what is wrong], FILES [(path, text)]."""
    bad = []
    for path, text in files:
        if path == READER or path == "tools/gh_direct.py":
            continue
        bad += [f"{path}:{line}: calls GitHub itself ({verb}): through python3 -I {READER} gh ..., or ci.gh(...)"
                for line, verb in calls_of(path, text) if (path, verb) not in allowed]
    return bad


def scripts():
    out = subprocess.run(["git", "-C", ROOT, "ls-files", "-co", "--exclude-standard", "--", "*.py", "*.sh", "Makefile", "*.mk"],
                         capture_output=True, text=True, check=True).stdout.split("\n")
    return [f for f in out if f and os.path.isfile(os.path.join(ROOT, f))]


def self_test():
    py = lambda text: check([("tools/x.py", text)])
    assert py('import subprocess\nsubprocess.run(["gh", "api", p])\n') == [
        "tools/x.py:2: calls GitHub itself (api): through python3 -I tools/ci.py gh ..., or ci.gh(...)"]
    assert len(py('f = lambda p: sp.run(["gh", "run", "download", p])')) == 1, "one no script had before"
    assert len(py('import os\nos.system("gh run list | head")')) == 1 and len(py('sp.run(f"cd x && gh api {p}", shell=True)')) == 1
    assert len(py(f'u = "https://{HOST}/repos/o/r"')) == 1
    assert py('sp.run([sys.executable, "-I", "tools/ci.py", "gh", "api", p])\nci.gh("api", p)\ns = "its log: gh run view 5"') == []
    sh = lambda text: check([("tools/x.sh", text)])
    assert len(sh("for r in $runs; do gh api repos/o/r/actions/runs/$r; done".replace("do ", "do\n"))) == 1
    assert len(sh("n=$(gh run list -L 5)")) == 1 and len(check([("Makefile", "x:\n\t@gh pr list\n")])) == 1
    assert sh("# gh api is not called\npython3 -I tools/ci.py gh api x\necho weigh runs") == []
    assert check([("tools/train.py", 'r(["gh", "run", "cancel", n])')]) == [] and len(check([("tools/train.py", 'r(["gh", "api", n])')])) == 1
    assert check([(READER, 'r(["gh", "api", n])')]) == []
    print("gh_direct: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if argv[:1] != ["check"]:
        print(__doc__)
        return 0 if argv in (["--help"], ["-h"]) else 2
    self_test()
    names = argv[1:] or scripts()
    read = [(f, open(f if argv[1:] else os.path.join(ROOT, f), errors="replace").read()) for f in names]
    bad = check(read)
    if not argv[1:]:
        used = {(p, verb) for p, text in read if p != READER for _, verb in calls_of(p, text)}
        bad += [f"tools/gh_direct.py: ALLOWED holds {p} ({verb}), which it no longer calls: take it off" for p, verb in sorted(ALLOWED - used)]
    print("\n".join(bad) if bad else f"gh_direct: {len(read)} scripts, none calls GitHub outside {READER} but the {len(ALLOWED)} kinds held")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
