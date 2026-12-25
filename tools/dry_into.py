#!/usr/bin/env python3
"""What every salt a bench can make dries into (Stage 1519, docs/TDD_1519_DRY_INTO.md; the review ledger's C-25).

A solution boiled down or left to dry gives its ions up to a solid. A pair of ions with no solid in data/species.json
has nowhere to go: its solution stays a liquid at any heat (the ledger's C-14: liquid water at 491 C over cobalt
nitrate), whatever holds past the activity model's range. This lists, for every cation and anion that some bench's
vessels can bring together, the solids of the pair: a solid whose formula is the pair's, neutral, with any water of
its own (a hydrate), or less the water two hydroxides give up (an oxide). A pair with none is printed, unless
data/dry_into.json declares where it goes instead (a gas that leaves, a melt), with its reason.

A LIST, not yet a gate (the Simulation group's lead, 2026-12-25): it names many pairs today, and fails nothing. It
turns into a failure (--strict) once each pair has a solid or a declared line.

A speciated ion (CuOH+, HSO4-, a complex) counts as the ions of its basis: a solution has somewhere to go where its
basis pair has. What the list does not see: ions a reaction makes on the bench (a metal in an acid), and how much of
a pair there is (an indicator's dye is a trace).

  tools/dry_into.py              the list; exit 0
  tools/dry_into.py --strict     exit 1 where a pair has neither a solid nor a declared line
  tools/dry_into.py --self-test  a solid taken out of the data is found missing; a declared pair is not listed
"""
import collections
import glob
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WATER = {'H': 2, 'O': 1}


def charge(formula):
	m = re.search(r'([+-])(\d+)$', formula)
	return (1 if m.group(1) == '+' else -1) * int(m.group(2)) if m else 0


def atoms(formula):
	"""A formula's atoms: Cu(NO3)2, CuSO4.5H2O, SO4-2 (the charge left off)."""
	total = collections.Counter()
	for part in re.sub(r'[+-]\d+$', '', formula).split('.'):
		m = re.match(r'^(\d+)(.*)$', part)
		times, part = (int(m.group(1)), m.group(2)) if m else (1, part)
		stack = [collections.Counter()]
		for tok in re.finditer(r'([A-Z][a-z]?)(\d*)|(\()|(\))(\d*)', part):
			if tok.group(1):
				stack[-1][tok.group(1)] += int(tok.group(2) or 1)
			elif tok.group(3):
				stack.append(collections.Counter())
			else:
				top, n = stack.pop(), int(tok.group(5) or 1)
				for e, k in top.items():
					stack[-1][e] += k * n
		for e, k in stack[0].items():
			total[e] += k * times
	return total


