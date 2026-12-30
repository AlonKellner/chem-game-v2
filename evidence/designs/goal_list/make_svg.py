#!/usr/bin/env python3
# Stage 1722 (B): mock-ups of the goal list (#1 #2 #3, top left) with indexed labels, hover and double click, and Storage at the
# bottom. Flat at the screen's own pixels, in goal_strip's palette. python3 -I make_svg.py  (writes the .svg files beside it)
import os
FILL, EDGE, INK, DIM = "#23272d", "#4a525c", "#e6e6e6", "#9a9a9a"
TRACK, BAR, GOOD, GOOD_DARK, SIGN = "#3a4048", "#8fa6bd", "#78c88c", "#1a8a3a", "#8fb8e0"
WALL, GRID, BG, BUTTON, HOT, RED = "#dedede", "#c4c4c4", "#2a2a2a", "#505050", "#ffb347", "#c03030"
HERE = os.path.dirname(os.path.abspath(__file__))


def esc(s):
	return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def T(x, y, s, size=14, fill=INK, anchor="start", weight="normal"):
	return f'<text x="{x}" y="{y}" font-family="Helvetica, Arial, sans-serif" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{weight}">{esc(s)}</text>'


def R(x, y, w, h, fill="none", stroke=None, sw=1, rx=3, dash=None):
	s = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
	d = f' stroke-dasharray="{dash}"' if dash else ""
	return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"{s}{d}/>'


def tag(x, y, n, hot=False, met=False):  # the index badge: "#n", on the list and on the label alike
	c = GOOD_DARK if met else (HOT if hot else SIGN)
	return R(x, y, 30, 20, "#1b1f24", c, 2 if hot else 1, 10) + T(x + 15, y + 15, f"#{n}", 12, c, "middle", "bold")


def row(x, y, w, n, words, state="open", hot=False, share=0.0):
	h = 30
	o = [R(x + .5, y + .5, w - 1, h - 1, FILL, HOT if hot else (GOOD if state == "met" else EDGE), 2 if hot else 1)]
	o.append(tag(x + 4, y + 5, n, hot, state == "met"))
	o.append(T(x + 40, y + 20, words, 13))
	bw = 56
	o.append(R(x + w - bw - 8, y + 12, bw, 6, TRACK, rx=1))
	f = bw if state == "met" else bw * share
	if f > 0:
		o.append(R(x + w - bw - 8, y + 12, f, 6, GOOD if state == "met" else BAR, rx=1))
	return "\n".join(o)


def goal_list(x, y, goals, w=300, hot=None, title=True):
	o = []
	if title:
		o.append(T(x + 4, y + 12, "goals", 12, DIM))
	for k, g in enumerate(goals):
		o.append(row(x, y + 20 + k * 34, w, k + 1, g[0], g[1], hot == k + 1, g[2] if len(g) > 2 else 0))
	return "\n".join(o)


def label(x, y, n, words, hot=False, met=False):  # a goal label on the bench: arrow tag, dotted outline (Stage 1245), plus the index
	c = HOT if hot else (GOOD_DARK if met else "#3b6ea8")
	w = 14 + len(words) * 7 + 38
	return (R(x, y, w, 24, "#f4f8fc", c, 3 if hot else 1.5, 4, "3 3") + tag(x + 4, y + 2, n, hot, met) + T(x + 40, y + 17, words, 12, "#303030")
			+ f'<polyline points="{x + 18},{y + 24} {x + 24},{y + 32} {x + 30},{y + 24}" fill="{c}" stroke="{c}"/>')


def vessel(x, y, w, h, name, fill="none"):
	return R(x, y + 36, w, h, fill, "#6c7680", 2, 2) + T(x + w / 2, y + 36 + h + 16, name, 12, "#505050", "middle")


