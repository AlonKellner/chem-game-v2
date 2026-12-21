#!/usr/bin/env python3
"""(Stage 132) An experiment's pace held to its record (GAME_SPEC §3, Speed across the board; docs/TDD_132_SPEED.md).

    python3 tools/check_pace.py TOOL EXPERIMENT        a ctest entry each: `TOOL pace EXPERIMENT`, held to data/pace.json
    python3 tools/check_pace.py --record SURVEY...     data/pace.json from tools/pace_survey.py's JSON (a behaviour change)
    python3 tools/check_pace.py --update SURVEY...     (Stage 359) the same for the surveyed experiments alone, the
                                                       others kept (a merge's: tools/land.py records_remade)
    python3 tools/check_pace.py --self-test            the rule fires on a slower run
    python3 tools/check_pace.py TOOL EXPERIMENT --part K   (Stage 299) its play's part K, held to the record's part
    python3 tools/check_pace.py TOOL EXPERIMENT [--part K] --from FILE   (Stage 399) the run's JSON taken from FILE (chem_tool
                                                       verify --pace-out: the golden record's play, played once for
                                                       both); a CPU short alone is run once more by `TOOL pace`
    python3 tools/check_pace.py --record-parts RUN...      (Stage 299) the parts' steps into the record, from their
                                                       own runs (`chem_tool pace EXPERIMENT --part K`'s JSON)
    python3 tools/check_pace.py --make-parts TOOL [ID...]  (Stage 299, `make pace-parts`) each parted experiment's
                                                       parts run side by side, then --record-parts (after
                                                       `make verify-record` made its points again)

What is held: the steps the guide takes in the experiment's samples, the run's own and the same on every machine (all
of them, and the most in one sample: ten of the lab's seconds at the 10x step's cap), no more than a tenth over the
record; and, loosely, what the CPU makes of them (the machine is shared with other gates): the worst sample's lab
seconds a CPU second no less than half the record's, or half of 27.8 (10x) where the record is past it. (Stage 157)
The same at 100x's step's cap where the record has it ("x100"), its CPU to half of 277.8 at most. The tutorial
completes. Run from the repository's root.

(Stage 163) Under a gate's load: a run short in its CPU alone (its steps within their margin, the tutorial complete)
is run once more, and fails only if that one is short too. And the record's CPU is the slowest of the surveys given
to --record (several surveys of one build: a quiet machine's figures alone stand above a loaded gate's); their steps
must be the same in every one, or nothing is recorded (the steps are the run's own: a difference is a determinism
bug).

(Stage 191) CHEM_PACE_CPU=off (a CI runner's: another machine than the record's, its CPU not the M3 Pro's): the steps
held as ever, the CPU's misses printed as notes and failing nothing. A CHEM_ variable: in the result cache's key.

(Stage 668) CPU_KNOWN: the experiments whose CPU floor is known to be missed on main, each with the stage that did it
and the session that owes the fix (the inbox, request 123). Their CPU's miss is said on a line of its own, `!! pace:
...`, that the gate prints again at its end, and fails nothing; their steps and every other experiment's floor are held
as ever. The fix takes its rows out.

(Stage 299) An experiment whose golden record is played in parts (bench/verify/parts.json: the strict play from its
record's points, which this play is too, digest for digest) is held part by part: each part's steps to the record's
own (its "parts", recorded from the parts' own runs: a part begun in a step's wait samples from where it begins), its
CPU to the whole's floor (each part's worst sample is no worse than the whole's). A part played from other points
than its record's (the golden record made again) fails until its parts are recorded again; --record drops them.
"""
import json
import os
import subprocess
import sys

PACE = 'data/pace.json'
TEN_X = 27.8  # lab seconds a CPU second: ten of the lab's in a host's 0.36 s of steps
HUNDRED_X = 277.8  # (Stage 157) and a hundred of them
CPU_KNOWN = {  # (Stage 668) a CPU floor missed on main: who made it so, and who owes the fix
	'carbonate': 'since Stage 591; Wall owes the fix',
	'hydrate': 'since Stage 591; Wall owes the fix',
	'solution_heat': 'since Stage 591; Wall owes the fix',
}


