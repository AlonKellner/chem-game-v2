#!/usr/bin/env python3
"""Stage 149 (docs/TDD_149_CORPUS.md): the settlings' corpus. Every experiment with a bench and a tutorial is played
through by `chem_tool pace ID --corpus build/corpus/ID.jsonl --no-samples` (the play alone: its own gestures, no
pace samples), every session (data/sessions/NAME.json, as `session:NAME`: its commands) and the corpus's own made
scene (native/tests/data/corpus/pressed.json, as `scene:pressed`: a capped bottle's layers, the standing no
experiment's and no session's play has), which keeps the settlings its steps make: a JSON line each, the cell as the fast equilibria met it and
left it, by key (the cell's standing and the species it held) the key's first, 10th, 100th and 1000th and the one of
the most rounds. Then the sample checked in is made of them, native/tests/data/corpus/settled.jsonl: every key once
(its line of the most rounds over all the experiments), then the experiments' other lines in turn, one each, up to
the size. ctest (chem_tests, test_corpus.cpp) makes each line's cell again alone and holds it to what was left.

    python3 tools/corpus.py [--jobs N] [--limit S] [--size BYTES] [--to ID=N ...] [--select] [--tool PATH] [ID ...]

(from the repository's root, after `make core`). --select: no play, the sample from the files build/corpus has.
ID ...: only these played again (the others' plays in build/corpus stand; the sample is of them all).
--to ID=N: that experiment no further than its tutorial's step N. The sample is the same whenever the plays are: it
is sorted, and holds no time. A changed sample is a change to what the tests hold: bring it to the user.
"""
import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import time

TOOL = 'native/build-core/chem_tool'
PLAYS = 'build/corpus'
SAMPLE = 'native/tests/data/corpus/settled.jsonl'


def play(tool, experiment, limit_s, to):
	"""One experiment's play into PLAYS: how it ended, its settlings and keys (the tool's own count), its seconds."""
	started = time.time()
	command = ['nice', '-n', '5', tool, 'pace', experiment, '--corpus', file_of(experiment), '--no-samples']
	if to:
		command += ['--to', str(to)]
	row = {'id': experiment, 'to': to}
	try:
		# (Stage 160) the step's own settling's: the corpus is the solve's oracle, harvested with the solve off
		done = subprocess.run(command, capture_output=True, text=True, timeout=limit_s, env=dict(os.environ, LAB_SOLVE='0'))
		lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
		row['ended'] = json.loads(lines[-1]).get('ended', 'no result') if lines else (done.stderr.strip() or 'no result')[-200:]
		counted = re.search(r'pace: \S+: (\d+) settlings in (\d+) keys', done.stderr)
		if counted:
			row['settlings'], row['keys'] = int(counted.group(1)), int(counted.group(2))
	except subprocess.TimeoutExpired:
		row['ended'] = 'over %d s' % limit_s
	row['wall'] = time.time() - started
	return row


def file_of(experiment):
	return '%s/%s.jsonl' % (PLAYS, experiment.replace(':', '_'))


def key_of(line):
	return line['standing'] + ' ' + ' '.join(sorted(s for s, q in line['before'].items() if int(q) > 0))


def read(experiment):
	"""An experiment's lines as (text, parsed), in its file's order; a line cut short (a play stopped) is left out."""
	out = []
	try:
		for text in open(file_of(experiment)):
			text = text.rstrip('\n')
			try:
				out.append((text, json.loads(text)))
			except ValueError:
				pass
	except OSError:
		pass
	return out


