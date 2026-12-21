#!/usr/bin/env python3
"""(Stage 657, docs/TDD_657_SM1_ROWS_ATTRIBUTED.md; the inbox's q97 (c), 2026-12-21) The rows a red daily walk found
new or worse (SM1, tools/smooth_record.py), each attributed to the land that made it, on GitHub's runners
(smooth-blame.yml, after smooth.yml failed): before, smooth.yml was red six runs of six from 12-16 and nobody owned a
row until a session walked main and bisected by hand.

  - **plan**: the failed walk's rows more than the record at its commit (the bad one); for each, the walks before it
    (their artifacts, kept seven days) read back until one where it was not (its good commit; none kept: told so). Only
    the artifacts are read: no walk is made.
  - **bisect** (one experiment a job): the first-parent commits from its rows' good commits to the bad one, searched at
    once for all its rows (a probe is a commit built and the experiment walked there, judged against the bad commit's
    record), each row to the first commit that has it: a stage's merge ("Merge Stage N"), or a train's own commit.
    A probe that does not build or walk is skipped (git bisect's skip).
  - **collect**: every experiment's rows together (blame.json, the step summary). tools/alarms.py reads the newest and
    puts each owner's rows to the Inbox as an alarm (Stage 628).

  smooth_blame.py plan [--run RUN] [--ids A,B] [--out plan.json]   # (no run: main's newest failed walk)
  smooth_blame.py bisect --plan plan.json --id ID [--out OUT.json] [--build DIR]
  smooth_blame.py collect --plan plan.json OUT.json... [--out blame.json] [--summary FILE]
  smooth_blame.py --self-test
"""
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import smooth_record  # noqa: E402  (loaded before any checkout: a probe's commit has its own tools/)

RUNS_BACK = 10  # the walks read back at most (their artifacts are kept seven days; one walk a day)
WALK_S = 3000  # smooth.yml's limit on one experiment's walk


def git(*args, cwd=ROOT, check=True):
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    if check and r.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip()


def gh_json(*args):
    return json.loads(subprocess.run(["gh", *args], capture_output=True, text=True, check=True).stdout or "null")


def repo():
    return os.environ.get("GITHUB_REPOSITORY") or gh_json("repo", "view", "--json", "nameWithOwner")["nameWithOwner"]


def key_of(r):
    return f"{r['step']}|{r['thing']}"


def flagged(halves, kept):
    """The rows of an experiment's walk (HALVES) more than the record KEPT: {key: kind}; None where the walk is no
    judgement (not played to its end, no picture seen)."""
    if not halves or any(not w.get("played") or not w.get("shown") for w in halves):
        return None
    return {key_of(r): kind for kind, r, _ in smooth_record.more_rows(smooth_record.record_of(halves), kept)}


def walks_by_id(paths):
    """{experiment: its halves} from walk files."""
    out = {}
    for p in paths:
        try:
            for w in smooth_record.walks(p):
                out.setdefault(w["id"], []).append(w)
        except (OSError, ValueError, KeyError):
            continue
    return out


def record_at(sha, name):
    try:
        return json.loads(git("show", f"{sha}:bench/smooth/{name}.json"))
    except (RuntimeError, ValueError):
        return None


def run_walks(run, dest):
    """A smooth.yml run's walk files (its artifacts walks-K), downloaded into DEST: their paths ([] where gone)."""
    try:
        arts = gh_json("api", f"repos/{repo()}/actions/runs/{run}/artifacts?per_page=50")["artifacts"]
    except (subprocess.CalledProcessError, ValueError, KeyError, TypeError):
        return []
    paths = []
    for a in arts:
        if not a["name"].startswith("walks-") or a.get("expired"):
            continue
        d = os.path.join(dest, str(run), a["name"])
        if subprocess.run(["gh", "run", "download", str(run), "-R", repo(), "-n", a["name"], "-D", d],
                          capture_output=True).returncode == 0:
            paths += [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(".json")]
    return paths


def earlier_walks(run):
    """The completed walks of main before RUN, newest first: [(run id, its commit)] (RUNS_BACK at most)."""
    me = gh_json("api", f"repos/{repo()}/actions/runs/{run}")
    runs = gh_json("api", f"repos/{repo()}/actions/workflows/smooth.yml/runs?branch=main&status=completed&per_page=30")
    out = []
    for r in runs.get("workflow_runs", []):
        if (r["conclusion"] in ("success", "failure") and r["created_at"] < me["created_at"]
                and r["head_sha"] != me["head_sha"]):
            out.append((r["id"], r["head_sha"]))
    return me["head_sha"], out[:RUNS_BACK]


