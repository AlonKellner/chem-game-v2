#!/usr/bin/env python3
"""A run on GitHub's runners instead of this machine (Stage 210, docs/WORKFLOW.md "Remote runs").

The worktree as it stands (its commits, its edits, its new files under the source directories) is pushed as a commit
of its own to refs/heads/run/<branch>/<sha> (the branch itself does not move), with the request in .remote/request.json;
the workflow remote.yml builds what the request needs on a runner, runs it in shards, and gathers what each shard
made into one artifact, which `wait` fetches to ~/Library/Caches/chem-game-v2/wip/remote/<run>/. Waiting costs this
machine nothing: a person (or a session) goes on working, or waits in the background.

  remote.py check [--os auto|linux] [--asan] [--area all|core|lab] [--regex RE | --entries FILE]
                  [--tc F | --ltc F] [--lsf FILE] [--sparse N] [--shards N] [--no-wait]
      ctest's entries (the area's, or RE's), every one run (no result cache), at every sample (LAB_SPARSE=1, as
      `make check`) unless --sparse (--entries: the entries a file names, a line each: `make quick`'s rest,
      tools/gate_cache.py --local); or one doctest filter in chem_tests (--tc) or lab_tests (--ltc, --lsf).
      (Stage 901) Of a filter's binary the test files that hold a case it names are compiled, and no others.
      (Stage 417) With no filter (no RE, entries, TC, LTC, LSF, sparse, sanitizers; an area at most), the branch's
      own commit gate on its pushed tip is waited for and said, and nothing more is run: CI's gate on every push runs
      the fast tier and the long entries the change reaches, on its merge with main, from the passes before it.
      REMOTE_THOROUGH=1 (make THOROUGH=1): the run as before, every entry at every sample, no cache.
      (Stage 1113) A check of over 1000 entries takes a third of their samples, as the gates do, unless --sparse or
      REMOTE_THOROUGH=1 says otherwise.
  remote.py cmd [--os auto|linux] [--build TARGET,...|all|none] [--items "A B ..."|@experiments|@surveyed|@sessions]
                [--shards N] [--no-wait] [--again WHY] -- COMMAND...
      COMMAND (bash, at the repository's root, after the build) once for each item, the items spread over the shards:
      {item} in it is the item, $ITEM too; $OUT a directory whose files come back (one per item: $OUT is
      .ci/out/<item>/). Without --items, once. (Stage 724) A whole SM1 walk (`smooth {item}` over every experiment)
      a stage walked already is refused, naming what its changes since reach, unless --again gives why.
  remote.py gate [--no-wait]
      (Stage 723) the commit gate (stage.yml) of the worktree as it stands, on GitHub's runners: HEAD's where the tree
      is HEAD's, else a snapshot's; asked on the branch where its pushed tip is that commit, else on gate/<branch>/<sha>
      (the branch never moves), waited for, the ref deleted. `make gate` runs it when this Mac's slots are full.
  remote.py wait RUN [--most S]
      until the run (its ref, its commit or its number; the newest of this worktree's by default) ends: its summary,
      its files fetched; exits 0 when every shard passed
      (Stage 682) A run of more than one job is held on this Mac while a train is at the runners and remote runs have
      their share (tools/remote_hold.py: 6 jobs, (Stage 755) 15 minutes at most; REMOTE_PRIORITY=1 past it, for a fix of main's red);
      the branch's older run of the same command is cancelled (REMOTE_KEEP=1: kept)
  remote.py list
      this machine's runs, newest first, with their state
  remote.py prune
      the run refs left behind by runs that ended (the run deletes its own; this is for one that died)
  remote.py --self-test

Where it runs: Linux x64 (40 runners at once on GitHub Pro since Stage 722; 20 before), and nowhere else. (Stage 263, the user's rule, 2026-12-06: macOS on CI
only as a smoke in main's full verification; anything more on macOS by hand, with no automation: GitHub's 5 macOS
runners held every session's pre-land.) `--os macos` is refused, and so is a command that writes a record (sessions,
verify's golden records, pace's floors: the Mac's, written on this Mac by hand). A check leaves out the entries whose
digests are the Mac's (tools/ci/mac_only.txt, and what needs their fixtures): it names how many, for a local check.

In the runner (remote.yml):  remote.py plan | build OS | shard OS INDEX | collect DIR   (the request: .remote/request.json)
In the CI gate (gate.yml, Stage 224):  remote.py share linux|macos BUILD_DIR OUT [--leave FILE]   (the OS's share of every
entry, a regex; Stage 299: --leave, a land's gate, leaves FILE's entries and what needs their fixtures to main's gate:
tools/ci/main_only.txt)
"""
import calendar
import contextlib
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ci  # noqa: E402 (gh, offline)
import commit_gate  # noqa: E402 (Stage 477: the branch's gate asked)
import remote_hold  # noqa: E402 (Stage 682: a run held here for the trains)

REQUEST = os.path.join(".remote", "request.json")
MAC_ONLY = os.path.join(ROOT, "tools", "ci", "mac_only.txt")
MAIN_ONLY = os.path.join(ROOT, "tools", "ci", "main_only.txt")  # (Stage 299) a land's gate leaves these to main's
# the directories a new (untracked) file is taken from; elsewhere only what git already tracks
SOURCE_DIRS = ("native", "data", "bench", "tools", "engines", "docs", ".github", "Makefile", "gates.sh",
               "run_tests_parallel.sh", "CMakeLists.txt")
FILE_MOST = 2 << 20      # a new file larger than this is left out (said)
NEW_MOST = 20 << 20      # the new files together: more is refused
SECRET = re.compile(r"(^|/)(\.env[^/]*|.*\.pem|.*\.p12|.*\.key|id_rsa[^/]*|.*credential[^/]*|.*secret[^/]*|\.netrc)$", re.I)
AREAS = {"all": ".", "core": "^chem_", "lab": "^lab|^capi"}
# what writes a record (its numbers are the Mac's) or measures the Mac's CPU: macOS
RECORDS = re.compile(r"--record\b|\bverify-record\b|\bmake\b[^;&|]*\bsessions\b(?!-)|\bpace(_survey)?\b|\bstepcost\b|"
                     r"\bbench\b[^;&|]*--write|\bAPPROVED=1\b")
CORES = {"linux": 4, "macos": 3}
SHARDS_MOST = {"linux": 8, "macos": 3}
# (Stage 378) While a land train's gate runs or waits (tools/commit_gate.py's train_running: preland.yml on land/train*),
# a remote run's shards run YIELD_PARALLEL at a time (the matrix's max-parallel), not all at once: the same work, longer,
# so the train meets free runners. GitHub's free Linux runners are some twenty at once; on 2026-12-09 16:20 to 17:10
# a train waited for them while remote shards held 6 to 14 (TDD 378).
# (Stage 755) a run's shards at once, at the least, whatever the others hold: twenty runs pushed at 12:56 on 12-22 each
# planned one, and a walk of eight shards ran them one after another for an hour
REMOTE_LEAST = int(os.environ.get("REMOTE_LEAST", "3"))
YIELD_PARALLEL = 3 if int(os.environ.get("CI_RUNNERS") or 20) < 40 else 8  # (Stage 722/729: every shard beside a train on 40 runners; 3 with 20)
POLL_S = 60  # (Stage 626) a run's state asked once a minute, one jobs list each time (was 15 s, three questions)
POLL_MOST_S = 600  # GitHub not answering: asked again after twice as long, ten minutes at most


def cache_dir():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.path.join(base, "chem-game-v2")


def runs_log():
    return os.path.join(cache_dir(), "remote", "runs.jsonl")


# ---------------------------------------------------------------- what runs where (pure; the self-test's)

def mac_patterns(path=MAC_ONLY):
    """The entries whose digests are the Mac's: one regex a line (after it, a comment: why)."""
    out = []
    try:
        for line in open(path):
            line = line.split("#", 1)[0].strip()
            if line:
                out.append(line)
    except OSError:
        pass
    return out


def mac_regex(patterns):
    return "|".join(f"(?:{p})" for p in patterns)


def lsf_entry_prefix(lsf):
    """test_state.cpp -> lab_tests.state. (a lab_tests entry is lab_tests.<file without test_>.<n>)"""
    stem = os.path.basename(lsf).replace("*", "")
    stem = re.sub(r"\.cpp$", "", stem)
    stem = re.sub(r"^test_", "", stem)
    return f"lab_tests.{stem}."


# (Stage 332) each reason's share (chem_tool shares --record) is measured on the runners, by the user's choice
# (2026-12-08: shares "recorded on GitHub's runners", hours of CPU): Linux's bits are the Mac's (R-CORE-3, Stage 257),
# and its file is merged into data/shares.json here (tools/shares.py)
SHARES = re.compile(r"\bchem_tool shares\b[^;&|]*--record\b")


# (Stage 801, docs/TDD_801_DIGESTS_ON_RUNNERS.md) the experiments' digest records (bench/verify, `make verify-record`) are
# made on the runners by default and written back here, by the user's choice (2026-12-22, inbox q371: "Recommendation
# approved"): the lab is Linux's bit for bit (Stage 257). Times, pace and sessions stay the Mac's
DIGESTS = re.compile(r"\bchem_tool verify\b[^;&|]*--record bench/verify\b")


def writes_records(command):
    return bool(RECORDS.search(DIGESTS.sub("", SHARES.sub("", command or ""))))


def mac_closure(listing, patterns):
    """The entries that run on macOS: those PATTERNS name, and every entry that needs a fixture one of them sets up
    (ctest takes a fixture's setup into any run that needs it: on Linux the setup fails, and what needs it is not run).
    LISTING: ctest's --show-only=json-v1."""
    if not patterns:
        return set()
    rx = mac_regex(patterns)
    def prop(t, name):
        v = next((p["value"] for p in t.get("properties", []) if p["name"] == name), []) or []
        return set(v if isinstance(v, list) else [v])
    tests = listing.get("tests", [])
    mac = {t["name"] for t in tests if re.search(rx, t["name"])}
    setups = set().union(*(prop(t, "FIXTURES_SETUP") for t in tests if t["name"] in mac)) if mac else set()
    grown = True
    while grown:
        grown = False
        for t in tests:
            if t["name"] not in mac and prop(t, "FIXTURES_REQUIRED") & setups:
                mac.add(t["name"])
                setups |= prop(t, "FIXTURES_SETUP")
                grown = True
    return mac


def check_regex(request):
    return request.get("regex") or AREAS.get(request.get("area") or "all", ".")


MAC_RULE = ("remote: no macOS runs on CI (the user's rule, 2026-12-06, Stage 263: macOS only as a smoke in main's full "
            "verification; anything more on macOS by hand)")


def split(request, listing=None, patterns=None):
    """The OSes a request goes to: {os: None} (the whole request; a check's exact share is made on the runner from its
    own tree, share_of). Since Stage 263, Linux alone: --os macos and a command that writes a record are refused."""
    want = request.get("os", "auto")
    if want == "macos":
        raise SystemExit(f"{MAC_RULE}: run it on this Mac (LOCAL=only REASON='...' make ...)")
    if want not in ("auto", "linux"):
        raise SystemExit(f"remote: --os auto or linux, not {want}")
    if request["kind"] == "cmd" and writes_records(request.get("command")):
        raise SystemExit(f"{MAC_RULE}: a record is the Mac's, written on this Mac (make sessions, make verify-record, ...)")
    return {"linux": None}


def left_to_the_mac(request, listing, patterns=None):
    """(Stage 263) A check's entries whose digests are the Mac's (mac_closure): left out of a remote run, named for a
    local check. LISTING None: unknown (an empty list)."""
    if request["kind"] != "check" or listing is None or request.get("os", "auto") == "linux":
        return []
    patterns = mac_patterns() if patterns is None else patterns
    rx = check_regex(request)
    mac = mac_closure(listing, patterns)
    return [t["name"] for t in listing.get("tests", []) if re.search(rx, t["name"]) and t["name"] in mac]


def share_of(request, os_, listing, patterns=None):
    """A check's entries on OS_ (an exact list), from the runner's own tree."""
    patterns = mac_patterns() if patterns is None else patterns
    rx = check_regex(request)
    names = [t["name"] for t in listing.get("tests", []) if re.search(rx, t["name"])]
    if request.get("os", "auto") in ("linux", "macos"):
        return names
    mac = mac_closure(listing, patterns)
    return [n for n in names if (n in mac) == (os_ == "macos")]


def expand(items, root=ROOT):
    """--items: a list (spaces or commas), or @experiments (every one), @surveyed (those with a bench and a tutorial:
    the convergence survey's), @sessions (data/sessions/*)."""
    if not items:
        return []
    if isinstance(items, list):
        return items
    if items in ("@experiments", "@surveyed"):
        ex = json.load(open(os.path.join(root, "data", "experiments.json")))["experiments"]
        return [e["id"] for e in ex if items == "@experiments" or (e.get("bench") and e.get("tutorial"))]
    if items == "@sessions":
        return sorted(f[:-5] for f in os.listdir(os.path.join(root, "data", "sessions")) if f.endswith(".json"))
    return [i for i in re.split(r"[\s,]+", items) if i]


WALK = re.compile(r"\bsmooth\s+(\{item\}|\$\{?ITEM\b)")


def full_walk_of(command, items, again=None, guard=None):
    """(Stage 724) A whole SM1 walk asked here (`chem_tool smooth {item}` over every experiment smooth_record walks):
    smooth_record's guard, one full walk a stage (goes, said); any other run goes. Not asked again where smooth_record
    itself asked it (SMOOTH_GUARDED)."""
    if not WALK.search(command) or os.environ.get("SMOOTH_GUARDED"):
        return True, ""
    import smooth_record
    ids = expand(items)
    if not ids or not set(smooth_record.experiments()) <= {i.split("@")[0] for i in ids}:  # (Stage 1688: ID@A-B, a part of one)
        return True, ""
    return (guard or smooth_record.full_walk_here)(smooth_record.experiments(), again)


def deal(items, shards, costs=None):
    """Items to shards, one each in turn (what a shard holds is said in its plan); (Stage 732) with COSTS ({item: cost}),
    the dearest first, each to the lightest shard: a session's walk dealt in list order had its longest of eight shards
    at 425 units of cost against 280 balanced."""
    n = max(1, min(shards, len(items)))
    if not costs:
        return [items[i::n] for i in range(n)]
    loads = [[0.0, []] for _ in range(n)]
    for item in sorted(items, key=lambda i: (-float(costs.get(i, 0) or 0), items.index(i))):
        least = min(loads, key=lambda x: x[0])
        least[0] += float(costs.get(item, 0) or 0)
        least[1].append(item)
    return [l[1] for l in loads if l[1]]


def entries_regex(names):
    return "^(?:" + "|".join(re.escape(n) for n in names) + ")$"


def out_name(item):
    """(Stage 194) an item's directory of files: its name, or past 100 characters its start and a hash (a group of
    experiments as one item went past the file system's 255: the shard died before it ran)"""
    import hashlib
    if not item:
        return "out"
    # (Stage 361) what actions/upload-artifact refuses in a path (" : < > | * ? CR LF; a slash makes a directory):
    # '_', with the item's hash so two items stay apart (2026-12-09: corpus.py's session:demo lost its shard's every
    # item's files, "died before it ran", three times)
    safe = re.sub(r'[":<>|*?\r\n\\/]', "_", item)
    if safe != item:
        safe = safe[:80] + "-" + hashlib.sha1(item.encode()).hexdigest()[:12]
    if len(safe) <= 100:
        return safe
    return safe[:80] + "-" + hashlib.sha1(item.encode()).hexdigest()[:12]


def ref_name(branch, sha):
    b = re.sub(r"[^A-Za-z0-9._/-]", "-", branch or "detached").strip("/") or "detached"
    return f"run/{b}/{sha[:9]}"


