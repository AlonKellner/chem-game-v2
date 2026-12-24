# Stage 677: labels in the HUD (the user's answer to q1176, 2026-12-24): one small physical label on the glass, and a large HUD
# label per label, the same size at every zoom, its type told by shape, colour, texture and a sign
import math
W, H = 1500, 1500
o = []
def add(s): o.append(s)
def t(x, y, s, size=15, col="#222", anchor="middle", weight="normal", style="normal", family="Helvetica, Arial"):
	add(f'<text x="{x:.1f}" y="{y:.1f}" font-family="{family}" font-size="{size}" fill="{col}" text-anchor="{anchor}" font-weight="{weight}" font-style="{style}">{s}</text>')
add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}"><defs>'
	'<pattern id="hatch" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="7" height="7" fill="#fbf1dc"/><line x1="0" y1="0" x2="0" y2="7" stroke="#e0c89a" stroke-width="3"/></pattern>'
	'<pattern id="ruled" width="10" height="9" patternUnits="userSpaceOnUse"><rect width="10" height="9" fill="#fffbe9"/><line x1="0" y1="8.5" x2="10" y2="8.5" stroke="#d8cfa8" stroke-width="1"/></pattern>'
	'<pattern id="dots" width="8" height="8" patternUnits="userSpaceOnUse"><rect width="8" height="8" fill="#e3eef8"/><circle cx="4" cy="4" r="1.2" fill="#a9c6e0"/></pattern>'
	f'</defs><rect width="{W}" height="{H}" fill="#f6f4ef"/>')

def vessel(x, y, s, fill=None, fh=0.55, layers=None, phys=None):
	"""a beaker at scale s, its bottom-left at (x, y); a small physical label on the glass, never read from the HUD"""
	w, h = 90*s, 115*s
	if layers:
		top = y
		for col, frac in layers:
			add(f'<rect x="{x+2*s:.1f}" y="{top-h*frac:.1f}" width="{w-4*s:.1f}" height="{h*frac:.1f}" fill="{col}" opacity="0.75"/>'); top -= h*frac
	elif fill:
		add(f'<rect x="{x+2*s:.1f}" y="{y-h*fh:.1f}" width="{w-4*s:.1f}" height="{h*fh:.1f}" fill="{fill}" opacity="0.7"/>')
	add(f'<path d="M{x:.1f},{y-h:.1f} L{x:.1f},{y:.1f} L{x+w:.1f},{y:.1f} L{x+w:.1f},{y-h:.1f}" fill="none" stroke="#7d96a8" stroke-width="{max(1.5, 2.5*s):.1f}"/>')
	if phys:
		lw, lh = 52*s, 16*s
		add(f'<rect x="{x+w/2-lw/2:.1f}" y="{y-h*0.42:.1f}" width="{lw:.1f}" height="{lh:.1f}" fill="#fff" stroke="#999" stroke-width="{0.6*s:.1f}"/>')
		if s >= 0.9: t(x+w/2, y-h*0.42+lh*0.72, phys, 7*s, "#444")
	return (x+w/2, y-h)  # the anchor: the middle of its rim

