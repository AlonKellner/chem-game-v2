#!/usr/bin/env python3
"""The worktrees (Stage 118, docs/WORKFLOW.md, "Landing"): which are merged into main, how big, how old; the merged
ones removed on a yes.

  worktrees.py [list]          # each worktree: merged or open, its branch, its size, its last commit's age
  worktrees.py prune [--yes]   # the merged ones removed (their build trees with them), after a yes for the lot
  worktrees.py clear [--yes]   # (Stage 1297) the build output (native/build*) of those not landed and untouched for a day;
                               # without --yes only said

A worktree is merged when its HEAD is in main's history and it holds no change not committed (tracked or not, the
build trees aside). An open one, one with uncommitted work, or one a process works in (lsof: a live session's, a
running gate's) is never touched. The main checkout, and the verifier's and a pre-land's own trees in use, are never touched either.

(Stage 292) Also merged: a landed branch's tree whose files are a commit of its own history and nothing more (a land
before Stage 292 moved the branch, not its files: 2026-12-07, 40 files "changed" in some), and a pre-land's tree
(<worktree>.land) whose branch is on main. Never touched: the train's tree, and one made or moved in the last three
hours (a session's fresh tree from main, a comparison's base).

(Stage 960) Kept too: a landed stage's tree in its first three hours, one a session's latest status line or one of the last
six hours names, one a running command names, and one with files git ignores that no build makes. Each is judged again
just before it goes. Git's file watcher, which a session leaves running in every tree it was in, is nobody at work.

(Stage 1138) Kept as well: one locked (git worktree lock --reason WHY PATH), until it is unlocked.

(Stage 1297, docs/TDD_1297_BUILDS_CLEARED.md) `clear` takes the build output alone: what git ignores inside native/build*, by
git clean's own rule (-X). The tree, its branch, its work not committed and any file git does not ignore stay. Not from a tree
somebody works in, one locked, one a status line or a command names, the train's or the verifier's, nor one touched in a day.
"""
import glob
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # (python3 -I: the tools' own directory is not on the path)
import land as L  # noqa: E402  (its states: which branch a pre-land's tree was for)

FRESH_S = 3 * 3600  # a tree made or moved this recently is someone's at work
CLEAR_S = 24 * 3600  # (Stage 1297) a tree untouched this long has its build output cleared: made again from the cache
SAID_S = 6 * 3600   # (Stage 960) a status line this recent keeps its tree
WATCHER = "fsmonitor--daemon"
MADE = re.compile(r"(^|/)(build[^/]*|__pycache__|\.godot|bin|\.ci)$|\.(pyc|uid|import)$|(^|/)\.DS_Store$|^engines/godot/(data|pictures|shaders)$|^tools/node_modules$")


def git(*args, cwd=None):
    return subprocess.run(["git", *args], cwd=cwd or ROOT, capture_output=True, text=True)


def trees():
    out, cur = [], {}
    for line in git("worktree", "list", "--porcelain").stdout.splitlines() + [""]:
        if not line:
            if cur:
                out.append(cur)
            cur = {}
        elif line.startswith("worktree "):
            cur["path"] = line[9:]
        elif line.startswith("HEAD "):
            cur["head"] = line[5:]
        elif line.startswith("branch "):
            cur["branch"] = line[7:].replace("refs/heads/", "")
        elif line == "detached":
            cur["branch"] = "(detached)"
        elif line == "locked" or line.startswith("locked "):  # (Stage 1138) git worktree lock --reason WHY PATH
            cur["locked"] = line[7:] or "locked"
    return out


def size_of(path):
    r = subprocess.run(["du", "-sk", path], capture_output=True, text=True)
    try:
        return int(r.stdout.split()[0]) * 1024
    except (IndexError, ValueError):
        return 0


def human(n):
    for unit in ("B", "K", "M", "G"):
        if n < 1024:
            return f"{n:.0f}{unit}"
        n /= 1024
    return f"{n:.1f}T"