FILTERS = ("regex", "tc", "ltc", "lsf")  # (Stage 1453) a check that names what it runs


def doctest_cases(text):
    """(Stage 1453) The test cases doctest ran, summed over the summaries in TEXT (None: no summary at all)."""
    found = [int(n) for n in re.findall(r"^\[doctest\] test cases: +(\d+) \|", text, re.M)]
    return sum(found) if found else None


def summary_of(statuses, expected):
    """The run's outcome in Markdown, and whether every shard passed: STATUSES the shards' status files,
    EXPECTED their (os, index) as planned (a shard with no status died)."""
    lines, ok = [], True
    seen = {(s["os"], s["index"]) for s in statuses}
    for os_, i in sorted(expected):
        if (os_, i) not in seen:
            ok = False
            lines.append(f"- {os_} shard {i}: **no outcome** (the shard died before it ran: its job's log)")
    for s in sorted(statuses, key=lambda s: (s["os"], s["index"])):
        failed = s.get("failed", [])
        good = s.get("rc", 1) == 0 and not failed
        ok = ok and good
        lines.append(f"- {s['os']} shard {s['index']}: {'ok' if good else '**FAILED**'}, {s.get('count', 0)} "
                     f"{s.get('unit', 'entries')} in {s.get('seconds', 0):.0f} s"
                     + (f"; failed: {', '.join(failed[:20])}" + (" ..." if len(failed) > 20 else "") if failed else ""))
    # (Stage 1453) a filter that reached no test passed as "every shard passed" (TC= with LSF=: chem_tests given
    # lab_tests' files, 0 cases): over the whole run, since one shard of several may rightly hold none
    filtered = [s for s in statuses if s.get("filter")]
    if filtered and sum(s.get("cases") or 0 if s.get("unit") == "filter" else s.get("count", 0) for s in filtered) == 0:
        ok = False
        lines.append(f"- **nothing matched the filter** ({filtered[0]['filter']}): no test case and no entry ran on any shard")
    # (Stage 1481) a part of the filter that reached nothing (an RE alternative, a TC, LTC or LSF name), though others did
    unmatched = list(dict.fromkeys(u for s in statuses for u in s.get("unmatched", [])))
    if unmatched:
        ok = False
        lines.append(f"- **parts of the filter matched nothing**: {', '.join(unmatched)}: each part must reach a test, "
                     f"or it was run for nothing (mend its name)")
    head = "**remote: every shard passed**" if ok else "**remote: FAILED**"
    return "\n".join([head, ""] + lines) + "\n", ok


# ---------------------------------------------------------------- here: the snapshot, the push, the wait

def git(*args, env=None, input=None, check=True):
    done = subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True, env=env, input=input)
    if check and done.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {done.stderr.strip()}")
    return done.stdout.strip()


def snapshot(request, with_request=True):
    """The worktree as a commit of its own (HEAD its parent; the branch and the index untouched), the request in it
    (Stage 723: WITH_REQUEST false, the tree alone: a commit gate's on GitHub, gate_away)."""
    head = git("rev-parse", "HEAD")
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_INDEX_FILE=os.path.join(d, "index"))
        git("read-tree", "HEAD", env=env)
        git("add", "-u", env=env)
        listed = git("ls-files", "-z", "--others", "--exclude-standard", "--", *SOURCE_DIRS).split("\0")
        new, total, left = [], 0, []
        for f in filter(None, listed):
            p = os.path.join(ROOT, f)
            if SECRET.search(f):
                left.append(f"{f} (its name says a secret)")
                continue
            size = os.path.getsize(p) if os.path.isfile(p) else 0
            if size > FILE_MOST:
                left.append(f"{f} ({size >> 20} MB)")
                continue
            new.append(f)
            total += size
        if total > NEW_MOST:
            raise RuntimeError(f"the new files come to {total >> 20} MB (most {NEW_MOST >> 20}): commit or remove some")
        for i in range(0, len(new), 200):
            git("add", "--", *new[i:i + 200], env=env)
        if with_request:
            blob = git("hash-object", "-w", "--stdin", input=json.dumps(request, indent=1, sort_keys=True) + "\n")
            git("update-index", "--add", "--cacheinfo", f"100644,{blob},{REQUEST}", env=env)
        tree = git("write-tree", env=env)
    sha = git("commit-tree", tree, "-p", head, "-m", f"remote: {request['what']}")
    return sha, head, new, left


def gh(*args):
    return ci.gh(*args)


_repo = []


def repo():
    if not _repo:
        _repo.append(ci.repo())
    return _repo[0]


def note(entry, path=None):
    path = path or runs_log()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "a") as f:
        f.write(json.dumps(entry, sort_keys=True) + "\n")


def notes(path=None):
    try:
        return [json.loads(l) for l in open(path or runs_log()) if l.strip()]
    except OSError:
        return []


def costs_log():
    """(Stage 682) What each finished run took, apart from the runs: every worktree's copy of this file reads the runs' log, and
    takes each line there to be a run with a ref (a cost among them stopped every older copy's `wait`, 2026-12-21)."""
    return os.path.join(cache_dir(), "remote", "costs.jsonl")


def local_listing():
    """This worktree's release tree's ctest listing (JSON), or None when it has no tree."""
    build = os.path.join(ROOT, "native", "build-core")
    if not os.path.isfile(os.path.join(build, "CTestTestfile.cmake")):
        return None
    done = subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], capture_output=True, text=True)
    try:
        return json.loads(done.stdout) if done.returncode == 0 else None
    except ValueError:
        return None


# (Stage 417, docs/TDD_417_REMOTE_CHECK_IS_THE_GATE.md) an unfiltered check is the branch's own gate: in 48 hours to
# 12-12 such checks ran 8 times, 26.2 runner-hours (20.9 of them failed or cancelled; one 853 runner-minutes), each every
# entry at every sample with no cache, while the branch's commit gate on every push ran what its change reaches
THOROUGH = os.environ.get("REMOTE_THOROUGH", "0")
GATE_BACK = 10      # how far back the branch's first parent is looked through for a gated commit (a documents' push runs none)
GATE_POLL_S = 60  # (Stage 626)
# (Stage 1516, ledger Q-15) a gate just asked whose run GitHub has not yet listed reads "none": waited for this long before
# "none" is believed (1481's gate wait said "none" and failed at once; asked again, the same run was found)
NONE_GRACE_S = 60


def unfiltered(o):
    """(Stage 417) A check that names nothing but an area: every entry, the branch gate's own question."""
    return not any(o.get(k) for k in ("regex", "entries", "tc", "ltc", "lsf", "asan", "sparse"))


def stage_state(sha, runs=None, check=None):
    """(Stage 417) The branch's commit gate on SHA: (state, url). Its workflow run (stage.yml) is there from the push
    on, its verdict's check only once that job starts: under way, the run's state; ended, the verdict's ("none" where
    its decide ran no gate: a documents' push, a tree gated already)."""
    runs = runs or (lambda sha_: [r for r in json.loads(gh("api", f"repos/{repo()}/actions/runs?head_sha={sha_}&per_page=30"))
                                   ["workflow_runs"] if r.get("name") == "stage"])
    check = check or (lambda sha_: ci.result(sha_, ci.STAGE))
    mine = runs(sha)
    if not mine:
        return "none", ""
    run = max(mine, key=lambda r: r.get("created_at") or "")
    if run.get("status") != "completed":
        return ci.state_of(run), run.get("html_url", "")
    if run.get("conclusion") == "cancelled":
        return "cancelled", run.get("html_url", "")
    return check(sha)


def documents_since(sha, head, git_):
    """(Stage 477) Whether HEAD changes only documents since SHA (commit_gate's rule: a gate on SHA judges HEAD)."""
    files = git_("diff", "--name-only", sha, head).stdout.split()
    return commit_gate.documents(files)


# (Stage 789, docs/TDD_789_REMOTE_REUSES_THE_GATE.md) a check of named entries (an area, RE=, ENTRIES=) or a filter on a
# clean, pushed worktree whose branch gate ran: the run is on that gate's own tree (the branch merged with the main it
# merged), takes the kit it built (no build: 10 to 25 runner-minutes a run) and its passes (the entries it passed at the
# same key are not run again), at its sampling (LAB_SPARSE=3; SPARSE=1 asks every sample). THOROUGH=1, a worktree with
# edits or commits not pushed, the sanitizers: as before
REUSE_SPARSE = 3


def main_of_log(log, expand=None):
    """(Stage 789) From a branch gate's build log (actions/merge-main's lines): main's commit it merged the branch with,
    "" where it gated the branch as it is (main in it already, a conflict, records to make again), None unread."""
    # (its output's lines, not its script's, which the log shows too: those say ${rev:0:9}, not a commit)
    if re.search(r"main's [0-9a-f]{9} is in the branch already: gated as it is|main's [0-9a-f]{9}[^\n]*: gated alone", log):
        return ""
    m = re.search(r"gated on the branch merged with main's ([0-9a-f]{9})", log)
    if not m:
        return None
    full = re.search(rf"\brev: ({m.group(1)}[0-9a-f]{{31}})\b", log)
    if full:
        return full.group(1)
    expand = expand or (lambda short: subprocess.run(["git", "-C", ROOT, "rev-parse", "-q", "--verify", f"{short}^{{commit}}"],
                                                     capture_output=True, text=True).stdout.strip())
    return expand(m.group(1)) or None


def gated_main(run, api=None, text=None):
    """(Stage 789) main's commit the branch gate of RUN (stage.yml's run) merged with (main_of_log), None unread."""
    api = api or (lambda path: json.loads(gh("api", path)))
    text = text or (lambda path: gh("api", "--allow-escape-sequences", path))  # (a log's colours)
    try:
        jobs = api(f"repos/{repo()}/actions/runs/{run}/jobs?per_page=100").get("jobs", [])
        build = [j for j in jobs if (j.get("name") or "").endswith("build-linux")]
        return main_of_log(text(f"repos/{repo()}/actions/jobs/{build[0]['id']}/logs")) if build else None
    except (ci.Offline, ValueError, KeyError, IndexError):
        return None