def held(run, record, rules, top, label):
	"""What of one cap's figures in RUN fall short of RECORD's: the steps over its margin, the CPU under its share; each
	a (kind, what) pair, the kind 'steps' or 'cpu'."""
	out = []
	more = rules['steps_over']
	for key in ('all_steps', 'most_steps'):
		if run[key] > record[key] * (1.0 + more):
			out.append(('steps', f"{label}{key} {run[key]}, the record's {record[key]} and a {more:.0%} margin"))
	floor = rules['cpu_share'] * min(record['worst'], top)
	if run['worst'] < floor:
		out.append(('cpu', f"{label}the worst sample {run['worst']:.1f} lab s a CPU second ({run.get('at')}), under "
			f"{floor:.1f} (a share {rules['cpu_share']} of the record's {record['worst']:.1f}, or of {top})"))
	return out


def misses(run, record, rules):
	"""What of RUN (chem_tool pace's JSON) falls short of RECORD (its data/pace.json row), by RULES, as (kind, what)
	pairs; [] when none."""
	if run.get('ended') != 'complete':
		return [('ended', f"the tutorial did not complete: {run.get('ended')}")]
	if record.get('points') and run.get('points') != record['points']:  # (Stage 299)
		return [('ended', f"played from other points than its record's ({run.get('points')}, recorded from "
			f"{record['points']}): the golden record was made again; make pace-parts")]
	out = held(run, record, rules, TEN_X, '')
	if 'x100' in record:  # (Stage 157) the same points at 100x's cap, held alike (the CPU to half of 277.8 at most)
		if 'x100' not in run:
			out.append(('ended', "at 100x's cap: no samples"))
		else:
			out += held(run['x100'], record['x100'], rules, HUNDRED_X, "at 100x's cap: ")
	return out


def cpu_alone(found):
	"""(Stage 163) Whether FOUND's misses are the CPU's alone: what a loaded machine can make, and worth a second run."""
	return bool(found) and all(kind == 'cpu' for kind, _ in found)


def cpu_noted(found, mode):
	"""(Stage 191) FOUND with the CPU's misses taken out and printed as notes where MODE is 'off'."""
	if mode != 'off':
		return found
	for kind, m in found:
		if kind == 'cpu':
			print(f'  (a note, CHEM_PACE_CPU=off: {m})')
	return [(kind, m) for kind, m in found if kind != 'cpu']


def cpu_known(found, experiment, known=None):
	"""(Stage 668) FOUND without the CPU's misses where EXPERIMENT's floor is known to be missed (CPU_KNOWN), each said on a
	line the gate prints again."""
	why = (CPU_KNOWN if known is None else known).get(experiment)
	if why is None:
		return found
	for kind, m in found:
		if kind == 'cpu':
			print(f'!! pace: {experiment}: known, {why}: {m}')
	return [(kind, m) for kind, m in found if kind != 'cpu']


def judged(runs, record, rules):
	"""(Stage 163) The misses that fail an entry, from RUNS (a callable giving chem_tool pace's JSON, or None when it
	gave none): the first run's; where they are the CPU's alone, the second run's, its own misses or none."""
	first = runs()
	if first is None:
		return None, [('ended', 'no result')]
	found = misses(first, record, rules)
	if not cpu_alone(found):
		return first, found
	for _, m in found:
		print(f'  (the CPU alone, run once more: {m})')
	second = runs()
	if second is None:
		return first, [('ended', 'no result from the second run')]
	return second, misses(second, record, rules)


def part_record(record, k):
	"""(Stage 299) The record a part is held to: its own steps (the record's "parts"), the whole's CPU floor."""
	parts = record.get('parts') or []
	if k < 0 or k >= len(parts):
		return None
	out = {**{key: parts[k][key] for key in STEPS}, 'worst': record['worst'], 'points': parts[k].get('points')}
	if 'x100' in record and 'x100' in parts[k]:
		out['x100'] = {**{key: parts[k]['x100'][key] for key in STEPS}, 'worst': record['x100']['worst']}
	return out


