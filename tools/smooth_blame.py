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

  - (Stage 1896) **judged** (smooth.yml's last job but one, after its walks): the run's shards read as one walk and held to the record, each
    row over it said to have stood in main's earlier walks or to be new since them. **fresh** (its last job): red only where something is new.

  smooth_blame.py judged --run RUN [--out judged.json] [--summary FILE]   # 1: anything over the record, or not seen to its end
  smooth_blame.py fresh judged.json                                       # 1: anything main's earlier walks had not
  smooth_blame.py seconds judged.json...                                  # what those walks took, written to tools/ci/walk_seconds.json
  smooth_blame.py plan [--run RUN] [--ids A,B] [--out plan.json]   # (no run: main's newest failed walk)
  smooth_blame.py bisect --plan plan.json (--share K | --id A,B) [--out OUT.json] [--build DIR]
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

SHARES = int(os.environ.get("BLAME_SHARES", "3"))  # (Stage 657) jobs: each probe's build shared by its share's experiments
RUNS_BACK = 10  # the walks read back at most (their artifacts are kept seven days; one walk a day)
# (Stage 1269; Watch, 2026-12-24) a search of more experiments than this is not begun: 51561068820 searched some sixty until its
# jobs' limit of 5 h 40 min, 17 runner-hours, and placed 0 of 214 rows
EXPERIMENTS_MOST = int(os.environ.get("BLAME_EXPERIMENTS_MOST", "12"))
WALK_S = 3000  # smooth.yml's limit on one experiment's walk


def git(*args, cwd=ROOT, check=True):
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    if check and r.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip()


def gh_json(*args):
    return json.loads(subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "ci.py"), "gh", *args], capture_output=True, text=True, check=True).stdout or "null")


def repo():
    return os.environ.get("GITHUB_REPOSITORY") or gh_json("repo", "view", "--json", "nameWithOwner")["nameWithOwner"]


def key_of(r):
    return f"{r['step']}|{r['thing']}"


def flagged(halves, kept):
    """The rows of an experiment's walk (HALVES) more than the record KEPT: {key: kind}; None where the walk is no
    judgement (not played to its end, (Stage 1688) cut by its limit, no picture seen)."""
    if not halves or any(not w.get("played") or w.get("cut") or not w.get("shown") for w in halves):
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
    not (None: every walk read had it, or none judged it). (Stage 1269) "standing": the walk before that judged its
    experiment had it already. [{id, key, kind, said, good, standing}]."""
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
            good, standing = None, None
            for sha, walks in earlier:
                then = flagged(walks.get(name), kept)
                if then is None:
                    continue  # (not walked, or no judgement there: read further back)
                standing = key in then if standing is None else standing
                if key not in then:
                    good = sha
                    break
            rows.append({"id": name, "key": key, "kind": kind, "said": smooth_record.said(now[key]), "good": good,
                         "standing": bool(standing)})
    return rows


STANDS = "in the walk before too: not searched"


def to_search(rows, most=None, asked=False):
    """(Stage 1269) The experiments whose rows are searched: those the walk before had not (a standing row was searched after
    the walk that found it, and a list says as much), and none where they are more than MOST: such a search ends at
    its jobs' limit with nothing placed. ASKED by name: their standing rows too. Each row not searched gets its "why". [id]."""
    most = EXPERIMENTS_MOST if most is None else most
    left = [r for r in rows if r["good"] and not r.get("carried")]
    fresh = [r for r in left if asked or not r.get("standing")]
    ids = sorted({r["id"] for r in fresh})
    for r in left:
        if r.get("standing") and not asked:
            r["why"] = STANDS
        elif len(ids) > most:
            r["why"] = f"new in this walk, as rows of {len(ids)} experiments: too many to search ({most} at most)"
    return ids if len(ids) <= most else []


BLAMES_BACK = 5  # (the earlier blames read for rows already placed)


def earlier_blames(dest):
    """The rows earlier blames placed, newest first: [row] (smooth-blame.yml's runs that passed, their blame.json)."""
    me = os.environ.get("GITHUB_RUN_ID", "")
    try:
        runs = gh_json("api", f"repos/{repo()}/actions/workflows/smooth-blame.yml/runs?status=success&per_page=20")
    except (subprocess.CalledProcessError, ValueError):
        return []
    rows = []
    for r in [r for r in (runs or {}).get("workflow_runs", []) if str(r["id"]) != me][:BLAMES_BACK]:
        d = os.path.join(dest, f"blame-{r['id']}")
        if subprocess.run(["gh", "run", "download", str(r["id"]), "-R", repo(), "-n", "smooth-blame", "-D", d],
                          capture_output=True).returncode != 0:
            continue
        try:
            with open(os.path.join(d, "blame.json")) as f:
                rows += [{**x, "carried": r["id"]} for x in json.load(f).get("rows", []) if x.get("first")]
        except (OSError, ValueError):
            continue
    return rows


