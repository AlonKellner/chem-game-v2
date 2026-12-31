"""What the daily audit reads of the whole setup, as figures and never as transcripts (Stage 1702, docs/TDD_1702_THE_WIDER_AUDIT.md):
tables made from records that are kept already. Each of TABLES gives a text; one whose record is not there gives "" and is named
as missing in AUDIT/README.md. It has no way to evaluation/sealed: it names every place it reads.

  python3 -I tools/audit_records.py DIR    # the tables as they stand now, written into DIR
"""
import collections
import getpass
import glob
import json
import os
import re
import statistics
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import review_rulings  # noqa: E402

DAY = 86400
TEMPLATES = ("fresh_start.sh", "resume_all.sh", "wake.sh", "front_wake.sh")  # the prompts a session is started or woken with
PROMPTS = ("CLAUDE.md", "docs/SESSIONS.md", "docs/WORKFLOW.md", "docs/INBOX_SESSION.md", "tools/review/*.md")
MISSING = ("CI's runner-minutes outside the trains' full gates (kept until 2026-12-24 only)", "how long a playtest sat and what it tried without a finding",
           "the machine's load and memory over time (the slots keep a job's peak alone)", "what a fresh start or a compaction lost and had to be found again",
           "the user's own time", "a session's dollars for a stage's rework apart from its other work meanwhile, and for stages not landed (trend.tsv has only: spent in sessions that landed nothing that day)")


def entries(path):
    out = []
    try:
        for row in open(path, encoding="utf-8"):
            try:
                out.append(json.loads(row))
            except ValueError:
                pass
    except OSError:
        pass
    return out


