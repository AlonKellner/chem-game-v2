#!/usr/bin/env python3
"""(Stage 599, docs/TDD_599_INBOX.md; the user, 2026-12-19) The sign-off requests of every session, in one inbox. A
stage's session asks (`make ask`) and waits for the verdict (`make ask-wait`, in the background); the inbox session
judges each on the user's behalf: signs it off, rejects it (only where the user plainly would), or brings it to the
user. The user's own verdicts, and their overrulings, are kept for the inbox to learn what the user cares about.

    inbox.py ask --summary S [--look CMD] [--question Q] [--evidence PATHS] [--kind signoff]   # from a stage's worktree
    inbox.py wait [ID] [--most-h H]       # the verdict: exit 0 signed, 1 rejected, 3 still open at the limit
    inbox.py wait [ID] --commit           # (Stage 864) and signed, the sign-off commit made here; 2 where it cannot be
    inbox.py withdraw ID                  # the session's own request, taken back
    inbox.py list [--all]                 # the inbox session's: open requests, each with its context
    inbox.py show ID                      # one request whole
    inbox.py decide ID VERDICT --why W    # the inbox: signed | rejected | escalated
    inbox.py user ID VERDICT [--note N]   # the user's own verdict (signed | rejected), or a note on the inbox's
    inbox.py filtered                     # the user's inbox: what the inbox brought to them
    inbox.py verdicts [--last N]          # every verdict, the user's and the inbox's (what it learns from)
    inbox.py banner                       # at every make in a stage's worktree: its request's verdict
    inbox.py --self-test

Kept on this Mac, in ~/Library/Caches/chem-game-v2/inbox/ (CHEM_INBOX: another): requests/N.json, verdicts.jsonl,
taste.md (the inbox session's notes on what the user cares about, kept by it).
"""
import argparse
import contextlib
import fcntl
import json
import os
import re
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # (Stage 1586) python3 -I leaves the script's own directory out

FINAL = ("signed", "rejected", "withdrawn", "answered")
VERDICTS = ("signed", "rejected", "escalated", "answered")
# (Stage 609, the user, 2026-12-20: every question comes to the inbox before the user) a request is a sign-off or a
# question: a sign-off is signed, rejected or escalated; a question answered (the inbox's answer, on the user's behalf)
# or escalated (the inbox's opinion, which the session then puts to the user with its question)
KINDS = {"signoff": ("signed", "rejected", "escalated"), "question": ("answered", "escalated"),
         "judge": ("answered", "escalated")}  # (Stage 1696) places that judge less, each ruled on once: inbox.py rule


UNSAID = "the user's verdict"  # (kept as the why of a verdict the user gave with no word: the tool's, never theirs)


def kind_of(e):
    return e.get("kind") or "signoff"


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def root():
    return os.environ.get("CHEM_INBOX") or os.path.expanduser("~/Library/Caches/chem-game-v2/inbox")


def path_of(n):
    return os.path.join(root(), "requests", f"{int(n)}.json")


def load(n):
    with open(path_of(n)) as f:
        return json.load(f)


def save(entry):
    os.makedirs(os.path.join(root(), "requests"), exist_ok=True)
    p = path_of(entry["id"])
    with open(p + ".tmp", "w") as f:
        json.dump(entry, f, indent=1)
    os.replace(p + ".tmp", p)


def requests():
    d = os.path.join(root(), "requests")
    got = []
    for name in os.listdir(d) if os.path.isdir(d) else []:
        if re.fullmatch(r"\d+\.json", name):
            try:
                got.append(load(name[:-5]))
            except (OSError, ValueError):
                continue
    return sorted(got, key=lambda e: e["id"])


def next_id():
    os.makedirs(root(), exist_ok=True)
    with open(os.path.join(root(), "ids.lock"), "a+") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        counter = os.path.join(root(), "last_id")
        n = int(open(counter).read().strip() or 0) + 1 if os.path.exists(counter) else 1
        with open(counter, "w") as f:
            f.write(str(n))
        return n


def git(*a, cwd=None):
    r = subprocess.run(["git", *a], cwd=cwd, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else ""


def listed_by(entry, branch):
    """Whether the approvals' list ENTRY is BRANCH's: its branch, or named whole in who made it (stage-9 is not in
    stage-924: the lists of every stage of the 900s were ranked through git for the self-test's stage-9, over 200 s)."""
    return bool(branch) and (entry.get("branch") == branch
                             or re.search(rf"(?<![\w-]){re.escape(branch)}(?!\w)", str(entry.get("who"))) is not None)


def context(cwd=None):
    """What the inbox reads of the asking worktree, gathered here (git alone): its branch, head, what it changed
    against main, the CHANGELOG lines it adds, its TDDs, the records it moved, the approvals listed by it."""
    branch = git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd)
    base = git("merge-base", "HEAD", "origin/main", cwd=cwd)
    files = git("diff", "--name-only", f"{base}..HEAD", cwd=cwd).splitlines() if base else []
    added = git("diff", "-U0", f"{base}..HEAD", "--", "CHANGELOG.md", cwd=cwd) if base else ""
    changelog = [l[1:] for l in added.splitlines() if l.startswith("+") and not l.startswith("+++")]
    pending = []
    try:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import approvals
        pending = [dict(e, ranked=approvals.brief(path, e)) for _, path, e in approvals.pending()  # (Stage 631)
                   if listed_by(e, branch)]
    except (ImportError, OSError):
        pass
    m = re.search(r"(\d+)", branch or "")
    return {
        "branch": branch, "stage": int(m.group(1)) if m else None, "head": git("rev-parse", "--short=9", "HEAD", cwd=cwd),
        "worktree": os.path.abspath(cwd or os.getcwd()),
        "commits": git("log", "--format=%h %s", f"{base}..HEAD", cwd=cwd).splitlines()[:40] if base else [],
        "stat": git("diff", "--shortstat", f"{base}..HEAD", cwd=cwd) if base else "",
        "files": files[:200],
        "records_moved": [f for f in files if f.startswith(("bench/", "data/pace.json", "data/times.json"))][:60],
        "pictures_moved": [f for f in files if f.startswith(("bench/o4", "bench/carry", "bench/smooth"))][:40],
        "lessons_longer": lessons_longer(git("show", f"{base}:data/times.json", cwd=cwd), git("show", "HEAD:data/times.json", cwd=cwd))
        if "data/times.json" in files else [],
        "tdds": [f for f in files if re.match(r"docs/TDD_\d+", f)],
        "changelog": changelog[:60],
        "approvals": [{"what": e.get("what"), "lines": e.get("ranked") or e.get("lines", [])[:20]} for e in pending],
        "dirty": bool(git("status", "--porcelain", "--untracked-files=no", cwd=cwd)),
    }


def unnumbered(branch, kind="signoff"):
    """(Stage 1236, docs/TDD_1236_A_BRANCH_WITH_A_NUMBER.md) Why a sign-off is not asked from BRANCH: its name has no number,
    and the stage's number is read from it by the request, the sign-off's commit and the train ("" where it may be asked)."""
    if kind == "judge" and not branch:  # (Stage 1915; request 2380)
        return ("this folder has no branch checked out (a detached head): a ruling is kept under its branch, so none could be given. "
                "Ask from the worktree the branch is checked out in")
    if kind != "signoff" or re.search(r"\d", branch or ""):
        return ""
    return (f"the branch {branch or '(none: a detached head)'} has no stage number in its name: its sign-off would be \"Stage None\"'s "
            "and its train could not version it. git branch -m stage-N, push it, then ask")


def ask(summary, look="", question="", evidence="", kind="signoff", cwd=None, now=None):
    """A request put in the inbox: its id. One open request a branch and kind: asking again replaces the open one (its id
    kept). (Stage 609) A question is asked anew each time: a session may have more than one, and none replaces its
    sign-off's request."""
    if kind not in KINDS:
        raise ValueError(f"kind: one of {tuple(KINDS)}")
    if kind == "judge" and (why := unnumbered(git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd), kind)):
        raise ValueError(f"not asked: {why}")
    ctx = context(cwd)
    open_one = None if kind in ("question", "judge") else next(
        (e for e in requests() if e.get("branch") == ctx["branch"] and kind_of(e) == kind
         and e["status"] in ("open", "escalated")), None)
    entry = {"id": open_one["id"] if open_one else next_id(), "at": now or time.time(), "kind": kind,
             "summary": summary, "look": look, "question": question,
             "evidence": [p for p in re.split(r"[,\s]+", evidence or "") if p], "status": "open", "history": [], **ctx}
    if kind == "signoff":  # (Stage 1591) which models wrote it, by the session's own record: the review gate's question
        import review_gate
        try:
            entry["author"] = review_gate.author("HEAD", root())
            entry["review"] = review_gate.brief(entry)
        except (review_gate.Unknown, OSError) as e:
            entry["review"] = f"its author is not known ({e})"
        try:  # (Stage 1767) found on a pass and not mended: named for the signer, who says which are owed
            entry["left_majors"] = review_gate.keep_left(entry)
        except (review_gate.Unknown, OSError, ValueError, KeyError, TypeError) as e:
            entry["left_majors"] = [{"file": "the majors left", "line": 0, "text": "cannot be read", "how": str(e)[:200], "sha": ""}]
        import kernel_run
        entry["kernel"] = kernel_run.said(ctx.get("head") or "HEAD", cwd or os.getcwd())  # (Stage 1599)
    if open_one:
        entry["history"] = open_one.get("history", []) + [{"at": entry["at"], "by": "session", "verdict": "asked again"}]
    save(entry)
    if kind == "question":
        alarms_again(only=entry["id"])  # (Stage 817) asked again by these tools: answered as it is put
    return entry["id"]


