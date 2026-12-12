"""Stage 420 (GAME_SPEC §6 Its field; docs/TDD_420_FIELD.md; T-SEP-1): standard gravity is one constant,
`chem::STANDARD_GRAVITY` (native/core/include/chem/quantity.hpp). A column's laws read the column's own field
(`chem::field_at`), and what joins vessels or falls through the room reads the constant, so a copy of its value
written anywhere else in the game's code (9.80665 m/s^2, 980.665 cm/s^2) fails here: a law that took it could not be
given another field. Tests keep their own (a test's expectation is its own arithmetic).

    python3 -I tools/check_one_gravity.py [--self-test]   (from the repository's root; ctest one_gravity)
"""
import glob
import os
import re
import sys

HOME = os.path.join('native', 'core', 'include', 'chem', 'quantity.hpp')
LAYERS = ['native/core', 'native/game', 'native/capi', 'native/datagen', 'native/hosts']
VALUE = re.compile(r'(?<![0-9.])(?:9\.80665|980\.665)(?![0-9])')


def code_of(text):
	text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
	return re.sub(r'//[^\n]*', '', text)


def copies_in(text):
	"""the lines holding a copy of standard gravity's value, outside comments"""
	code = code_of(text)
	return [code.count('\n', 0, m.start()) + 1 for m in VALUE.finditer(code)]


def sources(root):
	out = []
	for layer in LAYERS:
		for ext in ('cpp', 'hpp', 'h', 'c', 'glsl', 'in'):
			out += glob.glob(os.path.join(root, layer, '**', '*.' + ext), recursive=True)
	return sorted(p for p in out if os.sep + 'tests' + os.sep not in p and not p.endswith(HOME))


def self_test():
	assert copies_in('constexpr double G = 9.80665;') == [1]
	assert copies_in('x;\nconst double g = 980.665 * y;') == [2]
	assert copies_in('// standard gravity, 9.80665 m/s^2\n/* 980.665 */') == []
	assert copies_in('double a = 19.80665, b = 9.806651, c = 0.980665;') == []
	assert copies_in('double g = chem::STANDARD_GRAVITY;') == []
	print('one_gravity self-test: ok')


def main():
	if '--self-test' in sys.argv:
		self_test()
		return 0
	root = os.getcwd()
	wrong = []
	for path in sources(root):
		with open(path, encoding='utf-8') as f:
			for line in copies_in(f.read()):
				wrong.append('%s:%d' % (os.path.relpath(path, root), line))
	if wrong:
		print('standard gravity written out again (read chem::STANDARD_GRAVITY, or a column\'s field by chem::field_at):')
		for w in wrong:
			print('  ' + w)
		return 1
	print('one_gravity: one constant (%d files)' % len(sources(root)))
	return 0


if __name__ == '__main__':
	sys.exit(main())
