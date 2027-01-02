#!/usr/bin/env python3
"""The review gate (Stage 1591, docs/TDD_1591_REVIEW_GATE.md; the user, 2026-12-26: cheaper models only behind "reviews by
stronger models as a strictly enforced gate/requirement, either Opus or Fable").

  review_gate.py run [--again]     # make review: HEAD reviewed by a run of its own, its record kept (0 pass, 1 block, 2 none made)
                                   # --after-pass WHY: a third read after two passes in a row (Stage 1767)
  review_gate.py long              # make review-long: the open branches past 8 reviews or 24 h since their first (Stage 1767)
  review_gate.py again PLACE[,PLACE] FILE:LINE COMMIT WHY  # make review-again: a refused place asked of the inbox once more (Stage 1703)
  review_gate.py check [BRANCH]    # whether BRANCH's (this one's) sign-off would be refused for its review, and why
  review_gate.py show [SHA] [--final]  # a review's findings (HEAD's); --final: the read of its final version
  review_gate.py finals            # make review-finals: per stage, what the read of the final version found that the rounds had passed (Stage 1734)
  review_gate.py --self-test

(Stage 1786; the user, 2026-12-31) No stage needs one before it lands now: what a stage changes of main's tests is listed (changed_tests.py,
tools/review/places.json) and ruled on by the Judge, each place, before it lands.
Who needs a review: tools/review/required.json, the user's file. Who reviews what: tools/review/routing.json. What the reviewer
is told: tools/review/prompt_vN.md, the highest N. A review goes on from the branch's last one where it may
(Stage 1619, docs/TDD_1619_GOING_ON.md). All three are read from origin/main, never from the branch reviewed.

A route named in routing.json's `rounds` (science) is read each round by the route it names there (full), and by its own model once, on the
final version, which the rounds have passed: a record of its own, reviews/final/<sha>.json, that the two locks ask for too (Stage 1734,
docs/TDD_1734_FABLE_READS_THE_FINAL_VERSION.md; the user, 2026-12-29: "Fable: C.").

A place that judges less than before is no blocker but a question to the inbox, asked once (Stage 1696, tools/review_rulings.py).

Two locks ask lock(): tools/inbox.py refuses to sign (decide), tools/train.py refuses to land. What cannot be read, or is not
known, is refused.
"""
import fnmatch
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.environ.get("CHEM_REVIEW_REPO") or ROOT  # (Stage 1621: main's tool on a branch's worktree; a test's: another repository)
PROJECTS = os.path.expanduser("~/.claude/projects")  # (the same)
MAIN = "origin/main"
DIR = "tools/review"
REQUIRED = f"{DIR}/required.json"
VERDICTS, SEVERITIES = ("pass", "block"), ("blocker", "major", "minor")
CHAIN_MOST = 5            # re-reviews on one whole review; then a whole one again
INLINE_MOST = 300_000     # letters of diff given in the message; a longer one is a file beside the tree
RUN_MOST_S = 45 * 60
DELTA_MOST = 300          # (Stage 1619) lines a re-review reads, records aside; past it the stage is reviewed whole
WHOLE_FILES = ("native/tests/known_wrongs.json", f"{DIR}/*", "tools/review_gate*.py")  # a change to one: the same
# (Stage 1619) a line that judges, or holds a limit: by its words; in a test, by a number too
JUDGING = re.compile(r"\b(CHECK|REQUIRE|FAIL|WARN|SKIP)\w*\s*\(|\bassert|should_fail|may_fail|\bskip|Approx|(?i:limit|budget|toleran|epsilon)"
                     r"|_(MOST|LEAST|MAX|MIN)\b|\bk(Most|Least|Max|Min)")
TESTS = ("native/tests/*", "engines/godot/tests/*", "tools/*_test.py")
PAPERS = ("docs/*", "CHANGELOG.md")  # (Stage 1734) what may change after the read of the final version
OVERRIDE_LEAST = 20       # letters of an override's reason
FIELDS = {"format": int, "sha": str, "branch": str, "base": str, "since": str, "verdict": str, "findings": list, "prompt": str,
          "prompt_sha256": str, "route": str, "model": str, "effort": str, "session": str, "usage": dict, "cost_usd": (int, float),
          "duration_s": (int, float), "at": (int, float), "digest": str}
SCHEMA = {"type": "object", "additionalProperties": False, "required": ["verdict", "summary", "findings", "judged"], "properties": {
    "judged": {"type": "array", "items": {"type": "object", "additionalProperties": False, "required": ["n", "judges", "why"], "properties": {
        "n": {"type": "integer"}, "judges": {"type": "string", "enum": ["stricter", "same", "less", "cannot_tell"]}, "why": {"type": "string"},
        "cover_lost": {"type": "boolean"}}}},
    "verdict": {"type": "string", "enum": list(VERDICTS)}, "summary": {"type": "string"},
    "findings": {"type": "array", "items": {
        "type": "object", "additionalProperties": False, "required": ["severity", "category", "file", "line", "text"], "properties": {
            "severity": {"type": "string", "enum": list(SEVERITIES)}, "category": {"type": "string"}, "file": {"type": "string"},
            "line": {"type": "integer"}, "text": {"type": "string"}}}}}}


class Unknown(Exception):
    """What a lock needs cannot be read: refused."""


def git(*a, ok=(0,)):
    r = subprocess.run(["git", *a], cwd=REPO, capture_output=True, text=True, errors="replace")
    if r.returncode not in ok:
        raise Unknown(f"git {' '.join(a[:3])}: {(r.stderr or r.stdout).strip()[:160]}")
    return r.stdout.strip()


def full(rev):
    return git("rev-parse", "-q", "--verify", f"{rev}^{{commit}}")


def under(a, b):
    r = subprocess.run(["git", "merge-base", "--is-ancestor", a, b], cwd=REPO, capture_output=True)
    if r.returncode not in (0, 1):
        raise Unknown(f"{a[:9]} or {b[:9]} is not in the repository")
    return r.returncode == 0


# ---- the rules, main's own

def live():
    """Whether main has the gate: its required.json. (This stage's own land, and any branch, cannot turn it on or off.)"""
    return bool(git("ls-tree", "--name-only", MAIN, "--", REQUIRED))


def live_since(file=REQUIRED):
    """When FILE (required.json; places.json, Stage 1786) came to main: a sign-off asked before is not held to it."""
    got = git("log", "--first-parent", "-m", "--diff-filter=A", "--format=%ct", MAIN, "--", file).split()
    if not got:
        raise Unknown(f"when {file} came to main")
    return float(got[0])


def rules(name, rev=None):
    text = git("show", f"{rev or MAIN}:{DIR}/{name}")
    try:
        return json.loads(text)
    except ValueError as e:
        raise Unknown(f"{DIR}/{name} on main: {e}")


def prompts(rev=None):
    """{version: (its text's sha256, its text)} of the reviewer's instructions at REV (main)."""
    rev = rev or MAIN
    out = {}
    for path in git("ls-tree", "--name-only", rev, "--", f"{DIR}/").splitlines():
        if m := re.fullmatch(r".*/prompt_v(\d+)\.md", path):
            text = git("show", f"{rev}:{path}")
            out[f"v{m[1]}"] = (hashlib.sha256(text.encode()).hexdigest(), text)
    return out


def route_of(files, routing):
    """The route FILES need: the strongest any of them asks for; a file no rule names, the default."""
    order = routing["order"]
    need = 0
    for f in files:
        got = next((r["route"] for r in routing["rules"] if any(fnmatch.fnmatchcase(f, p) for p in r["paths"])), routing["default"])
        need = max(need, order.index(got))
    return order[need]


def by_round(name, routing):
    """(Stage 1734) The route that reads each round of a change whose files need the route NAME."""
    return routing.get("rounds", {}).get(name, name)


# ---- who wrote it

def model_named(text):
    """claude-sonnet-5-5 of "Claude Sonnet 5.5 <...>"; "" where it names none."""
    m = re.search(r"\bclaude[ -]([a-z]+)[ -](\d+(?:[.-]\d+)*)", text or "", re.I)
    return f"claude-{m[1].lower()}-{m[2].replace('.', '-')}" if m else ""


def commits_models(tip):
    """{model: commits} by the Co-Authored-By lines of TIP's own commits (not on main); "" for a commit that names none.
    Merges, and the sign-off's own empty commits, are nobody's work."""
    out = {}
    for row in git("log", "--no-merges", "--format=%x1e%s%x1f%(trailers:key=Co-Authored-By,valueonly,separator=%x2c)",
                   f"{MAIN}..{tip}").split("\x1e"):
        if not row.strip():
            continue
        subject, _, who = row.strip("\n").partition("\x1f")
        if re.match(r"Stage \d+[a-z]?: signed off by ", subject):
            continue
        for name in {model_named(w) for w in who.split(",")} - ({""} if model_named(who) else set()):
            out[name] = out.get(name, 0) + 1
    return out


def transcript(session):
    if not re.fullmatch(r"[0-9a-f-]{36}", session or ""):
        return None
    got = glob.glob(os.path.join(glob.escape(PROJECTS), "*", f"{session}.jsonl"))
    return got[0] if got else None


def session_models(session, since=0.0):
    """{model: answers} the session's record says it was answered by from SINCE on: what ran, not what it says it is."""
    path, out = transcript(session), {}
    if not path:
        return out
    floor = time.strftime("%Y-%m-%dT%H:%M:%S", time.gmtime(since))
    with open(path, "rb") as f:
        for line in f:
            if b'"model":"claude-' not in line or b'"assistant"' not in line:
                continue
            try:
                row = json.loads(line)
            except ValueError:
                continue
            m = (row.get("message") or {}).get("model") if row.get("type") == "assistant" else None
            if m and m.startswith("claude-") and str(row.get("timestamp") or "9") >= floor:
                out[m] = out.get(m, 0) + 1
    return out


def session_name(session, inbox_root):
    """The session's name by the inbox's own list (sessions.tsv)."""
    try:
        for line in open(os.path.join(inbox_root, "sessions.tsv"), encoding="utf-8"):
            name, _, sid = line.rstrip("\n").partition("\t")
            if sid.strip() == session:
                return name
    except OSError:
        pass
    return ""


def author(tip, inbox_root, env=None):
    """Kept in the request as it is asked: the asking session, its name, and the models that answered it since the stage's
    first commit (two hours before it: the work the commit holds)."""
    env = os.environ if env is None else env
    session = env.get("CLAUDE_CODE_SESSION_ID", "")
    times = git("log", "--no-merges", "--format=%at", f"{MAIN}..{tip}").split()
    since = min(map(float, times)) - 7200 if times else 0.0
    return {"session": session, "name": session_name(session, inbox_root), "models": session_models(session, since)}