def plan_rows(bad, bad_walks, earlier, record):
    """The rows to attribute: those BAD_WALKS ({id: halves}) has more than RECORD(id) (the bad commit's), each with its
    good commit: the newest of EARLIER ([(commit, {id: halves})], newest first) whose walk of it was judged and had it
    not (None: every walk read had it, or none judged it). [{id, key, kind, said, good}]."""
    rows = []
    for name, halves in sorted(bad_walks.items()):
        kept = record(name)
        if kept is None:
            continue
        got = flagged(halves, kept)
        if not got:
            continue
        now = {key_of(r): r for r in smooth_record.record_of(halves)["rows"]}
        for key, kind in sorted(got.items()):
            good = None
            for sha, walks in earlier:
                then = flagged(walks.get(name), kept)
                if then is None:
                    continue  # (not walked, or no judgement there: read further back)
                if key not in then:
                    good = sha
                    break
            rows.append({"id": name, "key": key, "kind": kind, "said": smooth_record.said(now[key]), "good": good})
    return rows


def newest_failed():
    """The newest completed walk of main that failed: its run id, or None."""
    runs = gh_json("api", f"repos/{repo()}/actions/workflows/smooth.yml/runs?branch=main&status=completed&per_page=10")
    return next((r["id"] for r in runs.get("workflow_runs", []) if r["conclusion"] == "failure"), None)


def plan(run, out, dest=None, ids=None):
    """IDS: those experiments' rows alone (a push to smooth-blame/<ids>)."""
    dest = dest or tempfile.mkdtemp(prefix="smooth-blame-")
    run = run or newest_failed()
    bad, before = earlier_walks(run)
    bad_walks = walks_by_id(run_walks(run, dest))
    if ids:
        bad_walks = {k: v for k, v in bad_walks.items() if k in ids}
    earlier = [(sha, walks_by_id(run_walks(r, dest))) for r, sha in before]
    rows = plan_rows(bad, bad_walks, earlier, lambda name: record_at(bad, name))
    ids = sorted({r["id"] for r in rows if r["good"]})
    doc = {"run": run, "bad": bad, "rows": rows, "ids": ids,
           "walks": [{"run": r, "commit": sha} for r, sha in before]}
    with open(out, "w") as f:
        json.dump(doc, f, indent=1)
    print(f"smooth_blame: {len(rows)} rows new or worse at {bad[:9]} (run {run}): {len(ids)} experiments to bisect, "
          f"{sum(1 for r in rows if not r['good'])} rows older than the walks read")
    return doc


def search(commits, rows, probe, say=print):
    """The first commit of COMMITS (oldest first; COMMITS[0] the oldest good) that has each row: ROWS [{key, good}]
    (good: a commit of COMMITS that has it not; the last commit has every row). PROBE(commit): {key: kind} there, or
    None (no judgement: skipped). Each probe at the middle of the widest open range, shared by every row it splits.
    {key: (first commit or None, [the candidates where skips left it open])}."""
    lo = {r["key"]: commits.index(r["good"]) for r in rows}
    hi = {r["key"]: len(commits) - 1 for r in rows}
    seen, skipped = {}, set()

    def open_range(k):
        return [i for i in range(lo[k] + 1, hi[k]) if i not in skipped]

    while True:
        live = [k for k in lo if open_range(k)]
        if not live:
            break
        k = max(live, key=lambda k: (hi[k] - lo[k], k))
        span = open_range(k)
        mid = (lo[k] + hi[k]) // 2
        i = min(span, key=lambda i: (abs(i - mid), i))
        got = seen[i] if i in seen else probe(commits[i])
        seen[i] = got
        if got is None:
            skipped.add(i)
            say(f"smooth_blame: {commits[i][:9]} skipped (no judgement)")
            continue
        for key in lo:
            if lo[key] < i < hi[key]:
                if key in got:
                    hi[key] = i
                else:
                    lo[key] = i
        say(f"smooth_blame: {commits[i][:9]}: {len(got)} rows over the record")
    return {k: (commits[hi[k]] if hi[k] - lo[k] == 1 else None, commits[lo[k] + 1:hi[k] + 1]) for k in lo}


def owner_of(sha):
    """A commit's owner: (stage number or None, its subject)."""
    subject = git("log", "-1", "--format=%s", sha, check=False)
    m = re.match(r"Merge Stage (\d+)", subject)
    return (int(m.group(1)) if m else None), subject


