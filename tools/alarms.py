#!/usr/bin/env python3
"""(Stage 628, docs/TDD_628_ALARMS_WITH_OWNERS.md; the dev-cycle backlog's item 2, the Inbox's order, 2026-12-20) What
has waited too long, told to its owner and to the Inbox: no session has to notice it by hand.

  - **Main's known failures** (the entries main's newest gate or sanitizers run failed, tools/ci.py known_failures)
    open past ALARM_KNOWN_H hours. The owner: the stage landed between the run that last passed it and the first that
    failed it (one: that stage; several: one of them, to bisect; none: Watch, a runner's or the tooling's).
  - **A branch left out of the queue** (its train failed, conflicted, its records or version refused, the conductor
    stopped on it) past ALARM_OUT_H hours and not queued again. The owner: that branch's session.
  - (Stage 657) **SM1 rows a red daily walk found** (smooth.yml), attributed by smooth-blame.yml (tools/smooth_blame.py)
    to the land that made each: one alarm an owner, while main's newest walk is red. The owner: that stage; a train's
    own commit, or a row no bisect placed: Watch.

Each is put to the Inbox once (`make ask KIND=question`: the alarm, its owner, the claim's session and worktree), and
said at every make in the owner's worktree (`!! alarm:`) while it holds. One the Inbox answered is put again after
ALARM_AGAIN_H hours if it still holds. The check runs at every make (tools/train.py banner), once in CHECK_EVERY_S on
the machine, and asks GitHub nothing itself: main's known failures as the conductor last read them
(land/main_known.json), read afresh through the shared reader (Stage 626) only when that is over KNOWN_READ_S old.

  alarms.py check [--force]     # the check now (raises what is due), its alarms printed
  alarms.py list                # the alarms that hold, with their owners and requests
  alarms.py --self-test
"""
import calendar
import fcntl
import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ALARM_KNOWN_H = float(os.environ.get("ALARM_KNOWN_H", "3"))
ALARM_OUT_H = float(os.environ.get("ALARM_OUT_H", "3"))
# (Stage 1003; Flow's measure of 2026-12-23: six signed stages (701, 880, 939, 951, 924, 946) queued 4 to 23 h behind
# bases nobody had queued: 827, 675, 693) a queued branch held behind a base not queued, past ALARM_HELD_H
ALARM_HELD_H = float(os.environ.get("ALARM_HELD_H", "1"))
ALARM_AGAIN_H = float(os.environ.get("ALARM_AGAIN_H", "24"))
ALARM_OLDEST_H = 72.0  # a branch out longer than three days is let go (the train's banner's own horizon)
PENDING_MOST_H = float(os.environ.get("ALARM_PENDING_MOST_H", "6"))  # a newer run waited for this long at most
CHECK_EVERY_S = 600.0
KNOWN_READ_S = 3600.0
OUT = ("conflict", "records", "failed", "version", "stopped")  # tools/train.py FINAL, but landed


def land_dir():
	import land
	return land.cache_dir()


MAIN_WORKFLOWS = ("main.yml", "verify-main.yml")  # (Stage 728) an alarm of main's failures reads main's own runs alone


def asked_path():
	"""(Stage 728) Every alarm put to the Inbox, {key: {"raised", "id", "what"}}: a file of its own, which a worktree on
	older tools (a make there checks too, with its own alarms.py) never rewrites: requests 200, 209, 231 and 235 asked the
	same rows four times as such a make dropped the alarm from alarms.json."""
	return os.path.join(SCRATCH or land_dir(), "alarms_asked.json")


# (Stage 1018; the inbox, after 1018's first build put 105 false alarms in the live inbox from a make in its worktree) a
# checkout whose alarms.py or inbox.py is not main's (an unlanded branch's, or one on older tools) writes to a scratch
# inbox and ledger of its own, never the live ones: only main's tools, or a branch landing (LAND_LANDING=1), write there
SCRATCH = ""
LIVE_TOOLS = ("tools/alarms.py", "tools/inbox.py")


def live_tools(blob=None, main_blob=None):
	"""(Stage 1018) Whether these tools may write to the live inbox and ledger: main's own (LIVE_TOOLS, blob for blob),
	or a branch landing."""
	if os.environ.get("LAND_LANDING") == "1":
		return True
	blob = blob or (lambda f: subprocess.run(["git", "hash-object", os.path.join(ROOT, f)], capture_output=True,
	                                         text=True).stdout.strip())
	main_blob = main_blob or (lambda f: subprocess.run(["git", "rev-parse", "-q", "--verify", f"origin/main:{f}"], cwd=ROOT,
	                                                   capture_output=True, text=True).stdout.strip())
	try:
		return all(blob(f) and blob(f) == main_blob(f) for f in LIVE_TOOLS)
	except OSError:
		return False


def scratch_inbox():
	"""(Stage 1018) This checkout's own inbox and ledger, where its tools are not main's: their directory, set."""
	global SCRATCH
	name = re.sub(r"[^A-Za-z0-9._-]", "-", subprocess.run(["git", "symbolic-ref", "--short", "-q", "HEAD"], cwd=ROOT,
	                                                       capture_output=True, text=True).stdout.strip() or "detached")
	SCRATCH = os.path.join(os.path.dirname(land_dir()), "inbox-scratch", name)
	os.makedirs(SCRATCH, exist_ok=True)
	os.environ["CHEM_INBOX"] = SCRATCH
	return SCRATCH


def same_alarm(what):
	"""(Stage 728) An alarm's words with what grows as it waits (its hours, the lands since) taken out."""
	return re.sub(r"\bfor \d+(\.\d+)? h\b|\(\d+ lands since\)|\s+", " ", what or "").strip()


def asked_before(key, what, now, asked=None, requests=None):
	"""(Stage 728) The newest request in ALARM_AGAIN_H that put this alarm to the Inbox, as kept ({"raised", "id"}), or
	None: by its key in the asked file, else by its words among the inbox's requests (asked by any tools' version)."""
	got = []
	a = (asked if asked is not None else load(asked_path(), {})).get(key)
	if a and now - a.get("raised", 0) < ALARM_AGAIN_H * 3600:
		got.append({"raised": a["raised"], "id": a.get("id")})
	if requests is None:
		try:
			import inbox
			requests = inbox.requests()
		except (OSError, ValueError, ImportError):
			requests = []
	words = same_alarm(what)
	for e in requests:
		if words and now - e.get("at", 0) < ALARM_AGAIN_H * 3600 and same_alarm(e.get("summary")) == words:
			got.append({"raised": e.get("at", 0), "id": e.get("id")})
	return max(got, key=lambda h: h["raised"]) if got else None


def state_path():
	return os.path.join(SCRATCH or land_dir(), "alarms.json")


def known_path():
	return os.path.join(land_dir(), "main_known.json")


def smooth_path():
	"""(Stage 657) The newest attribution of a red walk and main's newest walk, as last read."""
	return os.path.join(land_dir(), "smooth_blame.json")


def load(path, default):
	try:
		with open(path) as f:
			return json.load(f)
	except (OSError, ValueError):
		return default


def save(path, value):
	with open(path + f".{os.getpid()}", "w") as f:
		json.dump(value, f, indent=1, sort_keys=True)
	os.replace(path + f".{os.getpid()}", path)


def older_main(tip, than):
	"""(Stage 1289) Whether TIP is a commit of main before THAN."""
	return bool(tip and than and tip != than) and subprocess.run(["git", "-C", ROOT, "merge-base", "--is-ancestor", tip, than],
	                                                             capture_output=True).returncode == 0


MENDED_H = 24.0  # (Stage 1360) how long what main mended still excuses a gate that ran before


def ends_of(row):
	"""(Stage 1596) A mended ROW's {tree ("" any): (when read as mended, until when main may have failed it there)}."""
	return row.get("ends") or {t: (row.get("mended_at", 0), row.get("until", 0)) for t in run_kinds(row) or [""]}