def required(entry, tip, req=None):
    """Why the stage of request ENTRY at TIP needs a review; "" where it does not. Not known: it does."""
    req = req or rules("required.json")
    if req.get("before_landing") is False:  # (Stage 1786; the user, 2026-12-31: no session's stage, whichever model wrote it)
        return ""
    trusted = tuple(req["trusted_models"])
    who = entry.get("author") or {}
    if who.get("name") in req["sessions"]:
        return f"{who['name']}'s stages are reviewed"
    if not who.get("models"):
        return "the models of the session that asked are not known" + (
            "" if entry.get("author") else ": asked with a branch's tools from before Stage 1591: merge main and ask again")
    seen = {**{m: "the session that asked" for m in who["models"]}, **{m: "a commit" for m in commits_models(tip)}}
    for m, by in sorted(seen.items()):
        if not m.startswith(trusted):
            return f"{by} is {m}'s" if m else "a commit names no model (Co-Authored-By)"
    return ""


# ---- a review's record

def folder():
    import inbox
    return os.path.join(inbox.root(), "reviews")


def digest(rec):
    return hashlib.sha256(json.dumps({k: v for k, v in rec.items() if k != "digest"}, sort_keys=True).encode()).hexdigest()


def kept_at(sha, final=False):
    return os.path.join(folder(), *(["final"] if final else []), f"{sha}.json")


def load(sha, final=False):
    """SHA's record, whole; None where there is none. One not whole: Unknown. FINAL: that of the read of the final version."""
    path = kept_at(sha, final)
    if not os.path.exists(path):
        return None
    try:
        rec = json.load(open(path, encoding="utf-8"))
    except (OSError, ValueError) as e:
        raise Unknown(f"the review of {sha[:9]} is corrupted ({type(e).__name__})")
    if not isinstance(rec, dict) or any(not isinstance(rec.get(k), t) or isinstance(rec.get(k), bool) for k, t in FIELDS.items()):
        raise Unknown(f"the review of {sha[:9]} is corrupted (a field missing)")
    if rec["digest"] != digest(rec):
        raise Unknown(f"the review of {sha[:9]} is corrupted (changed since it was made)")
    if rec["sha"] != sha:
        raise Unknown(f"the review kept for {sha[:9]} is of {rec['sha'][:9]}")
    if rec["verdict"] not in VERDICTS or any(not isinstance(f, dict) or f.get("severity") not in SEVERITIES for f in rec["findings"]):
        raise Unknown(f"the review of {sha[:9]} is corrupted (its verdict or a finding)")
    return rec


def save(rec):
    rec["digest"] = digest(rec)
    path = kept_at(rec["sha"], rec.get("final", False))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.exists(path):  # (kept: a second review of one commit is seen)
        os.replace(path, f"{path[:-5]}.{int(time.time())}.old")
    with open(path + ".tmp", "w", encoding="utf-8") as f:
        json.dump(rec, f, indent=1, sort_keys=True)
    os.chmod(path + ".tmp", 0o444)  # (Stage 1675) read, never written: its author's answers go in reviews/answers/
    os.replace(path + ".tmp", path)
    return path


def blockers(rec):
    return [f for f in rec["findings"] if f["severity"] == "blocker"]


def merged(since, sha):
    """(tree, files in conflict): the reviewed commit SINCE with what SHA has of main merged in, what SHA's own changes since are
    read against. (Stage 1619) A conflict stands in that tree with both sides between git's marks, so its resolution is read as
    a change of the branch's. (None, []) where git makes no such tree (a whole review then)."""
    base = git("merge-base", MAIN, sha)
    if under(base, since):
        return git("rev-parse", f"{since}^{{tree}}"), []
    r = subprocess.run(["git", "merge-tree", "--write-tree", "--name-only", "--no-messages", since, base], cwd=REPO, capture_output=True, text=True)
    said = r.stdout.splitlines()  # (a merge driver may speak before the tree's own line)
    at = next((i for i, line in enumerate(said) if re.fullmatch(r"[0-9a-f]{40,64}", line)), None)
    if r.returncode not in (0, 1) or at is None:
        return None, []
    return said[at], [f for f in said[at + 1:] if f] if r.returncode else []


def own_tree(since, sha):
    return merged(since, sha)[0]


def read_of(frm, sha, routing):
    """The files changed from FRM to SHA that a reviewer reads: not the records a tool writes."""
    return [f for f in git("diff", "--name-only", "--no-renames", frm, sha).splitlines()
            if f and not any(fnmatch.fnmatchcase(f, p) for p in routing["not_read"])]


def lines_of(frm, sha, routing):
    """How many lines a review of FRM to SHA reads, added and taken out."""
    read = read_of(frm, sha, routing)
    rows = [line.split("\t") for line in git("diff", "--numstat", "--no-renames", frm, sha, "--", *read).splitlines()] if read else []
    return sum(int(a) + int(b) for a, b, _ in rows if a != "-")


def whole_for(since, sha, routing):
    """(Stage 1619) Why SHA may not go on from the review of SINCE, by the change's size and files; "" where it may."""
    frm = own_tree(since, sha)
    if frm is None:
        return f"main does not merge into {since[:9]}"
    files = changed(since, sha)
    if not files:
        return "nothing of the branch's own is new"
    if own := next((f for f in files if any(fnmatch.fnmatchcase(f, p) for p in WHOLE_FILES)), None):
        return f"{own} changed"
    n = lines_of(frm, sha, routing)
    return f"{n} lines changed since, over {DELTA_MOST}" if n > DELTA_MOST else ""


def judges(file, line):
    """Whether LINE of FILE judges: a check, a limit; in a test, any number too."""
    return bool(JUDGING.search(line) or (any(fnmatch.fnmatchcase(file, p) for p in TESTS) and re.search(r"\d", line.split("//")[0])))


def judging(frm, sha, routing, spans=None):
    """(Stage 1619) The places from FRM to SHA where a line that judges was changed or taken out, or a skip put in: what the
    reviewer must call stricter, the same or less strict, one by one. [{n, file, line, was, now}]; SPANS, a list: each one's lines in FRM, what they
    were, what stands there now, whole"""
    import review_rulings
    out, file, hunk = [], "", None

    def close():
        if not hunk:
            return
        if any(judges(file, line) for line in hunk["was"]) or any(re.search(r"should_fail|may_fail|skip|SKIP", line) for line in hunk["now"]):
            short = lambda lines: [line[:400] for line in lines[:40]]
            out.append({"n": len(out) + 1, "file": file, "line": hunk["line"], "was": short(hunk["was"]), "now": short(hunk["now"]),
                        "hunk": review_rulings.key(file, hunk["was"], hunk["now"])})
            if spans is not None:
                spans.append((range(hunk["from"], hunk["from"] + len(hunk["was"])), hunk["was"], hunk["now"]))
    read = [f for f in read_of(frm, sha, routing) if not f.endswith(".md")]
    for line in git("diff", "-U0", "--no-renames", frm, sha, "--", *read).splitlines() if read else []:
        if line.startswith("diff --git "):
            close()
            hunk, file = None, line.rsplit(" b/", 1)[-1]
        elif m := re.match(r"@@ -(\d+)(?:,\d+)? \+(\d+)", line):
            close()
            hunk = {"line": int(m[2]), "from": int(m[1]), "was": [], "now": []}
        elif hunk is not None and line[:1] in "+-":
            hunk["was" if line[0] == "-" else "now"].append(line[1:].strip())
    close()
    return out


def hunks(frm, sha, routing):
    """(Stage 1696) The same places whole, each with its text's own key: [{file, line, was, now, hunk}]."""
    spans = []
    return [{"file": i["file"], "line": i["line"], "was": was, "now": now, "hunk": i["hunk"]}
            for i, (_, was, now) in zip(judging(frm, sha, routing, spans), spans)]


def places_at(branch, sha, routing=None):
    """(Stage 1696) What of BRANCH's ruled places stands at SHA: review_rulings.standing."""
    import review_rulings
    try:
        places = [p for p in review_rulings.load(branch) if not p.get("listed")]  # (Stage 1788: those are not_ruled's, by their own keys)
    except ValueError as e:
        raise Unknown(str(e))
    lines = lambda at, f: [line.strip() for line in git("show", f"{at}:{f}", ok=(0, 128)).splitlines()]

    def then_of(p):
        """(Stage 1748) P's file at the commit its ruling was asked at, which the request keeps; [] where that is not known."""
        import inbox
        try:
            return lines(inbox.load(p["request"])["head"], p["file"])
        except (OSError, ValueError, KeyError, TypeError):
            return []
    return review_rulings.standing(places, hunks(git("merge-base", MAIN, sha), sha, routing or rules("routing.json")), lambda f: lines(sha, f), judges, then_of) if places else []


def mend_at(sha, commit, at):
    """(Stage 1703) The line AT ("file:line") of the commit SHA, where COMMIT, of this branch and not main's, is the one that wrote it."""
    commit, (file, _, line) = full(commit), at.rpartition(":")
    if not file or not line.isdigit():
        raise Unknown(f"MEND is a file and a line of it, as native/tests/a.cpp:12, not {at!r}")
    if under(commit, full(MAIN)) or not under(commit, sha):
        raise Unknown(f"the commit {commit[:9]} is not one of this branch's own")
    wrote, *rows = git("blame", "--porcelain", "-L", f"{line},{line}", sha, "--", file).split("\n")
    if wrote.split()[0] != commit:
        raise Unknown(f"{at} was written by {wrote.split()[0][:9]}, not by {commit[:9]}")
    return {"commit": commit, "file": file, "line": int(line), "text": rows[-1].strip(), "at": int(git("show", "-s", "--format=%ct", commit))}


def ask_again(numbers, at, commit, why):
    """(Stage 1703; the Judge, 2026-12-28) The refused places NUMBERS of this branch asked of the inbox once more, for the mend at AT. They wait
    for its ruling as any other: only it, by the user's words, allows them."""
    import inbox
    import review_rulings
    sha, branch = full("HEAD"), git("symbolic-ref", "--short", "-q", "HEAD", ok=(0, 1))
    if len(why.strip()) < review_rulings.WHY_LEAST:
        raise Unknown(f"WHY says how the mend answers the refusal ({review_rulings.WHY_LEAST} letters or more)")
    now, kept = changed_tests_of(sha), review_rulings.load(branch)
    stand = {p["n"] for p, holds in places_at(branch, sha) if holds} | {q["n"] for p in now if (q := had_of(p, now, kept))}
    if gone := [n for n in numbers if n not in stand]:
        raise Unknown(f"place {', '.join(map(str, gone))} of {branch or 'no branch'} does not stand at {sha[:9]}: its text changed, and make review asks of it itself")
    try:
        n = review_rulings.again(branch, numbers, {**mend_at(sha, commit, at), "why": why.strip()}, lambda put: inbox.ask(
            f"RULING asked again: {branch}, {len(put)} refused, the mend made elsewhere since.\n" + "\n".join(map(review_rulings.told, put)),
            question=RULE_EACH, kind="judge", cwd=REPO))
    except ValueError as e:
        raise Unknown(str(e))
    print(f"review: asked of the inbox once more: request {n}; no landing before its ruling")
    return 0