def in_use():
    """The worktrees some process works in (its current directory inside one): a live session's, a running gate's."""
    r = subprocess.run(["lsof", "-a", "-d", "cwd", "-Fn"], capture_output=True, text=True)
    return {line[1:] for line in r.stdout.splitlines() if line.startswith("n")}


def commands():
    """(Stage 960) Every running command line but git's file watchers'."""
    r = subprocess.run(["ps", "-axww", "-o", "command"], capture_output=True, text=True)
    return [line for line in r.stdout.splitlines() if WATCHER not in line]


def said_trees(now=None, folder=None):
    """(Stage 960) The trees status lines name: every session's latest line's, and those of the last SAID_S."""
    now, lines = time.time() if now is None else now, []
    if folder is None:
        import status
        folder = status.status_dir()
    for f in glob.glob(os.path.join(folder, "*")):
        try:
            d = json.load(open(f))
            lines.append((d.get("at") or os.path.getmtime(f), d.get("who") or "?", d["worktree"]))
        except (OSError, ValueError, KeyError, TypeError):
            continue
    latest = {who: w for _, who, w in sorted(lines)}
    return set(latest.values()) | {w for at, _, w in lines if now - at < SAID_S}


def named(path, lines):
    """Whether a command line of LINES names PATH or a file in it (and not a tree whose name only begins with its)."""
    return any(re.search(re.escape(path.rstrip("/")) + r"(?![\w.-])", line) for line in lines)


def own_files(path):
    """(Stage 960) The files git ignores in the tree at PATH that no build of ours makes: perhaps the session's own notes."""
    out = git("status", "--porcelain", "--ignored", "--ignore-submodules", cwd=path).stdout.splitlines()
    return [f for f in (x[3:].rstrip("/") for x in out if x.startswith("!!")) if not MADE.search(f)]


def on_main(ref):
    return bool(ref) and git("merge-base", "--is-ancestor", ref, "main").returncode == 0


def landed(branch):
    """A stage's branch that landed: main has its stage's merge, and the branch (where it is still here) is on main
    (not a fresh branch from main, nor one gone on past its land)."""
    n = L.stage_of(branch) if branch and branch != "(detached)" else None
    if not n or not git("log", "-1", "--format=%h", "main", "--grep", f"^Merge Stage {n}:").stdout.strip():
        return False
    here = git("rev-parse", "-q", "--verify", f"refs/heads/{branch}").returncode == 0
    return on_main(branch) if here else True


def scratch_of(path, states=None):
    """The branch whose pre-land tree PATH is (land.py's state 'scratch'), or None."""
    if states is None:
        states = {}
        for f in glob.glob(os.path.join(L.cache_dir(), "*.json")):
            b = os.path.basename(f)[:-5]
            if b not in ("queue",):
                states[b] = L.load_state(b)
    return next((b for b, s in states.items() if isinstance(s, dict) and s.get("scratch") == path), None)


def moved_at(path):
    """When the tree was made or its HEAD last moved: its HEAD's reflog's last line. (Stage 1138) Not the file's own time:
    git's maintenance (Stage 1125) writes every tree's reflog again, and all of them read as made that minute."""
    d = git("rev-parse", "--absolute-git-dir", cwd=path).stdout.strip()
    try:
        with open(os.path.join(d, "logs", "HEAD"), errors="replace") as f:
            last = f.read().rstrip("\n").rsplit("\n", 1)[-1]
        return int(re.search(r"> (\d+) [+-]\d{4}(\t|$)", last).group(1))
    except (OSError, AttributeError):
        pass  # (none, or its lines expired: the file's or the directory's time)
    for f in (os.path.join(d, "logs", "HEAD"), d):
        if d and os.path.exists(f):
            return os.path.getmtime(f)
    return 0


def own_commit(path, head, depth=50):
    """The commit of HEAD's history whose files the tree's are, nothing untracked beside: what a land before Stage
    292 left (the files at the sign-off, the branch past it). None where the tree holds anything else."""
    if git("ls-files", "--others", "--exclude-standard", cwd=path).stdout.strip():
        return None
    for c in git("rev-list", "-n", str(depth), head, cwd=path).stdout.split():
        if git("diff", "--quiet", c, "--", cwd=path).returncode == 0:
            return c
    return None