def screen(W, H, body, title, panel=None, bars=False, storage_bottom=False, topbar=True):
	s = W / 1920.0
	o = [f'<rect width="{W}" height="{H}" fill="{BG}"/>', f'<rect y="64" width="{W}" height="{H - 64}" fill="{WALL}"/>']
	for gx in range(0, W, 40):
		o.append(f'<line x1="{gx}" y1="64" x2="{gx}" y2="{H}" stroke="{GRID}" stroke-width=".5"/>')
	if topbar:
		for (bx, bw_, t) in [(16, 150, "experiments"), (176, 70, "pause"), (256, 70, "check"), (336, 70, "reset"), (416, 90, "notebook")]:
			o.append(R(bx, 14, bw_, 36, BUTTON) + T(bx + bw_ / 2, 37, t, 13, INK, "middle"))
		o.append(T(W - 220, 38, "02:41.5", 18))
	if bars:  # the four health bars, top right (hands, eyes, body, lungs)
		for k, n in enumerate(["hands", "eyes", "body", "lungs"]):
			o.append(T(W - 160, 100 + k * 22, n, 12, "#505050") + R(W - 110, 90 + k * 22, 90, 8, TRACK, rx=1) + R(W - 110, 90 + k * 22, 90, 8, GOOD, rx=1))
	if panel:
		o.append(R(W - 330, 64, 330, H - 64, "#2f343b") + T(W - 316, 92, panel, 14, INK, weight="bold"))
	if storage_bottom:
		o.append(R(0, H - 56, W, 56, "#2f343b") + T(12, H - 22, "STORAGE", 13, INK, weight="bold"))
		for k in range(6):
			o.append(R(110 + k * 70, H - 48, 60, 40, "#23272d", EDGE) + T(140 + k * 70, H - 32, f"slot {k + 1}", 10, DIM, "middle"))
	else:
		o.append(R(0, int(768 * s) if H >= 1000 else H - 150, 112, 47, "#383838") + T(56, (int(768 * s) if H >= 1000 else H - 150) + 29, "storage", 13, INK, "middle"))
	o.append(body)
	o.append(T(12, H + 24, title, 15, INK, weight="bold"))
	return "\n".join(o)


def svg(name, W, H, inner, notes):
	nh = 24 * len(notes) + 20
	out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H + 40 + nh}" viewBox="0 0 {W} {H + 40 + nh}">', f'<rect width="{W}" height="{H + 40 + nh}" fill="#1e1e1e"/>', inner]
	for k, n in enumerate(notes):
		out.append(T(12, H + 54 + k * 24, n, 14, INK if k == 0 else DIM))
	out.append("</svg>")
	open(os.path.join(HERE, name), "w").write("\n".join(out) + "\n")


G3 = [("the table salt, dry and alone", "met"), ("the chalk, alone", "part", .5), ("the rust, alone", "open")]
G6 = [("the acid in cup A", "met"), ("the water in cup B", "part", .6), ("the oil in cup C", "open"), ("both flasks sealed", "open"), ("nothing spilled", "open"), ("under 25 C", "open")]
G10 = [(f"goal {k}: words of a goal", "open") for k in range(1, 11)]
G10[0] = ("0.34 g of calcium dissolved", "met")

# 1. the list and indexed labels, a bench with 3 goals (puzzle 57-like) at 1920 x 1080
b = goal_list(12, 72, G3)
b += label(520, 780, 1, "the table salt, dry", met=True) + vessel(520, 780, 90, 130, "dish 1")
b += label(720, 780, 2, "the chalk") + vessel(720, 780, 90, 130, "beaker B")
b += label(940, 780, 3, "the rust") + vessel(940, 780, 90, 130, "flask C")
b += R(1250, 770, 220, 32, "#fff3dd", HOT, 2, 4, "3 3") + tag(1254, 776, 2) + T(1292, 792, "Storage tab: #2 'the chalk'", 12, "#303030")
b += T(1260, 828, "a goal on a Storage slot or a tab carries its #", 12, RED)
b += R(0, 880, 1920, 200, "#2f343b") + T(12, 905, "STORAGE (variant D: the bottom shelf)", 13, INK, weight="bold")
for k in range(6):
	b += R(260 + k * 150, 915, 140, 150, "#23272d", EDGE) + T(330 + k * 150, 1040, f"slot {k + 1}", 11, DIM, "middle")