def check(tool, experiment, part=None, given=None):
	pace = json.load(open(PACE))
	if experiment not in pace['experiments']:
		print(f'check_pace: no record of "{experiment}" in {PACE}')
		return 1
	held_to = pace['experiments'][experiment]
	if part is not None:
		held_to = part_record(held_to, part)
		if held_to is None:
			print(f'check_pace: {experiment}: no part {part} in its record ({PACE}: make pace-parts)')
			return 1

	first = [given] if given is not None else []

	def runs():
		if first:  # (Stage 399) the verify run's own samples, taken as it played
			path = first.pop()
			try:
				return json.load(open(path))
			except (OSError, ValueError) as e:
				print(f'check_pace: {experiment}: no result in {path} ({e})')
				return None
		done = subprocess.run([tool, 'pace', experiment] + ([] if part is None else ['--part', str(part)]),
			capture_output=True, text=True)
		lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
		if not lines:
			print(f'check_pace: {experiment}: no result\n{done.stdout[-2000:]}\n{done.stderr[-2000:]}')
			return None
		return json.loads(lines[-1])

	run, found = judged(runs, held_to, pace['rules'])
	found = cpu_known(cpu_noted(found, os.environ.get('CHEM_PACE_CPU', 'on')), experiment)
	if run is not None:
		print(f"{experiment}{'' if part is None else f' part {part}'}: {run.get('all_steps')} steps in {run.get('samples')} samples (the most "
			f"{run.get('most_steps')}), the worst {run.get('worst', 0):.1f} lab s a CPU second "
			f"({run.get('worst_speed', 0):.1f}x) at {run.get('at')}")
	for _, m in found:
		print(f'  !! {m}')
	return 1 if found else 0


STEPS = ('all_steps', 'most_steps', 'samples')


def recorded(surveys):
	"""(Stage 163) data/pace.json's experiments from SURVEYS (lists of tools/pace_survey.py's rows, one build's): each
	experiment's steps, the same in every survey, and its CPU the slowest of them. An experiment incomplete in any
	survey is left out; steps that differ between surveys are refused (the second of the pair returned)."""
	out, refused = {}, []
	ids = sorted({r['id'] for rows in surveys for r in rows})
	for i in ids:
		rows = [next((r for r in s if r['id'] == i), None) for s in surveys]
		if any(r is None or r.get('ended') != 'complete' or 'all_steps' not in r for r in rows):
			print(f"check_pace: {i}: not recorded (not complete in every survey: "
				f"{[None if r is None else r.get('ended') for r in rows]})")
			continue
		row = {}
		for cap in (None, 'x100'):
			parts = [r if cap is None else r.get(cap) for r in rows]
			if cap is not None and all(p is None for p in parts):
				continue
			if any(p is None for p in parts):
				refused.append(f"{i}: {cap} in some surveys and not in others")
				break
			steps = [tuple(p[k] for k in STEPS) for p in parts]
			if len(set(steps)) > 1:
				refused.append(f"{i}{'' if cap is None else ' at ' + cap}: steps differ between surveys {steps}")
				break
			fig = {k: parts[0][k] for k in STEPS}
			fig['worst'] = round(min(p['worst'] for p in parts), 1)
			if cap is None:
				row.update(fig)
			else:
				row[cap] = fig
		else:
			out[i] = row
	return out, refused


def record_parts(run_paths):
	"""(Stage 299) Each experiment's parts' steps into data/pace.json, from its parts' own runs (every part, each once;
	their CPU is held to the whole's), with the points they were played from."""
	pace = json.load(open(PACE))
	runs = {}
	for path in run_paths:
		for line in open(path):
			if line.startswith('{'):
				run = json.loads(line)
				if 'part' in run:
					runs.setdefault(run.get('id'), {})[run['part']] = run
	bad = 0
	for i, got in sorted(runs.items()):
		kept = pace['experiments'].get(i)
		n = next(iter(got.values())).get('parts_of', 0)
		if kept is None or sorted(got) != list(range(n)) or any(r.get('ended') != 'complete' for r in got.values()):
			print(f"check_pace: !! {i}: no record, or not every part of {n} complete: {sorted(got)}")
			bad += 1
			continue
		parts = []
		for k in range(n):
			r = got[k]
			q = {key: r[key] for key in STEPS}
			if 'x100' in r:
				q['x100'] = {key: r['x100'][key] for key in STEPS}
			q['points'] = r.get('points')
			parts.append(q)
		kept['parts'] = parts
		print(f"check_pace: {i}: {n} parts recorded, their steps {[p['all_steps'] for p in parts]} (the whole's {kept['all_steps']})")
	if bad:
		return 1
	json.dump(pace, open(PACE, 'w'), indent='\t')
	open(PACE, 'a').write('\n')
	return 0