def describe(t, primary, used=(), now=None, states=None, branches=None, lines=(), kept=()):
    path = t["path"]
    if path == primary:
        return "main checkout"
    if path.endswith("/verify-main"):
        return "verifier"
    if re.search(r"/train(-dry)?(-tools)?(-\d+)?2?$", path):  # (Stage 375: the stacked train's and the tooling lane's too; Stage 743 the second lanes')
        return "the train's"
    if not os.path.isdir(path):
        return "missing"
    if any(u == path or u.startswith(path.rstrip("/") + "/") for u in used):
        return "in use"
    if path in kept or named(path, lines):
        return "in use"
    if t.get("locked"):
        return "locked"  # (Stage 1138) kept until git worktree unlock, whatever else it is
    branch = t.get("branch", "")
    if not path.startswith(os.path.join(primary, ".claude", "worktrees") + "/"):
        return "elsewhere"  # (a session's own, in its scratch: never another's to remove)
    if path.endswith(".land"):
        # whose pre-land it was: its state's (a land forgets the state), else the branch of the tree it was made from,
        # else its name's
        b = scratch_of(path, states) or (branches or {}).get(path[:-len(".land")]) or os.path.basename(path)[:-len(".land")]
        if b and (landed(b) or L.load_state(b).get("train") == "landed"):
            return "merged"  # (a landed branch's pre-land tree: its own merge was never main's, and is not needed)
    merged = on_main(t["head"])
    is_landed = landed(branch)
    now = time.time() if now is None else now
    if now - moved_at(path) < FRESH_S:
        return "fresh"
    if git("status", "--porcelain", "--ignore-submodules", cwd=path).stdout.strip():
        return "merged" if merged and is_landed and own_commit(path, t["head"]) else "uncommitted work"
    if merged and own_files(path):
        return "files of its own"
    return "merged" if merged else "open"


def builds_of(path):
    """(Stage 1297) The build folders of the tree at PATH: native/build*, a folder of its own (no link), made by cmake."""
    return [b for b in sorted(glob.glob(os.path.join(glob.escape(path), "native", "build*")))
            if os.path.isdir(b) and not os.path.islink(b) and os.path.exists(os.path.join(b, "CMakeCache.txt"))]


def touched_at(path):
    """(Stage 1297) When anybody last did anything in the tree at PATH: its HEAD moved, a file changed and not committed was
    written, or something was built or run in a build folder (the newest of what lies in it)."""
    out = git("status", "--porcelain", "-z", "--no-renames", "--untracked-files=all", "--ignore-submodules", cwd=path)
    if out.returncode != 0:
        return time.time()  # (not read: as if touched now)
    files = [os.path.join(path, x[3:]) for x in out.stdout.split("\0") if x]
    for b in builds_of(path):
        files += [b, *(os.path.join(b, x) for x in os.listdir(b))]
    return max([moved_at(path), *(os.lstat(f).st_mtime for f in files if os.path.lexists(f))])


def clearable(t, primary, now=None, **known):
    """(Stage 1297) Why T's build output stays, or None: describe()'s own judgement first (KNOWN: what it is given)."""
    state = describe(t, primary, now=now, **known)
    if state not in ("open", "uncommitted work", "files of its own"):
        return state  # ("merged": prune takes it whole)
    if (time.time() if now is None else now) - touched_at(t["path"]) < CLEAR_S:
        return "touched in a day"
    return None


def cleared(path):
    """(Stage 1297) What git ignores inside each build folder of the tree at PATH, gone: [(folder, bytes freed, what git said)]."""
    out = []
    for b in builds_of(path):
        was = size_of(b)
        r = git("clean", "-Xdfq", "--", os.path.relpath(b, path), cwd=path)
        out.append((b, was - (size_of(b) if os.path.isdir(b) else 0), r.stderr.strip()))
    return out


