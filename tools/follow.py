"""(Stage 1198, docs/TDD_1198_FOLLOWED.md; the inbox's answer to q1122, 2026-12-24) Whether a queued tip may be followed to
the commit its owner has pushed since: what was signed is the queued tip, so only what changes nothing that was judged.

Every commit past the signed tip is either
  a merge of main: its second parent is on main, and its tree is the one git and this repository's merge drivers make of the
      two again, but for generated files (a conflict resolved by hand is another tree); or
  a remake of generated files alone: bench/verify, bench/sessions, data/CREDITS.md, the shader's budgets, GAME_SPEC §20.
Judged by the files, never by a message. A schema, a test, code or data is not followed: it is asked again.

  tools/follow.py TIP HEAD     says why not (exit 1), or the commits followed
"""
import os
import re
import subprocess
import sys
import tempfile

GENERATED = re.compile(r"bench/verify/[^/]+|bench/sessions/[^/]+\.(jsonl|results\.txt)|data/CREDITS\.md"
                       r"|tools/(shader|pass)_budget\.json")
SPEC, SPEC_20 = "GAME_SPEC.md", re.compile(r"^## 20\. .*?(?=^## |\Z)", re.M | re.S)
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Repo:
    """Git over the objects of the repository at PATH, in a scratch of its own: the merge drivers leave marks in the git
    directory they run in (budget_rewrite, golden_rerecord), which here is thrown away."""

    def __init__(self, path, scratch):
        self.path, self.scratch = path, os.path.join(scratch, "g")
        real = lambda *a: subprocess.run(["git", *a], cwd=path, capture_output=True, text=True, check=True).stdout.strip()
        subprocess.run(["git", "init", "-q", "--bare", self.scratch], check=True, capture_output=True)
        common = os.path.join(path, real("rev-parse", "--git-common-dir"))
        with open(os.path.join(self.scratch, "objects", "info", "alternates"), "w") as f:
            f.write(os.path.join(os.path.abspath(common), "objects") + "\n")
        for line in subprocess.run(["git", "config", "--get-regexp", r"^merge\..*\.driver$"], cwd=path, capture_output=True,
                                   text=True).stdout.splitlines():
            key, driver = line.split(" ", 1)
            subprocess.run(["git", "config", key, driver], cwd=self.scratch, check=True, capture_output=True)

    def git(self, *a, check=True):
        env = {k: v for k, v in os.environ.items() if not k.startswith(("GIT_", "CHEM_"))}
        got = subprocess.run(["git", *a], cwd=self.scratch, capture_output=True, text=True, env=env)
        if check and got.returncode:
            raise RuntimeError(f"git {a[0]}: {got.stderr.strip()[:120]}")
        return got

    def out(self, *a):
        return self.git(*a).stdout.strip()


def not_generated(repo, a, b):
    """The files that differ between trees A and B and are not generated (GAME_SPEC but for its §20)."""
    bad = []
    for f in repo.out("diff", "--name-only", "--no-renames", a, b).splitlines():
        if GENERATED.fullmatch(f):
            continue
        if f == SPEC:
            was, now = (repo.git("show", f"{t}:{SPEC}", check=False).stdout for t in (a, b))
            if was and now and SPEC_20.sub("", was) == SPEC_20.sub("", now):
                continue
        bad.append(f)
    return bad


def merged_again(repo, commit, parents):
    """The tree git and the drivers make of COMMIT's PARENTS, or None. (A conflict's is one with its marks in it.)"""
    got = repo.git(f"--attr-source={parents[0]}", "merge-tree", "--write-tree", *parents, check=False)
    trees = re.findall(r"^[0-9a-f]{40}$", got.stdout, re.M)  # (a driver's own words come before it)
    return trees[0] if got.returncode in (0, 1) and trees else None


def judged(tip, head, main, repo):
    """(why not, [(commit, subject)], whether a generated file changed) of HEAD past the signed TIP; MAIN: main's commit."""
    on = lambda a, b: repo.git("merge-base", "--is-ancestor", a, b, check=False).returncode == 0
    if not on(tip, head):
        return f"{tip[:9]} is not under {head[:9]}: the branch was made anew", [], False
    commits, remade = [], False
    for line in repo.out("log", "--first-parent", "--reverse", "--format=%H%x09%P%x09%s", f"{tip}..{head}").splitlines():
        c, parents, subject = line.split("\t", 2)
        parents = parents.split()
        commits.append((c, subject))
        if len(parents) == 1:
            bad = not_generated(repo, parents[0], c)
            changed = repo.git("diff", "--quiet", parents[0], c, check=False).returncode != 0
        elif len(parents) == 2 and on(parents[1], main):
            tree = merged_again(repo, c, parents)
            if tree is None:
                return f"{c[:9]}'s merge cannot be made again", commits, False
            bad = not_generated(repo, tree, c)
            changed = repo.git("diff", "--quiet", tree, c, check=False).returncode != 0
        else:
            return f"{c[:9]} merges what is not on main", commits, False
        if bad:
            return f"{c[:9]} changes {', '.join(bad[:4])}", commits, False
        remade = remade or changed
    return "", commits, remade