def chip(kind, cx, cy, txt, anchor=None, met=False, focus=False):
	"""a HUD label: the same size at every zoom; the type by its shape, colour, texture and sign at once"""
	if anchor:
		add(f'<line x1="{anchor[0]:.1f}" y1="{anchor[1]:.1f}" x2="{cx:.1f}" y2="{cy+14:.1f}" stroke="#555" stroke-width="1.5"/><circle cx="{anchor[0]:.1f}" cy="{anchor[1]:.1f}" r="3" fill="#555"/>')
	w = max(64, 8.2*len(txt)+44) if kind != "marker" else 34
	x0, y0, hh = cx-w/2, cy-14, 28
	ring = ' stroke="#111" stroke-width="4"' if focus else ''
	if kind == "given":  # a rectangle, square corners, solid white, a dark bar at its left; sign: a flask
		add(f'<rect x="{x0}" y="{y0}" width="{w}" height="{hh}" fill="#fff" stroke="#333" stroke-width="2"/>')
		add(f'<rect x="{x0}" y="{y0}" width="16" height="{hh}" fill="#333"/>')
		add(f'<path d="M{x0+5},{y0+7} h6 M{x0+6.5},{y0+7} v5 l-3,9 h11 l-3,-9 v-5" fill="none" stroke="#fff" stroke-width="1.6"/>')
		t(cx+8, cy+5, txt, 14)
	elif kind == "mystery":  # a pill, dashed outline, hatched texture; sign: "?"
		add(f'<rect x="{x0}" y="{y0}" width="{w}" height="{hh}" rx="14" fill="url(#hatch)" stroke="#8a6d3b" stroke-width="2.5" stroke-dasharray="6,4"/>')
		add(f'<circle cx="{x0+15}" cy="{cy}" r="10" fill="#8a6d3b"/>'); t(x0+15, cy+5, "?", 14, "#fff", weight="bold")
		t(cx+9, cy+5, txt + "?", 14, "#4a3510", style="italic")
	elif kind == "goal":  # an arrow-ended tag pointing down at its vessel, blue, dotted texture; sign: a target; a tick box
		add(f'<path d="M{x0},{y0} H{x0+w} V{y0+hh} H{cx+9} L{cx},{y0+hh+9} L{cx-9},{y0+hh} H{x0} Z" fill="url(#dots)" stroke="#1f5f8b" stroke-width="2.5"/>')
		add(f'<circle cx="{x0+14}" cy="{cy}" r="8" fill="none" stroke="#1f5f8b" stroke-width="2"/><circle cx="{x0+14}" cy="{cy}" r="3" fill="#1f5f8b"/>')
		bx = x0+w-22
		add(f'<rect x="{bx}" y="{cy-8}" width="16" height="16" fill="#fff" stroke="#1f5f8b" stroke-width="2"/>')
		if met: add(f'<path d="M{bx+3},{cy} l4,5 l7,-10" fill="none" stroke="#1a7f37" stroke-width="3"/>')
		t(cx-2, cy+5, txt, 13.5, "#1f5f8b", weight="bold")
	elif kind == "marker":  # a circle, solid yellow, one bold letter
		add(f'<circle cx="{cx}" cy="{cy}" r="16" fill="#f2c200" stroke="#333" stroke-width="2"/>'); t(cx, cy+6, txt, 17, weight="bold")
	elif kind == "own":  # a rounded rectangle with a folded corner, ruled paper; sign: a pencil
		add(f'<path d="M{x0+6},{y0} H{x0+w-10} L{x0+w},{y0+10} V{y0+hh-6} Q{x0+w},{y0+hh} {x0+w-6},{y0+hh} H{x0+6} Q{x0},{y0+hh} {x0},{y0+hh-6} V{y0+6} Q{x0},{y0} {x0+6},{y0} Z" fill="url(#ruled)" stroke="#9a8a50" stroke-width="2"/>')
		add(f'<path d="M{x0+w-10},{y0} V{y0+10} H{x0+w}" fill="#e8ddb0" stroke="#9a8a50" stroke-width="1.5"/>')
		add(f'<path d="M{x0+8},{cy+7} l12,-12 l3,3 l-12,12 z" fill="#555"/>')
		t(cx+7, cy+5, txt, 14, "#444", style="italic")
	if focus:
		add(f'<rect x="{x0-5}" y="{y0-5}" width="{w+10}" height="{hh+10}" rx="6" fill="none" stroke="#111" stroke-width="2" stroke-dasharray="3,2"/>')
	return w