def make_parts(tool, ids=None):
	"""(Stage 299) bench/verify/parts.json's experiments (or IDS): every part played at once by `TOOL pace ID --part K`,
	each its own process (its JSON in a temporary directory), then recorded (record_parts)."""
	import tempfile
	parted = json.load(open(os.path.join('bench', 'verify', 'parts.json')))
	ids = ids or sorted(parted)
	out = tempfile.mkdtemp(prefix='pace_parts.')
	runs, paths = [], []
	for i in ids:
		for k in range(parted.get(i, 1) if parted.get(i, 1) > 1 else 0):
			path = os.path.join(out, f'{i}.{k}.json')
			paths.append(path)
			runs.append((f'{i} part {k}', subprocess.Popen([tool, 'pace', i, '--part', str(k)], stdout=open(path, 'w'), stderr=subprocess.DEVNULL)))
	failed = [name for name, p in runs if p.wait() != 0]
	if failed:
		print(f"check_pace: !! failed: {', '.join(failed)} (their output: {out})")
		return 1
	return record_parts(paths) if paths else 0


def record(survey_paths, update=False):
	"""data/pace.json's experiments from the surveys; (Stage 359) UPDATE: those surveyed alone, the others kept."""
	surveys = [json.load(open(p)) for p in survey_paths]
	experiments, refused = recorded(surveys)
	if refused:
		for r in refused:
			print(f'check_pace: !! {r}')
		print(f'check_pace: nothing recorded: the steps are the run\'s own and must be the same in every survey')
		return 1
	pace = json.load(open(PACE)) if os_exists(PACE) else {}
	for i, row in pace.get('experiments', {}).items():  # (Stage 299)
		if row.get('parts') and i in experiments:
			print(f"check_pace: {i}: its parts' record dropped (their steps the old record's): make pace-parts")
	if update:
		experiments = dict(sorted({**pace.get('experiments', {}), **experiments}.items()))
	out = {
		'about': pace.get('about', "Stage 132: each experiment's pace, held by tools/check_pace.py (a ctest entry each)"),
		'rules': pace.get('rules', {'steps_over': 0.10, 'cpu_share': 0.5}),
		'experiments': experiments,
	}
	json.dump(out, open(PACE, 'w'), indent='\t')
	open(PACE, 'a').write('\n')
	print(f"check_pace: {len(experiments)} experiments recorded in {PACE}, the CPU the slowest of {len(surveys)} "
		f"survey{'s' if len(surveys) != 1 else ''}")
	return 0


def os_exists(path):
	try:
		open(path).close()
		return True
	except OSError:
		return False


