#!/usr/bin/env python3
"""(Stage 1788, docs/TDD_1788_THE_REVIEW_AFTER_LANDING.md; the user, 2026-12-31: "maybe a review after the full tests and verification on
main is fully reported, that could be in less than a day", "repairs come first") The review after landing. No stage waits for one (Stage
1786); once main's full run and verify-main have both finished on a main that holds stages not yet read, everything landed since the last
read is read, a session's stages together, at most once in EVERY_H hours. What it finds goes to one ledger, each finding with its stage,
its owner, when it was found and when it was mended; while a blocker of an owner's is open, make claim gives them no number but for its repair.

    review_landed.py run                 # what is due, read (make review-landed, hourly from the inbox's wake.sh; mostly nothing)
    review_landed.py show [--all]        # what is open (all: mended and refuted too)
    review_landed.py numbers             # what the trial is judged by on 2027-01-09
    review_landed.py refute ID WHY       # it is no fault: Watch's or the Judge's word alone
    review_landed.py mended ID STAGE     # mended by a landed stage that was not claimed with REPAIR=ID
    review_landed.py own ID NAME         # another session's to mend
    review_landed.py again STAGE         # one left unread after its tries: read once more (these three by Watch or the Judge alone)
    review_landed.py red STAGE HOURS WHY # main was red so long by a fault of STAGE; save STAGE WHY: a player's save lost by one
    review_landed.py --self-test

Kept in the inbox's reviews/: landed.jsonl (each read: its stages, model, cost), landed_findings.jsonl (the ledger, added to alone).
"""
import copy
import fcntl
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import review_audit as A  # noqa: E402
import review_gate as G  # noqa: E402
import review_shadow as S  # noqa: E402

EVERY_H = 6               # (the Judge, 2026-12-31) at most one round in so long
ROUTE = "full"            # (the same) Opus reads every stage here, a science stage too
STAGES_MOST, LINES_MOST = 8, 6000  # of one read: a session with more has several
ROUND_USD = 40.0          # no read is begun past it; what is left waits for the next round
TRIES = 3                 # reads of a stage that gave no answer, before Watch is told and it is left
WORKFLOWS = ("main.yml", "verify-main.yml")
REPORTED = ("success", "failure", "timed_out")
RULERS = ("Watch", "Judge")
OFF = '"before_landing": false'
# (the user, 2026-12-31T17:41:56Z: "show first, prove after, for everything that's looked at"; the inbox's SHOW_FIRST.md, 6) what alone holds a look stage's session
NEVER_PUT_OFF = ("a crash", "a lost save", "a secret given away", "a puzzle that cannot be solved")
NOT_A_LOOK = re.compile(r"^(native/core/|tools/|data/sources\.json)")
# (the Judge, 2026-12-31, fixed before the first read) what the trial is held to on 2027-01-09
BEFORE_PER_PCT, BEFORE_REPAIRS = 1.62, (7, 83)
OLD_DAYS, OLD_MOST, RED_MOST_H, REPAIR_H = 2, 10, 12, 48
READS, LEDGER = "landed.jsonl", "landed_findings.jsonl"


def at(name):
    return os.path.join(G.folder(), name)


class Locked:
    def __init__(self, name, wait=True):
        self.name, self.how = name, fcntl.LOCK_EX | (0 if wait else fcntl.LOCK_NB)

    def __enter__(self):
        os.makedirs(G.folder(), exist_ok=True)
        self.f = open(at(self.name), "w")
        try:
            fcntl.flock(self.f, self.how)
        except OSError:
            self.f.close()
            raise
        return self

    def __exit__(self, *_):
        self.f.close()


# ---- what is due

def start():
    """When main stopped asking for a review before a landing (Stage 1786): what landed from then on is read here. None: it still asks."""
    got = G.git("log", G.MAIN, "--first-parent", "-m", f"-S{OFF}", "--format=%ct", "--", G.REQUIRED).split()
    return float(got[-1]) if got and not G.rules("required.json").get("before_landing", True) else None


def ask_github(workflow):
    import ci
    return json.loads(ci.gh("run", "list", "--workflow", workflow, "--branch", "main", "--limit", "20", "--json", "status,conclusion,headSha,createdAt"))


