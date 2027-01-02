#!/usr/bin/env python3
"""(Stage 132) An experiment's pace held to its record (GAME_SPEC §3, Speed across the board; docs/TDD_132_SPEED.md).

    python3 tools/check_pace.py TOOL EXPERIMENT        a ctest entry each: `TOOL pace EXPERIMENT`, held to data/pace.json
    python3 tools/check_pace.py --record SURVEY...     data/pace.json from tools/pace_survey.py's JSON (a behaviour change)
    python3 tools/check_pace.py --update SURVEY...     (Stage 359) the same for the surveyed experiments alone, the
                                                       others kept (a merge's: tools/land.py records_remade)
    python3 tools/check_pace.py --self-test            the rule fires on a slower run
    python3 tools/check_pace.py --points               (Stage 820) every part's pace is of its golden record's points; no play
    python3 tools/check_pace.py TOOL EXPERIMENT --part K   (Stage 299) its play's part K, held to the record's part
    python3 tools/check_pace.py TOOL EXPERIMENT [--part K] --from FILE   (Stage 399) the run's JSON taken from FILE (chem_tool
                                                       verify --pace-out: the golden record's play, played once for
                                                       both); a CPU short alone is run once more by `TOOL pace`
    python3 tools/check_pace.py --record-parts RUN...      (Stage 299) the parts' steps into the record, from their
                                                       own runs (`chem_tool pace EXPERIMENT --part K`'s JSON)
    python3 tools/check_pace.py --hold TOOL [ID...]        (Stage 676) the instructions of every experiment the record says is
                                                       short (WORK_SHORT; or ID...), side by side, held to their ceilings
    python3 tools/check_pace.py --hold TOOL --arm [ID...]  (Stage 997) the same on GitHub's ARM runner, each count over its ratio
                                                       to the Mac's (tools/ci/pace_arm.json); one with no ratio is named, held to nothing
    python3 tools/check_pace.py --ratios ARM_SAID MAC_SAID ARM_COMPILER MAC_COMPILER   (Stage 997) that table written, from what
                                                       --hold printed on both machines at one commit
    python3 tools/check_pace.py --work TOOL [ID...] [--why TEXT]   (Stage 676, `make pace-work`) their ceilings written: lower
                                                       ones as they are, one over the margin only with TEXT, kept beside it
                                                       (Stage 1459) --whole: an experiment in parts whose play is another
                                                       than its record's, accepted dearer: its whole, then its parts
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

(Stage 676, docs/TDD_676_PACE_IN_INSTRUCTIONS.md) The cost is held by the instructions the samples retired where both the
run and the record have them (macOS counts them, lab/work.hpp): every sample's together ("work_all") and the dearest one's
("work_most"), at both caps, no more than a quarter over the record ("work_over"). They are the same within 0.3 % under
any load, so nothing is run twice, and the CPU's share, half a record, is held only where there is no count. A ceiling
only falls when a record is made again (`lowered`): a build over the margin is refused its new record until somebody says
why (--work --why), or a slow build would record its own slower ceiling.

(Stage 299) An experiment whose golden record is played in parts (bench/verify/parts.json: the strict play from its
record's points, which this play is too, digest for digest) is held part by part: each part's steps to the record's
own (its "parts", recorded from the parts' own runs: a part begun in a step's wait samples from where it begins), its
CPU to the whole's floor (each part's worst sample is no worse than the whole's). A part played from other points
than its record's (the golden record made again) fails until its parts are recorded again; --record drops them.
"""
import json
import os
import re
import subprocess
import sys
import tempfile
import time

PACE = 'data/pace.json'
TEN_X = 27.8  # lab seconds a CPU second: ten of the lab's in a host's 0.36 s of steps
HUNDRED_X = 277.8  # (Stage 157) and a hundred of them


def held(run, record, rules, top, label, owed=None):
	"""What of one cap's figures in RUN fall short of RECORD's: the steps over its margin, the CPU under its share; each
	a (kind, what) pair, the kind 'steps', 'cpu' or 'work'. (Stage 676) OWED, the cap's figures of a slowdown known: over the
	record's and within those is 'owed'. (Stage 1344) Steps as well, with no margin over those: they are counted, not timed."""
	out = []
	more = rules['steps_over']
	for key in ('all_steps', 'most_steps'):
		if run[key] > record[key] * (1.0 + more):
			if owed and run[key] <= owed.get(key, 0):
				out.append(('owed', f"{label}{key} {run[key]}, {run[key] / record[key]:.2f} of the record's {record[key]}, {owed[key]} owed"))
				continue
			out.append(('steps', f"{label}{key} {run[key]}, the record's {record[key]} and a {more:.0%} margin"))
	if counted(run, record):  # (Stage 676) the instructions in place of the CPU's share
		for key in WORK:
			if run[key] > record[key] * (1.0 + rules['work_over']):
				known = bool(owed) and run[key] <= owed.get(key, 0) * (1.0 + rules.get('owed_over', 0.05))
				out.append(('owed' if known else 'work', f"{label}{key} {run[key] / 1e9:.2f} G instructions, {run[key] / record[key]:.2f} of the "
					f"record's {record[key] / 1e9:.2f} G and a {rules['work_over']:.0%} margin ({run.get('work_at')})"))
		return out
	floor = rules['cpu_share'] * min(record['worst'], top)
	if run['worst'] < floor:
		out.append(('cpu', f"{label}the worst sample {run['worst']:.1f} lab s a CPU second ({run.get('at')}), under "
			f"{floor:.1f} (a share {rules['cpu_share']} of the record's {record['worst']:.1f}, or of {top})"))
	return out


def counted(run, record):
	"""(Stage 676) Whether both RUN and RECORD have their instructions."""
	return all(run.get(key) and record.get(key) for key in WORK)


# (Stage 1501, TDD 1501) a row within EDGE under its limit is listed "at the edge", with the stage that last owed it: q1523's
# alarm blamed Stage 1307 (+0.7 %) for `rates`, which Stage 591 had left a hair under its limit when its debt was paid
EDGE = 0.03


def last_owner(rec):
	"""(Stage 1501) The stage that owes REC's slowdown (its `owed`), or last owed it (`paid`, kept when the debt was paid):
	the first "Stage N" in its why, or None."""
	why = (rec.get('owed') or {}).get('why') or (rec.get('paid') or {}).get('why') or ''
	m = re.search(r'Stage (\d+)', why)
	return int(m.group(1)) if m else None


def edge(run, rec, rules):
	"""(Stage 1501) (of_limit, where) of RUN's dearest instructions over REC's limit (the record and its margin, or an owed
	cap's figures and theirs: what `held` fails beyond), where that is within EDGE under the limit; else None (a miss too)."""
	dearest, where = 0.0, None
	owed = rec.get('owed') or {}
	for cap in (None, 'x100'):
		r, b = (run, rec) if cap is None else (run.get('x100') or {}, rec.get('x100') or {})
		o = owed if cap is None else owed.get('x100') or {}
		if not counted(r, b):
			continue
		for key in WORK:
			limit = max(b[key] * (1.0 + rules.get('work_over', 0.25)), o.get(key, 0) * (1.0 + rules.get('owed_over', 0.05)))
			if r[key] / limit > dearest:
				dearest, where = r[key] / limit, key if cap is None else f'{cap} {key}'
	return (dearest, where) if 1.0 - EDGE < dearest <= 1.0 else None


def paid_from_history(rows, versions):
	"""(Stage 1501) ROWS (data/pace.json's experiments) with `paid` written where a row has neither `owed` nor `paid` and an
	older version had an `owed`: its newest why. VERSIONS: the file's older experiments, the newest first. The names given."""
	given = []
	for i, row in rows.items():
		if row.get('owed') or row.get('paid'):
			continue
		why = next((v[i]['owed']['why'] for v in versions if (v.get(i) or {}).get('owed', {}).get('why')), None)
		if why:
			row['paid'] = {'why': why}
			given.append(i)
	return given


def missed(i, m, rec):
	"""(Stage 1501) A miss's line for experiment I: M, and the stage that last owed REC's slowdown where one is known."""
	n = last_owner(rec)
	return f'{i}: {m}' + (f'; last owed by Stage {n}' if n is not None else '')


def lowered(new, old, over):
	"""(Stage 676) NEW (a cap's row of a record made again) with OLD's instructions where they are the fewer; the keys NEW
	is more than OVER over. A ceiling creeps up by no re-record, and a slow build does not record its own."""
	if not counted(new, old):
		if all(old.get(key) for key in WORK):  # (a run on a machine that counts none: the record's stay)
			new.update({key: old[key] for key in WORK})
		return []
	raised = [key for key in WORK if new[key] > old[key] * (1.0 + over)]
	for key in WORK:
		if key not in raised:
			new[key] = min(new[key], old[key])
	return raised


STEP_CAPS = ('all_steps', 'most_steps')


def owed_steps(cap, a, b, was, played, more, owed):
	"""(Stage 1344) One cap's steps against the old row's, for lowered_row: (the debt's figures, what is refused). A new
	row's own steps (A) are its record's, as ever, but where they are owed (WAS holds them, or OWED says so now) the old
	cap (B) stays and the figure goes beside it. PLAYED: a ceiling's run (write_work), whose caps no figure moves."""
	debt, out, at = {}, [], '' if cap is None else 'at 100x: '
	for key in STEP_CAPS:
		got, had = (a if played is None else played).get(key), b.get(key)
		if not got or not had or got <= had * (1.0 + more):
			continue
		if owed is None and key not in was:
			if played is not None:
				print(f"  !! {at}{key} {got}, the record's {had}: over its cap, which only OWED= lets by (Stage 1344)")
			continue
		if owed is None and got > was[key]:
			out.append(f"{at}{key} {got}, over the {was[key]} owed")
		if played is None:
			a[key] = had
		debt[key] = got if owed is not None else min(got, was[key])
	return debt, out


def owed_why(had, dear, owed):
	"""(Stage 1459) The words beside a row's debt DEAR: OWED, after the old debt's (HAD) where any figure of that is still
	owed: demo's steps, Speed's, lost their words to a new debt's (Pack, 2026-12-25). The same words are not said twice."""
	old = had.get('why', '')
	still = any(key in was and key in now for was, now in ((had, dear), (had.get('x100') or {}, dear.get('x100') or {})) for key in STEP_CAPS + WORK)
	if not owed or owed in old:
		return old
	return f'{old}; and {owed}' if old and still else owed


def debt_kept(had, dear):
	"""(Stage 1539; Chem, 2026-12-26) DEAR, a row's debt as a records run counts it, with the figures HAD as they were
	accepted: sulfate's 3.25 G, the x86 runner's (question 1427), became this Mac's 3.05 G when a train made its record
	again, and main then failed on the runner. Neither lower nor gone: only the machine that
	judges it says so (`paid_on`)."""
	out = {**dear, **{k: v for k, v in had.items() if k not in ('why', 'x100')}}
	at100 = {**(dear.get('x100') or {}), **(had.get('x100') or {})}
	return {**out, 'x100': at100} if at100 else out


def lowered_row(new, old, rules, why=None, owed=None, steps=None, pays=True):
	"""(Stage 676) An experiment's (or a part's) row NEW held to its OLD one by `lowered`, at both caps: what is over the
	margin, said, where nothing accepts it. WHY accepts it (the ceiling raised, WHY kept beside it: `work_why`). OWED (who
	made it so, who owes the fix) keeps the old ceiling and puts the figures beside it (`owed`), themselves a ceiling: a
	slowdown known grows no further unseen. A row with no figure over its margin loses its `owed`. (Stage 1344) STEPS: the
	run a ceiling is written from, its steps owed as its instructions are (`owed_steps`), never raised by WHY. (Stage 1539)
	PAYS: false leaves an old debt's figures as they were accepted (`debt_kept`): a records run, and pace-work with no PAID."""
	if not old:
		return []
	out, dear, had_owed = [], {}, old.get('owed') or {}
	over, none = rules.get('work_over', 0.25), not new.get('work_all')  # (none: a machine that counts none)
	if old.get('work_why'):
		new.setdefault('work_why', old['work_why'])
	for cap in (None, 'x100'):
		a, b = (new, old) if cap is None else (new.get(cap), old.get(cap))
		if a is None or not b:
			continue
		had = dict(a)
		was = had_owed if cap is None else had_owed.get(cap) or {}
		played = None if steps is None else steps if cap is None else steps.get(cap) or {}
		debt, refused = owed_steps(cap, a, b, was, played, rules.get('steps_over', 0.10), owed)
		out += refused
		if debt:
			dear.update(debt if cap is None else {cap: debt})
		raised = lowered(a, b, over)
		if raised and why:
			new['work_why'] = why
			continue
		for key in raised:
			a[key] = b[key]
			if owed is None and had[key] > was.get(key, 0) * (1.0 + rules.get('owed_over', 0.05)):
				out.append(f"{'' if cap is None else 'at 100x: '}{key} {had[key] / b[key]:.2f} of the record's")
		if raised:
			figures = {key: had[key] if owed is not None or key not in was else min(had[key], was[key]) for key in WORK}
			dear.update(figures if cap is None else {cap: {**debt, **figures}})
	if none:
		dear = had_owed
	elif had_owed and not (pays or why or owed):
		dear = debt_kept(had_owed, dear)
	if dear and (owed or had_owed):
		new['owed'] = {'why': owed_why(had_owed, dear, owed), **{k: v for k, v in dear.items() if k != 'why'}}
		new.pop('paid', None)
	elif had_owed.get('why'):
		new['paid'] = {'why': had_owed['why']}  # (Stage 1501) its debt paid: who owed it, kept
	elif old.get('paid'):
		new.setdefault('paid', old['paid'])
	return out


def misses(run, record, rules):
	"""What of RUN (chem_tool pace's JSON) falls short of RECORD (its data/pace.json row), by RULES, as (kind, what)
	pairs; [] when none."""
	if run.get('ended') != 'complete':
		return [('ended', f"the tutorial did not complete: {run.get('ended')}")]
	if record.get('points') and run.get('points') != record['points']:  # (Stage 299)
		return [('ended', f"played from other points than its record's ({run.get('points')}, recorded from "
			f"{record['points']}): the golden record was made again; make pace-parts")]
	owed = record.get('owed') or {}
	out = held(run, record, rules, TEN_X, '', owed)
	if 'x100' in record:  # (Stage 157) the same points at 100x's cap, held alike (the CPU to half of 277.8 at most)
		if 'x100' not in run:
			out.append(('ended', "at 100x's cap: no samples"))
		else:
			out += held(run['x100'], record['x100'], rules, HUNDRED_X, "at 100x's cap: ", owed.get('x100'))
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


def owed_said(found, experiment, record):
	"""(Stage 668, 676) FOUND without what RECORD's `owed` knows (a slowdown whose fix is owed: its instructions over the
	record's and no more than it already costs; the CPU's share where none are counted), each said on a line the gate prints
	again."""
	why = (record.get('owed') or {}).get('why')
	if not why:
		return found
	owed = record['owed']  # (Stage 1344) steps owed say nothing of the CPU's share
	known = ('cpu', 'owed') if any(k in cap for cap in (owed, owed.get('x100') or {}) for k in WORK) or not steps_owed(owed) else ('owed',)
	said = [m for kind, m in found if kind in known]
	if said:  # (one line an experiment: the figure furthest over)
		ratio = lambda m: float((re.search(r'([\d.]+) of the record', m) or [0, 0])[1])
		print(f'!! pace: {experiment}: known, {why}: {max(said, key=ratio)}' + (f' (and {len(said) - 1} more)' if len(said) > 1 else ''))
	return [(kind, m) for kind, m in found if kind not in known]


