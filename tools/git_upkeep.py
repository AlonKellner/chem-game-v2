#!/usr/bin/env python3
"""(Stage 1125, docs/TDD_1125_ONE_GIT_UPKEEP.md) One git maintenance of the shared repository at a time, in the machine's slots.

git starts one of its own after a fetch, a merge or a commit where it finds the repository untidy, and nothing here kept a
second from starting: on 2026-12-24 from 04:55 UTC 110 repacks ran at once, 72 to 83 % of the CPU the system's overhead of
them, and a pace-hold of 8 minutes took over 50. The automatic one is off (gc.auto=0, maintenance.auto=false in the shared
config: the Inbox, that morning); a land's refresh (tools/land.py) starts this instead.

  git_upkeep.py run [--now]    where due: LOOSE_MOST loose objects or PACKS_MOST packs (git's own bounds), EVERY_S after the
                               last at the least ((Stage 1289) VERY_EVERY_S past VERY_LOOSE loose objects); one on the machine; under tools/slots.py. --now: due whatever is counted
  git_upkeep.py --self-test
"""
import fcntl
import os
import subprocess
import sys
import tempfile
import time

LOOSE_MOST = 6700   # gc.auto's own default
PACKS_MOST = 50     # gc.autoPackLimit's own default
EVERY_S = 3 * 3600
VERY_LOOSE = 2 * LOOSE_MOST  # (Stage 1289) due before EVERY_S: 20373 on 2026-12-24 at 23:06, 2.4 h after the last on a busy evening
VERY_EVERY_S = 1800         # (and not oftener than this, where a run leaves many)
OFF = (("gc.auto", "0"), ("maintenance.auto", "false"))


def git(repo, *args, check=True):
	return subprocess.run(["git", "-C", repo, *args], capture_output=True, text=True, check=check).stdout.strip()


def untidy(repo):
	"""What is over git's bounds, said; "" where nothing is."""
	n = dict(l.split(": ", 1) for l in git(repo, "count-objects", "-v").splitlines() if ": " in l)
	loose, packs = int(n["count"]), int(n["packs"])
	return f"{loose} loose objects, {packs} packs" if loose >= LOOSE_MOST or packs >= PACKS_MOST else ""


def loose_of(repo):
	return int(git(repo, "count-objects").split()[0])


def kept_off(repo):
	"""The automatic maintenance off in REPO's shared config: what was not so, set and returned."""
	changed = [(k, v) for k, v in OFF if git(repo, "config", "--local", "--get", k, check=False) != v]
	for k, v in changed:
		git(repo, "config", "--local", k, v)
	return changed


def in_slots(repo, run=subprocess.run):
	"""The maintenance itself, in the foreground of this process, two of the machine's slots. (Stage 1131) LOCAL=only: it
	waits for them however long, as a land's hold does; a busy Mac refused it (slots.py's 75) at each land, and with git's
	own upkeep off nothing tidied the repository."""
	here = os.path.dirname(os.path.abspath(__file__))
	env = {**os.environ, "LOCAL": "only", "REASON": "the upkeep of this Mac's own repository"}
	return run([sys.executable, "-I", os.path.join(here, "slots.py"), "run", "--slots", "2", "--kind", "test", "--name",
	            "git-upkeep", "--", "git", "-C", repo, "-c", "pack.threads=2", "maintenance", "run", "--quiet"], env=env).returncode