def reported(runs_of=ask_github):
    """The newest commit of main that both its full run and verify-main have finished on, or on one after it; "" where there is none."""
    tips = []
    for workflow in WORKFLOWS:
        done = [r for r in runs_of(workflow) if r.get("status") == "completed" and r.get("conclusion") in REPORTED]
        if not done:
            return ""
        tips.append(max(done, key=lambda r: r["createdAt"])["headSha"])
    return tips[0] if G.under(tips[0], tips[1]) else tips[1]


def reached(r):
    """(Stage 1871) Whether the read R came to the model, and so counts as a try: the week's usage spent, a login lost or no network says nothing of the stage."""
    return bool(r.get("cost_usd") or r.get("slow"))


def unread(since, tip, reads):
    """The landings from SINCE on that main at TIP holds and no read has answered for, the oldest first: ([to read], [given up])."""
    done = {s for r in reads if "failed" not in r for s in r["shas"]}
    again = {r["stage"]: r["at"] for r in A.lines(at(LEDGER)) if r.get("note") == "again"}
    tried = [s for r in reads if "failed" in r and reached(r) for s, n in zip(r["shas"], r["stages"]) if r["at"] > again.get(n, 0)]
    left = [x for x in reversed(A.landings(since)) if x["at"] >= since and x["sha"] not in done and G.under(x["sha"], tip)]
    return [x for x in left if tried.count(x["sha"]) < TRIES], [x for x in left if tried.count(x["sha"]) >= TRIES]


def owner_of(n, asks):
    """The session that asked for stage N's sign-off, by name; "Watch", who finds its owner, where that is not known."""
    e = next((e for e in reversed(asks) if e.get("stage") == n and e.get("kind") == "signoff" and (e.get("author") or {}).get("name")), None)
    return e["author"]["name"] if e else "Watch"


def is_look(x, asks):
    """Whether the landing X was asked as a look stage (its SUMMARY begins `LOOK:`) and is one: nothing of the kernel, the gates' tools or the sourced data in it."""
    e = next((e for e in reversed(asks) if e.get("stage") == x["n"] and e.get("kind") == "signoff"), None)
    return bool(e) and str(e.get("summary") or "").lstrip().startswith("LOOK:") and not any(
        NOT_A_LOOK.match(f) for f in G.git("diff", "--name-only", "--no-renames", f"{x['sha']}^1", x["sha"]).splitlines())


def groups(lands, asks, routing):
    """LANDS as they are read: [(owner, [landing])], a session's together, no more in one than can be read well."""
    by, out = {}, []
    for x in lands:
        by.setdefault(owner_of(x["n"], asks), []).append(x)
    for who, theirs in by.items():
        part, lines = [], 0
        for x in theirs:
            n = G.lines_of(f"{x['sha']}^1", x["sha"], routing)
            if part and (len(part) >= STAGES_MOST or lines + n > LINES_MOST):
                out.append((who, part))
                part, lines = [], 0
            part.append(x)
            lines += n
        out.append((who, part))
    return out


# ---- the ledger

def claims():
    import peers
    return peers.read_json(peers.path("claims.json"), [])


def ledger(claimed=None, lands=None):
    """{id: finding}, each with what became of it: `refuted`, or `mended_at` and `mended_by`: the landing of the stage claimed for its
    repair (make claim REPAIR=ID), or one said by hand."""
    out = {}
    for r in A.lines(at(LEDGER)):
        if "id" in r:
            out[r["id"]] = dict(r)
        elif r.get("ref") in out:
            out[r["ref"]].update({k: v for k, v in r.items() if k not in ("ref", "at", "by")})
    repairs = {c["n"]: c["repairs"] for c in (claims() if claimed is None else claimed) if c.get("repairs")}
    if repairs and out:
        landed = {x["n"]: x["at"] for x in (A.landings(min(f["at"] for f in out.values())) if lands is None else lands)}
        for n, ids in sorted(repairs.items()):
            for i in ids:
                if n in landed and i in out and landed[n] > out[i]["at"]:
                    out[i].setdefault("mended_at", landed[n])
                    out[i].setdefault("mended_by", n)
    return out


def is_open(f):
    return "refuted" not in f and "mended_at" not in f


def open_blockers(names, found=None):
    """The open blockers of the owners NAMES."""
    return [f for f in (ledger() if found is None else found).values() if f["severity"] == "blocker" and is_open(f) and f["owner"] in names]