RULE_EACH = "For each place: make inbox-rule ID=<this> PLACE=n RULING=allowed WORDS='the user's words, as recorded', or RULING=refused WHY='...', or, for a test only moved or reworded, " \
            "RULING=no_less WHY='what it checked before, what it checks now, why nothing is lost'; or, where it judges more strictly now, RULING=stricter WHY= (the same three); or, " \
            "where it is looser and that is plainly reasonable, RULING=reasonable WHY='the old, the new, what no longer fails, why that is plain'"


def ask_ruling(branch, new):
    """(Stage 1696) The places NEW put as pending, and asked of the inbox once: the request's id, or None where nothing is new."""
    import inbox
    import review_rulings
    return review_rulings.pend(branch, new, lambda put: inbox.ask(
        f"RULING asked: {branch}, {len(put)} place{'' if len(put) == 1 else 's'} that judge{'s' if len(put) == 1 else ''} less strictly than before. "
        "Allowed by the user's own recorded word alone (or no_less, where it only moved or was reworded; or reasonable, where that is plain); the stage does not land before each is ruled on.\n" + "\n".join(map(review_rulings.told, put)),
        question=RULE_EACH, kind="judge", cwd=REPO))


def settle(branch, sha, before, routing):
    """(Stage 1696) Before a review: a ruled place whose text changed is asked of again, and the places an older review blocked as
    judging less become places to rule on. What stands (places_at), and BEFORE without the findings that are places now."""
    import review_rulings
    if not branch:
        return [], before
    new = [{**p, "why": review_rulings.CHANGED} for p, holds in places_at(branch, sha, routing) if not holds]
    if before and before["branch"] == branch and "pending" not in before:
        old = [f for f in before["findings"] if by_the_gate(f)]
        placed = []
        for h in hunks(git("merge-base", MAIN, before["sha"]), before["sha"], routing) if old else []:
            f = next((f for f in old if f["file"] == h["file"] and h["line"] <= f["line"] <= h["line"] + len(h["now"])), None)
            if f:
                placed.append(f)
                new.append({**h, "basis": "main", "why": f["text"].split(LESS)[-1].strip()})
        before = {**before, "findings": [f for f in before["findings"] if f not in placed]}
    if new and (n := ask_ruling(branch, new)):
        print(f"review: {len(new)} places wait for the inbox's ruling: request {n}", flush=True)
        again = [{**p, "why": "it was blocked as judging less, and its text has changed since"} for p, holds in places_at(branch, sha, routing) if not holds]
        ask_ruling(branch, again)
    return places_at(branch, sha, routing), before


LESS = "What stands here judges less strictly than before, which the user's own recorded word alone allows, cited in the ask."


def by_the_gate(finding):
    """Whether FINDING is one the gate itself wrote before Stage 1696 for a place that judges less."""
    return finding["category"] == "judges less" and finding["text"].startswith(LESS)


def added_in(base, frm, file):
    """The line numbers of FILE in FRM that BASE does not have."""
    return {n for m in re.finditer(r"(?m)^@@ -\S+ \+(\d+)(?:,(\d+))? @@", git("diff", "-U0", "--no-renames", base, frm, "--", file))
            for n in range(int(m[1]), int(m[1]) + int(m[2] or 1))}


def to_judge(since, base, frm, sha, branch, routing):
    """(Stage 1668; the user, 2026-12-27) The places a review of SHA must answer for. What judges is compared with MAIN: going on from
    the review of SINCE, a place taken out whose every line the stage itself had added, none of them ever on main, is "own", and may
    go where the reviewer says no real cover is lost. Taken out, not changed: with a line of code in its place, or a line like one of
    its own but for the numbers put anywhere in the file, it is a limit or a check made another, and blocks as any (a limit is never
    widened after its numbers, a stage's own neither). A file with such a place is then also held to main's own lines, whole: a
    limit of main's made stricter, reviewed, and then taken out is main's limit taken out."""
    spans = []
    items = judging(frm, sha, routing, spans)
    if not since or any(stands_on(sha, branch)):  # (another stage's lines, not on main yet, are not this one's to drop)
        return items
    new = {f: added_in(base, frm, f) for f in {i["file"] for i in items}}
    shape = lambda line: re.sub(r"[\d.]+", "#", line.split("//")[0]).strip()
    put = {f: {shape(line[1:]) for line in git("diff", "-U0", "--no-renames", frm, sha, "--", f).splitlines() if line[:1] == "+" and line[:3] != "+++"} for f in new}
    code = lambda lines: [line for line in lines if line and not line.startswith(("//", "#"))]
    own = [i for i, (span, was, now) in zip(items, spans) if was and set(span) <= new[i["file"]] and not code(now)
           and not any(re.search(r"\w", shape(line)) and shape(line) in put[i["file"]] for line in was)]
    files = {i["file"] for i in own}
    against = [{**i, "against": "main"} for i in judging(base, sha, routing) if i["file"] in files] if own else []
    rest = [i for i in items if i not in own]
    return [{**i, "n": n + 1} for n, i in enumerate(rest + against + [{**i, "own": True} for i in own])]


def changed(since, sha):
    """The files a review of SHA covers: the branch's own; since the reviewed commit SINCE, where it is a re-review."""
    frm = own_tree(since, sha) if since else git("merge-base", MAIN, sha)
    if frm is None:
        raise Unknown(f"{since[:9]} and main no longer merge: a whole review")
    return [f for f in git("diff", "--name-only", "--no-renames", frm, sha).splitlines() if f]


def sound(rec, routing, texts, depth=0, final=False):
    """Why the record REC, whatever its verdict, is no review by the rules; "" where it is one. FINAL: no read of a final version."""
    if texts.get(rec["prompt"], ("",))[0] != rec["prompt_sha256"]:
        return f"its reviewer was told {rec['prompt']}, not as main has it"
    order, routes = routing["order"], routing["routes"]
    on = rec.get("on") or ""
    if on:  # (Stage 1641) read for what it adds to another stage: that one's own review is a pass, or this one judged half a change
        if rec["since"] or not under(on, rec["sha"]):
            return f"it stands on {on[:9]}, not under it"
        if depth >= CHAIN_MOST:
            return f"more than {CHAIN_MOST} reviews one on another"
        below = load(on)
        if below is None or below["branch"] == rec["branch"]:
            return f"the other stage's review it stands on ({on[:9]}) is " + ("gone" if below is None else "its own")
        # (once that commit is on main its stage has been through this lock itself, and its reviews find nothing left to have read)
        if not under(on, MAIN) and (why := not_passed(below, routing, texts, depth + 1)):
            return f"it stands on {below['branch']} at {on[:9]}, and there: {why}"
    from_ = rec["since"] or on
    need = route_of(changed(from_, rec["sha"]), routing)
    if not final:
        need = by_round(need, routing)
    elif rec["route"] not in routing.get("rounds", {}):
        return f"it took the route {rec['route']}, which reads no final version"
    if rec["route"] not in order or order.index(rec["route"]) < order.index(need):
        return f"it took the route {rec['route']}, its files need {need}"
    if rec["model"] != routes[rec["route"]]["model"]:
        return f"its model is {rec['model']}, the route's {routes[rec['route']]['model']}"
    path = transcript(rec["session"])
    text = open(path, encoding="utf-8", errors="replace").read() if path else ""
    if rec["sha"] not in text or session_models(rec["session"]).get(rec["model"], 0) < 1:
        return f"no run of {rec['model']} on this commit is found for it (session {rec['session'][:8] or 'none'})"
    if shown_too := not_fresh(text):
        return f"its reviewer was not fresh: it was shown {shown_too}"
    if rec["prompt"] not in ("v1", "v2") and "judged" not in rec:  # (Stage 1621: made by a branch's older tool, told of main's rules)
        frm = own_tree(from_, rec["sha"]) if from_ else git("merge-base", MAIN, rec["sha"])
        if n := len(judging(frm, rec["sha"], routing)):
            return f"its reviewer was not asked about {n} changed places that judge (a tool from before Stage 1621): merge main, then make review"
    if rec["since"]:
        if depth >= CHAIN_MOST:
            return f"more than {CHAIN_MOST} re-reviews on one whole review"
        if not under(rec["since"], rec["sha"]):
            return f"it goes on from {rec['since'][:9]}, not under it"
        if rec["prompt"] != "v1" and (why := whole_for(rec["since"], rec["sha"], routing)):  # (v1's: from before Stage 1619)
            return f"it goes on from {rec['since'][:9]}, but {why}: a whole review"
        before = final_at(rec["since"], routing) if final else load(rec["since"])
        return (f"the review it goes on from ({rec['since'][:9]}) is gone" if before is None else
                sound(before, routing, texts, depth + 1, final))
    return ""


def stands_on(sha, branch):
    """(Stage 1641) (the newest commit of another stage, not on main, that SHA holds and that has passed its own review, or ""; the
    stages it holds whose last review here has not passed, [(branch, sha, why)])."""
    if not branch:
        return "", []
    routing, texts, passed, waits = rules("routing.json"), prompts(), "", {}
    for c in git("rev-list", "--topo-order", sha, "--not", MAIN).split():
        if not os.path.exists(os.path.join(folder(), f"{c}.json")):
            continue
        rec = load(c)
        if rec["branch"] == branch or not rec["branch"] or rec["branch"] in waits:
            continue
        why = not_passed(rec, routing, texts)
        if not why:
            passed = c  # (what is under it was judged with it)
            break
        waits[rec["branch"]] = (rec["branch"], c, why)
    return passed, list(waits.values())


def not_passed(rec, routing, texts, depth=0):
    """Why the review REC is no pass that counts; "" where it is."""
    if rec["verdict"] != "pass" or blockers(rec):
        return "its review blocks it"
    return sound(rec, routing, texts, depth)


def moved_by(sha, tip):
    """Why TIP is another change than the reviewed SHA ("": main merged, generated files made again, the sign-off's commit)."""
    if sha == tip:
        return ""
    if not under(sha, tip):
        return f"{sha[:9]} is not under {tip[:9]}"
    import follow
    try:
        return follow.follow(sha, tip, MAIN, REPO)[0]
    except (OSError, RuntimeError, subprocess.CalledProcessError) as e:
        raise Unknown(f"what {tip[:9]} adds to {sha[:9]}: {e}")