def gate_reuse(o, git_=None, result=None, main_of=None, say=print):
    """(Stage 789) What a check O takes of its branch's gate: {"branch", "gate": the commit gated, "run", "main"}, or
    None (said why) where it runs as before."""
    if THOROUGH == "1" or o.get("asan") or o.get("os") == "macos":
        return None
    git_ = git_ or (lambda *a: subprocess.run(["git", "-C", ROOT, *a], capture_output=True, text=True))
    result = result or stage_state
    main_of = main_of or gated_main
    branch = git_("rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
    head = git_("rev-parse", "HEAD").stdout.strip()
    why = None
    if git_("status", "--porcelain", "--", *SOURCE_DIRS).stdout.strip():
        why = "the worktree has edits not committed"
    elif git_("merge-base", "--is-ancestor", head, f"origin/{branch}").returncode != 0:
        why = f"{head[:9]} is not on origin/{branch}"
    if why is None:
        for c in git_("rev-list", "--first-parent", f"--max-count={GATE_BACK}", head).stdout.split():
            state, url = result(c)
            if state in ("none", "cancelled"):
                continue
            if c != head and not documents_since(c, head, git_):
                break
            run = int(ci.run_id_of(url) or 0) or None if url else None
            main = main_of(run) if run else None
            if main is None:
                why = f"the gate on {c[:9]} ({state}) not read"
                break
            say(f"remote: on the tree {branch}'s gate ran on {c[:9]} ({state}, run {run}"
                + (f", merged with main's {main[:9]}" if main else ", the branch alone")
                + "): its kit and its passes taken (THOROUGH=1: built here, every entry)")
            return {"branch": branch, "gate": c, "run": run, "main": main}
        why = why or f"no gate ran on {head[:9]} or below it through documents alone"
    say(f"remote: built and run as it is ({why}; a pushed tip's gate gives its kit and passes)")
    return None


def branch_gate(no_wait=False, git_=None, result=None, failures=None, sleep=time.sleep, most=None, say=print, asker=None):
    """(Stage 417) The branch's commit gate on its pushed tip (or the newest of its first parent's last GATE_BACK
    commits that one ran on), waited for: 0 passed, 1 failed, 2 nothing to wait for (an uncommitted edit, an unpushed
    commit: said what to do; NOT_ASKED since Stage 1481), 3 GitHub not reached."""
    git_ = git_ or (lambda *a: subprocess.run(["git", "-C", ROOT, *a], capture_output=True, text=True))
    result = result or stage_state
    failures = failures or (lambda url: ci.run_failures(ci.run_id_of(url)))
    most = float(os.environ.get("REMOTE_WAIT_S", "10800")) if most is None else most
    dirty = git_("status", "--porcelain", "--", *SOURCE_DIRS).stdout.strip()
    branch = git_("rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
    head = git_("rev-parse", "HEAD").stdout.strip()
    said = "remote: a check of every entry is the branch's own gate (CI's, asked: the fast tier and the long " \
           "entries the change reaches, on its merge with main); THOROUGH=1: every entry at every sample, no cache"
    say(said)
    if dirty:
        say("remote: the worktree has edits not committed: commit and push them, then this asks their gate "
            "(or name what to check: RE=, LTC=, TC=)")
        return not_asked("edits not committed", say)
    if git_("merge-base", "--is-ancestor", head, f"origin/{branch}").returncode != 0:
        say(f"remote: {head[:9]} is not on origin/{branch}: push the branch, then this asks its gate and waits for it")
        return not_asked(f"{head[:9]} not pushed", say)
    # (Stage 477) a push runs no gate: one that judges HEAD (its own, or one below it through documents alone) is waited
    # for, else HEAD's is asked
    state, sha, url = None, None, ""
    for c in git_("rev-list", "--first-parent", f"--max-count={GATE_BACK}", head).stdout.split():
        st, u = result(c)
        if st not in ("none", "cancelled"):
            state, sha, url = st, c, u
            break
    if state is None or (sha != head and not documents_since(sha, head, git_)):
        asker = asker or (lambda: commit_gate.ask_here(wait=True, say=lambda line: say("remote: " + line.split(": ", 1)[-1])))
        if asker() != 0:
            say(f"remote: no gate judges {head[:9]}, and none could be asked (THOROUGH=1: every entry, no cache)")
            return not_asked(f"the gate of {head[:9]}", say)
        sha = head
        state, url = result(head)
        state = "queued" if state in ("none", "cancelled") else state
    return gate_outcome(sha, head, state, url, no_wait, result, failures, sleep, most, say)


def judged_as_landed(sha):
    """(Stage 1789) What make ask, make review and the land make of SHA's gate: (verdict, its failures)."""
    import train
    verdict, _, _, note = train.own_gate(sha)
    return verdict, note


def gate_outcome(sha, head, state, url, no_wait, result, failures, sleep, most, say, whose="the branch's gate",
                 now=time.time, judged=None):
    """(Stage 417) SHA's commit gate waited for (MOST seconds), said with its failures: 0 passed, 1 failed, 3 offline.
    (Stage 1789) One that failed on main's own known failures alone passed, as it does for make ask and the land (JUDGED); they are named.
    (Stage 1516) A "none" while waited for is believed only after NONE_GRACE_S of it."""
    end, none_since = now() + most, None
    while not no_wait and now() < end and (state in ("queued", "running")
                                           or (state == "none" and now() - none_since < NONE_GRACE_S)):
        sleep(GATE_POLL_S if state != "none" else min(GATE_POLL_S, NONE_GRACE_S / 4))
        state, url = result(sha)
        none_since = (none_since or now()) if state == "none" else None
    say(f"remote: {whose} on {sha[:9]}" + (f" ({head[:9]}'s newest gated)" if sha != head else "")
        + f": {state} {url}")
    if state == "offline":
        return 3
    if state == "failed":
        try:
            got = failures(url)
            names = sorted({n for v in got.get("entries", {}).values() for n in v})
            if names:
                say(f"remote: failed: {', '.join(names[:12])}" + (", ..." if len(names) > 12 else ""))
            for w in got.get("why", [])[:6]:
                say(f"remote: {w}")
        except (ci.Offline, OSError, ValueError, KeyError) as e:
            say(f"remote: its failures not read ({e})")
        verdict, note = (judged or judged_as_landed)(sha)
        if verdict == "main":
            say(f"remote: PASSED but for main's own known failures ({note}): not this branch's to mend; make ask and the land take it as passed")
            return 0
        return 1
    if state == "ok":  # (Stage 1458) what it left out is said, and kept by run (ci.run_failures)
        try:
            import gate_cache
            said = gate_cache.left_said(failures(url).get("left") or {}, ci.run_id_of(url))
            if said:
                say(f"remote: {said}")
        except (ci.Offline, OSError, ValueError, KeyError) as e:
            say(f"remote: what it left out not read ({e})")
    if state == "none" and not no_wait:  # (Stage 1516) past the grace: no gate ran on it, which is no gate failed
        return not_asked(f"no gate on {sha[:9]} after {NONE_GRACE_S:.0f} s of asking for it (`make remote-check` asks again)", say)
    return 0 if state == "ok" else (0 if no_wait else 1)


# (Stage 723, docs/TDD_723_GATES_AWAY.md) a commit gate this Mac's slots cannot start at once goes to GitHub's runners
# (tools/slots.py --away): on 2026-12-22 at 10:33 UTC the runners had room (22 jobs of Pro's 40) while all 10 slots
# here were held, 7 runs waited and the load was 29.6 on 12 cores
GATE_REF = "gate/"


def gate_ref(branch, sha):
    return GATE_REF + ref_name(branch, sha)[len("run/"):]


def gate_away(no_wait=False, git_=None, snap=None, tip=None, push=None, asker=None, result=None, failures=None,
              sleep=time.sleep, most=None, say=print):
    """(Stage 723) The commit gate (stage.yml) on GitHub's runners for the worktree as it stands: HEAD's own where the
    tree is HEAD's (its verdict on HEAD is the one a land reads), else a snapshot's (HEAD its parent, the branch and the
    index untouched). Asked on the branch where its pushed tip is that commit; else the commit is pushed to
    gate/<branch>/<sha> (the branch never moves: a train may carry it), asked there, waited for, and the ref deleted.
    0 passed, 1 failed, NOT_ASKED (4, Stage 1481; 2 before) not asked (said), 3 GitHub not reached."""
    git_ = git_ or (lambda *a: subprocess.run(["git", "-C", ROOT, *a], capture_output=True, text=True))
    snap = snap or (lambda: snapshot({"what": "gate"}, with_request=False)[0])
    tip = tip or commit_gate.origin_tip
    push = push or (lambda spec: subprocess.run(["git", "-C", ROOT, "push", "-q", "origin", spec], capture_output=True,
                                                text=True).returncode == 0)
    result = result or stage_state
    failures = failures or (lambda url: ci.run_failures(ci.run_id_of(url)))
    most = float(os.environ.get("REMOTE_WAIT_S", "10800")) if most is None else most
    branch = git_("rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
    head = git_("rev-parse", "HEAD").stdout.strip()
    if branch in ("main", "HEAD") or branch.startswith(("land/", GATE_REF)):
        say(f"remote: {branch} has no branch gate")
        return not_asked(f"{branch} has no branch gate", say)
    dirty = git_("status", "--porcelain", "--", *SOURCE_DIRS).stdout.strip()
    sha = snap() if dirty else head
    ref = branch if tip(branch) == sha else gate_ref(branch, sha)
    say(f"remote: the commit gate of {branch} " + ("as it stands (its edits a commit of their own, " + sha[:9] + ")"
                                                   if dirty else f"at {sha[:9]}") + f", on GitHub's runners ({ref})")
    if ref != branch and not push(f"{sha}:refs/heads/{ref}"):
        say(f"remote: {ref} not pushed")
        return 3
    try:
        asker = asker or (lambda: commit_gate.ask_here(wait=True, branch=ref, sha=sha,
                                                       say=lambda line: say("remote: " + line.split(": ", 1)[-1])))
        if asker() != 0:
            say(f"remote: its gate not asked on {ref}")
            return not_asked(f"its gate on {ref}", say)
        state, url = result(sha)
        state = "queued" if state in ("none", "cancelled") else state
        if no_wait and ref != branch:
            say(f"remote: asked; `make remote-check` on a pushed tip, or the run's page, says its verdict; "
                f"`tools/remote.py prune` deletes {ref} once it ends")
            return 0
        return gate_outcome(sha, sha, state, url, no_wait, result, failures, sleep, most, say, whose="the commit gate")
    finally:
        if ref != branch and not no_wait:
            push(f":refs/heads/{ref}")


def gate_waits():
    """(Stage 1884) Whether a branch's own gate waits for a runner now; GitHub not answering, none is taken to."""
    import commit_gate
    try:
        return commit_gate.gates_waiting(lambda p: json.loads(ci.gh("api", f"repos/{ci.repo()}/{p}"))) > 0
    except (ci.Offline, RuntimeError, OSError, ValueError, KeyError):
        return False


def submit(request, wait_after=True):
    listing = local_listing() if request["kind"] == "check" else None
    request["os_split"] = split(request, listing)
    mac_left = left_to_the_mac(request, listing)
    request["branch"] = git("rev-parse", "--abbrev-ref", "HEAD")
    request["made"] = int(time.time())
    request["worktree"] = os.path.basename(ROOT)
    sha, head, new, left = snapshot(request)
    ref = ref_name(request["branch"], sha)
    where = " and ".join(request["os_split"])
    print(f"remote: {request['what']}: on {where}")
    if new:
        print(f"remote: with {len(new)} new file(s) not yet committed")
    for f in left:
        print(f"remote: left out {f}")
    if mac_left:
        print(f"remote: {len(mac_left)} entries left to this Mac (their digests are the Mac's, tools/ci/mac_only.txt): "
              f"check them here by hand, e.g. ctest -R '{'|'.join(sorted(mac_left)[:3])}{'|...' if len(mac_left) > 3 else ''}'")
    if request.get("build") not in (["chem_flamegen"], ["chem_plumegen"]):  # (Stage 505; that run is the one that solves them)
        import flame_fields
        flame_fields.share_here(say=lambda line: print(f"remote: {line}"))
        flame_fields.share_here(say=lambda line: print(f"remote: {line}"), k=flame_fields.KINDS["plume"])  # (Stage 716)
    same, jobs = same_of(request), remote_hold.jobs_asked(request, SHARDS_MOST["linux"])
    replace_older(request["branch"], same)
    command = request.get("command") or request["what"]
    items = len(request["items"]) if isinstance(request.get("items"), list) else 1
    cost = expected_minutes(command, items)
    if cost and jobs > 1:
        print(f"remote: about {cost:.0f} runner-minutes, by the last run of its command ({cost / 40:.0f} min of all 40 runners)")
    entry = {"command": command, "items": items, "ref": ref, "sha": sha, "head": head, "what": request["what"], "made": request["made"], "same": same, "jobs": jobs,
             "worktree": request["worktree"], "os": list(request["os_split"])}
    # (Stage 682) more than one job: held on this Mac while a train is at the runners and remote runs have their share
    # (Stage 1884) and a command of one job too, while a branch's own gate waits for a runner; with none about it is pushed at once, as it was
    if os.environ.get("REMOTE_PRIORITY") != "1" and not os.environ.get("CI") and (jobs > 1 or remote_hold.gives_way(request, jobs) and gate_waits()):
        remote_hold.hold(entry)
        note(entry)
        remote_hold.alive()
        print(f"remote: {ref}: {jobs} job{'s' if jobs > 1 else ''}, given to this Mac's keeper: pushed at once where no train is at the runners and no gate waits, else in its turn "
              f"(tools/remote_hold.py list; REMOTE_PRIORITY=1: past it, for a fix of main's red alone)")
        print(f"remote: `tools/remote.py wait {ref}` says when it starts and fetches its outcome")
        return wait(ref) if wait_after else 0
    done = subprocess.run(["git", "-C", ROOT, "push", "-q", "origin", f"{sha}:refs/heads/{ref}"],
                          capture_output=True, text=True)
    if done.returncode != 0:
        print(f"!! remote: the push failed: {done.stderr.strip()}")
        return 3
    note(entry)
    print(f"remote: pushed {ref}; `tools/remote.py wait {ref}` fetches its outcome")
    return wait(ref) if wait_after else 0


def same_of(request):
    """(Stage 682) What two requests of one command share: all but when, where and how many shards they were asked."""
    kept = {k: v for k, v in request.items() if k not in ("made", "os_split", "worktree", "shards", "branch", "version", "what")}
    return hashlib.sha256(json.dumps(kept, sort_keys=True).encode()).hexdigest()[:16]


def replace_older(branch, same, state=None, cancel=None):
    """(Stage 682) The branch's older runs of the same command: one held is dropped, one on the runners cancelled, each said
    (REMOTE_KEEP=1: kept, e.g. one command on two trees to compare)."""
    if os.environ.get("REMOTE_KEEP") == "1":
        return []
    state = state or run_of
    cancel = cancel or (lambda id_: gh("run", "cancel", str(id_)))
    gone = []
    for n in [n for n in notes() if "ref" in n][-60:]:
        if n.get("same") != same or not n["ref"].startswith(ref_name(branch, "")):
            continue
        e = remote_hold.read(n["sha"])
        if e and e["state"] == "held":
            remote_hold.drop(e, "replaced by a newer run of the same command")
            gone.append(n["ref"])
        elif not e or e["state"] == "pushed":
            try:
                run = state(n["sha"])
                if run is None or run["status"] == "completed":
                    continue
                cancel(run["id"])
                gone.append(n["ref"])
            except (ci.Offline, RuntimeError) as x:
                print(f"remote: {n['ref']} not cancelled ({str(x)[:100]})")
    for ref in gone:
        print(f"remote: {ref}, the same command on this branch, cancelled: this run replaces it (REMOTE_KEEP=1 keeps both)")
    return gone


def wait_held(n, sleep=time.sleep):
    """(Stage 682) N's hold waited for: None once it is pushed (or was never held), else why it never will be."""
    said, was = "", False
    while True:
        e = remote_hold.read(n["sha"])
        if e is None or e["state"] == "pushed":
            if was:
                print(f"remote: {time.strftime('%H:%M:%S')} {n['ref']} started: pushed to the runners", flush=True)
            return None
        if e["state"] == "dropped":
            return e["why"]
        was = True
        remote_hold.alive()
        line = (e.get("ahead"), e["why"])
        if line != said:
            print(f"remote: {time.strftime('%H:%M:%S')} {remote_hold.said(e)}", flush=True)
            said = line
        sleep(20)


def runner_minutes(jobs):
    """(Stage 682) The minutes JOBS held a runner, those that ran."""
    at = lambda t: calendar.timegm(time.strptime(t, "%Y-%m-%dT%H:%M:%SZ"))
    return sum(max(0, at(j["completed_at"]) - at(j["started_at"])) / 60 for j in jobs
               if j.get("started_at") and j.get("completed_at") and j.get("conclusion") != "skipped")


def expected_minutes(command, items, notes_=None):
    """(Stage 682) The runner-minutes a run of COMMAND over ITEMS is expected to take, by the last of its command: None
    where none was seen to its end."""
    for n in reversed(notes(costs_log()) if notes_ is None else notes_):
        if n.get("runner_min") and command and n.get("command") == command:
            return n["runner_min"] * items / max(1, n.get("items", 1))
    return None


def poll_after(age):
    """(Stage 676) The seconds to a run's next question, AGE seconds after it was made: a tenth of its age, a minute at
    least and three at most. Fifteen waits on runs queued an hour asked twice a minute each, the machine's whole share."""
    return min(3 * POLL_S, max(POLL_S, age / 10))


def stage_run_of(sha):
    """(Stage 723) SHA's newest stage.yml run (a gate asked on a gate/ ref), or None."""
    runs = [r for r in json.loads(gh("api", f"repos/{repo()}/actions/runs?head_sha={sha}&per_page=30"))["workflow_runs"]
            if r.get("name") == "stage"]
    return max(runs, key=lambda r: r.get("created_at") or "") if runs else None


def run_of(sha):
    out = json.loads(gh("api", f"repos/{repo()}/actions/runs?head_sha={sha}&per_page=20"))["workflow_runs"]
    out = [r for r in out if r.get("name") == "remote"]
    return max(out, key=lambda r: r["id"]) if out else None


def find(what):
    """A run's note by its ref, its commit (a prefix) or a run number; the newest of this worktree's by default."""
    ns = [n for n in notes() if "ref" in n]
    if not what:
        ns = [n for n in ns if "ref" in n]
        mine = [n for n in ns if n.get("worktree") == os.path.basename(ROOT)] or ns
        return mine[-1] if mine else None
    for n in reversed(ns):
        if "ref" not in n:
            continue
        if what in (n["ref"], n["ref"].split("/")[-1]) or n["sha"].startswith(what):
            return n
    if what.isdigit():
        r = json.loads(gh("api", f"repos/{repo()}/actions/runs/{what}"))
        return {"ref": r["head_branch"], "sha": r["head_sha"], "what": r.get("display_title", ""), "made": 0}
    return None


def jobs_of(run_id):
    return json.loads(gh("api", f"repos/{repo()}/actions/runs/{run_id}/jobs?per_page=100"))["jobs"]


def progress(run_id, jobs=None):
    jobs = jobs_of(run_id) if jobs is None else jobs
    done = sum(1 for j in jobs if j["status"] == "completed")
    going = [j["name"] for j in jobs if j["status"] == "in_progress"]
    failed = [j["name"] for j in jobs if j.get("conclusion") == "failure"]
    return f"{done} of {len(jobs)} jobs done" + (f", running: {', '.join(going[:4])}" if going else "") + \
        (f", failed: {', '.join(failed[:4])}" if failed else "")


FAILED_LINE = re.compile(r"^\S*\s*\d+ - (\S+) \((?:Failed|Timeout|SEGFAULT|Subprocess aborted|Exception|Not Run)")


def failed_in(log_text):
    """The entries a shard's log names failed (ctest's summary; each line after the runner's timestamp)."""
    out = []
    for line in log_text.splitlines():
        m = FAILED_LINE.match(re.sub(r"^\S+Z\s", "", line).strip())
        if m and m.group(1) not in out:
            out.append(m.group(1))
    return out


def early_logs(run_id, out, fetched, jobs=None):
    """(Stage 284) Each job that failed, its log fetched as soon as it ends, not when the run does (2026-12-07: shards
    failed at 18 min of a run of 40, their logs closed till its end): into OUT/early/, the failed entries said.
    (Stage 626) JOBS: the run's jobs as the poll asked them (one question a poll)."""
    try:
        jobs = jobs_of(run_id) if jobs is None else jobs
    except (ci.Offline, ValueError, KeyError):
        return
    for j in jobs:
        if j.get("conclusion") != "failure" or j["id"] in fetched:
            continue
        fetched.add(j["id"])
        try:
            log = gh("api", "--allow-escape-sequences", f"repos/{repo()}/actions/jobs/{j['id']}/logs")
        except ci.Offline:
            continue
        os.makedirs(os.path.join(out, "early"), exist_ok=True)
        path = os.path.join(out, "early", re.sub(r"[^\w.-]+", "_", j["name"]) + ".log")
        open(path, "w").write(log)
        names = failed_in(log)
        print(f"remote: {time.strftime('%H:%M:%S')} {j['name']} failed: "
              + (", ".join(names[:10]) + (f" and {len(names) - 10} more" if len(names) > 10 else "") if names else
                 "(no entry named: its step failed)") + f"; its log {path}", flush=True)


def wait(what=None, most=float(os.environ.get("REMOTE_WAIT_S", "10800"))):
    n = find(what)
    if not n:
        print(f"remote: no run {what or 'of this worktree'} noted here (tools/remote.py list)")
        return 2
    never = wait_held(n)
    if never:
        print(f"!! remote: {n['ref']} did not run: {never}")
        return 5
    end, said, run, fetched, pause = time.time() + most, "", None, set(), POLL_S
    out = os.path.join(cache_dir(), "wip", "remote", n["ref"].replace("/", "_"))
    while time.time() < end:
        try:
            run = run_of(n["sha"])
            jobs = jobs_of(run["id"]) if run is not None and run["status"] != "completed" else []
        except ci.Offline as e:
            # (Stage 626) GitHub not answering (its rate limit, every session's): asked again later, not sooner
            print(f"remote: {time.strftime('%H:%M:%S')} GitHub did not answer ({str(e)[:120]}): asked again in "
                  f"{pause:.0f} s", flush=True)
            time.sleep(min(pause, max(0.0, end - time.time())))
            pause = min(2 * pause, POLL_MOST_S)
            continue
        pause = POLL_S
        if run is not None and run["status"] != "completed":
            early_logs(run["id"], out, fetched, jobs)
        line = "waiting for the run to start" if run is None else (
            f"{run['status']}: {progress(run['id'], jobs)}" if run["status"] != "completed" else "")
        if run is not None and run["status"] == "completed":
            break
        if line != said:
            print(f"remote: {time.strftime('%H:%M:%S')} {line}", flush=True)
            said = line
        time.sleep(min(poll_after(time.time() - (n.get("made") or time.time())), max(0.0, end - time.time())))
    if run is None or run["status"] != "completed":
        print(f"remote: not done after {most:.0f} s: {run['html_url'] if run else n['ref']}")
        return 4
    os.makedirs(out, exist_ok=True)
    got = subprocess.run(["gh", "run", "download", str(run["id"]), "-n", "remote", "-D", out], cwd=ROOT,
                         capture_output=True, text=True)
    summary = os.path.join(out, "summary.md")
    if os.path.isfile(summary):
        print(open(summary).read().rstrip())
    elif got.returncode != 0:
        print(f"remote: no outcome to fetch ({got.stderr.strip()})")
    minutes = (time.time() - n["made"]) / 60 if n.get("made") else 0
    try:  # (Stage 682) what it took of the runners: the next of its command says so before it starts
        took = runner_minutes(jobs_of(run["id"]))
        note({"cost_of": n["ref"], "command": n.get("command"), "items": n.get("items", 1), "runner_min": round(took, 1)}, costs_log())
        print(f"remote: it took {took:.0f} runner-minutes")
    except (ci.Offline, RuntimeError, KeyError, ValueError):
        pass
    print(f"remote: {run['conclusion']} after {minutes:.1f} min; files in {out}; {run['html_url']}")
    return 0 if run["conclusion"] == "success" else 1


def list_runs():
    remote_hold.listed()
    for n in reversed([n for n in notes() if "ref" in n][-30:]):
        try:
            run = run_of(n["sha"])
            state = "not started" if run is None else (run["conclusion"] or run["status"])
        except Exception as e:  # offline: the notes alone
            state = f"? ({str(e)[:40]})"
        print(f"{time.strftime('%m-%d %H:%M', time.localtime(n['made']))}  {state:11s} {n['ref']}  {n['what']}")
    return 0


def prune():
    out = subprocess.run(["git", "-C", ROOT, "ls-remote", "origin", "refs/heads/run/*", f"refs/heads/{GATE_REF}*"],
                         capture_output=True, text=True).stdout
    gone = 0
    for line in out.splitlines():
        sha, ref = line.split()
        # (Stage 723) a gate's ref: its stage run's, as a run ref's its remote run's
        run = stage_run_of(sha) if ref.startswith(f"refs/heads/{GATE_REF}") else run_of(sha)
        if run is None or run["status"] == "completed":
            subprocess.run(["git", "-C", ROOT, "push", "-q", "origin", "--delete", ref], capture_output=True)
            gone += 1
    print(f"remote: {gone} run ref(s) deleted")
    return 0


# ---------------------------------------------------------------- the runner's side (remote.yml)

def sh(cmd, env=None, log=None):
    print(f"$ {cmd}", flush=True)
    if log:
        with open(log, "a") as f:
            return subprocess.run(cmd, shell=True, cwd=ROOT, env=env, stdout=f, stderr=subprocess.STDOUT,
                                  executable="/bin/bash").returncode
    return subprocess.run(cmd, shell=True, cwd=ROOT, env=env, executable="/bin/bash").returncode


def output(**kv):
    target = os.environ.get("GITHUB_OUTPUT")
    text = "".join(f"{k}={v}\n" for k, v in kv.items())
    if target:
        with open(target, "a") as f:
            f.write(text)
    print(text, end="")


def load_request():
    return json.load(open(os.path.join(ROOT, REQUEST)))


def runner_plan():
    r = load_request()
    shares = r.get("os_split") or split(r)
    output(linux="true" if "linux" in shares else "false", macos="true" if "macos" in shares else "false",
           tree=tree_of(r),  # (Stage 235: the Linux build restores that tree's compiler cache)
           main=(r.get("reuse") or {}).get("main", ""),  # (Stage 789) the Linux jobs merge it, as the branch's gate did
           reuse="true" if r.get("reuse") else "false")
    print(f"remote: {r['what']} ({r['kind']}), on {', '.join(shares)}")
    return 0


def tree_of(r):
    return "asan" if r.get("asan") else "core"


def run_env(r, os_):
    """The environment the plan and the shards share (gate_cache checks it): the gates' on a runner, LAB_SPARSE as asked."""
    env = dict(os.environ, GATE_CACHE="0", GATE_QUEUE="0", GATE_IMPACT="0", GATE_LEVEL="merge", CHEM_PACE_CPU="off",
               CTEST_JOBS=str(CORES[os_]), JOBS=str(CORES[os_]))
    if os_ == "linux":
        env["ASAN_OPTIONS"] = "detect_leaks=0"  # the Mac's sanitizers find no leaks: the same entries on Linux
    if r.get("reuse") and os_ == "linux":
        # (Stage 789) the commit gate's keys (gate.yml's env: what enters an entry's key, CHEM_*/LAB_*, and keys by
        # reach), its passes in the state its run left
        env.update(GATE_CACHE="1", GATE_IMPACT="1", GATE_ANY_LEVEL="1", CHEM_GEN_CACHE="on",
                   GATE_CACHE_FILE=os.path.join(ROOT, ".ci", "gate-state", "gate_cache.json"))
    return env


def take_gate(r, tree, env):
    """(Stage 789) The branch gate's kit of this tree (ci.kit_reuse: any run's of the same kit key, the gate's own the
    newest), unpacked; its state's passes (ci.branch_states) into GATE_CACHE_FILE; the impact map its keys were made by.
    Returns whether the kit was taken (else the tree is built)."""
    key = ci.kit_key(tree, image=env.get("CHEM_CI_IMAGE") or f"{os.environ.get('ImageOS', 'linux')}-{os.environ.get('ImageVersion', '0')}")
    got = os.path.join(ROOT, ".ci", "reused")
    taken = False
    try:
        if ci.kit_reuse(tree, key, got):
            taken = sh(f"tar -xzf {got}/kit.tgz native/build-{tree}", env) == 0
    except Exception as e:  # GitHub unread: built
        print(f"remote: the gate's kit not had ({str(e)[:160]})", flush=True)
    subprocess.run(["rm", "-rf", got])
    os.makedirs(os.path.dirname(env["GATE_CACHE_FILE"]), exist_ok=True)
    os.environ["GATE_CACHE_FILE"] = env["GATE_CACHE_FILE"]
    try:
        ci.branch_states(r["reuse"]["branch"], tree, "commit", os.path.join(ROOT, ".ci", "branch-states"))
    except Exception as e:
        print(f"remote: the gate's state not had ({str(e)[:160]}): every entry asked runs", flush=True)
    sh("python3 -I tools/impact.py fetch --force || true", env)
    print(f"remote: the gate's kit {'taken: nothing built' if taken else 'not found: built here'}", flush=True)
    if taken:
        open(TAKEN, "w").close()
    return taken


TAKEN = os.path.join(ROOT, ".ci", "kit-taken")  # (Stage 789) remote.yml's take step took the gate's kit


def runner_take(os_):
    """(Stage 789) remote.yml's take step, before the runner is set up: the gate's kit and state (take_gate); hit=true
    where the kit was taken (no compiler cache, objects or generators' outputs then fetched)."""
    r = load_request()
    os.makedirs(os.path.join(ROOT, ".ci"), exist_ok=True)
    output(hit="true" if take_gate(r, tree_of(r), run_env(r, os_)) else "false")
    return 0


def sparse_of(r):
    """LAB_SPARSE: as asked; else every sample (`make check`'s), and the sanitizers' every third (the gates')."""
    return int(r.get("sparse") or (3 if r.get("asan") else 1))


# (Stage 1113, docs/TDD_1113_WHOLE_CHECKS_SAMPLE.md) a check of nearly every test takes the gates' sampling: seven of them
# on 2026-12-23 took 30.8 runner-hours at every sample, and none passed. The daily run looks between (samples.yml, Stage 995)
WHOLE_ENTRIES = 1000
WHOLE_SPARSE = 3


def whole_sparse(r, entries):
    """(Stage 1113) The sampling a check of ENTRIES entries takes where the request asked none: the gates', where they are
    over WHOLE_ENTRIES; None: as sparse_of says (SPARSE=n, THOROUGH=1, the sanitizers' own, a narrower check)."""
    return WHOLE_SPARSE if entries > WHOLE_ENTRIES and not (r.get("sparse") or r.get("thorough") or r.get("asan")) else None


def plan_sampled(path, sparse):
    """(Stage 1113) The sampling the build chose, kept in its plan for the shards: a request says what was asked alone."""
    with open(path) as f:
        plan = json.load(f)
    plan["remote_sparse"] = sparse
    with open(path, "w") as f:
        json.dump(plan, f)


def make_vars(r):
    return f"GATE_SPARSE={sparse_of(r)}" + (f" ASAN_SPARSE={sparse_of(r)} ASAN_MOST_S=0 ASAN_OWN_MOST_S=0" if r.get("asan") else "")


CONFIGURE = {
    "core": "cmake -S native -B native/build-core -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCHEM_BUILD_EXTENSION=OFF "
            "-DCHEM_BUILD_TESTS=ON -DCHEM_CCACHE_SIZE=1500M > /dev/null",
    # (the Makefile's asan-build's)
    "asan": "cmake -S native -B native/build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS_DEBUG='-g -O2' "
            "-DCMAKE_C_FLAGS_DEBUG='-g -O2' -DCHEM_SANITIZE=address,undefined -DCHEM_BUILD_EXTENSION=OFF "
            "-DCHEM_BUILD_TESTS=ON -DCHEM_CCACHE_SIZE=1500M > /dev/null",
}


TEST_DIRS = {"chem_tests": "native/tests", "lab_tests": "native/tests/game"}
CASE = re.compile(r'\bTEST_CASE\s*\(\s*("(?:[^"\\\n]|\\.)*")\s*(?:\*|\))')


def filter_matches(patterns, text):
    """doctest's match of TEXT against comma-separated PATTERNS: `*` any run, `?` one character, no case."""
    return any(re.fullmatch("".join(".*" if c == "*" else "." if c == "?" else re.escape(c) for c in p), text, re.I | re.S)
               for p in patterns.split(",") if p)


def lsf_pattern(lsf):
    """(Stage 1314) -sf's patterns of LSF's files, a star before each: doctest matches a whole path, so `a.cpp,b.cpp` with one
    star ran a.cpp's cases and passed over b.cpp's without a word (and two stars are as one)."""
    return ",".join("*" + p.strip() for p in lsf.split(",") if p.strip())


def lsf_unknown(lsf, files):
    """(Stage 1314) Of LSF's names, those no test file of FILES matches: their cases would not run, and nothing would say so."""
    return [p.strip() for p in lsf.split(",") if p.strip() and not any(filter_matches(lsf_pattern(p), f) for f in files)]


def lsf_said(lsf, files):
    """(Stage 1314) What LSF runs, by name: the test files matched, and the names that match none (none of their cases runs)."""
    got = [f for f in sorted(files) if f.endswith(".cpp") and filter_matches(lsf_pattern(lsf), f)]
    lost = lsf_unknown(lsf, files)
    return f"LSF: {len(got)} test files: {', '.join(got) or 'none'}" + (
        f"\n!! LSF: no test file is named {', '.join(lost)}: none of its cases runs" if lost else "")


NOT_ASKED = 4            # (Stage 1481) refused, or never asked: apart from a gate that failed (1), its last line NOT ASKED
REGEX_PARTS_MOST = 400   # (Stage 1481) a regex's alternatives spelled out at most: past it, its top level's alone


def not_asked(why, say=print):
    """(Stage 1481) Said last, so a reader of the tail knows nothing was judged: a gate never asked is no gate failed."""
    say(f"NOT ASKED: {why}")
    return NOT_ASKED


def regex_parse(s, i=0):
    """(Stage 1481) S from I as alternatives, each a list of plain text and groups (opening, alternatives, closing with
    its quantifier), and where it stopped (a ")" or the end)."""
    alts, seq, buf = [], [], ""
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s):
            buf, i = buf + s[i:i + 2], i + 2
        elif c == "[":
            j = i + 1 + (s[i + 1:i + 2] == "^")
            j += s[j:j + 1] == "]"
            while j < len(s) and s[j] != "]":
                j += 2 if s[j] == "\\" else 1
            buf, i = buf + s[i:j + 1], j + 1
        elif c == "(":
            op = "(?:" if s.startswith("(?:", i) else "("
            inner, k = regex_parse(s, i + len(op))
            if k >= len(s):
                raise ValueError("unbalanced")
            k += 1
            q = ""
            while k < len(s) and s[k] in "*+?{":
                e = s.index("}", k) + 1 if s[k] == "{" else k + 1
                q, k = q + s[k:e], e
            if buf:
                seq.append(buf)
            buf = ""
            seq.append((op, inner, ")" + q))
            i = k
        elif c == ")":
            break
        elif c == "|":
            if buf:
                seq.append(buf)
            alts.append(seq)
            seq, buf, i = [], "", i + 1
        else:
            buf, i = buf + c, i + 1
    if buf:
        seq.append(buf)
    alts.append(seq)
    return alts, i


def regex_parts(regex, most=REGEX_PARTS_MOST):
    """(Stage 1481) REGEX as the alternatives its reader means, each a regex of its own: a group's alternatives spelled
    out where it has no quantifier and each names something (`^a\\.(b|c)` is `^a\\.(b)` and `^a\\.(c)`; `(\\.|$)` is
    one choice, kept whole); past MOST, its top level's alone.
    [REGEX] where it cannot be read."""
    def render(seq):
        return "".join(x if isinstance(x, str) else x[0] + "|".join(render(a) for a in x[1]) + x[2] for x in seq)

    def spelled(seq):
        out = [""]
        for x in seq:
            if isinstance(x, str):
                choices = [x]
            elif x[2] == ")" and all(re.search(r"[A-Za-z0-9]", render(a).replace("\\.", "")) for a in x[1]):
                choices = [x[0] + c + ")" for a in x[1] for c in spelled(a)]  # names: each its own part
            else:
                choices = [render([x])]
            out = [o + c for o in out for c in choices]
            if len(out) > most:
                raise OverflowError
        return out
    try:
        top, end = regex_parse(regex)
        if end != len(regex):
            raise ValueError("unbalanced")
    except (ValueError, IndexError):
        return [regex]
    try:
        return [p for seq in top for p in spelled(seq)]
    except OverflowError:
        return [render(seq) for seq in top]


def regex_unmatched(regex, names):
    """(Stage 1481) REGEX's parts that match none of NAMES (ctest's search, as Python reads it; a part it cannot read is
    taken to match)."""
    out = []
    for p in regex_parts(regex):
        try:
            hit = re.compile(p)
        except re.error:
            continue
        if not any(hit.search(n) for n in names):
            out.append(p)
    return out


def case_names(binary, lsf=""):
    """(Stage 1481) BINARY's test case names (of the files LSF names, if given); None for one that cannot be read."""
    d = os.path.join(ROOT, TEST_DIRS[binary])
    out = []
    for f in sorted(os.listdir(d)):
        if f.endswith(".cpp") and not (lsf and not filter_matches(lsf_pattern(lsf), f)):
            text = open(os.path.join(d, f), encoding="utf-8").read()
            out += [case_text(n[1:-1]) for n in CASE.findall(text)]
    return out


# (Stage 1481) a C++ string's escapes doctest's name holds as their characters: \" \\ \uXXXX \UXXXXXXXX \xHH \n \t
C_ESCAPE = re.compile(r'\\(?:u([0-9A-Fa-f]{4})|U([0-9A-Fa-f]{8})|x([0-9A-Fa-f]{2})|(["\\\'?])|([nt]))')


def case_text(lit):
    """A TEST_CASE's name as doctest holds it, from its C++ literal LIT (its quotes off); None for an escape not read
    (main's "a 40 by 30 \"\\u00d7\"" had turned the check off for every case of lab_tests)."""
    def one(m):
        u = m.group(1) or m.group(2) or m.group(3)
        return chr(int(u, 16)) if u else m.group(4) or {"n": "\n", "t": "\t"}[m.group(5)]
    text = C_ESCAPE.sub(one, lit)
    return None if "\\" in C_ESCAPE.sub("", lit) else text


def entry_hint(binary, pattern, files, names):
    """(Stage 1481) What to type where PATTERN names a test file's entries (lab_tests.table_set.N) and no case."""
    stems = [f[len("test_"):-len(".cpp")] for f in sorted(files) if f.startswith("test_") and f.endswith(".cpp")]
    hit = [st for st in stems if any(filter_matches(pattern, x) for x in (st, f"{binary}.{st}", f"test_{st}.cpp"))]
    spaced = pattern.replace("_", " ")
    cases = spaced != pattern and any(n is not None and filter_matches(spaced, n) for n in names)
    if not hit:
        return f" (its cases are named so: '{spaced}')" if cases else ""
    one = hit[0] if len(hit) == 1 else "(?:" + "|".join(hit) + ")"
    return (f": that is an entry's name, not a case's: RE='^{binary}\\.{one}\\.'"
            + (f", or {'TC' if binary == 'chem_tests' else 'LTC'}='{spaced}' by its cases' names" if cases else ""))


def filter_unknown(o):
    """(Stage 1481) Each TC or LTC pattern no test case is named by, and each LSF name no test file has, said here before
    a runner is asked (doctest runs nothing for one, and the rest pass)."""
    bad = []
    lab = os.listdir(os.path.join(ROOT, TEST_DIRS["lab_tests"]))
    if o.get("lsf"):
        bad += [f"LSF={p}: no test file of lab_tests is so named" for p in lsf_unknown(o["lsf"], lab)]
    for key, binary in (("tc", "chem_tests"), ("ltc", "lab_tests")):
        if not o.get(key):
            continue
        lsf = o.get("lsf") or "" if binary == "lab_tests" else ""
        names = case_names(binary, lsf)
        if None in names:
            continue  # a name not read: not judged here (the runner's count judges it)
        files = os.listdir(os.path.join(ROOT, TEST_DIRS[binary]))
        for p in [x for x in o[key].split(",") if x]:
            if not any(filter_matches(p, n) for n in names):
                bad.append(f"{key.upper()}='{p}': no test case of {binary}" + (" in the files LSF names" if lsf else "")
                           + " is so named" + entry_hint(binary, p, files, case_names(binary)))
    return bad


def doctest_count(binary_path, args, env=None):
    """(Stage 1481) The cases doctest's filter ARGS passes, as its --count says (None: not said)."""
    done = subprocess.run([binary_path, "--count", *args], capture_output=True, text=True, env=env)
    m = re.search(r"passing the current filters: (\d+)", done.stdout + done.stderr)
    return int(m.group(1)) if m else None


def filter_parts_unmatched(r, count):
    """(Stage 1481) Each of R's TC, LTC and LSF names that alone (with the rest of the filter) passes no case, by COUNT(args)."""
    tc = [("TC", p) for p in (r.get("tc") or "").split(",") if p] + [("LTC", p) for p in (r.get("ltc") or "").split(",") if p]
    sf = [f"-sf={lsf_pattern(r['lsf'])}"] if r.get("lsf") else []
    whole_tc = [f"-tc={r.get('tc') or r.get('ltc')}"] if tc else []
    out = [f"{k}='{p}'" for k, p in tc if count([f"-tc={p}", *sf]) == 0]
    out += [f"LSF={p}" for p in (r.get("lsf") or "").split(",") if p.strip() and count([*whole_tc, f"-sf={lsf_pattern(p)}"]) == 0]
    return out


def files_of_filter(sources, tc="", lsf=""):
    """(Stage 901) Of SOURCES {file name: its text}, the files a doctest filter (-tc, -sf='*LSF') can run a case of, with
    those that hold none (doctest's main) and those with a case whose name cannot be read; [] (every file) where no
    case is seen to match, or the filter escapes a character."""
    if "\\" in tc + lsf:
        return []
    keep, hit = [], False
    for f, text in sorted(sources.items()):
        said = len(re.findall(r"\bTEST_CASE\w*\s*\(", text))
        names = [None if re.search(r'\\[^"\\]', n) else re.sub(r"\\(.)", r"\1", n[1:-1]) for n in CASE.findall(text)]
        if lsf and said and not filter_matches(lsf_pattern(lsf), f):
            continue
        read = len(names) == said and None not in names
        found = bool(said) and (not tc or any(n is not None and filter_matches(tc, n) for n in names))
        hit = hit or found
        if not said or not read or found:
            keep.append(f)
    return keep if hit else []


def build_filter(tree, target, r, jobs, env):
    """(Stage 901) TARGET with the test files R's filter names alone; every one where they do not link without the rest."""
    d = os.path.join(ROOT, TEST_DIRS[target])
    sources = {f: open(os.path.join(d, f), encoding="utf-8").read() for f in os.listdir(d) if f.endswith(".cpp")}
    files = files_of_filter(sources, r.get("tc") or r.get("ltc") or "", r.get("lsf") or "")
    if files:
        print(f"remote: {len(files)} of {target}'s {len(sources)} files hold what the filter names: built alone", flush=True)
        if build_tree(tree, [target], jobs, env, files) == 0:
            return 0
        print("remote: they do not build alone: every file", flush=True)
    return build_tree(tree, [target], jobs, env)


def build_tree(tree, targets, jobs, env, files=()):
    """The tree configured and its TARGETS built (every one when empty), of the test sources FILES alone (all when empty)."""
    configure = CONFIGURE[tree].replace(" > /dev/null", f" '-DCHEM_TEST_FILES={';'.join(files)}' > /dev/null")
    return sh(f"{configure} && cmake --build native/build-{tree} -j {jobs}"
              + "".join(f" --target {t}" for t in targets), env)


def parallel_now(shards, train=None, others=None):
    """(Stage 378) How many of a run's SHARDS (their count) run at once while a train's gate runs or waits (TRAIN()
    true): (Stage 408) what every other run leaves of the runners (commit_gate.share_now; OTHERS() their Linux jobs),
    YIELD_PARALLEL at most; else all. A train or runners that cannot be asked (no token, GitHub's error) yield nothing."""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import commit_gate
    api = None
    if train is None or others is None:
        try:
            api = commit_gate.gh_api(os.environ.get("GITHUB_REPOSITORY") or repo())
        except Exception as e:
            print(f"remote: whether a train runs could not be asked ({str(e)[:120]}): every shard at once", flush=True)
            return max(1, shards)
        # (Stage 1331) no hold here: a run of more than one job waited with the Mac's keeper (remote_hold.py, Stage 682)
    k, why = commit_gate.share_now(shards, api, own_run=os.environ.get("GITHUB_RUN_ID"), most=max(YIELD_PARALLEL, REMOTE_LEAST),
                                   train=train, held=others, least=min(max(1, shards), REMOTE_LEAST))
    print(f"remote: {why}", flush=True)
    return k


def runner_build(os_):
    r = load_request()
    env = run_env(r, os_)
    os.makedirs(os.path.join(ROOT, ".ci"), exist_ok=True)
    tree = tree_of(r)
    jobs = CORES[os_]
    rc = 0
    if r["kind"] == "check":
        target = "chem_tests" if r.get("tc") else ("lab_tests" if r.get("ltc") or r.get("lsf") else "")
        taken = bool(r.get("reuse")) and os.path.exists(TAKEN)
        if not (taken and os.path.exists(os.path.join(ROOT, f"native/build-{tree}", target or "lab_tests"))):
            rc = build_filter(tree, target, r, jobs, env) if target else build_tree(tree, [], jobs, env)
        if rc == 0 and target:
            json.dump({"kind": "filter", "shards": [[target]]}, open(os.path.join(ROOT, ".ci", "plan.json"), "w"))
        elif rc == 0:
            listing = json.loads(subprocess.run(["ctest", "--test-dir", f"native/build-{tree}", "--show-only=json-v1"],
                                                cwd=ROOT, capture_output=True, text=True, check=True).stdout)
            share = share_of(r, os_, listing)
            print(f"remote: {len(share)} entries on {os_}", flush=True)
            with open(os.path.join(ROOT, ".ci", "share.txt"), "w") as f:
                f.write(entries_regex(share) if share else "^$")
            unmatched = regex_unmatched(r["regex"], share) if r.get("regex") else []  # (Stage 1481)
            if unmatched:
                print(f"remote: RE='{r['regex']}': {len(unmatched)} of its parts match no entry: {', '.join(unmatched)}", flush=True)
            chosen = whole_sparse(r, len(share))
            if chosen:
                r["sparse"] = chosen
                print(f"remote: over {WHOLE_ENTRIES} entries: a third of their samples, as the gates "
                      f"(LAB_SPARSE={chosen}); SPARSE=1 or THOROUGH=1 takes every sample", flush=True)
            run = "asan-run" if tree == "asan" else "core-run"
            rc = sh(f"make -s {run} {make_vars(r)} GATE_ARGS=\"--regex @.ci/share.txt --plan-out .ci/plan.json "
                    f"--shards {min(r.get('shards') or SHARDS_MOST[os_], SHARDS_MOST[os_])} --cores {jobs}\"", env)
            if rc == 0 and chosen:
                plan_sampled(os.path.join(ROOT, ".ci", "plan.json"), chosen)
            if rc == 0 and unmatched:  # (Stage 1481) each shard says it, the collect fails on it
                pp = os.path.join(ROOT, ".ci", "plan.json")
                plan = json.load(open(pp))
                plan["unmatched"] = [f"RE part '{u}'" for u in unmatched]
                json.dump(plan, open(pp, "w"))
    else:
        targets = r.get("build") or ["chem_tool"]
        if r.get("prepare"):  # (Stage 1697, tools/fail_first.py) a build of the request's own, where the compiler's cache is
            rc = sh(r["prepare"], env)
        elif targets != ["none"]:
            rc = build_tree("core", [] if targets == ["all"] else targets, jobs, env)
        items = expand(r.get("items")) or [""]
        json.dump({"kind": "cmd", "shards": deal(items, r.get("shards") or SHARDS_MOST[os_], r.get("costs"))},
                  open(os.path.join(ROOT, ".ci", "plan.json"), "w"))
    if rc != 0:
        print(f"!! remote: the build failed ({rc})")
        return rc
    plan = json.load(open(os.path.join(ROOT, ".ci", "plan.json")))
    held = [i for i, s in enumerate(plan["shards"]) if s]
    output(shards=json.dumps(held), empty="true" if not held else "false", parallel=parallel_now(len(held)))
    return 0


def write_share(out, share):
    """The share as gate_cache.py's --regex @OUT, its directory made first (Stage 258: `.ci` is there only when the
    gate's state came back from the cache; main's sanitizer jobs found none at 16d48c9b0 and died writing it)."""
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    with open(out, "w") as f:
        f.write(entries_regex(share) if share else "^$")


def left_to_main(share, listing, patterns):
    """(Stage 299) A land's share: SHARE but the entries PATTERNS name and every entry that needs a fixture one of them
    sets up (mac_closure's rule), main's full gate running them after the land (it starts from the land's gate state:
    what the land did not pass, it runs). Returns (kept, left)."""
    main = mac_closure(listing, patterns)
    return [n for n in share if n not in main], [n for n in share if n in main]


def sampled_patterns(tests=None):
    """(Stage 995) The entries of the test files that sample their comparisons (sparse(), native/tests/support/sparse.hpp):
    a regex a file. Read from the sources, so that a file that begins to sample is among them."""
    out = []
    for where, _, files in os.walk(tests or os.path.join(ROOT, "native", "tests")):
        for f in sorted(files):
            if f.startswith("test_") and f.endswith(".cpp"):
                with open(os.path.join(where, f), encoding="utf-8") as src:
                    if re.search(r"\bsparse\(\)", src.read()):
                        out.append(rf"^(chem|lab)_tests\.{re.escape(f[5:-4])}(\.|$)")
    return sorted(out)


def gate_share(os_, build, out, leave=None, only=None):
    """(Stage 224) The CI gate's share of a tree's every entry on OS_ (linux: all but the Mac's closure; macos: the
    closure), as gate_cache.py's --regex @OUT; prints how many. (Stage 299) LEAVE: a file of the entries a land's gate
    leaves to main's (tools/ci/main_only.txt); (Stage 472) ONLY: those alone (verify-main's six-hourly run of them);
    (Stage 995) ONLY "sampled": the entries of the files that sample (samples.yml)."""
    if os_ not in ("linux", "macos"):
        raise SystemExit(f"remote: share needs linux or macos, not {os_}")
    listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], cwd=ROOT,
                                        capture_output=True, text=True, check=True).stdout)
    share = share_of({"kind": "check"}, os_, listing)
    left = []
    if leave or only:
        share, left = left_to_main(share, listing, sampled_patterns() if only == "sampled" else mac_patterns(leave or only))
    if only:
        share, left = left, []
    write_share(out, share)
    print(f"remote: the gate's {os_} share: {len(share)} of {len(listing.get('tests', []))} entries"
          + (f"; {len(left)} left to main's verification ({os.path.relpath(leave, ROOT)}): {', '.join(left)}" if leave else "")
          + (f", those of {os.path.relpath(only, ROOT)} alone: {', '.join(share)}" if only else ""), flush=True)
    return 0


