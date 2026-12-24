#!/usr/bin/env python3
"""GAME_SPEC §20 written from data/simplifications.json (Stage 223, docs/TDD_223_TRUST_PAGE.md).

The declared simplifications are data: each one's text, its error, what it is about and the facts of an experiment
it touches (an experiment's trust page lists those that touch it: lab::trust). GAME_SPEC §20 is their table, written
from the data. Edit the data, then `--write`.

  tools/simplifications.py            check: §20 is what the data writes (ctest simplifications_drift); exit 1 where not
  tools/simplifications.py --write    write §20 from the data
  tools/simplifications.py --self-test  a row changed in §20 by hand alone is found, and so is one left out
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADING = '## 20. Declared simplifications of the demo'
NOTE = ('(Written from `data/simplifications.json` by `tools/simplifications.py --write`: edit the data, where each '
        'row also says what it is about and which experiments it touches; Stage 223, an experiment\'s trust page.)')


def table(data):
	rows = data['simplifications']
	out = [HEADING, '', NOTE, '', '| Simplification | Size of the error |', '|---|---|']
	for r in rows:
		out.append('| ' + r['text'] + ' | ' + r['error'] + ' |')
	return '\n'.join(out) + '\n'


def section(spec):
	"""§20's text and where it starts: it runs from its heading to the next heading of its level, or the end"""
	at = spec.find(HEADING)
	if at < 0:
		return None, -1, -1
	end = spec.find('\n## ', at + len(HEADING))
	end = len(spec) if end < 0 else end + 1
	return spec[at:end], at, end


def differs(spec, data):
	""""" where §20 is the data's; else what differs first"""
	now, _, _ = section(spec)
	if now is None:
		return 'GAME_SPEC.md has no "' + HEADING + '"'
	want = table(data)
	if now == want:
		return ''
	a, b = now.split('\n'), want.split('\n')
	for i in range(max(len(a), len(b))):
		x = a[i] if i < len(a) else '(none)'
		y = b[i] if i < len(b) else '(none)'
		if x != y:
			return 'line %d of §20: GAME_SPEC has\n  %s\nthe data writes\n  %s' % (i + 1, x[:300], y[:300])
	return 'they differ'


def main(argv):
	spec_path, data_path = ROOT / 'GAME_SPEC.md', ROOT / 'data' / 'simplifications.json'
	data = json.loads(data_path.read_text())
	spec = spec_path.read_text()
	if '--write' in argv:
		now, at, end = section(spec)
		if now is None:
			print('GAME_SPEC.md has no "' + HEADING + '"')
			return 1
		spec_path.write_text(spec[:at] + table(data) + spec[end:])
		print('GAME_SPEC §20: %d simplifications written from %s' % (len(data['simplifications']), data_path.name))
		return 0
	if '--self-test' in argv:
		why = differs(spec, data)
		if why:
			print('self-test needs §20 current first: ' + why)
			return 1
		rows = data['simplifications']
		# (Stage 1111, Flow) --write touches §20 alone: the Version line and every other section as they were
		now, at, end = section(spec)
		shuffled = dict(data, simplifications=list(reversed(rows)))
		again = spec[:at] + table(shuffled) + spec[end:]
		_, at2, end2 = section(again)
		assert again[:at2] == spec[:at] and again[end2:] == spec[end:] and again != spec, '--write reached past §20'
		edited = spec.replace('| ' + rows[3]['text'], '| ' + rows[3]['text'] + ' (edited)', 1)
		dropped = json.loads(json.dumps(data))
		dropped['simplifications'].pop(5)
		found = [bool(differs(edited, data)), bool(differs(spec, dropped))]
		if found != [True, True]:
			print('self-test: not found (an edit in §20 alone, a row the data dropped):', found)
			return 1
		print('self-test: a row edited in §20 alone and a row dropped from the data are each found')
		return 0
	why = differs(spec, data)
	if why:
		print('GAME_SPEC §20 is not what data/simplifications.json writes (tools/simplifications.py --write): ' + why)
		return 1
	print('GAME_SPEC §20: the %d simplifications of the data' % len(data['simplifications']))
	return 0


if __name__ == '__main__':
	sys.exit(main(sys.argv[1:]))