def refuses_claim(names, repairs=(), tooling=False, found=None):
    """Why a session known by NAMES gets no new stage number now; "" where it does. A repair passes, and a stage of tools."""
    found = ledger() if found is None else found
    if unknown := [i for i in repairs if i not in found or not is_open(found[i])]:
        return f"no open finding {', '.join(unknown)}: make review-landed SHOW=1 lists them"
    mine = open_blockers(names, found)
    if tooling or not mine or any(f["id"] in repairs for f in mine):
        return ""
    return ("a blocker found in what you landed is open, and repairs come first (the user, 2026-12-31):\n"
            + "\n".join("  " + told(f) for f in mine)
            + f"\nmake claim REPAIR={mine[0]['id']} TOPIC='...' gives its repair a number. Is it no fault? Tell Watch why. A stage of tools alone: KIND=tooling")


def told(f):
    fate = (f"; refuted: {f['refuted']}" if "refuted" in f else f"; mended by Stage {f['mended_by']}" if "mended_at" in f else "")
    return f"{f['id']} {f['severity']}{' of a look (holds nobody)' if f.get('look') else ''}, Stage {f['stage']}, {f['owner']}'s, {f['file']}:{f['line']}: {f['text']}{fate}"


def add(rows):
    """ROWS, findings, into the ledger, each with its id."""
    with Locked("landed_findings.lock"):
        n = max([int(r["id"][1:]) for r in A.lines(at(LEDGER)) if "id" in r], default=0)
        rows = [{"id": f"F{n + k}", **r} for k, r in enumerate(rows, 1)]
        for r in rows:
            A.keep(LEDGER, r)
    return rows


def say_of(i, by, **fate):
    if i not in ledger():
        raise ValueError(f"no finding {i}")
    with Locked("landed_findings.lock"):
        A.keep(LEDGER, {"ref": i, "at": time.time(), "by": by, **fate})


# ---- a read

def schema():
    out = copy.deepcopy(G.SCHEMA)
    item = out["properties"]["findings"]["items"]
    item["properties"]["stage"] = {"type": "integer"}
    item["properties"]["never_put_off"] = {"type": "string", "enum": ["", *NEVER_PUT_OFF]}
    item["required"] = [*item["required"], "stage", "never_put_off"]
    return out


def message(lands, who, tip, tree, routing, asks, mends):
    """What the reviewer is given: a list of stages in place of one. (the text, the ids of the questions the user answered in it)"""
    out = [f"These {len(lands)} stages, all of one session, have LANDED on main without a review: " + ", ".join(f"Stage {x['n']}" for x in lands)
           + f". Nothing waits for you: your findings become repairs. This directory is main at {tip}, with all of them in it and other sessions' stages between and "
           "after them. Read them as you would one stage before its landing, and also for what they do to each other. Report only what still stands in this directory, with the file "
           "and line it has here, and give each finding the number of its stage in `stage`. \"blocker\" now means: to be mended before the session builds anything new. "
           "At most ten findings a stage.",
           f"In each finding `never_put_off` says which of these it is, if any: {', '.join(NEVER_PUT_OFF)}; else \"\".",
           "Each line of a test that these stages changed or took out was listed by a program and ruled on by the Judge before the landing, so `judged` is an empty list. "
           "That program does not see a new line that makes an old check always true, a helper outside the tests' folders that judges less, or a tolerance in a data file. Look for those: such a one is a blocker."]
    diffs, ids = [], set()
    for x in lands:
        base, sha = G.git("rev-parse", f"{x['sha']}^1"), x["sha"]
        files = [f for f in G.git("diff", "--name-only", "--no-renames", base, sha).splitlines() if f]
        read = G.read_of(base, sha, routing)
        papers = [f for f in files if re.match(r"docs/TDD_\d+", f) and os.path.exists(os.path.join(tree, f))]
        given, theirs = S.words(x["n"], tree, papers, asks)
        ids |= theirs
        part = [f"# Stage {x['n']}, landed as {sha}: {x['subject']}", "Files changed:\n" + G.git("diff", "--stat=160", "--no-renames", base, sha)]
        if papers:
            part.append("Its own account of itself: " + ", ".join(papers) + ". Hold it to the code; do not take its word.")
        if is_look(x, asks):
            part.append("This is a look stage: shown first, proved after, by the user's word. That it lacks new tests, a design document or exactness is meant. "
                        f"Its blockers are {', '.join(NEVER_PUT_OFF)}, and nothing else.")
        for f in mends.get(x["n"], []):
            part.append(f"It says it mends this finding of an earlier review. If it does not, that is a blocker of Stage {x['n']}: {f['file']}:{f['line']}: {f['text']}")
        out.append("\n\n".join([*part, *([given] if given else [])]))
        diffs.append((x["n"], G.git("diff", "--no-renames", base, sha, "--", *read) if read else ""))
    inline = sum(len(d) for _, d in diffs) <= G.INLINE_MOST
    for n, diff in diffs:
        if inline:
            out.append(f"The diff of Stage {n}:\n<diff>\n{diff}\n</diff>")
        else:
            with open(os.path.join(tree, f"LANDED_{n}.patch"), "w", encoding="utf-8") as f:
                f.write(diff)
            out.append(f"The diff of Stage {n} is LANDED_{n}.patch in this directory, {len(diff.splitlines())} lines: read it whole.")
    return "\n\n".join(out), ids