# (Stage 732) a remote command's items run this many at once on a runner where the request says so (--together K), and a
# smooth walk's (`chem_tool smooth {item}`) TOGETHER_WALK: a walk keeps 1.3 to 1.8 of a runner's 4 cores busy (measured,
# run 51040888077: separate 5:12 for 360 s of CPU) and 160 to 210 MB, and its findings are the same under load (its
# clock is its own, Stage 529: the walks of LAB_THREADS 2 and 4 were byte for byte alike but for their seconds)
TOGETHER_WALK = 4  # (Stage 973; two since 732) smooth walks at once on a runner, a thread each: 29 % less than two with two each
TOGETHER_MOST = 8


def together_of(r):
    k = r.get("together")
    if k is None:
        k = TOGETHER_WALK if re.search(r"\bsmooth\s+[\"']?\{item\}", r.get("command") or "") else 1
    return max(1, min(TOGETHER_MOST, int(k)))


def runner_shard(os_, index):
    r = load_request()
    env = run_env(r, os_)
    plan = json.load(open(os.path.join(ROOT, ".ci", "plan.json")))
    out = os.path.join(ROOT, ".ci", "out")
    os.makedirs(out, exist_ok=True)
    log = os.path.join(out, f"{os_}-{index}.log")
    t0 = time.time()
    if plan.get("remote_sparse"):
        r["sparse"] = plan["remote_sparse"]  # (Stage 1113)
    status = {"os": os_, "index": index, "rc": 0, "failed": [], "count": 0}
    if any(r.get(k) for k in FILTERS):  # (Stage 1453) judged over the whole run: did the filter reach any test?
        status["filter"] = r.get("what") or "a filter"
        status["unmatched"] = list(plan.get("unmatched", []))  # (Stage 1481) a part of it that reached none
    tree = tree_of(r)
    build = f"native/build-{tree}"
    asan_env = "CHEM_SWEEP_WORLDS=300 LAB_CHECK=0 " if tree == "asan" else ""
    sparse = f"LAB_SPARSE={sparse_of(r)} "
    if plan.get("kind") == "filter":
        binary = plan["shards"][0][0]
        args = (f"-tc='{r['tc']}'" if r.get("tc") else "") + (f" -tc='{r['ltc']}'" if r.get("ltc") else "") + \
            (f" -sf='{lsf_pattern(r['lsf'])}'" if r.get("lsf") else "")
        status["rc"] = sh(f"{asan_env}{sparse}{build}/{binary} {args}", env, log)
        status["unit"], status["count"] = "filter", 1
        status["cases"] = doctest_cases(open(log).read() if os.path.isfile(log) else "")  # (Stage 1453)
        status["unmatched"] += filter_parts_unmatched(r, lambda a: doctest_count(os.path.join(ROOT, build, binary), a, env))  # (Stage 1481)
        if status["rc"]:
            status["failed"] = [f"{binary} {args}"]
    elif plan.get("kind") == "cmd":
        items = plan["shards"][index]
        status["unit"], status["count"] = "items", len(items)
        k = together_of(r)
        status["together"] = k
        if k == TOGETHER_WALK and r.get("together") is None:
            env.setdefault("LAB_THREADS", "1")  # (Stage 973: starting a second thread for each few samples cost more than it gave)

        def one(i, item):
            d = os.path.join(out, out_name(item))
            os.makedirs(d, exist_ok=True)
            cmd = r["command"].replace("{item}", item)
            e = dict(env, ITEM=item, OUT=d)
            own = log if k == 1 else f"{log}.{i}"
            with open(own, "a") as f:
                f.write(f"\n=== {item or '(once)'}: {cmd}\n")
            return sh(cmd, e, own)
        if k == 1:
            rcs = [one(i, item) for i, item in enumerate(items)]
        else:  # (Stage 732) K items at once, each its own log, joined in their order
            import concurrent.futures
            with concurrent.futures.ThreadPoolExecutor(max_workers=k) as pool:
                rcs = list(pool.map(lambda a: one(*a), enumerate(items)))
            with open(log, "a") as f:
                for i in range(len(items)):
                    try:
                        with open(f"{log}.{i}") as g:
                            f.write(g.read())
                        os.remove(f"{log}.{i}")
                    except OSError:
                        pass
        for item, rc in zip(items, rcs):
            if rc:
                status["failed"].append(f"{item or 'the command'} (exit {rc})")
                status["rc"] = rc
    else:
        run = "asan-run" if tree == "asan" else "core-run"
        results = os.path.join(out, f"results-{os_}-{index}.json")
        status["rc"] = sh(f"make -s {run} {make_vars(r)} GATE_ARGS=\"--plan .ci/plan.json --index {index} "
                          f"--results-out {results}\"", env, log)
        try:
            res = json.load(open(results))
            status["count"] = len(res["ran"])
            status["failed"] = sorted(set(res["ran"]) - set(res["ok"]))
        except (OSError, ValueError, KeyError):
            status["failed"] = status["failed"] or ["(no results: the shard's log)"]
        for f in ("Testing/Temporary/LastTest.log",):
            p = os.path.join(ROOT, build, f)
            if status["failed"] and os.path.isfile(p):
                subprocess.run(["cp", p, os.path.join(out, f"{os_}-{index}-LastTest.log")])
    status["seconds"] = time.time() - t0
    json.dump(status, open(os.path.join(out, f"status-{os_}-{index}.json"), "w"), indent=1)
    print(open(log).read()[-20000:] if os.path.isfile(log) else "")
    return 0 if status["rc"] == 0 and not status["failed"] else 1


