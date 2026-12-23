#!/usr/bin/env python3
"""(Stage 286) A GPU run on a snapshot of the Godot project, so the tree is free while it runs.

  gpu_snapshot.py run [--project DIR] -- COMMAND...
      the project (engines/godot: the extension, data, shaders, pictures, its .godot imports) cloned as it stands
      now into ~/Library/Caches/chem-game-v2/gpu/, COMMAND run with GPU_PROJECT its path, the clone removed after
      (whatever happens); COMMAND's status
  gpu_snapshot.py --self-test

A GPU run (make screenshots, pass-cost, prism-shots, pass-times, compile-cost) waits for the GPU's turn and plays
for minutes. On the tree's own project, a `make native` meanwhile (any make that builds) wrote the extension and the
per-pixel source under it, and pass_times and compile_cost wrote their versions' source into it: the tree was held
for the length of the batch (69, 2026-12-07). On a snapshot taken when the run is asked for, it measures the tree
as it was then, and the session builds and edits on. The clone is APFS's (cp -c: no data copied) where it can be,
else a copy (some 30 MB). Its outputs (pictures, logs, profiles) go where the command says: the tree's build/.
Godot's user data (its shader cache) is the project's name's, so a snapshot finds the tree's warm cache.
"""
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STALE_S = 86400  # (a snapshot left by a run killed hard: removed by the next run after a day)


def base_dir():
	if sys.platform == "darwin":
		base = os.path.expanduser("~/Library/Caches")
	else:
		base = os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache")
	d = os.path.join(base, "chem-game-v2", "gpu")
	os.makedirs(d, exist_ok=True)
	return d


def prune(now=None):
	"""Snapshots older than a day: what a run killed hard left."""
	now = now or time.time()
	for name in os.listdir(base_dir()):
		path = os.path.join(base_dir(), name)
		try:
			if now - os.path.getmtime(path) > STALE_S:
				shutil.rmtree(path, ignore_errors=True)
		except OSError:
			pass


# (Stage 627, docs/TDD_627_STALE_EXTENSION_REFUSED.md) what the extension is built from (`make native`): a file here
# newer than the extension means a fast-forward (make land's, a merge) or an edit the build has not taken yet
EXT_INPUTS = ("native/core", "native/game", "native/capi", "native/hosts/godot", "native/tables", "native/datagen",
              "native/cmake", "native/CMakeLists.txt", "data")


def newest_input(root=None):
	"""(mtime, path) of the newest file the extension is built from (build trees skipped)."""
	root = root or ROOT
	best = (0.0, "")
	for top in EXT_INPUTS:
		path = os.path.join(root, top)
		if os.path.isfile(path):
			best = max(best, (os.stat(path).st_mtime, path))
			continue
		for d, dirs, files in os.walk(path):
			dirs[:] = [x for x in dirs if not x.startswith(("build", "."))]
			for f in files:
				fp = os.path.join(d, f)
				try:
					best = max(best, (os.stat(fp).st_mtime, fp))
				except OSError:
					pass
	return best


def extension_stale(project, root=None):
	"""(Stage 627) Why the tree's own project's extension is older than what it is built from, else None. Another
	project (a snapshot, a test's), or one with no extension built, is not judged here."""
	root = root or ROOT
	if os.path.realpath(project) != os.path.realpath(os.path.join(root, "engines", "godot")):
		return None
	exts = [os.path.join(project, "bin", f) for f in os.listdir(os.path.join(project, "bin"))
	        if f.endswith((".dylib", ".so", ".dll"))] if os.path.isdir(os.path.join(project, "bin")) else []
	if not exts:
		return None
	built = max(os.stat(f).st_mtime for f in exts)
	t, path = newest_input(root)
	if t <= built + 1:
		return None
	return (f"the extension ({time.strftime('%m-%d %H:%M', time.localtime(built))}) is older than "
	        f"{os.path.relpath(path, root)} ({time.strftime('%m-%d %H:%M', time.localtime(t))}): a GPU run would play "
	        f"today's tools on yesterday's build (Stage 625: a GPU hung, 'timeout waiting for fence' every frame)")


