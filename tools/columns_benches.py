import json, math, sys

# Stage 102's benches (data/benches/torricelli.json, manometer.json): their tubings' paths worked out from the
# glassware's sizes (docs/TDD_102_COLUMNS.md). python3 tools/columns_benches.py [repository root]
wt = sys.argv[1] if len(sys.argv) > 1 else '.'
glass = json.load(open(wt + '/data/glassware.json'))
SQ = glass['square_mm'] / 10.0  # cm
R = 1.0  # a 5 mm bore's bends, two bores about their centre-line (cm)


def kind(name):
	return next(k for k in glass['kinds'] if k['name'] == name)


def size(name, ml):
	return next(s for s in kind(name)['sizes'] if s['ml'] == ml)


def floor_cm(name, ml):
	return size(name, ml)['wall_mm'] / 10.0 * kind(name)['floor_per_wall']


def path_len(points):
	# a polyline with each inner corner rounded by R: its length (a corner of angle a shortens it by R (2 tan(a/2) - a))
	total = sum(math.dist(points[i], points[i + 1]) for i in range(len(points) - 1))
	for i in range(1, len(points) - 1):
		ux, uz = points[i][0] - points[i - 1][0], points[i][1] - points[i - 1][1]
		vx, vz = points[i + 1][0] - points[i][0], points[i + 1][1] - points[i][1]
		cos = (ux * vx + uz * vz) / (math.hypot(ux, uz) * math.hypot(vx, vz))
		a = math.acos(max(-1.0, min(1.0, cos)))
		total -= R * (2.0 * math.tan(a / 2.0) - a)
	return total


def r(x):
	return round(x, 3)


def bench(note, rows, items, setup):
	return {'format': 'chem-bench/2', 'note': note, 'grid': [round(rows * 28 / 15), rows], 'room': {'celsius': 20, 'air_mol': 1000}, 'items': items, 'setup': setup}


# --- Torricelli's tube: a bell jar, a dish of mercury standing in it, the barometer down through its neck; and beside
# it the closed gauge, its open end in the jar
ROWS = 40
DC = (round(ROWS * 28 / 15) - 28) // 2  # (Stage 134: its items in the middle of its 75 columns)
jar_col, jar_row = 6 + DC, ROWS - 8
jar_x = (jar_col + 2.5) * SQ
dish_x = (jar_col + 0.28 * 5) * SQ
jar_floor = floor_cm('bell_jar', 3000)
foot = jar_floor + floor_cm('beaker', 50) + 1.0
baro = [[r(dish_x), r(foot)], [r(dish_x), r(foot + 10.0)], [r(jar_x - 0.45), r(foot + 16.0)], [r(jar_x - 0.45), r(foot + 100.0)]]
gauge_x = jar_x + 0.45
gx = DC * SQ
gauge = [[r(gauge_x), 20.0], [r(gauge_x), 30.0], [r(40.0 + gx), 30.0], [r(40.0 + gx), 3.0], [r(46.0 + gx), 3.0], [r(46.0 + gx), 18.0]]
g_len = path_len(gauge)
# its closed leg and its bend full of mercury, and 7.6 cm of its other leg: off the closed end under 10 kPa
g_bottom = path_len(gauge[:4]) - R * (2.0 - math.pi / 2.0) / 2.0  # (to about the bottom's first corner)
torricelli = bench(
	"Torricelli's tube (GAME_SPEC §13, Columns of mercury; §13.7; Stage 102): a bell jar on its plate, a dish of mercury standing in it (a 50 mL beaker of 400 g), and a glass tube of a 5 mm bore, closed at its top, full of mercury, laid down through the jar's neck with its foot in the dish; beside it the jar's vacuum gauge, a closed U of mercury, its open end in the jar. In the room the tube's column falls to stand 760.7 mm over the dish (the room's pressure over the weight of mercury at 20 C, less its depression in the bore), Torricelli's void over it; pumped down, the jar's air no longer holds it up, and it falls, the gauge's mercury coming off its closed end under 10 kPa; the air let back in, it climbs back.",
	ROWS,
	[{'id': 'jar', 'kind': 'vessel', 'volume_ml': 3000, 'wall': 'glass', 'glassware': 'bell_jar', 'wall_g': 900, 'at': [jar_col, jar_row]},
		{'id': 'dish', 'kind': 'vessel', 'volume_ml': 50, 'wall': 'glass', 'glassware': 'beaker', 'wall_g': 25, 'at': [16 + DC, ROWS - 6], 'contents': {'mercury': {'g': 400.0}}, 'label': 'mercury'}],
	[{'do': 'stand', 'item': 'dish', 'in': 'jar'},
		{'do': 'tubing', 'id': 'tube', 'bore_mm': 5, 'path': baro, 'fill': [{'species': 'mercury', 'from_cm': 0, 'to_cm': 200}], 'closed': ['b']},
		{'do': 'tubing', 'id': 'gauge', 'bore_mm': 5, 'path': gauge, 'fill': [{'species': 'mercury', 'from_cm': r(g_bottom - 7.6), 'to_cm': 200}], 'closed': ['b']}])

