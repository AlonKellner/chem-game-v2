"""Stage 182 (GAME_SPEC §13; docs/TDD_182_KINDS.md; the redesign's T-LAB-5, R-LAB-1): an item kind written as its
components (native/game/src/kinds.cpp: its name, footprint, terminals, what it reads, how a bench builds it, what it is
in the circuit, its view and its report) is asked by its entry, never tested by name. A test of such a kind
(`Kind::Electrode`, `kind == "electrode"`) outside its entry, its components' own code and the declarations fails here,
so the files a kind is written in cannot creep back. It prints, kind by kind, the files that still name it. Stage 184
adds four instruments' lab entries, Stage 185 their screen's: the screen's files (ui*.cpp, ui_impl.hpp) name none of
the nine (only their entries, ui_kinds.cpp).

    python3 -I tools/check_lab_kinds.py [--self-test]   (from the repository's root; ctest lab_kinds)
"""
import glob
import os
import re
import sys

# the kinds written as components (kinds.cpp's KINDS), as the enum and the bench name them
KINDS = {'Electrode': 'electrode', 'Meter': 'multimeter', 'Supply': 'supply', 'Led': 'led', 'Resistor': 'resistor',
	'Balance': 'balance', 'Spectro': 'spectrophotometer', 'Viewer': 'viewer', 'Thermal': 'thermal'}
# where a kind may be named: its entry, its components' code (the circuit's), the declarations (the enum and its names,
# the state's records, the formats' tables), and the screen's entries (Stage 183)
ALLOWED = {'kinds.cpp', 'kinds.hpp', 'lab_circuit.cpp', 'lab_impl.hpp', 'state_tables.cpp', 'schema_tables.cpp', 'ui_kinds.cpp', 'ui_kinds.hpp'}
def code_of(text):
	text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
	return re.sub(r'//[^\n]*', '', text)


def tests_in(text):
	"""(kind, line) for each test of a kind written as components"""
	code = code_of(text)
	out = []
	for enum, word in KINDS.items():
		for m in re.finditer(r'\bKind::%s\b' % enum, code):
			out.append((enum, code.count('\n', 0, m.start()) + 1))
		for m in re.finditer(r'\bkind\s*[!=]=\s*"%s"' % word, code):
			out.append((enum, code.count('\n', 0, m.start()) + 1))
	return out


def check(sources):
	wrong, files = [], {k: set() for k in KINDS}
	for path, text in sorted(sources.items()):
		name = os.path.basename(path)
		for kind, line in tests_in(text):
			files[kind].add(name)
			if name not in ALLOWED:
				wrong.append('%s:%d: tests a kind written as components (%s): ask its entry (kinds.hpp: kind_def, is_rod)' % (path, line, kind))
	return wrong, files


def main():
	sources = {}
	for path in sorted(glob.glob('native/game/src/*.cpp') + glob.glob('native/game/src/*.hpp')):
		with open(path, encoding='utf-8') as f:
			sources[path] = f.read()
	if '--self-test' in sys.argv:
		bad = dict(sources)
		bad['native/game/src/made_up.cpp'] = 'if (x.kind == Kind::Supply) {}\nif (v.kind == "led") {}\n// Kind::Meter in a comment\nif (x.kind == Kind::Balance) {}\nif (v.kind == "thermal") {}\n'
		# (Stage 185) a screen's file: a circuit kind and an instrument are refused there alike
		bad['native/game/src/ui_made_up.cpp'] = 'if (v.kind == "multimeter") {}\nif (v.kind == "spectrophotometer") {}\nif (x.kind == Kind::Viewer) {}\n'
		wrong, _ = check(bad)
		found = [w for w in wrong if 'made_up.cpp' in w]
		if len(found) != 7 or sum('ui_made_up.cpp' in w for w in found) != 3:
			print('lab_kinds self-test: found %d of the 7 tests made up (%d of 3 in a screen file)' % (len(found), sum('ui_made_up.cpp' in w for w in found)))
			return 1
		print('lab_kinds self-test: ok')
		return 0
	wrong, files = check(sources)
	for w in wrong:
		print(w)
	for kind, names in files.items():
		print('%s: named in %d files (%s)' % (KINDS[kind], len(names), ', '.join(sorted(names))))
	return 1 if wrong else 0


if __name__ == '__main__':
	sys.exit(main())