def upkeep(repo, kept, start=in_slots, force=False, now=None, out=print):
	"""0: done, not due, or another at it; else the maintenance's own code. KEPT: the folder of its lock and its last time."""
	now = now or time.time()
	said = time.strftime("%m-%d %H:%M:%S git upkeep: ")
	for k, v in kept_off(repo):
		out(f"{said}{k}={v} set in the shared config (one maintenance at a time: Stage 1125)")
	os.makedirs(kept, exist_ok=True)
	last = os.path.join(kept, "git_upkeep.done")
	with open(os.path.join(kept, "git_upkeep.lock"), "w") as lock:
		try:
			fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
		except BlockingIOError:
			return 0  # (one is at it)
		since = now - os.path.getmtime(last) if os.path.exists(last) else EVERY_S
		if not force and since < EVERY_S and not (since >= VERY_EVERY_S and loose_of(repo) >= VERY_LOOSE):
			return 0
		why = untidy(repo) or ("asked" if force else "")
		if not why:
			return 0
		t0 = time.time()
		rc = start(repo)
		if rc == 0:
			open(last, "w").close()
		out(f"{said}{why}: " + (f"done in {time.time() - t0:.0f} s, now {git(repo, 'count-objects')}" if rc == 0
		    else f"not done (code {rc}): asked again at the next land"))
		return rc


def self_test():
	global LOOSE_MOST, VERY_LOOSE
	with tempfile.TemporaryDirectory() as d:
		repo, kept, said = os.path.join(d, "r"), os.path.join(d, "kept"), []
		subprocess.run(["git", "init", "-q", repo], check=True)
		for i in range(6):
			open(os.path.join(repo, f"f{i}"), "w").write(str(i))
		git(repo, "add", "-A")
		ran = []
		start = lambda r: ran.append(r) or 0
		assert upkeep(repo, kept, start, out=said.append) == 0 and not ran, "not due, and run"
		assert [git(repo, "config", "--local", "--get", k) for k, _ in OFF] == [v for _, v in OFF] and len(said) == 2, said
		assert not kept_off(repo)
		LOOSE_MOST = 5
		assert upkeep(repo, kept, lambda r: ran.append(r) or 9, out=said.append) == 9 and "not done (code 9)" in said[-1], said
		# while one runs, a second does not start (asked from within the first)
		def one(r):
			ran.append(r)
			assert upkeep(repo, kept, start, out=said.append) == 0
			return subprocess.run(["git", "-C", r, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "x"]).returncode \
				or subprocess.run(["git", "-C", r, "maintenance", "run", "--quiet"]).returncode
		del ran[:]
		assert upkeep(repo, kept, one, out=said.append) == 0 and len(ran) == 1 and "done in" in said[-1], (ran, said)
		assert git(repo, "cat-file", "-t", "HEAD") == "commit" and git(repo, "show", "HEAD:f3") == "3"
		for i in range(9):
			subprocess.run(["git", "-C", repo, "hash-object", "-w", "--stdin"], input=f"y{i}", text=True, capture_output=True, check=True)
		assert upkeep(repo, kept, start, out=said.append) == 0 and len(ran) == 1, "again at once"
		assert upkeep(repo, kept, start, out=said.append, now=time.time() + EVERY_S + 60) == 0 and len(ran) == 2, "never again"
		saved, soon = VERY_LOOSE, time.time() + VERY_EVERY_S + 60  # (Stage 1289)
		try:
			assert upkeep(repo, kept, start, out=said.append, now=soon) == 0 and len(ran) == 2, "untidy, not very: waits"
			VERY_LOOSE = 5
			assert upkeep(repo, kept, start, out=said.append) == 0 and len(ran) == 2, "at once after the last"
			assert upkeep(repo, kept, start, out=said.append, now=soon) == 0 and len(ran) == 3, "very untidy: before its time"
		finally:
			VERY_LOOSE = saved
		# (Stage 1131) as slots.py is given it: LOCAL=only with its reason, or a busy Mac refuses it (code 75)
		class Ran:
			returncode = 0
		given = []
		assert in_slots(repo, lambda argv, env: given.append((argv, env)) or Ran) == 0
		assert given[0][1]["LOCAL"] == "only" and given[0][1]["REASON"] and "maintenance" in given[0][0], given
	print("git_upkeep: self-test ok")
	return 0


def main(argv):
	if argv == ["--self-test"]:
		return self_test()
	if argv[:1] != ["run"] or argv[1:] not in ([], ["--now"]):
		print(__doc__)
		return 2
	sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
	import land
	return upkeep(land.worktrees()[1], land.cache_dir(), force=argv[1:] == ["--now"])


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
