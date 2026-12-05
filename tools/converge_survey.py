"""Stage 173 (docs/TDD_173_CONVERGED_AT_100X.md): what every experiment reads at 100x against short steps. Each
experiment with a bench and a tutorial is played through by `chem_tool pace --no-samples --converge SCALES`; at each
of its points (a step's start, every minute of a wait) the lab is copied and ten of its seconds played: near where
short steps put it (the guide's limits a tenth, no step over 1/120 s), again at half of both (the model's own spread
at short steps, M4's words), and at the 100x step's cap with the limits times each scale. A scale is a factor for
every limit ("1": as built; "3"), or for one kind alone ("k10" the temperature's, "h10" the hidden heat's three,
"s10" an amount's share and the share of one no rate read), and may name its own cap in seconds ("1@0.5"). Every
play ends at the ten seconds exactly.

    python3 tools/converge_survey.py [--jobs N] [--out FILE] [--scales 1,3,10] [ID ...]     (from the repository's root)
    python3 tools/converge_survey.py --show FILE [ID ...]      a survey kept, as its table; an ID's points one by one

The table says, of each experiment: its points; each scale's steps over all of them; the largest spread; at each
scale the farthest any reading stood from the short steps' beyond that point's spread, in its instrument's
resolutions (lab/converge.hpp: 0.1 C, 0.01 pH, 0.1 kPa, 0.5 % of a conductivity, 0.01 g of a substance in a phase);
and how many points stand more than one resolution beyond their spread at the first scale.
"""
import argparse
import concurrent.futures
import json
import os
import subprocess
import sys
import time

TOOL = os.environ.get('CHEM_TOOL', 'native/build-core/chem_tool')
# (Stage 189) in the scheduler's utility class (tools/qos.sh): the survey reads steps and readings, not CPU time, and
# yields to every build and run a person waits on; CHEM_SURVEY_QOS=none: as before
QOS = [os.path.join(os.path.dirname(os.path.abspath(__file__)), 'qos.sh'), os.environ.get('CHEM_SURVEY_QOS', 'utility')]


def survey(experiment, scales, limit_s):
	started = time.time()
	try:
		done = subprocess.run(QOS + ['nice', '-n', '5', TOOL, 'pace', experiment, '--no-samples', '--converge', scales], capture_output=True, text=True, timeout=limit_s)
	except subprocess.TimeoutExpired:
		return {'id': experiment, 'ended': 'over %d s' % limit_s, 'wall': limit_s}
	lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
	row = json.loads(lines[-1]) if lines else {'id': experiment, 'ended': (done.stderr.strip() or 'no result')[:200]}
	row['wall'] = time.time() - started
	return row


def beyond(point, scale):
	"""how far a point's readings stand from the short steps' at a scale, less the point's own spread"""
	return max(0.0, point['scales'][scale]['worst'] - point.get('spread', {}).get('worst', 0.0))


def show(rows, detail=()):
	rows = sorted(rows, key=lambda r: r['id'])
	scales = []
	for r in rows:
		for p in r.get('converge', []):
			for k in p.get('scales', {}):
				if k not in scales:
					scales.append(k)
	print('| experiment | points | steps at ' + ', '.join(scales) + ' | spread | beyond the spread at ' + ', '.join(scales) + ' | points over 1 at ' + (scales[0] if scales else '') + ' | ended |')
	print('|---|---|---|---|---|---|---|')
	steps_all = {k: 0 for k in scales}
	over_all = {k: 0 for k in scales}
	for r in rows:
		points = [p for p in r.get('converge', []) if 'scales' in p]
		if not points:
			print('| %s | 0 | | | | | %s |' % (r['id'], r.get('ended')))
			continue
		steps = {k: sum(p['scales'][k]['steps'] for p in points if k in p['scales']) for k in scales}
		worst = {k: max((beyond(p, k) for p in points if k in p['scales']), default=0.0) for k in scales}
		for k in scales:
			steps_all[k] += steps[k]
			over_all[k] += worst[k] > 1.0
		print('| %s | %d | %s | %.2f | %s | %d | %s |' % (r['id'], len(points), ', '.join(str(steps[k]) for k in scales), max(p.get('spread', {}).get('worst', 0.0) for p in points),
			', '.join('%.2f' % worst[k] for k in scales), sum(1 for p in points if beyond(p, scales[0]) > 1.0), r.get('ended')))
		if r['id'] in detail:
			for p in points:
				print('    %s (short steps %d, spread %.2f)' % (p['at'], p.get('short', 0), p.get('spread', {}).get('worst', 0.0)))
				for k, v in p['scales'].items():
					print('        %-8s %5d steps %8.2f  %-52s %s' % (k, v['steps'], v['worst'], v['where'], v.get('reasons', '')))
	print('\n%d experiments; steps at each scale: %s' % (len(rows), ', '.join('%s %d' % (k, steps_all[k]) for k in scales)))
	print('experiments with a point over one resolution beyond its spread: %s' % ', '.join('%s %d' % (k, over_all[k]) for k in scales))


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) // 2))
	parser.add_argument('--out', default='build/converge_survey.json')
	parser.add_argument('--scales', default='1,3,10')
	parser.add_argument('--limit', type=int, default=5400, help='the most seconds an experiment may take')
	parser.add_argument('--show', help='a survey kept: its table, and each named experiment\'s points')
	parser.add_argument('ids', nargs='*')
	args = parser.parse_args()
	if args.show:
		show(json.load(open(args.show)), args.ids)
		return 0
	experiments = [e['id'] for e in json.load(open('data/experiments.json'))['experiments'] if e.get('bench') and e.get('tutorial')]
	if args.ids:
		experiments = [e for e in experiments if e in args.ids]
	rows = []
	with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
		for row in pool.map(lambda e: survey(e, args.scales, args.limit), experiments):
			rows.append(row)
			points = [p for p in row.get('converge', []) if 'scales' in p]
			print('%-22s %d points, %s' % (row['id'], len(points), row.get('ended')), flush=True)
	os.makedirs(os.path.dirname(args.out) or '.', exist_ok=True)
	json.dump(rows, open(args.out, 'w'), indent=1)
	show(rows, args.ids)
	return 0


if __name__ == '__main__':
	sys.exit(main())
