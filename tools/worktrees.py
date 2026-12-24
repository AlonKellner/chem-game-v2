#!/usr/bin/env python3
"""The worktrees (Stage 118, docs/WORKFLOW.md, "Landing"): which are merged into main, how big, how old; the merged
ones removed on a yes.

  worktrees.py [list]          # each worktree: merged or open, its branch, its size, its last commit's age
  worktrees.py prune [--yes]   # the merged ones removed (their build trees with them), after a yes for the lot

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


def self_test():
    """(Stage 292) describe() on a repository of its own: each kind of tree, what prune makes of it."""
    import tempfile
    global ROOT
    saved = ROOT
    with tempfile.TemporaryDirectory() as d:
        d = os.path.realpath(d)
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        def g(*a, cwd=d):
            return subprocess.run(["git", *a], cwd=cwd, env=env, capture_output=True, text=True, check=True).stdout.strip()
        def write(path, text):
            with open(path, "w") as f:
                f.write(text)
        ROOT = d
        try:
            g("init", "-q", "-b", "main")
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
        finally:
            ROOT = saved
    print("worktrees: self-test ok")
    return 0


def main(argv):
    cmd = argv[0] if argv else "list"
    if cmd == "--self-test":
        return self_test()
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
            answer = input(f"remove these {len(merged)} worktrees ({human(sum(r[2] for r in merged))})? [y/N] ")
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