def carry(rows, placed, at_or_after):
    """(Stage 657) A row an earlier blame placed (PLACED, newest first) keeps its answer, not bisected again: a row
    left unfixed is red every day. Only where the earlier answer is at or after the row's good commit
    (AT_OR_AFTER(first, good)); a row whose good is newer was fixed and came back, by another land: searched anew."""
    out = []
    for r in rows:
        was = next((p for p in placed if (p["id"], p["key"]) == (r["id"], r["key"])
                    and (r["good"] is None or at_or_after(p["first"], r["good"]))), None)
        out.append({**r, **{k: was[k] for k in ("first", "stage", "subject", "carried")}} if was else r)
    return out


def apart(now_walks, earlier, record):
    """(Stage 1896) Each row of NOW_WALKS ({id: halves}) over RECORD(id), against main's EARLIER walks ([(commit, {id: halves})]): "stood" where one
    of them had it as large, by the record's own measure of worse (smooth_record.more_rows), else "new since". A walk cut short counts for
    what it saw, then and now. An experiment that no earlier walk saw has nothing to stand on: its rows are new. [{id, kind, said, stood}]."""
    def rows(halves):
        return smooth_record.record_of(smooth_record.seams(halves))["rows"]
    seen = {}
    for _, walks in earlier:
        for name, halves in walks.items():
            for r in rows(halves):
                was = seen.setdefault(name, {}).setdefault((r["step"], r["thing"]), dict(r))
                was.update(eye=max(was["eye"], r["eye"]), tiles=max(was["tiles"], r["tiles"]))
    out = []
    for name, halves in sorted(now_walks.items()):
        over = smooth_record.more_rows({"rows": rows(halves)}, record(name) or {"rows": []})
        more = {key_of(r) for _, r, _ in smooth_record.more_rows({"rows": [r for _, r, _ in over]}, {"rows": list(seen.get(name, {}).values())})}
        out += [{"id": name, "kind": kind, "said": smooth_record.said(r), "stood": key_of(r) not in more} for kind, r, _ in over]
    return out


def unended(paths, wants):
    """(Stage 1896) Of the items WANTED ({experiment: [its items]}), the experiments not seen to their end in the walk files PATHS: no file (a
    shard that ended early left none, and nothing said so), none that reads, not played, no picture, or cut by its limit. {id: why}."""
    have, out = {}, {}
    for p in paths:
        try:
            have[smooth_record.item_at(p)] = smooth_record.walks(p)
        except (OSError, ValueError):
            continue
    for name, items in wants.items():
        lost = [i for i in items if i not in have]
        each = [w for i in items for w in have.get(i, [])]
        if lost:
            out[name] = "no walk of " + ", ".join(lost)
        elif any(not w.get("played") or not w.get("shown") for w in each):
            out[name] = "not played to its end, or no picture seen"
        elif any(w.get("cut") for w in each):
            out[name] = smooth_record.cut_of(each)[1]
    return out


def judged(now, before, wants, record, kept_dir, say=print):
    """(Stage 1896) A walk judged whole. NOW: its files; BEFORE: main's earlier walks, [(run, commit, files)], newest first; WANTS: `unended`'s.
    {"red": over the record or not seen to its end, "rows": `apart`'s, "unended": {id: why}, "fresh": [what is new since], "before": [...]}."""
    red = smooth_record.run(sorted(now), False, False, kept_dir, out=say)
    rows = apart(walks_by_id(now), [(sha, walks_by_id(paths)) for _, sha, paths in before], record)
    off = unended(now, wants)
    was = [unended(paths, wants) for _, _, paths in before if paths]
    fresh = [f"{r['id']}: {r['kind'].upper()} {r['said']}" for r in rows if not r["stood"]]
    fresh += [f"{name}: {why}" for name, why in sorted(off.items()) if not any(name in w for w in was)]
    doc = {"red": bool(red or off), "rows": rows, "unended": off, "fresh": fresh, "before": [{"run": run, "commit": sha} for run, sha, paths in before if paths], "took": took(now)}
    late = drifted(doc["took"], smooth_record.measured())
    if late:
        say(f"{len(late)} walks took over {DRIFT_X:g} times what tools/ci/walk_seconds.json says, or were cut: {', '.join(late)}. Where they are many, "
            "measure again: python3 -I tools/smooth_blame.py seconds judged.json...")
    for name, why in sorted(off.items()):
        say(f"{name}: NOT SEEN TO THE END: {why}")
    against = ", ".join(f"{b['commit'][:9]} (run {b['run']})" for b in doc["before"]) or "none kept: everything is new"
    say(f"main's earlier walks read: {against}")
    for r in rows:
        say(f"  {'stood before' if r['stood'] else 'NEW SINCE   '} {r['id']}: {r['kind']} {r['said']}")
    say(f"{len(rows)} rows over the record, {sum(r['stood'] for r in rows)} of them in main's earlier walks; {len(off)} experiments not seen to the end; "
        f"{len(fresh)} things new since those walks")
    return doc


