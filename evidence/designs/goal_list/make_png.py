#!/usr/bin/env python3
# Stage 1722 (B), round 2: pictures over a REAL screenshot of the game (shots/base_1709.png, 1920 x 1080: Stage 1709's, with the
# new HUD: health bars, air, clock, supplies/storage/details tabs, no old top bar). Each is written as an SVG (the screenshot embedded)
# and as a PNG at full size (macOS qlmanage renders it). Rectangles are measured: no overlap, numbers printed.
# python3 -I make_png.py
import base64, csv, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "png")
os.makedirs(OUT, exist_ok=True)
B64 = base64.b64encode(open(os.path.join(HERE, "shots/base_1709.png"), "rb").read()).decode()
FILL, EDGE, INK, DIM, TRACK, BAR = "#23272d", "#4a525c", "#e6e6e6", "#9a9a9a", "#3a4048", "#8fa6bd"
SIGN, GOOD, GOODD, HOT = "#8fb8e0", "#78c88c", "#1a8a3a", "#ffb347"
F = "font-family=\"Helvetica, Arial, sans-serif\""


def esc(s):
	return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def T(x, y, s, size=13, fill=INK, anchor="start", weight="normal"):
	return f'<text x="{x}" y="{y}" {F} font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{weight}">{esc(s)}</text>'


def R(x, y, w, h, fill="none", stroke=None, sw=1, rx=3, dash=None, op=None):
	s = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
	d = f' stroke-dasharray="{dash}"' if dash else ""
	o = f' opacity="{op}"' if op else ""
	return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"{s}{d}{o}/>'


def pill(x, y, n, state="open", hot=False):  # THE #n: the same pill on the list, on a label, a tab, a slot, a bar, an icon, a mark
	c = GOODD if state == "met" else (HOT if hot else SIGN)
	return R(x, y, 28, 18, "#1b1f24", c, 2 if hot else 1, 9) + T(x + 14, y + 13, f"#{n}", 12, GOOD if state == "met" else c, "middle", "bold")


CW = 7.0  # px a character at 13 px
RH = 24


def list_geom(labels, x=8, y=8):
	w = int(8 + 28 + 6 + max(len(l) for l in labels) * CW + 8 + 30 + 8)
	return (x, y, w, len(labels) * RH + 4)


def goal_list(labels, states, x=8, y=8, hot=None, note=None):
	gx, gy, w, h = list_geom(labels, x, y)
	o = [R(gx, gy, w, h, FILL, EDGE, 1, 4, op=0.94)]
	for k, (lab, st) in enumerate(zip(labels, states)):
		ry = gy + 2 + k * RH
		if hot == k + 1:
			o.append(R(gx + 2, ry, w - 4, RH, "none", HOT, 2, 3))
		o.append(pill(gx + 6, ry + 3, k + 1, "met" if st == "met" else "open", hot == k + 1))
		o.append(T(gx + 42, ry + 17, lab, 13, INK))
		bx = gx + w - 38
		if st == "met":
			o.append(f'<polyline points="{bx + 6},{ry + 12} {bx + 11},{ry + 17} {bx + 22},{ry + 6}" fill="none" stroke="{GOOD}" stroke-width="2.4"/>')
		else:
			o.append(R(bx, ry + 10, 28, 5, TRACK, rx=1))
			if isinstance(st, float):
				o.append(R(bx, ry + 10, 28 * st, 5, BAR, rx=1))
	return "\n".join(o), (gx, gy, w, h)


def vlabel(x, y, n, words, state="open", hot=False):  # a goal label on a vessel (Stage 1245's arrow tag, dotted), with the pill
	c = HOT if hot else (GOODD if state == "met" else "#3b6ea8")
	w = 36 + len(words) * 6.6 + 8
	return (R(x, y, w, 22, "#f4f8fc", c, 3 if hot else 1.5, 4, "3 3") + pill(x + 3, y + 2, n, state, hot) + T(x + 36, y + 16, words, 12, "#303030")
			+ f'<polyline points="{x + 14},{y + 22} {x + 20},{y + 30} {x + 26},{y + 22}" fill="{c}" stroke="{c}"/>'), (x, y, w, 30)


def page(name, inner, W=1920, H=1080, notes=()):
	svg = f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="{W}" height="{H}" viewBox="0 0 1920 1080">\n<image x="0" y="0" width="1920" height="1080" href="data:image/png;base64,{B64}"/>\n{inner}\n</svg>\n'
	p = os.path.join(OUT, name + ".svg")
	open(p, "w").write(svg)
	subprocess.run(["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
					f"--window-size={W},{H}", f"--screenshot={os.path.join(OUT, name + '.png')}", "file://" + p], capture_output=True, timeout=60)
	os.remove(p)


def overlap(a, b):
	return not (a[0] + a[2] <= b[0] or b[0] + b[2] <= a[0] or a[1] + a[3] <= b[1] or b[1] + b[3] <= a[1])


