#!/usr/bin/env python3
"""Each reason's share recorded or checked (Stage 332, GAME_SPEC §13.7 Each reason's share; docs/TDD_332_SHARES.md).

  shares.py record [--ids A,B] [--local]
      each experiment named (every one of data/experiments.json where none is) measured by `chem_tool shares` and
      merged into data/shares.json (an experiment kept there with the same reasons keeps its players). On the runners
      by default, the experiments spread over the shards (the user's choice, 2026-12-08: some hours of CPU; Linux's
      bits are the Mac's, R-CORE-3), each shard's file fetched and its experiment's entry merged here; --local: on this
      Mac, through the slots (LOCAL=only REASON='...'). Then data/shares.json held to the golden records (--drift).
  shares.py check [--ids A,B] [--local]
      each measured again with its players kept and held to data/shares.json (chem_tool shares --check)
  shares.py pending [--ids A,B] [--root DIR] [--why TEXT]
      (Stage 416, docs/TDD_416_SHARES_AFTER_THE_LAND.md) data/shares.json held to the golden records (chem_tool
      shares --drift, no list): each experiment whose golden record moved named in bench/verify/shares_pending.txt
      (WHY: the branch), its shares measured again on main after the land; ctest shares_drift holds those to D34
      alone. 1: one fails for another reason (D34, no golden record).
  shares.py follow [--main REV]
      (Stage 416; the conductor, after a land) main's pending experiments measured on the runners from a worktree of
      its own at REV (main), each kept in the land's cache (shares_follow.json) with its golden record's hash; one at
      a time (its pid kept), twice at most for one golden record.
  shares.py apply [--root DIR]
      (Stage 416; the train, after its merges) each measured share whose golden record is DIR's still written into its
      data/shares.json and taken out of its pending list; the ids applied said
  shares.py smoke [--ids A,B] [--local]
      (Stage 416) the pending experiments (IDS where given) measured once over, at most one player and a minute's
      budget, on the runners: the measure played through on the branch's code, nothing kept (make records)
  shares.py --self-test
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOL = "native/build-core/chem_tool"
KEPT = "data/shares.json"
PENDING = "bench/verify/shares_pending.txt"  # (Stage 416)
JOBS = 4  # a Linux runner's cores (remote.py CORES)
FOLLOW_TRIES = 2  # (Stage 416) an experiment's follow-up tried at most this often for one golden record
RECORD_MOST_S = 45 * 60  # (Stage 1643) an experiment's measuring on a runner: it takes some 5 to 20 min (its budget 1200 s of CPU)
MOVED = re.compile(r"^MOVED\s+(\S+): (.*)$")


def ids_of(arg):
    if arg:
        return [i for i in re.split(r"[ ,]+", arg) if i]
    with open(os.path.join(ROOT, "data/experiments.json")) as f:
        return [e["id"] for e in json.load(f)["experiments"]]


def remote(command, ids):
    """COMMAND for each id on the runners; the directory its files came back to (None where it failed)."""
    p = subprocess.Popen([sys.executable, "-I", "tools/remote.py", "cmd", "--items", " ".join(ids), "--", command], cwd=ROOT,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out = None
    for line in p.stdout:
        sys.stdout.write(line)
        sys.stdout.flush()
        m = re.search(r"files in (\S+?);", line)
        if m:
            out = m.group(1)
    code = p.wait()
    return out, code == 0


def merged(kept, measured):
    """KEPT's experiments with MEASURED's over them, by id in order."""
    all_ = dict(kept.get("experiments", {}))
    all_.update(measured)
    return {"format": "chem-shares/1", "note": kept.get("note", ""), "experiments": {k: all_[k] for k in sorted(all_)}}


def write(doc):
    with open(os.path.join(ROOT, KEPT), "w") as f:
        f.write(json.dumps(doc, indent=1, ensure_ascii=False) + "\n")


def read_kept():
    try:
        with open(os.path.join(ROOT, KEPT)) as f:
            return json.load(f)
    except FileNotFoundError:
        return {"format": "chem-shares/1", "experiments": {}}


def fetched(out, ids):
    """Each id's entry from the shard files under OUT (each OUT/.../<id>/shares.json)."""
    found = {}
    for root, _, files in os.walk(out):
        if "shares.json" in files and os.path.basename(root) in ids:
            with open(os.path.join(root, "shares.json")) as f:
                doc = json.load(f)
            e = doc.get("experiments", {}).get(os.path.basename(root))
            if e is not None:
                found[os.path.basename(root)] = (e, doc.get("note", ""))
    return found