DRIFT_X = 1.3  # a walk that took this many times its measure: a runner's pace varies by a third, so several of them are no slow runner


def took(paths):
    """(Stage 1896) {item: [its walk's seconds, whether its limit cut it]} of walk files."""
    out = {}
    for p in paths:
        try:
            each = smooth_record.walks(p)
        except (OSError, ValueError):
            continue
        s = sum(w.get("seconds") or 0 for w in each)
        if s > 0:
            out[smooth_record.item_at(p)] = [round(s), any(w.get("cut") for w in each)]
    return out


def drifted(taken, measured):
    """(Stage 1896) The items that took over DRIFT_X times their measure, or were cut: by old measures a shard was dealt more than its
    time, and was stopped with walks under way, each time others (shard 4, 12-31 to 01-02)."""
    return sorted(i for i, (s, cut) in taken.items() if cut or s > DRIFT_X * measured.get(i, 0))


def measures(takens, was):
    """(Stage 1896) The seconds to deal by, of several walks' TAKEN: the mean of those that ended; where one was cut, LIMIT_X times what it
    was let at the least (it takes longer than that, by how much nobody saw); an item none of them has keeps what it WAS."""
    out = dict(was)
    for i in {i for t in takens for i in t}:
        whole, cut = ([t[i][0] for t in takens if i in t and t[i][1] is c] for c in (False, True))
        out[i] = round(max(sum(whole) / len(whole) if whole else 0, smooth_record.LIMIT_X * max(cut) if cut else 0))
    return out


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
    rows = carry(rows, earlier_blames(dest), lambda first, good: subprocess.run(
        ["git", "merge-base", "--is-ancestor", good, first], cwd=ROOT, capture_output=True).returncode == 0)
    ids = to_search(rows, asked=bool(ids))
    shares = [s for s in smooth_record.shared(smooth_record.costs_of(ids, smooth_record.KEPT), min(SHARES, len(ids))) if s] \
        if ids else []
    doc = {"run": run, "bad": bad, "rows": rows, "ids": ids, "shares": shares,
           "walks": [{"run": r, "commit": sha} for r, sha in before]}
    with open(out, "w") as f:
        json.dump(doc, f, indent=1)
    print(f"smooth_blame: {len(rows)} rows new or worse at {bad[:9]} (run {run}): {len(ids)} experiments to bisect "
          f"in {len(shares)} jobs, {sum(1 for r in rows if r.get('carried'))} placed by an earlier blame, "
          f"{sum(1 for r in rows if not r['good'] and not r.get('carried'))} rows older than the walks read, "
          f"{sum(1 for r in rows if r.get('why'))} not searched", flush=True)
    return doc


SKIPS_MOST = 3  # (Stage 949) an experiment no probe has judged after so many is searched no further


