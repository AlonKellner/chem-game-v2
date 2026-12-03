#!/usr/bin/env python3
"""(Stage 132) An experiment's pace held to its record (GAME_SPEC §3, Speed across the board; docs/TDD_132_SPEED.md).

    python3 tools/check_pace.py TOOL EXPERIMENT        a ctest entry each: `TOOL pace EXPERIMENT`, held to data/pace.json
    python3 tools/check_pace.py --record SURVEY        data/pace.json from tools/pace_survey.py's JSON (a behaviour change)
    python3 tools/check_pace.py --self-test            the rule fires on a slower run

What is held: the steps the guide takes in the experiment's samples, the run's own and the same on every machine (all
of them, and the most in one sample: ten of the lab's seconds at the 10x step's cap), no more than a tenth over the
record; and, loosely, what the CPU makes of them (the machine is shared with other gates): the worst sample's lab
seconds a CPU second no less than half the record's, or half of 27.8 (10x) where the record is past it. (Stage 157)
The same at 100x's step's cap where the record has it ("x100"), its CPU to half of 277.8 at most. The tutorial
completes. Run from the repository's root.
"""
import json
import subprocess
import sys

PACE = 'data/pace.json'
TEN_X = 27.8  # lab seconds a CPU second: ten of the lab's in a host's 0.36 s of steps
HUNDRED_X = 277.8  # (Stage 157) and a hundred of them


def held(run, record, rules, top, label):
	"""What of one cap's figures in RUN fall short of RECORD's: the steps over its margin, the CPU under its share."""
	out = []
	more = rules['steps_over']
	for key in ('all_steps', 'most_steps'):
		if run[key] > record[key] * (1.0 + more):
			out.append(f"{label}{key} {run[key]}, the record's {record[key]} and a {more:.0%} margin")
	floor = rules['cpu_share'] * min(record['worst'], top)
	if run['worst'] < floor:
		out.append(f"{label}the worst sample {run['worst']:.1f} lab s a CPU second ({run.get('at')}), under {floor:.1f} (a "
			f"share {rules['cpu_share']} of the record's {record['worst']:.1f}, or of {top})")
	return out


def misses(run, record, rules):
	"""What of RUN (chem_tool pace's JSON) falls short of RECORD (its data/pace.json row), by RULES; [] when none."""
	if run.get('ended') != 'complete':
		return [f"the tutorial did not complete: {run.get('ended')}"]
	out = held(run, record, rules, TEN_X, '')
	if 'x100' in record:  # (Stage 157) the same points at 100x's cap, held alike (the CPU to half of 277.8 at most)
		if 'x100' not in run:
			out.append("at 100x's cap: no samples")
		else:
			out += held(run['x100'], record['x100'], rules, HUNDRED_X, "at 100x's cap: ")
	return out


def check(tool, experiment):
	pace = json.load(open(PACE))
	if experiment not in pace['experiments']:
		print(f'check_pace: no record of "{experiment}" in {PACE}')
		return 1
	done = subprocess.run([tool, 'pace', experiment], capture_output=True, text=True)
	lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
	if not lines:
		print(f'check_pace: {experiment}: no result\n{done.stdout[-2000:]}\n{done.stderr[-2000:]}')
		return 1
	run = json.loads(lines[-1])
	found = misses(run, pace['experiments'][experiment], pace['rules'])
	print(f"{experiment}: {run.get('all_steps')} steps in {run.get('samples')} samples (the most {run.get('most_steps')}), "
		f"the worst {run.get('worst', 0):.1f} lab s a CPU second ({run.get('worst_speed', 0):.1f}x) at {run.get('at')}")
	for m in found:
		print(f'  !! {m}')
	return 1 if found else 0


def record(survey):
	rows = json.load(open(survey))
	pace = json.load(open(PACE)) if os_exists(PACE) else {}
	out = {
		'about': pace.get('about', "Stage 132: each experiment's pace, held by tools/check_pace.py (a ctest entry each)"),
		'rules': pace.get('rules', {'steps_over': 0.10, 'cpu_share': 0.5}),
		'experiments': {},
	}
	for r in sorted(rows, key=lambda r: r['id']):
		if r.get('ended') != 'complete' or 'all_steps' not in r:
			print(f"check_pace: {r['id']}: not recorded ({r.get('ended')})")
			continue
		out['experiments'][r['id']] = {k: r[k] for k in ('all_steps', 'most_steps', 'samples')}
		out['experiments'][r['id']]['worst'] = round(r['worst'], 1)
		if 'x100' in r:  # (Stage 157)
			t = r['x100']
			out['experiments'][r['id']]['x100'] = {k: t[k] for k in ('all_steps', 'most_steps', 'samples')}
			out['experiments'][r['id']]['x100']['worst'] = round(t['worst'], 1)
	json.dump(out, open(PACE, 'w'), indent='\t')
	open(PACE, 'a').write('\n')
	print(f"check_pace: {len(out['experiments'])} experiments recorded in {PACE}")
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
	print('check_pace --self-test:', 'ok' if bad == 0 else f'{bad} wrong')
	return 1 if bad else 0


if __name__ == '__main__':
	a = sys.argv[1:]
	if a == ['--self-test']:
		sys.exit(self_test())
	if len(a) == 2 and a[0] == '--record':
		sys.exit(record(a[1]))
	if len(a) == 2:
		sys.exit(check(a[0], a[1]))
	print(__doc__)
	sys.exit(2)