def bench(px, py, pw, ph, s, title, note, shown=None, focus=None):
	add(f'<rect x="{px}" y="{py}" width="{pw}" height="{ph}" fill="#fbfaf7" stroke="#bbb"/>')
	t(px+pw/2, py+28, title, 18, weight="bold"); t(px+pw/2, py+50, note, 13, "#555")
	add(f'<rect x="{px}" y="{py+ph-60}" width="{pw}" height="60" fill="#d9d2c3"/>')  # the bench top
	base = py+ph-60
	gap = 150*s
	x0 = px+pw/2 - (5*90*s + 4*(gap-90*s))/2
	spec = [("given", "hydrochloric acid, 1 M", dict(fill="#e8f4d9"), "HCl 1 M"),
		("given", "oil on water", dict(layers=[("#cfe6f5", 0.35), ("#f4e3a1", 0.22)]), "oil/water"),
		("marker", "A", {}, "A"), ("marker", "B", {}, "B"), ("marker", "C", dict(fill="#f4e3a1", fh=0.22), "C")]
	anchors = []
	for k, (kind, txt, kw, phys) in enumerate(spec):
		anchors.append(vessel(x0 + k*gap, base, s, phys=phys, **kw))
	return anchors, base

def chip_w(kind, txt):
	return max(64, 8.2*len(txt)+44) if kind != "marker" else 34

def place(anchors, labels, top, pl, pr, focus=None):
	"""the HUD labels over their vessels, in tiers above the highest rim: each vessel's labels a stack, and a stack that would cover
	the one before it goes a tier up rather than far sideways (Screen's to settle)"""
	rows = {}
	for (k, kind, txt, met) in labels:
		rows.setdefault(k, []).append((kind, txt, met))
	last = [-1e9, -1e9, -1e9]
	gap, tier_h = 10, 124
	for k in sorted(rows, key=lambda k: anchors[k][0]):
		w = max(chip_w(kind, txt) for kind, txt, _ in rows[k])
		ax = anchors[k][0]
		best = None
		for tier in range(3):
			x = max(ax, last[tier] + gap + w/2)
			x = min(max(x, pl + w/2 + 6), pr - w/2 - 6)
			if x - w/2 < last[tier] + gap:
				continue
			if best is None or abs(x - ax) < 30:
				best = (tier, x)
			if abs(x - ax) < 30:
				break
		tier, x = best
		last[tier] = x + w/2
		for j, (kind, txt, met) in enumerate(rows[k]):
			y = top - tier*tier_h - j*38
			chip(kind, x, y, txt, anchor=anchors[k] if j == 0 else None, met=met, focus=(focus == (k, kind)))

labels = [(0, "given", "hydrochloric acid, 1 M", False), (1, "given", "oil on water", False),
	(2, "goal", "the acid here", False), (2, "marker", "A", False),
	(3, "goal", "the water here", False), (3, "marker", "B", False), (3, "own", "acid?", False),
	(4, "goal", "the oil here", True), (4, "marker", "C", False)]

# 1: zoomed out (the bench small, the labels as large as ever, pushed apart)
a, base = bench(20, 70, 720, 690, 0.5, "Zoomed out (x0.5)", "the vessels small; the HUD labels as large as ever, pushed apart, each tied to its vessel")
place(a, labels, base-150, 20, 740)
# 2: the usual zoom
a, base = bench(760, 70, 720, 690, 1.0, "The usual zoom (x1)", "the small physical label on each glass; its HUD label above it")
place(a, labels, base-170, 760, 1480)
# 3: zoomed in, the view holding cups A to C
s3 = 2.0
px, py, pw, ph = 20, 780, 720, 690
add(f'<clipPath id="c3"><rect x="{px}" y="{py}" width="{pw}" height="{ph}"/></clipPath><g clip-path="url(#c3)">')
add(f'<rect x="{px}" y="{py}" width="{pw}" height="{ph}" fill="#fbfaf7" stroke="#bbb"/>')
add(f'<rect x="{px}" y="{py+ph-60}" width="{pw}" height="60" fill="#d9d2c3"/>')
base = py+ph-60
anc = {2: vessel(px+40, base, s3, phys="A"), 3: vessel(px+250, base, s3, phys="B"), 4: vessel(px+460, base, s3, fill="#f4e3a1", fh=0.22, phys="C")}
add('</g>')
t(px+pw/2, py+28, "Zoomed in (x2)", 18, weight="bold"); t(px+pw/2, py+50, "the physical labels readable on the glass, still not clickable; the HUD labels the same size as before", 13, "#555")
for k in (2, 3, 4):
	for j, (kk, kind, txt, met) in enumerate([l for l in labels if l[0] == k]):
		chip(kind, anc[k][0], anc[k][1]-60-j*38, txt, anchor=anc[k] if j == 0 else None, met=met)
