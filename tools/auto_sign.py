#!/usr/bin/env python3
"""(Stage 1020, docs/TDD_1020_SIGNED_BY_RULE.md; the user, 2026-12-23 ~18:30, through the inbox) A routine tooling stage
signed by rule as it is asked, not waited on for the inbox's hand.

Signed when ALL hold:
  (a) the branch changes only tooling: tools/, .github/, the Makefile, docs/ and CHANGELOG.md; no game code or data;
  (b) no record moved (nothing under bench/ or data/: (a)) and no approvals listed by its branch;
  (c) the self-tests of the tools it changes ran here and passed;
  (d) every CI run it cites reached the goldens and passed (Stage 1015's reading), or it cites none;
  (e) a sign-off (not a question), asked complete: no INCOMPLETE, no RUNS_SAID=1.
Left for the inbox's hand, said why in the log: every 5th that would be signed, and any that touches HAND (the train,
the gate's workflow, the inbox and this rule themselves). AUTO_SIGN=0: none signed by rule.
(Stage 1521) A pause every session reads (inbox/sign_pause.json): until its time, all of them wait for the inbox's hand.

  auto_sign.py pause MINUTES WHY   (make sign-pause MINUTES=60 WHY='...'; PAUSE_MOST minutes at most)
  auto_sign.py resume              (make sign-pause OFF=1)
  auto_sign.py paused              (make sign-pause: whether one holds)
Each, signed or left, is logged in ~/Library/Caches/chem-game-v2/inbox/auto_signed.log.
"""
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLING = ("tools/", ".github/", "docs/", "Makefile", "CHANGELOG.md")
HAND = ("tools/train.py", ".github/workflows/gate.yml", "tools/inbox.py", "tools/auto_sign.py", "tools/ask_runs.py",
        "tools/ask_complete.py", "tools/ask_gate.py", "tools/left_tests.py", "tools/kernel_run.py", "tools/review_gate.py", "tools/review_gate_test.py", "tools/review_audit.py", "tools/audit_records.py",
        "tools/review_shadow.py", "tools/review_landed.py", "tools/review_rulings.py", "tools/changed_tests.py")
HAND_UNDER = "tools/review/"  # (Stage 1591) the reviewer's rules, and what it is told
EVERY = 5
SELF_TEST_S = 150


def log_path():
    return os.path.join(os.path.expanduser(os.environ.get("CHEM_INBOX") or "~/Library/Caches/chem-game-v2/inbox"),
                        "auto_signed.log")