def mark_built(project, stamp, root=None):
	"""(Stage 876) After a build that succeeded: an extension it had nothing to rebuild for (a ctest line added, a merge
	that touched what does not reach it) is as current as one linked then, so it takes the time the build was asked,
	STAMP's. A source changed since then stays newer than it. True where one was marked."""
	asked = os.stat(stamp).st_mtime
	folder, marked = os.path.join(project, "bin"), False
	for f in os.listdir(folder) if os.path.isdir(folder) else []:
		path = os.path.join(folder, f)
		if f.endswith((".dylib", ".so", ".dll")) and os.stat(path).st_mtime < asked and extension_stale(project, root):
			os.utime(path, (asked, asked))
			marked = True
	return marked


def snapshot(project):
	"""PROJECT cloned as it stands: the snapshot's path (a fresh directory of its own). (Stage 627) The tree's own
	project with an extension older than its sources is refused (GPU_STALE_OK=1: played anyway)."""
	project = os.path.abspath(project)
	why = extension_stale(project)
	if why and os.environ.get("GPU_STALE_OK") != "1":
		raise SystemExit(f"gpu_snapshot: refused: {why}. Run `make native` in {ROOT} first (a make target that plays "
		                 "builds it), or GPU_STALE_OK=1 to play it anyway")
	name = f"{os.path.basename(ROOT)}-{os.getpid()}-{int(time.time() * 1000) % 10**9}"
	dest = os.path.join(base_dir(), name)
	# (Stage 311) the system's cp: a GNU cp first on the PATH has no -c, and every snapshot was then a full copy
	if not (sys.platform == "darwin" and subprocess.run(["/bin/cp", "-cR", project, dest], capture_output=True).returncode == 0):
		shutil.rmtree(dest, ignore_errors=True)
		shutil.copytree(project, dest, symlinks=True)
	# (Stage 311) dated now: a clone keeps the project's own date (APFS's clonefile), and a project not changed for a
	# day was then pruned as stale by any other run while this one played from it
	os.utime(dest, None)
	return dest


def run(project, command):
	prune()
	t0 = time.time()
	snap = snapshot(project)
	print(f"gpu_snapshot: the project as it stands, in {snap} ({time.time() - t0:.1f} s): the tree is free while "
          "this runs", flush=True)
	try:
		return subprocess.run(command, env=dict(os.environ, GPU_PROJECT=snap)).returncode
	except KeyboardInterrupt:
		return 130
	finally:
		shutil.rmtree(snap, ignore_errors=True)


def self_test():
	import tempfile
	with tempfile.TemporaryDirectory() as d:
		project = os.path.join(d, "godot")
		os.makedirs(os.path.join(project, "shaders"))
		os.makedirs(os.path.join(project, ".godot"))
		open(os.path.join(project, "shaders", "a.glslinc"), "w").write("one")
		open(os.path.join(project, ".godot", "extension_list.cfg"), "w").write("res://chem.gdextension")
		os.symlink("shaders", os.path.join(project, "link"))
		global base_dir
		saved = base_dir
		base_dir = lambda: os.path.join(d, "gpu")
		os.makedirs(base_dir())
		try:
			snap = snapshot(project)
			assert open(os.path.join(snap, "shaders", "a.glslinc")).read() == "one"
			assert open(os.path.join(snap, ".godot", "extension_list.cfg")).read() == "res://chem.gdextension"
			assert os.path.islink(os.path.join(snap, "link"))
			# the tree changed after: the snapshot is what it was; the snapshot changed: the tree is not
			open(os.path.join(project, "shaders", "a.glslinc"), "w").write("two")
			open(os.path.join(snap, ".godot", "extension_list.cfg"), "w").write("changed")
			assert open(os.path.join(snap, "shaders", "a.glslinc")).read() == "one"
			assert open(os.path.join(project, ".godot", "extension_list.cfg")).read() == "res://chem.gdextension"
			# run: GPU_PROJECT the snapshot's path, the command's status, the snapshot gone after
			out = os.path.join(d, "seen")
			rc = run(project, [sys.executable, "-c", "import os,sys; open(sys.argv[1], 'w').write(os.environ['GPU_PROJECT']); "
                               "sys.exit(open(os.path.join(os.environ['GPU_PROJECT'], 'shaders', 'a.glslinc')).read() == 'two' and 3)", out])
			seen = open(out).read()
			assert rc == 3 and seen.startswith(base_dir()) and not os.path.exists(seen), (rc, seen)
			# a day-old snapshot pruned, a fresh one kept
			old, new = os.path.join(base_dir(), "old"), os.path.join(base_dir(), "new")
			os.makedirs(old)
			os.makedirs(new)
			os.utime(old, (time.time() - 2 * STALE_S, time.time() - 2 * STALE_S))
			prune()
			assert not os.path.exists(old) and os.path.exists(new)
			# (Stage 311) a project untouched for days: its fresh snapshot is not pruned as stale while it plays
			os.utime(project, (time.time() - 2 * STALE_S, time.time() - 2 * STALE_S))
			snap = snapshot(project)
			prune()
			assert os.path.exists(snap), "a fresh snapshot of an old project pruned"
		finally:
			base_dir = saved
	self_test_627()
	print("gpu_snapshot: self-test ok")
	return 0


