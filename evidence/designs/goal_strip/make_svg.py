#!/usr/bin/env python3
# Stage 1513's mock-ups (docs/TDD_1513_GOAL_STRIP.md): the goal strip, variant A (along the top, under the top bar) and
# variant B (a stack in the top-left corner), drawn flat at the screen's own pixels (1920 x 1080), with a band under the
# screen for puzzle 77 (a proportional bar) and puzzle 52 (a secret bench: terms met, no amount).
# python3 -I make_svg.py   (writes variant_a.svg and variant_b.svg beside it)
import os

# the existing palette (native/game/src/ui_impl.hpp; Stage 1427's chip: signs::FILL and its edge)
FILL, EDGE, INK, DIM = "#23272d", "#4a525c", "#e6e6e6", "#9a9a9a"
TRACK, BAR, GOOD, GOOD_DARK = "#3a4048", "#8fa6bd", "#78c88c", "#1a8a3a"
SIGN = "#8fb8e0"  # the goal type's target sign (label_types.hpp's goal blue, lightened to read on a dark chip)
WALL, WALL_GRID, WALL_INK, BG, BUTTON = "#dedede", "#c4c4c4", "#505050", "#2a2a2a", "#505050"
CHIP_W, CHIP_H, GAP = 320, 52, 8


def esc(s):
	return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=14, fill=INK, anchor="start", weight="normal"):
	return f'<text x="{x}" y="{y}" font-family="Helvetica, Arial, sans-serif" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{weight}">{esc(s)}</text>'


def target(cx, cy):
	return (f'<circle cx="{cx}" cy="{cy}" r="7" fill="none" stroke="{SIGN}" stroke-width="2"/>'
			f'<circle cx="{cx}" cy="{cy}" r="2.5" fill="{SIGN}"/>')


def check(x, y, colour):  # a 16 px box with a tick
	return (f'<rect x="{x}" y="{y}" width="16" height="16" rx="2" fill="{colour}"/>'
			f'<polyline points="{x + 3.5},{y + 8.5} {x + 7},{y + 12} {x + 13},{y + 4.5}" fill="none" stroke="#ffffff" stroke-width="2.2"/>')


def chip(x, y, words, state, share=0.0, terms=None):
	"""state: open | part | met; terms: (met, of) shows segments (a secret bench), else a proportional bar"""
	out = [f'<rect x="{x + 0.5}" y="{y + 0.5}" width="{CHIP_W - 1}" height="{CHIP_H - 1}" rx="3" fill="{FILL}" stroke="{GOOD if state == "met" else EDGE}" stroke-width="1"/>']
	out.append(target(x + 16, y + 17))
	out.append(text(x + 32, y + 22, words, 14, INK))
	bx, by, bw, bh = x + 32, y + 33, CHIP_W - 32 - 64, 8
	if terms is None:
		out.append(f'<rect x="{bx}" y="{by}" width="{bw}" height="{bh}" rx="1" fill="{TRACK}"/>')
		w = bw if state == "met" else bw * share
		if w > 0:
			out.append(f'<rect x="{bx}" y="{by}" width="{w:.1f}" height="{bh}" rx="1" fill="{GOOD if state == "met" else BAR}"/>')
	else:
		met, of = terms
		seg = (bw - (of - 1) * 4) / of
		for k in range(of):
			on = state == "met" or k < met
			out.append(f'<rect x="{bx + k * (seg + 4):.1f}" y="{by}" width="{seg:.1f}" height="{bh}" rx="1" fill="{(GOOD if state == "met" else BAR) if on else TRACK}"/>')
	rx = x + CHIP_W - 12
	if state == "met":
		out.append(check(rx - 16, y + 29, GOOD_DARK))
		out.append(text(rx - 22, y + 41, "met", 13, GOOD, "end"))
	elif state == "open":
		out.append(text(rx, y + 41, "open", 13, DIM, "end"))
	else:
		out.append(text(rx, y + 41, f"{terms[0]} of {terms[1]}" if terms else f"{round(share * 100)} %", 13, INK, "end"))
	return "\n".join(out)