def ask_model(route, system, text, tree):
    command = G.command(route, system)
    command[command.index("--json-schema") + 1] = json.dumps(schema())
    r = subprocess.run(command, cwd=tree, input=text, capture_output=True, text=True, env=G.clean_env(), timeout=G.RUN_MOST_S)
    try:
        return json.loads(r.stdout)
    except ValueError:
        return {"is_error": True, "subtype": f"ended {r.returncode}: {(r.stderr or r.stdout).strip()[-200:]}"}


def read_one(who, lands, tip, routing, texts, asks, mends, ask):
    """One session's LANDS read on main at TIP: (its row, its findings as the ledger keeps them)."""
    route, version = routing["routes"][ROUTE], max(texts, key=lambda v: int(v[1:]))
    tree = at(f"tree-landed-{tip[:9]}-{os.getpid()}")
    row = {"at": time.time(), "tip": tip, "owner": who, "stages": [x["n"] for x in lands], "shas": [x["sha"] for x in lands], "model": route["model"],
           "effort": route["effort"], "prompt": version, "cost_usd": 0}
    try:
        G.git("worktree", "add", "-q", "--detach", tree, tip)
        text, ids = message(lands, who, tip, tree, routing, asks, mends)
        got = ask(route, texts[version][1], text, tree)
        row["cost_usd"], said = got.get("total_cost_usd") or 0, got.get("structured_output")
        if got.get("is_error") or not isinstance(said, dict) or route["model"] not in (got.get("modelUsage") or {}):
            return {**row, "failed": str(got.get("subtype") or "no answer")[:300]}, []
        found, looks = [], {x["n"] for x in lands if is_look(x, asks)}
        for f in said["findings"]:
            f = S.by_the_users_word(f, ids)
            n = f["stage"] if f["stage"] in row["stages"] else row["stages"][-1]
            if n in looks:  # (what is never put off holds its session whatever the reviewer called it; the rest is kept, and holds nobody)
                f = {**f, "severity": "blocker"} if f.get("never_put_off") else {**f, "look": True, "severity": "major" if f["severity"] == "blocker" else f["severity"]}
            found.append({**f, "at": time.time(), "stage": n, "owner": who, "tip": tip})
        return {**row, "summary": said["summary"]}, found
    except (G.Unknown, OSError, subprocess.TimeoutExpired) as e:
        return {**row, "failed": str(e)[:300], **({"slow": True} if isinstance(e, subprocess.TimeoutExpired) else {})}, []
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", tree], cwd=G.REPO, capture_output=True)
        shutil.rmtree(tree, ignore_errors=True)


def tell(who, what):
    """A row of the error ledger for WHO: Watch passes it on, with the evidence, as any other."""
    r = subprocess.run([sys.executable, "-I", os.path.join(os.path.dirname(os.path.abspath(__file__)), "errors.py"), "report", what[:900], who], cwd=G.REPO, capture_output=True, text=True)
    if r.returncode:
        print(f"!! review-landed: {who} could not be told (errors.py: {r.stderr.strip()[-200:]}): {what}", file=sys.stderr)