def select(experiments, size):
	"""The sample: [(experiment, place in its file, text, parsed)], and how many lines and keys there were."""
	lines = {e: read(e) for e in sorted(experiments)}
	# every key once: its line of the most rounds (the first such, by experiment and place)
	best = {}
	for e in sorted(lines):
		for at, (text, line) in enumerate(lines[e]):
			key = key_of(line)
			if key not in best or line['rounds'] > best[key][3]['rounds']:
				best[key] = (e, at, text, line)
	taken = {(e, at) for e, at, _, _ in best.values()}
	chosen = [best[key] for key in sorted(best)]
	total = sum(len(text) + 1 for _, _, text, _ in chosen)
	# then the experiments' other lines in turn, one each, in their files' order, while they fit
	rest = {e: [(at, text, line) for at, (text, line) in enumerate(lines[e]) if (e, at) not in taken] for e in sorted(lines)}
	more = True
	while more:
		more = False
		for e in sorted(rest):
			if rest[e] and total + len(rest[e][0][1]) + 1 <= size:
				at, text, line = rest[e].pop(0)
				chosen.append((e, at, text, line))
				total += len(text) + 1
				more = True
	chosen.sort(key=lambda c: (c[0], c[1]))
	return chosen, sum(len(l) for l in lines.values()), len(best)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument('--jobs', type=int, default=4, help='plays side by side (the machine is shared)')
	parser.add_argument('--limit', type=int, default=2400, help='the most seconds a play may take')
	# (Stage 830: 1650000, 1500000 before: a line with water holds its oxygen, longer, and the same cells need the more)
	parser.add_argument('--size', type=int, default=1650000, help='the sample\'s size, bytes (every key is kept whatever it is)')
	parser.add_argument('--to', action='append', default=[], metavar='ID=N', help='an experiment no further than its step N')
	parser.add_argument('--tool', default=TOOL)
	parser.add_argument('--select', action='store_true', help='no play: the sample from what build/corpus holds')
	parser.add_argument('ids', nargs='*')
	args = parser.parse_args()
	experiments = [e['id'] for e in json.load(open('data/experiments.json'))['experiments'] if e.get('bench') and e.get('tutorial')]
	experiments += ['session:' + f[:-5] for f in sorted(os.listdir('data/sessions')) if f.endswith('.json')]
	experiments += ['scene:pressed']
	plays = [e for e in experiments if e in args.ids] if args.ids else experiments
	to = {t.split('=')[0]: int(t.split('=')[1]) for t in args.to}
	os.makedirs(PLAYS, exist_ok=True)
	if not args.select:
		rows = []
		with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
			for row in pool.map(lambda e: play(args.tool, e, args.limit, to.get(e)), plays):
				rows.append(row)
				print('%-22s %7d settlings, %5d keys, %5.0f s%s%s' % (row['id'], row.get('settlings', 0), row.get('keys', 0), row['wall'],
					' (to step %d)' % row['to'] if row['to'] else '', '' if row['ended'] == 'complete' else ': ' + row['ended']), flush=True)
		# (the plays made before, of the others, stand)
		try:
			before = [r for r in json.load(open('%s/plays.json' % PLAYS)) if r['id'] not in plays]
		except OSError:
			before = []
		json.dump(sorted(before + rows, key=lambda r: r['id']), open('%s/plays.json' % PLAYS, 'w'), indent=1)
	try:
		rows = json.load(open('%s/plays.json' % PLAYS))
	except OSError:
		rows = []
	played = [e for e in experiments if os.path.exists(file_of(e))]
	chosen, lines, keys = select(played, args.size)
	os.makedirs(os.path.dirname(SAMPLE), exist_ok=True)
	with open(SAMPLE, 'w') as out:
		for _, _, text, _ in chosen:
			out.write(text + '\n')
	by_standing, by_experiment = {}, {}
	for e, _, _, line in chosen:
		by_standing[line['standing']] = by_standing.get(line['standing'], 0) + 1
		by_experiment[e] = by_experiment.get(e, 0) + 1
	short = [r for r in rows if r['id'] in played and (r['ended'] != 'complete' or r.get('to'))]
	print('\n%d experiments, sessions and scenes played (%d of them not to their end: %s); %d left out: %s' % (len(played), len(short),
		', '.join('%s (%s)' % (r['id'], 'to step %d' % r['to'] if r.get('to') and r['ended'] == 'complete' else r['ended']) for r in short) or 'none',
		len(experiments) - len(played), ', '.join(e for e in experiments if e not in played) or 'none'))
	print('%d settlings seen in the plays, %d lines kept of them, in %d keys' % (sum(r.get('settlings', 0) for r in rows if r['id'] in played), lines, keys))
	print('%s: %d lines, %d bytes, from %d experiments; %s; %d with the joint solve; the most rounds %d' % (SAMPLE, len(chosen),
		os.path.getsize(SAMPLE), len(by_experiment), ', '.join('%d %s' % (by_standing[s], s) for s in sorted(by_standing)),
		sum(1 for c in chosen if c[3]['joint']), max([c[3]['rounds'] for c in chosen] or [0])))
	return 0


if __name__ == '__main__':
	sys.exit(main())