def look_ready(look, cwd=None, check=None, start=None):
    """(Stage 988, the inbox: the user's `make run` in a branch not play-ready built for ten minutes) A LOOK that opens the
    game (`make run`) in a worktree whose build is stale (tools/play_ready.py check): `make play-ready` started there
    in the background at once, unless one runs there already (its pid file). What was done, said; "" where nothing."""
    if not re.search(r"\bmake\s+(\S+\s+)*run\b", look or ""):
        return ""
    m = re.search(r"\bcd\s+(\S+)", look)
    where = os.path.expanduser(m.group(1).strip("'\"")) if m else (cwd or os.getcwd())
    if not os.path.exists(os.path.join(where, "tools", "play_ready.py")):
        return f"the look's worktree {where} not found: start make play-ready there yourself"
    check = check or (lambda d: subprocess.run([sys.executable, "-I", "tools/play_ready.py", "check"], cwd=d,
                                               capture_output=True, text=True))
    r = check(where)
    if r.returncode == 0:
        return ""
    pidfile = os.path.join(where, "native", "build", "play_ready.pid")
    try:
        pid = int(open(pidfile).read().strip())
        os.kill(pid, 0)
        return f"play-ready already building in {where} (pid {pid})"
    except (OSError, ValueError):
        pass
    os.makedirs(os.path.dirname(pidfile), exist_ok=True)
    log = os.path.join(where, "native", "build", "play_ready.log")
    if start is None:
        def start(d):
            with open(log, "w") as out:
                return subprocess.Popen(["make", "-s", "play-ready"], cwd=d, stdout=out, stderr=subprocess.STDOUT,
                                        stdin=subprocess.DEVNULL, start_new_session=True).pid
    pid = start(where)
    with open(pidfile, "w") as f:
        f.write(f"{pid}\n")
    why = (r.stdout or "").strip().removeprefix("play-ready: ")
    return f"the look's build was stale ({why}): make play-ready started in {where} (pid {pid}, log {log})"


def record(entry, by, verdict, why):
    line = {"at": time.time(), "id": entry["id"], "stage": entry.get("stage"), "branch": entry.get("branch"),
            "by": by, "verdict": verdict, "why": why, "summary": entry.get("summary", "")[:300]}
    os.makedirs(root(), exist_ok=True)
    with open(os.path.join(root(), "verdicts.jsonl"), "a") as f:
        f.write(json.dumps(line) + "\n")


# (Stage 737, the user, 2026-12-22: "Proceed with your recommendation about Flows proposals") A request the inbox brings
# to the user goes on meanwhile on the inbox's recommendation, where it gives one (PROVISIONAL): a sign-off lands at
# once and the user approves it after (an overrule is a fix-forward stage); a question goes on with the option given.
# Never provisional, the user's word first: money, loosening or dropping a test or a limit, a slower pace record, new or
# worse goldens or SM1 rows recorded standing, rewriting git history, releases, publishing third-party content.
NEVER_PROVISIONAL = ("money", "a test or a limit loosened or dropped", "a slower pace record",
                     "new or worse goldens or SM1 rows recorded standing", "git history rewritten", "a release",
                     "third-party content published")


def unruled_of(e):
    """(Stage 1696) The places request E asks of that no ruling was given on."""
    import review_rulings
    return [p["n"] for p in review_rulings.load(e.get("branch")) if p.get("request") == e["id"] and p["ruling"] == "pending"]


def rule(n, place, ruling, words="", why=""):
    """(Stage 1696) The inbox's ruling on a PLACE of request N; the last of them answers the request: (the place, whether it did)."""
    import review_rulings
    e = load(n)
    if kind_of(e) != "judge":
        raise ValueError(f"request {n} is a {kind_of(e)}: a ruling is on places that judge less")
    def text_of(file):  # (Stage 1705) at the commit asked of
        import review_gate
        try:
            return review_gate.git("show", f"{e['head']}:{file}").splitlines()
        except (review_gate.Unknown, OSError, KeyError):
            return []
    p = review_rulings.rule(e["branch"], n, place, ruling, words, why, stage=e.get("stage"), text_of=text_of)
    said = f"place {place} ({p['file']}:{p['line']}) {ruling}" + (f": \"{p['words']}\" ({p['words_in']})" if ruling == "allowed" else f": {p['ruled_why']}")
    e["history"].append({"at": time.time(), "by": "inbox", "verdict": "ruled", "why": said})
    save(e)
    if left := unruled_of(e):
        record(e, "inbox", "ruled", said)
        return p, False
    decide(n, "answered", "; ".join(h["why"] for h in e["history"] if h.get("verdict") == "ruled"))
    return p, True


def rule_each(n, places, ruling, words="", why=""):
    """(Stage 1748; the Judge, 2026-12-29) One ruling given on each of PLACES ("7,11-13") of request N: every one is held to all that
    a ruling on it alone is, and none is touched where one of them waits for no ruling here."""
    import review_rulings
    each, left = review_rulings.numbers(places), unruled_of(load(n))
    if gone := [p for p in each if p not in left]:
        raise ValueError(f"nothing ruled: place {', '.join(map(str, gone))} waits for no ruling in request {n} (waiting: {', '.join(map(str, left)) or 'none'})")
    for i, k in enumerate(each):
        try:
            p, done = rule(n, k, ruling, words, why)
        except ValueError as e:
            raise ValueError(f"place {k}: {e}" + (f" (ruled before it: {', '.join(map(str, each[:i]))}; not yet: {', '.join(map(str, each[i:]))})" if len(each) > 1 else ""))
        print(f"inbox: place {k} of request {n} {p['ruling']}" + (f" ({p['words_in']})" if p.get("words_in") else "") + ("; the request is answered" if done else ""))
    return 0


def decide(n, verdict, why, by="inbox", provisional="", review_override=""):
    """The inbox's verdict on request N (or the user's: BY="user"), kept in its history and in verdicts.jsonl. (Stage
    737) An escalation with PROVISIONAL: what the session goes on with until the user answers. (Stage 1591) A sign-off that
    lands, signed or provisional, needs the review its stage needs, at the commit asked (tools/review_gate.py), or
    REVIEW_OVERRIDE, the inbox's reason to go without, kept with the verdict and told to the user."""
    e = load(n)
    if provisional and verdict != "escalated":
        raise ValueError("provisional goes with an escalation alone (signed or answered need none)")
    allowed = KINDS[kind_of(e)]
    if verdict not in allowed or (by == "user" and verdict == "escalated"):
        raise ValueError(f"verdict on a {kind_of(e)}: one of {allowed}")
    if not why.strip() and by == "inbox":
        raise ValueError("a verdict says why (the user reads it, and the inbox learns from it)")
    if e["status"] in FINAL and by == "inbox":
        raise ValueError(f"request {n} is {e['status']} already")
    if kind_of(e) == "judge" and verdict == "answered" and (left := unruled_of(e)):
        raise ValueError(f"places {left} wait for a ruling: inbox.py rule {n} --place N allowed --words '...', or no_less or refused --why '...'")
    if kind_of(e) == "signoff" and (verdict == "signed" or provisional.strip()):
        import review_gate
        over = review_override.strip()
        if over:
            if len(over) < review_gate.OVERRIDE_LEAST:
                raise ValueError(f"a review overridden says why ({review_gate.OVERRIDE_LEAST} letters or more: the user reads it)")
            e["review_override"] = {"why": over, "by": by, "at": time.time(), "head": e.get("head")}
        lacks = review_gate.lock(e, signing=by)
        if lacks:
            raise ValueError(f"not signed: {lacks}")
        if over:
            why = f"{why} REVIEW OVERRIDDEN: {over}"
        if by != "user":  # (Stage 1627) looked for again here: an ask made with a branch's older tools said nothing of it
            import ask_gate
            e["gate"] = ask_gate.look(e.get("head") or "")
            if not e["gate"]["ok"] and not re.search(r"\bgate", why, re.I):
                raise ValueError(f"not signed: {e['gate']['said']}. Signed without it, the why names the gate and the reason")
        import kernel_run
        e["kernel"] = kernel_run.said(e.get("head") or "")  # (Stage 1599) looked at again: a run may have ended since the ask
        if not e["kernel"][0]:
            print(f"!! inbox: request {n}: {e['kernel'][1]}", file=sys.stderr)
    e["status"] = verdict
    e["by"] = by
    e["why"] = why
    if verdict == "escalated":
        e["provisional"] = provisional.strip()
    e["history"].append({"at": time.time(), "by": by, "verdict": verdict, "why": why,
                         **({"provisional": provisional.strip()} if provisional.strip() else {})})
    save(e)
    record(e, by, verdict, why)
    return e


ALARM_AGAIN_H = 24.0  # (Stage 750) tools/alarms.py's: an answered alarm is not asked again sooner


def alarm_words(summary):
    """(Stage 750) An alarm's words, what grows as it waits taken out (alarms.same_alarm's); "" for any other request."""
    if not (summary or "").startswith("ALARM:"):
        return ""
    return re.sub(r"\bfor \d+(\.\d+)? h\b|\(\d+ lands since\)|\s+", " ", summary).strip()