def reviewed(tip):
    """(TIP's review or None, why it does not pass, "" where it does): the newest commit of the branch with a record, where
    all that follows it changes nothing that was judged."""
    kept = {os.path.basename(p)[:-5] for p in glob.glob(os.path.join(glob.escape(folder()), "*.json"))}
    line = [tip] + git("rev-list", "--first-parent", f"{MAIN}..{tip}").split()
    sha = next((c for c in line if c in kept), None)
    if sha is None:
        return None, "it has no review: make review"
    rec = load(sha)
    why = moved_by(sha, tip)
    if why:
        return rec, f"its review is stale, of {sha[:9]} ({why}): make review, which reads what is new alone"
    why = sound(rec, rules("routing.json"), prompts())
    if why:
        return rec, f"its review does not count: {why}"
    if rec["verdict"] != "pass" or blockers(rec):
        n = len(blockers(rec))
        return rec, f"its review blocks it ({n} blocker{'' if n == 1 else 's'}): make review-show"
    return rec, ""


# ---- (Stage 1734) the read of the final version

def final_since():
    """When `rounds` came to main's routing.json: until then the route's own model read every round."""
    got = git("log", "--first-parent", "-m", "--format=%ct", '-S"rounds"', MAIN, "--", f"{DIR}/routing.json").split()
    if not got:
        raise Unknown("when the read of the final version came to main")
    return float(got[-1])


def final_at(sha, routing):
    """The read of SHA as a final version: its own record, or a round's from before final_since(), by the same model."""
    if rec := load(sha, final=True):
        return rec
    rec = load(sha)
    return rec if rec and rec["route"] in routing.get("rounds", {}) and rec["at"] < final_since() else None


def final_of(tip, routing):
    """The newest read of a final version on TIP's own line: its record, or None."""
    for c in [tip] + git("rev-list", "--first-parent", f"{MAIN}..{tip}").split():
        if rec := final_at(c, routing):
            return rec
    return None


def stood_on(rec):
    """The other stage's commit, not on main yet, that the first review of REC's chain was read on; "" where none."""
    for _ in range(CHAIN_MOST + 1):
        if not rec or not rec["since"]:
            break
        rec = load(rec["since"])
    on = (rec or {}).get("on") or ""
    return on if on and not under(on, MAIN) else ""


def final_route(tip, on, routing):
    """The route whose own model reads TIP's final version, by all the stage changes; "" where its rounds are enough."""
    name = route_of(changed(on, tip), routing)
    return name if name in routing.get("rounds", {}) else ""


def final_lacks(tip, depth=0):
    """Why TIP, which its rounds have passed, may not land for want of the read of its final version; "" where it may."""
    routing = rules("routing.json")
    on = stood_on(reviewed(tip)[0])
    name = final_route(tip, on, routing)
    if not name:
        return ""
    if on:
        if depth >= CHAIN_MOST:
            return f"more than {CHAIN_MOST} stages one on another"
        if why := final_lacks(on, depth + 1):
            return f"it stands on {load(on)['branch']} at {on[:9]}, and there: {why}"
    model, rec = routing["routes"][name]["model"], final_of(tip, routing)
    if rec is None:
        return f"{model} has not read its final version: make review"
    new = [f for f in changed(rec["sha"], tip) if not any(fnmatch.fnmatchcase(f, p) for p in PAPERS)]
    if new and moved_by(rec["sha"], tip):
        return f"{model} read {rec['sha'][:9]}, not its final version ({', '.join(new[:3])} changed since): make review"
    if why := sound(rec, routing, prompts(), final=True):
        return f"the read of its final version does not count: {why}"
    if rec["verdict"] != "pass" or blockers(rec):
        return f"{model} blocks its final version ({len(blockers(rec))} blockers): make review-show FINAL=1"
    return ""


def finals():
    """make review-finals: every read of a final version, and what it found on a commit that the rounds had passed."""
    rows = {}
    for p in glob.glob(os.path.join(glob.escape(folder()), "final", "*.json")):
        rec = load(os.path.basename(p)[:-5], final=True)
        rows.setdefault(rec["branch"], []).append(rec)
    with_one = 0
    for branch, recs in sorted(rows.items(), key=lambda r: min(x["at"] for x in r[1])):
        with_one += any(blockers(r) for r in recs)
        for rec in sorted(recs, key=lambda r: r["at"]):
            n = {s: sum(f["severity"] == s for f in rec["findings"]) for s in SEVERITIES}
            print(f"{branch} {rec['sha'][:9]} {rec['verdict']}: {n['blocker']} blockers, {n['major']} major, {n['minor']} minor; ${rec['cost_usd']:.2f}"
                  + (f"; the mend of {rec['since'][:9]}" if rec["since"] else ""))
            said = {(a.get("file"), a.get("line"), a.get("text")): a for a in answers(rec)}
            for f in blockers(rec):
                a = said.get((f["file"], f["line"], f["text"]), {})
                print(f"  - {f['file']}:{f['line']}: {f['text'][:200]}\n    its author: {a.get('answer') or 'not answered'}{': ' + a['how'][:200] if a.get('how') else ''}")
    print(f"{len(rows)} stages read at their final version; in {with_one} of them it blocked what the rounds had passed")
    return 0


# ---- (Stage 1767; audit 2026-12-30, decisions 1 and 2, the Judge's order, request 2043) a pass ends the rounds

PASSES_MOST = 2          # passes in a row; a read more is bought with a reason alone
LONG_REVIEWS, LONG_H, LONG_LAST_H = 8, 24.0, 48.0  # an open branch past either of the first two is put to the Judge; one not reviewed for the third is parked


def same_stage(a, b):
    """Whether the branches A and B are one stage's: the same name, or the same number in it."""
    n = [re.search(r"\d+", x or "") for x in (a, b)]
    return bool(a) and (a == b or bool(n[0] and n[1] and n[0][0] == n[1][0]))


def reads_of(branch, tip):
    """The stage's own reviews under TIP, rounds and reads of a final version, the newest first; one that cannot be read is none."""
    out = []
    for p in glob.glob(os.path.join(glob.escape(folder()), "*.json")) + glob.glob(os.path.join(glob.escape(folder()), "final", "*.json")):
        if not re.fullmatch(r"[0-9a-f]{40}\.json", os.path.basename(p)):
            continue
        try:
            rec = load(os.path.basename(p)[:-5], final=os.path.basename(os.path.dirname(p)) == "final")
            if rec and same_stage(rec["branch"], branch) and under(rec["sha"], tip):
                out.append(rec)
        except Unknown:
            continue
    return sorted(out, key=lambda r: r["at"], reverse=True)


def passed(rec):
    return rec["verdict"] == "pass" and not blockers(rec)


def papers_alone(since, sha, routing):
    """Whether what SHA adds to the reviewed SINCE takes the lightest route: documents, records, a puzzle's words. Not told: no."""
    try:
        files = changed(since, sha)
        return bool(files) and route_of(files, routing) == routing["order"][0]
    except Unknown:
        return False


def passes(branch, tip, routing, texts, final=False):
    """The stage's passes in a row back from TIP, the newest first. A block ends them; a read of the lightest route, one of documents
    alone, and one that does not count (another model, another's instructions) are left out. Told as soon as there are PASSES_MOST;
    FINAL: the reads of a final version alone, the first of them."""
    out, all_ = [], reads_of(branch, tip)
    for i, rec in enumerate(all_):
        if len(out) >= (1 if final else PASSES_MOST):
            break
        if rec["route"] == routing["order"][0] or (final and passed(rec) and not rec.get("final")):
            continue
        older = next((r for r in all_[i + 1:] if r["sha"] != rec["sha"]), None)
        if older and not rec.get("final") and papers_alone(older["sha"], rec["sha"], routing):
            continue
        if not passed(rec):
            break
        try:
            if not sound(rec, routing, texts, final=bool(rec.get("final"))):
                out.append(rec)
        except Unknown:
            continue
    return out


def enough(sha, branch, routing, texts, final=False):
    """Why no more reviews of SHA are bought: its stage has passed PASSES_MOST times in a row, or (FINAL) its final version was read and
    passed; "" where one may be. It refuses a run and no landing: the locks ask what they asked."""
    got = passes(branch, sha, routing, texts, final)
    if final:
        if not got:
            return ""
        said = f"its final version was read and passed at {got[0]['sha'][:9]}: make ask"
    elif len(got) < PASSES_MOST or papers_alone(got[0]["sha"], sha, routing):
        return ""
    else:
        said = f"passed twice ({got[1]['sha'][:9]}, {got[0]['sha'][:9]}): make ask"
    at = got[0]["sha"]
    if at != sha:
        said += (f" on {at[:9]}. What was committed after it has been read by nobody and cannot land with it: ask from a branch at the commit that "
                 f"passed (git switch -c {branch or 'stage-N'}-b {at[:9]}) and leave the rest to a stage of its own")
    return (f"{said}. Its majors not mended are answered 'left', and make ask names them. (WHY='...', {OVERRIDE_LEAST} letters at least, buys one read "
            "more: a block's mend needs none, the Judge's word or a merge by hand does; the audit counts them)")


def next_step(rec, branch, routing, texts):
    """What a pass asks of the author, said once under it."""
    majors = sum(f["severity"] == "major" for f in rec["findings"])
    if not majors:
        return "passed: make ask"
    where = answers_path(rec["sha"], rec.get("final"))
    if rec.get("final") or len(passes(branch, rec["sha"], routing, texts)) >= PASSES_MOST:
        return f"passed, and no more reviews: answer its majors 'left', with why, in {where}, and make ask on this commit"
    return ("passed: in ONE commit mend each major that a player can meet, that loses data or that weakens a test; the others may be 'left' with why "
            f"({where}); then the gate and make review once more")


def left_majors(branch, tip):
    """[{file, line, text, how, sha}]: the majors that the stage's passes found and its author left. The last read's, not answered, are
    left too: nothing was mended after it."""
    out, seen, all_ = [], set(), [r for r in reads_of(branch, tip) if passed(r)]
    last = {next((r["sha"] for r in all_ if bool(r.get("final")) == f), "") for f in (False, True)}
    for rec in all_:
        said = {(a.get("file"), a.get("line"), a.get("text")): a for a in answers(rec)}
        for f in rec["findings"]:
            k = (f["file"], f["line"], f["text"])
            a = said.get(k, {})
            if f["severity"] != "major" or k in seen or not (a.get("answer") == "left" or (not a.get("answer") and rec["sha"] in last)):
                continue
            seen.add(k)
            out.append({"file": f["file"], "line": f["line"], "text": f["text"], "how": a.get("how") or "not answered", "sha": rec["sha"]})
    return out


def keep_left(entry):
    """make ask: those of the request ENTRY, for it to name; each kept once in inbox/left_majors.tsv (branch, file, line, text, why, sha)."""
    import inbox
    if (entry.get("kind") or "signoff") != "signoff" or not live():
        return []
    rows, path = left_majors(entry.get("branch") or "", full(entry.get("head") or "")), os.path.join(inbox.root(), "left_majors.tsv")
    plain = lambda x: re.sub(r"\s+", " ", str(x)).strip()
    kept = {tuple(line.split("\t")[:4]) for line in open(path, encoding="utf-8").read().splitlines()} if os.path.exists(path) else set()
    with open(path, "a", encoding="utf-8") as f:
        for r in rows:
            row = [plain(x) for x in (entry["branch"], r["file"], r["line"], r["text"], r["how"], r["sha"])]
            if tuple(row[:4]) not in kept:
                f.write("\t".join(row) + "\n")
    return rows


