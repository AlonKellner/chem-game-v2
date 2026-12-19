#!/usr/bin/env python3
"""(Stage 597, docs/TDD_597_LAND_FIRST.md; the user, 2026-12-19: "land first, approve after") A reading that moved
beyond its instrument's resolution is recorded, not waited for, and listed here for the user to look at when back: a
stage lands first and its moved readings are approved after. A reading the user does not take becomes a fix-forward
stage, as main's other failures do.

    approvals.py list                 # what waits for the user, a list a record made again (make approvals)
    approvals.py done N[,M] | all     # those the user has looked at and taken (make approvals DONE=)
    approvals.py banner               # at every make: how many lists wait
    approvals.py add WHAT [WHO]       # a list from stdin (the Makefile's sessions)
    approvals.py --self-test

The lists are this Mac's (records are made here alone, Stage 263), in ~/Library/Caches/chem-game-v2/approvals/
(CHEM_APPROVALS: another): pending/ what waits, done/ what was taken. APPROVE_LATER=0: as before Stage 597, a reading
beyond its resolution refuses the record until APPROVED=1.
"""
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time

LATER = os.environ.get("APPROVE_LATER", "1") != "0"
# chem_tool verify --record's line for a record kept, a reading beyond its resolution (native/hosts/headless/verify.cpp)
KEPT = "(kept: --approved"


def root():
    return os.environ.get("CHEM_APPROVALS") or os.path.expanduser("~/Library/Caches/chem-game-v2/approvals")


def where(cwd=None):
    """(branch, head) of the worktree at CWD: who made the record again."""
    def git(*a):
        r = subprocess.run(["git", *a], cwd=cwd, capture_output=True, text=True)
        return r.stdout.strip() if r.returncode == 0 else ""
    return git("symbolic-ref", "--short", "-q", "HEAD") or "(detached)", git("rev-parse", "--short=9", "HEAD")


def listed(what, lines, who=None, cwd=None):
    """LINES (what moved) of WHAT (the record made again: "golden records", "sessions", ...) put on the list, by WHO (a
    branch, "the train of ..."; else CWD's branch). The same list again (the same who, what and lines: a train made
    again) is one list. Its path, or None where nothing moved."""
    lines = [l.rstrip() for l in lines if l and l.strip()]
    if not lines:
        return None
    branch, head = where(cwd)
    who = who or branch
    key = hashlib.sha1(json.dumps([who, what, lines]).encode()).hexdigest()[:12]
    d = os.path.join(root(), "pending")
    os.makedirs(d, exist_ok=True)
    path = os.path.join(d, f"{key}.json")
    if not os.path.exists(os.path.join(root(), "done", f"{key}.json")) and not os.path.exists(path):
        entry = {"at": time.time(), "who": who, "head": head, "branch": branch, "what": what, "lines": lines}
        with open(path + ".tmp", "w") as f:
            json.dump(entry, f, indent=1)
        os.replace(path + ".tmp", path)
        print(f"!! approvals: {what} recorded with {len(lines)} lines beyond their resolution, listed for the user "
              "(make approvals): the stage goes on", file=sys.stderr)
    return path


def moved_of(output):
    """chem_tool verify --record's lines for the records it kept (a reading beyond its resolution), with their reports."""
    out, keep = [], False
    for line in output.splitlines():
        if line.startswith("MOVED "):
            keep = True
            out.append(line)
        elif keep and line.startswith(" ") and KEPT not in line:
            out.append(line)
        else:
            keep = False
    return out


def pending():
    """The lists waiting, oldest first: [(n, path, entry)], N counted from 1."""
    d = os.path.join(root(), "pending")
    got = []
    for name in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if name.endswith(".json"):
            try:
                with open(os.path.join(d, name)) as f:
                    got.append((os.path.join(d, name), json.load(f)))
            except (OSError, ValueError):
                continue
    got.sort(key=lambda pe: pe[1].get("at", 0))
    return [(n + 1, p, e) for n, (p, e) in enumerate(got)]


def show(out=sys.stdout):
    lists = pending()
    if not lists:
        print("approvals: nothing waits for the user", file=out)
        return 0
    print(f"approvals: {len(lists)} lists of readings recorded beyond their instrument's resolution, the stages gone on "
          "(make approvals DONE=1,2 or DONE=all once looked at; one not taken: a fix-forward stage)", file=out)
    for n, _, e in lists:
        when = time.strftime("%m-%d %H:%M", time.localtime(e.get("at", 0)))
        print(f"\n[{n}] {when} {e.get('who')} ({e.get('branch')} at {e.get('head')}): {e.get('what')}", file=out)
        for line in e.get("lines", []):
            print(f"    {line}", file=out)
    return 0


def done(which):
    """The lists WHICH ("all", or numbers as list shows them) moved to done/: taken by the user."""
    lists = pending()
    want = {n for n, _, _ in lists} if which.strip() == "all" else {int(x) for x in re.findall(r"\d+", which)}
    os.makedirs(os.path.join(root(), "done"), exist_ok=True)
    moved = 0
    for n, path, _ in lists:
        if n in want:
            os.replace(path, os.path.join(root(), "done", os.path.basename(path)))
            moved += 1
    print(f"approvals: {moved} taken, {len(lists) - moved} wait")
    return 0


def banner():
    n = len(pending())
    if n:
        print(f"!! approvals: {n} list{'s' if n > 1 else ''} of readings recorded beyond their resolution wait for "
              "the user (make approvals)", file=sys.stderr)
    return 0


def self_test():
    global LATER
    with tempfile.TemporaryDirectory() as d:
        os.environ["CHEM_APPROVALS"] = d
        verify_out = ("golden     ksp: digest for digest\n"
                      "MOVED      alum: yield 61.2 g (kept 60.1 g, resolution 0.1 g)\n"
                      "           its water 0.3 mL\n"
                      "           (kept: --approved, only after the user approved the change)\n"
                      "golden     rate: digest for digest\n")
        assert moved_of(verify_out) == ["MOVED      alum: yield 61.2 g (kept 60.1 g, resolution 0.1 g)",
                                        "           its water 0.3 mL"], moved_of(verify_out)
        assert listed("golden records", []) is None and pending() == []
        a = listed("golden records", moved_of(verify_out), who="stage-9")
        b = listed("golden records", moved_of(verify_out), who="stage-9")  # (the same, again: one list)
        assert a == b and [e["who"] for _, _, e in pending()] == ["stage-9"]
        time.sleep(0.01)
        listed("sessions", ["demo: 2 readings BEYOND"], who="the train of stage-9, stage-10")
        got = pending()
        assert [e["what"] for _, _, e in got] == ["golden records", "sessions"], got
        import io
        s = io.StringIO()
        show(s)
        assert "[1]" in s.getvalue() and "alum: yield" in s.getvalue() and "[2]" in s.getvalue(), s.getvalue()
        done("1")
        assert [e["what"] for _, _, e in pending()] == ["sessions"]
        listed("golden records", moved_of(verify_out), who="stage-9")  # (taken once: not listed again)
        assert [e["what"] for _, _, e in pending()] == ["sessions"]
        done("all")
        assert pending() == []
        del os.environ["CHEM_APPROVALS"]
    print("approvals: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["list"] or not argv:
        return show()
    if argv[:1] == ["done"] and len(argv) > 1:
        return done(",".join(argv[1:]))
    if argv[:1] == ["banner"]:
        try:
            return banner()
        except OSError:
            return 0
    if argv[:1] == ["add"] and len(argv) > 1:
        listed(argv[1], sys.stdin.read().splitlines(), who=argv[2] if len(argv) > 2 else None)
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