def run_kinds(info):
	import ci
	return ci.run_kinds(info)


def mended_of(prev, known, now, until):
	"""(Stage 1360, docs/TDD_1360_JUDGED_BY_ITS_TIME.md) What main failed and passes now: {entry: its row, "mended_at" (when
	read) and "until": a run begun before then may have had main's failure in it}. PREV: main_known.json as it stands.
	(Stage 1596) In each kind of run by itself, "ends" (`ends_of`): one still failing under the sanitizer hid that the
	ordinary run's was mended."""
	was, out = prev.get("known"), {}
	rows = [(n, i, ends_of(i)) for n, i in (prev.get("mended") or {}).items()]
	rows += [(n, i, {t: (now, until or now) for t in run_kinds(i) or [""]}) for n, i in (was.items() if isinstance(was, dict) else ()) if isinstance(i, dict)]
	for n, i, ends in rows:
		fails = (run_kinds(known[n]) or None) if n in known else []  # None: in any kind of run
		left = {t: tuple(e) for t, e in ends.items() if fails is not None and t not in fails and not (t == "" and fails) and now - e[0] < MENDED_H * 3600}
		if left and not i.get("expired"):
			ends = {**(out[n]["ends"] if n in out else {}), **left}
			at, till = max(ends.values())
			out[n] = {**i, "ends": ends, "trees": sorted(t for t in ends if t), "mended_at": at, "until": till}
	return out


def mended_then(got, began):
	"""(Stage 1360) {entry: its row} of GOT's (main_known.json) mended ones that main still failed for a run begun at BEGAN,
	(Stage 1596) "trees" those kinds of run it still failed in."""
	out = {}
	for n, i in (got.get("mended") or {}).items():
		if held := {t for t, (_, until) in ends_of(i).items() if began and began < until}:
			out[n] = {**i, "tree": None, "trees": [] if "" in held else sorted(held)}
	return out


def note_known(known, main_tip, now=None, older=older_main, until=None):
	"""(the conductor, tools/train.py main_known) main's known failures as read, for the check to use. (Stage 1289) Those read
	for a train on an older main are that train's alone: not written over a newer main's (kept.1, mended at 00:00 on
	2026-12-25 and passed by main's run, was written back at 00:15 from the main before it, and its alarm rang anew).
	(Stage 1360) UNTIL: when main's newest judged run began: what leaves the list here is kept as mended (`mended_of`)."""
	prev = load(known_path(), {})
	if older(main_tip, prev.get("tip")):
		return
	try:
		at = now or time.time()
		save(known_path(), {"at": at, "tip": main_tip, "known": known, "mended": mended_of(prev, known, at, until)})
	except OSError:
		pass


def claim_of(stage, claims):
	"""The newest claim of STAGE: its session's name (who) and worktree (cwd), or {}."""
	got = [c for c in claims if c.get("n") == stage]
	return got[-1] if got else {}


def owner_said(stage, claims):
	c = claim_of(stage, claims)
	return f"Stage {stage}" + (f" ({c.get('who')}, worktree {os.path.basename(c.get('cwd') or '') or '?'})" if c else "")


def files_of(stages):
	"""(Stage 788) {stage: the files its land changed} for STAGES on main ("Merge Stage N"); one not found here, left out."""
	out = {}
	log = subprocess.run(["git", "-C", ROOT, "log", "--first-parent", "-n", "400", "--format=%H %s", "origin/main"],
	                     capture_output=True, text=True).stdout
	for sha, n in re.findall(r"^(\w{40}) Merge Stage (\d+)\b", log, re.M):
		if int(n) in stages and int(n) not in out:
			got = subprocess.run(["git", "-C", ROOT, "diff", "--name-only", f"{sha}^1", sha], capture_output=True, text=True)
			if got.returncode == 0:
				out[int(n)] = set(got.stdout.split())
	return out


# a change the map of an entry does not name but may reach it: a header's constants (no line of it run), what builds the
# tree, the data made into its tables
MAY_REACH = re.compile(r"^native/(?!tests/).*(\.(h|hpp|inc|cmake)|CMakeLists\.txt)$|^native/(datagen|tables)/|^data/[^/]+\.json$|^Makefile$")


def reached_by(names, stages, reach=None, changed=None):
	"""(Stage 788, docs/TDD_788_WHOSE_FAILURE.md) STAGES in two: those whose land changed what one of the entries NAMES
	reaches (the impact map: the sources it ran, the files it read, its test file), or what may (MAY_REACH), or whose files
	are not known; and the rest. An entry the map lacks tells nothing: every stage may have broken it."""
	if len(stages) < 2:
		return list(stages), []
	if reach is None:
		import impact
		reach = impact.load()
	maps = [reach.get(n) for n in names]
	if not all(maps):
		return list(stages), []
	files = set().union(*(set(m.get("sources", [])) | set(m.get("data", [])) | {m.get("test_file")} for m in maps))
	changed = (changed or files_of)(stages)
	may = [s for s in stages if s not in changed or any(f in files or MAY_REACH.match(f) for f in changed[s])]
	return (may, [s for s in stages if s not in may]) if may else (list(stages), [])


def known_alarms(known, now, claims, lands_since=lambda sha: None, pending=lambda wf, sha: False, reached=lambda names, stages: (stages, [])):
	"""Main's known failures open past ALARM_KNOWN_H: [(key, owner branches, summary, question)], one per run that
	first failed them (its entries together). (The Inbox, 2026-12-20) One whose workflow runs again on a newer main
	(PENDING(workflow, the failing run's commit): when that run was made, else None) waits for that run's verdict, while
	it is younger than PENDING_MOST_H (a run stuck that long is no answer): a land since may be its fix (Stage 606's
	was, while alarms 39 and 40 fired on the run before it). (2026-12-20, alarm 56) Counted from the newer run, not
	from the failure: a failure 12 h old whose newer run had run 4.7 h was not held."""
	groups = {}
	for name, info in sorted((known or {}).items()):
		if info.get("workflow") not in MAIN_WORKFLOWS:
			continue  # (Stage 728, the inbox's requests 234: a remote check's failure is the train's to let past, not an alarm)
		try:
			at = time.mktime(time.strptime(info.get("since_at", ""), "%Y-%m-%dT%H:%M:%SZ")) - time.timezone
		except ValueError:
			continue
		if now - at < ALARM_KNOWN_H * 3600:
			continue
		key = f"known:{info.get('workflow')}:{str(info.get('since', ''))[:12]}"
		g = groups.setdefault(key, {"names": [], "info": info, "at": at})
		g["names"].append(name)
	out = []
	for key, g in groups.items():
		info, names = g["info"], g["names"]
		newer = pending(info.get("workflow"), info.get("run_sha"))
		if newer is not None and newer is not False and now - float(newer) < PENDING_MOST_H * 3600:
			continue
		stages = [int(s) for s in info.get("stages") or [] if str(s).isdigit()]
		stages, others = reached(names, stages)  # (Stage 788)
		hours = (now - g["at"]) / 3600
		lands = lands_since(info.get("since", ""))
		if len(stages) == 1:
			owner, owners = owner_said(stages[0], claims), [f"stage-{stages[0]}"]
		elif stages:
			owner = (f"one of {len(stages)} stages landed between, " + ", ".join(owner_said(s, claims) for s in stages[:6])
			         + (f" and Stages {', '.join(str(s) for s in stages[6:])}" if len(stages) > 6 else "")
			         + " (bisect: which one broke it)")
			owners = [f"stage-{s}" for s in stages]
		if stages and others:
			owner += f"; {len(others)} more landed between and changed nothing it reaches: {', '.join(str(s) for s in others[:12])}"
		if stages:
			pass
		elif info.get("passed"):
			owner, owners = "Watch (no stage landed between its last pass and its failure: a runner's or the tooling's)", []
		else:
			owner, owners = (f"Watch (no run read passed it, the last {15} of main's: which stage broke it is to be found)", [])
		what = (f"ALARM: main fails {', '.join(names[:6])}{f' and {len(names) - 6} more' if len(names) > 6 else ''} "
		        f"({info.get('workflow')}, {info.get('tree')}) for {hours:.1f} h, since {str(info.get('since', ''))[:9]}"
		        + (f" ({lands} lands since)" if lands is not None else "") + f"; last passed at "
		        f"{str(info.get('passed', ''))[:9] or 'none read'}; run {info.get('run')}. Owner: {owner}.")
		out.append((key, owners, what, "Tell the owner to fix it forward (a new stage), or say who has it; or bring it "
		            "to the user."))
	return out


