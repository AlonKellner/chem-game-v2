# Stage 677: the label types' mock-up (the user's request of 2026-12-24), drawn as SVG
W, H = 1500, 1500
o = []
def add(s): o.append(s)
def beaker(x, y, w=150, h=190, fill=None, fill_h=110, layers=None):
	add(f'<path d="M{x},{y} L{x},{y+h-12} Q{x},{y+h} {x+12},{y+h} L{x+w-12},{y+h} Q{x+w},{y+h} {x+w},{y+h-12} L{x+w},{y}" fill="none" stroke="#7d96a8" stroke-width="4"/>')
	if layers:
		top = y + h
		for col, hh in layers:
			add(f'<rect x="{x+3}" y="{top-hh}" width="{w-6}" height="{hh-3}" fill="{col}" opacity="0.75"/>'); top -= hh
	elif fill:
		add(f'<rect x="{x+3}" y="{y+h-fill_h}" width="{w-6}" height="{fill_h-3}" fill="{fill}" opacity="0.7"/>')
def t(x, y, s, size=17, col="#222", anchor="middle", weight="normal", style="normal", family="Helvetica, Arial"):
	add(f'<text x="{x}" y="{y}" font-family="{family}" font-size="{size}" fill="{col}" text-anchor="{anchor}" font-weight="{weight}" font-style="{style}">{s}</text>')

def given(cx, cy, txt):  # a printed paper sticker, flat on the glass: white, square corners, a ruled band
	w = max(110, 10*len(txt)+20)
	add(f'<rect x="{cx-w/2}" y="{cy-22}" width="{w}" height="44" fill="#ffffff" stroke="#333" stroke-width="2"/>')
	add(f'<rect x="{cx-w/2}" y="{cy-22}" width="{w}" height="8" fill="#333"/>')
	t(cx, cy+12, txt, 17)
def mystery(cx, cy, txt, neck_x, neck_y):  # a brown card tag on a string tied at the neck, a big "?" in a circle
	w = max(120, 10*len(txt)+44)
	add(f'<path d="M{neck_x},{neck_y} C{neck_x+20},{neck_y+20} {cx-w/2-10},{cy-30} {cx-w/2+14},{cy}" fill="none" stroke="#8a6d3b" stroke-width="2" stroke-dasharray="1,0"/>')
	add(f'<path d="M{cx-w/2},{cy} L{cx-w/2+16},{cy-22} L{cx+w/2},{cy-22} L{cx+w/2},{cy+22} L{cx-w/2+16},{cy+22} Z" fill="#e9d3a6" stroke="#8a6d3b" stroke-width="2"/>')
	add(f'<circle cx="{cx-w/2+16}" cy="{cy}" r="4" fill="#fff" stroke="#8a6d3b"/>')
	add(f'<circle cx="{cx+w/2-18}" cy="{cy}" r="14" fill="#8a6d3b"/>'); t(cx+w/2-18, cy+7, "?", 20, "#fff", weight="bold")
	t(cx-6, cy+6, txt, 17, "#4a3510", style="italic")
def goal(cx, cy, txt, met=False, rim_y=None):  # a card clipped to the rim, pointed at the bottom like an arrow into the cup, a target sign and a box
	w = max(150, 9*len(txt)+50)
	col = "#1f5f8b"
	add(f'<path d="M{cx-6},{rim_y-14} L{cx+6},{rim_y-14} L{cx+6},{cy-26} L{cx-6},{cy-26} Z" fill="#888" stroke="#444" stroke-width="1.5"/>')  # the clip, over the rim
	add(f'<rect x="{cx-10}" y="{rim_y-18}" width="20" height="10" fill="#444" rx="2"/>')
	add(f'<path d="M{cx-w/2},{cy-26} L{cx+w/2},{cy-26} L{cx+w/2},{cy+18} L{cx+14},{cy+18} L{cx},{cy+34} L{cx-14},{cy+18} L{cx-w/2},{cy+18} Z" fill="#dcebf7" stroke="{col}" stroke-width="3"/>')
	add(f'<circle cx="{cx-w/2+18}" cy="{cy-4}" r="10" fill="none" stroke="{col}" stroke-width="2.5"/><circle cx="{cx-w/2+18}" cy="{cy-4}" r="3.5" fill="{col}"/>')
	bx = cx+w/2-24
	add(f'<rect x="{bx}" y="{cy-15}" width="18" height="18" fill="#fff" stroke="{col}" stroke-width="2"/>')
	if met: add(f'<path d="M{bx+3},{cy-6} L{bx+8},{cy} L{bx+16},{cy-13}" fill="none" stroke="#1a7f37" stroke-width="3"/>')
	t(cx+2, cy+2, txt, 15, col, weight="bold")
def marker(cx, cy, txt):  # a round coloured dot sticker, one bold letter
	add(f'<circle cx="{cx}" cy="{cy}" r="21" fill="#f2c200" stroke="#333" stroke-width="2"/>'); t(cx, cy+8, txt, 23, "#222", weight="bold")
