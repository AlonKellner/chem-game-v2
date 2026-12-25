"""(Stage 1394, docs/TDD_1394_A_REFUSED_REQUEST.md) GitHub refuses every request (its rate limit: gh prints the error's JSON
on stdout and exits 1): each workflow step that writes outputs still leaves only name=value lines in its file. And no
workflow writes a command's print to the file past tools/ci/outputs.sh.

  outputs_test.py        # the test (ctest ci_outputs)
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
REFUSED = '{\n  "message": "API rate limit exceeded for installation.",\n  "status": "403"\n}'
LINE = re.compile(r"[A-Za-z_][A-Za-z0-9_-]*=")
# a step that sends a program's print to the outputs (a value of the shell's own, echo "x=$x", is held by its line)
PAST = re.compile(r'(python3[^\n]*|gh (api|run)[^\n]*)(>>|tee -a) *"?\$GITHUB_OUTPUT')
WRITERS = {"kit-key": "ends in one line it makes itself", "gen_cache.py": "asks GitHub nothing", "import json": "asks GitHub nothing"}


def past(text):
    """The lines of a workflow's TEXT that write a program's print to the outputs, but WRITERS'."""
    return [m.group(0) for m in PAST.finditer(text) if not any(w in m.group(0) for w in WRITERS)]


def run(d, *argv, **env):
    """ARGV under tools/ci/outputs.sh with a gh that refuses: (its exit, its outputs' lines, its stderr)."""
    out = os.path.join(d, "out")
    open(out, "w").close()
    e = {**os.environ, "PATH": d + os.pathsep + os.environ["PATH"], "GITHUB_OUTPUT": out, "GH_TOKEN": "none", "GITHUB_ACTIONS": "true",
         "GITHUB_REPOSITORY": "x/y", "GITHUB_REF": "refs/heads/land/train", "GITHUB_REF_NAME": "land/train", "CI_LANDED_WAIT_S": "0",
         "LAND_STATE_DIR": d, "HOME": d, **env}
    e.pop("CI_NO_GITHUB", None)
    got = subprocess.run(["bash", "tools/ci/outputs.sh", *argv], cwd=ROOT, env=e, capture_output=True, text=True, timeout=100)
    return got.returncode, open(out).read().splitlines(), got.stderr


def main():
    with tempfile.TemporaryDirectory() as d:
        gh = os.path.join(d, "gh")
        with open(gh, "w") as f:
            f.write(f"#!/bin/sh\necho asked >> '{d}/asked'\ncat <<'J'\n{REFUSED}\nJ\n"
                    "echo 'gh: API rate limit exceeded for installation. (HTTP 403)' >&2\nexit 1\n")
        os.chmod(gh, 0o755)
        # the filter itself: what is not name=value goes to stderr, the command's exit is kept
        rc, lines, err = run(d, "sh", "-c", "echo a=1; echo 'ci: a notice'; gh api x; printf 'b-c=2 3'; exit 3")
        assert (rc, lines) == (3, ["a=1", "b-c=2 3"]) and "a notice" in err and "rate limit" in err, (rc, lines, err)
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        steps = {"the train's compile parts": (["python3", "-I", "tools/split_build.py", "due", "land/train", head], "go"),
                 "a branch's decide": (["python3", "-I", "tools/commit_gate.py", "decide", head, ""], "go")}
        for name, (argv, want) in steps.items():
            before = os.path.exists(os.path.join(d, "asked")) and len(open(os.path.join(d, "asked")).readlines()) or 0
            rc, lines, err = run(d, *argv)
            assert len(open(os.path.join(d, "asked")).readlines()) > before, f"{name}: GitHub was not asked, so nothing was refused"
            assert rc == 0 and all(LINE.match(x) for x in lines), (name, rc, lines, err[-600:])
            assert [x for x in lines if x.startswith(want + "=")], (name, lines, err[-600:])
        assert "go=true" in lines, ("a branch is gated where GitHub does not answer", lines)
        # main's commit: git's answer, or empty
        git = os.path.join(d, "git")
        for answer, sha in (("a" * 40 + "\\trefs/heads/main", "a" * 40), ("", ""), ("fatal: not read", "")):
            with open(git, "w") as f:
                f.write(f"#!/bin/sh\nprintf '{answer}\\n'\n")
            os.chmod(git, 0o755)
            assert run(d, "bash", "tools/ci/main_sha.sh")[:2] == (0, [f"sha={sha}"]), answer
    # every workflow's outputs by way of outputs.sh; the check fires on the two lines that failed on 2026-12-25
    assert past('run: echo "sha=$(gh api "repos/x/commits/main" --jq .sha 2> /dev/null || true)" >> "$GITHUB_OUTPUT"')
    assert past('run: python3 -I tools/split_build.py due "a" "b" >> "$GITHUB_OUTPUT" || true')
    for top, _, names in os.walk(os.path.join(ROOT, ".github")):
        for n in names:
            if n.endswith(".yml"):
                bad = past(open(os.path.join(top, n)).read())
                assert not bad, f"{n}: by way of tools/ci/outputs.sh (a line not name=value fails the step): {bad}"
    print("ci outputs: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