def clear(yes, say=print, used=None, lines=None, kept=None, now=None):
    """(Stage 1297) The build output of trees not landed and untouched for a day: said; with YES cleared, each tree judged
    again just before. The bytes freed (without YES: that would be)."""
    used, lines, kept = used or in_use, lines or commands, kept or said_trees
    ts = trees()
    primary, branches = ts[0]["path"], {t["path"]: t.get("branch", "") for t in ts}
    looked = dict(used=used(), lines=lines(), kept=kept(), branches=branches)
    these = [t for t in ts if builds_of(t["path"]) and clearable(t, primary, now, **looked) is None]
    total, n = 0, 0
    for t in these:
        path = t["path"]
        if not yes:
            size = sum(size_of(b) for b in builds_of(path))
            say(f"would clear {human(size):>6}  {t.get('branch', ''):22} {path}")
            total, n = total + size, n + 1
            continue
        now_at = {x["path"]: x for x in trees()}
        why = "gone" if path not in now_at else clearable(now_at[path], primary, now, used=used(), lines=lines(), kept=kept(), branches=branches)
        if why:
            say(f"kept    {path} ({why} now)")
            continue
        got = cleared(path)
        size = sum(x[1] for x in got)
        said = "; ".join(x[2] for x in got if x[2])
        say(f"cleared {human(size):>6}  {t.get('branch', ''):22} {path}" + (f" (git: {said[:200]})" if said else ""))
        total, n = total + size, n + 1
    say(f"{n} worktrees' build output, {human(total)}" + ("" if yes else ": tools/worktrees.py clear --yes clears it"))
    return total


def listing(sizes=True):
    ts = trees()
    primary = ts[0]["path"] if ts else ROOT
    used, lines, kept = in_use(), commands(), said_trees()
    rows = []
    branches = {t["path"]: t.get("branch", "") for t in ts}
    for t in ts:
        state = describe(t, primary, used, branches=branches, lines=lines, kept=kept)
        age = git("log", "-1", "--format=%ct", t["head"]).stdout.strip()
        rows.append((t, state, size_of(t["path"]) if sizes and os.path.isdir(t["path"]) else 0,
                     (time.time() - int(age)) / 86400 if age else 0))
    return rows