def screen(goals, variant):
	o = [f'<rect x="0" y="0" width="1920" height="1080" fill="{BG}"/>',
		 f'<rect x="0" y="64" width="1920" height="1016" fill="{WALL}"/>']
	for gx in range(0, 1920, 40):  # the wall's grid
		o.append(f'<line x1="{gx}" y1="64" x2="{gx}" y2="1080" stroke="{WALL_GRID}" stroke-width="0.5"/>')
	# the top bar's buttons, as laid out today (ui_impl.hpp's rects)
	for (bx, bw, s) in [(16, 240, "experiments"), (270, 96, "pause"), (704, 200, "check"), (916, 80, "reset"), (1006, 104, "notebook"),
						(1670, 110, "debug"), (1790, 120, "notices")]:
		o.append(f'<rect x="{bx}" y="14" width="{bw}" height="36" rx="3" fill="{BUTTON}"/>' + text(bx + bw / 2, 37, s, 14, INK, "middle"))
	o.append(f'<rect x="380" y="14" width="312" height="36" rx="3" fill="#3a3a3a"/>' + text(536, 37, "clock speed  1x", 13, DIM, "middle"))
	o.append(text(1120, 38, "02:41.5", 18, INK) + text(1220, 38, "keeping", 13, DIM))
	o.append(f'<rect x="1436" y="6" width="110" height="52" rx="3" fill="#3a3a3a"/>' + text(1491, 37, "safety", 12, DIM, "middle"))
	# the bench: its squares, and a few vessels standing on it (outlines only: the picture is the renderer's)
	o.append(f'<rect x="400" y="440" width="1120" height="600" fill="none" stroke="#b0b0b0" stroke-width="1" stroke-dasharray="6 6"/>')
	o.append(f'<line x1="400" y1="1000" x2="1520" y2="1000" stroke="#8a8a8a" stroke-width="2"/>')
	for (vx, vw, vh, name) in [(520, 90, 120, "beaker"), (700, 90, 120, "beaker"), (900, 60, 150, "funnel"), (1100, 110, 70, "dish"), (1300, 90, 120, "beaker")]:
		o.append(f'<rect x="{vx}" y="{1000 - vh}" width="{vw}" height="{vh}" fill="none" stroke="#6c7680" stroke-width="2"/>')
	o.append(text(960, 1030, "the bench (1120 x 600 px); vessels as outlines", 13, WALL_INK, "middle"))
	# the view's own buttons, top right of the room
	o.append(f'<rect x="1850" y="70" width="64" height="28" rx="3" fill="{BUTTON}"/>' + text(1882, 89, "fit", 13, INK, "middle"))
	# the booknotes: Supplies and Storage left, the details right
	for (bx, by, s) in [(0, 308, "supplies"), (0, 768, "storage"), (1808, 308, "details")]:
		o.append(f'<rect x="{bx}" y="{by}" width="112" height="47" rx="3" fill="#383838"/>' + text(bx + 56, by + 29, s, 14, INK, "middle"))
	# the strip
	n = len(goals)
	if variant == "A":
		w = n * CHIP_W + (n - 1) * GAP
		x0, y0 = 960 - w / 2, 72
		for k, g in enumerate(goals):
			o.append(chip(x0 + k * (CHIP_W + GAP), y0, *g))
		o.append(dims(x0, y0 + CHIP_H + 10, w, f"{w} x {CHIP_H} px, centred, 8 px under the top bar"))
	else:
		x0, y0 = 12, 76
		for k, g in enumerate(goals):
			o.append(chip(x0, y0 + k * (CHIP_H + 6), *g))
		h = n * CHIP_H + (n - 1) * 6
		o.append(dims(x0, y0 + h + 10, CHIP_W, f"{CHIP_W} x {h} px; Supplies' booknote at y 308"))
	return "\n".join(o)


def dims(x, y, w, s):
	return (f'<line x1="{x}" y1="{y}" x2="{x + w}" y2="{y}" stroke="#c03030" stroke-width="1"/>'
			f'<line x1="{x}" y1="{y - 4}" x2="{x}" y2="{y + 4}" stroke="#c03030"/><line x1="{x + w}" y1="{y - 4}" x2="{x + w}" y2="{y + 4}" stroke="#c03030"/>'
			+ text(x, y + 18, s, 13, "#c03030"))


P57 = [("the table salt, dry and alone", "met"), ("the chalk, alone", "part", 0.5), ("the rust, alone", "open")]


def band(variant):
	y = 1100
	o = [f'<rect x="0" y="{y}" width="1920" height="360" fill="#1e1e1e"/>',
		 text(24, y + 34, f"Variant {variant}: puzzle 57 above (Everything back: one met, one half, one open). Below, the same chip on two other benches.", 18, INK, weight="bold")]
	o.append(text(24, y + 80, "Puzzle 77 (Copper round; not secret: contents told, so a proportional bar). 0.54 g of red copper handed in, pure:", 15, INK))
	o.append(chip(24, y + 96, "at least 0.9 g of red copper", "part", 0.6))
	o.append(text(364, y + 120, "60 % = 0.54 / 0.9 g, begun at the empty slot's 0 g (not at the first hand-in: TDD §4)", 14, DIM))
	o.append(text(24, y + 186, "Puzzle 52 (Sharp or deep; secret: contents kept). A term reading contents shows met or not met only; the chip fills by terms met:", 15, INK))
	o.append(chip(24, y + 202, "all of the chalk dissolved in one cup", "part", 0.0, (1, 2)))
	o.append(chip(24 + CHIP_W + 16, y + 202, "all of the chalk dissolved in one cup", "met", 1.0, (2, 2)))
	o.append(text(24 + 2 * CHIP_W + 40, y + 226, "segments, not a bar: a count of terms met, never an amount (Puzzle's rule, 2026-12-25)", 14, DIM))
	o.append(text(24, y + 300, "Chip: 320 x 52 px, opaque #23272d, 1 px edge #4a525c (green #78c88c when met); target sign 16 px; words 14 px; bar 8 px; state 13 px:", 14, DIM))
	o.append(text(24, y + 322, "\"open\" (nothing handed in), a percent or \"n of m\" (handed in, short), a tick and \"met\". No glow; colour never alone (the tick and the word).", 14, DIM))
	return "\n".join(o)


def write(variant):
	body = screen(P57, variant) + "\n" + band(variant)
	svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="1460" viewBox="0 0 1920 1460">\n{body}\n</svg>\n'
	with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), f"variant_{variant.lower()}.svg"), "w") as f:
		f.write(svg)


for v in ("A", "B"):
	write(v)