def out_alarms(states, queued, now, claims, landed=None):
	"""Branches left out of the queue past ALARM_OUT_H, not queued again: [(key, owner branches, summary, question)].
	(Stage 1261) Not one whose stage has LANDED ({n: when}, `landed_stages`) since it was left out, on whatever branch: 914 landed
	as stage-914-alone at 2026-12-24 00:00, and stage-914, stopped seven hours before, was told of 27 h out. One left out after
	its stage's land (more work on it) is told as before. (Stage 1264) Nor one taken out as "renamed stage-N" while stage-N
	is queued, or has landed since: stage-recfix, queued as stage-1191, was told of 3.1 h out on 2026-12-24."""
	out = []
	for b, s in sorted(states.items()):
		what, at = s.get("train"), s.get("train_at", 0)
		if what not in OUT or b in queued or not (ALARM_OUT_H * 3600 <= now - at <= ALARM_OLDEST_H * 3600):
			continue
		m = re.search(r"(\d+)", b)
		if m and (landed or {}).get(int(m.group(1)), 0) > at:
			continue
		new = re.search(r"\brenamed (stage-(\d+)\S*?)(?=[;,.)\s]|$)", s.get("train_hint") or "")
		if new and (new.group(1) in queued or (landed or {}).get(int(new.group(2)), 0) > at):
			continue
		owner = owner_said(int(m.group(1)), claims) if m else b
		out.append((f"out:{b}:{int(at)}", [b], f"ALARM: {b} out of the queue for {(now - at) / 3600:.1f} h ({what}: "
		            f"{(s.get('train_hint') or '')[:200]}){' ' + s['train_url'] if s.get('train_url') else ''}. "
		            f"Owner: {owner}.", "Tell the owner to fix it and make land again (or withdraw it); or bring it to "
		            "the user."))
	return out


ALARM_UNQUEUED_H = 0.5  # (Stage 1018; the inbox's answer to q734)


ALARM_UNQUEUED_OLDEST_H = 24.0  # (a sign-off older is the owner's to have dropped, or the inbox's to have seen)


def unqueued_alarms(signed, states, queued, now, claims, landed=()):
	"""(Stage 1018) Stages signed off past ALARM_UNQUEUED_H and not queued since (SIGNED: [(branch, stage, signed at)]; no
	land state of theirs since, and not in the queue): [(key, owner branches, summary, question)]."""
	out = []
	for b, n, at in signed:
		s = states.get(b) or {}
		if b in queued or s.get("train_at", 0) >= at or not (ALARM_UNQUEUED_H * 3600 <= now - at <= ALARM_UNQUEUED_OLDEST_H * 3600):
			continue
		if n in landed:  # (a landed stage's state is cleaned after: it is never unqueued)
			continue
		out.append((f"unqueued:{b}:{int(at)}", [b], f"ALARM: {b} signed off {(now - at) / 3600:.1f} h ago and not "
		            f"queued. Owner: {owner_said(n, claims) if n else b}.", "Tell the owner to make land (the sign-off "
		            "queues the tip asked itself, Stage 1018; this one moved on or could not be queued); or bring it to the user."))
	return out


def landed_stages():
	"""(Stage 1018) The stages merged into main in its last four days: {n: when, the last time} (Stage 1261)."""
	try:
		got = subprocess.run(["git", "log", "origin/main", "--merges", "--since=4 days ago", "--format=%ct %s"], cwd=ROOT,
		                     capture_output=True, text=True, timeout=60).stdout
		return {int(n): int(at) for at, n in reversed(re.findall(r"^(\d+) Merge Stage (\d+)", got, re.M))}  # (newest first: the last kept)
	except (OSError, subprocess.SubprocessError):
		return {}


def tips_on_main(states, cwd=ROOT):
	"""(Stage 1457, docs/TDD_1457_CARRIED_IS_LANDED.md) Those of the branches STATES ({branch: its land state}) whose work is on
	main whatever stage's name it landed under: its tip on origin is on origin/main, or, its branch deleted there, the tip the
	train had. A branch with a newer commit is not. 2026-12-25: 721 landed within 1179 at 13:18, and was told of 13.8 h out.
	(Stage 1614) Nor is it out where all it has past main are merges and commits of no file (a sign-off's): 1173, landed within
	1514, was told of 27 h out for three merges of main, and 1574, landed within 1513, for its sign-off."""
	def git(*args):
		return subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True, timeout=60)
	refs = "refs/remotes/origin/"

	def no_work(b):  # (one of 30 newest commits that changes a file is enough to say no)
		got = git("log", "--no-merges", "--max-count=30", "--format=", "--name-only", "origin/main.." + refs + b)
		return got.returncode == 0 and not got.stdout.strip()
	try:
		of = lambda *merged: {r[len(refs):] for r in git("for-each-ref", *merged, "--format=%(refname)", refs + "stage-*").stdout.split()}
		there, on = of(), of("--merged=origin/main")
		return {b for b, s in states.items() if b in on or (b not in there and s.get("train_tip")
		        and git("merge-base", "--is-ancestor", s["train_tip"], "origin/main").returncode == 0) or (b in there and no_work(b))}
	except (OSError, subprocess.SubprocessError):
		return set()


def signed_requests(now):
	"""(Stage 1018) The inbox's signed sign-offs of the last ALARM_OLDEST_H: [(branch, stage, signed at)]."""
	try:
		import inbox
		got = []
		for e in inbox.requests():
			if inbox.kind_of(e) != "signoff" or not e.get("branch"):
				continue
			if not (e.get("status") == "signed" or (e.get("status") == "escalated" and e.get("provisional"))):
				continue
			at = max([h.get("at", 0) for h in e.get("history", []) if h.get("verdict") in ("signed", "escalated")] or [0])
			if at and now - at <= ALARM_UNQUEUED_OLDEST_H * 3600:
				got.append((e["branch"], e.get("stage"), at))
		newest = {}
		for b, n, at in got:  # the newest sign-off of a branch alone
			newest[b] = max(newest.get(b, (b, n, 0)), (b, n, at), key=lambda x: x[2])
		return list(newest.values())
	except Exception:
		return []


def held_alarms(states, queued, now, claims):
	"""(Stage 1003) Queued branches held past ALARM_HELD_H behind a base that is not queued (the conductor's train_held,
	"made on Stage N, ..., Stage M not queued"): [(key, owner branches, summary, question)], the base's owners first."""
	out = []
	for b, s in sorted(states.items()):
		held, at = s.get("train_held") or "", s.get("train_held_at", 0)
		if b not in queued or "not queued" not in held or not (ALARM_HELD_H * 3600 <= now - at <= ALARM_OLDEST_H * 3600):
			continue
		gone = re.search(r", (Stage [\d, ]+) not queued", held)
		bases = [int(x) for x in re.findall(r"\d+", gone.group(1))] if gone else []
		owners = [f"stage-{n}" for n in bases] + [b]
		said = ", ".join(owner_said(n, claims) for n in bases)
		out.append((f"held:{b}:{int(at)}", owners, f"ALARM: {b}, signed and queued, held {(now - at) / 3600:.1f} h behind "
		            f"{said or held}, not queued: it lands only when they do.", "Tell the bases' owners to make land on "
		            "them, or to take " + b + " out (make land-out) and land it on main alone; or bring it to the user."))
	return out