def probe_at(name, kept, build, say=print):
    """The experiment NAME walked at a commit (checked out here, chem_tool built in BUILD): its rows over KEPT."""
    def at(sha):
        git("checkout", "-q", "--detach", "-f", sha)
        try:
            subprocess.run(["cmake", "-S", "native", "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=RelWithDebInfo",
                            "-DCHEM_BUILD_EXTENSION=OFF", "-DCHEM_BUILD_TESTS=ON", "-DCHEM_CCACHE_SIZE=1500M"],
                           cwd=ROOT, check=True, capture_output=True)
            subprocess.run(["cmake", "--build", build, "-j", str(os.cpu_count() or 4), "--target", "chem_tool"],
                           cwd=ROOT, check=True, capture_output=True)
        except subprocess.CalledProcessError as e:
            say(f"smooth_blame: {sha[:9]} did not build ({(e.stderr or b'')[-300:]!r})")
            return None
        out = os.path.join(build, f"walk-{name}-{sha[:12]}.json")
        with open(out, "w") as f:
            rc = subprocess.run(["timeout", str(WALK_S), os.path.join(build, "chem_tool"), "smooth", name, "--json"],
                                cwd=ROOT, stdout=f).returncode
        if rc not in (0, 1):  # (1: it found something, as most do)
            say(f"smooth_blame: {name} at {sha[:9]}: its walk ended {rc}")
            return None
        return flagged(walks_by_id([out]).get(name), kept)
    return at


def bisect(plan_doc, name, out, build=None, probe=None):
    bad = plan_doc["bad"]
    rows = [r for r in plan_doc["rows"] if r["id"] == name and r["good"]]
    goods = {r["good"] for r in rows}
    chain = git("rev-list", "--first-parent", "--reverse", f"{bad}").split()  # (main's line, oldest first)
    first = min(chain.index(g) for g in goods if g in chain) if all(g in chain for g in goods) else None
    result = {"id": name, "bad": bad, "rows": []}
    if first is None:
        result["error"] = "a good commit is not on main's first-parent line"
    else:
        commits = chain[first:]
        kept = record_at(bad, name)
        found = search(commits, [{"key": r["key"], "good": r["good"]} for r in rows],
                       probe or probe_at(name, kept, build or os.path.join(ROOT, "native", "build-blame")))
        for r in rows:
            sha, candidates = found[r["key"]]
            stage, subject = owner_of(sha) if sha else (None, "")
            result["rows"].append({**r, "first": sha, "stage": stage, "subject": subject,
                                   "candidates": [] if sha else candidates})
    if probe is None:
        git("checkout", "-q", "--detach", "-f", bad, check=False)
    with open(out, "w") as f:
        json.dump(result, f, indent=1)
    return result


def collect(plan_doc, outs):
    """Every row of the plan with its attribution: those bisected, those older than the walks read."""
    done = {}
    for o in outs:
        for r in o.get("rows", []):
            done[(r["id"], r["key"])] = r
    rows = [done.get((r["id"], r["key"]), {**r, "first": None, "stage": None, "subject": "",
                                          "candidates": [], "why": "older than the walks read" if not r["good"]
                                          else "its bisect gave no answer"})
            for r in plan_doc["rows"]]
    return {"run": plan_doc["run"], "bad": plan_doc["bad"], "rows": rows}


def summary(blame):
    lines = [f"## SM1 rows new or worse at {blame['bad'][:9]} (smooth run {blame['run']}), by the land that made them", ""]
    for r in blame["rows"]:
        who = (f"Stage {r['stage']}" if r.get("stage") else (r.get("subject") or "")[:60] or r.get("why")
               or f"one of {len(r.get('candidates') or [])} commits")
        lines.append(f"- {r['id']}: {r['kind']} {r['said']} — {who}" + (f" ({r['first'][:9]})" if r.get("first") else ""))
    return "\n".join(lines) + "\n"