def self_test_627():
	"""(Stage 627) the tree's own project: refused when a source is newer than its extension, played when not;
	another project, or none built, not judged; GPU_STALE_OK=1 plays it anyway."""
	import tempfile
	with tempfile.TemporaryDirectory() as root:
		project = os.path.join(root, "engines", "godot")
		os.makedirs(os.path.join(project, "bin"))
		os.makedirs(os.path.join(root, "native", "game", "src"))
		os.makedirs(os.path.join(root, "native", "build", "x"))
		src = os.path.join(root, "native", "game", "src", "lab.cpp")
		ext = os.path.join(project, "bin", "libchem_gd.macos.arm64.dylib")
		open(src, "w").write("a")
		assert extension_stale(project, root) is None                       # nothing built: not judged
		open(ext, "w").write("built")
		t = time.time()
		os.utime(src, (t - 100, t - 100))
		os.utime(ext, (t - 50, t - 50))
		assert extension_stale(project, root) is None                       # built after its sources
		built_out = os.path.join(root, "native", "build", "x", "o.o")      # a build tree's output: not a source
		open(built_out, "w").write("o")
		assert extension_stale(project, root) is None
		os.makedirs(os.path.join(root, "data"))
		open(os.path.join(root, "data", "x.json"), "w").write("{}")
		why = extension_stale(project, root)                                # data changed after (embedded at build)
		assert why and "data/x.json" in why, why
		os.utime(os.path.join(root, "data", "x.json"), (t - 100, t - 100))
		os.utime(src, (t, t))                                               # a fast-forward touched a source
		why = extension_stale(project, root)
		assert why and "native/game/src/lab.cpp" in why, why
		# (Stage 876) the build asked after the source changed had nothing to rebuild: current; a source changed since: not
		stamp = os.path.join(root, "native", "build", "asked")
		open(stamp, "w").close()
		os.utime(stamp, (t + 10, t + 10))
		assert mark_built(project, stamp, root) and extension_stale(project, root) is None
		os.utime(src, (t + 20, t + 20))
		assert not mark_built(project, stamp, root) and extension_stale(project, root)
		os.utime(ext, (t + 30, t + 30))                                     # linked by the build itself: its own time kept
		assert not mark_built(project, stamp, root) and os.stat(ext).st_mtime == t + 30
		os.utime(ext, (t - 50, t - 50))
		assert extension_stale(os.path.join(root, "elsewhere"), root) is None  # another project: not judged
		global ROOT
		saved = ROOT
		ROOT = root
		try:
			try:
				snapshot(project)
				assert False, "a stale extension's project snapshotted"
			except SystemExit as e:
				assert "make native" in str(e), e
			os.environ["GPU_STALE_OK"] = "1"
			try:
				shutil.rmtree(snapshot(project))
			finally:
				os.environ.pop("GPU_STALE_OK", None)
		finally:
			ROOT = saved


def main(argv):
	if argv[:1] == ["--self-test"]:
		return self_test()
	if argv[:1] == ["built"] and len(argv) == 3:  # (Stage 876) make native, its build over: PROJECT STAMP
		if mark_built(os.path.abspath(argv[1]), argv[2]):
			print("gpu_snapshot: the extension is current (nothing of it to rebuild)")
		return 0
	if argv[:1] == ["run"] and "--" in argv:
		sep = argv.index("--")
		opts, command = argv[1:sep], argv[sep + 1:]
		project = os.path.join(ROOT, "engines", "godot")
		if opts[:1] == ["--project"] and len(opts) == 2:
			project = opts[1]
		elif opts:
			print(__doc__)
			return 2
		if not command:
			print(__doc__)
			return 2
		return run(project, command)
	print(__doc__)
	return 2


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