def smooth_alarms(state, claims):
	"""(Stage 657) The rows of a red walk by their owners, while main's newest walk (STATE's walk) is red:
	[(key, owner branches, summary, question)]. (Stage 1268) Only the newest walk's own: an attribution of an older walk
	says what main was. On 2026-12-24 the rows of 12-22 were told, as every attribution since had been cancelled at its limit
	(which tools/errors.py now tells: main_unverified). Nor a row "standing" (Stage 1269's word: in the walk before too, told then);
	the new rows no search placed are told with why (too many to search)."""
	blame, walk = (state or {}).get("blame"), (state or {}).get("walk")
	if not blame or not walk or walk[1] != "failure" or str(blame.get("run")) != str(walk[0]):
		return []
	groups = {}
	for r in blame.get("rows", []):
		if r.get("standing"):
			continue
		if r.get("stage"):
			who = f"stage-{r['stage']}"
		elif r.get("first"):
			who = f"commit-{r['first'][:12]}"
		else:
			who = "unplaced"
		groups.setdefault(who, []).append(r)
	out = []
	for who, rows in sorted(groups.items()):
		first = rows[0]
		if who.startswith("stage-"):
			owner, owners = owner_said(int(first["stage"]), claims), [who]
			where = f"first at Stage {first['stage']}'s land ({first['first'][:9]})"
		elif who.startswith("commit-"):
			owner, owners = "Watch (a train's own commit: its records or shares; which stage's, to be found)", []
			where = f"first at {first['first'][:9]} ({first.get('subject', '')[:80]})"
		else:
			owner, owners = "Watch (no land placed: older than the walks read, or its bisect skipped)", []
			where = f"not placed ({first['why']})" if first.get("why") else "not placed"
		rows_said = "; ".join(f"{r['id']} {r['kind']} {r['said']}" for r in rows[:4]) + (
			f"; and {len(rows) - 4} more" if len(rows) > 4 else "")
		out.append((f"smooth:{str(blame.get('bad', ''))[:12]}:{who}", owners,
		            f"ALARM: SM1, {len(rows)} rows new or worse on main at {str(blame.get('bad', ''))[:9]} (smooth run "
		            f"{blame.get('run')}), {where}: {rows_said}. Owner: {owner}.",
		            "Tell the owner to make it smooth (a new stage), or to record it where it stands (make smooth-record "
		            "ID=... APPROVED=1, the user's to approve); or bring it to the user."))
	return out


def read_smooth(cached):
	"""(Stage 657) Main's newest walk (id, verdict) and the newest attribution of a red one (smooth-blame.yml after a
	walk, its blame.json fetched once a run), through the shared reader: the state to keep, or None (GitHub silent)."""
	import ci
	import tempfile
	try:
		r = ci.repo()
		walks = json.loads(ci.gh("api", f"repos/{r}/actions/workflows/smooth.yml/runs?branch=main&status=completed&per_page=5"))
		blames = json.loads(ci.gh("api", f"repos/{r}/actions/workflows/smooth-blame.yml/runs?status=completed&per_page=10"))
	except (ci.Offline, OSError, ValueError):
		return None
	walk = next(([w["id"], w["conclusion"]] for w in walks.get("workflow_runs", [])
	             if w.get("conclusion") in ("success", "failure")), None)
	newest = next((b for b in blames.get("workflow_runs", [])
	               if b.get("event") == "workflow_run" and b.get("conclusion") == "success"), None)
	state = {"walk": walk, "run": newest["id"] if newest else None, "blame": None}
	if newest and cached.get("run") == newest["id"]:
		state["blame"] = cached.get("blame")
	elif newest:
		with tempfile.TemporaryDirectory() as d:
			try:
				ci.gh("run", "download", str(newest["id"]), "-R", r, "-n", "smooth-blame", "-D", d)
				with open(os.path.join(d, "blame.json")) as f:
					state["blame"] = json.load(f)
			except (ci.Offline, OSError, ValueError):
				return None
	return state


def due(alarms, held, now, status, fixed=lambda key, h: False):
	"""The alarms to put to the Inbox now: new ones, and those it answered that still hold ALARM_AGAIN_H after they were
	raised, or (Stage 678, the Inbox) once the stage its answer named has landed and the entry fails with it
	(FIXED(key, held): answered_stage_failed)."""
	got = []
	for key, owners, what, question in alarms:
		h = held.get(key)
		if h is None or (status(h.get("id")) not in ("open", "escalated") and
		                 (now - h.get("raised", 0) >= ALARM_AGAIN_H * 3600 or fixed(key, h))):
			got.append((key, owners, what, question))
	return got


def answered_stage_failed(h, run_sha, answer=None, merges=None):
	"""(Stage 678) Whether a stage that the Inbox's answer to the alarm H named landed after the alarm was raised, and is in
	RUN_SHA, the commit main's newest failing run was made on. ANSWER(id) its words; MERGES(sha) [(time, subject)]."""
	if not run_sha:
		return False

	def said(n):
		import inbox
		try:
			return (inbox.load(n).get("history") or [{}])[-1].get("why", "")
		except (OSError, ValueError, KeyError):
			return ""

	def landed(sha):
		r = subprocess.run(["git", "-C", ROOT, "log", "--first-parent", "-n", "100", "--format=%ct %s", sha], capture_output=True, text=True)
		return [(int(l.split(" ", 1)[0]), l.split(" ", 1)[1]) for l in r.stdout.splitlines() if " " in l]
	named = set(re.findall(r"\bStage (\d+)", (answer or said)(h.get("id"))))
	got = {m.group(1) for at, m in ((at, re.match(r"Merge Stage (\d+)\b", s)) for at, s in (merges or landed)(run_sha) if at > h.get("raised", 0)) if m}
	return bool(named & got)


def lands_since_of(sha):
	if not sha:
		return None
	# (Stage 964) a commit not here is not fetched: a runner's clone holds no blobs, and asked GitHub for the self-test's
	# made-up one until the entry's 300 s limit, twice (953's gate, 2026-12-23)
	r = subprocess.run(["git", "-C", ROOT, "rev-list", "--count", "--first-parent", "--merges", f"{sha}..origin/main"],
	                   capture_output=True, text=True, env=dict(os.environ, GIT_NO_LAZY_FETCH="1"))
	return int(r.stdout.strip()) if r.returncode == 0 and r.stdout.strip().isdigit() else None


def main_checkout():
	r = subprocess.run(["git", "-C", ROOT, "rev-parse", "--path-format=absolute", "--git-common-dir"],
	                   capture_output=True, text=True)
	return os.path.dirname(r.stdout.strip()) if r.returncode == 0 else ROOT


def inbox_ask(what, question, owners, claims):
	"""The alarm put to the Inbox as a question, from the owner's worktree where it has one (its banner then says the
	answer), else from the main checkout: its request's id."""
	import inbox
	cwd = None
	for b in owners:
		m = re.search(r"(\d+)", b)
		c = claim_of(int(m.group(1)), claims) if m else {}
		for d in (os.path.join(main_checkout(), ".claude", "worktrees", b), c.get("cwd")):
			if d and os.path.isdir(d) and inbox.git("symbolic-ref", "--short", "-q", "HEAD", cwd=d) == b:
				cwd = d
				break
		if cwd:
			break
	return inbox.ask(what, question=question, kind="question", cwd=cwd or main_checkout())


def inbox_status(n):
	import inbox
	try:
		return inbox.load(n)["status"] if n else None
	except (OSError, ValueError, KeyError):
		return None