def drift():
    return subprocess.call([os.path.join(ROOT, TOOL), "shares", "--drift", KEPT, "--pending", PENDING], cwd=ROOT)


# ------------------------------------------------------------------ (Stage 416) shares measured again after the land

def pending_ids(text):
    """The ids a pending list names: each line's first word, '#' a note (lab::shares::pending_ids)."""
    words = (line.split("#", 1)[0].split() for line in text.splitlines())
    return [w[0] for w in words if w]


def read_text(path):
    try:
        with open(path) as f:
            return f.read()
    except FileNotFoundError:
        return ""


def pending_added(text, ids, why):
    """TEXT (a pending list) with IDS not in it yet at its end, each with WHY: (text, the ids added)."""
    have = set(pending_ids(text))
    new = [i for i in dict.fromkeys(ids) if i not in have]
    if new and text and not text.endswith("\n"):
        text += "\n"
    return text + "".join(f"{i}  # {why}\n" if why else f"{i}\n" for i in new), new


def pending_removed(text, ids):
    """TEXT (a pending list) without the lines naming IDS (the notes kept)."""
    gone = set(ids)
    return "".join(line for line in text.splitlines(True) if not set(pending_ids(line)) & gone)


def moved_of(said):
    """chem_tool shares --drift's lines: (the ids whose golden record moved, the lines failing for another reason)."""
    moved, other = [], []
    for line in said.splitlines():
        m = MOVED.match(line)
        if m and "golden record moved" in m.group(2):
            moved.append(m.group(1))
        elif m:
            other.append(line)
    return moved, other


def pending(ids, root=ROOT, why="", run=None):
    """Those of IDS (every kept one where none) whose golden record moved named in ROOT's pending list: (added,
    [the lines failing for another reason])."""
    run = run or (lambda cmd, cwd: subprocess.run(cmd, cwd=cwd, capture_output=True, text=True).stdout)
    said = run([os.path.join(root, TOOL), "shares", *ids, "--drift", KEPT], root)
    moved, other = moved_of(said)
    path = os.path.join(root, PENDING)
    text, added = pending_added(read_text(path), moved, why)
    if added:
        with open(path, "w") as f:
            f.write(text)
    return added, other


def blob(root, rel, rev=None):
    """The git hash of ROOT's REL (REV's where given, else the working tree's); '' where it is missing."""
    cmd = ["git", "rev-parse", f"{rev}:{rel}"] if rev else ["git", "hash-object", rel]
    r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else ""


def readings_of(i):
    return f"bench/verify/{i}.readings.jsonl"


def follow_path():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python3 -I leaves the script's own directory out
    import land
    return os.path.join(land.cache_dir(), "shares_follow.json")


def read_follow(path):
    try:
        with open(path) as f:
            doc = json.load(f)
    except (OSError, ValueError):
        doc = {}
    return {"main": doc.get("main", ""), "shares": doc.get("shares", {}), "tries": doc.get("tries", {})}


def write_follow(path, doc):
    with open(path + ".tmp", "w") as f:
        f.write(json.dumps(doc, indent=1, sort_keys=True) + "\n")
    os.replace(path + ".tmp", path)


def follow_todo(doc, wanted, tries=FOLLOW_TRIES):
    """WANTED {id: its golden record's hash on main}: (the follow-up's file pruned to those still wanted at the same
    hash, the ids to measure: neither measured at that hash nor tried TRIES times at it)."""
    kept = {i: e for i, e in doc["shares"].items() if wanted.get(i) == e.get("readings")}
    tried = {i: t for i, t in doc["tries"].items() if wanted.get(i) == t.get("readings")}
    todo = [i for i in wanted if i not in kept and tried.get(i, {}).get("n", 0) < tries]
    return {"main": doc["main"], "shares": kept, "tries": tried}, todo


def alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except (OSError, ValueError):
        return False


def follow_running(path):
    """The pid of a follow-up under way (None where none is)."""
    try:
        pid = int(read_text(path + ".pid").strip() or 0)
    except ValueError:
        return None
    return pid if pid and alive(pid) else None