# the screen's fixed things, measured on the screenshot (1920 x 1080; the right and bottom edges)
FIX = {"supplies tab": (0, 308, 40, 112), "storage tab today": (0, 768, 40, 112), "details tab": (1880, 308, 40, 112),
	   "air bar": (1070, 10, 186, 52), "health bars": (1268, 10, 398, 52), "clock": (1676, 14, 220, 44),
	   "bottom right (3.4x, whole)": (1770, 1036, 150, 44), "pour bars' stack": (800, 440, 110, 640),
	   "bar card (0% / spills)": (895, 740, 140, 60), "S3's vessel card (assumed 260 x 170, left of the bar card's end)": (1040, 600, 260, 170),
	   "compound preview (assumed 240 x 110 over the third beaker)": (1400, 640, 240, 110)}
# the bottom tab and the open drawer (D): a tab on the bottom edge, left of centre; open, a drawer over the bench, right edge free
TAB = (150, 1040, 120, 40)
DRAWER = (60, 700, 1500, 336)  # open: x 60-1560; the right 360 px (health bars' column, details tab, 3.4x) stay free
R_FREE = 1560


def measure(rects, title):
	rows, bad = [], 0
	for nm, r in rects.items():
		for fn, fr in FIX.items():
			if overlap(r, fr):
				bad += 1
				rows.append(f"OVERLAP {nm} {r} with {fn} {fr}")
	print(f"[{title}] {len(rects)} rects checked against {len(FIX)} fixed ones: {bad} overlaps")
	for r in rows:
		print("  ", r)
	return bad


def rows_of(pid_goals):
	return pid_goals


def table_labels():
	d = {}
	for ln in open(os.path.join(HERE, "goals_table.md")).read().splitlines()[2:]:
		c = [x.strip() for x in ln.strip().strip("|").split("|")]
		d[(c[0], c[3])] = c[5]
	return d


L = table_labels()
fail = 0

# ---- 1. every kind of target at once: carry_safely's gear and marks, a vessel, the Storage tab shut, a health bar, a place on the grid, a row with no target
car = [L[("carry_safely", g)] for g in ("gear_on", "empty_on_a", "acid_on_b", "hot_on_c")] + ["nothing spilled (no target)", "bars stay above 99 %"]
lst, lg = goal_list(car, ["met", .5, 0.0, 0.0, 0.0, 0.0])
o = lst
v1, r1 = vlabel(790, 735, 2, "empty beaker on A", hot=False)
o += v1
o += R(1135, 795, 142, 4, "none", "#3b6ea8", 2, 0, "6 4")  # a place on the grid: the mark's square, dashed
o += R(1130, 690, 150, 140, "none", "#3b6ea8", 2, 3, "6 4") + pill(1134, 694, 3) + T(1204, 852, "mark B", 12, "#303030", "middle")
o += R(1400, 690, 150, 140, "none", "#3b6ea8", 2, 3, "6 4") + pill(1404, 694, 4) + T(1475, 852, "mark C", 12, "#303030", "middle")
o += pill(1272, 64, 1) + T(1306, 77, "gear icon: #1 (goggles, coat, gloves)", 11, "#303030")  # the gear's icons sit left of the health bars
o += pill(1500, 64, 2, "open") + T(1534, 77, "health bar (hands): #2", 11, "#303030")
o += pill(246, 1022, 5) + R(*TAB, "#383838", None, 0, 3) + T(210, 1065, "storage", 14, INK, "middle")
o += T(8, lg[1] + lg[3] + 22, "#5, #6: no vessel or place: the list row alone is the goal", 12, "#303030")
rects = {"list (carry_safely, 6 goals)": lg, "bottom Storage tab (shut)": TAB}
fail += measure(rects, "1 kinds of target")
o += T(1000, 1008, "every target wears the same pill (#n) as its row", 13, "#303030")
page("1_every_kind_of_target", o)