def gather(now, known_reader=None, pending=None, smooth_reader=None):
	"""(alarms that hold, claims) from the machine's state: the queue, each branch's outcome, main's known failures;
	(Stage 657) a red walk's rows (SMOOTH_READER(cached): read afresh when over KNOWN_READ_S old)."""
	import land
	d = land_dir()
	queued = {it.get("branch") for it in load(os.path.join(d, "queue.json"), [])} if isinstance(
		load(os.path.join(d, "queue.json"), []), list) else set()
	states = {}
	for f in glob.glob(os.path.join(d, "*.json")):
		b = os.path.basename(f)[:-5]
		if b in ("queue", "alarms", "main_known") or not re.match(r"^stage-", b):
			continue
		s = land.load_state(b)
		if isinstance(s, dict):
			states[b] = s
	claims = load(os.path.join(os.path.dirname(d), "peers", "claims.json"), [])
	cached = load(known_path(), {})
	fails = lambda known: known_alarms(known, now, claims, lands_since_of, pending or pending_run, reached_by)
	of_main = None if known_reader and now - cached.get("at", 0) > KNOWN_READ_S else fails(cached.get("known"))
	# (Stage 1630) one not told yet is told from a list read now: the run waited for may have ended since the list was read
	# (requests 1767, 1768: read at 08:54, main's run that passed the entries ended at 09:01, the alarm rang at 09:07)
	told = load(state_path(), {})
	if known_reader and (of_main is None or any(k not in told and k not in told.get("_quiet", {}) for k, _, _, _ in of_main)):
		got = known_reader()
		of_main = fails(got if got is not None else cached.get("known"))
	smooth = load(smooth_path(), {})
	if smooth_reader and now - smooth.get("at", 0) > KNOWN_READ_S:
		got = smooth_reader(smooth)
		if got is not None:
			smooth = dict(got, at=now)
			try:
				save(smooth_path(), smooth)
			except OSError:
				pass
	on_main = landed_stages()
	out = {b: s for b, s in states.items() if s.get("train") in OUT and b not in queued}
	asked = signed_requests(now)
	carried = tips_on_main({**{b: {} for b, _, _ in asked}, **out})  # (Stage 1457; and those signed alone, Stage 1614)
	alarms = (of_main or []) + out_alarms(
		{b: s for b, s in out.items() if b not in carried}, queued, now, claims, on_main) + held_alarms(states, queued, now, claims) + smooth_alarms(smooth, claims) + unqueued_alarms(
		[x for x in asked if x[0] not in carried], states, queued, now, claims, on_main)
	import pace_daily  # (Stage 678) a long experiment dearer than its record, found by the daily hold
	alarms += pace_daily.alarm(pace_daily.state(), lambda n: owner_said(n, claims))
	import errors  # (Stage 1044) queued branches that hold each other
	try:
		alarms += errors.cycle_alarms(errors.hold_cycles(load(os.path.join(d, "queue.json"), [])), lambda b: owner_said(int(re.sub(r"\D", "", b) or 0), claims))
	except Exception as e:  # (the other alarms are said all the same; the errors' ledger says a source it cannot read)
		print(f"alarms: the queue's holds not read ({type(e).__name__}: {e})", file=sys.stderr)
	return alarms, claims


def pending_run(workflow, sha):
	"""When the newest run of WORKFLOW that runs (or waits to run) on a main newer than SHA was made (seconds since the
	epoch), else None: one question of GitHub's (the shared reader)."""
	if not workflow or not sha:
		return None
	import ci
	try:
		runs = json.loads(ci.gh("api", f"repos/{ci.repo()}/actions/workflows/{workflow}/runs?branch=main&per_page=10"))
	except (ci.Offline, OSError, ValueError):
		return None
	made = []
	for r in runs.get("workflow_runs", []):
		h = r.get("head_sha", "")
		if r.get("status") != "completed" and h and h != sha and subprocess.run(
				["git", "-C", ROOT, "merge-base", "--is-ancestor", sha, h], capture_output=True).returncode == 0:
			try:
				made.append(calendar.timegm(time.strptime(r.get("created_at", ""), "%Y-%m-%dT%H:%M:%SZ")))
			except ValueError:
				made.append(time.time())
	return max(made) if made else None


def check(now=None, force=False, known_reader=None, ask=None, status=None, say=None, pending=None, smooth_reader=None, fixed=None,
          requests=None):
	"""At most once in CHECK_EVERY_S on the machine (FORCE: now): the alarms that hold kept (alarms.json), those due put
	to the Inbox. The alarms that hold."""
	now = time.time() if now is None else now
	if ask is None and not SCRATCH and not live_tools():  # (Stage 1018) a branch's own tools: its scratch inbox alone
		scratch_inbox()
	path = state_path()
	with open(path + ".lock", "a") as lock:
		try:
			fcntl.flock(lock, fcntl.LOCK_EX | (0 if force else fcntl.LOCK_NB))
		except OSError:
			return None  # another make checks now
		held = load(path, {})
		if not force and now - held.get("_checked", 0) < CHECK_EVERY_S:
			return None
		alarms, claims = gather(now, known_reader, pending, smooth_reader)
		alarms_by = {k: (o, w, q) for k, o, w, q in alarms}
		# (Stage 678) one that stops holding for a while (a newer run under way) keeps its answer a day: request 134 asked
		# again what 131 had answered 22 minutes before
		quiet = {k: v for k, v in {**held.get("_quiet", {}), **{k: v for k, v in held.items() if not k.startswith("_")}}.items()
		         if now - v.get("raised", 0) < ALARM_AGAIN_H * 3600}
		kept = {k: held.get(k) or quiet[k] for k in alarms_by if k in held or k in quiet}
		asked = load(asked_path(), {})
		for k, (o, w, q) in alarms_by.items():  # (Stage 728) asked before, whatever alarms.json says now
			before = asked_before(k, w, now, asked, requests)
			if before and (k not in kept or before["raised"] > kept[k].get("raised", 0)):
				kept[k] = before
		runs = {f"known:{i.get('workflow')}:{str(i.get('since', ''))[:12]}": i.get("run_sha")
		        for i in (load(known_path(), {}).get("known") or {}).values()}
		for key, owners, what, question in due(alarms, kept, now, status or inbox_status,
		                                       fixed or (lambda k, h: answered_stage_failed(h, runs.get(k)))):
			try:
				n = (ask or (lambda w, q, o: inbox_ask(w, q, o, claims)))(what, question, owners)
			except (OSError, ValueError) as e:
				(say or print)(f"alarms: not put to the Inbox ({e})")
				continue
			kept[key] = {"raised": now, "id": n}
			asked[key] = {"raised": now, "id": n, "what": what[:300]}
			try:
				save(asked_path(), {k: v for k, v in asked.items() if now - v.get("raised", 0) < 7 * 86400})
			except OSError:
				pass
			(say or (lambda t: print(t, file=sys.stderr)))(f"!! alarm: put to the Inbox (request {n}): {what[:200]}")
		for key in kept:
			kept[key].update(owners=alarms_by[key][0], what=alarms_by[key][1])
		kept["_quiet"] = {k: {"raised": v["raised"], "id": v.get("id")} for k, v in quiet.items() if k not in kept}
		kept["_checked"] = now
		save(path, kept)
		return {k: v for k, v in kept.items() if not k.startswith("_")}


def banner(branch, now=None, say=None):
	"""At every make in BRANCH's worktree: each alarm it owns."""
	for key, a in sorted(load(state_path(), {}).items()):
		if key.startswith("_") or branch not in a.get("owners", []):
			continue
		(say or (lambda t: print(t, file=sys.stderr)))(
			f"!! alarm (yours; the Inbox has it as request {a.get('id')}): {a.get('what', '')[7:300]}")
	return 0


def self_test_1018():
	"""(Stage 1018) Only main's tools, or a branch landing, write to the live inbox."""
	saved = os.environ.pop("LAND_LANDING", None)
	try:
		assert live_tools(lambda f: "a", lambda f: "a")
		assert not live_tools(lambda f: "a" if f.endswith("inbox.py") else "b", lambda f: "a"), "a branch's alarms.py"
		assert not live_tools(lambda f: "a", lambda f: ""), "no main to compare with"
		os.environ["LAND_LANDING"] = "1"
		assert live_tools(lambda f: "b", lambda f: "a"), "a branch landing"
	finally:
		os.environ.pop("LAND_LANDING", None)
		if saved is not None:
			os.environ["LAND_LANDING"] = saved