def alarms_again(now=None, only=None):
    """(Stage 750) Open alarm questions that ask again what the inbox answered in ALARM_AGAIN_H, answered at once with
    that answer: a worktree on older tools (each make checks the alarms with its own alarms.py) asked SM1's 13 rows of
    591 at 11:56, 12:09 and 12:31 (requests 261, 270, 274), each a turn of the inbox's. [(id, the earlier id)]."""
    # (Stage 817) ONLY: that request alone. Run where a request is asked, shown, decided and listed: 750 ran it at `list`
    # alone, and the inbox, told of a new request, shows and decides it without a list, so 591's alarm asked again by
    # older tools reached it as requests 399 and 402
    now = now or time.time()
    every = requests()
    done = []
    for e in every:
        if only is not None and e["id"] != only:
            continue
        words = alarm_words(e.get("summary"))
        if e["status"] != "open" or kind_of(e) != "question" or not words:
            continue
        before = [x for x in every if x["id"] != e["id"] and x["status"] == "answered" and alarm_words(x.get("summary")) == words
                  and now - (x.get("history") or [{"at": x.get("at", 0)}])[-1]["at"] < ALARM_AGAIN_H * 3600]
        if not before:
            continue
        first = max(before, key=lambda x: x["history"][-1]["at"])
        decide(e["id"], "answered", f"(Stage 750) the same alarm as request {first['id']}, answered there: {first.get('why', '')}")
        done.append((e["id"], first["id"]))
    return done


def not_signed(rid, stage, branch):
    """(Stage 600) Why request RID is not the inbox's sign-off of STAGE on BRANCH (None: it is): make land's check of a
    commit `Stage N: signed off by the inbox, on the user's behalf (DATE; inbox request R)`."""
    try:
        e = load(rid)
    except (OSError, ValueError):
        return f"inbox request {rid} is not in {root()}"
    if e.get("stage") != stage or e.get("branch") != branch:
        return f"inbox request {rid} is Stage {e.get('stage')}'s ({e.get('branch')}), not Stage {stage}'s ({branch})"
    if e.get("status") == "escalated" and e.get("provisional"):
        return None  # (Stage 737) lands at once; the user approves after
    if e.get("status") != "signed":
        return f"inbox request {rid} is {e.get('status')}, not signed"
    return None


def signoff_subject(e):
    """The sign-off commit's subject for the signed (or provisionally signed) request E: what make land reads."""
    if e["status"] == "signed" and e.get("by") == "user":
        return f"Stage {e['stage']}: signed off by the user ({time.strftime('%Y-%m-%d')}; inbox request {e['id']})"
    return (f"Stage {e['stage']}: signed off by the inbox, on the user's behalf ({time.strftime('%Y-%m-%d')}; "
            f"{'provisional; ' if e['status'] == 'escalated' else ''}inbox request {e['id']})")


def commit_signoff(e, cwd=None):
    """(Stage 864, docs/TDD_864_SIGNOFF_BY_THE_TOOL.md) The sign-off commit of request E made on its branch, empty, and
    only where E is signed: (True, what was done) or (False, why not). It ends with the last commit's own trailers."""
    why = not_signed(e["id"], e.get("stage"), e.get("branch"))
    if why or kind_of(e) != "signoff":
        return False, why or f"inbox request {e['id']} is a question"
    here = git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd)
    if here != e["branch"]:
        return False, f"this worktree is on {here or 'no branch'}, request {e['id']} is {e['branch']}'s"
    staged = subprocess.run(["git", "diff", "--cached", "--quiet"], cwd=cwd, capture_output=True).returncode
    if staged or git("rev-parse", "-q", "--verify", "MERGE_HEAD", cwd=cwd):
        return False, "changes are staged or a merge is under way: the sign-off commit holds nothing else"
    had = re.search(rf"^Stage {e['stage']}: signed off by .*inbox request {e['id']}\b.*$",
                    git("log", "--format=%s", "origin/main..HEAD", cwd=cwd), re.M)
    if had:
        return True, f"already there: {had[0]}"
    subject = signoff_subject(e)
    trailers = git("log", "-1", "--no-merges", "--format=%(trailers:key=Co-Authored-By)", cwd=cwd)
    r = subprocess.run(["git", "commit", "-q", "--allow-empty", "-m", subject] + (["-m", trailers] if trailers else []),
                       cwd=cwd, capture_output=True, text=True)
    return (True, f"committed: {subject}") if r.returncode == 0 else (False, f"git commit: {(r.stderr or r.stdout).strip()}")


# (Stage 1018, docs/TDD_1018_SIGNED_IS_QUEUED.md; the inbox's answer to q734) A signed stage queued by its sign-off itself:
# on 12-23, 125 of the game stages' 537 hours from sign-off to land were signed and not yet queued (683 18 h, 716 16 h,
# 752 12 h). The tip asked is the one queued; a session that moved on follows today's rules (a changed tip is a new
# ask or a land again). INBOX_QUEUE_ON_SIGN=0: the session's own make land alone, as before.
QUEUE_ON_SIGN = os.environ.get("INBOX_QUEUE_ON_SIGN", "1")


def on_mains_tools(here=None, main="origin/main"):
    """(Stage 1628; the inbox, 2026-12-27) Whether the worktree HERE has main's own tools: ("", False); ("", True) where it had
    others and was moved to main (a clean, detached checkout of an older main: the inbox's), to be started again; (why, False)
    where it was not. A signature by older tools asks less than main does: four stages of rules stood unasked that morning."""
    here = here or ROOT
    run = lambda *a: subprocess.run(["git", *a], cwd=here, capture_output=True, text=True)
    run("fetch", "-q", "origin", "main")  # (GitHub not answering: held to the main last seen)
    if run("diff", "--quiet", main, "--", "tools").returncode == 0:
        return "", False
    old = "its tools are not main's: "
    if run("status", "--porcelain", "--untracked-files=no").stdout.strip():
        return old + "it has changes of its own, not committed", False
    if run("symbolic-ref", "-q", "HEAD").returncode == 0:
        return old + "it stands on a branch", False
    if run("merge-base", "--is-ancestor", "HEAD", main).returncode != 0:
        return old + "it stands on a commit that is not main's", False
    if run("checkout", "-q", "--detach", main).returncode != 0 or run("diff", "--quiet", main, "--", "tools").returncode != 0:
        return old + "it could not be moved to main", False
    return "", True


def queue_signed(e, start=None, resolve=None):
    """(Stage 1018) Signed (or provisionally signed) sign-off E's tip, the one asked, queued by the sign-off itself, no
    session's worktree touched (the inbox reads them, never changes them): tools/land.py queue-signed BRANCH TIP ID
    started from this checkout, not waited for (its log beside the request). The queue entry carries the sign-off; the
    train reads the queue alone, so no sign-off commit is needed (the session's own ask-wait COMMIT=1 still makes one in
    its worktree, and its land finds the branch queued in its place). What was done, said; "" for anything not a signed
    sign-off."""
    if QUEUE_ON_SIGN == "0" or kind_of(e) != "signoff":
        return ""
    if not (e.get("status") == "signed" or (e.get("status") == "escalated" and e.get("provisional"))):
        return ""
    if not e.get("branch") or not e.get("head"):
        return "not queued by the sign-off: the request names no branch or tip (the session's land queues it)"
    resolve = resolve or (lambda short: git("rev-parse", "-q", "--verify", f"{short}^{{commit}}", cwd=ROOT))
    tip = resolve(e["head"])
    if not tip:
        return f"not queued by the sign-off: its tip {e['head']} is not in the repository (the session's land queues it)"
    log = os.path.join(root(), "queued", f"{e['id']}.log")
    os.makedirs(os.path.dirname(log), exist_ok=True)
    if start is None:
        def start(argv):
            with open(log, "w") as f:
                return subprocess.Popen(argv, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                        start_new_session=True).pid
    pid = start([sys.executable, "-I", os.path.join(ROOT, "tools", "land.py"), "queue-signed", e["branch"], tip,
                 str(e["id"])])
    return f"queued by the sign-off: {e['branch']} at {tip[:9]} put on the land queue (pid {pid}, log {log})"


def wait(n=None, most_h=24.0, poll_s=20.0, cwd=None, out=sys.stdout, commit=False):
    """`verdict_of`, and (Stage 864) with COMMIT a signed request's sign-off commit made: 2 where it cannot be. What
    follows a sign-off never hangs on a shell's reading of this exit code (a pipe hides it: Stage 863's, 2026-12-23)."""
    if commit and n is None:
        mine = [e for e in requests() if e.get("branch") == git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd)
                and kind_of(e) == "signoff"]
        if not mine:
            print("inbox: no sign-off request of this branch's", file=out)
            return 2
        n = mine[-1]["id"]
    code = verdict_of(n, most_h, poll_s, cwd, out)
    if code or not commit:
        return code
    done, said = commit_signoff(load(n), cwd)
    print(f"inbox: {said if done else 'the sign-off is NOT committed: ' + said}", file=out)
    return 0 if done else 2