def runner_collect(d):
    statuses = []
    for root, _, files in os.walk(d):
        for f in files:
            if f.startswith("status-") and f.endswith(".json"):
                statuses.append(json.load(open(os.path.join(root, f))))
    expected = []
    for os_ in ("linux", "macos"):
        try:
            expected += [(os_, i) for i in json.loads(os.environ.get(f"SHARDS_{os_.upper()}") or "[]")]
        except ValueError:
            pass
    text, ok = summary_of(statuses, expected)
    for k in ("LINUX", "MACOS"):
        if os.environ.get(f"BUILD_{k}") not in (None, "", "success", "skipped"):
            ok = False
            text = text.replace("**remote: every shard passed**", "**remote: FAILED**")
            text += f"- the {k.lower()} build: **{os.environ[f'BUILD_{k}']}** (its job's log)\n"
    if not statuses and not expected and all(os.environ.get(f"BUILD_{k}") in (None, "", "skipped") for k in ("LINUX", "MACOS")):
        ok, text = False, "**remote: FAILED**: nothing ran\n"
    open(os.path.join(d, "summary.md"), "w").write(text)
    print(text)
    step = os.environ.get("GITHUB_STEP_SUMMARY")
    if step:
        open(step, "a").write(text)
    return 0 if ok else 1