def long_ones(now=None):
    """make review-long: each open branch (on origin, its stage not landed, read within LONG_LAST_H) past LONG_REVIEWS reviews or
    LONG_H hours since its first."""
    now, by = now or time.time(), {}
    landed = set(re.findall(r"^Merge Stage (\d+)\b", git("log", "--first-parent", "--since=14.days", "--format=%s", MAIN), re.M))
    try:
        lines = open(os.path.join(folder(), "runs.jsonl"), encoding="utf-8").read().splitlines()
    except OSError:
        lines = []
    for r in map(json.loads, lines):
        by.setdefault(r.get("branch") or "", []).append(r)
    out = []
    for branch, runs in by.items():
        tip = git("rev-parse", "-q", "--verify", f"refs/remotes/origin/{branch}", ok=(0, 1)) if branch else ""
        reviews = [r for r in runs if r.get("verdict")]
        n = re.search(r"\d+", branch)
        if not tip or not reviews or (n and n[0] in landed) or under(tip, MAIN) or now - max(r["at"] for r in reviews) > LONG_LAST_H * 3600:
            continue
        hours = (now - min(r["at"] for r in reviews)) / 3600
        if len(reviews) > LONG_REVIEWS or hours > LONG_H:
            blocked = sum(r["verdict"] == "block" for r in reviews)
            out.append((len(reviews), f"{branch}: {len(reviews)} reviews ({blocked} blocked), ${sum(r.get('cost_usd') or 0 for r in runs):.2f}, {hours:.0f} h since the first"))
    return [said for _, said in sorted(out, reverse=True)]


def unruled(branch, tip):
    """(Stage 1696) The places that judge less and that the inbox has not allowed, of BRANCH at TIP and of the stages it was reviewed
    on: why it may not land; "" where none."""
    import review_rulings
    names, kept = {branch} - {""}, {os.path.basename(p)[:-5] for p in glob.glob(os.path.join(glob.escape(folder()), "*.json"))}
    sha = next((c for c in [tip, *git("rev-list", "--first-parent", f"{MAIN}..{tip}").split()] if c in kept), "")
    for _ in range(3 * CHAIN_MOST):
        rec = load(sha) if sha else None
        if rec is None:
            break
        names.add(rec["branch"])
        sha = rec["since"] or rec.get("on") or ""
    return "; ".join(filter(None, (review_rulings.in_the_way(places_at(b, tip)) for b in sorted(names - {""}))))


def places_rules():
    """(Stage 1786) Main's places.json; None before it came there: nothing is listed then."""
    return rules("places.json") if git("ls-tree", "--name-only", MAIN, "--", f"{DIR}/places.json") else None


def patterns_gone(tip):
    """(Stage 1788) The patterns of main's places.json that TIP's has no more, in words; "" where none."""
    had = places_rules()
    if had is None or not git("diff", "--name-only", git("merge-base", MAIN, tip), tip, "--", f"{DIR}/places.json"):
        return ""
    try:
        has = json.loads(git("show", f"{tip}:{DIR}/places.json"))
    except (Unknown, ValueError):
        return "every pattern"
    return ", ".join(p for k, ps in had.items() if isinstance(ps, list) for p in ps if p not in (has.get(k) or []))


def changed_tests_of(tip):
    """(Stage 1786) What the stage at TIP changes of what main tests: [{file, line, was, now, hunk, basis, why}], by a program alone.
    (Stage 1924) Less what main itself has changed so since the two parted, letter for letter: TIP may carry a landed stage's commits without its
    merge (1873 was asked of five lines that had landed with 1867 six minutes before)."""
    base = git("merge-base", MAIN, tip).strip()
    now = changes_between(base, tip)
    if not now or base == git("rev-parse", MAIN).strip():
        return now
    landed = {p["hunk"] for p in changes_between(base, MAIN)}
    return [p for p in now if p["hunk"] not in landed]


def changes_between(base, tip):
    """What the lines from BASE to TIP change of what main tests."""
    import changed_tests
    import review_rulings
    listed = places_rules()
    if listed is None:
        return []
    diff = git("diff", "-U0", "--full-index", "--no-renames", "--no-color", "--no-ext-diff", base, tip)
    out, seen, short = [], {}, lambda lines: lines[:changed_tests.SHOWN] + ([f"(and {len(lines) - changed_tests.SHOWN} more lines)"] if len(lines) > changed_tests.SHOWN else [])

    def tests_from(file):  # (Stage 1871) where the build's own list turns to the tests; the whole of it where that cannot be told
        try:
            return next((n for n, line in enumerate(git("show", f"{tip}:{file}").splitlines(), 1) if re.match(r"if\s*\(\s*CHEM_BUILD_TESTS\b", line)), 0)
        except Unknown:
            return 0

    def text_of(file):  # (Stage 1973) the file as the stage has it; "" where it cannot be read
        try:
            return git("show", f"{tip}:{file}")
        except Unknown:
            return ""
    for p in changed_tests.places(diff, listed, lambda file, line: bool(JUDGING.search(line)), tests_from, text_of):
        text = review_rulings.key(p["file"], p["was"], p["now"])  # (of the whole text, however much is kept)
        # (Stage 1788) one ruling is of one place: the case git says it stands in, and which of several alike there, are in its key
        at = (p["file"], p.pop("in"), text)
        seen[at] = seen.get(at, 0) + 1
        key = review_rulings.key(p["file"], [at[1], str(seen[at]), *p["was"]], p["now"])
        out.append({**p, "text": text, **({"was": short(p["was"]), "now": short(p["now"])} if p.get("record") else {}), "hunk": key, "basis": "main", "listed": True})
    return out


def had_of(p, now, places):
    """(Stage 1788) What of PLACES, a branch's rulings, is of the place P, one of NOW; None where none is. One ruled on before its case was in its key
    counts where its text stands once."""
    old = lambda q: q["hunk"] == p["text"] and "text" not in q and sum(x["text"] == p["text"] for x in now) == 1
    return next((q for q in places if q["hunk"] == p["hunk"]), None) or next((q for q in places if old(q)), None)


def lost(places, tip):
    """(Stage 1871) The PLACES ruled to lose nothing since a check taken out stands elsewhere in its file, where at TIP one of those stands no more."""
    import review_rulings
    out = []
    for p in places:
        if p.get("leans") and p["ruling"] in ("no_less", "stricter"):
            try:
                there = {review_rulings.code(line) for line in git("show", f"{tip}:{p['file']}").splitlines()}
            except Unknown:
                there = set()
            if [line for line in p["leans"] if line not in there]:
                out.append(p)
    return out


def not_ruled(branch, tip, asking=False):
    """(Stage 1786) Why the stage of BRANCH at TIP may not land for what it changes of main's tests; "" where the Judge has ruled on each place
    as it stands. ASKING: only what a ruling could not mend."""
    import review_rulings
    now = changed_tests_of(tip)
    if not now:
        return ""
    try:
        places = review_rulings.load(branch)
    except ValueError as e:
        raise Unknown(str(e))
    said, gone = {"new": [], "pending": [], "refused": []}, {p["n"] for p in lost(places, tip)}
    for p in now:
        q = had_of(p, now, places)
        ruling = q["ruling"] if q and q["n"] not in gone else "new"
        if ruling in said:
            said[ruling].append(f"{p['file']}:{p['line']}")
    some = lambda at: ", ".join(at[:4]) + (f" and {len(at) - 4} more" if len(at) > 4 else "")
    out = [f"{len(said['refused'])} changed places of its tests are refused by the Judge ({some(said['refused'])}): put back what judged"] if said["refused"] else []
    if said["pending"] and not asking:
        out.append(f"{len(said['pending'])} changed places of its tests wait for the Judge's ruling ({some(said['pending'])})")
    if said["new"] and not asking:
        out.append(f"{len(said['new'])} changed places of its tests are not asked of the Judge ({some(said['new'])}): make ask again")
    return "; ".join(out)


def ask_changed(branch, tip, carried=None):
    """(Stage 1786) At the ask: every changed place of main's tests not asked of yet, put to the Judge in one request: its id, or None.
    (Stage 1924) One ruled on already, letter for letter, on another branch takes that ruling: a line of each put into CARRIED, a list."""
    import inbox
    import review_rulings
    if not live():
        return None
    if why := inbox.unnumbered(git("symbolic-ref", "--short", "-q", "HEAD", ok=(0, 1)), "judge"):  # (Stage 1915: before a place is kept as pending)
        raise Unknown(why)
    now = changed_tests_of(tip)
    places = review_rulings.load(branch) if now else []
    if gone := {p["n"] for p in lost(places, tip)}:
        places = review_rulings.lapse(branch, gone)
    new = [p for p in now if not had_of(p, now, places)]

    def there_of(file):
        try:
            return {review_rulings.code(line) for line in git("show", f"{tip}:{file}").splitlines()}
        except Unknown:
            return set()

    def holds(request):
        """Whether TIP holds the commit that REQUEST asked of."""
        try:
            return under(full(inbox.load(request)["head"]), full(tip))
        except (Unknown, OSError, ValueError, KeyError, TypeError):
            return False  # (what cannot be told is asked of again)
    if ruled := review_rulings.ruled_before(branch, new, there_of, holds):
        said, had = review_rulings.carry(branch, ruled), {p["hunk"] for p in ruled}
        new = [p for p in new if p["hunk"] not in had]
        if carried is not None:
            carried += said
    return review_rulings.pend(branch, new, lambda put: inbox.ask(
        f"RULING asked: {branch} changes {len(put)} place{'' if len(put) == 1 else 's'} of what main tests, listed by a program that does not say which way. "
        "It does not land before each is ruled on.\n" + "\n".join(map(review_rulings.told, put)), question=RULE_EACH, kind="judge", cwd=REPO)) if new else None