def run(ask=ask_model, say=tell, runs_of=ask_github, now=None):
    now = time.time() if now is None else now
    try:
        with Locked("landed.lock", wait=False):
            reads = A.lines(at(READS))
            if reads and now - reads[-1]["at"] < EVERY_H * 3600:
                print(f"review-landed: the last round was {(now - reads[-1]['at']) / 3600:.1f} h ago, one in {EVERY_H} h at most")
                return 0
            G.git("fetch", "-q", "origin", "main", ok=(0, 1, 128))
            since = start()
            tip = reported(runs_of) if since else ""
            if not tip:
                print("review-landed: " + ("main's runs have not both reported" if since else "stages are still reviewed before they land"))
                return 0
            lands, given_up = unread(since, tip, reads)
            routing, texts, asks, usd = G.rules("routing.json"), G.prompts(), A.requests(), 0.0
            before = ledger()
            mends = {c["n"]: [before[i] for i in c["repairs"] if i in before] for c in claims() if c.get("repairs")}
            for who, theirs in groups(lands, asks, routing):
                if usd >= ROUND_USD:
                    print("review-landed: the round's dollars are spent; the rest waits for the next")
                    break
                row, found = read_one(who, theirs, tip, routing, texts, asks, mends, ask)
                usd += row["cost_usd"]
                found = add(found)
                A.keep(READS, {**row, "findings": [f["id"] for f in found]})
                was_given, given_up = given_up, unread(since, tip, A.lines(at(READS)))[1]
                if {x["sha"] for x in given_up} - {x["sha"] for x in was_given}:
                    say("Watch", f"the review after landing gave no answer {TRIES} times for Stage {', '.join(map(str, row['stages']))}: {row['failed']}. They stay unread until: review_landed.py again STAGE")
                if "failed" in row and not reached(row):
                    print(f"review-landed: the model was not reached ({row['failed']}): no try of these stages, and the round ends")
                    break
                if grave := [f for f in found if f["severity"] != "minor" and not f.get("look")]:
                    grave.sort(key=lambda f: G.SEVERITIES.index(f["severity"]))
                    say(who, f"the review after landing of {who}'s stages found {', '.join(f['id'] + ' ' + f['severity'] for f in grave)} (make review-landed SHOW=1): "
                        + "; ".join(f"{f['file']}:{f['line']} {f['text'][:200]}" for f in grave))
            print("review-landed: " + line(now))
    except BlockingIOError:
        print("review-landed: one is running")
    return 0


# ---- what it says

def blocks():
    """The blockers by the stage that landed them, as the audit's own blocks are, for its word on each."""
    said, reads, out = {o["sha"]: o for o in A.lines(at("outcomes.jsonl"))}, A.lines(at(READS)), []
    found = [f for f in ledger().values() if f["severity"] == "blocker"]
    for r in reads:
        for n, sha in zip(r["stages"], r["shas"]) if "failed" not in r else ():
            if mine := [f for f in found if f["id"] in r["findings"] and f["stage"] == n]:
                o = said.get(sha)
                out.append({"sha": sha, "branch": f"stage-{n}", "at": r["at"], "route": "read after its land", "model": r["model"], "cost_usd": r["cost_usd"] / len(r["stages"]),
                            "blockers": [{k: f[k] for k in ("category", "file", "line", "text")} for f in mine], **({"outcome": o["outcome"], "why": o["why"]} if o else {})})
    return out


def line(now=None):
    now = time.time() if now is None else now
    reads, found = A.lines(at(READS)), [f for f in ledger().values()]
    left = [f for f in found if is_open(f)]
    count = lambda s: sum(f["severity"] == s for f in left)
    return (f"the review after landing: {sum(len(r['stages']) for r in reads if 'failed' not in r)} stages read for ${sum(r['cost_usd'] for r in reads):.2f}; open: {count('blocker')} blockers, {count('major')} majors, "
            f"{count('minor')} minors; {sum('mended_at' in f for f in found)} mended, {sum('refuted' in f for f in found)} refuted"
            + (f"; the last round {(now - reads[-1]['at']) / 3600:.1f} h ago" if reads else ""))


def show(every=False):
    for f in sorted(ledger().values(), key=lambda f: (G.SEVERITIES.index(f["severity"]), f["at"])):
        if every or is_open(f):
            print(told(f) + f" (found {time.strftime('%m-%d %H:%M', time.gmtime(f['at']))} UTC)")
    print(line())
    return 0