def steps_owed(owed):
	"""(Stage 1344) Whether OWED holds steps."""
	return any(key in cap for cap in (owed, owed.get('x100') or {}) for key in STEP_CAPS)


def judged(runs, record, rules, cpu='on'):
	"""(Stage 163) The misses that fail an entry, from RUNS (a callable giving chem_tool pace's JSON, or None when it
	gave none): the first run's; where they are the CPU's alone, the second run's, its own misses or none. (Stage 957)
	Not where CPU is 'off' (CHEM_PACE_CPU): the CPU's misses are notes there, and a second run would judge nothing more."""
	first = runs()
	if first is None:
		return None, [('ended', 'no result')]
	found = misses(first, record, rules)
	if not cpu_alone(found) or cpu == 'off':
		return first, found
	for _, m in found:
		print(f'  (the CPU alone, run once more: {m})')
	second = runs()
	if second is None:
		return first, [('ended', 'no result from the second run')]
	return second, misses(second, record, rules)


# (Stage 1109) one build's instructions are not one number: `pace mountain` on main's f294065b4 read work_most 1.234 to 1.261
# of its record in six runs, its limit 1.25. What the machine adds to a run whose steps are its own is never negative, so a
# figure over its limit by no more than NEAR is played again, RUNS_MOST runs in all, and the least is held. The limit stands
NEAR = 0.05
RUNS_MOST = 3


def near(run, record, rules):
	"""(Stage 1109) Whether RUN is over RECORD's instructions at a cap, and nowhere by more than NEAR past the limit."""
	if record.get('points') and run.get('points') != record['points']:
		return False  # (played from other points: not compared at all)
	over = [run_[key] / (rec[key] * (1.0 + rules.get('work_over', 0.25))) for run_, rec in ((run, record), (run.get('x100') or {}, record.get('x100') or {}))
		if counted(run_, rec) for key in WORK]
	return max(over, default=0.0) > 1.0 and max(over) <= 1.0 + NEAR


def least(run, again, record, rules):
	"""(Stage 1109) RUN with each figure over RECORD's limit the fewer of its own and AGAIN's, a run of the same build: the same
	steps, else RUN as it is. A figure within its limit stays the first run's: more runs lower no ceiling (Flow)."""
	caps = [(run, again)] + ([(run['x100'], again.get('x100') or {})] if again and run.get('x100') else [])
	if not again or again.get('ended', 'complete') != run.get('ended', 'complete') or any(a.get(k) != b.get(k) for a, b in caps for k in STEPS) \
			or not all(counted(a, b) for a, b in caps):
		return run
	most = 1.0 + rules.get('work_over', 0.25)
	fewer = lambda a, b, rec: {**a, **{k: min(a[k], b[k]) for k in WORK if counted(a, rec) and a[k] > rec[k] * most}}
	return {**fewer(run, again, record), **({'x100': fewer(run['x100'], again['x100'], record.get('x100') or {})} if run.get('x100') else {})}


def played_least(run, record, rules, again, name):
	"""(Stage 1109) RUN, played again (AGAIN(), a run or None) while it is `near`: the least of RUNS_MOST at most, said."""
	first, times = run, 1
	while times < RUNS_MOST and near(run, record, rules):
		run, times = least(run, again(), record, rules), times + 1
	if times > 1:
		ratio = lambda r: max(r_[k] / b[k] for r_, b in ((r, record), (r.get('x100') or {}, record.get('x100') or {})) if counted(r_, b) for k in WORK)
		print(f"check_pace: {name}: {ratio(first):.3f} of its record, just over: played {times} times, the least {ratio(run):.3f}")
	return run


def part_record(record, k):
	"""(Stage 299) The record a part is held to: its own steps (the record's "parts"), the whole's CPU floor."""
	parts = record.get('parts') or []
	if k < 0 or k >= len(parts):
		return None
	out = {**{key: parts[k][key] for key in STEPS + WORK if key in parts[k]}, 'worst': record['worst'], 'points': parts[k].get('points')}
	if parts[k].get('owed'):
		out['owed'] = parts[k]['owed']
	if 'x100' in record and 'x100' in parts[k]:
		out['x100'] = {**{key: parts[k]['x100'][key] for key in STEPS + WORK if key in parts[k]['x100']}, 'worst': record['x100']['worst']}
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
		if given is not None:  # (Stage 957) the second of a verify-played pace is that play again: `pace` stops a step's
			# wait at WAIT_MOST_S (20 000 lab seconds), and the longest waits are paced from their golden play (Stage 923)
			with tempfile.TemporaryDirectory() as d:
				out = os.path.join(d, 'pace.json')
				subprocess.run([tool, 'verify', experiment, '--catalogue', 'data/experiments.json', '--check', 'bench/verify',
					'--pace-out', out] + ([] if part is None else ['--part', str(part)]), capture_output=True, text=True)
				try:
					return json.load(open(out))
				except (OSError, ValueError) as e:
					print(f'check_pace: {experiment}: no result from its play again ({e})')
					return None
		done = subprocess.run([tool, 'pace', experiment] + ([] if part is None else ['--part', str(part)]),
			capture_output=True, text=True)
		lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
		if not lines:
			print(f'check_pace: {experiment}: no result\n{done.stdout[-2000:]}\n{done.stderr[-2000:]}')
			return None
		return json.loads(lines[-1])

	cpu = os.environ.get('CHEM_PACE_CPU', 'on')
	run, found = judged(runs, held_to, pace['rules'], cpu)
	found = owed_said(cpu_noted(found, cpu), experiment, held_to)
	if run is not None:
		print(f"{experiment}{'' if part is None else f' part {part}'}: {run.get('all_steps')} steps in {run.get('samples')} samples (the most "
			f"{run.get('most_steps')}), the worst {run.get('worst', 0):.1f} lab s a CPU second "
			f"({run.get('worst_speed', 0):.1f}x) at {run.get('at')}")
	for _, m in found:
		print(f'  !! {m}')
	return 1 if found else 0


STEPS = ('all_steps', 'most_steps', 'samples')
WORK = ('work_all', 'work_most')  # (Stage 676) instructions: every sample's, the dearest one's
# (Stage 676) the experiments --hold leaves out unless named, each over 30 s of a core (its samples' instructions do not
# say how long it plays between them: battery's are few, its run 52 s): the other 59 take 365 s, a minute on six cores
WORK_LONG = ('activity_series', 'ammine', 'battery', 'crystal_violet', 'dumas', 'electroplating', 'gravimetric',
	'hydrogen_volume', 'iodine_clock', 'ksp', 'rates')
# (Stage 1181; Watch, Flow) the four longest waits: `pace` ends a step's wait at WAIT_MOST_S (TDD 923), so they are played as
# their records were made, by `verify --modes strict --pace-out` (its strict run takes pace's samples), with the long ones:
# once a day on main (tools/pace_daily.py), not in a land's hold (some 20 CPU-minutes between them)
WAITS_LONGEST = ('ethanol_rises', 'isopycnic', 'sedimentation_equilibrium', 'spin_a_solution')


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
			if all(p.get(key) for p in parts for key in WORK):  # (Stage 676) the most of the surveys'
				fig.update({key: max(p[key] for p in parts) for key in WORK})
			if cap is None:
				row.update(fig)
			else:
				row[cap] = fig
		else:
			out[i] = row
	return out, refused


REFUSED = ("check_pace: !! {0}: dearer than its record: {1}. Make it cheaper; a slower pace is the user's alone "
	"to accept (ask the inbox): then make pace-work ONLY={0} WHY='Stage N: ... (the user, DATE)'")


def parts_within(parts, before):
	"""(Stage 1938) For each of PARTS, which of BEFORE's (another cut of the same play) it lies within, by their samples; None:
	none. Its ceilings are an upper limit for it then; one that lies across a border of theirs is held by the whole's alone."""
	def spans(of):
		at, out = 0, []
		for p in of:
			out.append((at, at + p.get('samples', 0)))
			at += p.get('samples', 0)
		return out
	now, was = spans(parts), spans(before)
	# (the last reaches the play's end in both, whatever few samples the play gained or lost)
	return [next((j for j, (c, d) in enumerate(was) if c <= a and (b <= d or k == len(now) - 1 and j == len(was) - 1)), None)
		for k, (a, b) in enumerate(now)]


def debts_over_cut(name, parts, before, rules):
	"""(Stage 1938) PARTS, made on another cut than BEFORE: each that lies within an old part that owes keeps that one's ceilings,
	its own figures what is owed, and its why. Before, a play cut anew lost every part's debt: alum's last part, 155 steps in a
	sample to reach, stood at 1691 as if that were its goal. What is said of those that do not."""
	said, within = [], parts_within(parts, before)
	for k, j in enumerate(within):
		owes = before[j].get('owed') if j is not None else None
		if owes:
			lowered_row(parts[k], {x: v for x, v in before[j].items() if x not in ('owed', 'paid')}, rules, owed=owes['why'])
			said.append(f"{name} part {k}: still owed on the new cut" if parts[k].get('owed') else f"{name} part {k}: no longer over what part {j} of the old cut was held to")
	for j, p in enumerate(before):
		if p.get('owed') and j not in within:
			said.append(f"{name}: part {j} of the old cut owed, and no part of the new one lies within it: held by the whole's alone ({p['owed']['why'][:120]})")
	return said


def parts_runs(run_paths):
	"""(Stage 299) The parts' runs of RUN_PATHS (chem_tool pace --part's JSON): {id: {part: run}}."""
	runs = {}
	for path in run_paths:
		for line in open(path):
			if line.startswith('{'):
				run = json.loads(line)
				if 'part' in run:
					runs.setdefault(run.get('id'), {})[run['part']] = run
	return runs


def part_row(r):
	"""(Stage 299) A part's row of data/pace.json from its run R."""
	q = {key: r[key] for key in STEPS + WORK if key in r}
	if 'x100' in r:
		q['x100'] = {key: r['x100'][key] for key in STEPS + WORK if key in r['x100']}
	q['points'] = r.get('points')
	return q


def uncovered(golden, record):
	"""(Stage 921, Watch 2026-12-23) The experiments with a golden record but no pace record and no written reason (the
	record's "unpaced": id -> why): 28 had none, so nobody saw them grow slower, as battery did unseen for five hours."""
	paced, unpaced = record.get('experiments', {}), record.get('unpaced', {})
	return [i for i in golden if i not in paced and not str(unpaced.get(i, '')).strip()]


def main_own(part, mains, was, over):
	"""(Stage 873, the inbox's A on q495) Whether PART (a merge's part's row, over its record's WAS) is main's own
	failure and no more: MAINS (main's tip's row of that part, played the same way) is over WAS too, and PART is over
	MAINS by no more than OVER (the record's own margin), at both caps. A merge is then blamed only for what it adds."""
	if not mains:
		return False
	worse, main_over = False, False
	for cap in (None, 'x100'):
		a, m, b = (part, mains, was) if cap is None else (part.get(cap), mains.get(cap), was.get(cap))
		if a is None or not b:
			continue
		if not m or not counted(a, m):
			return False
		worse = worse or bool(lowered(dict(a), dict(m), over))
		main_over = main_over or bool(lowered(dict(m), dict(b), over))
	return main_over and not worse


def recut_over(part, mains, over):
	"""(Stage 940; the user's re-cut rule, inbox q529) PART's figures (a re-cut part, played on the merged build) more
	than OVER above MAINS' (main's build, on the same cut), at both caps: what is over, said; None where main's are not
	known (refused: the rule holds a re-cut to main's on that cut)."""
	if not mains:
		return None
	out = []
	for cap in (None, 'x100'):
		a, m = (part, mains) if cap is None else (part.get(cap), mains.get(cap))
		if a is None:
			continue
		if not m:
			return None
		for key in STEPS + WORK:
			if a.get(key) and m.get(key) and a[key] > m[key] * (1.0 + over):
				out.append(f"{'' if cap is None else 'at 100x: '}{key} {a[key] / m[key]:.2f} of main's")
	return out


SAME_PLAY = 0.02  # (Stage 1910; the inbox, q2356, set before any figure) a resumed part is the whole play's where its lab seconds and steps are within this


def whole_where_apart(resumed, whole):
	"""(Stage 1910; the inbox, q2356) One build's RESUMED parts ({part: run}) against its own WHOLE play split at the same
	cut: a part whose lab seconds or steps are more than SAME_PLAY apart was not resumed as this build plays it (a point of
	another build's, with what this one does not know in it), so its figures are the whole play's. Both ways: also where
	those are the worse for who asks. ({part: run}, [said]); a part with no such figure on a side counts as apart; None
	where the whole play did not end or has other parts."""
	if sorted(resumed) != sorted(whole) or any(r.get('ended') != 'complete' for r in whole.values()):
		return None
	out, said = {}, []
	for k in sorted(resumed):
		r, w = resumed[k], whole[k]
		apart = [key for key in ('lab_s', 'lab_steps') if r.get(key) is None or w.get(key) is None or abs(r[key] - w[key]) > SAME_PLAY * abs(w[key])]
		out[k] = {**w} if apart else r
		if apart:
			tell = lambda q: f"{q['lab_s']:.0f} s in {q['lab_steps']} steps" if q.get('lab_s') is not None and q.get('lab_steps') is not None else 'not said'
			said.append(f"part {k} is the whole play's (resumed {tell(r)}, whole {tell(w)})")
	return out, said