def self_test_1297(d, g, write, tree):
    """(Stage 1297) A tree not landed and untouched for a day loses its build output alone; what else lies in it stays, a
    source changed and a file git does not ignore in the build folder with it; one with a process in it, a lock, a name in a
    status line or a command, a build or a change of today is left whole; without a yes nothing goes."""
    write(os.path.join(d, ".git", "info", "exclude"), "native/build*/*\n!native/build*/keep.txt\n")
    g("checkout", "-qb", "stage-20", "main"); g("commit", "--allow-empty", "-qm", "Stage 20: open"); g("checkout", "-q", "main")
    paths, past = {}, time.time() - 2 * CLEAR_S
    for k in ("idle", "process", "locked", "said", "command", "built", "edited", "linked"):
        p = paths[k] = tree(f"c-{k}", "--detach", "stage-20")
        os.makedirs(os.path.join(p, "native", "build-core", "CMakeFiles"))
        for f in ("CMakeCache.txt", "CMakeFiles/a.o", "keep.txt"):
            write(os.path.join(p, "native", "build-core", f), "x" * 5000)
        write(os.path.join(p, "a"), "the session's\n")  # (a source changed, not committed)
        os.makedirs(os.path.join(p, "native", "buildings")); write(os.path.join(p, "native", "buildings", "x"), "x")  # (no cmake's)
        log = os.path.join(g("rev-parse", "--absolute-git-dir", cwd=p), "logs", "HEAD")
        write(log, re.sub(r"> \d+ ([+-]\d{4})", rf"> {int(past)} \1", open(log).read()))
    elsewhere = os.path.join(d, "kept-build"); os.makedirs(elsewhere); write(os.path.join(elsewhere, "CMakeCache.txt"), "x")
    os.symlink(elsewhere, os.path.join(paths["linked"], "native", "build-link"))
    for p in paths.values():
        for folder, inner, files in os.walk(p):
            for f in [folder, *(os.path.join(folder, x) for x in [*inner, *files])]:
                os.utime(f, (past, past), follow_symlinks=False)
    os.utime(os.path.join(paths["built"], "native", "build-core", "CMakeCache.txt"))
    os.utime(os.path.join(paths["edited"], "a"))
    g("worktree", "lock", "--reason", "x", paths["locked"])
    has = lambda k, f: os.path.exists(os.path.join(paths[k], "native", "build-core", f))
    # what is seen of the machine is this test's own, but for the process: a real one, found as a prune finds it
    live = subprocess.Popen([sys.executable, "-c", "import time; print(1, flush=True); time.sleep(60)"], stdout=subprocess.PIPE,
                            cwd=os.path.join(paths["process"], "native"))
    try:
        live.stdout.readline()
        said, seen = [], dict(used=lambda: {os.path.realpath(x) for x in in_use()}, kept=lambda: {paths["said"]},
                              lines=lambda: [f"{paths['command']}/native/build-core/chem_tool x"])
        assert clear(False, said.append, **seen) > 5000 and has("idle", "CMakeFiles/a.o"), said
        assert [x.rsplit("/", 1)[-1] for x in said[:-1]] == ["c-idle", "c-linked"], said
        said.clear()
        assert clear(True, said.append, **seen) > 5000, said
    finally:
        live.kill(); live.wait(); live.stdout.close()
    for k in paths:
        gone = k in ("idle", "linked")
        assert has(k, "CMakeCache.txt") != gone and has(k, "CMakeFiles/a.o") != gone, (k, said)
        assert has(k, "keep.txt") and open(os.path.join(paths[k], "a")).read() == "the session's\n", k
        assert os.path.exists(os.path.join(paths[k], "native", "buildings", "x")), k
    assert os.path.exists(os.path.join(elsewhere, "CMakeCache.txt")), "a link's end is not its tree's"
    for left in (["c-process"], []):  # (its process ended: its output goes as well; then nothing is left to clear)
        said.clear()
        clear(True, said.append, **seen)
        assert [x.rsplit("/", 1)[-1] for x in said[:-1]] == left, said