b += R(410, 915, 140, 150, "#23272d", HOT, 2) + tag(414, 919, 2, True) + T(480, 1040, "slot 2 (open)", 11, DIM, "middle")
b += T(22, 100 + 130, "list: 300 x 120 px top left; every row #n, words, a bar", 12, RED)
svg("list_and_labels.svg", 1920, 1080, screen(1920, 1080, b, "1. List top left (#1 #2 #3), same #n on the label of every target", storage_bottom=False), [
	"One index, one target kind each: vessel label, Storage tab, Storage slot with tab open, health bars (bar tag), grid place (mark tag), the list row.",
	"The list is the one place all goals are named; the # ties it to wherever the goal lives. Met: green edge, tick colour on the #; hot (hover): orange 2 px."])

# 2. small screen, six goals, health bars and an open panel, the shadow lab's switch
b = goal_list(8, 72, G6, 250)
b += label(330, 330, 1, "acid", met=True) + vessel(330, 330, 70, 100, "A")
b += label(470, 330, 2, "water") + vessel(470, 330, 70, 100, "B")
b += label(610, 330, 3, "oil") + vessel(610, 330, 70, 100, "C")
b += R(1040, 74, 120, 28, "#3a3a3a") + T(1100, 93, "shadow lab: off", 12, DIM, "middle")
b += T(8, 72 + 20 + 6 * 34 + 14, "250 px wide; with the open panel (right, 330 px) the room is 950 px wide", 12, RED)
svg("small_screen.svg", 1280, 720, screen(1280, 720, b, "2. Small screen 1280 x 720, six goals, health bars, panel open", panel="details", bars=True), [
	"Six rows are 224 px high at 34 px a row: 31 % of the height. The list never covers the bench's centre; health bars and the panel keep their corners (right).",
	"The shadow lab's switch sits top right of the room beside the bars; the list is left, so none meet."])

# 3. a bench with ten goals: three ways
base = ""
v1 = goal_list(12, 72, G10, 300)
v2 = goal_list(12, 72, G10[:5], 240) + goal_list(262, 72, G10[5:], 240, title=False)
v3 = "".join(tag(12 + k * 34, 76, k + 1, False, k == 0) for k in range(10)) + T(12, 118, "numbers only; the hovered one opens its row:", 12, DIM) + row(12, 126, 300, 4, "goal 4: words of a goal", "open", True)
inner = screen(1600, 700, v1 + T(330, 200, "variant X: one column, 10 rows = 380 px, scrolls past 12", 13, RED) + v2.replace('x="12"', 'x="12"') * 0, "3a. ten goals: variant X", topbar=True)
svg("ten_goals_x.svg", 1600, 700, inner, ["Variant X (recommended up to 10): one column of rows, 300 px wide, 34 px a row; past 12 rows the list scrolls."])
inner = screen(1600, 700, v2 + T(12, 300, "variant Y: two columns of 5 = 240 x 2 px wide, 190 px high", 13, RED), "3b. ten goals: variant Y")
svg("ten_goals_y.svg", 1600, 700, inner, ["Variant Y: two columns, so the list is 190 px high and 500 px wide: more bench, but crosses the top bar's gap."])
inner = screen(1600, 700, v3, "3c. ten goals: variant Z (numbers only until hovered)")
svg("ten_goals_z.svg", 1600, 700, inner, ["Variant Z: a row of #n chips (340 px); hover or focus opens that goal's row. Smallest, but the words are hidden until asked."])