def verdict_of(n=None, most_h=24.0, poll_s=20.0, cwd=None, out=sys.stdout):
    """The verdict on request N (else this worktree's newest): 0 signed (a question: answered), 1 rejected or withdrawn,
    3 still open at MOST_H. (Stage 617) One brought to the user is waited for: the user answers through the inbox."""
    if n is None:
        branch = git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd)
        mine = [e for e in requests() if e.get("branch") == branch]
        if not mine:
            print("inbox: no request of this branch's", file=out)
            return 2
        n = mine[-1]["id"]
    end, said = time.time() + most_h * 3600, ""
    while True:
        e = load(n)
        if kind_of(e) != "signoff" and e["status"] in ("answered", "withdrawn"):
            if e["status"] == "answered":
                who = "the user" if e.get("by") == "user" else "the inbox, on the user's behalf"
                print(f"inbox: question {n} answered by {who}: {e.get('why', '')}", file=out)
                return 0
            if e["status"] == "withdrawn":
                print(f"inbox: question {n} withdrawn", file=out)
                return 1
        if e["status"] == "escalated" and e.get("provisional"):
            # (Stage 737) brought to the user, and gone on with meanwhile on the inbox's recommendation
            if kind_of(e) != "signoff":
                print(f"inbox: question {n} brought to the user; go on PROVISIONALLY with the inbox's recommendation: "
                      f"{e['provisional']} (the user's answer comes after; one that differs is a fix-forward stage)", file=out)
            else:
                print(f"inbox: request {n} (Stage {e.get('stage')}) brought to the user; signed PROVISIONALLY by the inbox, "
                      f"on the user's behalf: {e['provisional']} (the user approves after; an overrule is a fix-forward stage)",
                      file=out)
                print(f"   commit: Stage {e.get('stage')}: signed off by the inbox, on the user's behalf ({time.strftime('%Y-%m-%d')}; "
                      f"provisional; inbox request {n}), then make land at once, in the background", file=out)
            return 0
        if e["status"] != said and e["status"] == "escalated":
            # (Stage 617) the user reads the inbox alone: what is theirs is brought by it, and answered through it
            print(f"inbox: {'question' if kind_of(e) == 'question' else 'request'} {n} brought to the user by the inbox "
                  f"(do not ask the user yourself: they read the inbox alone); still waiting for their answer: "
                  f"{e.get('why', '')}", file=out, flush=True)
        said = e["status"]
        if e["status"] in FINAL:
            who = "the user" if e.get("by") == "user" else "the inbox, on the user's behalf"
            print(f"inbox: request {n} (Stage {e.get('stage')}) {e['status']} by {who}: {e.get('why', '')}", file=out)
            if e["status"] == "signed":
                print(f"   commit: Stage {e.get('stage')}: signed off by {who} ({time.strftime('%Y-%m-%d')}; inbox "
                      f"request {n}), then make land at once, in the background: it waits for the branch's own gate "
                      f"itself (Stage 614), so wait for nothing else first", file=out)
            return 0 if e["status"] == "signed" else 1
        if time.time() >= end:
            print(f"inbox: request {n} still {e['status']} after {most_h:g} h", file=out)
            return 3
        time.sleep(poll_s)


LONGER = 1.25


def lessons_longer(before, now):
    """(Stage 1646) Lessons a branch makes more than a quarter longer (data/times.json's text, on main and on the branch), each with both
    figures: said, never refused. Stage 1345 took copper_ore from 11 to 42 min, and nothing showed it to who signed."""
    try:
        was, is_ = (json.loads(t)["experiments"] for t in (before, now))
    except (ValueError, KeyError, TypeError):
        return []

    def whole(t):
        return t.get("screen_s", 0) + t.get("reading_s", 0)
    longer = [(whole(t) / whole(was[i]), i) for i, t in is_.items() if i in was and whole(was[i]) > 0 and whole(t) > LONGER * whole(was[i])]
    return [f"{i}: {was[i].get('minutes')} to {is_[i].get('minutes')} min (on the screen {was[i].get('screen_s', 0):.0f} to {is_[i].get('screen_s', 0):.0f} s, "
            f"reading {was[i].get('reading_s', 0):.0f} to {is_[i].get('reading_s', 0):.0f} s)" for _, i in sorted(longer, reverse=True)]


PICTURES = (".png", ".jpg", ".jpeg", ".gif", ".webp", ".mp4", ".mov")
GAME = ("native", "engines", ":(exclude)native/tests", ":(exclude)engines/godot/tests")


def older_pictures(paths, cwd=None):
    """(Stage 1748; the Judge, 2026-12-29) The pictures among PATHS (a folder: those in it) made before the branch's last change to
    the game's own code: said in the ask, never refused. Stages 1685 and 1722 were asked with pictures that did not show what was built.
    A file changed when it was committed or, where it was written before that, when it was written (a picture taken, then the commit)."""
    cwd = cwd or os.getcwd()
    top = git("rev-parse", "--show-toplevel", cwd=cwd)
    last = 0.0
    for name in filter(None, git("log", "--no-merges", "--format=", "--name-only", "origin/main..HEAD", "--", *GAME, cwd=top or cwd).splitlines()):
        at = float(git("log", "-1", "--no-merges", "--format=%ct", "origin/main..HEAD", "--", name, cwd=top) or 0)
        whole = os.path.join(top, name)
        last = max(last, min(at, os.path.getmtime(whole)) if os.path.exists(whole) else at)
    old = []
    for p in paths:
        p = os.path.join(cwd, os.path.expanduser(p))
        for f in [os.path.join(p, x) for x in sorted(os.listdir(p))] if os.path.isdir(p) else [p]:
            if f.lower().endswith(PICTURES) and os.path.isfile(f) and os.path.getmtime(f) < last:
                old.append((os.path.basename(f), os.path.getmtime(f)))
    if not old:
        return ""
    when = lambda t: time.strftime("%m-%d %H:%M", time.localtime(t))
    return f"!! Older than the stage's last change to the game's code ({when(last)}): " + ", ".join(f"{n} (picture made {when(t)})" for n, t in old) + "."


def brief(e, whole=False):
    when = time.strftime("%m-%d %H:%M", time.localtime(e["at"]))
    lines = [f"[{e['id']}] {when} Stage {e.get('stage')}{ {'question': ' QUESTION', 'judge': ' RULING'}.get(kind_of(e), '')} "
             f"({e.get('branch')} at {e.get('head')}) {e['status']}"
             + (f" by {e.get('by')}: {e.get('why')}" if e["status"] != "open" else "")]
    lines.append(f"    asks: {e.get('summary')}")
    if e.get("question"):
        lines.append(f"    question: {e['question']}")
    if e.get("look"):
        lines.append(f"    to look: {e['look']}")
    if e.get("review"):
        lines.append(f"    review: {e['review']}")
    lines += [f"    !! major left: {m['file']}:{m['line']}: {m['text']} [why: {m['how']}]" for m in e.get("left_majors") or []]
    if (e.get("kernel") or [1, ""])[1]:
        lines.append(f"    {'kernel' if e['kernel'][0] else '!! kernel'}: {e['kernel'][1]}")
    lines.append(f"    changed: {e.get('stat')}; records moved: {len(e.get('records_moved', []))}; pictures' records: "
                 f"{len(e.get('pictures_moved', []))}; approvals listed: {len(e.get('approvals', []))}"
                 + ("; UNCOMMITTED changes in its worktree" if e.get("dirty") else ""))
    lines += [f"    !! lesson longer: {x}" for x in e.get("lessons_longer") or []]
    if whole:
        for k in ("tdds", "evidence", "commits", "changelog", "records_moved", "pictures_moved", "approvals", "history", "files"):
            if e.get(k):
                lines.append(f"    {k}:")
                lines += [f"      {x if isinstance(x, str) else json.dumps(x)}" for x in e[k]]
    return "\n".join(lines)


def banner(cwd=None):
    branch = git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd)
    if not branch or branch == "main":
        return 0
    mine = [e for e in requests() if e.get("branch") == branch and e["status"] in ("signed", "rejected", "escalated", "answered")
            and e.get("history") and time.time() - e["history"][-1]["at"] < 2 * 86400]
    for e in mine[-1:]:
        why = e.get("why") or ""
        why = why if len(why) <= 120 else why[:117].rstrip() + "..."  # (Stage 601: the whole of it, make inbox-show)
        print(f"!! inbox: request {e['id']} (Stage {e.get('stage')}) {e['status']} by {e.get('by')}: {why} "
              f"(make inbox-show ID={e['id']})", file=sys.stderr)
    return 0


def self_test_988():
    """(Stage 988) A look that opens the game in a stale worktree starts play-ready there once; a ready one, or a look
    that is no game, starts nothing."""
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "tools"))
        open(os.path.join(d, "tools", "play_ready.py"), "w").close()
        stale = lambda w: subprocess.CompletedProcess([], 1, "play-ready: the sources or data changed: building first\n", "")
        ready = lambda w: subprocess.CompletedProcess([], 0, "", "")
        started = []
        go = lambda w: started.append(w) or os.getpid()  # (a live pid: "already building" after)
        assert look_ready("open pictures/x.png", check=stale, start=go) == "" and not started
        assert look_ready(f"cd {d} && make run", check=ready, start=go) == "" and not started
        said = look_ready(f"cd {d} && make run FLAT=1", check=stale, start=go)
        assert started == [d] and "started in" in said and "the sources or data changed" in said, said
        assert "already building" in look_ready(f"cd {d} && make run", check=stale, start=go) and started == [d]
        assert "not found" in look_ready("cd /nowhere/at/all && make run", check=stale, start=go)