def own(cx, cy, txt):  # the player's own: a torn strip of masking tape, written in pencil
	w = max(110, 10*len(txt)+30)
	pts = [(cx-w/2, cy-17)]
	for k in range(1, 6): pts.append((cx-w/2 + w*k/6, cy-17 + (3 if k%2 else -2)))
	pts += [(cx+w/2, cy-17), (cx+w/2-4, cy-6), (cx+w/2+3, cy+5), (cx+w/2, cy+17)]
	for k in range(5, 0, -1): pts.append((cx-w/2 + w*k/6, cy+17 + (-3 if k%2 else 2)))
	pts += [(cx-w/2, cy+17), (cx-w/2+4, cy+5), (cx-w/2-3, cy-6)]
	add('<polygon points="' + " ".join(f"{a:.0f},{b:.0f}" for a, b in pts) + '" fill="#efe6c8" stroke="#b8a878" stroke-width="1.5" opacity="0.95"/>')
	add(f'<path d="M{cx+w/2-24},{cy-9} l14,14 l-3,3 l-14,-14 z" fill="#666"/>')  # a pencil mark
	t(cx-8, cy+6, txt, 18, "#555", style="italic", family="Bradley Hand, Comic Sans MS, cursive")

add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}"><rect width="{W}" height="{H}" fill="#f6f4ef"/>')
t(W/2, 42, "Labels by type: shape, attachment, colour and a sign, each alone enough to tell them apart", 24, weight="bold")
cols = [(150, "Given", "printed white sticker, flat", "what is already in it"), (440, "Mystery", "brown tag on a string, ?", "a guess to check"),
	(730, "Goal", "blue card clipped to the rim, points in", "what to put here"), (1020, "Marker", "round yellow dot", "only a name"),
	(1310, "Your own", "masking tape, pencil", "the player's note (Stage 1170)")]
for x, name, look, means in cols:
	beaker(x-75, 170, fill="#cfe6f5" if name != "Marker" else None, fill_h=100)
	t(x, 410, name, 22, weight="bold"); t(x, 436, look, 15, "#555"); t(x, 458, means, 15, "#555", style="italic")
given(150, 300, "salt water, 5 %")
mystery(440+12, 300, "salt water", 440-60, 172)
goal(730, 300, "put lead here", rim_y=170)
marker(1020, 330, "A")
own(1310, 300, "acid?")
t(W/2, 500, "What a screen reader and the text player hear: the type's word first, so nothing depends on colour or shape", 17, "#333")
t(W/2, 524, 'given label: "salt water, 5 %" · guess, to check: "salt water?" · goal, not met: "put lead here (11.3 g/mL)" · marker: "A" · your label: "acid?"', 15, "#555", family="Menlo, monospace")
# puzzle 1 as it would look
add(f'<line x1="60" y1="560" x2="{W-60}" y2="560" stroke="#ccc" stroke-width="2"/>')
t(W/2, 598, "Puzzle 1 (three liquids, three cups) with them: the goals are on the cups themselves (proposal C), so no cup's name says what is in it", 19, weight="bold")
beaker(110, 690, fill="#e8f4d9", fill_h=120); given(185, 780, "hydrochloric acid, 1 M")
beaker(380, 690, layers=[("#cfe6f5", 70), ("#f4e3a1", 45)]); given(455, 780, "oil on water")
for k, (x, letter, what, met) in enumerate([(700, "A", "the acid here", False), (970, "B", "the water here", False), (1240, "C", "the oil here", True)]):
	beaker(x, 690, fill="#f4e3a1" if met else None, fill_h=45)
	marker(x+40, 845, letter)
	goal(x+75, 760, what, met=met, rim_y=690)
t(W/2, 935, "C's goal is met: its box is ticked, on the cup and in its goal slot alike (one goal, two places). The given labels stay true: a pour does not rewrite them.", 15, "#555")
add(f'<line x1="60" y1="985" x2="{W-60}" y2="985" stroke="#ccc" stroke-width="2"/>')
t(W/2, 1025, "Once the bench is solved (Stage 1170's latch), every mystery tag turns over and tells whether the guess was right", 19, weight="bold")
def turned(cx, cy, txt, right, truth):
	w = max(150, 10*len(txt)+60)
	col = "#1a7f37" if right else "#b42318"
	add(f'<path d="M{cx-w/2},{cy} L{cx-w/2+16},{cy-22} L{cx+w/2},{cy-22} L{cx+w/2},{cy+22} L{cx-w/2+16},{cy+22} Z" fill="#e9d3a6" stroke="#8a6d3b" stroke-width="2"/>')
	add(f'<circle cx="{cx+w/2-18}" cy="{cy}" r="14" fill="{col}"/>')
	if right: add(f'<path d="M{cx+w/2-25},{cy} l5,6 l10,-12" fill="none" stroke="#fff" stroke-width="3.5"/>')
	else: add(f'<path d="M{cx+w/2-24},{cy-6} l12,12 M{cx+w/2-12},{cy-6} l-12,12" stroke="#fff" stroke-width="3.5"/>')
	t(cx-8, cy+6, txt, 17, "#4a3510", style="italic")
	t(cx, cy+100, truth, 15, "#555")
for x, txt, right, truth, fillc in [(300, "salt water", True, 'heard: "guess, right: salt water"', "#cfe6f5"), (750, "sugar water", False, 'heard: "guess, wrong: sugar water; it held salt water"', "#cfe6f5"), (1200, "acid", True, 'heard: "guess, right: acid"', "#e8f4d9")]:
	beaker(x-75, 1080, fill=fillc, fill_h=100)
	turned(x, 1200, txt, right, truth)
t(W/2, 1345, "Others, not drawn: a hazard label (red-bordered diamond, \"corrosive\"), for the safety track to decide. A vessel may wear several labels:", 16, "#333")
t(W/2, 1370, "a marker with a given label, or a marker with a goal. The goal card is the bench goal itself, never written twice; the player's tape goes on any vessel.", 16, "#333")
add('</svg>')
open('labels.svg', 'w').write("\n".join(o))