def search(commits, rows, probe, say=lambda s: print(s, flush=True), after=lambda found: None):
    """The first commit of COMMITS (oldest first; COMMITS[0] the oldest good) that has each row: ROWS [{key, id, good}]
    (good: a commit of COMMITS that has it not; the last commit has every row). PROBE(commit, ids): {id: its rows
    over the record there ({key: kind}), or None (no judgement: skipped for that experiment's rows)}. Each probe at the
    middle of the widest open range: one build, every experiment with a row still open across it walked there.
    {key: (first commit or None, [the candidates where skips left it open])}. (Stage 949) An experiment skipped at
    SKIPS_MOST commits and judged at none (its walk crashes over the whole range) is left open there: its range, never
    narrower, drew every probe beside its middle. AFTER(found) is told what is known after each probe, so that a job
    stopped at its limit has it."""
    lo = {r["key"]: commits.index(r["good"]) for r in rows}
    hi = {r["key"]: len(commits) - 1 for r in rows}
    of = {r["key"]: r["id"] for r in rows}
    skipped = {k: set() for k in lo}
    judged = set()

    def placed():
        return {k: (commits[hi[k]] if hi[k] - lo[k] == 1 else None, commits[lo[k] + 1:hi[k] + 1]) for k in lo}

    def open_range(k):
        if k not in judged and len(skipped[k]) >= SKIPS_MOST:
            return []
        return [i for i in range(lo[k] + 1, hi[k]) if i not in skipped[k]]

    while True:
        live = [k for k in lo if open_range(k)]
        if not live:
            break
        k = max(live, key=lambda k: (hi[k] - lo[k], k))
        span = open_range(k)
        mid = (lo[k] + hi[k]) // 2
        i = min(span, key=lambda i: (abs(i - mid), i))
        across = [key for key in lo if lo[key] < i < hi[key] and i not in skipped[key] and open_range(key)]
        ids = sorted({of[key] for key in across})
        got = probe(commits[i], ids)
        for key in across:
            rows_there = got.get(of[key])
            if rows_there is None:
                skipped[key].add(i)
                continue
            judged.add(key)
            if key.split("|", 1)[1] in rows_there:
                hi[key] = i
            else:
                lo[key] = i
        say(f"smooth_blame: {commits[i][:9]}: " + ", ".join(
            f"{n} {'skipped' if got.get(n) is None else len(got[n])}" for n in ids))
        after(placed())
    return placed()


def owner_of(sha):
    """A commit's owner: (stage number or None, its subject)."""
    subject = git("log", "-1", "--format=%s", sha, check=False)
    m = re.match(r"Merge Stage (\d+)", subject)
    return (int(m.group(1)) if m else None), subject


WALKS_AT_ONCE = int(os.environ.get("BLAME_WALKS_AT_ONCE", "2"))  # (a runner's four cores: two walks beside each other)


def probe_at(kept, build, say=lambda s: print(s, flush=True)):
    """Experiments walked at a commit (checked out here, chem_tool built once in BUILD), each judged against KEPT[id]:
    PROBE(sha, ids) -> {id: its rows over the record, or None}."""
    from concurrent.futures import ThreadPoolExecutor

    def at(sha, ids):
        git("checkout", "-q", "--detach", "-f", sha)
        try:
            subprocess.run(["cmake", "-S", "native", "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=RelWithDebInfo",
                            "-DCHEM_BUILD_EXTENSION=OFF", "-DCHEM_BUILD_TESTS=ON", "-DCHEM_CCACHE_SIZE=1500M"],
                           cwd=ROOT, check=True, capture_output=True)
            subprocess.run(["cmake", "--build", build, "-j", str(os.cpu_count() or 4), "--target", "chem_tool"],
                           cwd=ROOT, check=True, capture_output=True)
        except subprocess.CalledProcessError as e:
            say(f"smooth_blame: {sha[:9]} did not build ({(e.stderr or b'')[-300:]!r})")
            return {n: None for n in ids}

        def walk(name):
            out = os.path.join(build, f"walk-{name}-{sha[:12]}.json")
            with open(out, "w") as f:
                rc = subprocess.run(["timeout", str(WALK_S), os.path.join(build, "chem_tool"), "smooth", name, "--json"],
                                    cwd=ROOT, stdout=f).returncode
            if rc not in (0, 1):  # (1: it found something, as most do)
                say(f"smooth_blame: {name} at {sha[:9]}: its walk ended {rc}")
                return None
            return flagged(walks_by_id([out]).get(name), kept[name])
        with ThreadPoolExecutor(max_workers=max(1, WALKS_AT_ONCE)) as pool:
            return dict(zip(ids, pool.map(walk, ids)))
    return at