def self_test_1018():
    """(Stage 1018) The signed tip queued by the sign-off, no worktree touched: land.py queue-signed started on the tip
    asked; not for an open request or a question; nothing committed anywhere."""
    saved = os.environ.get("CHEM_INBOX")
    with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as repo:
        os.environ["CHEM_INBOX"] = d
        try:
            g = lambda *a: subprocess.run(["git", *a], cwd=repo, check=True, capture_output=True, text=True).stdout.strip()
            g("init", "-q", "-b", "main"); g("config", "user.email", "t@t"); g("config", "user.name", "t")
            open(os.path.join(repo, "a"), "w").write("1\n")
            g("add", "-A"); g("commit", "-qm", "base"); g("update-ref", "refs/remotes/origin/main", "HEAD")
            g("checkout", "-qb", "stage-7")
            g("commit", "-q", "--allow-empty", "-m", "Stage 7: y")
            head = g("rev-parse", "HEAD")
            n = ask("Stage 7 does y", cwd=repo)
            resolve = lambda short: head if head.startswith(short) else ""
            assert queue_signed(load(n), start=lambda argv: 1, resolve=resolve) == "", "open: not queued"
            decide(n, "signed", "fine")
            started = []
            said = queue_signed(load(n), start=lambda argv: started.append(argv) or 4242, resolve=resolve)
            assert started and started[0][-4:] == ["queue-signed", "stage-7", head, str(n)], started
            assert "queued by the sign-off" in said, said
            assert g("rev-parse", "HEAD") == head and g("status", "--porcelain") == "", "the worktree untouched"
            assert "not in the repository" in queue_signed(load(n), start=started.append, resolve=lambda s: "")
            assert queue_signed({**load(n), "kind": "question"}) == "" and len(started) == 1
        finally:
            if saved is None:
                os.environ.pop("CHEM_INBOX", None)
            else:
                os.environ["CHEM_INBOX"] = saved