# --- A manometer: a stoppered flask, an open U of mercury from it, warmed by a burner
rows_m = 30  # (Stage 134: the lab's bench, 56 x 30)
DM = (round(rows_m * 28 / 15) - 28) // 2
flask_col = 6 + DM
flask_x = (flask_col + 1.5) * SQ
LIFT = 94.0 / 11.75  # (tubing.hpp's OVER_BURNER_CM: a vessel over a burner stands this much higher)
ux = DM * SQ
u = [[r(flask_x), LIFT + 6.0], [r(flask_x), 44.0], [r(44.0 + ux), 44.0], [r(44.0 + ux), 3.0], [r(50.0 + ux), 3.0], [r(50.0 + ux), 44.0]]
mid = path_len(u[:4]) + 3.0 - R * (2.0 - math.pi / 2.0)  # (the bottom run's middle: three corners before it, the last of them half)
manometer = bench(
	"A manometer (GAME_SPEC §13, Columns of mercury; §13.7; Stage 102): a 250 mL conical flask of air over the lab's burner (its valve shut), stoppered, a U of glass tubing of a 5 mm bore from inside it out through its stopper, 14 cm of mercury in each leg of the U, the far end open to the room. Warmed, the flask's air presses harder, and the mercury stands higher in the open leg than in the flask's by its pressure over the room's: 133.3 Pa a millimetre (mercury's weight at 20 C).",
	rows_m,
	[{'id': 'flask', 'kind': 'vessel', 'volume_ml': 250, 'wall': 'glass', 'glassware': 'conical_flask', 'wall_g': 110, 'at': [flask_col, rows_m - 7]},
		{'id': 'stopper', 'kind': 'stopper', 'at': [20 + DM, rows_m - 2], 'wall': 'latex', 'wall_g': 8, 'hold_n': 30, 'loss': 0.1},
		{'id': 'burner', 'kind': 'burner', 'celsius': 1927, 'conductance': 0.25, 'at': [20 + DM, rows_m - 6]}],
	[{'do': 'heat', 'burner': 'burner', 'vessel': 'flask'},
		{'do': 'tubing', 'id': 'u', 'bore_mm': 5, 'path': u, 'fill': [{'species': 'mercury', 'from_cm': r(mid - 17.0), 'to_cm': r(mid + 17.0)}]},
		{'do': 'attach', 'item': 'stopper', 'to': 'flask'}])

for name, b in (('torricelli', torricelli), ('manometer', manometer)):
	open(wt + '/data/benches/' + name + '.json', 'w').write(json.dumps(b, indent='\t', ensure_ascii=False) + '\n')
print('gauge', round(g_len, 2), 'cm; bottom at', round(g_bottom, 2), '; U middle', round(mid, 2), 'of', round(path_len(u), 2))