def git(*a, cwd=None):
    r = subprocess.run(["git", *a], cwd=cwd, capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else ""


def changed(cwd=None):
    main = "origin/main" if git("rev-parse", "-q", "--verify", "origin/main", cwd=cwd).strip() else "main"
    base = git("merge-base", main, "HEAD", cwd=cwd).strip()
    return sorted(set(git("diff", "--name-only", base, "HEAD", cwd=cwd).split())) if base else None


def approvals_of(branch):
    d = os.path.expanduser(os.environ.get("CHEM_APPROVALS") or "~/Library/Caches/chem-game-v2/approvals")
    got = []
    for name in os.listdir(os.path.join(d, "pending")) if os.path.isdir(os.path.join(d, "pending")) else []:
        try:
            e = json.load(open(os.path.join(d, "pending", name)))
        except (OSError, ValueError):
            continue
        if e.get("branch") == branch:
            got.append(name)
    return got


def self_tests(files, cwd=None, run=None):
    """(ok, said): each changed tool's --self-test run (SELF_TEST_S at most each). (The inbox, q850) a changed tool with
    no self-test fails the check, so (c) never passes for want of one."""
    here = [f for f in files if f.startswith("tools/") and f.endswith((".py", ".sh")) and os.path.exists(os.path.join(cwd or ROOT, f))]
    none = [f for f in here if "--self-test" not in open(os.path.join(cwd or ROOT, f)).read()]
    if none:
        return False, "changed tools without a self-test: " + ", ".join(none)
    tools = here
    if run is None:
        def run(f):
            try:
                r = subprocess.run([sys.executable, "-I", f, "--self-test"], cwd=cwd or ROOT, capture_output=True,
                                   text=True, timeout=SELF_TEST_S, stdin=subprocess.DEVNULL)
                return r.returncode
            except subprocess.TimeoutExpired:
                return "timed out"
    said = []
    for f in tools:
        rc = run(f)
        said.append((f, rc))
    bad = [f"{f} ({rc if rc != 1 else 'failed'})" for f, rc in said if rc != 0]
    if bad:
        return False, "self-tests failed: " + ", ".join(bad)
    return True, ("self-tests passed: " + ", ".join(f for f, _ in said)) if said else "no changed tool has a self-test"


def judge(entry, files, runs, incomplete=False, runs_said=False, approvals=(), tests=None, count=0):
    """(verdict, why): "signed" by rule, or "hand" (left for the inbox), and the checks said."""
    checks = []
    if entry.get("kind", "signoff") != "signoff" or incomplete or runs_said:
        return "hand", "(e) a question, or asked incomplete (INCOMPLETE / RUNS_SAID=1)"
    if files is None:
        return "hand", "(a) the branch's change could not be read"
    other = [f for f in files if not f.startswith(TOOLING)]
    if other:
        return "hand", f"(a) not tooling alone: {', '.join(other[:4])}{' ...' if len(other) > 4 else ''}"
    checks.append(f"(a) tooling alone ({len(files)} files)")
    if approvals:
        return "hand", f"(b) approvals listed by the branch: {len(approvals)}"
    checks.append("(b) no record moved, no approvals listed")
    if runs is None:
        return "hand", "(d) cites a run, and runs cannot be read here (tools/ask_runs.py)"
    bad = [w for ok, w in runs if not ok or "FAILED" in w]
    if bad:
        return "hand", "(d) " + "; ".join(bad)
    checks.append(f"(d) {len(runs)} cited runs reached the goldens and passed" if runs else "(d) no run cited")
    ok, said = tests() if tests else (True, "no self-test")
    if not ok:
        return "hand", f"(c) {said}"
    checks.append(f"(c) {said}")
    hand = [f for f in files if f in HAND or f.startswith(HAND_UNDER)]
    if hand:
        return "hand", f"touches {', '.join(hand)}: the inbox judges by hand; " + "; ".join(checks)
    if (count + 1) % EVERY == 0:
        return "hand", f"every {EVERY}th is judged by hand; " + "; ".join(checks)
    return "signed", "signed by rule (routine tooling): " + "; ".join(checks)


def signed_so_far():
    try:
        return sum(1 for l in open(log_path()) if "\tsigned\t" in l or "\tevery-5th\t" in l)
    except OSError:
        return 0


def log(entry, verdict, why):
    os.makedirs(os.path.dirname(log_path()), exist_ok=True)
    tag = "every-5th" if verdict == "hand" and why.startswith(f"every {EVERY}th") else verdict
    with open(log_path(), "a") as f:
        f.write(f"{time.strftime('%m-%d %H:%M', time.gmtime())}\t{entry.get('id')}\t{entry.get('branch')}\t{tag}\t{why}\n")


PAUSE_MOST = 180  # (Stage 1521) minutes: a pause forgotten ends by itself


def pause_path():
    return os.path.join(os.path.dirname(log_path()), "sign_pause.json")


def pause(minutes, why, now=None):
    """(Stage 1521) Nothing signed by rule for MINUTES (PAUSE_MOST at most), and WHY; what was said."""
    now = time.time() if now is None else now
    minutes = min(int(minutes), PAUSE_MOST)
    if minutes <= 0 or not why.strip():
        raise ValueError("a pause needs its minutes and why")
    os.makedirs(os.path.dirname(pause_path()), exist_ok=True)
    tmp = f"{pause_path()}.{os.getpid()}"
    with open(tmp, "w") as f:
        json.dump({"until": now + 60 * minutes, "why": why.strip()}, f)
    os.replace(tmp, pause_path())
    return paused(now)


def paused(now=None):
    """(Stage 1521) The pause that holds, in words, or "". A file that cannot be read holds: the hand is the safe side."""
    now = time.time() if now is None else now
    try:
        with open(pause_path()) as f:
            p = json.load(f)
        if now >= float(p["until"]):
            return ""
        return f"signing by rule paused until {time.strftime('%H:%M', time.gmtime(p['until']))} UTC: {p.get('why')}"
    except FileNotFoundError:
        return ""
    except (OSError, ValueError, KeyError, TypeError):
        return f"signing by rule paused: {pause_path()} cannot be read (make sign-pause OFF=1 removes it)"


def resume():
    try:
        os.unlink(pause_path())
    except FileNotFoundError:
        pass


RULES = ("tools/auto_sign.py", "tools/inbox.py", "tools/ask_runs.py")


def rules_live(blob=None, main_blob=None):
    """(Stage 1020, as alarms.live_tools: Flow's 1018 guard) whether the rules signing here are main's own, blob for blob:
    a branch's own auto_sign or inbox (changed, or broken) never signs anything by rule."""
    blob = blob or (lambda f: subprocess.run(["git", "hash-object", os.path.join(ROOT, f)], capture_output=True,
                                             text=True).stdout.strip())
    main_blob = main_blob or (lambda f: subprocess.run(["git", "rev-parse", "-q", "--verify", f"origin/main:{f}"], cwd=ROOT,
                                                       capture_output=True, text=True).stdout.strip())
    try:
        return all(blob(f) and blob(f) == main_blob(f) for f in RULES)
    except OSError:
        return False


def consider(entry, cwd=None, incomplete=False, runs_said=False):
    """(Called by inbox.py ask) ENTRY judged by rule: (verdict, why); nothing signed where AUTO_SIGN=0."""
    if os.environ.get("AUTO_SIGN", "1") == "0":
        return "hand", "AUTO_SIGN=0"
    if paused():
        log(entry, "hand", paused())
        return "hand", paused()
    if not rules_live():
        return "hand", "the signing rules here are not main's own (a branch's auto_sign.py, inbox.py or ask_runs.py)"
    files = changed(cwd)
    text = " ".join(str(entry.get(k) or "") for k in ("summary", "question")) + " " + " ".join(entry.get("evidence") or [])
    try:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import ask_runs
        runs = ask_runs.check(text, entry.get("head"))
    except ImportError:
        runs = None if re.search(r"actions/runs/\d|\b[Rr]un \d{9,}", text) else []
    verdict, why = judge(entry, files, runs, incomplete, runs_said, approvals_of(entry.get("branch")),
                         lambda: self_tests(files or [], cwd), signed_so_far())
    log(entry, verdict, why)
    return verdict, why


def self_test():
    import tempfile
    e = {"id": 1, "branch": "stage-9", "kind": "signoff"}
    ok = lambda: (True, "self-tests passed: tools/x.py")
    tool = ["tools/x.py", "docs/TDD_9.md", "CHANGELOG.md", "Makefile"]
    v, why = judge(e, tool, [], tests=ok)
    assert v == "signed" and why.startswith("signed by rule (routine tooling)") and "(c) self-tests passed" in why, why
    assert judge(e, tool + ["native/game/src/lab.cpp"], [], tests=ok)[0] == "hand"
    assert judge(e, tool + ["data/pace.json"], [], tests=ok)[0] == "hand"
    assert judge(e, tool + ["bench/verify/x.jsonl"], [], tests=ok)[0] == "hand"
    assert "(b)" in judge(e, tool, [], approvals=["a.json"], tests=ok)[1]
    assert "(c)" in judge(e, tool, [], tests=lambda: (False, "self-tests failed: tools/x.py (failed)"))[1]
    assert "(d)" in judge(e, tool, [(False, "run 1: stopped at its build failure")], tests=ok)[1]
    assert "(d)" in judge(e, tool, [(True, "run 2: reached the goldens; 1 of 3 shards FAILED")], tests=ok)[1]
    assert judge(e, tool, [(True, "run 3: reached and finished the golden comparison (3 shards passed)")], tests=ok)[0] == "signed"
    assert judge(e, tool, None, tests=ok)[0] == "hand"
    assert judge({**e, "kind": "question"}, tool, [], tests=ok)[0] == "hand"
    assert judge(e, tool, [], incomplete=True, tests=ok)[0] == "hand" and judge(e, tool, [], runs_said=True, tests=ok)[0] == "hand"
    assert "touches tools/inbox.py" in judge(e, tool + ["tools/inbox.py"], [], tests=ok)[1]
    assert "touches .github/workflows/gate.yml" in judge(e, tool + [".github/workflows/gate.yml"], [], tests=ok)[1]
    assert judge(e, tool, [], tests=ok, count=4)[1].startswith("every 5th")
    assert judge(e, tool, [], tests=ok, count=5)[0] == "signed"
    assert judge(e, None, [], tests=ok)[0] == "hand"
    # self-tests: each changed tool with one, its exit said
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "tools"))
        open(os.path.join(d, "tools", "a.py"), "w").write("# --self-test\n")
        open(os.path.join(d, "tools", "b.py"), "w").write("# none\n")
        got = self_tests(["tools/a.py", "docs/x.md", "tools/gone.py"], d, run=lambda f: 0)
        assert got == (True, "self-tests passed: tools/a.py"), got
        got = self_tests(["tools/a.py", "tools/b.py"], d, run=lambda f: 0)
        assert got == (False, "changed tools without a self-test: tools/b.py"), got
        assert "(c) changed tools without" in judge(e, ["tools/b.py"], [], tests=lambda: self_tests(["tools/b.py"], d, run=lambda f: 0))[1]
        assert not self_tests(["tools/a.py"], d, run=lambda f: "timed out")[0]
        os.environ["CHEM_INBOX"] = d
        log(e, "signed", "signed by rule")
        log(e, "hand", "every 5th is judged by hand; x")
        log(e, "hand", "(a) not tooling")
        assert signed_so_far() == 2
        assert rules_live(lambda f: "a", lambda f: "a") and not rules_live(lambda f: "a", lambda f: "b")
        assert not rules_live(lambda f: "", lambda f: "")
        os.environ["AUTO_SIGN"] = "0"
        assert consider(e, d) == ("hand", "AUTO_SIGN=0")
        os.environ.pop("AUTO_SIGN")
        # (Stage 1521) a pause: read by every session, over by itself, never longer than PAUSE_MOST, ended at once by hand
        assert paused() == "" and "1504 first" in pause(30, "1504 first", now=1000.0)
        assert paused(now=1000.0 + 29 * 60) and paused(now=1000.0 + 30 * 60) == ""
        pause(10 ** 6, "x", now=1000.0)
        assert paused(now=1000.0 + 60 * PAUSE_MOST - 1) and paused(now=1000.0 + 60 * PAUSE_MOST) == ""
        pause(30, "1504 first")
        verdict, why = consider(e, d)
        assert verdict == "hand" and "1504 first" in why and signed_so_far() == 2, (verdict, why)
        with open(pause_path(), "w") as f:
            f.write("{")
        assert "cannot be read" in paused()
        resume(), resume()
        assert paused() == ""
        for bad in ((0, "x"), (5, " ")):
            try:
                pause(*bad)
                raise SystemExit(f"a pause of {bad} was taken")
            except ValueError:
                pass
        os.environ.pop("CHEM_INBOX")
    print("auto_sign: self-test ok")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["--self-test"]:
        sys.exit(self_test())
    if a[:1] == ["pause"] and len(a) == 3 and a[1].isdigit():  # (Stage 1521)
        try:
            print(f"auto_sign: {pause(a[1], a[2])}")
        except ValueError as err:
            sys.exit(f"auto_sign: {err}")
    elif a == ["resume"]:
        resume()
        print("auto_sign: no pause: routine tooling is signed by rule")
    elif a == ["paused"]:
        print(f"auto_sign: {paused() or 'no pause: routine tooling is signed by rule'}")
    else:
        print(__doc__)
        sys.exit(2)