# ---------------------------------------------------------------- the self-test (ctest remote_self_test)

def self_test_1113():
    """(Stage 1113) A check of nearly every test samples as the gates; one that asks its sampling, or is narrow, as before."""
    import tempfile
    assert whole_sparse({}, WHOLE_ENTRIES + 1) == WHOLE_SPARSE and whole_sparse({}, WHOLE_ENTRIES) is None
    for asked in ({"sparse": 1}, {"thorough": True}, {"asan": True}):
        assert whole_sparse(asked, 5000) is None, asked
    assert sparse_of({"thorough": True}) == 1 and sparse_of({"sparse": whole_sparse({}, 5000)}) == 3
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "plan.json")
        with open(path, "w") as f:
            json.dump({"shards": [["a"]]}, f)
        plan_sampled(path, 3)
        assert json.load(open(path)) == {"shards": [["a"]], "remote_sparse": 3}


def self_test_417():
    """(Stage 417) An unfiltered check is the branch's gate: waited for and said; nothing to wait for, said."""
    assert unfiltered({}) and unfiltered({"area": "lab", "shards": 4}) and unfiltered({"os": "auto", "no_wait": True})
    for k in ("regex", "entries", "tc", "ltc", "lsf", "asan", "sparse"):
        assert not unfiltered({k: 1}), k

    def fake_git(dirty="", pushed=True, parents=("h", "p1", "p2"), changed=("docs/TDD_9.md",)):
        def g(*a):
            out, rc = "", 0
            if a[0] == "status":
                out = dirty
            elif a[0] == "rev-parse":
                out = "stage-9" if "--abbrev-ref" in a else "h"
            elif a[0] == "merge-base":
                rc = 0 if pushed else 1
            elif a[0] == "rev-list":
                out = "\n".join(parents)
            elif a[0] == "diff":
                out = "\n".join(changed)
            return subprocess.CompletedProcess(a, rc, out, "")
        return g
    said = []
    run = lambda states, **kw: branch_gate(git_=kw.pop("git_", fake_git()), result=lambda sha: states[sha].pop(0)
                                           if isinstance(states[sha], list) else states[sha],
                                           failures=lambda url: {"entries": {"core": ["x.1"]}, "why": []},
                                           sleep=lambda s: None, most=60, say=said.append, **kw)
    assert run({"h": [("queued", "u"), ("running", "u"), ("ok", "u")]}) == 0
    assert run({"h": ("failed", "u")}) == 1 and any("x.1" in t for t in said)
    # (Stage 1458) a gate that passed says what it left out, and is not failed by it, nor by GitHub away as it is asked
    def away(url):
        raise ci.Offline("away")
    for failures, word in ((lambda url: {"left": {"limit": ["a"], "cover": ["b"]}}, "2 tests the change reaches were NOT run"),
                           (lambda url: {"entries": {}}, ""), (away, "not read")):
        said.clear()
        assert gate_outcome("h", "h", "ok", "u/actions/runs/7/job/8", False, None, failures, None, 1, said.append) == 0
        assert len(said) == 1 + bool(word) and word in said[-1], said
    # (Stage 1516) a run GitHub lists late: "none" for a while, then found; "none" past the grace: believed
    clock = [0.0]
    def tick(s):
        clock[0] += s
    seq = [("none", ""), ("none", ""), ("running", "u"), ("ok", "u")]
    said.clear()
    assert gate_outcome("h", "h", "queued", "", False, lambda sha: seq.pop(0), lambda url: {}, tick, 3600, said.append,
                        now=lambda: clock[0]) == 0 and not seq and "ok" in said[-1], said
    clock[0], said[:] = 0.0, []
    assert gate_outcome("h", "h", "queued", "", False, lambda sha: ("none", ""), lambda url: {}, tick, 3600, said.append,
                        now=lambda: clock[0]) == NOT_ASKED and NONE_GRACE_S <= clock[0] <= NONE_GRACE_S + GATE_POLL_S, clock
    assert ": none" in said[-2] and said[-1].startswith("NOT ASKED:"), said
    # a documents' push ran no gate: its newest gated ancestor's
    said.clear()
    assert run({"h": ("none", ""), "p1": ("ok", "u1")}) == 0 and any("p1" in t and "newest gated" in t for t in said)
    # (Stage 477) none judges HEAD (none in reach, or code since the newest): HEAD's asked, then waited for
    asks = []
    refuse = lambda: asks.append("no") or 2
    assert run({"h": ("none", ""), "p1": ("cancelled", ""), "p2": ("none", "")}, asker=refuse) == NOT_ASKED and asks == ["no"]
    ask_ok = lambda: asks.append("h") or 0
    assert run({"h": [("none", ""), ("queued", "u"), ("ok", "u")], "p1": ("ok", "u1")},
               git_=fake_git(changed=("native/x.cpp",)), asker=ask_ok) == 0 and asks[-1] == "h"
    assert run({"h": [("none", ""), ("none", ""), ("ok", "u")], "p1": ("none", ""), "p2": ("none", "")}, asker=ask_ok) == 0
    assert run({}, git_=fake_git(dirty=" M native/x.cpp")) == NOT_ASKED   # an edit not committed
    assert run({}, git_=fake_git(pushed=False)) == NOT_ASKED              # a commit not pushed
    assert run({"h": [("running", "u")] * 9}, no_wait=True) == 0  # not waited for: said
    assert run({"h": ("offline", "")}) == 3
    # the gate's state: its workflow run's under way, its verdict's once ended; ended with no verdict: none ran
    w = lambda status, conclusion=None: [{"status": status, "conclusion": conclusion, "created_at": "t", "html_url": "w"}]
    assert stage_state("s", runs=lambda s_: [], check=None) == ("none", "")
    assert stage_state("s", runs=lambda s_: w("queued"), check=None) == ("queued", "w")
    assert stage_state("s", runs=lambda s_: w("in_progress"), check=None) == ("running", "w")
    assert stage_state("s", runs=lambda s_: w("completed", "cancelled"), check=None) == ("cancelled", "w")
    assert stage_state("s", runs=lambda s_: w("completed", "success"), check=lambda s_: ("none", "")) == ("none", "")
    assert stage_state("s", runs=lambda s_: w("completed", "failure"), check=lambda s_: ("failed", "v")) == ("failed", "v")


def self_test_1789():
    """(Stage 1789) A gate red by main's known failures alone passed, and names them; one failure beside them, or none known, failed."""
    def outcome(verdict):
        said = []
        rc = gate_outcome("h", "h", "failed", "u", False, None, lambda url: {"entries": {"lab": ["lab_tests.rekey.2"]}, "why": []}, None, 1, said.append,
                          judged=lambda sha: (verdict, "lab_tests.rekey.2"))
        return rc, said[-1]
    rc, last = outcome("main")
    assert rc == 0 and "PASSED but for main's own known failures (lab_tests.rekey.2)" in last, last
    for verdict in ("failed", "records", None):
        rc, last = outcome(verdict)
        assert rc == 1 and "PASSED" not in last, (verdict, last)


def self_test_723():
    """(Stage 723) The commit gate away: HEAD's where clean, a snapshot's where edited; asked on the branch where its
    pushed tip is that commit, else on a gate/ ref pushed, waited for and deleted; the branch never pushed."""
    def g(dirty=""):
        def f(*a):
            out = {"status": dirty, "rev-parse": "stage-9" if "--abbrev-ref" in a else "h"}.get(a[0], "")
            return subprocess.CompletedProcess(a, 0, out, "")
        return f
    def run(dirty="", tip="h", states=("ok",), ask_rc=0, no_wait=False, branch=None):
        pushed, asked, said, left = [], [], [], list(states)
        rc = gate_away(no_wait=no_wait, git_=branch or g(dirty), snap=lambda: "s" * 40, tip=lambda b: tip,
                       push=lambda spec: pushed.append(spec) or True,
                       asker=lambda: asked.append(1) or ask_rc,
                       result=lambda sha: (left.pop(0) if len(left) > 1 else left[0], "u"),
                       failures=lambda url: {"entries": {"core": ["x.1"]}, "why": []},
                       sleep=lambda s: None, most=60, say=said.append)
        return rc, pushed, said
    # clean, the branch's pushed tip: asked there, nothing pushed
    rc, pushed, said = run(states=("queued", "running", "ok"))
    assert rc == 0 and pushed == [] and any("stage-9)" in t for t in said), said
    # clean, not pushed: HEAD to a gate ref, asked, then the ref deleted; the branch untouched
    rc, pushed, said = run(tip="old")
    assert rc == 0 and pushed == ["h:refs/heads/gate/stage-9/h", ":refs/heads/gate/stage-9/h"], pushed
    # edited: the snapshot's gate, failed and said
    rc, pushed, said = run(dirty=" M native/x.cpp", states=("failed",))
    ss = "s" * 9
    assert rc == 1 and pushed == ["s" * 40 + f":refs/heads/gate/stage-9/{ss}", f":refs/heads/gate/stage-9/{ss}"], pushed
    assert any("x.1" in t for t in said)
    # not asked: 2, the ref deleted all the same; not waited for: the ref left for prune
    rc, pushed, _ = run(tip="old", ask_rc=2)
    assert rc == NOT_ASKED and pushed[-1] == ":refs/heads/gate/stage-9/h"
    rc, pushed, _ = run(tip="old", no_wait=True, states=("running",))
    assert rc == 0 and pushed == ["h:refs/heads/gate/stage-9/h"]
    # main, a land's or a gate ref's own branch: no branch gate
    main = lambda *a: subprocess.CompletedProcess(a, 0, "main" if "--abbrev-ref" in a else "h", "")
    assert run(branch=main)[0] == NOT_ASKED
    assert gate_ref("stage-9", "abcdef0123456") == "gate/stage-9/abcdef012"


