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
    python3 tools/converge_survey.py --remote linux|macos [--shards N] [--costs FILE] [--out FILE] [ID ...]
        (Stage 194) the same survey on GitHub's runners (tools/remote.py cmd): the experiments in groups, one a shard,
        the longest first by a survey kept (--costs, the last --out by default), each group's on the runner's cores;
        its rows merged into --out (this machine waits, at no cost of its own). --show takes the rows of several
        files or directories (every rows.json under one) as one survey.
    python3 tools/converge_survey.py --compare FILE FILE      two surveys, experiment by experiment: their steps at
        each scale, and how far apart their readings' worst stand (an OS against another, a change against main)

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


def rows_of(paths):
	"""the rows of one survey, or of several (a directory: every rows.json under it, a remote run's shards)"""
	rows = []
	for path in paths:
		if os.path.isdir(path):
			for root, _, files in sorted(os.walk(path)):
				rows += [r for f in sorted(files) if f == 'rows.json' for r in json.load(open(os.path.join(root, f)))]
		else:
			rows += json.load(open(path))
	return rows


def groups(experiments, costs, n):
	"""the experiments in n groups of about the same wall, the longest first (an unmeasured one the median)"""
	known = sorted(costs.values())
	median = known[len(known) // 2] if known else 1.0
	out = [[0.0, []] for _ in range(max(1, min(n, len(experiments))))]
	for e in sorted(experiments, key=lambda e: (-costs.get(e, median), e)):
		g = min(out, key=lambda g: g[0])
		g[0] += costs.get(e, median)
		g[1].append(e)
	return [g[1] for g in out if g[1]]


def remote(args, experiments):
	"""(Stage 194) the survey on the runners: a group of experiments a shard, its rows back into --out"""
	try:
		costs = {r['id']: r.get('wall', 0.0) for r in rows_of([args.costs or args.out])}
	except (OSError, ValueError):
		costs = {}
	shards = args.shards or {'linux': 8, 'macos': 3}[args.remote]
	jobs = {'linux': 4, 'macos': 3}[args.remote]
	items = ' '.join('+'.join(g) for g in groups(experiments, costs, shards))
	command = ('python3 -I tools/converge_survey.py --jobs %d --scales %s --limit %d --out "$OUT/rows.json" ${ITEM//+/ }'
		% (jobs, args.scales, args.limit))
	here = os.path.dirname(os.path.abspath(__file__))
	run = subprocess.Popen([sys.executable, '-I', os.path.join(here, 'remote.py'), 'cmd', '--os', args.remote, '--build', 'chem_tool',
		'--items', items, '--shards', str(shards), '--', command], stdout=subprocess.PIPE, text=True)
	ref = ''
	for line in run.stdout:  # its own run's ref (another of this worktree's may run beside it)
		print(line, end='', flush=True)
		if line.startswith('remote: pushed ') and not ref:
			ref = line.split()[2].rstrip(';')
	rc = run.wait()
	sys.path.insert(0, here)
	import remote as remote_tool
	got = os.path.join(remote_tool.cache_dir(), 'wip', 'remote', ref.replace('/', '_')) if ref else ''
	rows = rows_of([got]) if got and os.path.isdir(got) else []
	missing = sorted(set(experiments) - {r['id'] for r in rows})
	if not rows:
		print('converge_survey: no rows came back (exit %d)' % rc)
		return rc or 1
	os.makedirs(os.path.dirname(args.out) or '.', exist_ok=True)
	json.dump(sorted(rows, key=lambda r: r['id']), open(args.out, 'w'), indent=1)
	show(rows, args.ids)
	print('rows in %s (from %s)%s' % (args.out, got, '; missing: ' + ', '.join(missing) if missing else ''))
	return rc or (1 if missing else 0)


def compare(a_path, b_path):
	"""two surveys side by side: each experiment's steps at each scale and its readings' worst beyond the spread"""
	a = {r['id']: r for r in rows_of([a_path])}
	b = {r['id']: r for r in rows_of([b_path])}
	same = differ = 0
	print('| experiment | scale | steps | worst beyond the spread (resolutions) |')
	print('|---|---|---|---|')
	for e in sorted(set(a) | set(b)):
		if e not in a or e not in b:
			print('| %s | | only in %s | |' % (e, a_path if e in a else b_path))
			differ += 1
			continue
		pa = {p['at']: p for p in a[e].get('converge', []) if 'scales' in p}
		pb = {p['at']: p for p in b[e].get('converge', []) if 'scales' in p}
		scales = sorted({k for p in list(pa.values()) + list(pb.values()) for k in p['scales']})
		rows = []
		for k in scales:
			sa = sum(p['scales'][k]['steps'] for p in pa.values() if k in p['scales'])
			sb = sum(p['scales'][k]['steps'] for p in pb.values() if k in p['scales'])
			wa = max((beyond(p, k) for p in pa.values() if k in p['scales']), default=0.0)
			wb = max((beyond(p, k) for p in pb.values() if k in p['scales']), default=0.0)
			if sa != sb or abs(wa - wb) > 0.005 or set(pa) != set(pb):
				rows.append('| %s | %s | %d / %d | %.2f / %.2f |' % (e, k, sa, sb, wa, wb))
		if rows:
			differ += 1
			print('\n'.join(rows))
		else:
			same += 1
	print('\n%d experiments alike in every step and reading, %d not' % (same, differ))
	return 0


def self_test():
	"""(Stage 194, ctest converge_survey_self_test) what --remote and --compare rest on"""
	import tempfile
	costs = {'a': 100.0, 'b': 60.0, 'c': 50.0, 'd': 10.0}
	g = groups(['a', 'b', 'c', 'd', 'e'], costs, 2)
	assert sorted(sum(g, [])) == ['a', 'b', 'c', 'd', 'e'], g
	assert g == [['a', 'c'], ['b', 'e', 'd']], g  # the longest first, each to the lightest group (e unmeasured: the median, 60)
	assert groups(['a', 'b'], {}, 8) == [['a'], ['b']]  # never an empty group, an unmeasured one the median
	assert groups([], costs, 3) == []
	point = {'at': 't0', 'spread': {'worst': 0.5}, 'scales': {'1': {'steps': 10, 'worst': 2.0, 'where': ''}}}
	with tempfile.TemporaryDirectory() as d:
		for sub, rid in (('x+y', 'x'), ('z', 'z')):
			os.makedirs(os.path.join(d, sub))
			json.dump([{'id': rid, 'converge': [point]}], open(os.path.join(d, sub, 'rows.json'), 'w'))
		assert sorted(r['id'] for r in rows_of([d])) == ['x', 'z']  # a remote run's shards, merged
		a = os.path.join(d, 'a.json')
		b = os.path.join(d, 'b.json')
		json.dump([{'id': 'x', 'converge': [point]}], open(a, 'w'))
		moved = json.loads(json.dumps(point))
		moved['scales']['1']['steps'] = 11
		json.dump([{'id': 'x', 'converge': [moved]}], open(b, 'w'))
		import contextlib
		import io
		for other, alike in ((a, 1), (b, 0)):
			text = io.StringIO()
			with contextlib.redirect_stdout(text):
				compare(a, other)
			assert ('%d experiments alike' % alike) in text.getvalue(), text.getvalue()
	print('converge_survey self-test: ok')
	return 0


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) // 2))
	parser.add_argument('--out', default='build/converge_survey.json')
	parser.add_argument('--scales', default='1,3,10')
	parser.add_argument('--limit', type=int, default=5400, help='the most seconds an experiment may take')
	parser.add_argument('--show', nargs='+', help='a survey kept (files, or directories of rows.json): its table, and each named experiment\'s points')
	parser.add_argument('--remote', choices=['linux', 'macos'], help='(Stage 194) on GitHub\'s runners (tools/remote.py)')
	parser.add_argument('--shards', type=int, help='--remote: how many groups (8 on Linux, 3 on macOS)')
	parser.add_argument('--costs', help='--remote: a survey kept whose walls group the experiments (--out by default)')
	parser.add_argument('--compare', nargs=2, metavar='FILE', help='two surveys, experiment by experiment')
	parser.add_argument('--self-test', action='store_true', help='(Stage 194) the groups, the merge and the comparison')
	parser.add_argument('ids', nargs='*')
	args = parser.parse_args()
	if args.self_test:
		return self_test()
	if args.compare:
		return compare(*args.compare)
	if args.show:
		show(rows_of(args.show), args.ids)
		return 0
	experiments = [e['id'] for e in json.load(open('data/experiments.json'))['experiments'] if e.get('bench') and e.get('tutorial')]
	if args.ids:
		unknown = sorted(set(args.ids) - set(experiments))
		if unknown:  # (Stage 194) a list given as one word (zsh's $list) once surveyed every experiment
			print('converge_survey: no surveyed experiment %s' % ', '.join(repr(u) for u in unknown))
			return 2
		experiments = [e for e in experiments if e in args.ids]
	if args.remote:
		return remote(args, experiments)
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