# 4. hover and double click
b = goal_list(12, 72, G3, 300, hot=2)
b += label(520, 780, 1, "the table salt, dry", met=True) + vessel(520, 780, 90, 130, "dish 1")
b += label(720, 780, 2, "the chalk", hot=True) + vessel(720, 780, 90, 130, "beaker B")
b += label(940, 780, 3, "the rust") + vessel(940, 780, 90, 130, "flask C")
b += T(330, 150, "hover list row #2  ->  label #2 and its vessel get the orange edge; hover the label -> the row", 13, RED)
b += T(330, 172, "(and the reverse); the highlight eases in over 150 ms (SM1), no jump", 13, RED)
svg("hover.svg", 1920, 1080, screen(1920, 1080, b, "4. Hover: the row and its target highlight together"), [
	"Hover: row #2 <-> label #2 (+ vessel outline, Storage tab or slot, bar, mark: whatever the goal lives on). Orange 2 px edge, eased.",
	"A single click on a row or label: selects it (shows its terms in the details panel, nothing moves). Double click: brings the view to the label and focuses it.",
	"So a single click never moves the view and cannot fight the double click: the first click only selects, the second (within 400 ms) adds the move."])

# 5. double click: before / after
bef = goal_list(12, 72, G3, 300, hot=3) + label(1500, 900, 3, "the rust") + vessel(1500, 900, 90, 130, "flask C") + T(330, 100, "BEFORE: goal #3's flask is off to the right, the view at 1x", 13, RED)
aft = goal_list(12, 72, G3, 300, hot=3) + label(850, 520, 3, "the rust", hot=True) + vessel(850, 520, 180, 260, "flask C") + T(330, 100, "AFTER the double click on row #3: the view eased (400 ms) to the flask, label focused (centred)", 13, RED)
inner = screen(1920, 1080, bef, "5. Double click: before") + f'<g transform="translate(0,1160)">{screen(1920, 1080, aft, "   after")}</g>'
svg("double_click.svg", 1920, 2240, inner, ["Double click on a list row or on a label: the view eases to the target (zoom to fit it with a margin), and it takes focus.",
	"In stage C: eased moves and highlights are SM1; each of the three (hover, select, double click) gets a person-paced test that fails on main."])

# 6. Storage at the bottom: variants
sa = goal_list(12, 72, G3)
sa += R(0, 960, 1920, 120, "#2f343b") + T(12, 985, "STORAGE: a shelf along the bottom, 120 px; tabs on its left, slots as tiles", 13, INK, weight="bold")
for k in range(8):
	sa += R(110 + k * 130, 995, 120, 78, "#23272d", EDGE) + T(170 + k * 130, 1040, f"slot {k + 1}", 11, DIM, "middle")
sa += R(110 + 130, 995, 120, 78, "#23272d", HOT, 2) + tag(244, 999, 2, True)
svg("storage_bottom_a.svg", 1920, 1080, screen(1920, 1080, sa, "6a. Storage at the bottom, closed shelf (variant D1)"), ["D1: a 120 px shelf: the bench loses its lowest 120 px (the table's floor line stays at 1000 on 1080: the shelf covers it, so benches would need to sit 120 px higher)."])
sb = goal_list(12, 72, G3)
sb += R(0, 760, 1920, 320, "#2f343b") + T(12, 785, "STORAGE (tab open): a drawer rising 320 px; the tab holds the slots of that goal", 13, INK, weight="bold")
for k in range(4):
	sb += R(110 + k * 250, 800, 240, 260, "#23272d", EDGE) + T(230 + k * 250, 940, f"slot {k + 1}", 12, DIM, "middle")
sb += R(360, 800, 240, 260, "#23272d", HOT, 2) + tag(364, 804, 2, True)
svg("storage_bottom_b.svg", 1920, 1080, screen(1920, 1080, sb, "6b. Storage at the bottom, drawer open (variant D2)"), ["D2: opened, the drawer covers the bench's lower third; the goal # follows into the slot, so the list and the slot read as one."])
