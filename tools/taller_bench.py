"""Stage 134 (docs/TDD_134_TALLER_BENCH.md): every bench made taller, once. Each bench in data/benches goes to at least
30 rows and the screen's shape (its columns its rows times 28/15, rounded); its items keep their places by the
bench's foot (their rows moved by the rows it gained) and stand in its middle (their columns moved by half the columns
it gained); its setup's squares and tubing paths move with them, and its tutorials' and the plays' squares and
commands. The files are edited as text (half of them are laid out by hand), each checked to parse after.

    python3 tools/taller_bench.py [--dry]      (from the repository's root)

Stage 102's two benches (torricelli.json, manometer.json) are made by tools/columns_benches.py, which gives them
their grids itself: they are left alone here.
"""
import glob
import json
import os
import re
import sys

ROWS_LEAST = 30
SQUARE_CM = json.load(open('data/glassware.json'))['square_mm'] / 10.0
GENERATED = {'torricelli.json', 'manometer.json'}


def shape(cols, rows):
	rows_new = max(ROWS_LEAST, rows)
	return round(rows_new * 28 / 15), rows_new


def shift_of(bench):
	cols, rows = bench.get('grid', [28, 15])
	cols_new, rows_new = shape(cols, rows)
	return (cols_new - cols) // 2, rows_new - rows, [cols_new, rows_new]


PAIR = r'\[\s*(-?\d+)\s*,\s*(-?\d+)\s*\]'


def moved_at(text, dc, dr):
	# every "at": [c, r] (an item's square, a command's square): no other key holds a pair named so
	return re.sub(r'("at"\s*:\s*)' + PAIR, lambda m: '%s[%d, %d]' % (m.group(1), int(m.group(2)) + dc, int(m.group(3)) + dr), text)


def moved_squares(text, dc, dr):
	return re.sub(r'"square:(-?\d+),(-?\d+)"', lambda m: '"square:%d,%d"' % (int(m.group(1)) + dc, int(m.group(2)) + dr), text)


def moved_points(text, dc):
	# a play's or tutorial's "tubing-point:x,z" (x cm from the bench's left edge, z cm up from its foot): x by dc squares
	return re.sub(r'"tubing-point:(-?[\d.]+),(-?[\d.]+)"',
				  lambda m: '"tubing-point:%s,%s"' % (('%.3f' % (float(m.group(1)) + dc * SQUARE_CM)).rstrip('0').rstrip('.'), m.group(2)), text)


def moved_paths(data, dc):
	# a tubing's path: points (x cm from the bench's left edge, z cm up from its foot): x by dc squares
	count = 0
	for command in data.get('setup', []):
		if 'path' in command:
			command['path'] = [[round(p[0] + dc * SQUARE_CM, 6), p[1]] for p in command['path']]
			count += 1
	return count


def main(dry):
	shifts = {}
	changed = []
	for path in sorted(glob.glob('data/benches/*.json')):
		name = os.path.basename(path)
		text = open(path).read()
		bench = json.loads(text)
		dc, dr, grid = shift_of(bench)
		shifts[name] = (dc, dr)
		if name in GENERATED or (dc, dr) == (0, 0):
			continue
		has_paths = any('path' in c for c in bench.get('setup', []))
		if has_paths:
			# (laid out by the writer: rewritten as it writes)
			if json.dumps(bench, indent='\t', ensure_ascii=False) + '\n' != text:
				raise SystemExit(path + ': has tubing paths and is laid out by hand: move it by hand')
			bench['grid'] = grid
			for item in bench.get('items', []):
				if 'at' in item:
					item['at'] = [item['at'][0] + dc, item['at'][1] + dr]
			for command in bench.get('setup', []):
				if 'at' in command:
					command['at'] = [command['at'][0] + dc, command['at'][1] + dr]
			moved_paths(bench, dc)
			new = json.dumps(bench, indent='\t', ensure_ascii=False) + '\n'
		else:
			new, n = re.subn(r'("grid"\s*:\s*)' + PAIR, lambda m: '%s[%d, %d]' % (m.group(1), grid[0], grid[1]), text)
			if n != 1:
				raise SystemExit(path + ': its grid is not one [c, r]')
			new = moved_at(new, dc, dr)
		after = json.loads(new)
		assert after['grid'] == grid, path
		changed.append((path, new))
	# the tutorials: by their own bench
	for path in sorted(glob.glob('data/tutorials/*.json')):
		text = open(path).read()
		tutorial = json.loads(text)
		bench = os.path.basename(tutorial.get('bench', ''))
		if bench in GENERATED:
			continue
		if bench not in shifts:
			if re.search(r'"square:|"tubing-point:|"at"\s*:', text):
				raise SystemExit(path + ': names squares, and no bench of data/benches')
			continue
		dc, dr = shifts[bench]
		new = moved_points(moved_at(moved_squares(text, dc, dr), dc, dr), dc)
		json.loads(new)
		if new != text:
			changed.append((path, new))
	# the plays: the bench each opens (the experiment it chooses from the list, else the lab's opening bench)
	experiments = {e['id']: os.path.basename(e['bench']) for e in json.load(open('data/experiments.json'))['experiments'] if 'bench' in e}
	for path in sorted(glob.glob('data/plays/*.json')):
		text = open(path).read()
		chosen = re.findall(r'"experiment:([a-z_0-9]+)"', text)
		bench = experiments.get(chosen[0]) if chosen else None
		dc, dr = shifts.get(bench or 'lab.json', (0, 0)) # (the lab's opening bench, by its own shift: run again, nothing moves twice)
		new = moved_points(moved_at(moved_squares(text, dc, dr), dc, dr), dc)
		json.loads(new)
		if new != text:
			changed.append((path, new))
	for path, new in changed:
		print(('would move ' if dry else 'moved ') + path)
		if not dry:
			open(path, 'w').write(new)
	odd = {k: v for k, v in shifts.items() if v != (14, 15)}
	print(len(changed), 'files;', 'shifts other than (14, 15):', odd)


if __name__ == '__main__':
	main('--dry' in sys.argv)