def follow(tip, head, main="origin/main", path=ROOT):
    """judged(), on the repository at PATH."""
    with tempfile.TemporaryDirectory(prefix="follow.") as d:
        sha = lambda r: subprocess.run(["git", "rev-parse", "--verify", f"{r}^{{commit}}"], cwd=path, capture_output=True,
                                       text=True, check=True).stdout.strip()
        return judged(sha(tip), sha(head), sha(main), Repo(path, d))


def self_test():
    """Each commit there can be past a signed tip, in a repository of its own."""
    with tempfile.TemporaryDirectory() as d:
        g = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false", *a],
                                      cwd=d, capture_output=True, text=True)
        head = lambda: g("rev-parse", "HEAD").stdout.strip()

        def put(message, **files):
            for f, text in files.items():
                f = {"code": "a.cpp", "record": "bench/verify/x.jsonl", "schema": "data/schema/s.json", "spec": SPEC,
                     "session": "bench/sessions/demo.jsonl", "script": "bench/sessions/demo.json", "other": "b.cpp",
                     "credits": "data/CREDITS.md"}[f]
                os.makedirs(os.path.dirname(os.path.join(d, f)) or d, exist_ok=True)
                with open(os.path.join(d, f), "w") as o:
                    o.write(text)
            g("add", "-A")
            g("commit", "-q", "--allow-empty", "-m", message)
            return head()
        spec = lambda one, twenty: f"## 1. One\n{one}\n## 20. Declared\n{twenty}\n## 21. Last\nx\n"
        g("init", "-q", "-b", "main")
        base = put("base", code="1\n", other="1\n", record="r\n", spec=spec("a", "b"), credits="c\n")
        g("checkout", "-q", "-b", "stage-1")
        signed = put("signed", code="2\n", record="r2\n")
        g("checkout", "-q", "main")
        main = put("main's", other="2\n", record="r3\n")
        g("checkout", "-q", "stage-1")
        said = lambda c: follow(signed, c, main, d)
        back = lambda: g("checkout", "-q", "-B", "stage-1", signed)

        why, commits, remade = said(put("signed off"))
        assert (why, len(commits), remade) == ("", 1, False), "an empty commit"
        why, commits, remade = said(put("anything", record="r9\n", session="s\n", credits="d\n", spec=spec("a", "z")))
        assert (why, len(commits), remade) == ("", 2, True), why
        for files in (dict(code="3\n"), dict(schema="{}"), dict(script="{}"), dict(spec=spec("other", "b"))):
            back()
            why = said(put("its records made again", **files))[0]
            assert "changes" in why, (files, why)
        back()
        put("a test", code="3\n")
        assert "changes a.cpp" in said(put("and back", code="2\n"))[0], "every commit is judged, not their sum"

        def merge(**files):  # main merged, its record (changed on both sides) resolved as here
            back()
            g("merge", "-q", "--no-commit", main)
            return put("main merged", record="r2\n", **files)
        why, commits, remade = said(merge())
        assert (why, remade) == ("", True), why
        assert "changes b.cpp" in said(merge(other="by hand\n"))[0], "a hand in a merge"
        back()
        g("checkout", "-q", "-b", "stage-2", base)
        put("another stage", other="9\n")
        g("checkout", "-q", "stage-1")
        g("merge", "-q", "--no-edit", "stage-2")
        assert "not on main" in said(head())[0]
        g("checkout", "-q", "-B", "stage-1", base)
        assert "made anew" in said(put("anew", code="2\n"))[0]


def main(argv):
    if argv == ["--self-test"]:
        self_test()
        print("follow: self-test ok")
        return 0
    if len(argv) != 2:
        print(__doc__)
        return 2
    why, commits, remade = follow(*argv)
    print(f"not followed: {why}" if why else "followed" + (" (records made again)" if remade else ""))
    for c, subject in commits:
        print(f"  {c[:9]} {subject}")
    return 1 if why else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