def self_test_1289():
	"""(Stage 1289) An older main's known failures are not written over a newer one's; the same one's and a newer one's are."""
	import tempfile
	global land_dir
	saved, order = land_dir, ["a", "b", "c"]
	older = lambda tip, than: tip in order and than in order and order.index(tip) < order.index(than)
	with tempfile.TemporaryDirectory() as d:
		land_dir = lambda: d
		try:
			kept = lambda known, tip: note_known(known, tip, older=older) or load(known_path(), {})["known"]
			assert kept({"x": {}}, "b") == {"x": {}} and kept({}, "b") == {}, "the same main read again"
			assert kept({"x": {}}, "a") == {}, "an older main"
			# (Stage 1360) 2026-12-25 09:31: main passed chem_tool_play_puzzle, and gates of 06:30 that failed on it were judged red
			save(known_path(), {})
			note_known({"p": {"tree": "core"}, "old": {"expired": True}}, "b", now=1000.0, older=older)
			note_known({}, "c", now=2000.0, older=older, until=1500.0)
			got = load(known_path(), {})
			assert set(got["mended"]) == {"p"} == set(mended_then(got, 1400.0)) and mended_then(got, 1600.0) == {} == mended_then(got, None), got
			note_known({}, "c", now=2000.0 + 3600, older=older, until=5000.0)
			assert load(known_path(), {})["mended"]["p"]["until"] == 1500.0, "kept as it was"
			note_known({"p": {}}, "c", now=6000.0, older=older)
			assert load(known_path(), {})["mended"] == {}, "failed again: main's known"
			# (Stage 1596) 2026-12-26, lay.10: mended in the ordinary run, failing still under the sanitizer
			save(known_path(), {})
			note_known({"p": {"tree": "asan", "trees": ["asan", "core"]}}, "b", now=1000.0, older=older)
			note_known({"p": {"tree": "asan", "trees": ["asan"]}}, "c", now=2000.0, older=older, until=1500.0)
			got = load(known_path(), {})
			assert mended_then(got, 1400.0)["p"]["trees"] == ["core"] and mended_then(got, 1600.0) == {}, got
			note_known({}, "c", now=3000.0, older=older, until=2500.0)
			got = load(known_path(), {})
			assert mended_then(got, 1400.0)["p"]["trees"] == ["asan", "core"] and mended_then(got, 1600.0)["p"]["trees"] == ["asan"], got
			note_known({"p": {"tree": "core", "trees": ["core"]}}, "c", now=4000.0, older=older)
			assert mended_then(load(known_path(), {}), 1400.0)["p"]["trees"] == ["asan"], "failed again in one: that one is main's known"
			note_known({}, "c", now=6000.0, older=older)
			note_known({}, "c", now=6000.0 + 25 * 3600, older=older)
			assert load(known_path(), {})["mended"] == {}, "a day at most"
			save(known_path(), {"at": 1, "tip": "b", "known": {}})
			assert kept({"y": {}}, "c") == {"y": {}} and kept({}, None) == {} and kept({"z": {}}, "a") == {"z": {}}, "no tip said: written"
		finally:
			land_dir = saved
	assert not older_main("a", "a") and not older_main(None, "a") and not older_main("a", None)