def self_test():
    w = lambda name, *found, played=True: {"id": name, "played": played, "why": "", "unresolved": 0, "samples": 2_000_000,
                                           "shown": 9, "found": list(found)}
    f = lambda step, body, eye=50.0, tiles=5: {"step": step, "title": "t", "body": body, "eye": eye, "tiles": tiles,
                                                "alike": 0, "excluded": ""}
    kept = {"rows": [{"step": 2, "thing": "jar", "eye": 10.0, "tiles": 4, "frames": 1, "title": "t"}], "unresolved": 0}
    # judged against the bad commit's record: new, worse, as it stands
    assert flagged([w("x", f(2, "jar", 10.0, 4), f(3, "lid"))], kept) == {"3|lid": "new"}
    assert flagged([w("x", f(2, "jar", 40.0, 4))], kept) == {"2|jar": "worse"}
    assert flagged([w("x", f(2, "jar"), played=False)], kept) is None
    # the plan: the newest walk without the row is its good commit; a walk with no judgement read past; none: None
    bad_walks = {"x": [w("x", f(3, "lid"), f(4, "cap"))], "y": [w("y")]}
    earlier = [("c3", {"x": [w("x", f(4, "cap"))]}), ("c2", {"x": [w("x", played=False)]}),
               ("c1", {"x": [w("x")]}), ("c0", {})]
    rows = plan_rows("c4", bad_walks, earlier, lambda name: {"rows": [], "unresolved": 0} if name == "x" else None)
    got = {r["key"]: r["good"] for r in rows}
    assert got == {"3|lid": "c3", "4|cap": "c1"}, got
    assert plan_rows("c4", bad_walks, [("c3", {"x": [w("x", f(3, "lid"), f(4, "cap"))]})],
                     lambda name: {"rows": [], "unresolved": 0})[0]["good"] is None  # (older than every walk read)
    # the search: rows apart, a probe shared, a skip
    commits = [f"c{i}" for i in range(9)]  # c0 good for both; c3 makes A, c6 makes B
    probes = []

    def probe(c):
        probes.append(c)
        i = int(c[1:])
        return None if i == 5 else ({"A": "new"} if i >= 3 else {}) | ({"B": "new"} if i >= 6 else {})
    found = search(commits, [{"key": "A", "good": "c0"}, {"key": "B", "good": "c0"}], probe, say=lambda t: None)
    assert found["A"] == ("c3", ["c3"]) and found["B"] == (None, ["c5", "c6"]), found  # (c5 skipped: either)
    assert len(probes) <= 6 and len(set(probes)) == len(probes), probes  # (each commit walked once)
    # a skip that leaves it open: the candidates told
    found = search(["g", "s", "b"], [{"key": "A", "good": "g"}], lambda c: None, say=lambda t: None)
    assert found["A"] == (None, ["s", "b"]), found
    # a row whose good is later than another's: its own range
    whole = lambda c: {"B": "new"} if int(c[1:]) >= 6 else {}
    found = search(commits, [{"key": "B", "good": "c4"}], whole, say=lambda t: None)
    assert found["B"] == ("c6", ["c6"]), found
    # collect: the bisected, the older, the unanswered
    plan_doc = {"run": 7, "bad": "b" * 40, "rows": [{"id": "x", "key": "A", "kind": "new", "said": "s", "good": "g"},
                                                   {"id": "x", "key": "B", "kind": "new", "said": "s", "good": None},
                                                   {"id": "y", "key": "C", "kind": "worse", "said": "s", "good": "g"}]}
    blame = collect(plan_doc, [{"rows": [{"id": "x", "key": "A", "kind": "new", "said": "s", "good": "g",
                                          "first": "f" * 40, "stage": 640, "subject": "Merge Stage 640: x"}]}])
    assert [r.get("stage") for r in blame["rows"]] == [640, None, None]
    assert blame["rows"][1]["why"] == "older than the walks read" and blame["rows"][2]["why"] == "its bisect gave no answer"
    assert "Stage 640" in summary(blame) and "older than the walks read" in summary(blame)
    print("smooth_blame: self-test passed")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    args = {}
    rest = []
    i = 1
    while i < len(argv):
        if argv[i].startswith("--") and i + 1 < len(argv):
            args[argv[i][2:]] = argv[i + 1]
            i += 2
        else:
            rest.append(argv[i])
            i += 1
    if argv and argv[0] == "plan":
        ids = [i for i in (args.get("ids") or "").split(",") if i and i != "all"]
        plan(args.get("run") or None, args.get("out", "plan.json"), ids=ids or None)
        return 0
    if argv and argv[0] == "bisect" and "plan" in args and "id" in args:
        with open(args["plan"]) as f:
            doc = json.load(f)
        os.makedirs(os.path.dirname(os.path.abspath(args.get("out", f"{args['id']}.json"))), exist_ok=True)
        r = bisect(doc, args["id"], args.get("out", f"{args['id']}.json"), args.get("build"))
        for row in r["rows"]:
            print(f"{row['id']}: {row['said']}: " + (f"Stage {row['stage']}" if row["stage"] else row["subject"][:60]
                                                     or f"one of {len(row['candidates'])}"))
        return 0
    if argv and argv[0] == "collect" and "plan" in args:
        with open(args["plan"]) as f:
            doc = json.load(f)
        outs = []
        for p in rest:
            try:
                with open(p) as f:
                    outs.append(json.load(f))
            except (OSError, ValueError):
                continue
        blame = collect(doc, outs)
        with open(args.get("out", "blame.json"), "w") as f:
            json.dump(blame, f, indent=1)
        if "summary" in args:
            with open(args["summary"], "a") as f:
                f.write(summary(blame))
        print(summary(blame))
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