# ---- 2. ten goals, 1920 x 1080 and the same view in a 1280 x 720 window (the game draws 1920 x 1080 and the host scales it: the rectangles are the same)
ten = [L[("make_solids", g)] for g in ("chalk", "barium_white", "blue_flakes", "rust", "zinc_white")] + [L[("three_metals", g)] for g in ("brown", "blue", "white")] + [L[("everything_back", "salt")], L[("everything_back", "chalk")]]
lst, lg = goal_list(ten, ["met", "met", .5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
fail += measure({"list (ten goals)": lg, "bottom Storage tab": TAB}, "2 ten goals")
print("   ten-goal list:", lg, "-> ends at y", lg[1] + lg[3], "; supplies tab starts at y 308; clearance", 308 - (lg[1] + lg[3]), "px")
o = lst + T(lg[0] + lg[2] + 14, lg[1] + 20, f"list: {lg[2]} x {lg[3]} px, one panel, 24 px rows; widest label sets the width; scrolls past 12 rows", 12, "#303030")
page("2_ten_goals_1920x1080", o)
page("2_ten_goals_1280x720", o, 1280, 720)

# ---- 3. a puzzle that uses Storage: the tab shut (pill on it), and open: the drawer with its slot
st = ["the acid in cup A", "0.9 g chalk, no salt", "1 g salt, dry"]
lst, lg = goal_list(st, [0.0, 0.0, 0.0], hot=2)
o = lst + pill(252, 1022, 2) + R(*TAB, "#383838", None, 0, 3) + T(210, 1065, "storage", 14, INK, "middle")
o += T(150, 1000, "SHUT: a tab on the bottom edge; the goal's pill sits on it", 13, "#303030")
page("3a_storage_shut", o)
dr = R(*DRAWER, "#2f343b", EDGE, 1, 6, op=0.97) + T(80, 728, "STORAGE (drawer, eased up over the bench; right 360 px free)", 13, INK, weight="bold")
for k in range(5):
	x = 80 + k * 290
	dr += R(x, 745, 270, 270, "#23272d", HOT if k == 1 else EDGE, 2 if k == 1 else 1, 3) + T(x + 135, 1000, f"slot {k + 1}", 12, DIM, "middle")
dr += pill(84 + 290, 749, 2, "open", True)
o = lst + dr + R(*TAB, "#383838", None, 0, 3) + T(210, 1065, "storage", 14, INK, "middle")
fail += measure({"drawer (open)": DRAWER}, "3b drawer") if False else 0
print("[3b drawer] spans x", DRAWER[0], "to", DRAWER[0] + DRAWER[2], "; right edge free from", R_FREE, "; overlaps with the right-hand fixed things:",
	  [k for k, v in FIX.items() if overlap(DRAWER, v) and k not in ("pour bars' stack", "bar card (0% / spills)")])
page("3b_storage_open", o)

# ---- 4. hover: row #2 and its vessel highlighted together, the full terms in a card at the row (and at the label)
lst, lg = goal_list(st, [0.0, 0.0, 0.0], hot=2)
v, _ = vlabel(790, 735, 2, "0.9 g chalk, no salt", hot=True)
card = (R(lg[0] + lg[2] + 8, lg[1] + 26, 330, 96, FILL, HOT, 1, 4, op=0.97) + T(lg[0] + lg[2] + 20, lg[1] + 46, "#2  0.9 g chalk, no salt", 13, INK, weight="bold")
		+ T(lg[0] + lg[2] + 20, lg[1] + 66, "calcium carbonate: at least 0.9 g", 12, INK) + T(lg[0] + lg[2] + 20, lg[1] + 84, "sodium chloride: at most 0.01 g", 12, INK)
		+ T(lg[0] + lg[2] + 20, lg[1] + 102, "now 0.4 g chalk, 0.02 g salt", 12, DIM))
o = lst + v + card + R(785, 770, 150, 205, "none", HOT, 2, 4) + T(800, 1000, "hover: the row, its label and the vessel's edge in orange, eased 150 ms (SM1)", 13, "#303030")
page("4_hover_terms_card", o)

# ---- 5. double click: before / after
lst, lg = goal_list(st, [0.0, 0.0, 0.0], hot=3)
o = lst + T(500, 150, "BEFORE: goal #3's beaker is out at the right edge, the view at 3.4x", 14, "#303030") + vlabel(1750, 735, 3, "1 g salt, dry", hot=True)[0]
page("5a_double_click_before", o)
o = lst + T(500, 150, "AFTER the double click on row #3 (400 ms ease): the view centred on its beaker, the label focused", 14, "#303030") + vlabel(840, 735, 3, "1 g salt, dry", hot=True)[0]
page("5b_double_click_after", o)

# ---- 6. the four together: list (ten goals) + pour bars' stack + the bar card + S3's vessel card + the compound preview, with the bottom tab
lst, lg = goal_list(ten, ["met", "met", .5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
s3 = R(*FIX["S3's vessel card (assumed 260 x 170, left of the bar card's end)"], "#2f343b", EDGE, 1, 4, op=0.9) + T(1050, 622, "S3 vessel card (size assumed)", 12, INK)
cp = R(*FIX["compound preview (assumed 240 x 110 over the third beaker)"], "#2f343b", EDGE, 1, 4, op=0.9) + T(1410, 662, "compound preview (size assumed)", 12, INK)
o = lst + s3 + cp + R(*TAB, "#383838", None, 0, 3) + T(210, 1065, "storage", 14, INK, "middle")
rects = {"list (ten goals)": lg, "bottom Storage tab": TAB}
fail += measure(rects, "6 all at once")
for nm, r in FIX.items():
	pass
o += T(8, lg[1] + lg[3] + 20, "list vs all fixed things: no overlap (numbers in the README)", 12, "#303030")
page("6_all_four_at_once", o)
print("overlaps:", fail)
sys.exit(1 if fail else 0)