def record_parts(run_paths, why=None, owed=None, beside=None, recut=None, paid=(), whole=None):
	"""(Stage 299) Each experiment's parts' steps into data/pace.json, from its parts' own runs (every part, each once;
	their CPU is held to the whole's), with the points they were played from. (Stage 873) BESIDE: main's tip's part
	rows ({id: [row]}): a part over its record's where main's is too, and the part no more than the margin over main's,
	is main's own failure: said (`main's own:`), the record's ceiling kept (no slower figure written), not refused.
	(Stage 1910) WHOLE: this build's whole play split at the cut ({id: {part: run}}), for a re-cut: whole_where_apart."""
	pace = json.load(open(PACE))
	runs = parts_runs(run_paths)
	bad = 0
	for i, got in sorted(runs.items()):
		kept = pace['experiments'].get(i)
		n = next(iter(got.values())).get('parts_of', 0)
		if kept is None or sorted(got) != list(range(n)) or any(r.get('ended') != 'complete' for r in got.values()):
			print(f"check_pace: !! {i}: no record, or not every part of {n} complete: {sorted(got)}")
			bad += 1
			continue
		missed = [k for k in range(n) if got[k].get('missed_end')]
		if missed:  # (Stage 1300) its cost is of another stretch than the points say (946, 1280: read as a part 3 times as dear)
			print(f"check_pace: !! {i}: part {', '.join(map(str, missed))} never stood on the point it ends at: not recorded. The points are not "
				  f"this build's (make verify-record ONLY={i}, then pace-parts), or a play resumed from a point is not the whole play")
			bad += 1
			continue
		own = []  # (Stage 1910) the parts of this build's taken from its whole play, said
		if whole is not None:
			same = whole_where_apart(got, whole.get(i) or {})
			if same is None:
				print(f"check_pace: !! {i}: its whole play, split at the cut, did not end: a resumed part is held to nothing: not recorded")
				bad += 1
				continue
			got, own = same
			for m in own:
				print(f"check_pace: {i}: this build's {m}")
		parts = [part_row(got[k]) for k in range(n)]
		apart = parts_sum_apart(kept, parts)
		if apart:  # (Stage 1300)
			print(f"check_pace: !! {i}: {apart}: not recorded")
			bad += 1
			continue
		was = kept.get('parts') or []
		if recut is not None:  # (Stage 940) a re-cut: its ceilings made again, held to main's build on this cut
			mains = recut.get(i) or []
			over, said = [], []
			for k in range(n):
				got_over = recut_over(parts[k], mains[k] if k < len(mains) else None, pace['rules'].get('work_over', 0.25))
				if got_over is None:
					said.append(f'part {k}: main\'s figures on this cut not had')
				over += [f'part {k}: {m}' for m in got_over or []]
			if said or over or not why:
				print(f"check_pace: !! {i}: re-cut not recorded: " + '; '.join(said + over + ([] if why else ["no WHY (the user's words)"]))
					  + f" (held to main's build on the same cut, {pace['rules'].get('work_over', 0.25):.0%} at most)")
				bad += 1
				continue
			told = [f"this build's {m}" for m in own] + [f"main's {m['whole']}" for m in mains if m.get('whole')]  # (Stage 1910)
			for part in parts:
				part['work_why'] = why + (f" (Stage 1910: {'; '.join(told)})" if told else '')
			kept['parts'] = parts
			print(f"check_pace: {i}: re-cut, {n} parts made again within main's on this cut: their steps "
				  f"{[p['all_steps'] for p in parts]} (the whole's {kept['all_steps']}; judged by it)")
			continue
		if len(was) == n:  # (Stage 676) a part's ceiling as an experiment's
			mains = (beside or {}).get(i) or []
			over = []
			for k in range(n):
				as_played = json.loads(json.dumps(parts[k]))
				said = lowered_row(parts[k], was[k], pace['rules'], why, owed, pays=f'{i}:{k}' in paid)
				if said and k < len(mains) and main_own(as_played, mains[k], was[k], pace['rules'].get('work_over', 0.25)):
					print(f"check_pace: main's own: {i} part {k}: {'; '.join(said)} (main's tip's as dear, within its margin)")
					continue
				over += [f'part {k}: {m}' for m in said]
			if over:
				print(REFUSED.format(i, '; '.join(over)))
				bad += 1
				continue
		elif kept.get('parts_before'):  # (Stage 1938)
			for m in debts_over_cut(i, parts, kept['parts_before'], pace['rules']):
				print(f"check_pace: {m}")
		kept['parts'] = parts
		kept.pop('parts_before', None)
		print(f"check_pace: {i}: {n} parts recorded, their steps {[p['all_steps'] for p in parts]} (the whole's {kept['all_steps']})")
	if bad:
		return 1
	json.dump(pace, open(PACE, 'w'), indent='\t')
	open(PACE, 'a').write('\n')
	return 0


def whole_play(tool, i, out):
	"""(Stage 1910) I's whole play by TOOL, split at the cut, begun in OUT: its process and its path."""
	path = os.path.join(out, f'{i}.whole.json')
	return subprocess.Popen([tool, 'pace', i, '--split'], stdout=open(path, 'w'), stderr=open(path + '.err', 'w')), path


def parts_figures(tool, ids, whole=False):
	"""(Stage 873) IDS' parts played by TOOL as make_parts plays them, nothing written: {id: [row]} (None: one failed).
	(Stage 1910) WHOLE: the cut is another build's: TOOL's whole play beside them, a part it does not resume as it plays it
	taken from there (whole_where_apart), its row's 'whole' saying so."""
	import tempfile
	parted = json.load(open(os.path.join('bench', 'verify', 'parts.json')))
	out, runs = tempfile.mkdtemp(prefix='pace_figures.'), []
	for i in ids:
		for k in range(parted.get(i, 1) if parted.get(i, 1) > 1 else 0):
			path = os.path.join(out, f'{i}.{k}.json')
			runs.append((path, subprocess.Popen([tool, 'pace', i, '--part', str(k)], stdout=open(path, 'w'), stderr=open(path + '.err', 'w'))))
	wholes = {i: whole_play(tool, i, out) for i in ids if parted.get(i, 1) > 1} if whole else {}
	codes = [p.wait() for _, p in runs]
	for p, _ in wholes.values():
		p.wait()
	paths = [path for path, _ in runs]
	failed = sorted({os.path.basename(path).rsplit('.', 2)[0] for (path, _), code in zip(runs, codes) if code})
	for i in failed:  # (Stage 975; inbox q663) a cut this build cannot resume (a stage that added a saved field): the
		# whole experiment played once, its samples split at the cut (pace --split), else what each part said (Stage 970)
		path = os.path.join(out, f'{i}.split.json')
		code = subprocess.run([tool, 'pace', i, '--split'], stdout=open(path, 'w'), stderr=open(path + '.err', 'w')).returncode
		if code == 0:
			print(f"check_pace: {i}: its parts not resumed by this build; the whole played, split at the cut", file=sys.stderr)
			paths = [q for q in paths if not os.path.basename(q).startswith(i + '.')] + [path]
			continue
		for (q, _), c in zip(runs, codes):
			if c and os.path.basename(q).startswith(i + '.'):
				said = open(q + '.err').read().strip().splitlines()[-3:]
				print(f"check_pace: !! {os.path.basename(q)[:-5]} exited {c}: {' | '.join(said) or 'nothing said'}", file=sys.stderr)
		said = open(path + '.err').read().strip().splitlines()[-3:]
		print(f"check_pace: !! {i} --split exited {code}: {' | '.join(said) or 'nothing said'}", file=sys.stderr)
		return None
	got = parts_runs(paths)
	rows = {}
	for i, r in got.items():
		said = []
		if i in wholes and i not in failed:
			same = whole_where_apart(r, parts_runs([wholes[i][1]]).get(i) or {})
			if same is None:
				print(f"check_pace: !! {i}: its whole play, split at the cut, did not end: its resumed parts are held to nothing", file=sys.stderr)
				return None
			r, said = same
		rows[i] = [part_row(r[k]) for k in sorted(r)]
		for m in said:
			print(f"check_pace: {i}: {m}", file=sys.stderr)
			rows[i][int(m.split()[1])]['whole'] = m
	return rows


def make_parts(tool, ids=None, why=None, owed=None, beside=None, recut=None, paid=()):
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
	wholes = {i: whole_play(tool, i, out) for i in ids if parted.get(i, 1) > 1} if recut is not None else {}  # (Stage 1910)
	failed = [name for name, p in runs if p.wait() != 0]
	for p, _ in wholes.values():
		p.wait()
	if failed:
		print(f"check_pace: !! failed: {', '.join(failed)} (their output: {out})")
		return 1
	whole = {i: parts_runs([path]).get(i) or {} for i, (_, path) in wholes.items()} if recut is not None else None
	return record_parts(paths, why, owed, beside, recut, paid, whole) if paths else 0


def record(survey_paths, update=False, beside=None, again=None, why=None, owed=None):
	"""data/pace.json's experiments from the surveys; (Stage 359) UPDATE: those surveyed alone, the others kept.
	(Stage 974) BESIDE: main's tip's survey of those over their records (a train's, tools/train.py main_floors): one
	over its record where main's is as dear (873's main_own, the record's own margin) is main's own: said, its old
	ceiling kept (lowered_row's), not refused; one worse than main's by more than the margin refused as before.
	(Stage 1109) AGAIN(id): the same build's run once more, for one just over (played_least).
	(Stage 1459) WHY or OWED: a slower play accepted, as `lowered_row` writes it, the old parts kept beside the row until
	make_parts has held the new ones to their ceilings (whole_again)."""
	surveys = [json.load(open(p)) for p in survey_paths]
	experiments, refused = recorded(surveys)
	if refused:
		for r in refused:
			print(f'check_pace: !! {r}')
		print(f'check_pace: nothing recorded: the steps are the run\'s own and must be the same in every survey')
		return 1
	pace = json.load(open(PACE)) if os_exists(PACE) else {}
	for i, row in pace.get('experiments', {}).items():  # (Stage 299)
		if row.get('parts') and i in experiments and (why or owed):  # (Stage 1459)
			experiments[i]['parts'] = row['parts']
		elif (row.get('parts') or row.get('parts_before')) and i in experiments:  # (Stage 1938: their ceilings and debts go with the next)
			experiments[i]['parts_before'] = row.get('parts') or row['parts_before']
			print(f"check_pace: {i}: its parts' record dropped (their steps the old record's): make pace-parts")
	for i in experiments if again else ():  # (Stage 1109)
		experiments[i] = played_least(experiments[i], pace.get('experiments', {}).get(i) or {}, pace.get('rules', {}), lambda: again(i), i)
	mains = recorded([json.load(open(beside))])[0] if beside else {}
	margin = pace.get('rules', {}).get('work_over', 0.25)
	own = {i for i, row in experiments.items() if i in mains and main_own(row, mains[i], pace.get('experiments', {}).get(i) or {}, margin)}
	over = {i: lowered_row(row, pace.get('experiments', {}).get(i), pace.get('rules', {}), why, owed, pays=False)
		for i, row in experiments.items()}  # (Stage 676; 1539: a records run pays no debt)
	for i, row in experiments.items() if owed else ():  # (Stage 1459) the CPU's floor stays with the ceilings
		old = pace.get('experiments', {}).get(i) or {}
		for a, b in ((row, old), (row.get('x100') or {}, old.get('x100') or {})):
			if 'worst' in a and 'worst' in b:
				a['worst'] = max(a['worst'], b['worst'])
	for i in sorted(own):  # (Stage 974) the figures first, then why it is let through
		if over[i]:
			print(f"check_pace: main's own: {i}: {'; '.join(over[i])} (main's tip as dear, within the margin): its ceiling kept")
			over[i] = []
	if any(over.values()):
		for i, m in over.items():
			if m:
				print(REFUSED.format(i, '; '.join(m)))
		return 1
	if update:
		experiments = dict(sorted({**pace.get('experiments', {}), **experiments}.items()))
	out = {
		'about': pace.get('about', "Stage 132: each experiment's pace, held by tools/check_pace.py (a ctest entry each)"),
		'rules': pace.get('rules', {'steps_over': 0.10, 'cpu_share': 0.5, 'work_over': 0.25, 'owed_over': 0.05}),
		'experiments': experiments,
	}
	unpaced = {i: why for i, why in pace.get('unpaced', {}).items() if i not in experiments}  # (Stage 923) kept, less the recorded
	if unpaced:
		out['unpaced'] = unpaced
	json.dump(out, open(PACE, 'w'), indent='\t')
	open(PACE, 'a').write('\n')
	print(f"check_pace: {len(experiments)} experiments recorded in {PACE}, the CPU the slowest of {len(surveys)} "
		f"survey{'s' if len(surveys) != 1 else ''}")
	return 0


# (Stage 1159, docs/TDD_1159_HOLD_SLOTS.md; the inbox, 2026-12-24) a hold takes the slots its longest experiment leaves
# busy: the lands' holds took 44.9 of their 48 slot-hours counting (the build 2.6), each on five slots, and on main's
# build of 05:51 one experiment (triiodide, 263 s) was the whole hold's 263 s while the other 84 took 801 s between four:
# on four slots, by the dearest first, the same 266 s. Each experiment's seconds are kept as played (this Mac's); a hold
# takes the fewest slots whose dearest-first wall is within SLOTS_SAME of the full width's, every experiment known; the
# full width where one is not. What is held, and to what, is as before. PACE_SLOTS_FIT=0: the full width, as before
SLOTS_FIT = os.environ.get('PACE_SLOTS_FIT', '1')
SLOTS_SAME = 1.05
TIMES = os.environ.get('PACE_TIMES') or os.path.expanduser('~/Library/Caches/chem-game-v2/pace/hold_times.json')


def times_read(path=None):
	try:
		with open(path or TIMES) as f:
			got = json.load(f)
		return got if isinstance(got, dict) else {}
	except (OSError, ValueError):
		return {}


def times_kept(seconds, path=None):
	"""(Stage 1159) SECONDS ({id: seconds}) kept over those known."""
	path = path or TIMES
	try:
		os.makedirs(os.path.dirname(path), exist_ok=True)
		got = {**times_read(path), **{i: round(s, 1) for i, s in seconds.items()}}
		with open(path + '.tmp', 'w') as f:
			json.dump(got, f, indent=1, sort_keys=True)
		os.replace(path + '.tmp', path)
	except OSError:
		pass


def dearest_first(seconds, k):
	"""(Stage 1159) The wall of SECONDS played on K slots, the dearest first (as `played` hands them out)."""
	import heapq
	at = [0.0] * max(1, k)
	for s in sorted(seconds, reverse=True):
		heapq.heappush(at, heapq.heappop(at) + s)
	return max(at)


def slots_for(ids, most, times=None):
	"""(Stage 1159) The slots a hold of IDS needs: the fewest whose dearest-first wall is within SLOTS_SAME of MOST's,
	every one's seconds known; MOST where one is not (or off)."""
	times = times_read() if times is None else times
	if SLOTS_FIT == '0' or most <= 1 or not ids or any(i not in times for i in ids):
		return most
	seconds = [float(times[i]) for i in ids]
	full = dearest_first(seconds, most)
	return next(k for k in range(1, most + 1) if dearest_first(seconds, k) <= full * SLOTS_SAME + 1.0)


def played(tool, ids, jobs):
	"""(Stage 676) IDS played by `TOOL pace` side by side: {id: its JSON, or None}. (Stage 678) `alum:2`: its part 2.
	(Stage 1159) Each one's seconds kept for the next hold's slots."""
	import concurrent.futures
	seconds = {}

	def one(i):
		name, _, k = i.partition(':')
		t0 = time.time()
		if name in WAITS_LONGEST and not k:  # (Stage 1181) as its record was made: the strict run's samples, from its file
			import tempfile
			with tempfile.TemporaryDirectory() as d:
				out = os.path.join(d, 'pace.json')
				subprocess.run([tool, 'verify', name, '--modes', 'strict', '--pace-out', out], capture_output=True, text=True)
				seconds[i] = time.time() - t0
				lines = [l for l in open(out).read().splitlines() if l.startswith('{')] if os.path.exists(out) else []
			return json.loads(lines[-1]) if lines else None
		done = subprocess.run([tool, 'pace', name] + (['--part', k] if k else []), capture_output=True, text=True)
		seconds[i] = time.time() - t0
		lines = [l for l in done.stdout.splitlines() if l.startswith('{')]
		return json.loads(lines[-1]) if lines else None
	with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
		got = dict(zip(ids, pool.map(one, ids)))
	if jobs > 1:  # (a hold's or a record's, side by side as a hold plays them)
		times_kept(seconds)
	return got