# 4: a HUD label focused: the hover-actions ring round it (Screen: 738's chips), the vessel outlined
px, py = 760, 780
add(f'<rect x="{px}" y="{py}" width="720" height="690" fill="#fbfaf7" stroke="#bbb"/>')
t(px+360, py+28, "A HUD label focused: the ring of actions round it", 18, weight="bold"); t(px+360, py+50, "opened by a press, Tab or Enter; stays until the pointer leaves both, or Escape; the vessel outlined", 13, "#555")
def ring(cx, cy, kind, txt, acts, heard, met=False):
	r = 78
	n = len(acts)
	for j, a_ in enumerate(acts):
		ang = -math.pi/2 + (j - (n-1)/2) * 0.95 + (math.pi if j >= 2 else 0) * 0
		ang = -math.pi/2 + 2*math.pi*j/n if n > 2 else (-math.pi/2 + (j-0.5)*1.4)
		x, y = cx + r*1.55*math.cos(ang), cy + r*math.sin(ang)
		cw = 7.2*len(a_)+22
		add(f'<line x1="{cx}" y1="{cy}" x2="{x}" y2="{y}" stroke="#bbb" stroke-width="1"/>')
		add(f'<rect x="{x-cw/2}" y="{y-12}" width="{cw}" height="24" rx="12" fill="#fff" stroke="#555" stroke-width="1.5"/>'); t(x, y+4.5, a_, 12.5)
	chip(kind, cx, cy, txt, met=met, focus=True)
	t(cx, cy+r+40, heard, 12, "#555", family="Menlo, monospace")
# the vessel outlined (the focus outline the user chose), its label focused
vx, vy = px+130, py+640
add(f'<path d="M{vx},{vy-115} L{vx},{vy} L{vx+90},{vy} L{vx+90},{vy-115}" fill="none" stroke="#fff" stroke-width="9"/>')
add(f'<path d="M{vx},{vy-115} L{vx},{vy} L{vx+90},{vy} L{vx+90},{vy-115}" fill="none" stroke="#7d96a8" stroke-width="2.5"/>')
add(f'<rect x="{vx+2}" y="{vy-63}" width="86" height="61" fill="#e8f4d9" opacity="0.7"/>')
ring(px+175, py+430, "given", "hydrochloric acid, 1 M", ["hydrochloric acid: card", "water: card"], 'given label: "hydrochloric acid, 1 M"')
add(f'<line x1="{vx+45}" y1="{vy-115}" x2="{px+175}" y2="{py+444}" stroke="#555" stroke-width="1.5"/>')
ring(px+530, py+190, "goal", "the oil here", ["what counts", "progress: met", "show the cup"], 'goal, met: "the oil here"', met=True)
ring(px+530, py+500, "own", "acid?", ["edit", "remove"], 'your label: "acid?"')
t(W/2, H-12, "Types differ by shape (rectangle, pill, arrow tag, circle, folded card), texture (solid, hatched, dotted, solid, ruled), sign (flask, ?, target, letter, pencil) and colour.", 14, "#333")
add('</svg>')
open('labels_hud.svg', 'w').write("\n".join(o))