def self_test_682():
    """(Stage 682) The older run of the same command replaced; a hold waited for and said."""
    a = {"kind": "cmd", "command": "x {item}", "items": ["p"], "made": 1, "what": "x", "shards": 2}
    jobs = [{"started_at": "2026-12-21T10:00:00Z", "completed_at": "2026-12-21T10:30:00Z", "conclusion": "success"},
            {"started_at": "2026-12-21T10:00:00Z", "completed_at": "2026-12-21T10:00:00Z", "conclusion": "skipped"}, {"started_at": None}]
    assert runner_minutes(jobs) == 30
    assert costs_log() != runs_log(), "a cost is no run: no line without a ref goes in the runs' log"
    past = [{"command": "x", "items": 10, "runner_min": 50.0}, {"ref": "r", "command": "x"}]
    assert expected_minutes("x", 4, past) == 20 and expected_minutes("y", 4, past) is None
    assert same_of(a) == same_of({**a, "made": 2, "shards": 3}) != same_of({**a, "items": ["q"]})
    global notes
    saved, kept = notes, {k: os.environ.pop(k, None) for k in ("REMOTE_HELD_DIR", "REMOTE_KEEP")}
    with tempfile.TemporaryDirectory() as d:
        os.environ["REMOTE_HELD_DIR"] = d
        try:
            n = lambda sha, branch="stage-9", same="s": {"ref": ref_name(branch, sha), "sha": sha, "same": same}
            notes = lambda: [n("a"), n("b"), n("c", same="t"), n("d", "stage-90"), n("e"), n("f")]
            for sha, state in (("a", "held"), ("f", "dropped")):
                remote_hold.write({**n(sha), "state": state, "why": "w", "made": 1, "jobs": 3, "what": "x"})
            runs, cancelled = {"b": {"id": 7, "status": "queued"}, "e": {"id": 8, "status": "completed"}}, []
            drop, dropped = remote_hold.drop, []
            remote_hold.drop = lambda e, why: dropped.append(e["sha"])
            with contextlib.redirect_stdout(io.StringIO()) as out:
                gone = replace_older("stage-9", "s", runs.get, cancelled.append)
                os.environ["REMOTE_KEEP"] = "1"
                assert replace_older("stage-9", "s", runs.get, cancelled.append) == []
            assert (dropped, cancelled, len(gone)) == (["a"], [7], 2), (dropped, cancelled, gone)
            remote_hold.drop = drop
            looks = []

            def sleep(s):
                looks.append(s)
                remote_hold.write({**remote_hold.read("a"), "state": "pushed"})
            alive, remote_hold.alive = remote_hold.alive, lambda: True
            with contextlib.redirect_stdout(io.StringIO()) as out:
                assert wait_held(n("a"), sleep) is None and len(looks) == 1 and wait_held(n("zz")) is None
                assert wait_held(n("f")) == "w"
            remote_hold.alive = alive
            assert "held on this Mac" in out.getvalue() and "started" in out.getvalue(), out.getvalue()
        finally:
            notes = saved
            os.environ.pop("REMOTE_HELD_DIR", None)
            os.environ.pop("REMOTE_KEEP", None)
            os.environ.update({k: v for k, v in kept.items() if v is not None})


def self_test_732():
    """(Stage 732) a walk's items three at once on a runner, each its own log joined in order; others one at a time."""
    global ROOT
    assert together_of({"command": "timeout 3000 $(find . -name chem_tool) smooth {item} --json > $OUT/w.json"}) == TOGETHER_WALK
    import tempfile as _t  # (Stage 995) the sampled files read from the sources, whole names alone
    with _t.TemporaryDirectory() as d:
        for name, text in (("test_a.cpp", "x += sparse();"), ("test_b.cpp", "is_sparse(); // sparse"), ("test_ab.cpp", "for (;; i += 4 * sparse()) {}"), ("notes.txt", "sparse()")):
            open(os.path.join(d, name), "w").write(text)
        got = sampled_patterns(d)
        assert got == [r"^(chem|lab)_tests\.a(\.|$)", r"^(chem|lab)_tests\.ab(\.|$)"], got
        assert re.search(got[0], "lab_tests.a.3") and not re.search(got[0], "lab_tests.ab.3")
    assert len(sampled_patterns()) >= 20, "the lab's sampled tests"
    assert together_of({"command": 'chem_tool smooth "{item}" --json'}) == TOGETHER_WALK
    assert together_of({"command": "chem_tool verify {item}"}) == 1 and together_of({"command": "x {item}", "together": 2}) == 2
    assert together_of({"command": "chem_tool smooth {item}", "together": 1}) == 1 and together_of({"command": "x", "together": 99}) == TOGETHER_MOST
    import tempfile
    kept = ROOT
    with tempfile.TemporaryDirectory() as d:
        ROOT = d
        try:
            os.makedirs(os.path.join(d, ".remote"))
            os.makedirs(os.path.join(d, ".ci"))
            items = ["a", "b", "c"]
            json.dump({"kind": "cmd", "command": "sleep 1; echo {item} > $OUT/got; [ {item} != b ]", "together": 3},
                      open(os.path.join(d, REQUEST), "w"))
            json.dump({"kind": "cmd", "shards": [items]}, open(os.path.join(d, ".ci", "plan.json"), "w"))
            t0 = time.time()
            with contextlib.redirect_stdout(io.StringIO()):
                rc = runner_shard("linux", 0)
            took = time.time() - t0
            st = json.load(open(os.path.join(d, ".ci", "out", "status-linux-0.json")))
            assert rc == 1 and st["failed"] == ["b (exit 1)"] and st["together"] == 3, st
            assert took < 2.5, took  # (three seconds' sleep in one)
            for i in items:
                assert open(os.path.join(d, ".ci", "out", i, "got")).read().strip() == i
            log = open(os.path.join(d, ".ci", "out", "linux-0.log")).read()
            assert log.index("=== a") < log.index("=== b") < log.index("=== c"), log
            assert not [f for f in os.listdir(os.path.join(d, ".ci", "out")) if f.startswith("linux-0.log.")]
        finally:
            ROOT = kept


def self_test_789():
    """(Stage 789) A check on a pushed tip its branch's gate ran on takes that gate's tree, kit and passes."""
    log = ("2026-12-22T10:00:00Z ##[group]Run ./.github/actions/merge-main\n2026-12-22T10:00:00Z with:\n"
           "2026-12-22T10:00:00Z   rev: 11c484242" + "a" * 31 + "\n"
           "2026-12-22T10:00:09Z gated on the branch merged with main's 11c484242: 0123456789\n")
    assert main_of_log(log) == "11c484242" + "a" * 31
    assert main_of_log(log.replace("  rev: ", "  r: "), expand=lambda short: short + "-full") == "11c484242-full"
    assert main_of_log("main's 11c484242 is in the branch already: gated as it is") == ""
    assert main_of_log("::warning::the branch conflicts with main's 11c484242: gated alone (merge main ...)") == ""
    assert main_of_log("nothing of the merge") is None
    script = ('[36;1m  echo "main\'s ${rev:0:9} is in the branch already: gated as it is"[0m\n'
              '[36;1m  echo "::warning::the branch conflicts with main\'s ${rev:0:9}: gated alone (merge main)"[0m\n')
    assert main_of_log(script + log) == "11c484242" + "a" * 31  # the script's own lines are not its outcome

    def fake_git(dirty="", pushed=True, parents=("h", "p1"), changed=("docs/TDD_9.md",)):
        def g(*a):
            out = {"status": dirty, "rev-list": "\n".join(parents), "diff": "\n".join(changed)}.get(a[0], "")
            if a[0] == "rev-parse":
                out = "stage-9" if "--abbrev-ref" in a else "h"
            return subprocess.CompletedProcess(a, 0 if a[0] != "merge-base" or pushed else 1, out, "")
        return g
    url = "https://github.com/o/r/actions/runs/77/job/5"
    said = []

    def reuse(states, main="m" * 40, **kw):
        return gate_reuse(kw.pop("o", {"area": "lab", "regex": "x"}), git_=kw.pop("git_", fake_git()),
                          result=lambda c: states.get(c, ("none", "")), main_of=lambda run: main, say=said.append)
    assert reuse({"h": ("passed", url)}) == {"branch": "stage-9", "gate": "h", "run": 77, "main": "m" * 40}
    assert reuse({"h": ("failed", url)}, main="")["main"] == ""  # a failed gate's passes count; gated alone: no merge
    assert reuse({"p1": ("passed", url)})["gate"] == "p1"  # documents alone since the commit gated
    assert reuse({"p1": ("passed", url)}, git_=fake_git(changed=("native/core/x.cpp",))) is None
    assert reuse({"h": ("passed", url)}, main=None) is None and "not read" in said[-1]
    assert reuse({"h": ("passed", url)}, git_=fake_git(dirty=" M native/x.cpp")) is None and "edits" in said[-1]
    assert reuse({"h": ("passed", url)}, git_=fake_git(pushed=False)) is None and "origin/stage-9" in said[-1]
    assert reuse({}) is None and "no gate ran" in said[-1]
    assert reuse({"h": ("passed", url)}, o={"asan": True}) is None
    env = run_env({"reuse": {"main": ""}}, "linux")
    assert (env["GATE_CACHE"], env["GATE_IMPACT"], env["CHEM_GEN_CACHE"]) == ("1", "1", "on")
    assert run_env({}, "linux")["GATE_CACHE"] == "0"
    assert ci.kit_key("core", tree_of=lambda r, p: "-") == ci.kit_key("core", tree_of=lambda r, p: "-")
    assert ".remote" in ci.KIT_FREE_TOP


def self_test_1481():
    """(Stage 1481) Each part of a filter that names nothing is said: before the runners where the sources tell, else
    on them; a gate never asked is NOT_ASKED, said last."""
    watch = r"^lab_tests\.layers_boil|^verify_golden\.(alum\.0$|(ethanol_rises|gravimetric|sulfate)\.)"
    parts = regex_parts(watch)
    assert len(parts) == 5 and all(re.compile(p) for p in parts), parts
    names = ["lab_tests.layers_boil.0", "lab_tests.layers_boil_user.2", "verify_golden.alum.0", "verify_golden.gravimetric",
             "verify_golden.sulfate.1"]
    # stage-1452's run 51857698923: gravimetric is unparted, so "gravimetric\." matched nothing, and it passed
    lost = regex_unmatched(watch, names)
    assert len(lost) == 2 and "ethanol_rises" in lost[0] and "gravimetric" in lost[1], lost
    assert regex_unmatched(r"^verify_golden\.(alum\.0$|(gravimetric|sulfate)(\.|$))", names) == []
    assert regex_parts("a(b|c)*d") == ["a(b|c)*d"], "a quantified group is not spelled out"
    assert regex_parts("x[|(]y|z") == ["x[|(]y", "z"], "a class's | and ( are its own"
    assert regex_parts(r"^v\.(g|s)(\.|$)") == [r"^v\.(g)(\.|$)", r"^v\.(s)(\.|$)"], "punctuation's choice is one part"
    assert regex_parts("a(b|c") == ["a(b|c"], "unread: whole"
    assert len(regex_parts("(a|b)(c|d)(e|f)", most=4)) == 1, "past MOST: the top level alone"
    assert regex_unmatched(entries_regex(["a.1", "b.2"]), ["a.1"]) == [r"^(?:b\.2)$"], "a gone entry of ENTRIES is named"
    # the summary fails on a part, naming it, though the run ran tests
    text, ok = summary_of([{"os": "linux", "index": 0, "rc": 0, "failed": [], "count": 5, "filter": "check regex=x",
                            "unmatched": ["RE part 'b'"]}], [("linux", 0)])
    assert not ok and "RE part 'b'" in text and "matched nothing" in text, text
    text, ok = summary_of([{"os": "linux", "index": 0, "rc": 0, "failed": [], "count": 5, "filter": "check regex=x", "unmatched": []}],
                          [("linux", 0)])
    assert ok, text
    # TC, LTC, LSF on the runner: each name by doctest's own count
    counts = {"-tc=table set*": 3, "-tc=table_set*": 0, "-sf=*test_table_set.cpp": 3, "-sf=*test_nope.cpp": 0}
    assert filter_parts_unmatched({"ltc": "table set*,table_set*"}, lambda a: counts[a[0]]) == ["LTC='table_set*'"]
    assert filter_parts_unmatched({"lsf": "test_table_set.cpp,test_nope.cpp"}, lambda a: counts[a[-1]]) == ["LSF=test_nope.cpp"]
    # a case's name read through its literal's escapes; one not read is None (and only that one)
    assert case_text(r'a 40 by 30 \"\u00d7\" read') == 'a 40 by 30 "\u00d7" read'
    assert case_text(r'tab\there \\ \x41') == "tab\there \\ A" and case_text(r'odd \q') is None
    assert None not in case_names("lab_tests"), "every lab_tests case's name read"
    # here, from the sources: Mishap's LTC='table_set*' (its cases are "table set: ...") is told what to type
    if os.path.isfile(os.path.join(ROOT, TEST_DIRS["lab_tests"], "test_table_set.cpp")):
        bad = filter_unknown({"ltc": "table_set*"})
        assert len(bad) == 1 and "RE='^lab_tests\\.table_set\\.'" in bad[0] and "LTC='table set*'" in bad[0], bad
        assert filter_unknown({"ltc": "table set*"}) == []
        assert filter_unknown({"ltc": "table set*", "lsf": "test_table_set.cpp"}) == []
        assert len(filter_unknown({"ltc": "table set*", "lsf": "test_shock.cpp"})) == 1, "a case outside the files LSF names"
    bad = filter_unknown({"tc": "no test is named this*,measured*", "lsf": ""})
    assert len(bad) == 1 and "no test is named this*" in bad[0], bad
    assert len(filter_unknown({"lsf": "test_shock.cpp,test_nope.cpp"})) == 1
    said = []
    assert not_asked("x", said.append) == NOT_ASKED and said == ["NOT ASKED: x"] and NOT_ASKED not in (0, 1, 2, 3)