def self_test():
    """(Stage 292) describe() on a repository of its own: each kind of tree, what prune makes of it."""
    import tempfile
    global ROOT
    saved = ROOT
    with tempfile.TemporaryDirectory() as d:
        d = os.path.realpath(d)
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        def g(*a, cwd=d):
            r = subprocess.run(["git", *a], cwd=cwd, env=env, capture_output=True, text=True)
            assert r.returncode == 0, f"git {' '.join(a)}: exit {r.returncode}: {r.stderr.strip()}"  # (Stage 1318: its words)
            return r.stdout.strip()
        def write(path, text):
            with open(path, "w") as f:
                f.write(text)
        ROOT = d
        try:
            g("init", "-q", "-b", "main")
            g("config", "maintenance.auto", "false"); g("config", "gc.auto", "0")  # (Stage 1318: none beside the test's own)
            write(os.path.join(d, "a"), "1\n")
            write(os.path.join(d, "v"), "0.6.0\n")
            g("add", "a", "v"); g("commit", "-qm", "base")
            # stage-7: signed off at `signed`, landed as the train lands it (its version past it, main's merge of it)
            g("checkout", "-qb", "stage-7"); write(os.path.join(d, "a"), "7\n"); g("commit", "-qam", "Stage 7: work")
            signed = g("rev-parse", "HEAD")
            write(os.path.join(d, "v"), "0.7.0\n"); g("commit", "-qam", "Stage 7: GAME_SPEC 0.7.0")
            g("checkout", "-q", "main"); g("merge", "--no-ff", "-qm", "Merge Stage 7: x", "stage-7")
            old = time.time() - 2 * FRESH_S
            def tree(name, *add):
                path = os.path.join(d, ".claude", "worktrees", name)
                g("worktree", "add", "-q", *add[:-1], path, add[-1]) if add else None
                return path
            trees = {}
            # a landed tree left at its sign-off's files (the land before Stage 292): merged
            trees["landed"] = tree("stage-7", "stage-7")
            g("checkout", "-q", signed, "--", ".", cwd=trees["landed"])
            assert g("status", "--porcelain", cwd=trees["landed"]).split() == ["M", "v"]  # (the version's line, "changed")
            # the same, with a file of the session's own: kept
            g("branch", "stage-8", "stage-7")
            g("commit", "--allow-empty", "-qm", "Merge Stage 8: y")
            trees["own"] = tree("stage-8", "stage-8")
            write(os.path.join(trees["own"], "a"), "the session's\n")
            # a fresh tree from main (a session's new stage, no commit yet): left alone; the same three hours on: merged
            trees["fresh"] = tree("stage-9", "-b", "stage-9", "main")
            trees["old"] = tree("base-x", "--detach", "main")
            # a pre-land's tree of a landed branch: merged, though its own merge never reached main
            trees["scratch"] = tree("stage-7.land", "--detach", "stage-7")
            g("commit", "--allow-empty", "-qm", "the pre-land's merge", cwd=trees["scratch"])
            trees["train"] = tree("train", "--detach", "main")
            trees["train-tools2"] = tree("train-tools2", "--detach", "main")  # (Stage 375) the tooling lane's, stacked
            # a landed stage's pre-land tree whose state was forgotten and whose branch is gone: its name says; one of
            # a branch not landed: not touched; one made from a tree whose branch is another stage's: that stage's
            g("branch", "stage-6", "stage-7"); g("commit", "--allow-empty", "-qm", "Merge Stage 6: z")
            trees["forgotten"] = tree("stage-6.land", "--detach", "stage-6"); g("branch", "-D", "stage-6")
            g("commit", "--allow-empty", "-qm", "the pre-land's merge", cwd=trees["forgotten"])
            g("branch", "stage-5", "stage-7"); g("commit", "--allow-empty", "-qm", "Merge Stage 5: w")
            g("checkout", "-qb", "stage-11", "main"); g("commit", "--allow-empty", "-qm", "Stage 11: open"); g("checkout", "-q", "main")
            trees["renamed"] = tree("stage-5", "stage-11")  # (the stage-5 tree now holds stage 11, not landed)
            trees["renamed.land"] = tree("stage-5.land", "--detach", "stage-11")
            trees["elsewhere"] = os.path.join(d, "scratch", "base")
            g("worktree", "add", "-q", "--detach", trees["elsewhere"], "main")
            for name in ("old", "landed", "own", "scratch", "forgotten", "renamed", "renamed.land", "elsewhere", "train-tools2"):
                gd = g("rev-parse", "--absolute-git-dir", cwd=trees[name])
                log = os.path.join(gd, "logs", "HEAD")  # (its lines made old, the file written now, as git's maintenance leaves it)
                lines_ = open(log).read()
                write(log, re.sub(r"> \d+ ([+-]\d{4})", rf"> {int(old)} \1", lines_))
            trees["locked"] = tree("base-y", "--detach", "main")  # (Stage 1138) old and landed, and locked
            log = os.path.join(g("rev-parse", "--absolute-git-dir", cwd=trees["locked"]), "logs", "HEAD")
            lines_ = open(log).read()
            write(log, re.sub(r"> \d+ ([+-]\d{4})", rf"> {int(old)} \1", lines_))
            g("worktree", "lock", "--reason", "the user plays from it", trees["locked"])
            states = {"stage-7": {"scratch": trees["scratch"]}}
            heads = {t["path"]: t for t in globals()["trees"]()}
            branches = {p: t.get("branch", "") for p, t in heads.items()}
            said = {k: describe(heads[p], d, (), states=states, branches=branches) for k, p in trees.items()}
            assert said == {"landed": "merged", "own": "uncommitted work", "fresh": "fresh", "old": "merged", "locked": "locked",
                            "scratch": "merged", "train": "the train's", "train-tools2": "the train's", "forgotten": "merged", "renamed": "open",
                            "renamed.land": "open", "elsewhere": "elsewhere"}, said
            assert describe(heads[trees["old"]], d, (trees["old"] + "/sub",), states=states) == "in use"
            # (Stage 960) a landed stage's tree just moved: fresh; one a status line or a command names: in use, and not
            # one whose name only begins with it; git's ignored files: a build's are nothing, any other is the session's own
            landed_, old_ = heads[trees["landed"]], heads[trees["old"]]
            assert describe(landed_, d, (), now=old + 60, states=states) == "fresh"
            assert describe(old_, d, (), states=states, kept={old_["path"]}) == "in use"
            assert describe(old_, d, (), states=states, lines=[f"make -C {old_['path']}/native x"]) == "in use"
            assert describe(old_, d, (), states=states, lines=[f"make -C {old_['path']}-2/native x"]) == "merged"
            write(os.path.join(d, ".git", "info", "exclude"), "build-core/\nnotes/\n")
            for folder, state in (("build-core", "merged"), ("notes", "files of its own")):
                os.makedirs(os.path.join(old_["path"], folder)); write(os.path.join(old_["path"], folder, "x"), "x")
                assert describe(old_, d, (), states=states) == state, folder
            lines_ = os.path.join(d, "lines"); os.makedirs(lines_)
            for k, (h, who, w) in enumerate(((30, "A", "/a1"), (9, "A", "/a2"), (8, "B", "/b1"), (5, "B", "/b2"), (1, "B", "/b3"))):
                write(os.path.join(lines_, str(k)), json.dumps({"at": 1e6 - h * 3600, "who": who, "worktree": w}))
            write(os.path.join(lines_, "torn"), "{")
            assert said_trees(1e6, lines_) == {"/a2", "/b2", "/b3"}, said_trees(1e6, lines_)
            self_test_1297(d, g, write, tree)
        finally:
            ROOT = saved
    print("worktrees: self-test ok")
    return 0


