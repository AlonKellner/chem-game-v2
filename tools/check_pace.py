#!/usr/bin/env python3
"""(Stage 132) An experiment's pace held to its record (GAME_SPEC §3, Speed across the board; docs/TDD_132_SPEED.md).

    python3 tools/check_pace.py TOOL EXPERIMENT        a ctest entry each: `TOOL pace EXPERIMENT`, held to data/pace.json
    python3 tools/check_pace.py --record SURVEY...     data/pace.json from tools/pace_survey.py's JSON (a behaviour change)
    python3 tools/check_pace.py --self-test            the rule fires on a slower run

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
"""
import json
import os
import subprocess
import sys

PACE = 'data/pace.json'
TEN_X = 27.8  # lab seconds a CPU second: ten of the lab's in a host's 0.36 s of steps
HUNDRED_X = 277.8  # (Stage 157) and a hundred of them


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


def check(tool, experiment):
	pace = json.load(open(PACE))
	if experiment not in pace['experiments']:
		print(f'check_pace: no record of "{experiment}" in {PACE}')
		return 1

	def runs():
		done = subprocess.run([tool, 'pace', experiment], capture_output=True, text=True)
		lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
		if not lines:
			print(f'check_pace: {experiment}: no result\n{done.stdout[-2000:]}\n{done.stderr[-2000:]}')
			return None
		return json.loads(lines[-1])

	run, found = judged(runs, pace['experiments'][experiment], pace['rules'])
	found = cpu_noted(found, os.environ.get('CHEM_PACE_CPU', 'on'))
	if run is not None:
		print(f"{experiment}: {run.get('all_steps')} steps in {run.get('samples')} samples (the most "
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


def record(survey_paths):
	surveys = [json.load(open(p)) for p in survey_paths]
	experiments, refused = recorded(surveys)
	if refused:
		for r in refused:
			print(f'check_pace: !! {r}')
		print(f'check_pace: nothing recorded: the steps are the run\'s own and must be the same in every survey')
		return 1
	pace = json.load(open(PACE)) if os_exists(PACE) else {}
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
	# (Stage 191) CHEM_PACE_CPU=off: the CPU's misses notes, the steps' still misses
	mixed = [('cpu', 'slow'), ('steps', 'over')]
	if cpu_noted(mixed, 'off') != [('steps', 'over')] or cpu_noted(mixed, 'on') != mixed or cpu_noted([('cpu', 'x')], 'off'):
		print('check_pace --self-test: CHEM_PACE_CPU=off does not keep the steps alone')
		bad += 1
	print('check_pace --self-test:', 'ok' if bad == 0 else f'{bad} wrong')
	return 1 if bad else 0


if __name__ == '__main__':
	a = sys.argv[1:]
	if a == ['--self-test']:
		sys.exit(self_test())
	if len(a) >= 2 and a[0] == '--record':
		sys.exit(record(a[1:]))
	if len(a) == 2:
		sys.exit(check(a[0], a[1]))
	print(__doc__)
	sys.exit(2)