def shorts(experiments):
	"""(Stage 676) The experiments --hold plays, the dearest first: a ceiling recorded, not in parts, not of WORK_LONG."""
	at = {i: r['work_all'] for i, r in experiments.items() if r.get('work_all') and not r.get('parts') and i not in WORK_LONG + WAITS_LONGEST}
	return sorted(at, key=lambda i: -at[i])


def longs(experiments):
	"""(Stage 678) What --hold leaves out unless named: the long experiments, and each part of those in parts, the dearest first."""
	at = {i: experiments[i]['work_all'] for i in WORK_LONG + WAITS_LONGEST if experiments.get(i, {}).get('work_all') and not experiments[i].get('parts')}
	at.update({f'{i}:{k}': p['work_all'] for i, r in experiments.items() for k, p in enumerate(r.get('parts') or []) if p.get('work_all')})
	return sorted(at, key=lambda i: -at[i])


def row_of(experiments, i):
	"""(Stage 678) What I (`alum`, or `alum:2`, a part) is held to."""
	name, _, k = i.partition(':')
	row = experiments.get(name, {})
	return (part_record(row, int(k)) or {}) if k else row


ARM = 'tools/ci/pace_arm.json'  # (Stage 997) what GitHub's ARM runners count of what the Mac does, an experiment each


def figures_row(run):
	"""(Stage 991) RUN's instructions in one flat row: at the 10x cap, and at 100x's (`x100_`)."""
	return {**{k: run[k] for k in WORK}, **{f'x100_{k}': run['x100'][k] for k in WORK if run.get('x100', {}).get(k)}}


def as_the_mac(run, ratio):
	"""(Stage 997) RUN, counted on another processor, as the Mac would count it: each count over its RATIO (`ARM`'s row of the
	experiment, figures_row's keys). None where a count has no ratio: it is held to nothing, and said."""
	row = figures_row(run)
	if not ratio or any(not ratio.get(k) for k in row):
		return None
	out = {**run, **{k: run[k] / ratio[k] for k in WORK}}
	if any(k.startswith('x100_') for k in row):
		out['x100'] = {**run['x100'], **{k: run['x100'][k] / ratio[f'x100_{k}'] for k in WORK if f'x100_{k}' in row}}
	return out


def figures_as_the_mac(row, ratio):
	"""(Stage 1118) A `figures` row counted on another processor, each count over its RATIO, as as_the_mac does a run."""
	return {k: v / ratio[k] if k != 'of_record' and (ratio or {}).get(k) else v for k, v in row.items()}


def ratios_of(there, here):
	"""(Stage 997) The ratio of every count of THERE (the ARM runner's figures) to HERE's (the Mac's, the same commit)."""
	return {i: {k: round(v / here[i][k], 4) for k, v in row.items() if k != 'of_record' and here[i].get(k)}
		for i, row in sorted(there.items()) if i in here}


def beside_main(rec, mains, rules):
	"""(Stage 1074) REC as a hold beside main's own figures reads it: where MAINS (that experiment's in a hold's `figures`
	line, played on the main the branch has merged) is over REC's margin, that figure is a slowdown known, as an `owed`
	one is: held to it and `owed_over` (5 %), so what the branch adds past that still fails. REC itself where main holds."""
	was = rec.get('owed') or {}
	over = lambda key, cap: (mains or {}).get(cap + key) or 0
	base = lambda key, cap: (rec if not cap else rec.get('x100') or {}).get(key) or 0
	new = {}
	for cap in ('', 'x100_'):
		row = dict((was if not cap else was.get('x100')) or {})
		for key in WORK:
			if base(key, cap) and over(key, cap) > base(key, cap) * (1.0 + rules['work_over']):
				row[key] = max(row.get(key) or 0, over(key, cap))
				new[cap + key] = row[key]
		was = {**was, **row} if not cap else {**was, 'x100': row}
	return {**rec, 'owed': {**was, 'why': was.get('why') or "main's own"}} if new else rec


NEAR = 0.02  # (Stage 1323) an ARM count turned into the Mac's is that far off at most, 95 in 100 within 1.27 % (docs/TDD_1317)


def near_ceiling(run, rec, rules, within=NEAR):
	"""(Stage 1323; the inbox, q-Gate-1317b) Whether RUN's instructions are so close to REC's ceiling, over or under, that a
	count WITHIN of them would be judged otherwise: such a one is the Mac's own to judge."""
	def dear(k):
		as_if = {**run, **{q: run[q] * k for q in WORK if run.get(q)}}
		if run.get('x100'):
			as_if['x100'] = {**run['x100'], **{q: run['x100'][q] * k for q in WORK if run['x100'].get(q)}}
		return any(kind == 'work' for kind, _ in misses(as_if, rec, rules))
	return dear(1.0 + within) and not dear(1.0 - within)


def hold(tool, ids=None, jobs=6, runs=None, beside=None, ratios=None):
	"""(Stage 676) The instructions of IDS' samples (every short experiment's by default) held to the record: 1 where one is
	over, 0 with none (or none counted: said). (Stage 1074) BESIDE: {"sha", "said", "figures"} of main's own hold on the main
	the branch has merged (tools/land.py main_pace): an experiment over its record is let through, said, where main is."""
	pace = json.load(open(PACE))
	mains = (beside or {}).get('figures') or {}
	if ratios is not None:  # (Stage 1118) main's, counted on this processor as the branch's are
		mains = {i: figures_as_the_mac(row, ratios.get(i)) for i, row in mains.items()}
	asked = list(ids or [])
	ids = longs(pace['experiments']) if ids == ['long'] else ids or shorts(pace['experiments'])
	got = (runs or played)(tool, ids, jobs)
	bad, seen, unseen = 0, 0, 0
	unrated, dearer = [], []
	arm = {'counted': [], 'near': [], 'mains': []}  # (Stage 1323) what a hold on ARM judged, for the ask and the land
	figures = {}  # (Stage 991) every experiment's instructions as played, for main's holds to keep beside the tip
	steps = {}  # (Stage 1344) and its steps: [in all, at most in a sample] at the ordinary cap and at 100x
	edges = {}  # (Stage 1501) the rows within EDGE under their limit: {id: {of_limit, at, owed_by}}
	ended = []  # (Stage 1159; Watch) those that did not complete under `pace` (TDD 923): named in the last line, not passed quietly
	for i in ids:
		run, rec = got.get(i), row_of(pace['experiments'], i)
		if run is None or run.get('ended') != 'complete' or not counted(run, rec):
			if run is None or run.get('ended') != 'complete':
				ended.append(i)
			continue  # (an experiment that does not complete is its golden record's failure; no count here: nothing held)
		counts = figures_row(run)  # (as counted, for `--ratios`)
		if ratios is not None:
			run = as_the_mac(run, ratios.get(i))
			if run is None:
				unrated.append(i)
				figures[i] = counts
				continue
		else:
			run = played_least(run, rec, pace['rules'], lambda: (runs or played)(tool, [i], 1).get(i), i)  # (Stage 1109)
			counts = figures_row(run)
		steps[i] = [cap.get(k) for cap in (run, run.get('x100') or {}) for k in STEP_CAPS]
		figures[i] = {**counts,
			'of_record': round(max([run[k] / rec[k] for k in WORK] + [run['x100'][k] / rec['x100'][k] for k in WORK
				if run.get('x100', {}).get(k) and rec.get('x100', {}).get(k)]), 3)}
		every = misses(run, rec, pace['rules'])
		# (Stage 969) what could not be compared (played from other points than its record's; no samples at 100x's cap)
		# is said by name, is not counted as held, and fails: its record must be made again. It hid in "ok" before
		# (Sep's alum:0, 1.40 times its record by pace-parts, held "ok"), and an `owed` row was told it was no longer dearer
		apart = [m for k, m in every if k == 'ended']
		if apart:
			unseen += 1
			for m in apart:
				print(f'  !! pace: {i}: not compared: {m}')
			continue
		seen += 1
		arm['counted'].append(i)
		arm['near'] += [i] * (ratios is not None and near_ceiling(run, rec, pace['rules']))
		for m in [m for k, m in every if k == 'steps']:  # (Stage 1344) not judged here: verify_golden does, on the train for many
			print(f"  !! pace: {i}: steps over the cap, its verify_golden will fail: {m}")
		found = [(k, m) for k, m in every if k in ('work', 'owed')]
		if rec.get('owed') and not found:
			print(f"  {i}: no longer dearer than its record: make pace-work ONLY={i.partition(':')[0]} PAID=RUN (this gate's) takes its `owed` out")
		found = owed_said(found, i, rec)
		if found and i in mains:  # (Stage 1074)
			left = [(k, m) for k, m in misses(run, beside_main(rec, mains[i], pace['rules']), pace['rules']) if k == 'work']
			for m in [m for _, m in found if m not in [n for _, n in left]]:
				print(f"!! pace: main's own: {i}: {m}; main at {str(beside.get('sha'))[:9]} is as dear ({beside.get('said')})")
			arm['mains'] += [i] * (not left)
			found = left
		for _, m in found:
			print(f'  !! pace: {missed(i, m, rec)}')
		bad += bool(found)
		dearer += [i] * bool(found)
		at = None if found else edge(run, rec, pace['rules'])
		if at:  # (Stage 1501)
			edges[i] = {'of_limit': round(at[0], 3), 'at': at[1], 'owed_by': last_owner(rec)}
			print(f"  pace: {i}: at the edge, {at[0]:.3f} of its limit ({at[1]})"
				  + (f"; last owed by Stage {edges[i]['owed_by']}" if edges[i]['owed_by'] is not None else ''))
	if dearer:
		print(f"check_pace: dearer: {' '.join(dearer)}")  # (Stage 1118) one line: tools/pace_arm.py reads it
	said = [f'{bad} dearer'] * bool(bad) + [f'{len(unrated)} with no ratio'] * bool(unrated) + [f'{unseen} not compared'] * bool(unseen)
	said += [f"{len(ended)} not complete under pace, their instructions not held ({', '.join(ended)})"] * bool(ended)
	if unrated:
		print(f"  !! pace: {len(unrated)} with no ratio in {ARM}, held to nothing: {', '.join(unrated)}")
	if ratios is not None:
		print(f"check_pace: arm {json.dumps(arm)}")  # (Stage 1323) one line: tools/land.py arm_counts reads it
	print(f"check_pace: steps {json.dumps(steps, sort_keys=True)}")  # (Stage 1344) counted: the same on every machine
	print(f"check_pace: edge {json.dumps(edges, sort_keys=True)}")  # (Stage 1501) one line: tools/pace_daily.py reads it
	print(f"check_pace: figures {json.dumps(figures, sort_keys=True)}")  # (Stage 991) one line: tools/main_holds.py reads it
	print(f"check_pace: {seen} of {len(ids)} experiments' instructions held to {PACE}: " + (', '.join(said) or 'ok'))
	here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
	if runs is None and os.path.realpath(tool).startswith(os.path.realpath(here) + os.sep):
		sys.path.insert(0, os.path.join(here, 'tools'))
		import ask_complete  # (Stage 1001) what was held, for the sign-off's ask: this tree's own build alone
		ask_complete.pace_seen(here, asked, 1 if bad or unseen else 0, dearer)
	if os.environ.get('PACE_DEARER') and dearer and not unseen and not unrated:
		with open(os.environ['PACE_DEARER'], 'w') as f:  # (Stage 1127) for a land: all that failed is these, dearer
			json.dump(dearer, f)
	return 1 if bad or unseen else 0


def whole_again(tool, ids, why, owed, jobs=6, runs=None, parts=None):
	"""(Stage 1459, docs/TDD_1459_A_SPLIT_PLAY_OWED.md; `make pace-work WHOLE=1`) IDS, experiments in parts whose play is
	another than their record's (alum 261 samples, 320 before), dearer and accepted (WHY or OWED): the whole played and its
	row made again, its ceilings by `lowered_row`, then its parts, each held to the old part's. All of it or none."""
	import tempfile
	before = open(PACE).read()
	rows = json.loads(before)['experiments']
	wrong = [i for i in ids if not rows.get(i, {}).get('parts')]
	if not ids or wrong or not (why or owed):
		print(f"check_pace: !! --whole: experiments in parts, named, with --why or --owed{': not in parts: ' + ', '.join(wrong) if wrong else ''}")
		return 1
	got = (runs or played)(tool, ids, jobs)
	short = [i for i in ids if (got.get(i) or {}).get('ended') != 'complete']
	if short:
		print(f"check_pace: !! {', '.join(short)}: not played to the end: nothing recorded")
		return 1
	with tempfile.TemporaryDirectory() as d:
		survey = os.path.join(d, 'survey.json')
		with open(survey, 'w') as f:
			json.dump([{**got[i], 'id': i} for i in ids], f)
		code = record([survey], update=True, why=why, owed=owed)
	code = code or (parts or make_parts)(tool, ids, why, owed)
	if code:
		with open(PACE, 'w') as f:
			f.write(before)
		print(f"check_pace: !! {', '.join(ids)}: {PACE} left as it was")
	return 1 if code else 0


def said_flags(a, flags=('--why', '--owed')):
	"""(Stage 1459) A's words before the first of FLAGS, and each flag's own text, up to the next flag or the end."""
	at = [k for k, x in enumerate(a) if x in flags]
	said = {a[k]: ' '.join(a[k + 1:n]).strip() or None for k, n in zip(at, at[1:] + [len(a)])}
	return a[:at[0]] if at else a, *(said.get(f) for f in flags)


def write_work(tool, ids=None, why=None, jobs=6, runs=None, owed=None, paid=()):
	"""(Stage 676) IDS' ceilings (every whole experiment's by default) written from this build's runs, by `lowered_row`.
	(Stage 1539) PAID: the rows whose debt the judging machine counted as paid (`paid_on`); any other's stays."""
	pace = json.load(open(PACE))
	rows = pace['experiments']
	ids = ids or [i for i in rows if not rows[i].get('parts')]
	split = [i for i in ids if rows.get(i, {}).get('parts')]
	whole = [i for i in ids if i in rows and i not in split]
	got, bad = (runs or played)(tool, whole, jobs), 0
	for i in whole:
		run, row = got.get(i), rows[i]
		if run is None or run.get('ended') != 'complete' or not run.get('work_all'):
			print(f'check_pace: !! {i}: no instructions counted ({None if run is None else run.get("ended")})')
			bad += 1
			continue
		new = {**{k: run[k] for k in WORK}, 'x100': {k: run['x100'][k] for k in WORK} if 'x100' in row and 'x100' in run else {}}
		over = lowered_row(new, row, pace['rules'], why, owed, run, pays=i in paid)
		if over:
			print(REFUSED.format(i, '; '.join(over)))
			bad += 1
			continue
		if row.get('owed') and i not in paid and not (why or owed):
			print(f'check_pace: {i}: its debt kept as accepted: PAID=RUN, a gate whose pace job says it is no longer dearer, takes it out')
		row.pop('owed', None)  # (its slowdown fixed: gone; else said again)
		row.update({k: new[k] for k in WORK + ('work_why', 'owed') if k in new})
		if new['x100']:
			row['x100'].update(new['x100'])
	json.dump(pace, open(PACE, 'w'), indent='\t')
	open(PACE, 'a').write('\n')
	if split:
		bad += make_parts(tool, split, why, owed, paid=paid)
	print(f'check_pace: {len(whole)} ceilings in instructions looked at, {bad} refused')
	return 1 if bad else 0