def self_test():
	rules = {'steps_over': 0.10, 'cpu_share': 0.5}
	held = {'all_steps': 1000, 'most_steps': 300, 'worst': 40.0}
	good = {'ended': 'complete', 'all_steps': 1050, 'most_steps': 320, 'worst': 25.0}
	cases = [
		(good, False, 'within the margins'),
		({**good, 'all_steps': 1200}, True, 'more steps in all'),
		({**good, 'most_steps': 400}, True, 'more steps in one sample'),
		({**good, 'worst': 13.0}, True, 'the CPU under half of 27.8'),
		({**good, 'ended': 'the tutorial did not end'}, True, 'an unfinished tutorial'),
	]
	bad = 0
	for run, fires, what in cases:
		if bool(misses(run, held, rules)) != fires:
			print(f'check_pace --self-test: {what}: {"did not fire" if fires else "fired"}')
			bad += 1
	target = {**held, 'x100': {'all_steps': 200, 'most_steps': 40, 'worst': 400.0}}
	run100 = {**good, 'x100': {'all_steps': 210, 'most_steps': 40, 'worst': 150.0}}
	for run, fires, what in [
		(run100, False, "100x's cap within its margins"),
		({**run100, 'x100': {**run100['x100'], 'all_steps': 300}}, True, "100x's cap: more steps"),
		({**run100, 'x100': {**run100['x100'], 'worst': 120.0}}, True, "100x's cap: the CPU under half of 277.8"),
		(good, True, "100x's cap: no samples where the record has them"),
	]:
		if bool(misses(run, target, rules)) != fires:
			print(f'check_pace --self-test: {what}: {"did not fire" if fires else "fired"}')
			bad += 1
	slow = {'all_steps': 100, 'most_steps': 30, 'worst': 4.0}  # (a record under 10x: half its own)
	if misses({'ended': 'complete', 'all_steps': 100, 'most_steps': 30, 'worst': 2.5}, slow, rules):
		print('check_pace --self-test: a slow record held to 27.8')
		bad += 1
	# (Stage 163) a second run where the CPU alone fell short, and only there
	cpu_short = {**good, 'worst': 13.0}
	steps_short = {**good, 'all_steps': 1200}
	for seq, fails, ran, what in [
		([good], False, 1, 'a run within its margins: one run'),
		([cpu_short, good], False, 2, 'the CPU alone short, the second run within: passes'),
		([cpu_short, cpu_short], True, 2, 'the CPU short in both runs: fails'),
		([cpu_short, steps_short], True, 2, 'the CPU short, then the steps: fails'),
		([cpu_short, None], True, 2, 'the CPU short, then no result: fails'),
		([steps_short, good], True, 1, 'the steps over: fails at once, no second run'),
		([{**steps_short, 'worst': 13.0}, good], True, 1, 'the steps over and the CPU short: no second run'),
		([{**good, 'ended': 'stuck'}, good], True, 1, 'an unfinished tutorial: no second run'),
		([run100, run100], False, 1, "100x's cap within: one run"),
		([{**run100, 'x100': {**run100['x100'], 'worst': 120.0}}, run100], False, 2, "100x's CPU alone short: run again"),
		([{**run100, 'x100': {**run100['x100'], 'all_steps': 300}}, run100], True, 1, "100x's steps over: no second run"),
	]:
		given = iter(seq)
		count = [0]

		def runs():
			count[0] += 1
			return next(given)

		_, found = judged(runs, target if 'x100' in seq[0] else held, rules)
		if bool(found) != fails or count[0] != ran:
			print(f'check_pace --self-test: {what}: {"failed" if found else "passed"} in {count[0]} runs')
			bad += 1
	# (Stage 163) the record from several surveys: the slowest CPU, the steps the same in all, else nothing
	a = {'id': 'e', 'ended': 'complete', 'all_steps': 10, 'most_steps': 3, 'samples': 2, 'worst': 40.0,
		'x100': {'all_steps': 5, 'most_steps': 2, 'samples': 2, 'worst': 300.0}}
	b = {**a, 'worst': 31.0, 'x100': {**a['x100'], 'worst': 350.0}}
	rec, refused = recorded([[a], [b]])
	if refused or rec.get('e', {}).get('worst') != 31.0 or rec['e']['x100']['worst'] != 300.0:
		print(f'check_pace --self-test: the slowest of two surveys: {rec}, {refused}')
		bad += 1
	if recorded([[a], [{**b, 'all_steps': 11}]])[1] == [] or recorded([[a], [{**b, 'x100': {**b['x100'], 'most_steps': 9}}]])[1] == []:
		print('check_pace --self-test: steps differing between surveys not refused')
		bad += 1
	rec, refused = recorded([[a, {**a, 'id': 'f'}], [b, {**b, 'id': 'f', 'ended': 'stuck'}]])
	if refused or 'f' in rec or 'e' not in rec:
		print(f'check_pace --self-test: an experiment incomplete in one survey recorded: {rec}, {refused}')
		bad += 1
	if recorded([[a]]) != ({'e': {k: a[k] for k in ('all_steps', 'most_steps', 'samples', 'worst', 'x100')}}, []):
		print('check_pace --self-test: one survey not recorded as itself')
		bad += 1
	# (Stage 299) a part held to its own steps and the whole's CPU floor; parts carried through the surveys alike
	whole = {'all_steps': 10, 'most_steps': 3, 'samples': 2, 'worst': 31.0, 'x100': {'all_steps': 5, 'most_steps': 2, 'samples': 2, 'worst': 300.0},
		'parts': [{'all_steps': 4, 'most_steps': 3, 'samples': 1, 'x100': {'all_steps': 2, 'most_steps': 2, 'samples': 1}},
			{'all_steps': 6, 'most_steps': 3, 'samples': 1, 'x100': {'all_steps': 3, 'most_steps': 2, 'samples': 1}}]}
	whole['parts'][1]['points'] = 'abc'
	p1 = part_record(whole, 1)
	if p1 != {'all_steps': 6, 'most_steps': 3, 'samples': 1, 'worst': 31.0, 'points': 'abc', 'x100': {'all_steps': 3, 'most_steps': 2, 'samples': 1, 'worst': 300.0}} or part_record(whole, 2) is not None:
		print(f'check_pace --self-test: a part\'s record: {p1}')
		bad += 1
	run_p = {'ended': 'complete', 'points': 'abc', 'all_steps': 7, 'most_steps': 3, 'worst': 20.0, 'x100': {'all_steps': 3, 'most_steps': 2, 'worst': 200.0}}
	if misses(run_p, p1, rules) != [('steps', "all_steps 7, the record's 6 and a 10% margin")]:
		print(f'check_pace --self-test: a part over its own steps: {misses(run_p, p1, rules)}')
		bad += 1
	if [k for k, _ in misses({**run_p, 'all_steps': 6, 'points': 'abd'}, p1, rules)] != ['ended']:
		print('check_pace --self-test: a part played from other points than its record\'s not refused')
		bad += 1
	# (Stage 191) CHEM_PACE_CPU=off: the CPU's misses notes, the steps' still misses
	mixed = [('cpu', 'slow'), ('steps', 'over')]
	if cpu_noted(mixed, 'off') != [('steps', 'over')] or cpu_noted(mixed, 'on') != mixed or cpu_noted([('cpu', 'x')], 'off'):
		print('check_pace --self-test: CHEM_PACE_CPU=off does not keep the steps alone')
		bad += 1
	# (Stage 668) a known floor's CPU miss is said and does not fail, its steps' does; another experiment's fails
	import contextlib
	import io
	with contextlib.redirect_stdout(io.StringIO()) as said:
		left = cpu_known(mixed, 'e', {'e': 'since Stage 1'}), cpu_known(mixed, 'f', {'e': 'since Stage 1'})
	if left != ([('steps', 'over')], mixed) or said.getvalue() != '!! pace: e: known, since Stage 1: slow\n':
		print(f'check_pace --self-test: a known floor says {said.getvalue()!r} and keeps {left}')
		bad += 1
	if [e for e in CPU_KNOWN if e not in json.load(open(PACE))['experiments']]:
		print('check_pace --self-test: a known floor of no experiment recorded')
		bad += 1
	# (Stage 399) --from FILE: the first run is the file's (verify's play), a second (the CPU alone short) `TOOL pace`'s
	import tempfile
	global PACE
	saved = PACE
	with tempfile.TemporaryDirectory() as d:
		PACE = os.path.join(d, 'pace.json')
		json.dump({'rules': rules, 'experiments': {'e': held}}, open(PACE, 'w'))
		tool = os.path.join(d, 'tool')
		open(tool, 'w').write('#!/bin/sh\necho \'%s\'\n' % json.dumps(good))
		os.chmod(tool, 0o755)
		from_file = os.path.join(d, 'run.json')
		for run, want, what in [(good, 0, 'the file within its margins: passes, no pace run'),
				({**good, 'all_steps': 1200}, 1, 'the file over its steps: fails'),
				({**good, 'worst': 13.0}, 0, "the file's CPU alone short: `TOOL pace` once more, within: passes")]:
			json.dump(run, open(from_file, 'w'))
			with contextlib.redirect_stdout(io.StringIO()) as said:
				got = check(tool, 'e', given=from_file)
			if got != want or (run is good and 'run once more' in said.getvalue()):
				print(f'check_pace --self-test: {what}: {got}')
				bad += 1
		with contextlib.redirect_stdout(io.StringIO()):
			if check(tool, 'e', given=os.path.join(d, 'none.json')) != 1:
				print('check_pace --self-test: --from a file not there passed')
				bad += 1
	PACE = saved
	print('check_pace --self-test:', 'ok' if bad == 0 else f'{bad} wrong')
	return 1 if bad else 0


if __name__ == '__main__':
	a = sys.argv[1:]
	if a == ['--self-test']:
		sys.exit(self_test())
	if len(a) >= 2 and a[0] == '--record':
		sys.exit(record(a[1:]))
	if len(a) >= 2 and a[0] == '--update':
		sys.exit(record(a[1:], update=True))
	if len(a) >= 2 and a[0] == '--make-parts':
		sys.exit(make_parts(a[1], a[2:]))
	if len(a) >= 2 and a[0] == '--record-parts':
		sys.exit(record_parts(a[1:]))
	given = None
	if len(a) >= 4 and a[-2] == '--from':  # (Stage 399)
		given, a = a[-1], a[:-2]
	if len(a) == 2:
		sys.exit(check(a[0], a[1], given=given))
	if len(a) == 4 and a[2] == '--part':
		sys.exit(check(a[0], a[1], int(a[3]), given=given))
	print(__doc__)
	sys.exit(2)