def self_test():
    self_test_789()
    self_test_682()
    self_test_732()
    assert [poll_after(a) for a in (0, 300, 900, 7200)] == [60, 60, 90, 180]  # (Stage 676)
    # (Stage 378) a train's gate under way: a few shards at a time; none, or not to be asked: all
    with contextlib.redirect_stdout(io.StringIO()):
        none = lambda: (0, {})
        assert parallel_now(8, lambda: True, none) == YIELD_PARALLEL and parallel_now(8, lambda: False, none) == 8
        assert parallel_now(2, lambda: True, none) == 2 and parallel_now(0, lambda: True, none) == 1
        # (Stage 408) the others' share; (Stage 501) three at least, on twenty runners; (Stage 722) all eight on forty
        import commit_gate
        live = (commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS)
        try:
            commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = 20, 3, 14, 14
            assert parallel_now(8, lambda: True, lambda: (5, {"stage.yml": 5})) == 3
            assert parallel_now(8, lambda: True, lambda: (130, {"remote.yml": 130}, 40)) == REMOTE_LEAST, "(Stage 755) never one for life"
        finally:
            commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = live
        try:  # (Stage 729) forty where the repository variable says so
            commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = 40, 6, 34, 26
            yielded, globals()["YIELD_PARALLEL"] = YIELD_PARALLEL, 8
            assert parallel_now(8, lambda: True, lambda: (5, {"stage.yml": 5})) == 8
        finally:
            commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = live
            globals()["YIELD_PARALLEL"] = yielded

        def refused():
            raise RuntimeError("HTTP 502")
        assert parallel_now(8, refused, none) == 8 and parallel_now(8, lambda: True, refused) == 8
    globals()["judged_as_landed"] = lambda sha: ("failed", "")  # (Stage 1789: no made-up commit asked of GitHub)
    self_test_417()
    self_test_1481()
    self_test_1113()
    self_test_1789()
    self_test_723()
    pats = ["demo_record", r"lab_tests\.state\."]
    def t(name, setup=None, required=None):
        props = ([{"name": "FIXTURES_SETUP", "value": [setup]}] if setup else []) + \
            ([{"name": "FIXTURES_REQUIRED", "value": [required]}] if required else [])
        return {"name": name, "properties": props}
    listing = {"tests": [t("chem_tests.acidity.1"), t("lab_tests.state.3"), t("demo_record", setup="demo"),
                         t("lab_tests.lab.14.0", required="demo"), t("lab_tests.ui.2")]}
    names = [x["name"] for x in listing["tests"]]
    # the Mac's: those named, and what needs a fixture one of them sets up
    assert mac_closure(listing, pats) == {"lab_tests.state.3", "demo_record", "lab_tests.lab.14.0"}
    # (Stage 263) Linux alone: a check's share there is every entry but the Mac's; the Mac's named, left to this Mac
    req = {"kind": "check", "area": "all"}
    assert split(req, listing, pats) == {"linux": None}
    lin = share_of(req, "linux", listing, pats)
    assert lin == ["chem_tests.acidity.1", "lab_tests.ui.2"], lin
    assert sorted(left_to_the_mac(req, listing, pats)) == ["demo_record", "lab_tests.lab.14.0", "lab_tests.state.3"]
    assert left_to_the_mac({"kind": "check", "area": "core"}, listing, pats) == []
    # asked for Linux: every entry there, none left
    assert share_of({"kind": "check", "os": "linux"}, "linux", listing, pats) == names
    assert left_to_the_mac({"kind": "check", "os": "linux", "area": "all"}, listing, pats) == []
    # macOS refused; a filter: Linux
    for refused in ({"kind": "check", "os": "macos"}, {"kind": "check", "os": "windows"}):
        try:
            split(refused, listing, pats)
            raise AssertionError(refused)
        except SystemExit:
            pass
    assert split({"kind": "check", "ltc": "journal*"}, listing, pats) == {"linux": None}
    # (Stage 1314) several files, starred or not: each run, and one that is none of them said
    two = {f"test_{k}.cpp": f'TEST_CASE("{k}") {{' for k in "abc"}
    for said in ("test_a.cpp,test_b.cpp", "test_a.cpp,*test_b.cpp"):
        assert files_of_filter(two, lsf=said) == ["test_a.cpp", "test_b.cpp"], said
        assert all(filter_matches(lsf_pattern(said), f"/x/native/tests/game/test_{k}.cpp") for k in "ab"), said
    assert lsf_pattern("test_a.cpp") == "*test_a.cpp" and lsf_unknown("test_a.cpp,test_z.cpp", two) == ["test_z.cpp"] and lsf_unknown("", two) == []
    assert lsf_said("test_a.cpp,test_z.cpp", two).startswith("LSF: 1 test files: test_a.cpp\n!! LSF: no test file is named test_z.cpp")
    assert lsf_entry_prefix("test_state.cpp") == "lab_tests.state."
    # (Stage 901) the files a filter names, with doctest's main and one whose case's name is no plain string
    src = {"test_main.cpp": "#define DOCTEST_CONFIG_IMPLEMENT\n", "test_a.cpp": 'TEST_CASE("Journal: kept (Stage 1)") {}\nTEST_CASE("b") {}',
           "test_b.cpp": 'TEST_CASE("ghost: x" * doctest::skip()) {}'}
    assert files_of_filter(src, "journal*") == ["test_a.cpp", "test_main.cpp"]
    assert files_of_filter(src, "nothing*,*ghost?*") == ["test_b.cpp", "test_main.cpp"]
    assert files_of_filter(src, "", "test_b.cpp") == ["test_b.cpp", "test_main.cpp"]
    assert files_of_filter(src, "journal*", "test_b.cpp") == [] and files_of_filter(src, "journal") == []
    assert files_of_filter({**src, "test_c.cpp": 'TEST_CASE("a " "ghost") {}', "test_d.cpp": 'TEST_CASE_TEMPLATE("t", T, int) {}'}, "b") \
        == ["test_a.cpp", "test_c.cpp", "test_d.cpp", "test_main.cpp"]
    assert files_of_filter(src, "a\\,b") == []
    esc = {"test_e.cpp": 'TEST_CASE("the \\"ghost\\" row") {}', "test_f.cpp": 'TEST_CASE("25 \\u00B0C") {}', "test_g.cpp": 'TEST_CASE("x") {}'}
    assert files_of_filter(esc, 'the "ghost"*') == ["test_e.cpp", "test_f.cpp"], files_of_filter(esc, 'the "ghost"*')
    # a command: what writes a record refused (the Mac's, by hand), what checks on Linux
    for c in ("native/build-core/chem_tool verify {item} --record", "make verify-record", "make sessions",
              "python3 tools/pace_survey.py --runs 3", "make sessions APPROVED=1"):
        assert writes_records(c), c
        try:
            split({"kind": "cmd", "command": c})
            raise AssertionError(c)
        except SystemExit:
            pass
    for c in ("native/build-core/chem_tool verify {item}", "make sessions-check", "python3 -I tools/converge_survey.py {item}",
              "native/build-core/chem_tool study cooling", "native/build-core/chem_tool shares {item} --record $OUT/shares.json"):
        assert not writes_records(c), c
        assert split({"kind": "cmd", "command": c}) == {"linux": None}, c
    # items: dealt in turn, no shard empty
    assert deal(list("abcde"), 2) == [["a", "c", "e"], ["b", "d"]]
    assert deal(["a"], 8) == [["a"]]
    assert deal(list("abcd"), 2, {"a": 1, "b": 9, "c": 5, "d": 5}) == [["b", "a"], ["c", "d"]]  # (Stage 732)
    assert expand("a, b c") == ["a", "b", "c"]
    assert len(expand("@experiments")) >= len(expand("@surveyed")) > 0
    assert out_name("") == "out" and out_name("a+b") == "a+b"
    assert ":" not in out_name("session:demo") and out_name("session:demo").startswith("session_demo-")
    assert out_name("session:demo") != out_name("session_demo") and "/" not in out_name("a/b")
    long_item = "+".join(expand("@surveyed"))
    assert len(out_name(long_item)) <= 93 and out_name(long_item) != out_name(long_item + "+x")
    assert "demo" in expand("@sessions")
    # entries named: exactly those
    rx = entries_regex(["lab_tests.ui.2", "demo_record"])
    assert [n for n in names if re.search(rx, n)] == ["demo_record", "lab_tests.ui.2"]
    assert not re.search(rx, "lab_tests.ui.20")
    # a ref per run
    assert ref_name("stage-210", "0123456789abcdef") == "run/stage-210/012345678"
    assert ref_name("we ird", "abcdef0123") == "run/we-ird/abcdef012"
    # secrets and big files stay here
    for f in (".env", "tools/.env.local", "data/x.pem", "native/id_rsa", "docs/aws_credentials.txt", "tools/my_secret.json"):
        assert SECRET.search(f), f
    for f in ("native/game/src/ui.cpp", "data/experiments.json", "tools/remote.py"):
        assert not SECRET.search(f), f
    # the summary: a shard with no outcome fails the run; a failed entry is named
    text, ok = summary_of([{"os": "linux", "index": 0, "rc": 0, "failed": [], "count": 3, "seconds": 5}],
                          [("linux", 0), ("linux", 1)])
    assert not ok and "no outcome" in text
    text, ok = summary_of([{"os": "linux", "index": 0, "rc": 8, "failed": ["lab_tests.ui.2"], "count": 3, "seconds": 5}],
                          [("linux", 0)])
    assert not ok and "lab_tests.ui.2" in text
    # (Stage 1453) a filter that ran nothing fails, judged over the run: the runs of 2026-12-25 that said they passed
    none = "[doctest] test cases:    0 |    0 passed | 0 failed | 809 skipped\n"
    assert doctest_cases(none) == 0 and doctest_cases("no summary") is None
    assert doctest_cases(none + "[doctest] test cases:   12 |   12 passed\n") == 12
    text, ok = summary_of([{"os": "linux", "index": 0, "rc": 0, "failed": [], "count": 1, "unit": "filter", "cases": 0,
                            "filter": "check tc=tests: * lsf=test_shimmer.cpp"}], [("linux", 0)])
    assert not ok and "nothing matched the filter" in text and "test_shimmer" in text, text
    text, ok = summary_of([{"os": "linux", "index": i, "rc": 0, "failed": [], "count": n, "filter": "check regex=x"}
                           for i, n in ((0, 0), (1, 3))], [("linux", 0), ("linux", 1)])
    assert ok, "a shard of several with none is no failure"
    text, ok = summary_of([{"os": "linux", "index": i, "rc": 0, "failed": [], "count": 0, "filter": "check regex=^nope$"}
                           for i in (0, 1)], [("linux", 0), ("linux", 1)])
    assert not ok and "nothing matched" in text
    text, ok = summary_of([{"os": "linux", "index": 0, "rc": 0, "failed": [], "count": 0}], [("linux", 0)])
    assert ok, "an unfiltered run is judged as before"
    text, ok = summary_of([{"os": "macos", "index": 0, "rc": 0, "failed": [], "count": 1, "seconds": 5}], [("macos", 0)])
    assert ok and "every shard passed" in text
    # the Mac's list parses (a pattern a line, comments after #)
    assert all(re.compile(p) for p in mac_patterns())
    # (Stage 299) a land's share: the entries named left to main's gate, and what needs their fixtures with them
    kept, left = left_to_main(names, listing, [r"^demo_record$", r"lab_tests\.ui\.2"])
    assert left == ["demo_record", "lab_tests.lab.14.0", "lab_tests.ui.2"], left
    assert kept == ["chem_tests.acidity.1", "lab_tests.state.3"], kept
    assert left_to_main(names, listing, []) == (names, [])
    # (Stage 258) a share written where its directory is not yet (a runner whose gate state the cache did not bring
    # back): made, and read back as the regex; an empty share matches nothing
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, ".ci", "share.txt")
        write_share(out, lin)
        assert open(out).read() == entries_regex(lin)
        write_share(out, [])
        assert open(out).read() == "^$"
    # (Stage 284) a shard's failed entries from its log (the runner's timestamps before each line)
    log_ = ("2026-12-07T10:40:41.92Z The following tests FAILED:\n"
            "2026-12-07T10:40:41.92Z \t809 - lab_tests.demo_record.1 (Failed)       case:a6b1\n"
            "2026-12-07T10:40:41.92Z \t1351 - lab_tests.record.1 (Timeout)\n2026-12-07T10:40:41.92Z Errors while running CTest\n")
    assert failed_in(log_) == ["lab_tests.demo_record.1", "lab_tests.record.1"], failed_in(log_)
    print("remote: self-test ok")
    return 0


# ---------------------------------------------------------------- the command line

def parse(argv, spec):
    """--name value / --flag options into a dict; the rest after -- as 'rest'."""
    out, i = {}, 0
    while i < len(argv):
        a = argv[i]
        if a == "--":
            out["rest"] = argv[i + 1:]
            break
        key = a[2:].replace("-", "_") if a.startswith("--") else None
        if key not in spec:
            raise SystemExit(f"remote: unknown option {a}\n{__doc__}")
        if spec[key] is bool:
            out[key], i = True, i + 1
        else:
            out[key], i = spec[key](argv[i + 1]), i + 2
    return out


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    cmd, args = argv[0], argv[1:]
    if cmd in ("--help", "-h") or any(a in ("--help", "-h") for a in args[:args.index("--") if "--" in args else None]):
        print(__doc__)  # (Stage 682)
        return 0
    if cmd == "--self-test":
        ci.no_github()  # (Stage 626)
        return self_test()
    if cmd == "plan":
        return runner_plan()
    if cmd == "build" and len(args) == 1:
        return runner_build(args[0])
    if cmd == "take" and len(args) == 1:
        return runner_take(args[0])
    if cmd == "shard" and len(args) == 2:
        return runner_shard(args[0], int(args[1]))
    if cmd == "collect" and len(args) == 1:
        return runner_collect(args[0])
    if cmd == "share" and len(args) == 3:
        return gate_share(*args)
    if cmd == "share" and len(args) == 5 and args[3] in ("--leave", "--only"):
        return gate_share(*args[:3], **{args[3][2:]: args[4]})
    if cmd == "lsf" and len(args) == 1:  # (Stage 1314) make check LSF=: what it runs
        print(lsf_said(args[0], os.listdir(os.path.join(ROOT, TEST_DIRS["lab_tests"]))))
        return 0
    try:
        if cmd == "check":
            o = parse(args, {"os": str, "asan": bool, "area": str, "regex": str, "tc": str, "ltc": str, "lsf": str,
                             "sparse": int, "shards": int, "no_wait": bool, "entries": str})
            if o.get("entries"):
                names = [l.strip() for l in open(o.pop("entries")) if l.strip()]
                if not names:
                    print("remote: no entries named")
                    return 0
                o["regex"] = entries_regex(names)
                o["entries_count"] = len(names)
            if o.get("tc") and (o.get("ltc") or o.get("lsf")):  # (Stage 1453) one binary is built and run
                print("remote: TC= filters chem_tests, LTC= and LSF= lab_tests: run them as two checks, or name "
                      "their ctest entries with RE= (each would have run nothing of the other's)")
                return not_asked("the filter mixes two test binaries; nothing sent to the runners")
            unknown = filter_unknown(o)  # (Stage 1481) before a runner is asked
            if unknown:
                print("\n".join(f"remote: {u}" for u in unknown))
                return not_asked(f"{len(unknown)} part{'s' if len(unknown) > 1 else ''} of the filter name no test; "
                                 "nothing sent to the runners")
            if o.get("area", "all") not in AREAS:
                raise SystemExit(f"remote: no area {o['area']} ({', '.join(AREAS)})")
            what = "check " + " ".join(f"{k}={v}" for k, v in o.items() if k not in ("no_wait", "regex" if o.get("entries_count") else "")
                                       and v not in (None, ""))
            if o.get("lsf"):
                print(lsf_said(o["lsf"], os.listdir(os.path.join(ROOT, TEST_DIRS["lab_tests"]))), flush=True)
            if unfiltered(o) and THOROUGH != "1":
                return branch_gate(no_wait=bool(o.get("no_wait")))
            req = {"version": 1, "kind": "check", "what": what.strip(), **{k: v for k, v in o.items() if k != "no_wait"}}
            if THOROUGH == "1":
                req["thorough"] = True  # (Stage 1113)
            reuse = gate_reuse(o)
            if reuse:  # (Stage 789)
                req["reuse"] = reuse
                if not any(o.get(k) for k in ("tc", "ltc", "lsf", "sparse")):
                    req["sparse"] = REUSE_SPARSE  # the gate's sampling, its passes' key (a filter keeps `make check`'s)
            return submit(req, not o.get("no_wait"))
        if cmd == "gate":  # (Stage 723)
            o = parse(args, {"no_wait": bool})
            return gate_away(no_wait=bool(o.get("no_wait")))
        if cmd == "cmd":
            o = parse(args, {"os": str, "build": lambda s: s.split(","), "items": str, "shards": int, "no_wait": bool, "together": int,
                             "costs": json.loads, "again": str})
            command = " ".join(o.get("rest") or [])
            if not command:
                raise SystemExit("remote: cmd needs -- COMMAND")
            items = o.get("items")
            goes, said = full_walk_of(command, items, o.pop("again", None))
            if said:
                print(said, flush=True)
            if not goes:
                return 2
            req = {"version": 1, "kind": "cmd", "command": command, "what": command[:120],
                   **{k: v for k, v in o.items() if k not in ("no_wait", "rest")}}
            if items and not items.startswith("@"):
                req["items"] = expand(items)
            return submit(req, not o.get("no_wait"))
        if cmd == "wait":
            o = parse(args[1:] if args and not args[0].startswith("--") else args, {"most": float})
            return wait(args[0] if args and not args[0].startswith("--") else None, o.get("most", 10800.0))
        if cmd == "list":
            return list_runs()
        if cmd == "prune":
            return prune()
    except ci.Offline as e:
        print(f"remote: offline or refused ({e})")
        return 3
    except RuntimeError as e:
        print(f"!! remote: {e}")
        return 2
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