def paid_there(text):
	"""(Stage 1539) The rows a hold's log TEXT says are no longer dearer than their record, but for those too near to tell."""
	near = {i for m in re.findall(r'check_pace: arm (\{.*\})', text) for i in json.loads(m).get('near', [])}
	return set(re.findall(r'(\S+): no longer dearer than its record', text)) - near


def paid_on(run, api=None):
	"""(Stage 1539) The debts gate RUN (GitHub's number) counted as paid, on the machine that judges them, of a commit this
	tree holds. ValueError says why there are none to read."""
	sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
	import ci
	api = api or ci.gh
	of = json.loads(api('run', 'view', run, '--json', 'headSha,jobs'))
	if subprocess.run(['git', 'merge-base', '--is-ancestor', of['headSha'], 'HEAD'], stderr=subprocess.DEVNULL).returncode:
		raise ValueError(f"run {run} counted {of['headSha'][:9]}, which this tree does not hold")
	jobs = [j['databaseId'] for j in of['jobs'] if j['name'].split('/')[-1].strip() == 'pace' and j['status'] == 'completed']
	if not jobs:
		raise ValueError(f'run {run} has no pace job that ended')
	at = f"repos/{os.environ.get('GITHUB_REPOSITORY') or ci.repo()}/actions/jobs"
	return set().union(*(paid_there(api('api', '--allow-escape-sequences', f'{at}/{j}/logs')) for j in jobs))


def os_exists(path):
	try:
		open(path).close()
		return True
	except OSError:
		return False


PARTS_APART = 0.1  # (Stage 1300) main's parts have held 0.94 to 1.01 of their whole's samples in every record since Stage 299


def parts_sum_apart(whole, parts):
	"""(Stage 1300) Why PARTS' rows are not the parts of WHOLE's play, or None: the samples they hold (one a minute of the lab's
	clock) are not about the whole's. A part that plays past its end holds the next ones' too."""
	mine = sum(p['samples'] for p in parts)
	if abs(mine - whole['samples']) <= max(len(parts), PARTS_APART * whole['samples']):
		return None
	return (f"its {len(parts)} parts hold {mine} samples {[p['samples'] for p in parts]}, the whole {whole['samples']}: "
		+ ("a part plays past its end" if mine > whole['samples'] else "a stretch is in no part") + ", or the whole's record is another play's")


def points_apart(experiments, parts, read):
	"""(Stage 820) What a play of a part would refuse, told without one: EXPERIMENTS (data/pace.json's) in PARTS
	(bench/verify/parts.json, {id: how many}) whose parts are not recorded from the golden record's points as they are,
	READ(id) the text of bench/verify/ID.points.jsonl. [said]."""
	out = []
	for i, n in sorted(parts.items()):
		row = experiments.get(i)
		if n < 2 or row is None:
			continue
		have = row.get('parts') or []
		now = ''.join(json.loads(l)['point']['digest'][:12] for l in read(i).splitlines() if l.strip())
		if len(have) != n:
			out.append(f'{i}: {len(have)} parts in data/pace.json, {n} in bench/verify/parts.json: make pace-parts ID={i}')
		elif any(q.get('points') != now for q in have):
			out.append(f"{i}: its pace parts were recorded from other points than its golden record's: make pace-parts ID={i}")
		elif parts_sum_apart(row, have):  # (Stage 1300)
			out.append(f"{i}: {parts_sum_apart(row, have)}: make pace-parts ID={i}")
	return out


