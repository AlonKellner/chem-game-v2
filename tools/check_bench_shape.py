"""Stage 134 (GAME_SPEC §13, A taller bench; docs/TDD_134_TALLER_BENCH.md): every bench in data/benches has the
screen's shape, its columns its rows times 28/15 rounded ("The bench must always have the same width/height ratio
which fits the screen. Higher means wider as well"), and 30 rows at least, unless it says why it is smaller
(`"smaller": "..."`: "Specific benches are allowed to be smaller, but it's never the default").

    python3 -I tools/check_bench_shape.py [--self-test]   (from the repository's root; ctest bench_shape)
"""
import glob
import json
import os
import sys

ROWS_LEAST = 30


def faults(bench):
	out = []
	grid = bench.get('grid')
	if not (isinstance(grid, list) and len(grid) == 2 and all(isinstance(v, int) and v > 0 for v in grid)):
		return ['no grid of [columns, rows]']
	cols, rows = grid
	if cols != round(rows * 28 / 15):
		out.append('%d x %d is not the screen\'s shape: %d rows want %d columns' % (cols, rows, rows, round(rows * 28 / 15)))
	if rows < ROWS_LEAST and not (isinstance(bench.get('smaller'), str) and bench['smaller'].strip()):
		out.append('%d rows, under %d, with no "smaller" saying why' % (rows, ROWS_LEAST))
	return out


def main():
	if '--self-test' in sys.argv:
		# it fires on a bench of the old shape, on one too wide, on one too small that says nothing; not on one that says
		assert faults({'grid': [28, 15]}), 'a 28 x 15 bench passed'
		assert faults({'grid': [60, 30]}), 'a 60 x 30 bench passed'
		assert faults({'grid': [56, 30]}) == []
		assert faults({'grid': [75, 40]}) == []
		assert faults({'grid': [28, 15], 'smaller': 'a single beaker'}) == []
		assert faults({}), 'a bench with no grid passed'
		print('bench_shape self-test: ok')
		return 0
	bad = 0
	paths = sorted(glob.glob('data/benches/*.json'))
	for path in paths:
		for fault in faults(json.load(open(path))):
			print('%s: %s' % (os.path.basename(path), fault))
			bad += 1
	print('bench_shape: %d benches, %d faults' % (len(paths), bad))
	return 1 if bad else 0


if __name__ == '__main__':
	sys.exit(main())