def main(argv):
    cmd = argv[0] if argv else "list"
    if cmd == "--self-test":
        return self_test()
    if cmd == "clear":
        clear("--yes" in argv)
        return 0
    rows = listing()
    if cmd == "list":
        for t, state, size, days in rows:
            print(f"{state:17} {human(size):>6} {days:5.1f} d  {t.get('branch', ''):22} {t['path']}")
        merged = [r for r in rows if r[1] == "merged"]
        print(f"\n{len(merged)} merged, {human(sum(r[2] for r in merged))}: tools/worktrees.py prune removes them")
        return 0
    if cmd == "prune":
        merged = [r for r in rows if r[1] == "merged"]
        if not merged:
            print("no merged worktree")
            return 0
        for t, _, size, days in merged:
            print(f"   {human(size):>6}  {t.get('branch', ''):22} {t['path']}")
        if "--yes" not in argv:
            try:
                answer = input(f"remove these {len(merged)} worktrees ({human(sum(r[2] for r in merged))})? [y/N] ")
            except EOFError:  # (Stage 1318: nobody to ask, a session's shell: a no)
                answer = ""
            if answer.strip().lower() not in ("y", "yes"):
                print("nothing removed")
                return 0
        ts = trees()
        now_at, branches = {t["path"]: t for t in ts}, {t["path"]: t.get("branch", "") for t in ts}
        for t, _, _, _ in merged:
            # (Stage 960) judged again: sizes take minutes, and a session may have come back meanwhile
            t = now_at.get(t["path"], t)
            state = describe(t, ts[0]["path"], in_use(), branches=branches, lines=commands(), kept=said_trees())
            if state != "merged":
                print(f"kept    {t['path']} ({state} now)")
                continue
            # (--force: only for the untracked build trees, as describe() found nothing else uncommitted)
            r = git("worktree", "remove", "--force", t["path"])
            print(("removed " if r.returncode == 0 else f"not removed ({r.stderr.strip()}) ") + t["path"])
        git("worktree", "prune")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
