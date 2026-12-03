"""Stage 132 (docs/TDD_132_SPEED.md): every experiment's pace, side by side. Each experiment with a bench and a
tutorial is played through by `chem_tool pace` (its own gestures, a sample of ten of the lab's seconds at the 10x
step at each step's start and every minute of a wait); the table says each one's worst sample: the lab's seconds a
second of the CPU, the speed a host's step budget then allows (3 ms of a 120 Hz display's 8.3), where, and what held
its steps; and (Stage 149) where that sample's cost went: the two largest of the step's parts (the core's processes,
its settling as "closure" and "equilibria", "check": the invariants on a checked step, "lab": the lab's own passes),
each with its share of the sample's CPU.

    python3 tools/pace_survey.py [--jobs N] [--out FILE] [ID ...]     (from the repository's root)

10x is possible where the speed is 10 or more.

(Stage 163) To record the floors, survey one build several times and give every file to the record, which keeps
each experiment's slowest CPU and refuses steps that differ:
    python3 tools/pace_survey.py --out build/pace_1.json; ... --out build/pace_3.json
    python3 tools/check_pace.py --record build/pace_1.json build/pace_2.json build/pace_3.json
"""
import argparse
import concurrent.futures
import json
import os
import subprocess
import sys
import time

TOOL = 'native/build-core/chem_tool'
THREAD_SHARE = 0.75  # (Stage 164) the steps' share of a frame on a thread of their own (GAME_SPEC §13.1; the Godot host's)


def survey(experiment, limit_s):
	started = time.time()
	try:
		done = subprocess.run(['nice', '-n', '5', TOOL, 'pace', experiment], capture_output=True, text=True, timeout=limit_s)
	except subprocess.TimeoutExpired:
		return {'id': experiment, 'ended': 'over %d s' % limit_s, 'samples': 0, 'wall': limit_s}
	lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
	row = json.loads(lines[-1]) if lines else {'id': experiment, 'ended': (done.stderr.strip() or 'no result')[:200], 'samples': 0}
	row['wall'] = time.time() - started
	return row


def top_costs(row, most=2):
	"""(Stage 149) the largest parts of the worst sample's cost, as "equilibria 41%, closure 20%" ('' from an older tool)."""
	parts = sorted(row.get('cost', {}).items(), key=lambda p: (-p[1], p[0]))[:most]
	return ', '.join('%s %.0f%%' % (name, 100.0 * share) for name, share in parts)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) // 2))
	parser.add_argument('--out', default='build/pace_survey.json')
	parser.add_argument('--limit', type=int, default=1800, help='the most seconds an experiment may take')
	parser.add_argument('ids', nargs='*')
	args = parser.parse_args()
	experiments = [e['id'] for e in json.load(open('data/experiments.json'))['experiments'] if e.get('bench') and e.get('tutorial')]
	if args.ids:
		experiments = [e for e in experiments if e in args.ids]
	rows = []
	with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
		for row in pool.map(lambda e: survey(e, args.limit), experiments):
			rows.append(row)
			x100 = row.get('x100', {})
			print('%-22s %s' % (row['id'], 'speed %.1fx, at 100x\'s cap %.1fx' % (row['worst_speed'], x100.get('worst_speed', 0.0)) if 'worst_speed' in row else row.get('ended')), flush=True)
	os.makedirs(os.path.dirname(args.out), exist_ok=True)
	json.dump(rows, open(args.out, 'w'), indent=1)
	rows.sort(key=lambda r: r.get('worst_speed', -1.0))
	print('\n| experiment | worst speed | lab s / CPU s | mean | samples | where | what held its steps | where its cost goes | at 100x\'s cap (Stage 157): worst speed, where, what held its steps | ended |')
	print('|---|---|---|---|---|---|---|---|---|---|')
	for r in rows:
		if 'worst' in r:
			t = r.get('x100', {})
			target = '%.1fx, %s, %s' % (t['worst_speed'], t['at'], t['reasons']) if 'worst_speed' in t else ''
			print('| %s | %.1fx | %.1f | %.1f | %d | %s | %s | %s | %s | %s |' % (r['id'], r['worst_speed'], r['worst'], r['mean'], r['samples'], r['at'], r['reasons'], top_costs(r), target, r['ended']))
		else:
			print('| %s | | | | 0 | | | | | %s |' % (r['id'], r['ended']))
	slow = [r['id'] for r in rows if r.get('worst_speed', 0.0) < 10.0]
	print('\n%d experiments, %d under 10x: %s' % (len(rows), len(slow), ', '.join(slow)))
	under = [r['id'] for r in rows if r.get('x100', {}).get('worst_speed', 0.0) < 100.0]
	print('%d under 100x at 100x\'s cap (Stage 157): %s' % (len(under), ', '.join(sorted(under, key=lambda i: next(r.get('x100', {}).get('worst_speed', 0.0) for r in rows if r['id'] == i)))))
	# (Stage 164) the same with the steps on a thread of their own: three quarters of a frame's CPU in place of 0.36
	threaded = {r['id']: THREAD_SHARE * r.get('x100', {}).get('worst', 0.0) for r in rows}
	under = sorted((i for i in threaded if threaded[i] < 100.0), key=lambda i: threaded[i])
	print('%d under 100x at 100x\'s cap with the steps on their own thread (Stage 164, %.2f of a frame): %s' % (len(under), THREAD_SHARE, ', '.join('%s %.0fx' % (i, threaded[i]) for i in under)))
	return 0


if __name__ == '__main__':
	sys.exit(main())