def neutral(cation, anion):
	"""The pair's smallest neutral formula's atoms."""
	zc, za = charge(cation), -charge(anion)
	g = math.gcd(zc, za)
	want = collections.Counter()
	for e, k in atoms(cation).items():
		want[e] += k * (za // g)
	for e, k in atoms(anion).items():
		want[e] += k * (zc // g)
	return want


def solids_of(cation, anion, solids):
	"""The solids the pair can dry into: its formula once or twice, with n waters more, or (a hydroxide's) fewer."""
	want = neutral(cation, anion)
	out = []
	for sid, a in solids:
		for times in (1, 2):
			rest = collections.Counter(a)
			rest.subtract({e: k * times for e, k in want.items()})
			rest = {e: k for e, k in rest.items() if k}
			waters = rest.get('O', 0)
			if not rest or (set(rest) == {'H', 'O'} and rest['H'] == 2 * waters and (waters > 0 or anion == 'OH-1')):
				out.append(sid)
				break
	return out


def contents_of(node):
	"""Every species id a bench's item holds, in its contents, its layers' and its sides'."""
	if isinstance(node, dict):
		for key, value in node.items():
			if key == 'contents' and isinstance(value, dict):
				yield from value
			else:
				yield from contents_of(value)
	elif isinstance(node, list):
		for value in node:
			yield from contents_of(value)


def survey(species, benches, declared):
	by_id = {s['id']: s for s in species}
	solids = [(s['id'], atoms(s['formula'])) for s in species if s['phase'] == 's' and not s.get('wall') and not s.get('retired')]
	# the ions a solution is made of: a speciated ion (CuOH+, HSO4-, a complex: its `basis`) is its basis ions'
	ions = sorted({s['formula'] for s in species if s['phase'] == 'aq' and charge(s['formula']) != 0 and list(s.get('ions') or {}) == [s['formula']] and 'basis' not in s})
	basis_of = {s['formula']: s['basis'] for s in species if 'basis' in s}
	pairs = collections.defaultdict(set)
	for name, bench in benches:
		cations, anions = set(), {'OH-1'}
		for sid in contents_of(bench):
			s = by_id.get(sid)
			if s is None:
				continue
			brings = set(s.get('ions') or {})
			if s['phase'] == 's':  # a crystal brings the ions it is made of
				brings |= {i for c in ions if charge(c) > 0 for n in ions if charge(n) < 0 and sid in solids_of(c, n, [(sid, atoms(s['formula']))]) for i in (c, n)}
			brings = {b for token in brings for b in basis_of.get(token, {token: 1})}
			for token in brings:
				(cations if charge(token) > 0 else anions if charge(token) < 0 else set()).add(token)
		for c in cations:
			for n in anions:
				pairs[(c, n)].add(name)
	rows = []
	for (c, n), where in pairs.items():
		into = solids_of(c, n, solids)
		line = next((d for d in declared if d['cation'] == c and d['anion'] == n), None)
		rows.append({'cation': c, 'anion': n, 'benches': sorted(where), 'solids': into, 'declared': line})
	return sorted(rows, key=lambda r: (-len(r['benches']), r['cation'], r['anion']))


def load():
	species = json.loads((ROOT / 'data/species.json').read_text())['species']
	benches = [(Path(p).stem, json.loads(Path(p).read_text())) for p in sorted(glob.glob(str(ROOT / 'data/benches/*.json')))]
	declared = json.loads((ROOT / 'data/dry_into.json').read_text())['declared']
	return species, benches, declared


def report(rows, out=sys.stdout):
	acids = [r for r in rows if r['cation'] == 'H+1']
	salts = [r for r in rows if r['cation'] != 'H+1']
	missing = [r for r in salts if not r['solids'] and not r['declared']]
	print(f"dry_into: {len(salts)} pairs of a cation and an anion that some bench can bring together: {sum(1 for r in salts if r['solids'])} have a solid, "
		f"{sum(1 for r in salts if not r['solids'] and r['declared'])} a declared line, {len(missing)} have nowhere to go (boiled dry, a liquid at any heat)", file=out)
	for r in missing:
		print(f"  {r['cation']:14s} {r['anion']:16s} in {len(r['benches']):3d} benches ({', '.join(r['benches'][:3])}{', ...' if len(r['benches']) > 3 else ''})", file=out)
	print(f"  (acids apart: the hydrogen ion with {len(acids)} anions; what an acid boiled down leaves is its own question)", file=out)
	return missing


def self_test():
	species, benches, declared = load()
	rows = survey(species, benches, declared)
	have = next(r for r in rows if r['cation'] != 'H+1' and len(r['solids']) == 1 and not r['declared'])
	without = [s for s in species if s['id'] != have['solids'][0]]
	again = survey(without, benches, declared)
	lost = next(r for r in again if (r['cation'], r['anion']) == (have['cation'], have['anion']))
	assert not lost['solids'], f"{have['solids'][0]} taken out, and {have['cation']} with {have['anion']} still has {lost['solids']}"
	assert lost in report(again, open('/dev/null', 'w')), 'a pair with no solid is not listed'
	told = survey(without, benches, declared + [{'cation': have['cation'], 'anion': have['anion'], 'into': 'x', 'why': 'x'}])
	assert all((r['cation'], r['anion']) != (have['cation'], have['anion']) for r in report(told, open('/dev/null', 'w'))), 'a declared pair is listed'
	assert atoms('CuSO4.5H2O') == collections.Counter({'Cu': 1, 'S': 1, 'O': 9, 'H': 10}) and atoms('Cu(NO3)2') == collections.Counter({'Cu': 1, 'N': 2, 'O': 6})
	assert solids_of('Ag+1', 'OH-1', [('silver_oxide', atoms('Ag2O'))]) == ['silver_oxide'], 'two hydroxides less a water are an oxide'
	assert solids_of('Na+1', 'Cl-1', [('silver_oxide', atoms('Ag2O')), ('ice', atoms('H2O'))]) == []
	print(f"dry_into self-test: ok ({have['solids'][0]} taken out is found missing; a declared pair is not listed)")


def main():
	if '--self-test' in sys.argv:
		self_test()
		return 0
	missing = report(survey(*load()))
	return 1 if missing and '--strict' in sys.argv else 0


if __name__ == '__main__':
	sys.exit(main())