def follow(main_rev="main", path=None, measure=None, scratch=None, say=None):
    """main's pending experiments measured on the runners from SCRATCH (a worktree of its own at main), kept in PATH
    with each one's golden record's hash: the ids measured. MEASURE(scratch, ids): those measured (tests give
    theirs)."""
    path = path or follow_path()
    if follow_running(path):
        print(f"shares follow: one is under way (pid {follow_running(path)})")
        return []
    with open(path + ".pid", "w") as f:
        f.write(str(os.getpid()))
    try:
        sha = subprocess.run(["git", "rev-parse", main_rev], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        text = subprocess.run(["git", "show", f"{sha}:{PENDING}"], cwd=ROOT, capture_output=True, text=True).stdout
        wanted = {i: blob(ROOT, readings_of(i), sha) for i in pending_ids(text)}
        doc, todo = follow_todo(read_follow(path), wanted)
        doc["main"] = sha
        if not todo:
            write_follow(path, doc)
            print("shares follow: nothing to measure" + (f" ({', '.join(doc['shares'])} measured, waiting for a train)"
                                                          if doc["shares"] else ""))
            return []
        for i in todo:
            doc["tries"][i] = {"readings": wanted[i], "n": doc["tries"].get(i, {}).get("n", 0) + 1}
        write_follow(path, doc)
        print(f"shares follow: {', '.join(todo)} measured on the runners from main's {sha[:9]}")
        found = (measure or measured_on_runners)(scratch or follow_scratch(sha), todo)
        doc["shares"].update({i: {"readings": wanted[i], "entry": e} for i, e in found.items()})
        write_follow(path, doc)
        missing = [i for i in todo if i not in found]
        if missing:
            (say or tell)(missing, doc["tries"], sha)
        print(f"shares follow: {', '.join(found) or 'none'} measured" + (f"; not: {', '.join(missing)}" if missing else "")
              + f" ({path}); the next train writes them in")
        return list(found)
    finally:
        try:
            os.unlink(path + ".pid")
        except OSError:
            pass


def follow_scratch(sha):
    """The follow-up's own worktree, at SHA."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import land
    _, primary = land.worktrees()
    d = os.path.join(primary, ".claude", "worktrees", "shares-follow")
    if not os.path.isdir(d):
        subprocess.run(["git", "worktree", "add", "--detach", d, sha], cwd=ROOT, check=True, capture_output=True)
    subprocess.run(["git", "checkout", "--detach", "-q", "-f", sha], cwd=d, check=True, capture_output=True)
    subprocess.run(["git", "clean", "-fdq", "-e", "native/build*"], cwd=d, check=True, capture_output=True)
    return d


def measured_on_runners(scratch, ids):
    """IDS recorded on the runners from SCRATCH (its own tools/shares.py, no drift after): {id: its entry}."""
    subprocess.run([sys.executable, "-I", "tools/shares.py", "record", "--ids", ",".join(ids), "--no-drift"], cwd=scratch)
    with open(os.path.join(scratch, KEPT)) as f:
        kept = json.load(f).get("experiments", {})
    left = set(pending_ids(read_text(os.path.join(scratch, PENDING))))
    return {i: kept[i] for i in ids if i in kept and i not in left}


def apply(root=ROOT, path=None):
    """The follow-up's shares whose golden record is ROOT's still written into ROOT's data/shares.json, taken out of
    its pending list: the ids applied."""
    doc = read_follow(path or follow_path())
    text = read_text(os.path.join(root, PENDING))
    waiting = set(pending_ids(text))
    ready = {i: s["entry"] for i, s in doc["shares"].items()
             if i in waiting and s.get("readings") and blob(root, readings_of(i)) == s["readings"]}
    if not ready:
        return []
    with open(os.path.join(root, KEPT)) as f:
        kept = json.load(f)
    with open(os.path.join(root, KEPT), "w") as f:
        f.write(json.dumps(merged(kept, ready), indent=1, ensure_ascii=False) + "\n")
    with open(os.path.join(root, PENDING), "w") as f:
        f.write(pending_removed(text, ready))
    return sorted(ready)


def measured_out(ids):
    """(Stage 416) IDS measured: out of the pending list."""
    path = os.path.join(ROOT, PENDING)
    text = read_text(path)
    if set(ids) & set(pending_ids(text)):
        with open(path, "w") as f:
            f.write(pending_removed(text, ids))


def record_command():
    """One experiment's measuring on a runner. (Stage 1643) Ended past RECORD_MOST_S: copper_cycle's, a step waiting for what its
    knob had put off, ran into the job's 3 h twice on 2026-12-27, and separate's and yield's, done in 4 min, were lost with it. One
    that fails or is ended leaves no file: the one it began on holds the old entry, which would be taken for its new one."""
    return (f"mkdir -p $OUT && cp {KEPT} $OUT/shares.json 2>/dev/null; "
            f"timeout {RECORD_MOST_S} {TOOL} shares {{item}} --record $OUT/shares.json --jobs {JOBS} || (rm -f $OUT/shares.json; false)")


def tell(missing, tries, sha):
    """(Stage 1643) A follow-up that brought nothing for MISSING is a row of the error ledger: it was a line of a log nobody reads."""
    what = "main's shares not measured after a land: " + ", ".join(f"{i} (try {tries[i]['n']} of {FOLLOW_TRIES} for its record)" for i in missing)
    subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "errors.py"), "report", f"{what}; see land/shares_follow.log", "Watch"],
                   cwd=ROOT, capture_output=True)


def record(ids, local, then_drift=True):
    drift_ = drift if then_drift else (lambda: 0)
    if local:
        code = subprocess.call([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(JOBS), "--kind", "test", "--name", "shares-record",
                                "--hint", "make shares-record (the runners)", "--", TOOL, "shares", *ids, "--record", KEPT, "--jobs", str(JOBS)], cwd=ROOT)
        if code == 0:
            measured_out(ids)
        return code if code != 0 else drift_()
    out, ok = remote(record_command(), ids)
    if out is None:
        print("shares: the runners' run brought nothing back: nothing merged")
        return 1
    found = fetched(out, set(ids))  # (a shard that failed on one experiment still brings the others)
    missing = sorted(set(ids) - set(found))
    kept = read_kept()
    doc = merged(kept, {i: e for i, (e, _) in found.items()})
    if not doc["note"]:
        doc["note"] = next((n for _, n in found.values() if n), "")
    write(doc)
    measured_out(list(found))
    print(f"shares: {len(found)} merged into {KEPT}" + (f"; missing: {', '.join(missing)}" if missing else ""))
    return 1 if missing or not ok else drift_()


def check(ids, local):
    if local:
        return subprocess.call([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(JOBS), "--kind", "test", "--name", "shares-check",
                                "--hint", "make shares-check (the runners)", "--", TOOL, "shares", *ids, "--check", KEPT, "--jobs", str(JOBS)], cwd=ROOT)
    command = f"{TOOL} shares {{item}} --check {KEPT} --jobs {JOBS}; c=$?; [ $c = 0 ] || [ $c = 3 ]"
    return 0 if remote(command, ids)[1] else 1


SMOKE = "--players 1 --budget 60"  # (Stage 416) one player: two runs a group; a minute's budget


def smoke(ids, local):
    """(Stage 416) IDS (the pending list's where none) measured once over, nothing kept: 0 each played through."""
    ids = ids or pending_ids(read_text(os.path.join(ROOT, PENDING)))
    if not ids:
        print("shares smoke: none pending")
        return 0
    if local:
        return subprocess.call([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(JOBS), "--kind", "test",
                                "--name", "shares-smoke", "--hint", "make shares-smoke (the runners)", "--", TOOL,
                                "shares", *ids, *SMOKE.split(), "--jobs", str(JOBS)], cwd=ROOT)
    return 0 if remote(f"{TOOL} shares {{item}} {SMOKE} --jobs {JOBS}", ids)[1] else 1


def self_test():
    kept = {"format": "chem-shares/1", "note": "n", "experiments": {"b": {"runs": 1}, "a": {"runs": 2}}}
    doc = merged(kept, {"c": {"runs": 3}, "a": {"runs": 4}})
    assert list(doc["experiments"]) == ["a", "b", "c"] and doc["experiments"]["a"]["runs"] == 4 and doc["note"] == "n", doc
    assert ids_of("x, y") == ["x", "y"]
    assert "calorimeter" in ids_of(None)
    self_test_416()
    self_test_1643()
    print("shares: self-test ok")
    return 0


VALUED = ("--ids", "--root", "--why", "--main")


def unknown(rest):
    """(Stage 682) The first of REST that is no option of this tool, or ''."""
    i = 0
    while i < len(rest):
        if rest[i] in VALUED and i + 1 < len(rest):
            i += 2
        elif rest[i] in ("--local", "--no-drift"):
            i += 1
        else:
            return rest[i]
    return ""


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv and argv.index(name) + 1 < len(argv) else default


def branch_of(root):
    return subprocess.run(["git", "rev-parse", "--abbrev-ref", "HEAD"], cwd=root, capture_output=True,
                          text=True).stdout.strip()


def self_test_1643():
    """The runner's own line, by a shell, with a stand-in for the tool: a new entry is kept; one that fails, or is ended, leaves no file."""
    import tempfile
    global RECORD_MOST_S
    most, RECORD_MOST_S = RECORD_MOST_S, 1
    try:
        with tempfile.TemporaryDirectory() as d:
            os.makedirs(os.path.join(d, os.path.dirname(TOOL)))
            os.makedirs(os.path.join(d, "data"))
            os.makedirs(os.path.join(d, "bin"))
            open(os.path.join(d, KEPT), "w").write('{"experiments": {"ok": "old", "bad": "old", "long": "old"}}')
            with open(os.path.join(d, TOOL), "w") as f:
                f.write('#!/bin/sh\n[ "$2" = long ] && exec sleep 20\n[ "$2" = bad ] && exit 1\necho \'{"experiments": {"ok": "new"}}\' > "$4"\n')
            with open(os.path.join(d, "bin", "timeout"), "w") as f:  # (the runners have it; a Mac need not)
                f.write(f'#!{sys.executable}\nimport subprocess, sys\ntry:\n    sys.exit(subprocess.run(sys.argv[2:], timeout=float(sys.argv[1])).returncode)\n'
                        'except subprocess.TimeoutExpired:\n    sys.exit(124)\n')
            for p in (TOOL, "bin/timeout"):
                os.chmod(os.path.join(d, p), 0o755)
            codes = {}
            for i in ("ok", "bad", "long"):
                env = {**os.environ, "OUT": os.path.join(d, "out", i), "PATH": os.path.join(d, "bin") + os.pathsep + os.environ["PATH"]}
                codes[i] = subprocess.run(["bash", "-c", record_command().replace("{item}", i)], cwd=d, env=env, stderr=subprocess.DEVNULL).returncode
            assert codes == {"ok": 0, "bad": 1, "long": 1} and fetched(os.path.join(d, "out"), set(codes)) == {"ok": ("new", "")}, (codes, fetched(os.path.join(d, "out"), set(codes)))
    finally:
        RECORD_MOST_S = most


def self_test_416():
    """(Stage 416) the pending list, the drift's lines read, the follow-up's bookkeeping, apply on a scratch repo."""
    import tempfile
    text = "# why\n\nbeer  # moved on stage-1\n  alum\t# x\n# gone\n"
    assert pending_ids(text) == ["beer", "alum"], pending_ids(text)
    t, new = pending_added(text, ["alum", "bell_jar", "bell_jar"], "moved on stage-2")
    assert new == ["bell_jar"] and t.endswith("bell_jar  # moved on stage-2\n") and pending_ids(t) == ["beer", "alum", "bell_jar"]
    assert pending_added("beer", ["alum"], "")[0] == "beer\nalum\n"
    assert pending_removed(t, ["beer", "bell_jar"]) == "# why\n\n  alum\t# x\n# gone\n"
    said = ("ok       ammine\n"
            "MOVED    beer: beer's ... : its golden record moved; mark it pending (make shares-pending), measured again\n"
            "MOVED    alum: D34: the shares do not sum\npending  cell: its golden record moved; measured again after the land\n")
    assert moved_of(said) == (["beer"], ["MOVED    alum: D34: the shares do not sum"]), moved_of(said)
    # the follow-up: kept where its golden record is main's still, measured where not, twice at most for one record
    doc = {"main": "m", "shares": {"a": {"readings": "1", "entry": {}}, "b": {"readings": "old", "entry": {}},
                                   "gone": {"readings": "9", "entry": {}}},
           "tries": {"c": {"readings": "3", "n": 2}, "d": {"readings": "old", "n": 2}}}
    pruned, todo = follow_todo(doc, {"a": "1", "b": "2", "c": "3", "d": "4", "e": "5"})
    assert sorted(pruned["shares"]) == ["a"] and sorted(pruned["tries"]) == ["c"] and todo == ["b", "d", "e"], (pruned, todo)
    with tempfile.TemporaryDirectory() as d:
        run = lambda *a: subprocess.run(["git", *a], cwd=d, check=True, capture_output=True)
        run("init", "-q")
        os.makedirs(os.path.join(d, "bench", "verify"))
        os.makedirs(os.path.join(d, "data"))
        for i, r in (("a", "ra\n"), ("b", "rb\n"), ("c", "rc\n")):
            with open(os.path.join(d, readings_of(i)), "w") as f:
                f.write(r)
        with open(os.path.join(d, PENDING), "w") as f:
            f.write("# list\na  # x\nb  # y\nc  # z\n")
        with open(os.path.join(d, KEPT), "w") as f:
            json.dump({"format": "chem-shares/1", "note": "n", "experiments": {"a": {"runs": 1}, "z": {"runs": 9}}}, f)
        run("add", "-A")
        run("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "x")
        sha = subprocess.run(["git", "rev-parse", "HEAD"], cwd=d, capture_output=True, text=True).stdout.strip()
        path = os.path.join(d, "follow.json")
        # a follow-up measured a and b at main; c's run failed
        got = {}
        def measure(scratch, ids):
            got["ids"] = ids
            return {"a": {"runs": 2}, "b": {"runs": 3}}
        global ROOT
        root, ROOT = ROOT, d
        try:
            told = []
            say = lambda missing, tries, sha: told.append((missing, tries["c"]["n"]))
            assert follow(sha, path, measure, scratch=d, say=say) == ["a", "b"] and got["ids"] == ["a", "b", "c"]
            assert follow(sha, path, lambda s, ids: got.update(ids=ids) or {}, scratch=d, say=say) == [] and got["ids"] == ["c"]
            assert told == [(["c"], 1), (["c"], 2)], told  # (Stage 1643) each that failed is said
            assert follow(sha, path, lambda s, ids: 1 / 0, scratch=d, say=say) == [] and len(told) == 2  # (c tried twice: none measured again)
        finally:
            ROOT = root
        assert not os.path.exists(path + ".pid")
        # b's golden record moved since (a later land): a written in, b pending still
        with open(os.path.join(d, readings_of("b")), "w") as f:
            f.write("rb2\n")
        assert apply(d, path) == ["a"]
        with open(os.path.join(d, KEPT)) as f:
            assert json.load(f)["experiments"] == {"a": {"runs": 2}, "z": {"runs": 9}}
        assert read_text(os.path.join(d, PENDING)) == "# list\nb  # y\nc  # z\n"
        assert apply(d, path) == []  # (a no longer pending: nothing again)
    # one under way is waited for, not started twice
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "follow.json")
        with open(path + ".pid", "w") as f:
            f.write(str(os.getpid()))
        assert follow_running(path) == os.getpid() and follow("HEAD", path, lambda s, ids: 1 / 0, scratch=d) == []


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if not argv or argv[0] not in ("record", "check", "pending", "follow", "apply", "smoke"):
        print(__doc__)
        return 2
    wrong = unknown(argv[1:])
    if wrong:  # (Stage 682) `record --help` would have measured every experiment on the runners
        print(__doc__ if wrong in ("--help", "-h") else f"shares: {argv[0]} does not know {wrong}: nothing was run")
        return 0 if wrong in ("--help", "-h") else 2
    if argv[0] == "pending":
        root = os.path.abspath(arg(argv, "--root", ROOT))
        ids = [i for i in re.split(r"[ ,]+", arg(argv, "--ids", "")) if i]
        added, other = pending(ids, root, arg(argv, "--why", f"moved on {branch_of(root)}"))
        print(f"shares pending: {', '.join(added)} named in {PENDING}: measured again on main after the land"
              if added else "shares pending: no golden record moved past its shares")
        for line in other:
            print(f"!! {line}")
        return 1 if other else 0
    if argv[0] == "follow":
        follow(arg(argv, "--main", "main"))
        return 0
    if argv[0] == "apply":
        done = apply(os.path.abspath(arg(argv, "--root", ROOT)))
        print(f"shares apply: {', '.join(done) or 'nothing'} written in")
        return 0
    local = "--local" in argv
    if argv[0] == "smoke":
        return smoke([i for i in re.split(r"[ ,]+", arg(argv, "--ids", "")) if i], local)
    ids = ids_of(arg(argv, "--ids"))
    return record(ids, local, "--no-drift" not in argv) if argv[0] == "record" else check(ids, local)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