def self_test_whole():
	"""(Stage 1459) A split play accepted dearer: its samples the new play's, the old ceilings kept and the figures owed,
	the parts held to the old parts'; a part's failure, or no word given, leaves the file as it was."""
	global PACE
	import contextlib
	import io
	import tempfile
	fig = lambda steps, work, samples: {'all_steps': steps, 'most_steps': steps // 10, 'samples': samples, 'work_all': work, 'work_most': work // 10}
	row = lambda steps, work, samples: {**fig(steps, work, samples), 'worst': 20.0, 'x100': {**fig(steps // 2, work // 2, samples), 'worst': 20.0}}
	part = lambda steps, work, samples, points: {**fig(steps, work, samples), 'x100': fig(steps // 2, work // 2, samples), 'points': points}
	old = {**row(1000, 10000, 320), 'parts': [part(500, 5000, 160, 'then'), part(500, 5000, 160, 'then')]}
	run = {'alum': {**row(1000, 30000, 261), 'worst': 2.0, 'most_steps': 700, 'ended': 'complete', 'at': 'x'}}
	saved, seen = PACE, []

	def parts(new):
		def made(tool, ids, why, owed):
			with tempfile.TemporaryDirectory() as d:
				path = os.path.join(d, 'runs.jsonl')
				with open(path, 'w') as f:
					for k, r in enumerate(new):
						f.write(json.dumps({**r, 'id': 'alum', 'part': k, 'parts_of': 2, 'ended': 'complete'}) + '\n')
				seen.append(json.load(open(PACE))['experiments']['alum']['samples'])
				return record_parts([path], why, owed)
		return made
	new = [part(500, 5000, 160, 'now'), part(500, 25000, 100, 'now')]
	lost = [part(500, 5000, 160, 'now'), part(500, 25000, 20, 'now')]  # (180 samples of 261: a stretch is in no part)
	try:
		with tempfile.TemporaryDirectory() as d:
			PACE = os.path.join(d, 'pace.json')

			def go(ids, why, owed, made, start=old):
				with open(PACE, 'w') as f:
					json.dump({'rules': {'steps_over': 0.1, 'work_over': 0.25, 'owed_over': 0.05}, 'experiments': {'alum': start, 'e': row(1, 1, 1)}}, f)
				before = open(PACE).read()
				with contextlib.redirect_stdout(io.StringIO()):
					code = whole_again('t', ids, why, owed, runs=lambda t, i, j: run, parts=made)
				return code, open(PACE).read() == before, json.load(open(PACE))['experiments']['alum']
			code, _, got = go(['alum'], None, 'since 773; 1376 owes it', parts(new))
			assert code == 0 and seen == [261] and got['samples'] == 261 and (got['work_all'], got['most_steps']) == (10000, 100), got
			assert (got['worst'], got['x100']['worst']) == (20.0, 20.0), 'a debt lowers no floor'
			assert got['owed'] == {'why': 'since 773; 1376 owes it', 'most_steps': 700, 'work_all': 30000, 'work_most': 3000,
				'x100': {'work_all': 15000, 'work_most': 1500}}, got['owed']
			assert 'owed' not in got['parts'][0] and got['parts'][1]['work_all'] == 5000 and got['parts'][1]['owed']['work_all'] == 25000, got['parts']
			assert [p['points'] for p in got['parts']] == ['now', 'now'] and got['parts'][1]['samples'] == 100, got['parts']
			assert not misses({**run['alum']}, got, {'steps_over': 0.1, 'work_over': 0.25, 'owed_over': 0.05}) or all(
				k == 'owed' for k, _ in misses(run['alum'], got, {'steps_over': 0.1, 'work_over': 0.25, 'owed_over': 0.05})), 'owed, and no more'
			code, _, got = go(['alum'], 'Stage 9: more (the user)', None, parts(new))
			assert code == 0 and got['work_all'] == 30000 and got['work_why'] == 'Stage 9: more (the user)' and 'owed' not in got, got
			for what, args in (('no word', (['alum'], None, None, parts(new))), ('not in parts', (['e'], None, 'x', parts(new))),
					('none named', ([], None, 'x', parts(new))), ('a stretch lost', (['alum'], None, 'x', parts(lost)))):
				code, same, _ = go(*args)
				assert code == 1 and same, (what, code, same)
	finally:
		PACE = saved
	was = {'why': 'A owes', 'x100': {'all_steps': 5}}
	assert [owed_why(*x) for x in (({}, {'work_all': 1}, 'B owes'), (was, {'x100': {'all_steps': 5}, 'work_all': 1}, 'B owes'), (was, {'all_steps': 5}, 'B owes'),
		(was, {'x100': {'all_steps': 4}}, None), ({'why': 'A owes; and B owes', 'work_all': 1}, {'work_all': 1}, 'B owes'))] == [
		'B owes', 'A owes; and B owes', 'B owes', 'A owes', 'A owes; and B owes']
	assert said_flags(['--work', 't', 'e', '--why', 'a', 'b', '--owed', 'c']) == (['--work', 't', 'e'], 'a b', 'c')
	assert said_flags(['--work', 't', '--owed', 'c', '--why', 'a']) == (['--work', 't'], 'a', 'c')
	assert said_flags(['--work', 't', 'e']) == (['--work', 't', 'e'], None, None)


def self_test_1181():
	"""(Stage 1181) The four longest waits: with the long ones, not the short; played by verify's strict run, from its file."""
	import tempfile
	w = {'work_all': 5, 'work_most': 1}
	rows = {'e': dict(w), 'ethanol_rises': {**w, 'work_all': 50}, 'isopycnic': dict(w)}
	assert shorts(rows) == ['e'], shorts(rows)
	assert longs(rows) == ['ethanol_rises', 'isopycnic'], longs(rows)
	with tempfile.TemporaryDirectory() as d:
		tool, said = os.path.join(d, 'tool'), os.path.join(d, 'said')
		# as verify, it writes --pace-out's file and says how it was asked; as pace, a run that waited too long
		open(tool, 'w').write('#!/bin/sh\necho "$@" >> "%s"\nif [ "$1" = verify ]; then echo \'{"ended": "complete", "work_all": 7}\' > "$6"; '
			'else echo \'{"ended": "waited 20000 s"}\'; fi\n' % said)
		os.chmod(tool, 0o755)
		got = played(tool, ['isopycnic', 'e'], 2)
		asked = sorted(open(said).read().split('\n'))
		assert got['isopycnic'] == {'ended': 'complete', 'work_all': 7}, got
		assert got['e'] == {'ended': 'waited 20000 s'}, got
		assert any(l.startswith('verify isopycnic --modes strict --pace-out ') for l in asked) and 'pace e' in asked, asked


def self_test_1159():
	"""(Stage 1159) The fewest slots for the same wall; the full width where an experiment's seconds are not known."""
	times = {'t': 263.0, 'e': 141.0, **{f'x{n}': 10.0 for n in range(66)}}
	ids = list(times)
	assert dearest_first(list(times.values()), 5) == 263.0
	assert slots_for(ids, 5, times) == 4, slots_for(ids, 5, times)
	assert slots_for(ids + ['new'], 5, times) == 5, 'one not known'
	assert slots_for(['t'], 5, times) == 1
	assert slots_for([], 5, times) == 5 and slots_for(ids, 1, times) == 1
	import tempfile
	with tempfile.TemporaryDirectory() as d:
		p = os.path.join(d, 'a', 't.json')
		times_kept({'a': 1.24}, p)
		times_kept({'b': 2.0}, p)
		assert times_read(p) == {'a': 1.2, 'b': 2.0}
	global SLOTS_FIT
	saved, SLOTS_FIT = SLOTS_FIT, '0'
	try:
		assert slots_for(ids, 5, times) == 5
	finally:
		SLOTS_FIT = saved


def self_test_1176():
	"""(Stage 1176) played() itself, on a tool that prints a pace line: 1159's timing of it raised NameError (no `import
	time`) and its self-test never called it, so main's pace hold crashed (a023798f0)."""
	global TIMES
	with tempfile.TemporaryDirectory() as d:
		tool = os.path.join(d, 'tool')
		with open(tool, 'w') as f:
			f.write('#!/bin/sh\necho "{\\"id\\": \\"$2\\"}"\n')
		os.chmod(tool, 0o755)
		saved, TIMES = TIMES, os.path.join(d, 'times.json')
		try:
			got = played(tool, ['a', 'b:2'], 2)
			assert got == {'a': {'id': 'a'}, 'b:2': {'id': 'b'}}, got
			assert set(times_read()) == {'a', 'b:2'}, times_read()
			assert played(tool, ['c'], 1) == {'c': {'id': 'c'}} and 'c' not in times_read()
		finally:
			TIMES = saved


def self_test_1323():
	"""(Stage 1323) A count near its ceiling, over or under, at either cap, is named; one well under or well over is not."""
	rules = {'steps_over': 0.1, 'work_over': 0.25, 'cpu_share': 0.5}
	top = 1.0 + rules['work_over']
	row = {'all_steps': 100, 'most_steps': 10, 'all_cpu': 1000.0, 'least_cpu': 1000.0, 'work_all': 1000.0, 'work_most': 100.0}
	rec = {**row, 'x100': dict(row)}
	times = lambda k: {**row, **{q: row[q] * k for q in WORK}}
	at = lambda k, x=1.0: {'ended': 'complete', **times(k), 'x100': times(x)}
	for k, x, want in ((1.0, 1.0, False), (top * 0.99, 1.0, True), (top * 1.01, 1.0, True), (top * 0.97, 1.0, False),
			(top * 1.03, 1.0, False), (1.0, top * 0.99, True), (1.0, top * 1.03, False)):
		assert near_ceiling(at(k, x), rec, rules) is want, (k, x, want)


def self_test_1501():
	"""(Stage 1501) The edge of a row's limit, and the stage that last owed it: failing until built (TDD 1501)."""
	rules = {'steps_over': 0.10, 'cpu_share': 0.5, 'work_over': 0.25, 'owed_over': 0.05}
	assert last_owner({'owed': {'why': 'since Stage 591; Wall owes the fix'}}) == 591
	assert last_owner({'paid': {'why': 'Stage 591: a pour of all'}}) == 591
	assert last_owner({}) is None and last_owner({'paid': {'why': 'the user\'s'}}) is None
	rec = {'all_steps': 100, 'most_steps': 10, 'samples': 9, 'worst': 30.0, 'work_all': 100, 'work_most': 10,
		'x100': {'all_steps': 50, 'most_steps': 10, 'samples': 9, 'worst': 40.0, 'work_all': 50, 'work_most': 10}}
	run = lambda most100: {'ended': 'complete', 'all_steps': 100, 'most_steps': 10, 'samples': 9, 'worst': 30.0, 'work_all': 100,
		'work_most': 10, 'x100': {'all_steps': 50, 'most_steps': 10, 'samples': 9, 'worst': 40.0, 'work_all': 50, 'work_most': most100}}
	got = edge(run(12.25), rec, rules)  # (0.98 of 12.5)
	assert got is not None and abs(got[0] - 0.98) < 1e-9 and got[1] == 'x100 work_most', got
	assert edge(run(12.0), rec, rules) is None, '0.96 of its limit: not at the edge'
	assert edge(run(12.7), rec, rules) is None, 'over its limit: a miss, not an edge'
	owed = {**rec, 'owed': {'why': 'Stage 591', 'x100': {'work_all': 50, 'work_most': 20}}}
	got = edge(run(20.6), owed, rules)  # (0.981 of 21, the owed ceiling)
	assert got is not None and abs(got[0] - 20.6 / 21.0) < 1e-9, got
	new, old = dict(run(10)), {**rec, 'owed': {'why': 'since Stage 591; Wall owes the fix', 'x100': {'work_all': 50, 'work_most': 14}}}
	new['x100'] = dict(new['x100'])
	lowered_row(new, old, rules)
	assert 'owed' not in new and new.get('paid') == {'why': 'since Stage 591; Wall owes the fix'}, new
	still = {**dict(run(14)), 'x100': dict(run(14)['x100'])}
	lowered_row(still, old, rules)
	assert 'owed' in still and 'paid' not in still, still
	rows = {'a': {}, 'b': {'owed': {'why': 'Stage 9'}}, 'c': {}, 'd': {'paid': {'why': 'Stage 7'}}}
	assert paid_from_history(rows, [{'a': {'owed': {'why': 'Stage 591'}}}, {'a': {'owed': {'why': 'Stage 1'}}, 'd': {'owed': {'why': 'x'}}}]) == ['a']
	assert rows['a']['paid'] == {'why': 'Stage 591'} and 'paid' not in rows['b'] and 'paid' not in rows['c'] and rows['d']['paid']['why'] == 'Stage 7'
	assert 'last owed by Stage 591' in missed('rates', 'at 100x: work_most 1.27', {'paid': {'why': 'Stage 591'}})


def self_test_1938():
	"""(Stage 1938) A parted play made again on a new cut keeps the debt of the part its own lies within (alum's, 2027-01-02)."""
	import contextlib
	import io
	global PACE
	rules = {'steps_over': 0.10, 'cpu_share': 0.5, 'work_over': 0.25, 'owed_over': 0.05}
	row = lambda n, all_steps, most, work: {'all_steps': all_steps, 'most_steps': most, 'samples': n, 'work_all': work, 'work_most': work}
	owed = lambda most, work: {'owed': {'why': 'Stage 1376 owes the fix', 'most_steps': most, 'work_all': work, 'work_most': work}}
	before = [row(69, 690, 20, 100), {**row(48, 480, 20, 100), **owed(40, 200)}, {**row(98, 980, 159, 100), **owed(1718, 900)}]
	whole = {**row(215, 2150, 1691, 1180), 'worst': 30.0}
	saved = PACE
	with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()) as out:
		try:
			PACE = os.path.join(d, 'pace.json')
			json.dump({'rules': rules, 'experiments': {'e': {**whole, 'parts': before}}}, open(PACE, 'w'))
			survey = os.path.join(d, 's.json')
			json.dump([{**whole, 'samples': 214, 'id': 'e', 'ended': 'complete'}], open(survey, 'w'))
			codes = [record([survey], update=True), record([survey], update=True)]  # (twice: a train's, then main's own beside it)
			runs = os.path.join(d, 'runs.json')
			new = [row(74, 740, 20, 100), row(56, 560, 40, 190), row(84, 850, 1691, 890)]
			with open(runs, 'w') as f:
				f.writelines(json.dumps({**p, 'id': 'e', 'part': k, 'parts_of': 3, 'ended': 'complete', 'points': 'new'}) + '\n' for k, p in enumerate(new))
			codes.append(record_parts([runs]))
			got = json.load(open(PACE))['experiments']['e']
		finally:
			PACE = saved
	last = got['parts'][2]
	assert codes == [0, 0, 0] and 'parts_before' not in got and last['points'] == 'new', (codes, got)
	assert (last['most_steps'], last['work_most'], last['samples']) == (159, 100, 84), last
	assert last['owed'] == {'why': 'Stage 1376 owes the fix', 'most_steps': 1691, 'work_all': 890, 'work_most': 890}, last
	assert 'owed' not in got['parts'][1] and 'part 1 of the old cut owed, and no part of the new one lies within it' in out.getvalue(), (got, out.getvalue())
	cut = lambda *n: [{'samples': k} for k in n]
	assert parts_within(cut(69, 48, 98), cut(69, 48, 98)) == [0, 1, 2] and parts_within(cut(60, 57, 98), cut(69, 48, 98)) == [0, None, 2]


def self_test_1539():
	"""(Stage 1539) A records run leaves a debt as it was accepted, a machine that counts fewer; pace-work pays
	only what the judging machine counted as paid."""
	import contextlib
	import io
	rules = {'steps_over': 0.10, 'cpu_share': 0.5, 'work_over': 0.25, 'owed_over': 0.05}
	at = lambda most: {'all_steps': 100, 'most_steps': 10, 'samples': 9, 'worst': 30.0, 'work_all': 1000, 'work_most': most}
	debt = {'why': 'since Stage 1364; Speed owes the fix', 'work_all': 1000, 'work_most': 325, 'x100': {'work_all': 1000, 'work_most': 160}}
	old = {**at(131), 'x100': at(115), 'owed': debt}
	mac = lambda: {**at(305), 'x100': at(122)}  # (sulfate's figures: 10x still over, 100x under its margin on this machine)
	row = mac()
	assert lowered_row(row, old, rules, pays=False) == [] and row['owed'] == debt and 'paid' not in row and row['work_most'] == 131, row
	row = {**at(120), 'x100': at(110)}  # (not dear here at all)
	assert lowered_row(row, old, rules, pays=False) == [] and row['owed'] == debt and row['work_most'] == 120, row
	row = mac()
	assert lowered_row(row, old, rules) == [] and row['owed'] == {'why': debt['why'], 'work_all': 1000, 'work_most': 305}, ('the paying stage lowers it', row)
	row = {**at(345), 'x100': at(122)}
	assert lowered_row(row, old, rules, pays=False), 'over what is owed by more than its margin: refused as ever'
	global PACE
	saved = PACE
	with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
		try:  # (the ways in: a train's --update keeps it, pace-work pays it)
			PACE = os.path.join(d, 'pace.json')
			json.dump({'rules': rules, 'experiments': {'e': old}}, open(PACE, 'w'))
			survey = os.path.join(d, 's.json')
			json.dump([{**mac(), 'id': 'e', 'ended': 'complete'}], open(survey, 'w'))
			code = record([survey], update=True)
			kept = json.load(open(PACE))['experiments']['e']
			cheap = lambda t, ids, j: {'e': {**at(120), 'x100': at(110), 'ended': 'complete'}}
			said = write_work('t', ['e'], runs=cheap), json.load(open(PACE))['experiments']['e']
			paid = write_work('t', ['e'], runs=cheap, paid={'e'}), json.load(open(PACE))['experiments']['e']
		finally:
			PACE = saved
	assert (code, kept['owed']) == (0, debt), (code, kept)
	assert said[0] == 0 and said[1]['owed'] == debt, ('the paying stage, on this machine alone', said)
	assert paid[0] == 0 and 'owed' not in paid[1], paid
	log = ('T   a: no longer dearer than its record: make pace-work\nT   alum:2: no longer dearer than its record: x\nT   c: no longer dearer '
		'than its record: x\nT check_pace: arm {"counted": ["a", "c", "d"], "near": ["c"], "mains": []}\n')
	assert paid_there(log) == {'a', 'alum:2'} and paid_there('') == set(), paid_there(log)
	head = subprocess.run(['git', 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
	if head:  # (a run of this tree's commit read; one of another's refused)
		run = lambda sha: lambda *q: json.dumps({'headSha': sha, 'jobs': [{'databaseId': 1, 'name': 'gate (commit) / pace', 'status': 'completed'}]}) if q[0] == 'run' else log
		os.environ.setdefault('GITHUB_REPOSITORY', 'o/r')
		assert paid_on('7', run(head)) == {'a', 'alum:2'}
		try:
			paid_on('7', run('0' * 40))
			raise AssertionError('a run of a commit this tree does not hold was read')
		except ValueError as e:
			assert 'does not hold' in str(e), e


def self_test():
	self_test_1501()
	self_test_1539()
	self_test_1938()
	self_test_1323()
	self_test_1159()
	self_test_1176()
	self_test_whole()
	self_test_1181()
	# (Stage 921) a golden record with neither a pace record nor a reason is said; a reason, or a record, covers it
	assert uncovered(['a', 'b', 'c'], {'experiments': {'a': {}}, 'unpaced': {'b': 'two labs side by side', 'c': ' '}}) == ['c']
	assert uncovered(['a'], {'experiments': {}}) == ['a'] and uncovered([], {}) == []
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
	# (Stage 668, 676) a known slowdown's miss is said and does not fail, its steps' does; one more than it is known for fails
	import contextlib
	import io
	mixed.append(('owed', 'dear, 1.50 of the record'))
	with contextlib.redirect_stdout(io.StringIO()) as said:
		left = owed_said(mixed, 'e', {'owed': {'why': 'since Stage 1'}}), owed_said(mixed, 'f', {})
	if left != ([('steps', 'over')], mixed) or said.getvalue() != '!! pace: e: known, since Stage 1: dear, 1.50 of the record (and 1 more)\n':
		print(f'check_pace --self-test: a known floor says {said.getvalue()!r} and keeps {left}')
		bad += 1
	# (Stage 399) --from FILE: the first run is the file's (verify's play), a second (the CPU alone short) `TOOL pace`'s
	import tempfile
	global PACE
	saved = PACE
	with tempfile.TemporaryDirectory() as d:
		PACE = os.path.join(d, 'pace.json')
		json.dump({'rules': rules, 'experiments': {'e': held}}, open(PACE, 'w'))
		tool = os.path.join(d, 'tool')
		# (Stage 957) as verify, it writes --pace-out's file; as pace, it prints
		open(tool, 'w').write('#!/bin/sh\nif [ "$1" = verify ]; then shift; while [ "$1" != --pace-out ]; do shift; done; '
			'echo \'%s\' > "$2"; else echo \'%s\'; fi\n' % (json.dumps(good), json.dumps({**good, 'ended': 'waited 20000 s'})))
		os.chmod(tool, 0o755)
		from_file = os.path.join(d, 'run.json')
		for run, want, what in [(good, 0, 'the file within its margins: passes, no pace run'),
				({**good, 'all_steps': 1200}, 1, 'the file over its steps: fails'),
				({**good, 'worst': 13.0}, 0, "the file's CPU alone short: its play once more (verify), within: passes")]:
			json.dump(run, open(from_file, 'w'))
			with contextlib.redirect_stdout(io.StringIO()) as said:
				got = check(tool, 'e', given=from_file)
			if got != want or (run is good and 'run once more' in said.getvalue()):
				print(f'check_pace --self-test: {what}: {got}')
				bad += 1
		# (Stage 957) CHEM_PACE_CPU=off: the CPU short alone is a note, and nothing is played again
		json.dump({**good, 'worst': 13.0}, open(from_file, 'w'))
		was_cpu = os.environ.get('CHEM_PACE_CPU')
		os.environ['CHEM_PACE_CPU'] = 'off'
		try:
			with contextlib.redirect_stdout(io.StringIO()) as said:
				got = check(tool, 'e', given=from_file)
		finally:
			if was_cpu is None:
				os.environ.pop('CHEM_PACE_CPU')
			else:
				os.environ['CHEM_PACE_CPU'] = was_cpu
		if got != 0 or 'run once more' in said.getvalue() or 'a note' not in said.getvalue():
			print(f'check_pace --self-test: CHEM_PACE_CPU=off, the CPU short: {got}, {said.getvalue()!r}')
			bad += 1
		with contextlib.redirect_stdout(io.StringIO()):
			if check(tool, 'e', given=os.path.join(d, 'none.json')) != 1:
				print('check_pace --self-test: --from a file not there passed')
				bad += 1
	# (Stage 676) the instructions: held where both sides have them, the CPU's share then not; a known one said
	r9 = {**rules, 'work_over': 0.25}
	w = {**held, 'work_all': 1000, 'work_most': 100}
	for run, want, what in [
		({**good, 'work_all': 1200, 'work_most': 120, 'worst': 1.0}, [], 'within the margin, the CPU slow: held by the work alone'),
		({**good, 'work_all': 1300, 'work_most': 100}, ['work'], 'more in all'),
		({**good, 'work_all': 900, 'work_most': 130}, ['work'], 'more in the dearest sample'),
		({**good, 'worst': 13.0}, ['cpu'], 'no count: the CPU as before'),
	]:
		if [k for k, _ in misses(run, w, r9)] != want:
			print(f'check_pace --self-test: instructions: {what}: {misses(run, w, r9)}')
			bad += 1
	known = {**w, 'owed': {'why': 'since Stage 1', 'work_all': 1500, 'work_most': 100}}
	for run, want, what in [
		({**good, 'work_all': 1550, 'work_most': 100}, ['owed'], 'a slowdown known, within what it is known for'),
		({**good, 'work_all': 1600, 'work_most': 100}, ['work'], 'more than it is known for'),
		({**good, 'work_all': 1500, 'work_most': 130}, ['owed', 'work'], 'another figure of it over, not known'),
	]:
		if [k for k, _ in misses(run, {**known, 'owed': {**known['owed'], 'work_most': 100}}, r9)] != want:
			print(f'check_pace --self-test: owed: {what}: {misses(run, known, r9)}')
			bad += 1
	# (Stage 1344) steps: owed to the figure accepted and no margin over it, the old cap kept
	r10, cap = {**r9, 'steps_over': 0.10}, {**w, 'all_steps': 100, 'most_steps': 10}
	debt = {'why': 'q1352', 'all_steps': 137, 'x100': {'most_steps': 9}}
	late = {**cap, 'x100': {**cap}}
	for run, row, want, what in [
		({**good, **cap, 'all_steps': 137}, {**cap, 'owed': debt}, ['owed'], 'the figure owed'),
		({**good, **cap, 'all_steps': 138}, {**cap, 'owed': debt}, ['steps'], 'one step more than owed'),
		({**good, **cap, 'most_steps': 14}, {**cap, 'owed': debt}, ['steps'], 'another count than the one owed'),
		({**good, **late, 'x100': {**good, **cap, 'most_steps': 14}}, {**late, 'owed': {'why': 'q', 'x100': {'most_steps': 14}}}, ['owed'], 'owed at 100x'),
		({**good, **late, 'x100': {**good, **cap, 'all_steps': 137}}, {**late, 'owed': debt}, ['steps'], 'owed at the ordinary cap alone'),
	]:
		if [k for k, _ in misses(run, row, r10)] != want:
			print(f'check_pace --self-test: steps owed: {what}: {misses(run, row, r10)}')
			bad += 1
	if [k for k, _ in owed_said([('cpu', 'slow')], 'e', {'owed': debt})] != ['cpu'] or owed_said([('cpu', 'slow')], 'e', {'owed': {'why': 'q', 'work_all': 9}}):
		print("check_pace --self-test: steps owed let the CPU's share by, or instructions owed do not")
		bad += 1
	owing = {**cap, 'owed': {'why': 'q1352', 'all_steps': 137}}
	for new, old, owed, played, want, left, beside in [
		({}, cap, 'q1352', {'all_steps': 137, 'most_steps': 10}, 0, None, 137),          # a ceiling's run: owed, no cap moved
		({}, cap, None, {'all_steps': 137, 'most_steps': 10}, 0, None, None),            # nobody accepted it: said, not owed
		({}, owing, None, {'all_steps': 130, 'most_steps': 10}, 0, None, 130),           # the debt falls
		({}, owing, None, {'all_steps': 138, 'most_steps': 10}, 1, None, 137),           # and does not grow
		({}, owing, None, {'all_steps': 104, 'most_steps': 10}, 0, None, None),          # paid
		({'all_steps': 137, 'most_steps': 10}, owing, None, None, 0, 100, 137),          # the record made again: the old cap stays
		({'all_steps': 138, 'most_steps': 10}, owing, None, None, 1, 100, 137),
		({'all_steps': 104, 'most_steps': 10}, owing, None, None, 0, 104, None),
		({'all_steps': 137, 'most_steps': 10}, cap, None, None, 0, 137, None),           # none owed: a record's steps as before
		({'all_steps': 137, 'most_steps': 10}, cap, 'q1352', None, 0, 100, 137),         # a part's, owed
	]:
		row = {'work_all': 1000, 'work_most': 100, **new}
		with contextlib.redirect_stdout(io.StringIO()):
			said = lowered_row(row, old, r10, None, owed, played)
		if len(said) != want or row.get('all_steps') != left or (row.get('owed') or {}).get('all_steps') != beside:
			print(f'check_pace --self-test: steps owed: {new or played} on {old} ({owed}): {row}, {said}')
			bad += 1
	for new, old, why, owed, want, left, beside in [
		({'work_all': 900, 'work_most': 110}, w, None, None, 0, (900, 100), None),        # fewer: lower; more within the margin: as it was
		({'work_all': 1400, 'work_most': 100}, w, None, None, 1, (1000, 100), None),      # over it: refused
		({'work_all': 1400, 'work_most': 100}, w, None, 'since Stage 1', 0, (1000, 100), (1400, 100)),  # owed: the old ceiling stays
		({'work_all': 1400, 'work_most': 100}, known, None, None, 0, (1000, 100), (1400, 100)),  # known already: it falls
		({'work_all': 1560, 'work_most': 100}, known, None, None, 0, (1000, 100), (1500, 100)),  # and does not creep up
		({'work_all': 1900, 'work_most': 100}, known, None, None, 1, (1000, 100), (1500, 100)),  # dearer than known: refused
		({'work_all': 1100, 'work_most': 100}, known, None, None, 0, (1000, 100), None),  # fixed: its owed gone
		({'work_all': 1400, 'work_most': 100}, w, 'Stage 1: more', None, 0, (1400, 100), None),  # said why: raised
		({}, known, None, None, 0, (1000, 100), (1500, 100)),                             # none counted: as it was
	]:
		row = dict(new)
		said = lowered_row(row, old, r9, why, owed)
		got = row.get('owed') and tuple(row['owed'].get(k) for k in WORK)
		if len(said) != want or tuple(row.get(k) for k in WORK) != left or (why is not None) != ('work_why' in row) or got != beside:
			print(f'check_pace --self-test: a ceiling made again from {new} ({why}, {owed}): {row}, {said}')
			bad += 1
	with tempfile.TemporaryDirectory() as d:
		PACE = os.path.join(d, 'pace.json')
		rows = {'e': dict(w), 'f': dict(w), 'ammine': dict(w), 'split': {**w, 'parts': [1, 2]}, 'none': dict(held)}
		json.dump({'rules': r9, 'experiments': rows}, open(PACE, 'w'))
		in_parts = {**rows, 'split': {**w, 'worst': 1.0, 'parts': [{**w, 'work_all': 7}, {**w, 'work_all': 9}]}}
		if longs(in_parts) != ['ammine', 'split:1', 'split:0'] or row_of(in_parts, 'split:1')['work_all'] != 9 or row_of(in_parts, 'e') != w:
			print(f'check_pace --self-test: the long ones: {longs(in_parts)}')
			bad += 1
		if shorts(rows) != ['e', 'f']:
			print(f'check_pace --self-test: the short ones: {shorts(rows)}')
			bad += 1
		cheap, dear = {**good, 'work_all': 800, 'work_most': 90}, {**good, 'work_all': 2000, 'work_most': 100}
		with contextlib.redirect_stdout(io.StringIO()):
			got = (hold('t', runs=lambda t, i, j: {'e': cheap, 'f': cheap}), hold('t', runs=lambda t, i, j: {'e': cheap, 'f': dear}),
				write_work('t', ['e', 'f'], runs=lambda t, i, j: {'e': cheap, 'f': dear}))
		after = json.load(open(PACE))['experiments']
		if got != (0, 1, 1) or (after['e']['work_all'], after['f']['work_all']) != (800, 1000):
			print(f'check_pace --self-test: held and written: {got}, {after}')
			bad += 1
		# (Stage 997) an ARM runner's counts, 0.8 of the Mac's: as dear held; 1.3 times as dear found, which is 1.04 of the
		# record as counted; none with no ratio is held or called ok
		rate = {'work_all': 0.8, 'work_most': 0.8}
		json.dump({'rules': r9, 'experiments': {'e': dict(w), 'f': dict(w), 'g': dict(w)}}, open(PACE, 'w'))
		same, slow = ({**good, 'work_all': int(w['work_all'] * 0.8 * k), 'work_most': int(w['work_most'] * 0.8 * k)} for k in (1.0, 1.3))
		with contextlib.redirect_stdout(io.StringIO()) as said:
			got = (hold('t', ['e'], runs=lambda t, i, j: {'e': same}, ratios={'e': rate}), hold('t', ['f'], runs=lambda t, i, j: {'f': slow}, ratios={'f': rate}),
				hold('t', ['f'], runs=lambda t, i, j: {'f': slow}), hold('t', ['g'], runs=lambda t, i, j: {'g': slow}, ratios={}))
		text = said.getvalue()
		if got != (0, 1, 0, 0) or not text.rstrip().endswith("0 of 1 experiments' instructions held to " + PACE + ': 1 with no ratio'):
			print(f'check_pace --self-test: counts of another processor: {got}, {text!r}')
			bad += 1
		# (Stage 1118) main's own ARM figures beside a branch's: as dear as main let through, dearer than main refused
		at = lambda k: {'sha': 'm', 'said': 'x', 'figures': {'f': {'work_all': slow['work_all'] * k, 'work_most': slow['work_most'] * k}}}
		with contextlib.redirect_stdout(io.StringIO()) as said:
			got = [hold('t', ['f'], runs=lambda t, i, j: {'f': slow}, ratios={'f': rate}, beside=at(k)) for k in (1.0, 0.7)]
		if got != [0, 1] or said.getvalue().count('check_pace: dearer: f\n') != 1:
			print(f"check_pace --self-test: main's figures of another processor: {got}, {said.getvalue()!r}")
			bad += 1
		if ratios_of({'e': {'work_all': 80, 'of_record': 9}, 'z': {'work_all': 1}}, {'e': {'work_all': 100}}) != {'e': {'work_all': 0.8}}:
			print('check_pace --self-test: the ratios of two machines')
			bad += 1
		# (Stage 1074) a hold beside main's own figures: as dear as main (and 5 %) let through, said; dearer than that, or
		# where main itself holds its record, or another figure than main's dear one: refused; without main's: as before
		mild = {**good, 'work_all': 1500, 'work_most': 100}
		main_at = lambda w, m=100: {'sha': 'abc', 'said': 'Chem: Stage 9', 'figures': {'e': {'work_all': w, 'work_most': m}}}
		for what, run, beside, want in (('as dear as main', mild, main_at(1480), 0), ('main holds', mild, main_at(1200), 1),
				('dearer than main', {**mild, 'work_all': 1600}, main_at(1480), 1), ('no figures', mild, None, 1),
				('another figure', {**mild, 'work_most': 140}, main_at(1480), 1), ('another experiment', mild, {'figures': {'x': {}}}, 1)):
			json.dump({'rules': r9, 'experiments': {'e': {**good, 'work_all': 1000, 'work_most': 100}}}, open(PACE, 'w'))
			with contextlib.redirect_stdout(io.StringIO()) as said:
				os.environ['PACE_DEARER'] = os.path.join(d, f'dearer-{what}')  # (Stage 1127)
				got = hold('t', ['e'], runs=lambda t, i, j: {'e': run}, beside=beside)
				named = os.path.exists(os.environ.pop('PACE_DEARER'))
			if named != bool(want) or got != want or ("main's own: e:" in said.getvalue() and 'Chem: Stage 9' in said.getvalue()) != (what in ('as dear as main', 'another figure')):
				print(f'check_pace --self-test: a hold beside main: {what}: {got}, {said.getvalue()!r}')
				bad += 1
		# (Stage 974) a floor over its record, beside main's tip's survey: main as dear (within the margin) is main's own,
		# the old ceiling kept and nothing refused; worse than main's refused; no main's figures, refused as before
		rec = {'all_steps': 100, 'most_steps': 10, 'samples': 5, 'worst': 9.0, 'work_all': 1000, 'work_most': 100}
		row = lambda i, w: {'id': i, 'ended': 'complete', **rec, 'work_all': w}
		survey, mains_path = os.path.join(d, 's.json'), os.path.join(d, 'm.json')
		for what, merged, main, want, kept in (('main as dear', 1600, 1500, 0, 1000), ('worse than main', 2200, 1500, 1, None),
				('no main', 1600, None, 1, None), ('main holds', 1600, 1000, 1, None), ('not over', 1100, None, 0, 1000)):
			json.dump({'rules': r9, 'experiments': {'b': dict(rec)}}, open(PACE, 'w'))
			json.dump([row('b', merged)], open(survey, 'w'))
			json.dump([row('b', main)] if main else [], open(mains_path, 'w'))
			with contextlib.redirect_stdout(io.StringIO()) as said:
				got = record([survey], update=True, beside=mains_path)
			after = json.load(open(PACE))['experiments']['b']
			if got != want or (kept is not None and after['work_all'] != kept) or (("main's own: b: work_all 1.60" in said.getvalue()) != (what == 'main as dear')):
				print(f'check_pace --self-test: a floor beside main\'s: {what}: {got}, {after}, {said.getvalue()!r}')
				bad += 1
		# (Stage 1109) just over the limit (1250): the least of three runs held; dear in every run, or far over in the first
		# (played once): refused; a run of other steps is not this build's; a floor's survey the same
		six = {**good, 'work_most': 100}
		for what, works, want, runs_want in (('noise', (1261, 1239), 0, 2), ('noise twice', (1261, 1260, 1234), 0, 3), ('dear', (1261, 1260, 1262), 1, 3),
				('far over', (1400, 1000), 1, 1), ('under', (1240, 1000), 0, 1), ('no second run', (1261, None, None), 1, 3), ('other steps', (1261, -1000, -1000), 1, 3)):
			def one(k):
				w_ = works[min(k, len(works) - 1)]
				return None if w_ is None else {**six, 'work_all': abs(w_), 'all_steps': six['all_steps'] + (w_ < 0)}
			ran = []
			def runs_(t, i, j):
				ran.append(i)
				return {'e': one(len(ran) - 1)}
			for how in ('hold', 'record'):
				ran.clear()
				json.dump({'rules': r9, 'experiments': {'e': {**good, 'work_all': 1000, 'work_most': 100}}}, open(PACE, 'w'))
				with contextlib.redirect_stdout(io.StringIO()) as said:
					if how == 'hold':
						got = hold('t', ['e'], runs=runs_)
					else:
						json.dump([{**runs_('t', ['e'], 1)['e'], 'id': 'e', 'samples': 5, 'worst': 9.0}], open(survey, 'w'))
						got = record([survey], update=True, again=lambda i: (lambda g: g and {**g, 'samples': 5})(runs_('t', [i], 1)['e']))
				if got != want or len(ran) != runs_want or ('just over: played' in said.getvalue()) != (runs_want > 1):
					print(f'check_pace --self-test: just over its limit, {how}: {what}: {got} after {len(ran)} runs, {said.getvalue()!r}')
					bad += 1
		# (its other figure, within its limit, is lower in the second run: the ceiling is the first run's)
		json.dump({'rules': r9, 'experiments': {'e': {**good, 'work_all': 1000, 'work_most': 100}}}, open(PACE, 'w'))
		first = {**good, 'id': 'e', 'samples': 5, 'worst': 9.0, 'work_all': 1261, 'work_most': 98}
		json.dump([first], open(survey, 'w'))
		with contextlib.redirect_stdout(io.StringIO()):
			got = record([survey], update=True, again=lambda i: {**first, 'work_all': 1239, 'work_most': 90})
		after = json.load(open(PACE))['experiments']['e']
		if got != 0 or (after['work_all'], after['work_most']) != (1000, 98):
			print(f'check_pace --self-test: played again, no ceiling lowered by it: {got}, {after}')
			bad += 1
		# (Stage 969) other points than the record's, with and without `owed`: named, not held, not "ok", and failing;
		# an owed one not told it is no longer dearer
		json.dump({'rules': r9, 'experiments': {'p': {**w, 'points': 'abc'}, 'q': {**w, 'points': 'abc', 'owed': {'why': 'since Stage 1', **w}}, 'e': dict(w)}}, open(PACE, 'w'))
		moved = {**cheap, 'points': 'abd'}
		with contextlib.redirect_stdout(io.StringIO()) as said:
			got = hold('t', ['p', 'q', 'e'], runs=lambda t, i, j: {'p': moved, 'q': moved, 'e': cheap})
		text = said.getvalue()
		if got != 1 or text.count('not compared: played from other points') != 2 or 'no longer dearer' in text \
				or not text.rstrip().endswith('1 of 3 experiments\' instructions held to ' + PACE + ': 2 not compared'):
			print(f'check_pace --self-test: other points in a hold: {got}, {text!r}')
			bad += 1
		# (Stage 1344) a step cap missed is said by a hold and fails none (946's hydrate, 664 steps for 250, was seen by nobody)
		with contextlib.redirect_stdout(io.StringIO()) as said:
			got = hold('t', ['e'], runs=lambda t, i, j: {'e': {**cheap, 'all_steps': 9 * w['all_steps']}})
		if got != 0 or said.getvalue().count('steps over the cap') != 1 or f'"e": [{9 * w["all_steps"]}, ' not in said.getvalue():
			print(f'check_pace --self-test: a step cap missed in a hold: {got}, {said.getvalue()!r}')
			bad += 1
	PACE = saved
	# (Stage 820) the parts' points against the golden record's: alike, made again (670's alum), one part left, none
	pts = lambda *ds: '\n'.join(json.dumps({'point': {'digest': d * 16}}) for d in ds) + '\n'
	of = lambda *ds: {'points': ''.join((d * 16)[:12] for d in ds), 'samples': 30}
	for what, rows, count, text, fires in (
			('alike', {'a': {'samples': 90, 'parts': [of('1', '2')] * 3}}, 3, pts('1', '2'), 0), ('made again', {'a': {'samples': 90, 'parts': [of('1', '2')] * 3}}, 3, pts('1', '3'), 1),
			('one part of three', {'a': {'samples': 90, 'parts': [of('1', '2')] * 2 + [of('1', '3')]}}, 3, pts('1', '2'), 1),
			('a part fewer', {'a': {'samples': 90, 'parts': [of('1', '2')] * 2}}, 3, pts('1', '2'), 1), ("parts past their ends", {'a': {'samples': 45, 'parts': [of('1', '2')] * 3}}, 3, pts('1', '2'), 1), ('no pace', {}, 3, pts('1'), 0), ('whole', {'a': {}}, 1, '', 0)):
		if len(points_apart(rows, {'a': count}, lambda i: text)) != fires:
			bad += 1
			print(f'check_pace --self-test: points: {what}: {points_apart(rows, {"a": count}, lambda i: text)}')
	# (Stage 873) a part over its record's: main's own where main's is as dear (within the margin), else the merge's
	rec = {'work_all': 100, 'work_most': 10, 'x100': {'work_all': 100, 'work_most': 10}}
	at = lambda w: {'work_all': w, 'work_most': 10, 'x100': {'work_all': w, 'work_most': 10}}
	for what, part, mains, want in (('main as dear', at(138), at(130), True), ('worse than main', at(170), at(130), False),
			('main holds', at(138), at(100), False), ('main unknown', at(138), None, False), ('no x100 on main', at(138), {'work_all': 130, 'work_most': 10}, False)):
		if main_own(part, mains, rec, 0.25) != want:
			bad += 1
			print(f"check_pace --self-test: main's own: {what}")
	# (Stage 940) a re-cut held to main's build on the same cut, 25 %, both caps; recorded with WHY only
	m = {'all_steps': 100, 'most_steps': 10, 'samples': 50, 'work_all': 100, 'work_most': 10,
		 'x100': {'all_steps': 100, 'most_steps': 10, 'samples': 50, 'work_all': 100, 'work_most': 10}}
	up = lambda key, f, cap=None: {**m, key: m[key] * f} if cap is None else {**m, cap: {**m[cap], key: m[cap][key] * f}}
	for what, part, mains, want in (('as main', m, m, []), ('within', up('work_all', 1.2), m, []),
			('over', up('work_all', 1.3), m, ['work_all 1.30 of main\'s']),
			('over at 100x', up('all_steps', 1.3, 'x100'), m, ['at 100x: all_steps 1.30 of main\'s']),
			('main unknown', m, None, None), ('main has no 100x', m, {k: v for k, v in m.items() if k != 'x100'}, None)):
		if recut_over(part, mains, 0.25) != want:
			bad += 1
			print(f"check_pace --self-test: re-cut: {what}: {recut_over(part, mains, 0.25)}")
	with tempfile.TemporaryDirectory() as d:
		saved_pace, PACE = PACE, os.path.join(d, 'pace.json')
		try:
			old_parts = [{**m, 'work_all': 50}, {**m, 'work_all': 50}]
			for what, mains, why, want, ceiling in (('recorded', [m, m], 'the user, q529', 0, 120),
					('no WHY', [m, m], None, 1, 50), ('over main', [m, up('work_all', 0.8)], 'w', 1, 50),
					('main short', [m], 'w', 1, 50)):
				json.dump({'rules': {'work_over': 0.25}, 'experiments': {'alum': {**m, 'samples': 100, 'parts': old_parts}}}, open(PACE, 'w'))
				runs = os.path.join(d, 'runs.jsonl')
				with open(runs, 'w') as f:
					for k in range(2):
						f.write(json.dumps({**up('work_all', 1.2), 'id': 'alum', 'part': k, 'parts_of': 2, 'ended': 'complete', 'points': 'p'}) + '\n')
				with contextlib.redirect_stdout(io.StringIO()):
					code = record_parts([runs], why, recut={'alum': mains})
				got = json.load(open(PACE))['experiments']['alum']['parts']
				if code != want or got[0]['work_all'] != ceiling or (want == 0) != ('work_why' in got[0]):
					bad += 1
					print(f"check_pace --self-test: re-cut recorded: {what}: {code}, {got[0]}")
		finally:
			PACE = saved_pace
		# (Stage 1910) a part resumed otherwise than its build plays it: the whole play's figures, whoever they help
		run = lambda k, s, steps, w: {**up('work_all', w), 'id': 'alum', 'part': k, 'parts_of': 2, 'ended': 'complete', 'points': 'p', 'lab_s': s, 'lab_steps': steps}
		good = {0: run(0, 900, 5000, 1.0), 1: run(1, 1740, 2000, 1.0)}
		for what, resumed, want, work in (('resumed rightly', {0: good[0], 1: run(1, 1760, 2010, 0.9)}, 0, 90),
				('resumed wrongly', {0: good[0], 1: run(1, 1055, 1300, 0.6)}, 1, 100), ('its steps alone', {0: good[0], 1: run(1, 1740, 1900, 0.6)}, 1, 100),
				('the whole is the worse for who asks', {0: good[0], 1: run(1, 2600, 3100, 1.6)}, 1, 100),
				('its time not said', {0: good[0], 1: {k: v for k, v in good[1].items() if k != 'lab_s'}}, 1, 100)):
			same = whole_where_apart(resumed, good)
			if same is None or len(same[1]) != want or same[0][1]['work_all'] != work or same[0][0] != good[0] or want and 'part 1' not in same[1][0]:
				bad += 1
				print(f"check_pace --self-test: whole_where_apart: {what}: {same}")
		if whole_where_apart(good, {0: good[0]}) is not None or whole_where_apart(good, {0: good[0], 1: {**good[1], 'ended': 'stuck'}}) is not None:
			bad += 1
			print('check_pace --self-test: whole_where_apart: a whole play that did not end was taken')
		try:  # and recorded: main's said in WHY; this build's own whole held to main's, also where it is the dearer
			PACE = os.path.join(d, 'pace.json')
			for what, mine, mains, want in (('main by its whole', good, [m, {**m, 'whole': "part 1 is the whole play's (x)"}], 0),
					('own whole dearer', {0: good[0], 1: run(1, 2600, 3100, 1.6)}, [m, m], 1), ('no whole play', None, [m, m], 1)):
				json.dump({'rules': {'work_over': 0.25}, 'experiments': {'alum': {**m, 'samples': 100, 'parts': old_parts}}}, open(PACE, 'w'))
				with open(os.path.join(d, 'runs.jsonl'), 'w') as f:
					f.write(''.join(json.dumps(good[k]) + '\n' for k in (0, 1)))
				said = io.StringIO()
				with contextlib.redirect_stdout(said):
					code = record_parts([os.path.join(d, 'runs.jsonl')], 'the user, q529', recut={'alum': mains}, whole={'alum': mine} if mine else {})
				got = json.load(open(PACE))['experiments']['alum']['parts'][1]
				if code != want or want == 0 and "main's part 1 is the whole play's" not in got.get('work_why', '') or want and got != old_parts[1]:
					bad += 1
					print(f"check_pace --self-test: a re-cut by the whole play: {what}: {code}, {got}: {said.getvalue()}")
		finally:
			PACE = saved_pace
		for what, counts, off in (('as main', [95, 70, 65, 90], False), ('a sample lost at each cut', [94, 69, 64, 89], False),
				('946: two parts past their ends', [313, 221, 64, 87], True), ('1280: one', [101, 220, 62, 94], True), ('a stretch lost', [95, 70, 90], True)):
			if bool(parts_sum_apart({'samples': 320}, [{'samples': c} for c in counts])) != off:  # (Stage 1300)
				bad += 1
				print(f"check_pace --self-test: the parts' sum: {what}")
		try:  # (Stage 1300) a part that missed its end is not recorded, re-cut or not; one that stood on it is
			PACE = os.path.join(d, 'pace.json')
			for missed, recut, want in ((None, None, 0), (1, None, 1), (1, {'alum': [m, m]}, 1)):
				json.dump({'rules': {'work_over': 0.25}, 'experiments': {'alum': {**m, 'samples': 100, 'parts': old_parts}}}, open(PACE, 'w'))
				before = open(PACE).read()
				with open(os.path.join(d, 'runs.jsonl'), 'w') as f:
					for k in range(2):
						f.write(json.dumps({**m, 'work_all': 50, 'id': 'alum', 'part': k, 'parts_of': 2, 'ended': 'complete', 'points': 'p',
							**({'missed_end': True} if k == missed else {})}) + '\n')
				said = io.StringIO()
				with contextlib.redirect_stdout(said):
					code = record_parts([os.path.join(d, 'runs.jsonl')], 'w', recut=recut)
				if code != want or want and (open(PACE).read() != before or 'part 1 never stood' not in said.getvalue()):
					bad += 1
					print(f"check_pace --self-test: a part that missed its end: {missed}, {code}: {said.getvalue()}")
		finally:
			PACE = saved_pace
	print('check_pace --self-test:', 'ok' if bad == 0 else f'{bad} wrong')
	return 1 if bad else 0


if __name__ == '__main__':
	a = sys.argv[1:]
	if a == ['--self-test']:
		sys.exit(self_test())
	if len(a) >= 2 and a[0] == '--slots-for':  # (Stage 1159) MOST [ID...]: the slots a hold of them needs
		most = int(a[1]) if a[1].isdigit() else 1
		root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
		try:
			with open(os.path.join(root, 'data', 'pace.json'), encoding='utf-8') as f:
				ids = a[2:] if a[2:] and a[2:] != ['long'] else (None if a[2:] == ['long'] else shorts(json.load(f)['experiments']))
		except (OSError, ValueError, KeyError):
			ids = None
		print(slots_for(ids, most) if ids else most)
		sys.exit(0)
	if a == ['--paid-from-history']:  # (Stage 1501) once: who last owed each row whose `owed` was dropped before `paid` was kept
		root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
		shas = subprocess.run(['git', 'log', '--format=%H', '--', PACE], cwd=root, capture_output=True, text=True).stdout.split()
		versions = []
		for sha in shas:
			try:
				versions.append(json.loads(subprocess.run(['git', 'show', f'{sha}:{PACE}'], cwd=root, capture_output=True, text=True).stdout)['experiments'])
			except (ValueError, KeyError):
				continue
		with open(os.path.join(root, PACE), encoding='utf-8') as f:
			pace = json.load(f)
		given = paid_from_history(pace['experiments'], versions)
		for i in given:
			print(f"check_pace: {i}: last owed by: {pace['experiments'][i]['paid']['why'][:120]}")
		with open(os.path.join(root, PACE), 'w', encoding='utf-8') as f:
			json.dump(pace, f, indent='\t')
			f.write('\n')
		sys.exit(0)
	if a == ['--covered']:
		root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
		with open(os.path.join(root, 'data', 'pace.json'), encoding='utf-8') as f:
			record = json.load(f)
		with open(os.path.join(root, 'data', 'experiments.json'), encoding='utf-8') as f:
			catalogue = json.load(f)['experiments']
		golden = [e['id'] for e in catalogue if e.get('tutorial') is not None and os.path.exists(os.path.join(root, 'bench', 'verify', f"{e['id']}.jsonl"))]
		missing = uncovered(golden, record)
		print('\n'.join(f'check_pace: {i} has a golden record and no pace record, nor a reason in data/pace.json "unpaced" '
						 f'(tools/pace_survey.py, then check_pace.py --update)' for i in missing) or f'check_pace: every one of {len(golden)} golden records paced or said why not')
		sys.exit(bool(missing))
	if a == ['--points']:
		verify = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'bench', 'verify')
		with open(os.path.join(os.path.dirname(os.path.dirname(verify)), 'data', 'pace.json'), encoding='utf-8') as f, \
				open(os.path.join(verify, 'parts.json'), encoding='utf-8') as g:
			experiments, parts = json.load(f)['experiments'], json.load(g)

		def text(i):
			with open(os.path.join(verify, f'{i}.points.jsonl'), encoding='utf-8') as h:
				return h.read()
		apart = points_apart(experiments, parts, text)
		print('\n'.join(f'check_pace: {x}' for x in apart) or f'check_pace: {len(parts)} records in parts, their pace from their points')
		sys.exit(bool(apart))
	if len(a) >= 2 and a[0] == '--record':
		sys.exit(record(a[1:]))
	if len(a) >= 2 and a[0] == '--update':
		beside = None
		if '--beside' in a:  # (Stage 974) main's tip's survey of the experiments over their records
			k = a.index('--beside')
			beside, a = a[k + 1], a[:k] + a[k + 2:]
		sys.exit(record(a[1:], update=True, beside=beside, again=lambda i: played('native/build-core/chem_tool', [i], 1).get(i)))
	if len(a) >= 2 and a[0] == '--make-parts':
		beside = None
		if '--beside' in a:  # (Stage 873) main's tip's parts (--parts-figures' JSON)
			k = a.index('--beside')
			beside, a = json.load(open(a[k + 1])), a[:k] + a[k + 2:]
		recut, why = None, None
		if '--recut' in a:  # (Stage 940) main's build's parts on this cut (train.py main-parts), and the user's words
			k = a.index('--recut')
			recut, a = json.load(open(a[k + 1])), a[:k] + a[k + 2:]
			if '--why' in a:
				k = a.index('--why')
				why, a = ' '.join(a[k + 1:]).strip() or None, a[:k]
		sys.exit(make_parts(a[1], a[2:], why=why, beside=beside, recut=recut))
	if len(a) >= 3 and a[0] == '--parts-figures':  # (Stage 873)
		got = parts_figures(a[1], [i for i in a[2:] if i != '--whole'], whole='--whole' in a)
		print(json.dumps(got) if got is not None else '')
		sys.exit(0 if got is not None else 1)
	if len(a) >= 2 and a[0] == '--hold':  # (Stage 676)
		ratios = None
		if '--arm' in a:  # (Stage 997)
			a.remove('--arm')
			ratios = json.load(open(ARM))['ratios'] if os.path.exists(ARM) else {}
		beside = os.environ.get('PACE_BESIDE')  # (Stage 1074) a land's: main's own figures (tools/land.py main_pace)
		sys.exit(hold(a[1], a[2:], int(os.environ.get('SLOTS_HELD') or 6), beside=json.load(open(beside)) if beside else None, ratios=ratios))
	if len(a) == 5 and a[0] == '--ratios':  # (Stage 997) ARM_SAID MAC_SAID ARM_COMPILER MAC_COMPILER
		sides = []
		for f in a[1:3]:
			sides.append({k: v for m in re.finditer(r'^check_pace: figures (\{.*\})$', open(f).read(), re.M) for k, v in json.loads(m[1]).items()})
		with open(ARM, 'w') as f:
			f.write(json.dumps({'arm': a[3], 'mac': a[4], 'ratios': ratios_of(*sides)}, indent=1, sort_keys=True) + '\n')
		sys.exit(0)
	if len(a) >= 2 and a[0] == '--work':
		a, why, owed, run = said_flags(a, ('--why', '--owed', '--paid-on'))  # (Stage 1459: --owed after --why went into the why)
		try:
			paid = paid_on(run) if run else ()  # (Stage 1539)
		except (OSError, ValueError) as e:
			sys.exit(f'check_pace: !! PAID={run}: {e}: nothing written')
		if run:
			print(f"check_pace: run {run} counted as paid: {', '.join(sorted(paid)) or 'none'}")
		if '--whole' in a:
			a.remove('--whole')
			sys.exit(whole_again(a[1], a[2:], why, owed, int(os.environ.get('SLOTS_HELD') or 6)))
		sys.exit(write_work(a[1], a[2:], why, int(os.environ.get('SLOTS_HELD') or 6), owed=owed, paid=paid))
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