def lock(entry, tip=None, signing="", asking=False):
    """Why the stage of sign-off request ENTRY may not be signed (SIGNING: by whom, "inbox" or "user") or landed at TIP (its
    asked head); "" where it may. The user's own signature stands over a review; an override of the inbox's says why."""
    try:
        if (entry.get("kind") or "signoff") != "signoff" or not live():
            return ""
        tip = full(tip or entry.get("head") or "")
        by_user = (signing or (entry.get("by") if entry.get("status") == "signed" else "")) == "user"
        base = git("merge-base", MAIN, tip)
        if git("diff", "--name-only", base, tip, "--", REQUIRED) and not by_user:
            return f"it changes {REQUIRED}, the user's file: the user alone signs it (make inbox-user)"
        if by_user or float(entry.get("at") or time.time()) < live_since():
            return ""
        branch = entry.get("branch") or git("symbolic-ref", "--short", "-q", "HEAD", ok=(0, 1))
        if gone := patterns_gone(tip):
            return f"it takes {gone} out of {DIR}/places.json, which says what is listed before a landing: the user alone signs that"
        if places_rules() and float(entry.get("at") or time.time()) >= live_since(f"{DIR}/places.json"):
            if why := not_ruled(branch, tip, asking):  # (Stage 1786: before any override too)
                return why
        if why := "" if asking and places_rules() else unruled(branch, tip):  # (before any override: Stage 1696)
            return why
        needs = required(entry, tip)
        if not needs:
            return ""
        over = entry.get("review_override") or {}
        if len(str(over.get("why") or "").strip()) >= OVERRIDE_LEAST and over.get("head") and not moved_by(full(over["head"]), tip):
            return ""
        _, why = reviewed(tip)
        why = why or final_lacks(tip)
        return f"{why} ({needs})" if why else ""
    except Unknown as e:
        return f"the review gate cannot tell: {e}"
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as e:
        return f"the review gate cannot tell: {type(e).__name__}: {e}"


def brief(entry):
    """The review in a line, for the request: "" where none is needed and none was made."""
    try:
        if (entry.get("kind") or "signoff") != "signoff" or not live():
            return ""
        tip = full(entry.get("head") or "")
        needs = required(entry, tip)
        rec, why = reviewed(tip)
        if rec is None:
            return f"none, and it needs one ({needs})" if needs else ""
        n = {s: sum(f["severity"] == s for f in rec["findings"]) for s in SEVERITIES}
        last, lacks = final_of(tip, rules("routing.json")), "" if why else final_lacks(tip)
        why = why or lacks
        return (f"{'counts' if not why else why}; {rec['verdict']} by {rec['model']} ({rec['route']}, prompt {rec['prompt']}"
                + (f", on from {rec['since'][:9]}" if rec["since"] else "") + f"): {n['blocker']} blockers, {n['major']} major, "
                f"{n['minor']} minor; {rec['duration_s'] / 60:.0f} min, ${rec['cost_usd']:.2f}; {folder()}/{rec['sha']}.json"
                + (f"; its final version read by {last['model']} at {last['sha'][:9]}: {last['verdict']}, {len(blockers(last))} blockers, {len(last['findings'])} findings" if last else ""))
    except (Unknown, OSError, ValueError, KeyError, TypeError) as e:
        return f"cannot be read: {e}"


# ---- the review itself

def answers(rec):
    try:
        got = json.load(open(answers_path(rec["sha"], rec.get("final")), encoding="utf-8"))
        return [a for a in got if isinstance(a, dict)]
    except (OSError, ValueError, TypeError):
        return []


def said_of(before):
    """The author's answers to the review BEFORE, for the one that goes on from it."""
    try:
        got = json.load(open(answers_path(before["sha"], before.get("final")), encoding="utf-8"))
        return ("\nThe author's answers (their word: hold each to the code):\n"
                + json.dumps([{k: a.get(k) for k in ("file", "line", "answer", "how")} for a in got], indent=1, ensure_ascii=False))
    except (OSError, ValueError, AttributeError, TypeError):
        return ""


ANSWERS = ("mended", "refuted", "left")  # (Stage 1639) left: a major alone, with why


def answers_path(sha, final=False):
    return os.path.join(folder(), "answers", f"{'final-' if final else ''}{sha}.json")


def unanswered(before):
    """(Stage 1639) The blockers and majors of the review BEFORE that its author has not answered in reviews/answers/<sha>.json, each
    "file:line: why"; the file is made with every one of them, or given those it lacks, so that there is only the answer to write."""
    asked = [f for f in before["findings"] if f["severity"] in ("blocker", "major")]
    if not asked:
        return []
    path, key = answers_path(before["sha"], before.get("final")), lambda f: (f.get("file"), f.get("line"), f.get("text"))
    try:
        kept = json.load(open(path, encoding="utf-8")) if os.path.exists(path) else []
        given = {key(a): a for a in kept}
    except (OSError, ValueError, AttributeError, TypeError) as e:
        return [f"{path} cannot be read ({type(e).__name__}): mend it, or take it away and it is made anew"]
    if lacking := [f for f in asked if key(f) not in given]:
        kept += [{**{k: f[k] for k in ("severity", "file", "line", "text")}, "answer": "", "how": ""} for f in lacking]
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path + ".tmp", "w", encoding="utf-8") as f:
            json.dump(kept, f, indent=1, ensure_ascii=False)
        os.replace(path + ".tmp", path)
    out = []
    for f in asked:
        a, at = given.get(key(f), {}), f"{f['severity']} {f['file']}:{f['line']}"
        if a.get("answer") not in ANSWERS:
            out.append(f"{at}: not answered")
        elif a["answer"] == "left" and f["severity"] == "blocker":
            out.append(f"{at}: a blocker is mended or refuted, not left")
        elif len(str(a.get("how") or "").strip()) < OVERRIDE_LEAST:
            out.append(f"{at}: {a['answer']}, and not how or why")
    return out


def not_ready(sha, before, without_gate=""):
    """(Stage 1639; the first audit's decision, the inbox's order, request 1778) Why a review of SHA would be spent too early: no gate
    has passed on it (as make ask looks for one), or the last review's findings are not answered. [] where it would not."""
    out = []
    if len(without_gate.strip()) < OVERRIDE_LEAST:
        import ask_gate
        got = ask_gate.look(sha, root=REPO)
        if not got["ok"]:
            out.append(f"{got['said']}. A red test is found by the gate for nothing. (WITHOUT_GATE='why', {OVERRIDE_LEAST} letters at least, "
                       "where the gate cannot pass before the review; the audit reads it)")
        # (Stage 1726) the passes' record, another's or owed: a review was bought to say it, twice in 18 h
        out += [f"{s}. Told here for nothing" for s in (ask_gate.budget_alone(sha, REPO), ask_gate.budget_owed(sha, REPO)) if s]
        import fail_first  # (Stage 1697)
        fail_first.ROOT = REPO
        out += fail_first.lacks(sha)
    for rec in before if isinstance(before, tuple) else (before,):  # (Stage 1734: the rounds' last, and the final version's)
        if rec and (open_ := unanswered(rec)):
            out.append(f"the review of {rec['sha'][:9]} has findings not answered: write each one's \"answer\" ({', '.join(ANSWERS)}) and \"how\" in "
                       f"{answers_path(rec['sha'], rec.get('final'))}:\n    " + "\n    ".join(open_))
    return out


def message(sha, branch, base, since, frm, before, routing, tree, on="", items=()):
    """What the reviewer is given: the change, its papers, and, going on from a review, that one's findings."""
    files = [f for f in git("diff", "--name-only", "--no-renames", frm, sha).splitlines() if f]
    read = read_of(frm, sha, routing)

    def given(diff, name):
        if len(diff) <= INLINE_MOST:
            return diff
        with open(os.path.join(tree, name), "w", encoding="utf-8") as f:
            f.write(diff)
        return f"(the diff is long: read {name} in this directory, {len(diff.splitlines())} lines, whole)"
    diff = given(git("diff", "--no-renames", frm, sha, "--", *read) if read else "", "REVIEW_DIFF.patch")
    out = [f"The commit under review: {sha} (branch {branch}), on main's {base}. This directory is that commit.",
           "Files changed:\n" + git("diff", "--stat=160", "--no-renames", frm, sha)]
    if set(files) - set(read):
        out.append(f"{len(files) - len(read)} of them are records a tool writes: in the list above, not in the diff.")
    papers = [f for f in files if re.match(r"docs/TDD_\d+", f)]
    if papers:
        out.append("The stage's own account of itself: " + ", ".join(papers) + ". Hold it to the code; do not take its word.")
    if on:
        out.append(f"This stage stands on another, {load(on)['branch']} at {on[:9]}, not landed yet, which has passed its own review. The diff below is "
                   "what this stage adds to it, main's own changes left out. Judge that, and whether it holds with what it stands on.")
    if since:
        out.append(f"This goes on from a review of {since}. The diff below is what changed since then, main's own changes left out. "
                   "Its findings were:\n" + json.dumps([f for f in before["findings"]], indent=1, ensure_ascii=False)
                   + said_of(before)
                   + "\nSay for each blocker whether it is mended (one that is not is a blocker again), and review what is new.")
        if fought := merged(since, sha)[1]:
            out.append("Main's changes and the branch's met in: " + ", ".join(fought) + ". In the diff below the lines taken out there show both "
                       "sides, between <<<<<<< and >>>>>>>; what stands instead is how the branch settled it. Check that neither side's "
                       "change is lost.")
        full_base, touched = git("merge-base", MAIN, sha), read_of(base, sha, routing)
        theirs = git("diff", "--no-renames", git("merge-base", since, full_base), full_base, "--", *touched) if touched else ""
        if theirs:
            out.append("What main changed since then in the files this stage touches. It is reviewed and landed: read it for what the "
                       "stage's own code now gets wrong.\n<main>\n" + given(theirs, "REVIEW_MAIN.patch") + "\n</main>")
    items = [{k: v for k, v in i.items() if k != "hunk"} for i in items]
    if items:
        out.append(f"{len(items)} places changed a line that judges, or a limit. In `judged`, say of each by its n whether what stands now "
                   "judges stricter, the same or less than before, or that you cannot tell:\n" + json.dumps(items, indent=1, ensure_ascii=False))
        if any(i.get("own") for i in items):
            out.append("Those marked \"own\" were added by this stage itself since main, were never on main, and are now taken out: there say also in `cover_lost` "
                       "whether real cover is lost. Those marked \"against\": \"main\" are the same files held to main: there `was` is main's.")
    import fail_first  # (Stage 1697)
    fail_first.ROOT = REPO
    if facts := fail_first.told(sha):
        out.append(facts)
    out.append("The diff:\n<diff>\n" + diff + "\n</diff>")
    return "\n\n".join(out)


def weighed(said, items):
    """(Stages 1619 and 1620; the inbox, 2026-12-27) Those of ITEMS that judge less than before, whatever the reason: that is the user's
    word alone. (Stage 1696) They are no blockers of SAID's, which every later review would repeat, but places the inbox rules on
    once: {n: why}. (Stage 1668) Not the stage's own taken out, where no cover is lost; not one ruled on. The second: those
    nobody could tell, or not answered for."""
    by = {}
    for j in said.get("judged") or []:
        by[j["n"]] = j if by.get(j["n"], j)["judges"] == j["judges"] and by.get(j["n"], j).get("cover_lost") == j.get("cover_lost") else {**j, "judges": "cannot_tell"}  # (said twice, two ways)
    items = [i for i in items if not i.get("ruled")]
    less = {i["n"]: by[i["n"]]["why"] for i in items if i["n"] in by and by[i["n"]]["judges"] == "less"
            and not (i.get("own") and by[i["n"]].get("cover_lost") is False)}
    return less, [i for i in items if i["n"] not in by or by[i["n"]]["judges"] == "cannot_tell"]