def bisect(plan_doc, names, out, build=None, probe=None):
    """NAMES' rows searched together (one job: a build a probe, shared by every experiment open across it)."""
    bad = plan_doc["bad"]
    rows = [r for r in plan_doc["rows"] if r["id"] in names and r["good"] and not r.get("carried") and not r.get("why")]
    goods = {r["good"] for r in rows}
    chain = git("rev-list", "--first-parent", "--reverse", f"{bad}").split()  # (main's line, oldest first)
    first = min(chain.index(g) for g in goods) if all(g in chain for g in goods) and goods else None
    result = {"ids": sorted(names), "bad": bad, "rows": []}
    if first is None:
        result["error"] = "no good commit on main's first-parent line" if goods else "no rows to search"
    else:
        commits = chain[first:]
        kept = {n: record_at(bad, n) for n in names}
        walk = probe or probe_at(kept, build or os.path.join(ROOT, "native", "build-blame"))
        result["probes"] = []  # (each commit built and walked: its cost, said in the blame's summary)

        def counted(commit, ids):
            result["probes"].append([commit, sorted(ids)])
            return walk(commit, ids)

        def kept_so_far(found):
            result["rows"] = []
            for r in rows:
                sha, candidates = found[f"{r['id']}|{r['key']}"]
                stage, subject = owner_of(sha) if sha else (None, "")
                among = [] if sha else sorted({s for s, _ in map(owner_of, candidates) if s})
                result["rows"].append({**r, "first": sha, "stage": stage, "subject": subject,
                                       "candidates": [] if sha else candidates, "among": among})
            with open(out + ".part", "w") as f:  # (whole or not at all: the job may be stopped at any time)
                json.dump(result, f, indent=1)
            os.replace(out + ".part", out)
        kept_so_far(search(commits, [{"key": f"{r['id']}|{r['key']}", "id": r["id"], "good": r["good"]} for r in rows],
                           counted, after=kept_so_far))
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
    rows = [done.get((r["id"], r["key"])) or (r if r.get("carried") else None)
            or {**r, "first": None, "stage": None, "subject": "", "candidates": [],
                "why": "older than the walks read" if not r["good"] else r.get("why") or "its bisect gave no answer"}
            for r in plan_doc["rows"]]
    return {"run": plan_doc["run"], "bad": plan_doc["bad"], "rows": rows,
            "probes": sum(len(o.get("probes", [])) for o in outs), "shares": len(outs)}


def among_said(row):
    """(Stage 949) What a row not placed was narrowed to: its commits, their stages named where they are few."""
    among = row.get("among") or []
    return (f"one of {len(row.get('candidates') or [])} commits"
            + (f": Stages {', '.join(map(str, among))}" if 0 < len(among) <= 12 else ""))