def self_test():
	self_test_1018()
	self_test_1289()
	import tempfile
	global land_dir
	saved = land_dir
	t0 = 2_000_000_000.0
	iso = lambda t: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(t))
	claims = [{"n": 616, "who": "Torch", "cwd": "/w/stage-616"}, {"n": 605, "who": "Dense", "cwd": "/w/stage-605"}]
	known = {"lab_tests.rest.8": {"workflow": "main.yml", "tree": "core", "run": 9, "since": "a" * 40,
	                              "since_at": iso(t0 - 4 * 3600), "passed": "b" * 40, "stages": ["616"]},
	         "lab_tests.rest.9": {"workflow": "main.yml", "tree": "core", "run": 9, "since": "a" * 40,
	                              "since_at": iso(t0 - 4 * 3600), "passed": "b" * 40, "stages": ["616"]},
	         "x.young": {"workflow": "verify-main.yml", "tree": "asan", "run": 8, "since": "c" * 40,
	                     "since_at": iso(t0 - 3600), "passed": "", "stages": ["1", "2"]},
	         "y.two": {"workflow": "verify-main.yml", "tree": "asan", "run": 8, "since": "d" * 40,
	                   "since_at": iso(t0 - 5 * 3600), "passed": "e" * 40, "stages": ["601", "602"]},
	         "z.none": {"workflow": "verify-main.yml", "tree": "asan", "run": 8, "since": "f" * 40,
	                    "since_at": iso(t0 - 5 * 3600), "passed": "f" * 40, "stages": []}}
	got = known_alarms(known, t0, claims, lambda sha: 7)
	# (Stage 788) of the stages landed between, those that changed what the entry reaches; none said to reach it: all
	reach = {"y.two": {"sources": ["native/game/src/a.cpp"], "data": ["data/benches/b.json"], "test_file": "native/tests/t.cpp"}}
	changed = lambda files: (lambda stages: files)
	by = lambda files, names=("y.two",), stages=(1, 2, 3): reached_by(names, list(stages), reach, changed(files))
	assert by({1: {"native/game/src/a.cpp"}, 2: {"docs/x.md", "native/game/src/b.cpp"}, 3: {"tools/x.py"}}) == ([1], [2, 3])
	assert by({1: {"native/game/include/lab/c.hpp"}, 2: {"data/sources.json"}, 3: {"data/benches/z.json"}}) == ([1, 2], [3])
	assert by({1: {"docs/x.md"}, 2: {"docs/y.md"}, 3: {"native/tests/t.cpp"}}) == ([3], [1, 2])
	assert by({1: {"docs/x.md"}, 3: {"docs/y.md"}}) == ([2], [1, 3])       # (2's files not known: it may be)
	assert by({1: set(), 2: set(), 3: set()}) == ([1, 2, 3], [])           # (none reaches it: the map is wrong, all)
	assert by({1: {"docs/x.md"}}, names=("y.two", "not.mapped")) == ([1, 2, 3], [])
	told = next(a for a in known_alarms(known, t0, claims, reached=lambda n, s: (s[:1], s[1:]) if len(s) > 1 else (s, []))
	            if "y.two" in a[2])
	assert told[1] == ["stage-601"] and "one of" not in told[2] and "1 more landed between" in told[2] and "602" in told[2], told
	# (Stage 728) a remote check's failure is no alarm (request 234: a branch's run, main's own verification passing it)
	assert known_alarms({"carry_record": dict(known["z.none"], workflow="remote.yml")}, t0, claims) == []
	keys = [k for k, _, _, _ in got]
	assert len(got) == 3 and not any("x.young" in w for _, _, w, _ in got), got        # young: not yet
	rest = next(a for a in got if "rest.8" in a[2])
	assert rest[1] == ["stage-616"] and "rest.9" in rest[2] and "Torch" in rest[2] and "7 lands" in rest[2], rest
	two = next(a for a in got if "y.two" in a[2])
	assert two[1] == ["stage-601", "stage-602"] and "one of" in two[2] and "bisect" in two[2], two
	assert next(a for a in got if "z.none" in a[2])[1] == [] and "Watch" in next(a for a in got if "z.none" in a[2])[2]
	# a newer run of the workflow under way: waited for while it is younger than PENDING_MOST_H
	waits = known_alarms(known, t0, claims, pending=lambda wf, sha: t0 - 3600 if wf == "main.yml" else None)
	assert not any("rest.8" in w for _, _, w, _ in waits) and len(waits) == 2, waits
	late = known_alarms(known, t0, claims, pending=lambda wf, sha: t0 - PENDING_MOST_H * 3600 - 1)
	assert len(late) == 3, late  # a newer run stuck past PENDING_MOST_H: no answer, the alarms raised
	# (alarm 56) a failure 12 h old, its newer run made 4.7 h ago: held (before, the hold ended 9 h after the failure)
	old = {"lab_tests.threaded.13": dict(known["lab_tests.rest.8"], since_at=time.strftime(
		"%Y-%m-%dT%H:%M:%SZ", time.gmtime(t0 - 12 * 3600)))}
	assert known_alarms(old, t0, claims, pending=lambda wf, sha: t0 - 4.7 * 3600) == []
	assert len(known_alarms(old, t0, claims, pending=lambda wf, sha: None)) == 1
	states = {"stage-605": {"train": "failed", "train_at": t0 - 4 * 3600, "train_hint": "its own gate failed"},
	          "stage-610": {"train": "failed", "train_at": t0 - 4 * 3600},                 # queued again
	          "stage-611": {"train": "failed", "train_at": t0 - 3600},                     # out an hour: not yet
	          "stage-612": {"train": "landed", "train_at": t0 - 9 * 3600},
	          "stage-613": {"train": "conflict", "train_at": t0 - 5 * 86400}}              # let go after three days
	out = out_alarms(states, {"stage-610"}, t0, claims)
	assert [o[1] for o in out] == [["stage-605"]] and "Dense" in out[0][2] and "4.0 h" in out[0][2], out
	# (Stage 1261) its stage landed since, on another branch: not told; landed before it was left out, or another stage: told
	assert out_alarms(states, {"stage-610"}, t0, claims, {605: t0 - 3600}) == []
	assert [out_alarms(states, {"stage-610"}, t0, claims, l) for l in ({605: t0 - 5 * 3600}, {606: t0 - 3600}, {})] == [out] * 3
	# (Stage 1457) landed within another's merge: its tip is on main, whatever the merge is called; one with a newer commit, or
	# never merged, is not; its branch deleted on origin, by the tip the train had
	with tempfile.TemporaryDirectory() as r:
		def g(*args):
			got = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=r, capture_output=True, text=True)
			assert got.returncode == 0, (args, got.stderr)
			return got.stdout.strip()
		g("init", "-q")
		tip = {}
		for name in ("base", "carried", "main", "signed", "newer", "last"):  # ("signed" and "last" change no file)
			if name == "newer":
				with open(os.path.join(r, "f"), "w") as f:
					f.write("work")
				g("add", "f")
			g("commit", "-q", "--allow-empty", "-m", name)
			tip[name] = g("rev-parse", "HEAD")
		merged = g("commit-tree", tip["carried"] + "^{tree}", "-p", tip["carried"], "-p", tip["main"], "-m", "main merged")
		g("update-ref", "refs/remotes/origin/main", tip["main"])
		g("update-ref", "refs/remotes/origin/stage-721", tip["carried"])
		g("update-ref", "refs/remotes/origin/stage-722", tip["newer"])
		s = lambda name: {"train": "stopped", "train_at": t0 - 4 * 3600, "train_tip": tip[name]}
		here = {"stage-721": s("carried"), "stage-722": s("carried"), "stage-723": s("carried"), "stage-724": s("newer"),
		        "stage-725": {"train": "stopped"}}
		assert tips_on_main(here, r) == {"stage-721", "stage-723"}, tips_on_main(here, r)
		# (Stage 1614) past main by a sign-off or a merge of main alone: landed (1574, 1173); work under an empty commit: not
		for b, at in (("726", tip["signed"]), ("727", merged), ("728", tip["last"])):
			g("update-ref", f"refs/remotes/origin/stage-{b}", at)
		got = tips_on_main({f"stage-{n}": {} for n in (726, 727, 728, 729)}, r)
		assert got == {"stage-726", "stage-727"}, got
	# (Stage 1264) a branch renamed: silent while the new one is queued or has landed since, told where it is neither
	ren = {"stage-recfix": {"train": "stopped", "train_at": t0 - 4 * 3600,
	                        "train_hint": "taken out of the queue by Screen: renamed stage-1191; queued again by its land"}}
	assert out_alarms(ren, {"stage-1191"}, t0, claims) == out_alarms(ren, set(), t0, claims, {1191: t0 - 3600}) == []
	assert [len(out_alarms(ren, q, t0, claims, l)) for q, l in ((set(), {}), ({"stage-119"}, {}), (set(), {1191: t0 - 5 * 3600}))] == [1] * 3
	# (Stage 1003) held behind a base not queued, past ALARM_HELD_H: told, the base's owner first; waiting for one
	# queued, or held under the hour, or not queued itself: not
	held = {"stage-701": {"train": "queued", "train_held": "made on Stage 616, 692, Stage 616 not queued: make land on it",
	                      "train_held_at": t0 - 5 * 3600},
	        "stage-702": {"train": "queued", "train_held": "made on Stage 692, not landed: waits for it", "train_held_at": t0 - 5 * 3600},
	        "stage-703": {"train": "queued", "train_held": "made on Stage 616, Stage 616 not queued: make land on it",
	                      "train_held_at": t0 - 600},
	        "stage-704": {"train": "failed", "train_held": "made on Stage 616, Stage 616 not queued", "train_held_at": t0 - 5 * 3600}}
	got = held_alarms(held, {"stage-701", "stage-702", "stage-703"}, t0, claims)
	assert [g[1] for g in got] == [["stage-616", "stage-701"]] and "Stage 616 (Torch" in got[0][2] and "5.0 h" in got[0][2], got
	# (Stage 1018) signed and not queued past ALARM_UNQUEUED_H: told to its owner; queued, landed since, or under it: not
	signed = [("stage-801", 801, t0 - 3600), ("stage-802", 802, t0 - 3600), ("stage-803", 803, t0 - 3600),
	          ("stage-804", 804, t0 - 600), ("stage-805", 805, t0 - 5 * 86400)]
	got = unqueued_alarms(signed + [("stage-806", 806, t0 - 3600)], {"stage-803": {"train": "landed", "train_at": t0 - 60}},
	                      {"stage-802"}, t0, claims, landed={806})
	assert [g[1] for g in got] == [["stage-801"]] and "1.0 h" in got[0][2] and got[0][0].startswith("unqueued:"), got
	# raised once; not again while open; again after the Inbox answered it, once ALARM_AGAIN_H passed
	with tempfile.TemporaryDirectory() as d:
		land_dir = lambda: d
		try:
			save(known_path(), {"at": t0, "known": known})
			save(os.path.join(d, "stage-605.json"), states["stage-605"])
			save(os.path.join(d, "queue.json"), [])
			asked, statuses, said = [], {}, []
			ask = lambda w, q, o: (asked.append((w, o)), len(asked))[1]
			st = lambda n: statuses.get(n, "open")
			import land as L
			import pace_daily
			real_cache, real_pace = L.cache_dir, pace_daily.folder
			L.cache_dir = pace_daily.folder = lambda: d  # (Stage 908: this Mac's own pace alarm failed the test, and every tooling train)
			try:
				nope = lambda wf, sha: False
				held = check(t0, ask=ask, status=st, say=said.append, pending=nope)
				assert len(asked) == 4 and len(held) == 4, asked                         # three known, one out
				assert check(t0 + 60, ask=ask, status=st, say=said.append, pending=nope) is None        # once in CHECK_EVERY_S
				check(t0 + CHECK_EVERY_S, ask=ask, status=st, say=said.append, pending=nope)
				assert len(asked) == 4                                                    # open: not again
				statuses.update({n: "answered" for n in range(1, 5)})
				check(t0 + 2 * CHECK_EVERY_S, ask=ask, status=st, say=said.append, pending=nope)
				assert len(asked) == 4                                                    # answered, but lately
				check(t0 + ALARM_AGAIN_H * 3600, ask=ask, status=st, say=said.append, pending=nope)
				assert len(asked) == 9, (len(asked), said)  # the four again after a day, and x.young now past 3 h
				# the owner's banner; an alarm that no longer holds is dropped
				lines = []
				banner("stage-616", say=lines.append)
				assert len(lines) == 1 and "rest.8" in lines[0] and "yours" in lines[0], lines
				save(os.path.join(d, "stage-605.json"), {"train": "queued", "train_at": t0})
				check(t0 + ALARM_AGAIN_H * 3600 + CHECK_EVERY_S, ask=ask, status=st, say=said.append, pending=nope)
				lines.clear()
				banner("stage-605", say=lines.append)
				assert lines == [], lines
				# (Stage 678) gone and back within a day: answered already, not asked again; asked once its fix has landed
				n = len(asked)
				save(os.path.join(d, "stage-605.json"), dict(states["stage-605"]))
				at = t0 + ALARM_AGAIN_H * 3600 + 2 * CHECK_EVERY_S
				statuses.update({k: "answered" for k in range(1, n + 1)})
				check(at, ask=ask, status=st, say=said.append, pending=nope, fixed=lambda k, h: False)
				assert len(asked) == n, asked[n:]
				check(at + CHECK_EVERY_S, ask=ask, status=st, say=said.append, pending=nope, fixed=lambda k, h: k.startswith("out:"))
				assert len(asked) == n + 1 and "605" in asked[-1][0], asked[n:]
				why, h = (lambda i: "Wall fixes it forward as Stage 683; Stage 591 broke it"), {"id": 1, "raised": 100}
				assert answered_stage_failed(h, "x", why, lambda s: [(150, "Merge Stage 683: y"), (90, "Merge Stage 591: z")])
				assert not answered_stage_failed(h, "x", why, lambda s: [(150, "Merge Stage 684: y"), (90, "Merge Stage 591: z")])
				# the known failures read afresh only when the conductor's are over KNOWN_READ_S old
				reads = []
				later = t0 + ALARM_AGAIN_H * 3600 + 4 * CHECK_EVERY_S
				check(later, ask=ask, status=st, say=said.append, known_reader=lambda: reads.append(1) or {}, pending=nope)
				assert reads == [1]
				# (Stage 1630) a list read half an hour ago, its entry's newer run ended since: read again before it is told, once
				kept_list = load(known_path(), None)
				entry = {"lab_tests.late.1": {"workflow": "verify-main.yml", "tree": "asan", "since": "e" * 40, "run_sha": "e" * 40, "run": 5,
				                              "passed": "", "stages": [], "since_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(later - 9 * 3600))}}
				save(known_path(), {"at": later - 1800, "known": entry})
				late = lambda reader: [a for a in gather(later, known_reader=reader, pending=nope)[0] if "late.1" in a[2]]
				assert late(lambda: reads.append(2) or {}) == [] and reads == [1, 2], "told from the list read before"
				assert len(late(lambda: entry)) == 1 and len(late(lambda: None)) == 1 and len(late(None)) == 1  # (it still fails; GitHub silent)
				was = load(state_path(), {})
				save(state_path(), {**was, late(None)[0][0]: {"raised": later, "id": 1}})
				assert len(late(lambda: reads.append(3) or {})) == 1 and reads == [1, 2], "told already: read once in KNOWN_READ_S"
				save(state_path(), was)
				save(known_path(), kept_list) if kept_list is not None else os.remove(known_path())
				# (Stage 728) a worktree on older tools rewrote alarms.json without them: the asked file keeps them quiet
				n = len(asked)
				save(state_path(), {})
				check(later + CHECK_EVERY_S, ask=ask, status=st, say=said.append, pending=nope, requests=[])
				assert len(asked) == n, asked[n:]
				# and one asked by such tools alone (in no asked file) is found by its words, its hours grown since
				os.remove(asked_path())
				save(state_path(), {})
				reqs = [{"id": i + 1, "at": later, "summary": w.replace(" h, since", "1 h, since")} for i, (w, _) in enumerate(asked)]
				check(later + 2 * CHECK_EVERY_S, ask=ask, status=st, say=said.append, pending=nope, requests=reqs)
				assert len(asked) == n, asked[n:]
				check(later + 2 * CHECK_EVERY_S + ALARM_AGAIN_H * 3600, ask=ask, status=st, say=said.append, pending=nope, requests=reqs)
				assert len(asked) > n                                                     # a day on: asked again
			finally:
				L.cache_dir, pace_daily.folder = real_cache, real_pace
		finally:
			land_dir = saved
	# (Stage 657) a red walk's rows by their owners, while main's newest walk is red
	blame = {"run": 7, "bad": "b" * 40, "rows": [
		{"id": "ammine", "kind": "worse", "said": "step 9 (Crystals), beaker: by 157.7", "first": "f" * 40, "stage": 616},
		{"id": "fizz", "kind": "new", "said": "step 2, jar: by 34.8", "first": "f" * 40, "stage": 616},
		{"id": "quota", "kind": "new", "said": "step 16, dish", "first": "c" * 40, "stage": None, "subject": "The train: x"},
		{"id": "extraction", "kind": "new", "said": "step 38, pipette", "first": None, "stage": None}]}
	got = smooth_alarms({"blame": blame, "walk": [7, "failure"]}, claims)
	assert [a[1] for a in got] == [[], ["stage-616"], []], got
	mine = got[1]
	assert "2 rows" in mine[2] and "Torch" in mine[2] and "ammine worse" in mine[2] and "fizz new" in mine[2], mine
	assert "a train's own commit" in got[0][2] and "not placed" in got[2][2], got
	assert smooth_alarms({"blame": blame, "walk": [8, "success"]}, claims) == []  # (main's newest walk passed)
	assert smooth_alarms({"walk": [7, "failure"]}, claims) == []
	stood = [dict(r, standing=True) for r in blame["rows"][:3]] + [dict(blame["rows"][3], standing=False, why="too many to search")]
	left = smooth_alarms({"blame": dict(blame, rows=stood), "walk": [7, "failure"]}, claims)  # (Stage 1268: the new row alone)
	assert len(left) == 1 and "1 rows" in left[0][2] and "not placed (too many to search)" in left[0][2], left
	assert smooth_alarms({"blame": blame, "walk": [8, "failure"]}, claims) == []  # (Stage 1268: an older walk's rows)
	assert smooth_alarms({"blame": dict(blame, run="7"), "walk": [7, "failure"]}, claims) == got  # (blame.json has it as text)
	with tempfile.TemporaryDirectory() as d:
		land_dir = lambda: d
		try:
			calls = []
			reader = lambda cached: (calls.append(dict(cached)), {"blame": blame, "walk": [7, "failure"], "run": 3})[1]
			alarms, _ = gather(t0, smooth_reader=reader)
			assert len(calls) == 1 and sum(1 for k, _, _, _ in alarms if k.startswith("smooth:")) == 3, alarms
			alarms, _ = gather(t0 + 60, smooth_reader=reader)  # (read once in KNOWN_READ_S: the kept state serves)
			assert len(calls) == 1 and sum(1 for k, _, _, _ in alarms if k.startswith("smooth:")) == 3
			gather(t0 + KNOWN_READ_S + 1, smooth_reader=reader)
			assert len(calls) == 2 and calls[1].get("run") == 3, calls  # (the kept state given: its blame reused)
		finally:
			land_dir = saved
	print("alarms: self-test ok")
	return 0


def main(argv):
	if argv[:1] == ["--self-test"]:
		return self_test()
	if argv[:1] == ["check"]:
		got = check(force="--force" in argv, smooth_reader=read_smooth)
		for k, a in sorted((got or {}).items()):
			print(f"{k}: request {a.get('id')}: {a.get('what')}")
		return 0
	if argv[:1] == ["list"]:
		for k, a in sorted(load(state_path(), {}).items()):
			if not k.startswith("_"):
				print(f"{k}: request {a.get('id')} ({inbox_status(a.get('id'))}), owners {a.get('owners')}: {a.get('what')}")
		return 0
	print(__doc__)
	return 2


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