def as_findings(said, items):
    """SAID with a blocker for each place that judges less, for one who asks no ruling: the shadow's reading of a stage landed already."""
    less, _ = weighed(said, items)
    found = [{"severity": "blocker", "category": "judges less", "file": i["file"], "line": i["line"], "text": f"{LESS} {less[i['n']]}"} for i in items if i["n"] in less]
    return {**said, "findings": found + said["findings"], "verdict": "block" if found else said["verdict"]}


def command(route, system):
    return ["claude", "-p", "--model", route["model"], "--effort", route["effort"], "--output-format", "json",
            "--json-schema", json.dumps(SCHEMA), "--tools", "Read,Grep,Glob", "--allowedTools", "Read,Grep,Glob",
            "--strict-mcp-config", "--setting-sources", "", "--settings", json.dumps({"autoMemoryEnabled": False}), "--max-budget-usd", str(route["most_usd"]), "--system-prompt", system]


def clean_env(env=None):
    """The reviewer's environment: nothing of the session that starts it (its id, its effort, its messages' socket), and not
    the sessions' shared memory, which the first trial was shown."""
    return {**{k: v for k, v in (os.environ if env is None else env).items() if not k.startswith(("CLAUDE", "GIT_"))},
            "CLAUDE_CODE_DISABLE_AUTO_MEMORY": "1"}


def not_fresh(text):
    """What a run's record TEXT says it was shown beside its message: a memory, a CLAUDE.md; "" where nothing."""
    kinds = {k for part in re.findall(r'"type":"instructions","files":\[(.{0,4000})', text) for k in re.findall(r'"type":"(\w+)"', part)}
    return ", ".join(sorted(kinds))


def spent(sha, branch, since, route_name, route, prompt, got, took, **more):
    """Every run's cost, a line in reviews/runs.jsonl, those that gave no review too: what the scorecard adds up."""
    said = got.get("structured_output") or {}
    with open(os.path.join(folder(), "runs.jsonl"), "a", encoding="utf-8") as f:
        f.write(json.dumps({"at": time.time(), "sha": sha, "branch": branch, "since": since, "route": route_name, "model": route["model"],
                            "effort": route["effort"], "prompt": prompt, "session": got.get("session_id"), "cost_usd": got.get("total_cost_usd"),
                            "usage": {k: v for k, v in (got.get("usage") or {}).items() if isinstance(v, int)}, "duration_s": round(took, 1),
                            "ended": got.get("subtype"), "verdict": said.get("verdict"),
                            "findings": {s: sum(x["severity"] == s for x in said.get("findings", [])) for s in SEVERITIES}, **more}) + "\n")


def record_of(got, sha, branch, base, since, prompt, route_name, route, took):
    """The record of the run's own answer GOT (its --output-format json); Unknown where it is no review."""
    said = got.get("structured_output")
    if got.get("is_error") or not isinstance(said, dict):
        raise Unknown(f"the run gave no review ({got.get('subtype') or got.get('result') or 'no answer'})"[:300])
    if route["model"] not in (got.get("modelUsage") or {}):
        raise Unknown(f"the run was answered by {sorted(got.get('modelUsage') or {})}, not {route['model']}")
    verdict = "block" if any(f["severity"] == "blocker" for f in said["findings"]) else said["verdict"]
    return {"format": 1, "sha": sha, "branch": branch, "base": base, "since": since, "verdict": verdict, "summary": said["summary"],
            "findings": said["findings"], "judged": said.get("judged") or [], "prompt": prompt[0], "prompt_sha256": prompt[1], "route": route_name, "model": route["model"],
            "effort": route["effort"], "session": got.get("session_id") or "", "usage": got.get("usage") or {},
            "cost_usd": got.get("total_cost_usd") or 0, "duration_s": round(took, 1), "at": time.time()}


def once(sha, branch, since, before, routing, texts, version, whole, without_gate="", on="", final="", after_pass=""):
    """One run of a reviewer on SHA, going on from SINCE where given (else WHOLE says why not): (its record, the judging places
    it could not tell of). FINAL: the route whose model reads the final version."""
    base = git("merge-base", MAIN, sha)
    frm = own_tree(since or on, sha) if since or on else base
    files, lines = changed(since or on, sha), lines_of(frm, sha, routing)
    name = final or by_round(route_of(files, routing), routing)
    route = routing["routes"][name]
    os.makedirs(folder(), exist_ok=True)
    tree = os.path.join(folder(), f"tree-{sha[:9]}-{os.getpid()}")
    print(f"review: {'the final version, ' if final else ''}{sha[:9]}, {len(files)} files, {lines} lines, {f'since {since[:9]}' if since else f'whole ({whole})'}{f', on {on[:9]}' if on else ''}: {name}, "
          f"{route['model']} ({route['effort']}), prompt {version}, ${route['most_usd']} at most", flush=True)
    t0 = time.time()
    try:
        git("worktree", "add", "-q", "--detach", tree, sha)
        items = to_judge(since, base, frm, sha, branch, routing)
        import review_rulings
        against_main = hunks(base, sha, routing) if items else []
        whole_of = {h["hunk"]: h for h in [*against_main, *(hunks(frm, sha, routing) if items else [])]}
        at = {i["n"]: review_rulings.place(whole_of[i["hunk"]], against_main, judges) for i in items}
        ruled = {p["hunk"]: p for p, holds in places_at(branch, sha, routing) if holds}
        items = [{**i, **({"ruled": f"{ruled[at[i['n']]['hunk']]['ruling']}, the inbox's to say"} if at[i["n"]]["hunk"] in ruled else {})} for i in items]
        less = {}
        text = message(sha, branch, base, since, frm, before, routing, tree, on, items)
        r = subprocess.run(command(route, texts[version][1]), cwd=tree, input=text, capture_output=True, text=True, env=clean_env(),
                           timeout=RUN_MOST_S)
        try:
            got = json.loads(r.stdout)
            said, unsure = got.get("structured_output"), []
            if items and isinstance(said, dict):
                less, unsure = weighed(said, items)
                if not since:  # (read whole already: said, for whoever signs)
                    got["structured_output"]["findings"] += [{"severity": "major", "category": "judges less?", "file": i["file"], "line": i["line"],
                                                              "text": "The reviewer could not tell whether this judges less than before."} for i in unsure]
            spent(sha, branch, since, name, route, version, got, time.time() - t0, files=len(files), lines=lines,
                  whole="" if since else whole, judging=len(items), unsure=len(unsure), pending=len(less), author=os.environ.get("CLAUDE_CODE_SESSION_ID", ""),
                  **({"without_gate": without_gate} if without_gate else {}), **({"after_pass": after_pass} if after_pass else {}), **({"on": on} if on else {}), **({"final": True} if final else {}))
        except ValueError:
            raise Unknown(f"the run ended {r.returncode} with no answer: {(r.stderr or r.stdout).strip()[-300:]}")
        rec = record_of(got, sha, branch, base, since, (version, texts[version][0]), name, route, time.time() - t0)
        rec["pending"] = [{**at[n], "why": why} for n, why in less.items()]
        return {**rec, **({"on": on} if on else {}), **({"final": True} if final else {})}, unsure
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", tree], cwd=REPO, capture_output=True)
        shutil.rmtree(tree, ignore_errors=True)


def by_main(again, without_gate="", after_pass=""):
    """(Stage 1621) make review by main's own tool, where this branch has another: its exit code; None where this one is main's.
    The instructions come from main, and a branch from before a rule would be told of it and not hold it."""
    mine, theirs = (git("rev-parse", "-q", "--verify", f"{rev}:tools/review_gate.py", ok=(0, 1)) for rev in ("HEAD", MAIN))
    if os.environ.get("CHEM_REVIEW_REPO") or mine == theirs or not theirs or not live():
        return None
    with tempfile.TemporaryDirectory() as d:
        pack = os.path.join(d, "tools.tar")
        git("archive", "-o", pack, MAIN, "tools")
        subprocess.run(["tar", "-xf", pack, "-C", d], check=True)
        print("review: by main's own tool, this branch's is another", flush=True)
        return subprocess.run([sys.executable, "-I", os.path.join(d, "tools", "review_gate.py"), "run", *(["--again"] if again else []),
                               *(["--without-gate", without_gate] if without_gate else []),
                               *(["--after-pass", after_pass] if after_pass else [])],
                              cwd=REPO, env={**os.environ, "CHEM_REVIEW_REPO": REPO, **on_github()}).returncode


def on_github():
    """The repository's name on GitHub, for a tool unpacked where there is no repository to ask (its gate is looked for there)."""
    import ci
    try:
        return {"GITHUB_REPOSITORY": os.environ.get("GITHUB_REPOSITORY") or ci.repo()}
    except (ci.Offline, RuntimeError, OSError, ValueError):
        return {}