def summary(blame):
    lines = [f"## SM1 rows new or worse at {blame['bad'][:9]} (smooth run {blame['run']}), by the land that made them", ""]
    stand = {}  # (Stage 1269) those of the walk before, counted by experiment under the new ones
    for r in blame["rows"]:
        if r.get("why") == STANDS:
            stand[r["id"]] = stand.get(r["id"], 0) + 1
            continue
        who = (f"Stage {r['stage']}" if r.get("stage") else (r.get("subject") or "")[:60] or r.get("why")
               or among_said(r))
        lines.append(f"- {r['id']}: {r['kind']} {r['said']} — {who}" + (f" ({r['first'][:9]})" if r.get("first") else ""))
    if stand:
        lines += ["", f"{sum(stand.values())} rows more were in the walk before too: "
                  + ", ".join(f"{i} {n}" for i, n in sorted(stand.items(), key=lambda e: (-e[1], e[0])))]
    if blame.get("shares"):
        lines += ["", f"{blame.get('probes', 0)} probes (a build and its walks each) in {blame['shares']} shares"]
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
    assert flagged([dict(w("x", f(2, "jar", 40.0, 4)), cut={"step": 3, "steps": 5, "walked_s": 9.0})], kept) is None  # (Stage 1688)
    # the plan: the newest walk without the row is its good commit; a walk with no judgement read past; none: None
    bad_walks = {"x": [w("x", f(3, "lid"), f(4, "cap"))], "y": [w("y")]}
    earlier = [("c3", {"x": [w("x", f(4, "cap"))]}), ("c2", {"x": [w("x", played=False)]}),
               ("c1", {"x": [w("x")]}), ("c0", {})]
    rows = plan_rows("c4", bad_walks, earlier, lambda name: {"rows": [], "unresolved": 0} if name == "x" else None)
    got = {r["key"]: r["good"] for r in rows}
    assert got == {"3|lid": "c3", "4|cap": "c1"}, got
    assert plan_rows("c4", bad_walks, [("c3", {"x": [w("x", f(3, "lid"), f(4, "cap"))]})],
                     lambda name: {"rows": [], "unresolved": 0})[0]["good"] is None  # (older than every walk read)
    # (Stage 1269) searched: what the walk before had not, and no search of more experiments than end
    assert [r["standing"] for r in rows] == [False, True], rows
    assert to_search(rows, 1) == ["x"] and "why" not in rows[0] and "walk before" in rows[1]["why"], rows
    again = [{"id": "x", "key": "B", "good": "g", "standing": True}]
    assert to_search(again, asked=True) == ["x"] and "why" not in again[0]
    many = [{"id": f"e{i}", "key": "A", "good": "g", "standing": False} for i in range(3)]
    assert to_search(many, 3) == ["e0", "e1", "e2"] and to_search(many, 2) == [] and "3 experiments" in many[0]["why"]
    assert to_search([{"id": "x", "key": "A", "good": None}, {"id": "y", "key": "A", "good": "g", "carried": 9}]) == []
    # (Stage 1896) a walk judged whole: its parts joined over the shards, what stood apart from what is new, and what left no file named
    with tempfile.TemporaryDirectory() as d:
        def walked(run, **files):
            os.makedirs(os.path.join(d, run), exist_ok=True)
            paths = []
            for item, each in files.items():
                paths.append(os.path.join(d, run, item.replace("_to_", "-").replace("_at_", "@") + ".json"))
                with open(paths[-1], "w") as h:
                    h.write(each if isinstance(each, str) else json.dumps(each))
            return paths
        os.makedirs(os.path.join(d, "kept"))
        for name in ("x", "y"):
            with open(os.path.join(d, "kept", name + ".json"), "w") as h:
                json.dump(kept, h)
        rec = lambda name: kept if name in ("x", "y") else None
        wants = {"x": ["x"], "y": ["y"]}
        def go(now, *before, wants=wants):
            said = []
            return judged(now, [(k, f"c{k}" * 5, p) for k, p in enumerate(before)], wants, rec, os.path.join(d, "kept"), said.append), "\n".join(said)
        clean = walked("clean", x=[w("x", f(2, "jar", 10.0, 4))], y=[w("y")])
        lid = walked("lid", x=[w("x", f(3, "lid"))], y=[w("y")])
        bigger = walked("bigger", x=[w("x", f(3, "lid", 90.0))], y=[w("y")])
        doc, text = go(clean, lid)
        assert not doc["red"] and not doc["fresh"] and not doc["rows"], doc
        doc, text = go(lid, clean)
        assert doc["red"] and doc["fresh"] == ["x: NEW step 3 (t), lid: by 50, 5 tiles, 1 frames"] and "NEW SINCE" in text, (doc, text)
        doc, text = go(lid, clean, lid)  # (any of the earlier walks: a row that comes and goes is no news)
        assert doc["red"] and not doc["fresh"] and doc["rows"][0]["stood"] and "stood before x" in text, (doc, text)
        assert go(bigger, lid)[0]["fresh"] and go(lid)[0]["fresh"] and go(lid, [])[0]["before"] == [], "larger than it stood; no walk to stand on"
        # what was not seen to its end: no file at all, an empty one, cut; new once, and no news where the walk before had it so
        none, empty = walked("none", y=[w("y")]), walked("empty", x="", y=[w("y")])
        cut = walked("cut", x=[dict(w("x", f(3, "lid")), cut={"step": 4, "steps": 5, "walked_s": 9.0}, seconds=99.0)], y=[w("y")])
        for bad in (none, empty, cut):
            doc, text = go(bad, lid)
            assert doc["red"] and list(doc["unended"]) == ["x"] and len(doc["fresh"]) == 1 and "NOT SEEN TO THE END" in text, (doc, text)
            assert go(bad, bad)[0]["red"] and (bad is not cut or not go(bad, bad)[0]["fresh"]), bad
        assert not go(none, none, lid)[0]["fresh"] and go([], lid)[0]["red"] and len(go([], lid)[0]["fresh"]) == 2
        # two shards' parts of one experiment are one walk
        part = lambda a, b, *found: [dict(w("x", *found), part=[a, b])]
        parts = {"x": ["x@1-2", "x@3-1000"]}
        both = walked("both", x_at_1_to_2=part(1, 2, f(2, "jar", 10.0, 4)), x_at_3_to_1000=part(3, 1000))
        assert not unended(both, parts) and unended(both[:1], parts) == {"x": "no walk of x@3-1000"}
        # what the walks took: a cut one takes longer than it was let
        t = took(walked("took", x=[dict(w("x"), seconds=100.0)], y=[dict(w("y"), seconds=300.0, cut={"step": 1, "steps": 2, "walked_s": 1.0})], z=""))
        assert t == {"x": [100, False], "y": [300, True]} and drifted(t, {"x": 80, "y": 300}) == ["y"] and drifted(t, {"x": 70}) == ["x", "y"], t
        assert measures([t, {"x": [200, False], "y": [350, False]}], {"x": 1, "q": 7}) == {"x": 150, "y": 405, "q": 7}
        file = os.path.join(d, "judged.json")
        for doc, code in ((go(lid, clean)[0], 1), (go(lid, lid)[0], 0)):
            with open(file, "w") as h:
                json.dump(doc, h)
            assert main(["fresh", file]) == code
    # the search: rows apart, a probe shared by two experiments' rows, a skip of one experiment
    commits = [f"c{i}" for i in range(9)]  # c0 good for all; x's A made at c3, x's B at c6, y's C at c3 (y skips c5)
    probes = []

    def probe(c, ids):
        probes.append((c, tuple(ids)))
        i = int(c[1:])
        out = {}
        if "x" in ids:
            out["x"] = ({"A": "new"} if i >= 3 else {}) | ({"B": "new"} if i >= 6 else {})
        if "y" in ids:
            out["y"] = None if i == 5 else ({"C": "new"} if i >= 3 else {})
        return out
    found = search(commits, [{"key": "x|A", "id": "x", "good": "c0"}, {"key": "x|B", "id": "x", "good": "c0"},
                             {"key": "y|C", "id": "y", "good": "c0"}], probe, say=lambda t: None)
    assert found["x|A"] == ("c3", ["c3"]) and found["x|B"] == ("c6", ["c6"]) and found["y|C"] == ("c3", ["c3"]), found
    assert probes[0] == ("c4", ("x", "y")), probes  # (one build: both experiments walked there)
    assert len({c for c, _ in probes}) == len(probes) <= 6, probes  # (each commit built once)
    # a skip that leaves it open: the candidates told
    found = search(["g", "s", "b"], [{"key": "x|A", "id": "x", "good": "g"}], lambda c, ids: {"x": None}, say=lambda t: None)
    assert found["x|A"] == (None, ["s", "b"]), found
    # a skip for one experiment only (y at c5): x's row still splits there, y's is placed past it
    def late(c, ids):
        i = int(c[1:])
        return {n: (None if (n == "y" and i == 5) else ({"D": "new"} if i >= 7 else {}) if n == "y"
                    else ({"B": "new"} if i >= 6 else {})) for n in ids}
    found = search(commits, [{"key": "y|D", "id": "y", "good": "c4"}, {"key": "x|B", "id": "x", "good": "c4"}],
                   late, say=lambda t: None)
    assert found["x|B"] == ("c6", ["c6"]) and found["y|D"] == ("c7", ["c7"]), found
    # (Stage 949) one whose walk crashes everywhere (ammine, 2026-12-23) draws no more than SKIPS_MOST probes, and the
    # others are placed; what is known is told after each probe
    many, seen, told = [f"c{i}" for i in range(65)], [], []

    def crashes(c, ids):
        seen.append(tuple(ids))
        return {n: None if n == "z" else ({"A": "new"} if int(c[1:]) >= 40 else {}) for n in ids}
    found = search(many, [{"key": "z|Z", "id": "z", "good": "c0"}, {"key": "x|A", "id": "x", "good": "c0"}], crashes,
                   say=lambda t: None, after=told.append)
    assert found["x|A"] == ("c40", ["c40"]) and found["z|Z"] == (None, many[1:]), found
    assert sum("z" in ids for ids in seen) == SKIPS_MOST and len(seen) <= 9 and len(told) == len(seen), seen
    assert told[0]["x|A"][0] is None and len(told[0]["x|A"][1]) < 64, told[0]
    assert among_said({"candidates": ["a", "b"], "among": [725, 768]}) == "one of 2 commits: Stages 725, 768"
    assert among_said({"candidates": ["a"]}) == "one of 1 commits"
    # collect: the bisected, the older, the unanswered
    plan_doc = {"run": 7, "bad": "b" * 40, "rows": [{"id": "x", "key": "A", "kind": "new", "said": "s", "good": "g"},
                                                   {"id": "x", "key": "B", "kind": "new", "said": "s", "good": None},
                                                   {"id": "y", "key": "C", "kind": "worse", "said": "s", "good": "g"}]}
    blame = collect(plan_doc, [{"rows": [{"id": "x", "key": "A", "kind": "new", "said": "s", "good": "g",
                                          "first": "f" * 40, "stage": 640, "subject": "Merge Stage 640: x"}],
                                "probes": [["c1", ["x"]], ["c2", ["x", "y"]]]}])
    assert [r.get("stage") for r in blame["rows"]] == [640, None, None]
    assert blame["rows"][1]["why"] == "older than the walks read" and blame["rows"][2]["why"] == "its bisect gave no answer"
    assert "Stage 640" in summary(blame) and "older than the walks read" in summary(blame)
    assert "2 probes (a build and its walks each) in 1 shares" in summary(blame), summary(blame)
    said = summary({"run": 7, "bad": "b" * 40, "rows": [{"id": "x", "kind": "new", "said": "s", "why": STANDS}] * 2})
    assert "- x" not in said and "2 rows more were in the walk before too: x 2" in said, said
    # carry: a row an earlier blame placed keeps its answer, unless its good is newer than that answer (it came back)
    order = ["g0", "f1", "g2", "f3"]  # main's line, oldest first
    after = lambda first, good: order.index(good) <= order.index(first)
    placed = [{"id": "x", "key": "A", "first": "f1", "stage": 640, "subject": "Merge Stage 640: x", "carried": 9}]
    got = carry([{"id": "x", "key": "A", "good": "g0"}, {"id": "x", "key": "B", "good": "g0"},
                 {"id": "y", "key": "A", "good": "g0"}], placed, after)
    assert got[0]["stage"] == 640 and got[0]["carried"] == 9 and "carried" not in got[1] and "carried" not in got[2], got
    assert "carried" not in carry([{"id": "x", "key": "A", "good": "g2"}], placed, after)[0]  # (fixed, then back)
    assert carry([{"id": "x", "key": "A", "good": None}], placed, after)[0]["stage"] == 640  # (older than the walks)
    doc = {"run": 8, "bad": "b" * 40, "rows": got}
    assert [r.get("stage") for r in collect(doc, [])["rows"]] == [640, None, None]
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
    if argv and argv[0] == "judged" and args.get("run"):
        dest = tempfile.mkdtemp(prefix="smooth-judged-")
        bad, before = earlier_walks(args["run"])
        ids = smooth_record.experiments()
        said = []
        doc = judged(run_walks(args["run"], dest), [(r, sha, run_walks(r, dest)) for r, sha in before], {i: smooth_record.items_of([i]) for i in ids},
                     lambda name: record_at("HEAD", name), smooth_record.KEPT, lambda line: (said.append(line), print(line, flush=True)))
        with open(args.get("out", "judged.json"), "w") as f:
            json.dump({"run": args["run"], "commit": bad, **doc}, f, indent=1)
        if args.get("summary"):
            with open(args["summary"], "a") as f:
                f.write("\n".join(["```", *[x for x in said if ": ok" not in x], "```", ""]))
        return 1 if doc["red"] else 0
    if argv and argv[0] == "seconds" and len(argv) > 1:
        takens, runs = [], []
        for p in argv[1:]:
            with open(p) as f:
                doc = json.load(f)
            takens.append(doc["took"])
            runs.append(str(doc.get("run", p)))
        with open(smooth_record.SECONDS_SEED) as f:
            seed = json.load(f)
        seed["seconds"] = dict(sorted(measures(takens, seed["seconds"]).items()))
        seed["of"] = "main's walks " + ", ".join(runs)
        with open(smooth_record.SECONDS_SEED, "w") as f:
            f.write(json.dumps(seed, indent=1, ensure_ascii=False) + "\n")
        print(f"{smooth_record.SECONDS_SEED}: written of {', '.join(runs)}")
        return 0
    if argv and argv[0] == "fresh" and len(argv) == 2:
        with open(argv[1]) as f:
            doc = json.load(f)
        print("\n".join(doc["fresh"]) or f"nothing that main's earlier walks had not ({len(doc['rows'])} rows over the record stood in them)")
        return 1 if doc["fresh"] else 0
    if argv and argv[0] == "plan":
        ids = [i for i in (args.get("ids") or "").split(",") if i and i != "all"]
        plan(args.get("run") or None, args.get("out", "plan.json"), ids=ids or None)
        return 0
    if argv and argv[0] == "bisect" and "plan" in args and ("id" in args or "share" in args):
        with open(args["plan"]) as f:
            doc = json.load(f)
        names = doc["shares"][int(args["share"])] if "share" in args else args["id"].split(",")
        out = args.get("out", "blame-part.json")
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        r = bisect(doc, names, out, args.get("build"))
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