def read(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


def day(t):
    return time.strftime("%m-%d", time.gmtime(t))


def table(head, rows):
    return "\n".join("\t".join(map(str, r)) for r in [head, *rows]) + "\n" if rows else ""


def clean(text, names=()):
    """TEXT with no address of a person's and none of the machine's user's NAMES in it."""
    text = re.sub(r"[\w.+-]+@[\w-]+(\.[\w-]+)+", "(an address)", text.replace(os.path.expanduser("~"), "~"))
    for n in names:
        text = re.sub(re.escape(n), "(the user)", text, flags=re.I)
    return text


def names():
    """The machine's user's names: the login's, and git's, as one word too (a repository's owner)."""
    said = subprocess.run(["git", "config", "user.name"], capture_output=True, text=True).stdout.strip()
    return [n for n in dict.fromkeys([said, said.replace(" ", ""), getpass.getuser()]) if len(n) > 3]


def fixes(lands, said_of, alarms):
    """Each game landing of LANDS (newest first) and the fixes landed after it that name it, in their title or in the head of their
    own document (SAID_OF(landing)); ALARMS {stage: request} of main's failures laid to it."""
    stages = lambda text: {int(n) for m in re.finditer(r"\bStages? \d{3,4}(?:(?:, and |, | and )\d{3,4})*|\b\d{3,4}'s\b", text) for n in re.findall(r"\d+", m[0])}
    named = {f["n"]: stages(said_of(f)) for f in lands if f["kind"] == "fix"}
    rows = []
    for x in lands:
        if x["kind"] == "game":
            after = [f for f in lands if f["n"] in named and f["at"] > x["at"] and x["n"] in named[f["n"]]]
            rows.append((day(x["at"]), x["n"], len(after), " ".join(f"{f['n']}(+{(f['at'] - x['at']) / 3600:.0f}h)" for f in reversed(after)), alarms.get(x["n"], ""), x["subject"][:120]))
    return table(("landed", "stage", "fixes that name it", "which, hours after", "alarm of main (request)", "what"), rows)


def sessions(root):
    """The planner's own report: dollars, context, compactions, fresh starts, landings a session."""
    path = os.path.join(root, "sessions_plan.py")
    if not os.path.exists(path):
        return ""
    try:
        return subprocess.run([sys.executable, "-I", path, "--detail"], capture_output=True, text=True, timeout=120).stdout
    except subprocess.TimeoutExpired:
        return ""


def gates(cache, now, days=7):
    """The trains' full gates by day and kind of job: runs, runner-minutes, minutes waited."""
    by = collections.defaultdict(list)
    for p in glob.glob(os.path.join(cache, "ci_usage", "cost-*.json")):
        r = read(p)
        if r and os.path.getmtime(p) > now - days * DAY:
            by[str(r.get("at"))[5:10]].append(r)
    kinds = sorted({k for rs in by.values() for r in rs for k in r.get("by_kind", {})})
    return table(("day", "gates", "not green", "wall min (median)", "runner min", "waited min", *(f"{k} min" for k in kinds)),
                 [(d, len(rs), sum(r.get("conclusion") != "success" for r in rs), round(statistics.median(r.get("wall_min") or 0 for r in rs), 1),
                   round(sum(r.get("runner_min") or 0 for r in rs)), round(sum(r.get("waited_min") or 0 for r in rs)),
                   *(round(sum(r.get("by_kind", {}).get(k, 0) for r in rs)) for k in kinds)) for d, rs in sorted(by.items())])


def failures(cache, now, days=3, most=40):
    """The tests that failed in most of CI's runs."""
    count, last, runs = collections.Counter(), {}, 0
    for p in glob.glob(os.path.join(cache, "ci_failures", "*.json")):
        at = os.path.getmtime(p)
        got = read(p) if at > now - days * DAY else None
        if not got:
            continue
        runs += 1
        for e in {e for es in (got.get("entries") or {}).values() if isinstance(es, list) for e in es}:
            count[e] += 1
            last[e] = max(at, last.get(e, 0))
    return table((f"test (of {runs} runs read in {days} days)", "runs it failed", "last"), [(e, n, day(last[e])) for e, n in count.most_common(most)])


def slots(cache, now, days=3):
    """This machine's runs by day and kind: waits, time, refusals (rc 75), the largest job's memory."""
    by = collections.defaultdict(list)
    for e in entries(os.path.join(cache, "slots", "history.jsonl")):
        if e.get("at", 0) > now - days * DAY:
            by[day(e["at"]), str(e.get("kind"))].append(e)
    rows = []
    for (d, kind), es in sorted(by.items()):
        went = sorted(e.get("wait_s") or 0 for e in es if e.get("rc") != 75)
        rows.append((d, kind, len(went), sum(e.get("rc") == 75 for e in es), sum(e.get("rc") not in (0, 75) for e in es), round(statistics.median(went)) if went else "",
                     round(went[-(-9 * len(went) // 10) - 1]) if went else "", round(sum(went) / 3600, 1), round(sum(e.get("run_s") or 0 for e in es) / 3600, 1),
                     max((e.get("peak_gb") or 0 for e in es), default=0)))
    return table(("day", "kind", "run", "refused", "failed", "wait s, median", "wait s, 9 of 10 under", "waited h", "ran h", "peak GB"), rows)


def alarms(cache, now, days=7):
    """The error ledger by kind: how many, how long to an owner and to its end, how many stand."""
    by = collections.defaultdict(list)
    kept = read(os.path.join(cache, "errors", "ledger.json")) or {}
    kept = kept.get("open", {}) if isinstance(kept, dict) else {}
    for e in entries(os.path.join(cache, "errors", "closed.jsonl")) + [dict(e, key=k) for k, e in kept.items() if isinstance(e, dict)]:
        if not e.get("fixed") or e["fixed"] > now - days * DAY:
            by[e.get("kind") or e["key"].split(":")[0]].append(e)
    hours = lambda es, a, b: (lambda xs: round(statistics.median(xs), 1) if xs else "")([max(0, e[b] - e[a]) / 3600 for e in es if e.get(a) and e.get(b)])
    return table(("kind", "ended", "standing", "h to an owner, median", "h to its end, median"),
                 [(k, sum(bool(e.get("fixed")) for e in es), sum(not e.get("fixed") for e in es), hours(es, "seen", "told"), hours(es, "at", "fixed"))
                  for k, es in sorted(by.items(), key=lambda kv: -len(kv[1]))])


def playtest(asks, lands):
    """The sign-off requests whose first words name Playtest: what it found, and whether that landed."""
    at = {x["n"]: x["at"] for x in lands}
    return table(("asked", "request", "stage", "landed", "first words"),
                 [(day(e.get("at") or 0), e["id"], e.get("stage") or "", day(at[e["stage"]]) if e.get("stage") in at else "", " ".join(e["summary"].split())[:260])
                  for e in asks if e.get("kind", "signoff") == "signoff" and "playtest" in (e.get("summary") or "")[:300].lower()])


def prompts(root, tree, projects):
    """What a session reads before its work, by size."""
    rows = [(os.path.relpath(p, tree), os.path.getsize(p)) for pat in PROMPTS for p in sorted(glob.glob(os.path.join(tree, pat)))]
    rows += [("inbox/" + os.path.relpath(p, root), os.path.getsize(p)) for pat in (*TEMPLATES, "prompts/*.txt", "resume_notes/*.txt", "handovers/*.md")
             for p in sorted(glob.glob(os.path.join(root, pat))) if not re.search(r"\.(\d{4}-\d{4}|prev)\.md$", p)]
    rows += [("a session's memory index, MEMORY.md", os.path.getsize(p)) for p in glob.glob(os.path.join(projects, "*chem-game-v2", "memory", "MEMORY.md"))]
    return table(("file", "bytes (about 4 a token)"), rows)


TABLES = {
    "fixes.tsv": "14 days' game landings, each with the fixes landed after it that name it: the least there were, a fix that names no stage is in landings.tsv alone",
    "sessions.txt": "sessions_plan.py --detail: each session's dollars, context, compactions, fresh starts and landings over 24 and 72 h, and the plan it makes of them",
    "ci_gates.tsv": "7 days of the trains' full gates: runs, runner-minutes by kind of job, waits", "ci_failures.tsv": "the tests that failed in most of CI's runs, 3 days",
    "slots.tsv": "this machine, 3 days: runs, waits and refusals by kind (tools/slots.py)", "alarms.tsv": "the error ledger, 7 days, by kind (tools/errors.py)",
    "no_less.txt": "7 days' rulings of the Judge that a test moved or reworded judges no less than before (tools/review_rulings.py): what stood, what stands, the reason",
    "stricter.txt": "7 days' rulings of the Judge that a test was made tighter (Stage 1786), with the old and the new figure: read three at most against the code, and put one that is looser in any respect under no_less as not holding",
    "reasonable.txt": "7 days' rulings of the Judge that a test may judge less, being plainly reasonable (Stage 1788; the user, 2026-12-31): read five at most against the code, and put one that a player or the science would miss, or that is not plain, under no_less as not holding",
    "playtest.tsv": "the sign-off requests that say they come of Playtest's findings, all that are kept", "prompts.tsv": "the sizes of what a session reads before its work: prompts, rules, handovers, memory"}


def make(name, root, tree, projects, lands, asks, broke, said_of, now):
    cache = os.path.dirname(root)
    return {"fixes.tsv": lambda: fixes(lands, said_of, broke), "sessions.txt": lambda: sessions(root), "ci_gates.tsv": lambda: gates(cache, now),
            "ci_failures.tsv": lambda: failures(cache, now), "slots.tsv": lambda: slots(cache, now), "alarms.tsv": lambda: alarms(cache, now),
            "no_less.txt": lambda: "".join(review_rulings.no_less(now - 7 * DAY, now)),
            "stricter.txt": lambda: "".join(review_rulings.no_less(now - 7 * DAY, now, "stricter")),
            "reasonable.txt": lambda: "".join(review_rulings.no_less(now - 7 * DAY, now, "reasonable")),
            "playtest.tsv": lambda: playtest(asks, lands), "prompts.tsv": lambda: prompts(root, tree, projects)}[name]()


def write(folder, root, tree, projects, lands, asks, broke, said_of, now):
    """Every table into FOLDER; those that failed or have nothing: {name: why}. A table never stops the audit."""
    without, own = {}, names()
    for name in TABLES:
        try:
            text = make(name, root, tree, projects, lands, asks, broke, said_of, now)
        except Exception as e:  # (a record whose form changed is one table less, said so, not a day without an audit)
            text, without[name] = "", f"it could not be made: {type(e).__name__}: {e}"
        if text:
            with open(os.path.join(folder, name), "w", encoding="utf-8") as f:
                f.write(clean(text, own))
        else:
            without.setdefault(name, "nothing kept")
    os.makedirs(os.path.join(folder, "prompts"), exist_ok=True)
    for name in TEMPLATES:
        if os.path.exists(os.path.join(root, name)):
            with open(os.path.join(folder, "prompts", name), "w", encoding="utf-8") as f:
                f.write(clean(open(os.path.join(root, name), encoding="utf-8").read(), own))
    return without


if __name__ == "__main__":
    import review_audit as A
    os.makedirs(sys.argv[1], exist_ok=True)
    t = time.time()
    print(write(sys.argv[1], A.inbox_root(), A.G.ROOT, A.G.PROJECTS, A.landings(t - 14 * DAY), A.requests(), A.broke(A.requests(), 0), A.head_of, t))