def run(again=False, without_gate="", after_pass=""):
    import review_rulings
    if git("status", "--porcelain", "--untracked-files=no"):
        print("review: the tree has changes not committed: a review is of a commit")
        return 2
    git("fetch", "-q", "origin", "main", ok=(0, 1, 128))
    if (rc := by_main(again, without_gate, after_pass)) is not None:
        return rc
    sha, branch = full("HEAD"), git("symbolic-ref", "--short", "-q", "HEAD", ok=(0, 1))
    rev = MAIN if live() else "HEAD"  # (before the gate itself is on main: this branch's own rules)
    routing, texts = rules("routing.json", rev), prompts(rev)
    version = max(texts, key=lambda v: int(v[1:]))
    before, since, whole = None, "", "asked for" if again else "the first"
    try:
        before, why = reviewed(sha)
    except Unknown as e:
        why = whole = str(e)
    try:
        stands, before = settle(branch, sha, before, routing)
    except Unknown as e:
        print(f"review: none made: {e}")
        return 2
    if refused := [p for p, holds in stands if holds and p["ruling"] == "refused"]:
        print("review: not yet, nothing spent:\n- " + "\n- ".join(f"{p['file']}:{p['line']} judges less, refused by the inbox: {p['ruled_why']}: put back what judged, {review_rulings.ELSEWHERE.format(p['n'])}" for p in refused))
        return 2
    if before and not why and not again and (lacks := final_lacks(sha)):
        return run_final(sha, branch, before, lacks, routing, texts, version, without_gate, after_pass)
    if before and not why and not again:
        print(f"review: {sha[:9]} is reviewed: {before['verdict']}" + "".join(
            f"\n- {p['file']}:{p['line']} waits for the inbox's ruling (request {p.get('request')})" for p, holds in stands if holds and p["ruling"] == "pending"))
        return shown(before)
    if before and before["branch"] and branch and before["branch"] != branch:  # (Stage 1641) another stage's, which this one began on
        before, whole = None, "asked for" if again else "the first"
    if before and before["sha"] == sha and not again and before["verdict"] == "block":
        print("review: this very commit is blocked: mend it first (or AGAIN=1)")
        return shown(before)
    if before and before["sha"] != sha:
        try:
            whole = sound(before, routing, texts, 1) or whole_for(before["sha"], sha, routing)
            since = "" if whole else before["sha"]
        except Unknown as e:
            whole = str(e)
    if not changed("", sha):
        print("review: the branch changes nothing")
        return 2
    on, waits = ("", []) if since else stands_on(sha, branch)
    if waits and not again:
        print("review: not yet, nothing spent: it holds another stage's work, whose review has not passed:\n- " + "\n- ".join(
            f"{b} at {c[:9]}: {why}" for b, c, why in waits) + "\nWait for that one's pass and merge the commit that has it: this one is then read "
            "for what it adds alone. (AGAIN=1: read now, that stage's work with it)")
        return 2
    if on and own_tree(on, sha) is None:
        on = ""
    if on and not changed(on, sha):
        print(f"review: the branch adds nothing to {on[:9]}")
        return 2
    if (over := enough(sha, branch, routing, texts)) and len(after_pass.strip()) < OVERRIDE_LEAST:
        print(f"review: none bought, nothing spent: {over}")
        return 2
    after_pass = after_pass.strip() if over else ""  # (kept where it bought one: the audit counts them)
    last = final_of(sha, routing) if routing.get("rounds") else None
    if early := not_ready(sha, (before, last if last and last.get("final") else None), without_gate):
        print("review: not yet, nothing spent:\n- " + "\n- ".join(early))
        return 2
    try:
        rec, unsure = once(sha, branch, since, before, routing, texts, version, whole, without_gate, on, after_pass=after_pass)
        if unsure and since:  # (the inbox's rule: where nobody can tell whether a test judges less, the stage is read whole)
            whole = f"not told of {len(unsure)} places whether they judge less"
            rec, _ = once(sha, branch, "", None, routing, texts, version, whole, without_gate, stands_on(sha, branch)[0], after_pass=after_pass)
    except (Unknown, subprocess.TimeoutExpired, OSError) as e:
        print(f"review: none made: {str(e)[:400]}")
        return 2
    path = save(rec)
    print(f"review: kept in {path}")
    if rec["pending"] and (n := ask_ruling(branch, rec["pending"])):
        print(f"review: {len(rec['pending'])} places judge less: the inbox rules on them once (request {n}); no landing before, and no new review for it")
    if rec["verdict"] == "block" and (k := blocked_rounds(branch)) >= ROUNDS_MOST:
        print(f"!! review: the {k}th blocked round of {branch}: send the Judge the list of its blockers, round by round, before the next mend "
              "(the Judge chooses: Opus on it, a cut, or parking)")
    try:
        if why := sound(rec, routing, texts):
            print(f"!! review: it does not count: {why}")
        elif rec["verdict"] == "pass" and routing.get("rounds") and (lacks := final_lacks(sha)):
            print(f"review: its rounds have passed it, and {lacks}, once more, after what you mend of the findings below: that read is made once")
        elif rec["verdict"] == "pass":
            print(f"review: {next_step(rec, branch, routing, texts)}")
    except Unknown as e:
        print(f"!! review: it does not count: {e}")
    return shown(rec)


def run_final(sha, branch, before, lacks, routing, texts, version, without_gate="", after_pass=""):
    """(Stage 1734) The read of the final version SHA, which the rounds' last review BEFORE has passed; LACKS: why it is owed. Whole; the
    mend of one that blocked goes on from it, as a round does. It is not told what the rounds found."""
    on = stood_on(before)
    name = final_route(sha, on, routing)
    last, since, whole = final_of(sha, routing), "", "the final version"
    early = [lacks] if lacks.startswith("it stands on ") else []
    if waits := unruled(branch, sha):
        early.append(f"the inbox's rulings first ({waits}): this read is made once")
    if last and last["sha"] == sha and last["verdict"] == "block":
        print("review: this very commit is blocked at its final read: mend it first")
        return shown(last)
    if (over := "" if early else enough(sha, branch, routing, texts, final=True)) and len(after_pass.strip()) < OVERRIDE_LEAST:
        print(f"review: none bought, nothing spent: {over}")
        return 2
    after_pass = after_pass.strip() if over else ""
    early += not_ready(sha, (before, last if last and last.get("final") else None), without_gate)
    if early:
        print("review: not yet, nothing spent:\n- " + "\n- ".join(early))
        return 2
    try:
        if last and last["verdict"] == "block" and last["sha"] != sha:
            whole = sound(last, routing, texts, 1, final=True) or whole_for(last["sha"], sha, routing)
            since = "" if whole else last["sha"]
        rec, unsure = once(sha, branch, since, last if since else None, routing, texts, version, whole, without_gate, "" if since else on, name, after_pass)
        if unsure and since:
            rec, _ = once(sha, branch, "", None, routing, texts, version, f"not told of {len(unsure)} places whether they judge less", without_gate, on, name, after_pass)
    except (Unknown, subprocess.TimeoutExpired, OSError) as e:
        print(f"review: none made: {str(e)[:400]}")
        return 2
    print(f"review: kept in {save(rec)}")
    if rec["pending"] and (n := ask_ruling(branch, rec["pending"])):
        print(f"review: {len(rec['pending'])} places judge less: the inbox rules on them once (request {n}); no landing before, and no new review for it")
    try:
        if why := sound(rec, routing, texts, final=True):
            print(f"!! review: it does not count: {why}")
        elif rec["verdict"] == "pass":
            print(f"review: {next_step(rec, branch, routing, texts)}")
    except Unknown as e:
        print(f"!! review: it does not count: {e}")
    return shown(rec)


ROUNDS_MOST = 3  # (Stage 1696; the inbox, request 1857 D: a trial over six branches) blocked rounds before the Judge is told


def blocked_rounds(branch):
    """BRANCH's reviews that blocked; those blocked by nothing but places that judge less (before Stage 1696) left out."""
    n = 0
    for p in glob.glob(os.path.join(glob.escape(folder()), "*.json")):
        try:
            rec = load(os.path.basename(p)[:-5]) if re.fullmatch(r"[0-9a-f]{40}\.json", os.path.basename(p)) else None
        except Unknown:
            continue
        n += bool(rec and rec["branch"] == branch and rec["verdict"] == "block" and any(not by_the_gate(f) for f in blockers(rec)))
    return n


def shown(rec):
    print(f"{rec['verdict'].upper()} {rec['sha'][:9]} by {rec['model']} ({rec['route']}, {rec['effort']}, prompt {rec['prompt']}), "
          f"{rec['duration_s'] / 60:.1f} min, ${rec['cost_usd']:.2f}\n{rec.get('summary', '')}")
    for f in sorted(rec["findings"], key=lambda f: SEVERITIES.index(f["severity"])):
        print(f"- {f['severity']} [{f['category']}] {f['file']}:{f['line']}: {f['text']}")
    for p in rec.get("pending") or []:
        print(f"- the inbox rules on [judges less] {p['file']}:{p['line']}: {p['why']}")
    return 0 if rec["verdict"] == "pass" else 1


def newest(branch):
    import inbox
    mine = [e for e in inbox.requests() if e.get("branch") == branch and inbox.kind_of(e) == "signoff" and e["status"] != "withdrawn"]
    return max(mine, key=lambda e: float(e.get("at") or 0)) if mine else None


def judged(branch, entry, tip=None):
    """(Stage 1614) Which commit `check BRANCH` spoke of: the one last asked about, and not the branch's tip where that is newer."""
    if not entry:
        return f" (no ask of {branch}: this worktree's own commit)"
    tip, head = tip or full(branch), str(entry.get("head") or "")
    said = f" (of request {entry.get('id')}, at {head[:9]}"
    return said + (")" if head and tip.startswith(head) else f"; {branch} is at {tip[:9]} now, NOT judged: make review-check in its worktree)")


def off_for_tests():
    """The self-tests of the tools that ask the lock (their stages and commits are made up): it asks nothing in this process.
    review_gate_test.py asks the real one through each of them."""
    globals().update(lock=lambda *a, **k: "", brief=lambda e: "", keep_left=lambda e: [], refuses_ask=lambda *a: "", ask_changed=lambda *a: None)


def refuses_ask(cwd_env=None):
    """What make ask says before a request that could not be signed: "" where it could."""
    import inbox
    try:
        if not live():
            return ""
        tip = full("HEAD")
        return lock({"kind": "signoff", "head": tip, "at": time.time(), "author": author(tip, inbox.root(), cwd_env)}, signing="inbox", asking=True)
    except Unknown as e:
        return f"the review gate cannot tell: {e}"


def main(argv):
    if argv[:1] == ["--self-test"]:
        import review_gate_test
        return review_gate_test.self_test()
    try:
        if argv[:1] == ["run"]:
            given = lambda k: argv[argv.index(k) + 1] if k in argv[:-1] else ""
            return run("--again" in argv, given("--without-gate"), given("--after-pass"))
        if argv[:1] == ["long"]:
            print("\n".join(long_ones()) or "review: no open branch is past its reviews or its day")
            return 0
        if argv[:1] == ["finals"]:
            return finals()
        if argv[:1] == ["show"] and "--final" in argv:
            sha = full(next((a for a in argv[1:] if a != "--final"), "HEAD"))
            rec = final_of(sha, rules("routing.json"))
            return shown(rec) if rec else print("review: no read of its final version") or 2
        if argv[:1] == ["show"]:
            rec = load(full(argv[1] if len(argv) > 1 else "HEAD")) or reviewed(full(argv[1] if len(argv) > 1 else "HEAD"))[0]
            return shown(rec) if rec else print("review: none") or 2
        if argv[:1] == ["again"]:
            if len(argv) != 5 or not re.fullmatch(r"\d+(,\d+)*", argv[1]):
                raise Unknown("make review-again PLACE=n[,n] MEND=file:line COMMIT=<the mend's> WHY='how it answers the refusal'")
            return ask_again([int(n) for n in argv[1].split(",")], *argv[2:])
        if argv[:1] == ["check"]:
            e = newest(argv[1]) if len(argv) > 1 else None
            why = lock(e) if e else refuses_ask()
            print((f"review: refused: {why}" if why else "review: nothing in the way" if live() else "review: the gate is not on main yet")
                  + (judged(argv[1], e) if len(argv) > 1 else ""))
            return 1 if why else 0
    except Unknown as e:
        print(f"review: {e}")
        return 2
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