def self_test_1947():
    """An ask whose gate left out a test the stage is about, not yet run by name, is refused with what to run; INCOMPLETE says it."""
    import io
    import left_tests
    was, here, saved = left_tests.said, os.getcwd(), os.environ.get("CHEM_INBOX")
    left_tests.said = lambda run, *a, **k: "its gate left out 1 tests: lab_tests.stream.9"
    with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as repo:
        os.environ["CHEM_INBOX"] = d
        try:
            os.chdir(repo)
            for a in (("init", "-q", "-b", "stage-5"), ("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "x")):
                subprocess.run(["git", *a], check=True, capture_output=True)
            for more, want in (((), 1), (("--incomplete", "main is red"), 0)):
                with contextlib.redirect_stderr(io.StringIO()) as err, contextlib.redirect_stdout(io.StringIO()):
                    code = main(["ask", "--summary", "Stage 5: y.", *more]) or 0
                assert code == want and len(requests()) == 1 - want, (code, err.getvalue())
                assert want == 0 or "lab_tests.stream.9" in err.getvalue(), err.getvalue()
            assert "lab_tests.stream.9" in requests()[0]["summary"]
        finally:
            left_tests.said = was
            os.chdir(here)
            os.environ.pop("CHEM_INBOX", None) if saved is None else os.environ.update(CHEM_INBOX=saved)


def self_test_1627():
    """make ask and the signature look for the gate themselves."""
    import io
    import ask_gate
    was, here, saved, found = ask_gate.look, os.getcwd(), os.environ.get("CHEM_INBOX"), {"ok": False, "said": "its gate still runs on abc (run 5)"}
    ask_gate.look = lambda *a, **k: dict(found)
    with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as repo:
        os.environ["CHEM_INBOX"] = d
        try:
            os.chdir(repo)
            for a in (("init", "-q", "-b", "stage-5"), ("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "x")):
                subprocess.run(["git", *a], check=True, capture_output=True)

            def asks(summary, *more):
                with contextlib.redirect_stderr(io.StringIO()) as err, contextlib.redirect_stdout(io.StringIO()):
                    return main(["ask", "--summary", summary, *more]) or 0, err.getvalue()
            code, said = asks("Stage 5: y.")
            assert code == 1 and "still runs" in said and not requests(), said
            code, said = asks("Stage 5: y. Branch gate passed.", "--incomplete", "in a hurry")  # (request 1760's words)
            assert code == 1 and "Branch gate passed" in said and "does not excuse" in said and not requests(), said
            code, said = asks("LOOK: y.", "--incomplete", "by SHOW_FIRST.md")
            assert code == 1 and "once its gate passed" in said and not requests(), said
            code, said = asks("Stage 5: y.", "--incomplete", "main is red, and this mends it")
            assert code == 0 and "still runs on abc" in requests()[0]["summary"], said
            n = requests()[0]["id"]
            for provisional in ("", "go on"):
                try:
                    decide(n, "escalated" if provisional else "signed", "good", provisional=provisional)
                    raise SystemExit("signed with no gate and no reason")
                except ValueError as e:
                    assert "still runs" in str(e), e
            assert load(n)["status"] == "open"
            decide(n, "signed", "main is red: without its gate, the train's own judges it")
            found.update(ok=True, said="Gate found by the tool: passed on abc (run 5).")
            assert asks("Stage 5: z. Branch gate passed.")[0] == 0
            e = next(r for r in requests() if r["status"] == "open")
            assert "found by the tool: passed on abc (run 5)" in e["summary"] and decide(e["id"], "signed", "good")["gate"]["ok"]
        finally:
            os.chdir(here)
            ask_gate.look = was
            os.environ.pop("CHEM_INBOX") if saved is None else os.environ.__setitem__("CHEM_INBOX", saved)


def self_test_1628():
    """A verdict from a worktree on an older main is given by main's tools; from any other tree nothing is signed."""
    with tempfile.TemporaryDirectory() as d:
        tree = os.path.join(d, "tree")
        g = lambda *a, cwd=tree: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()
        g("init", "-q", "-b", "main", tree, cwd=d)
        os.makedirs(os.path.join(tree, "tools"))
        write = lambda text: open(os.path.join(tree, "tools", "inbox.py"), "w").write(text)
        body = open(os.path.abspath(__file__), encoding="utf-8").read()
        write(body)
        g("add", "-A"); g("commit", "-qm", "older")
        older = g("rev-parse", "HEAD")
        write("import sys\nprint('MAIN', sys.argv[1:])\n")
        g("commit", "-qam", "newer")
        g("update-ref", "refs/remotes/origin/main", "HEAD")
        decides = lambda verdict: subprocess.run([sys.executable, "-I", os.path.join(tree, "tools", "inbox.py"), "decide", "5", verdict, "--why", "a b"],
                                                 cwd=d, capture_output=True, text=True, env={**os.environ, "CHEM_INBOX": os.path.join(d, "inbox")})
        assert on_mains_tools(tree) == ("", False)
        g("checkout", "-q", "--detach", older)
        r = decides("signed")
        assert r.stdout.splitlines()[-1] == "MAIN ['decide', '5', 'signed', '--why', 'a b']" and "moved to main" in r.stdout, (r.stdout, r.stderr)
        assert g("rev-parse", "HEAD") == g("rev-parse", "origin/main")
        # a branch, changes of its own, a commit that is not main's: not moved, and not signed
        g("checkout", "-q", "-b", "stage-1", older)
        r = decides("signed")
        assert r.returncode == 1 and "stands on a branch" in r.stderr and g("rev-parse", "HEAD") == older, (r.stdout, r.stderr)
        g("checkout", "-q", "--detach", older)
        write(body + "# mine\n")
        r = decides("signed")
        assert r.returncode == 1 and "changes of its own" in r.stderr and "# mine" in open(os.path.join(tree, "tools", "inbox.py")).read(), r.stderr
        g("commit", "-qam", "mine")
        assert "not main's" in on_mains_tools(tree)[0]


def self_test_1646():
    t = {"experiments": {"ore": {"screen_s": 337.2, "reading_s": 350.5, "minutes": 11}, "a": {"screen_s": 100, "reading_s": 100, "minutes": 3}}}
    u = {"experiments": {"ore": {"screen_s": 2101.9, "reading_s": 432.5, "minutes": 42}, "a": {"screen_s": 125, "reading_s": 125, "minutes": 4},
                         "new": {"screen_s": 900, "reading_s": 9, "minutes": 15}}}  # (a: a quarter exactly; new: no figure to be longer than)
    said = lessons_longer(json.dumps(t), json.dumps(u))
    assert said == ["ore: 11 to 42 min (on the screen 337 to 2102 s, reading 350 to 432 s)"], said
    assert lessons_longer("", json.dumps(u)) == [] and lessons_longer(json.dumps(u), json.dumps(t)) == []
    e = {"id": 1, "at": 0, "status": "open", "lessons_longer": said}
    assert "!! lesson longer: ore: 11 to 42 min" in brief(e) and "longer" not in brief(dict(e, lessons_longer=[]))


def self_test_1748():
    """A picture older than the branch's last change to the game is named; one made after it, or before a test's change alone, is not."""
    with tempfile.TemporaryDirectory() as repo:
        def commit(name, at):
            whole = os.path.join(repo, name)
            os.makedirs(os.path.dirname(whole), exist_ok=True)
            with open(whole, "a") as f:
                f.write("x")
            os.utime(whole, (at - 60, at - 60))  # (written a minute before it is committed)
            g("add", "-A")
            g("commit", "-qm", name, env={**os.environ, "GIT_COMMITTER_DATE": f"{at} +0000"})
        g = lambda *a, env=None: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=repo, env=env, check=True, capture_output=True)
        g("init", "-q", "-b", "main")
        commit("native/a.cpp", 1_800_000_000)
        g("update-ref", "refs/remotes/origin/main", "HEAD")
        shots = os.path.join(repo, "shots")
        os.makedirs(shots)
        for name, at in (("old.png", 1_800_000_500), ("new.png", 1_800_000_950), ("notes.txt", 1_800_000_000)):
            open(os.path.join(shots, name), "w").close()
            os.utime(os.path.join(shots, name), (at, at))
        assert older_pictures(["shots"], repo) == "", "the branch has changed nothing"
        commit("native/game/b.cpp", 1_800_001_000)
        commit("native/tests/t.cpp", 1_800_009_000)
        said = older_pictures(["shots", "gone.png"], repo)
        assert "old.png (picture made" in said and "new.png" not in said and "notes" not in said, said
        assert older_pictures([os.path.join(shots, "new.png")], repo) == ""


def self_test():
    self_test_1646()
    self_test_1748()
    import review_gate
    review_gate.off_for_tests()  # (Stage 1591)
    import fail_first
    fail_first.off_for_tests()  # (Stage 1697)
    import kernel_run
    kernel_words = [(True, "")]  # (Stage 1599) their commits are made up: what is found is the test's to say
    kernel_run.said = lambda *a, **k: kernel_words[-1]
    import ask_gate
    self_test_1627()
    self_test_1628()
    ask_gate.off_for_tests()  # (Stage 1627)
    self_test_1947()
    self_test_988()
    self_test_1018()
    # (Stage 678) the Makefile's `text`: a text given to make reaches its tool letter by letter ("$10 a month" was "0 a month")
    with tempfile.TemporaryDirectory() as d:
        made = open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Makefile")).read()
        lines = made[made.index("define CHEM_NL"):made.index("\n", made.index("\ntext = ") + 1) + 1]
        open(os.path.join(d, "Makefile"), "w").write(lines + "ask:\n\t@printf '%s|' $(call text,SUMMARY) $(call text,LOOK)\n")
        # (Stage 1383) and its line breaks: two sessions' asks were lost to one, blamed on the apostrophe beside it
        for said in ("a $10 limit, it's `date` $(HOME) \"x\" # y", "the user's\nsecond line\n\nfourth's `x`"):
            r = subprocess.run(["make", "-s", "-C", d, "ask", "SUMMARY=" + said], capture_output=True, text=True)
            assert r.stdout == said + "||", (r.stdout, r.stderr)
    with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as repo:
        os.environ["CHEM_INBOX"] = d
        os.environ["CHEM_APPROVALS"] = os.path.join(d, "approvals")  # (the machine's own lists are not the test's)
        for who, branch, mine in (("stage-9", "stage-9", True), ("stage-924", "stage-9", False), ("the train", "stage-9", False),
                                  ("stage-9 (its worktree)", "stage-9", True), ("stage-9", "", False)):
            assert listed_by({"who": who}, branch) == mine, (who, branch)
        assert listed_by({"who": "x", "branch": "stage-9"}, "stage-9") and not listed_by({"who": "x", "branch": "stage-924"}, "stage-9")
        g = lambda *a: subprocess.run(["git", *a], cwd=repo, check=True, capture_output=True, text=True).stdout.strip()
        g("init", "-q", "-b", "main"); g("config", "user.email", "t@t"); g("config", "user.name", "t")
        open(os.path.join(repo, "CHANGELOG.md"), "w").write("# h\n")
        g("add", "-A"); g("commit", "-qm", "base"); g("update-ref", "refs/remotes/origin/main", "HEAD")
        g("checkout", "-qb", "stage-7")
        open(os.path.join(repo, "CHANGELOG.md"), "w").write("# h\n## Unreleased (Stage 7; x)\n- it does y\n")
        os.makedirs(os.path.join(repo, "bench", "verify")); open(os.path.join(repo, "bench", "verify", "a.jsonl"), "w").write("1\n")
        g("add", "-A"); g("commit", "-qm", "Stage 7: y")
        n = ask("Stage 7 does y", look="make run", cwd=repo)
        e = load(n)
        assert (e["stage"], e["branch"], e["status"]) == (7, "stage-7", "open"), e
        assert e["records_moved"] == ["bench/verify/a.jsonl"] and "- it does y" in e["changelog"], e
        assert ask("Stage 7 does y, and z", cwd=repo) == n and len(requests()) == 1  # (asked again: the same request)
        g("checkout", "-q", "--detach")  # (Stage 1915: a ruling asked from no branch is refused, and nothing is filed)
        try:
            ask("RULING asked", kind="judge", cwd=repo)
            raise SystemExit("a ruling was asked from a folder with no branch")
        except ValueError as no:
            assert "no branch" in str(no) and len(requests()) == 1, no
        g("checkout", "-q", "stage-7")
        try:
            decide(n, "signed", "")
            raise AssertionError("a verdict without why taken")
        except ValueError:
            pass
        decide(n, "escalated", "it moves a reading the user cared about before")
        import io
        s = io.StringIO()
        assert wait(n, most_h=0, poll_s=0, out=s) == 3 and "brought to the user" in s.getvalue(), s.getvalue()
        kernel_words.append((False, "it changes the kernel and no run of every puzzle is found"))  # (Stage 1599)
        with contextlib.redirect_stderr(io.StringIO()) as warned:
            decide(n, "signed", "the user looked: fine", by="user")
        assert "no run of every puzzle" in warned.getvalue() and load(n)["status"] == "signed", "warned, not refused"
        assert "!! kernel: it changes the kernel" in brief(load(n)), brief(load(n))
        kernel_words.pop()
        s = io.StringIO()
        assert wait(cwd=repo, poll_s=0, out=s) == 0 and "signed by the user" in s.getvalue(), s.getvalue()
        assert "make land at once" in s.getvalue() and "wait for nothing else" in s.getvalue(), s.getvalue()  # (Stage 614)
        # (Stage 864) the sign-off commit made by the wait: signed alone, on its branch, holding nothing else, once
        def waited(rid, code, words, commits):
            s, before = io.StringIO(), int(g("rev-list", "--count", "HEAD"))
            assert wait(rid, most_h=0, poll_s=0, cwd=repo, out=s, commit=True) == code and words in s.getvalue(), s.getvalue()
            assert int(g("rev-list", "--count", "HEAD")) - before == commits, (rid, s.getvalue())
        open(os.path.join(repo, "x"), "w").write("x"); g("add", "x")
        waited(n, 2, "staged", 0)
        g("rm", "-qf", "--cached", "x")
        g("commit", "-q", "--allow-empty", "-m", "Stage 7: z", "-m", "Co-Authored-By: C <c@c>")
        waited(None, 0, "committed: Stage 7: signed off by the user (", 1)
        assert f"inbox request {n})" in g("log", "-1", "--format=%s") and "Co-Authored-By: C <c@c>" in g("log", "-1", "--format=%b")
        assert g("diff", "HEAD~1", "HEAD") == ""
        waited(n, 0, "already there", 0)
        g("checkout", "-qb", "stage-8", "main")
        waited(n, 2, "is stage-7's", 0)
        m = ask("Stage 8: a refactor", cwd=repo)
        assert m == n + 1
        decide(m, "rejected", "its CHANGELOG says no behaviour moves, yet a record moved")
        assert wait(m, poll_s=0, out=io.StringIO()) == 1
        waited(m, 1, "rejected", 0)
        r = subprocess.run(f"python3 -I {os.path.abspath(__file__)} wait {m} --commit | tail -1; git log -1 --format=%s", shell=True,
                           cwd=repo, capture_output=True, text=True).stdout  # (863's own shape: a pipe after the wait)
        assert "signed off" not in r.splitlines()[-1], r
        try:
            decide(m, "signed", "late")
            raise AssertionError("a final verdict changed by the inbox")
        except ValueError:
            pass
        # (Stage 600) make land's check: the request signed, for this stage and branch
        assert not_signed(n, 7, "stage-7") is None
        assert "not Stage 8's" in not_signed(n, 8, "stage-8") and "rejected" in not_signed(m, 8, "stage-8")
        assert "not in" in not_signed(99, 7, "stage-7")
        v = [json.loads(l) for l in open(os.path.join(d, "verdicts.jsonl"))]
        assert [(x["id"], x["by"], x["verdict"]) for x in v] == [(n, "inbox", "escalated"), (n, "user", "signed"),
                                                                 (m, "inbox", "rejected")], v
        # (Stage 737) brought to the user with a provisional recommendation: the session goes on, and its sign-off holds
        # for make land; the user's own verdict after
        g("checkout", "-qb", "stage-9", "main")
        p_ = ask("Stage 9 does w", cwd=repo)
        try:
            decide(p_, "signed", "fine", provisional="x")
            raise AssertionError("provisional taken with signed")
        except ValueError:
            pass
        decide(p_, "escalated", "the user cares about w's colour", provisional="sign: the colour as the record has it")
        s = io.StringIO()
        assert wait(p_, most_h=0, poll_s=0, out=s) == 0 and "PROVISIONALLY" in s.getvalue() and "provisional; inbox request" in s.getvalue(), s.getvalue()
        assert not_signed(p_, 9, "stage-9") is None
        waited(p_, 0, "provisional; inbox request", 1)
        decide(p_, "rejected", "the colour is wrong", by="user")
        assert not_signed(p_, 9, "stage-9") == f"inbox request {p_} is rejected, not signed"
        q_ = ask("which way?", kind="question", cwd=repo)
        decide(q_, "escalated", "the user's call", provisional="option B")
        s = io.StringIO()
        assert wait(q_, most_h=0, poll_s=0, out=s) == 0 and "option B" in s.getvalue(), s.getvalue()
        q2_ = ask("money?", kind="question", cwd=repo)
        decide(q2_, "escalated", "money: the user's word first")
        assert wait(q2_, most_h=0, poll_s=0, out=io.StringIO()) == 3
        assert "[1]" in brief(load(n), whole=True) and "changelog:" in brief(load(n), whole=True)
        # (Stage 609) a question: its own request beside the sign-off's, answered or the user's
        s8 = ask("Stage 8: its sign-off", cwd=repo)
        q1 = ask("which of two looks?", question="A or B? I recommend A", kind="question", cwd=repo)
        q2 = ask("keep the hotter flame?", kind="question", cwd=repo)
        assert len({s8, q1, q2}) == 3 and load(q1)["kind"] == "question" and load(s8)["kind"] == "signoff"
        assert ask("Stage 8: its sign-off, again", cwd=repo) == s8  # (the sign-off's request kept, not a question's)
        for bad in ("signed", "rejected"):
            try:
                decide(q1, bad, "x")
                raise AssertionError(f"a question {bad}")
            except ValueError:
                pass
        try:
            decide(s8, "answered", "x")
            raise AssertionError("a sign-off answered")
        except ValueError:
            pass
        assert wait(q1, most_h=0, poll_s=0, out=io.StringIO()) == 3
        decide(q1, "answered", "A: the user takes the measured one")
        s = io.StringIO()
        assert wait(q1, poll_s=0, out=s) == 0 and "answered by the inbox" in s.getvalue() and "A: the" in s.getvalue()
        decide(q2, "escalated", "the user's: a physics source to choose; I recommend keeping it")
        s = io.StringIO()
        assert wait(q2, most_h=0, poll_s=0, out=s) == 3 and "do not ask the user yourself" in s.getvalue(), s.getvalue()
        decide(q2, "answered", "keep it", by="user")  # (Stage 617: the user answers through the inbox)
        s = io.StringIO()
        assert wait(q2, poll_s=0, out=s) == 0 and "answered by the user: keep it" in s.getvalue(), s.getvalue()
        assert "QUESTION" in brief(load(q2)) and "QUESTION" not in brief(load(s8))
        # (Stage 1236) a sign-off is asked from a branch with a number; a question from any
        assert "stage-N" in unnumbered("stage-recfix") and "detached" in unnumbered("") and "detached" in unnumbered(None)
        assert unnumbered("stage-1191") == "" and unnumbered("stage-recfix", "question") == ""
        try:
            ask("x", kind="chat", cwd=repo)
            raise AssertionError("an unknown kind taken")
        except ValueError:
            pass
        # (Stage 750) an alarm asked again (its hours grown) answered as the first was; another alarm, or one answered
        # over a day ago, left open
        a1 = ask("ALARM: SM1, 13 rows new or worse on main at 0931013f8 for 2 h", kind="question", cwd=repo)
        decide(a1, "answered", "Wall fixes it in 740")
        a2 = ask("ALARM: SM1, 13 rows new or worse on main at 0931013f8 for 3 h", kind="question", cwd=repo)
        a3 = ask("ALARM: main's verification failed at abc", kind="question", cwd=repo)
        # (Stage 817: answered as it is asked; an older tool's left open is the list's, below)
        assert load(a2)["status"] == "answered" and "Wall fixes it in 740" in load(a2)["why"] and alarms_again() == []
        assert load(a3)["status"] == "open" and alarms_again() == []
        for old in (a1, a2):  # (their answers over a day old: the alarm asked again is the inbox's to look at)
            e = load(old)
            e["history"][-1]["at"] -= 25 * 3600
            save(e)
        a4 = ask("ALARM: SM1, 13 rows new or worse on main at 0931013f8 for 30 h", kind="question", cwd=repo)
        assert load(a4)["status"] == "open" and alarms_again() == []
        # (Stage 817) asked again by these tools: answered as it is put, not left for a list
        decide(a4, "answered", "Screen fixes it in 800")
        a5 = ask("ALARM: SM1, 13 rows new or worse on main at 0931013f8 for 31 h", kind="question", cwd=repo)
        assert load(a5)["status"] == "answered" and "Screen fixes it in 800" in load(a5)["why"]
        # ONLY: that request alone (an older tool's repeat, left open, is answered as the inbox shows or decides it)
        a6 = ask("ALARM: main's verification failed at def", kind="question", cwd=repo)
        decide(a6, "answered", "Gate's")
        e7 = load(ask("ALARM: main's verification failed at zzz", kind="question", cwd=repo))
        e7["summary"], e7["status"] = "ALARM: main's verification failed at def", "open"
        save(e7)  # (as an older tool leaves it: open)
        assert alarms_again(only=a3) == [] and load(e7["id"])["status"] == "open"
        assert alarms_again(only=e7["id"]) == [(e7["id"], a6)] and load(e7["id"])["status"] == "answered"
        e8 = load(ask("ALARM: main's verification failed at yyy", kind="question", cwd=repo))
        e8["summary"], e8["status"] = "ALARM: main's verification failed at def", "open"
        save(e8)
        assert alarms_again() == [(e8["id"], e7["id"])]  # (750's list: every open one, as the newest answer)
        del os.environ["CHEM_INBOX"], os.environ["CHEM_APPROVALS"]
    print("inbox: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    p = argparse.ArgumentParser(prog="inbox.py")
    sub = p.add_subparsers(dest="cmd", required=True)
    a = sub.add_parser("ask")
    a.add_argument("--summary", required=True)
    a.add_argument("--look", default="")
    a.add_argument("--question", default="")
    a.add_argument("--evidence", default="")
    a.add_argument("--kind", default="signoff", choices=("signoff", "question"))
    a.add_argument("--incomplete", default="", help="(Stage 1001) asked though incomplete: why (said in the request)")
    w = sub.add_parser("wait")
    w.add_argument("id", nargs="?", type=int)
    w.add_argument("--most-h", type=float, default=24.0)
    w.add_argument("--commit", action="store_true", help="(Stage 864) signed: the sign-off commit made")
    x = sub.add_parser("withdraw")
    x.add_argument("id", type=int)
    li = sub.add_parser("list")
    li.add_argument("--all", action="store_true")
    s = sub.add_parser("show")
    s.add_argument("id", type=int)
    dd = sub.add_parser("decide")
    dd.add_argument("id", type=int)
    dd.add_argument("verdict", choices=VERDICTS)
    dd.add_argument("--why", required=True)
    dd.add_argument("--provisional", default="", help="(Stage 737) with escalated: what the session goes on with meanwhile")
    dd.add_argument("--review-override", default="", help="(Stage 1591) signed without the review it needs: why")
    ru = sub.add_parser("rule")
    ru.add_argument("id", type=int)
    ru.add_argument("ruling", choices=("allowed", "no_less", "stricter", "reasonable", "refused"))
    ru.add_argument("--place", required=True, help="a number, or several under one ruling: 7,11-13 (Stage 1748)")
    ru.add_argument("--words", default="", help="the user's own, as they are recorded")
    ru.add_argument("--why", default="")
    u = sub.add_parser("user")
    u.add_argument("id", type=int)
    u.add_argument("verdict", choices=("signed", "rejected", "answered", "note"))
    u.add_argument("--note", default="")
    sub.add_parser("filtered")
    v = sub.add_parser("verdicts")
    v.add_argument("--last", type=int, default=40)
    sub.add_parser("banner")
    args = p.parse_args(argv)
    if args.cmd == "ask":
        why = unnumbered(git("symbolic-ref", "--short", "-q", "HEAD"), args.kind)
        if why:  # (Stage 1236)
            print(f"inbox: not asked: {why}", file=sys.stderr)
            return 1
        if args.kind == "signoff":  # (Stage 1001) asked complete: the pace held, a screen stage's person-paced test
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import ask_complete
            by = []
            lacks = ask_complete.missing(os.getcwd(), by)
            import review_gate
            try:  # (Stage 1786) what it changes of main's tests, put to the Judge before the sign-off is asked
                carried = []
                put = review_gate.ask_changed(git("symbolic-ref", "--short", "-q", "HEAD"), "HEAD", carried)
            except (review_gate.Unknown, OSError, ValueError) as e:
                print(f"!! ask: what it changes of main's tests cannot be listed: {e}\ninbox: not asked", file=sys.stderr)
                return 1
            if put:
                print(f"inbox: what the stage changes of main's tests is before the Judge: request {put}; it lands once each place is ruled on")
            import review_rulings
            if carried := carried or review_rulings.carried_on(git("symbolic-ref", "--short", "-q", "HEAD")):  # (Stage 1924; asked again, they are said again)
                args.summary += f" Places that took a ruling given before on the same lines: {'; '.join(carried)}."
                print("inbox: " + "\n       ".join(carried))
            unreviewed = review_gate.refuses_ask()  # (Stage 1591)
            if unreviewed:
                lacks = [*lacks, f"not reviewed: {unreviewed}"]
            import ask_gate  # (Stage 1627) the gate looked for, not taken from the author's words
            import left_tests
            if hand := ask_gate.heads_changed("HEAD", os.getcwd()):  # (Stage 1640) its land would be refused, hours later
                print(f"!! ask: {hand}\ninbox: not asked: mend it and ask again (a document alone: no gate again)", file=sys.stderr)
                return 1
            if budget := ask_gate.budget_alone("HEAD", os.getcwd()):  # (Stage 1695)
                lacks = [*lacks, budget]
            if owed := ask_gate.budget_owed("HEAD", os.getcwd()):  # (Stage 1726)
                lacks = [*lacks, owed]
            import fail_first  # (Stage 1697)
            lacks = [*lacks, *fail_first.lacks()]
            gate = ask_gate.look("HEAD", os.getcwd())
            if not gate["ok"]:
                false = ask_gate.false_claim(" ".join([args.summary, args.question, args.evidence, args.incomplete]), os.getcwd())
                if false:
                    print(f"!! ask: it says {false!r}, and {gate['said']}. A gate that passed is named by its run or its commit\n"
                          "inbox: not asked: INCOMPLETE does not excuse a claim that does not hold", file=sys.stderr)
                    return 1
                if args.summary.lstrip().startswith("LOOK:"):  # (Stage 1788; the inbox's SHOW_FIRST.md, 2) all else of a look may wait, its gate not
                    print(f"!! ask: {gate['said']}\ninbox: not asked: a look stage is asked once its gate passed (main's known failures aside); INCOMPLETE does not excuse that",
                          file=sys.stderr)
                    return 1
                lacks = [*lacks, gate["said"]]
            elif owed := left_tests.said(gate.get("run"), "HEAD", os.getcwd()):  # (Stage 1947) left out for their time, and the stage's own
                lacks = [*lacks, owed]
            if lacks and not args.incomplete:
                for s in lacks:
                    print(f"!! ask: {s}", file=sys.stderr)
                print("inbox: not asked: complete it first, or INCOMPLETE='why' (said in the request, for the inbox to judge)",
                      file=sys.stderr)
                return 1
            if lacks:
                args.summary += f" INCOMPLETE, asked anyway: {'; '.join(lacks)}. Why: {args.incomplete}"
            if by:
                args.summary += f" {by[0]}"  # (Stage 1323) which machine held its pace
            if gate["ok"]:
                args.summary += f" {gate['said']}"
                if hand := ask_gate.hand_said(gate.get("run"), "HEAD", os.getcwd()):  # (Stage 1748) a warning, never a refusal
                    print(f"inbox: {hand}", file=sys.stderr)
        # (Stage 1015) a gate run the ask cites: what it reached, said in the ask; a sign-off citing one that compared
        # no golden (stopped in its build, still running) is refused
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import ask_runs
        head = (subprocess.run(["git", "rev-parse", "HEAD"], capture_output=True, text=True).stdout or "").strip()
        runs = ask_runs.check(" ".join([args.summary, args.question, args.evidence]), head)
        if runs:
            for ok, what in runs:
                print(("inbox: " if ok else "!! ask: ") + what, file=sys.stderr)
            if args.kind == "signoff" and not all(ok for ok, _ in runs) and os.environ.get("RUNS_SAID") != "1":
                print("inbox: not asked: a cited run compared no golden. Cite one that finished; or, where the ask cites it "
                      "for what it did reach, RUNS_SAID=1 (what each reached is written into the ask)", file=sys.stderr)
                return 1
            args.summary += " Cited runs (checked): " + "; ".join(what for _, what in runs) + "."
        if args.kind == "signoff":  # (Stage 1750) a puzzle other than it is written: the user is told by name
            import written_puzzles
            if other := written_puzzles.differing(os.getcwd()):
                print(f"inbox: {other}", file=sys.stderr)
                args.summary += f" {other}"
            import puzzle_goals  # (Stage 1937) a goal or a puzzle of main's that went, and is not named in the stage's document
            if lost := puzzle_goals.gone(os.getcwd())[0]:
                print(f"inbox: not asked: main's {', '.join(lost)} went with this stage: name each so in its docs/TDD_*.md, with why", file=sys.stderr)
                return 1
        if old := older_pictures([p for p in re.split(r"[,\s]+", args.evidence or "") if p]):  # (Stage 1748) a warning, never a refusal
            print(f"inbox: {old}", file=sys.stderr)
            args.summary += f" {old}"
        n = ask(args.summary, args.look, args.question, args.evidence, args.kind)
        ready = look_ready(args.look)  # (Stage 988) the user never waits on a build
        if ready:
            print(f"inbox: {ready}")
        print(f"inbox: {'question' if args.kind == 'question' else 'request'} {n} put in the inbox; its "
              f"{'answer' if args.kind == 'question' else 'verdict'}: make ask-wait ID={n}{'' if args.kind == 'question' else ' COMMIT=1 && make land'} (in the background)"
              + ("; ask the user nothing of it until then" if args.kind == "question" else ""))
        if args.kind == "signoff":  # (Stage 1020) a routine tooling stage signed by rule (the user, 2026-12-23)
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import auto_sign
            verdict, why = auto_sign.consider(load(n), os.getcwd(), incomplete=bool(getattr(args, "incomplete", "")),
                                              runs_said=os.environ.get("RUNS_SAID") == "1")
            if verdict == "signed":
                try:
                    e = decide(n, "signed", why)
                except ValueError as err:  # (Stage 1591)
                    print(f"inbox: left for the inbox's hand: {err}")
                    return 0
                print(f"inbox: request {n} {why}")
                said = queue_signed(e)  # (Stage 1018)
                if said:
                    print(f"inbox: {said}")
            else:
                print(f"inbox: left for the inbox's hand: {why}")
        return 0
    if args.cmd == "wait":
        import memory_cap  # (Stage 1586)
        memory_cap.guard(f"inbox.py's wait for request {args.id}")
        return wait(args.id, args.most_h, commit=args.commit)
    if args.cmd == "withdraw":
        e = load(args.id)
        e["status"], e["by"], e["why"] = "withdrawn", "session", "taken back by its session"
        e["history"].append({"at": time.time(), "by": "session", "verdict": "withdrawn"})
        save(e)
        return 0
    if args.cmd == "list":
        for n, was in alarms_again():
            print(f"inbox: request {n} answered as {was} was (the same alarm, asked again by older tools)")
        got = [e for e in requests() if args.all or e["status"] == "open"]
        print(f"inbox: {len(got)} {'requests' if args.all else 'open requests'}"
              + ("" if args.all else f"; {sum(e['status'] == 'escalated' for e in requests())} with the user"))
        for e in got:
            print(brief(e))
        return 0
    if args.cmd == "show":
        for n, was in alarms_again(only=args.id):  # (Stage 817)
            print(f"inbox: request {n} answered as {was} was (the same alarm, asked again): nothing to decide")
        print(brief(load(args.id), whole=True))
        return 0
    if args.cmd == "decide":
        why, moved = on_mains_tools()
        if moved:
            print("inbox: this worktree was moved to main: the verdict is given by main's own tools", flush=True)
            os.execv(sys.executable, [sys.executable, "-I", os.path.abspath(__file__), *argv])
        if why and (args.verdict == "signed" or args.provisional.strip()):
            print(f"inbox: not signed from {ROOT}: {why}. In the inbox's worktree: git fetch && git switch --detach origin/main", file=sys.stderr)
            return 1
        for n, was in alarms_again(only=args.id):  # (Stage 817) answered already as the same alarm was: kept so
            print(f"inbox: request {n} answered as {was} was (the same alarm, asked again); this verdict not taken")
            return 0
        try:
            e = decide(args.id, args.verdict, args.why, provisional=args.provisional, review_override=args.review_override)
        except ValueError as err:
            print(f"inbox: {err}", file=sys.stderr)
            return 1
        print(f"inbox: request {e['id']} {e['status']}" + (" (gone on with provisionally)" if e.get("provisional") else ""))
        said = queue_signed(e)  # (Stage 1018)
        if said:
            print(f"inbox: {said}")
        return 0
    if args.cmd == "rule":  # (Stage 1696)
        why, moved = on_mains_tools()
        if moved:
            os.execv(sys.executable, [sys.executable, "-I", os.path.abspath(__file__), *argv])
        if why:
            print(f"inbox: no ruling from {ROOT}: {why}. In the inbox's worktree: git fetch && git switch --detach origin/main", file=sys.stderr)
            return 1
        try:
            return rule_each(args.id, args.place, args.ruling, args.words, args.why)
        except ValueError as err:
            print(f"inbox: {err}", file=sys.stderr)
            return 1
    if args.cmd == "user":
        if args.verdict == "note":
            e = load(args.id)
            record(e, "user", "note", args.note)
            print(f"inbox: the user's note on request {args.id} kept")
            return 0
        if kind_of(e := load(args.id)) == "judge" and (left := unruled_of(e)):  # (Stage 1700) kept, not refused: the ruling is the inbox's
            if not args.note.strip():
                print(f"inbox: request {args.id}: the user's words in NOTE: a ruling on places {left} needs them", file=sys.stderr)
                return 1
            record(e, "user", "note", args.note)
            print(f"inbox: the user's answer on request {args.id} kept as a note. The ruling on its places {left} is the Judge's (make inbox-rule), "
                  f"with the words as they stand in user_words.md under [q{args.id}]: put them there too")
            return 0
        e = decide(args.id, args.verdict, args.note or UNSAID, by="user")
        print(f"inbox: request {e['id']} {e['status']} by the user")
        said = queue_signed(e)  # (Stage 1018)
        if said:
            print(f"inbox: {said}")
        return 0
    if args.cmd == "filtered":
        got = [e for e in requests() if e["status"] == "escalated"]
        print(f"inbox: {len(got)} brought to the user" + ("" if got else ": nothing needs them"))
        for e in got:
            print(brief(e))
        return 0
    if args.cmd == "verdicts":
        f = os.path.join(root(), "verdicts.jsonl")
        for line in (open(f).read().splitlines() if os.path.exists(f) else [])[-args.last:]:
            x = json.loads(line)
            print(f"{time.strftime('%m-%d %H:%M', time.localtime(x['at']))} [{x['id']}] Stage {x.get('stage')} "
                  f"{x['by']}: {x['verdict']}: {x.get('why')}")
        return 0
    if args.cmd == "banner":
        try:
            return banner()
        except (OSError, ValueError):
            return 0
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