def figures(now, since, lands, found, notes, per_pct=""):
    """The trial's figures as they stand: [(what, the figure, the stop or what it was before, whether it stops the trial)]."""
    game = [x for x in lands if x["kind"] == "game" and x["at"] >= since]
    named = {int(r[1]): [int(h) for h in re.findall(r"\(\+(\d+)h\)", r[3])] for r in (r.split("\t") for r in A.R.fixes(lands, A.head_of, {}).splitlines()[1:])}
    whole = [x for x in game if now - x["at"] >= REPAIR_H * 3600]
    needed = [x for x in whole if any(h <= REPAIR_H for h in named.get(x["n"], []))]
    grave = [f for f in found if f["severity"] != "minor" and not f.get("look")]
    old = [f for f in grave if is_open(f) and now - f["at"] > OLD_DAYS * 86400]
    soon = [f for f in grave if "mended_at" in f and f["mended_at"] - f["at"] <= REPAIR_H * 3600]
    red, saves = sum(n["hours"] for n in notes if n["note"] == "red"), [n for n in notes if n["note"] == "save"]
    return [("new game stages per % of the week", per_pct or "not known", f"{BEFORE_PER_PCT} with reviews", False),
            (f"game stages a fix named within {REPAIR_H} h", f"{len(needed)} of {len(whole)}", "{} of {} with reviews".format(*BEFORE_REPAIRS), False),
            (f"blockers and majors mended within {REPAIR_H} h", f"{len(soon)} of {len(grave)}", "", False),
            (f"blockers and majors open over {OLD_DAYS} days", str(len(old)), f"over {OLD_MOST}: stop", len(old) > OLD_MOST),
            ("hours main was red by a landed fault (noted by hand)", f"{red:g}", f"over {RED_MOST_H}: stop", red > RED_MOST_H),
            ("saves lost by one (noted by hand)", str(len(saves)), "any: stop", bool(saves))]


def numbers():
    now, since = time.time(), start()
    if since is None:
        print("review-landed: stages are still reviewed before they land")
        return 0
    try:
        with open(os.path.join(A.inbox_root(), "efficiency.log"), encoding="utf-8") as f:
            got = re.findall(r"([\d.]+) non-fix\) \| (\d\d-\d\d \d\d:\d\d)", f.read())
    except OSError:
        got = []
    per = f"{got[-1][0]} (the week to {got[-1][1]})" if got else ""
    found = ledger()
    for what, figure, against, stops in figures(now, since, A.landings(since), found.values(), [r for r in A.lines(at(LEDGER)) if "note" in r], per):
        print(f"{'!! ' if stops else ''}{what}: {figure}" + (f" ({against})" if against else ""))
    print(line(now))
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        import review_landed_test
        return review_landed_test.self_test()
    if argv[:1] == ["run"]:
        return run()
    if argv[:1] == ["show"]:
        return show("--all" in argv)
    if argv[:1] == ["numbers"]:
        return numbers()
    import review_rulings
    who = review_rulings.caller()["name"]
    try:
        if argv[:1] == ["refute"] and len(argv) == 3:
            if who not in RULERS or len(argv[2]) < 20:
                raise ValueError(f"a finding is refuted by {' or '.join(RULERS)} (this is {who or 'a session not known'}), with why in 20 letters or more")
            say_of(argv[1], who, refuted=argv[2])
        elif argv[0] in ("mended", "own", "again") and who not in RULERS:
            raise ValueError(f"said by {' or '.join(RULERS)} alone (this is {who or 'a session not known'}): tell Watch which, and why")
        elif argv[:1] == ["again"] and len(argv) == 2:
            A.keep(LEDGER, {"note": "again", "at": time.time(), "by": who, "stage": int(argv[1])})
        elif argv[:1] == ["mended"] and len(argv) == 3:
            x = next((x for x in A.landings(start() or 0) if str(x["n"]) == argv[2]), None)
            if x is None:
                raise ValueError(f"Stage {argv[2]} is not on main")
            if (f := ledger().get(argv[1])) and x["at"] <= f["at"]:
                raise ValueError(f"Stage {argv[2]} landed before {argv[1]} was found: it mends nothing of it")
            say_of(argv[1], who, mended_at=x["at"], mended_by=x["n"])
        elif argv[:1] == ["own"] and len(argv) == 3:
            say_of(argv[1], who, owner=argv[2])
        elif argv[:1] == ["red"] and len(argv) == 4:
            A.keep(LEDGER, {"note": "red", "at": time.time(), "by": who, "stage": int(argv[1]), "hours": float(argv[2]), "why": argv[3]})
        elif argv[:1] == ["save"] and len(argv) == 3:
            A.keep(LEDGER, {"note": "save", "at": time.time(), "by": who, "stage": int(argv[1]), "why": argv[2]})
        else:
            print(__doc__)
            return 2
    except ValueError as e:
        print(f"review-landed: {e}", file=sys.stderr)
        return 1
    print("review-landed: kept")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
