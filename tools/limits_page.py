#!/usr/bin/env python3
"""The ray limits' page (Stage 465, docs/TDD_465_ZOOM_MEASURED.md): each limit's pictures beside today's, with its gain.

A limit on what a ray may do (LAB_NODES and the rest, set in the host's environment) is taken or not by how its picture
looks, the user's to judge. `make pass-times ... WITH='LAB_NODES=1 ...' SHOTS=build/limits/shots/<play>` leaves each
version's pictures at a play's shots in a folder of its own, and its table of milliseconds in
build/profile/pass_times_<name>.json. This writes build/limits/index.html from them: for each limit and each shot,
today's picture and the limit's, side by side or one in the other's place (a click, or the space bar: what moves is
seen at once), the mark's mean frame with and without beside it, and how many of the picture's pixels differ.

  limits_page.py [--shots build/limits/shots] [--times build/profile] [--out build/limits/index.html]
  limits_page.py --self-test
"""
import html
import json
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = "the_tree" # the folder of the version with no limit asked (pass_times.py: its label, made a file's name)
MODES = {"plain": "the frame's own time, the governor off", "governed": "a player's frame, governed", "whole": "the list waited for", "passes": "each pass waited for"}
FIRST = ["zoom", "zoom_beaker", "nested", "cost"] # the plays in the page's order: the zoom's own first
SEEN = 8 # a pixel "differs" where a channel is this many of 255 apart: under it, the corrections' own grain


def png_pixels(path):
	"""A PNG's size and rows (8 bits a channel, RGB or RGBA, not interlaced: what the host saves): (w, h, channels, bytes)."""
	data = open(path, "rb").read()
	if data[:8] != b"\x89PNG\r\n\x1a\n":
		raise ValueError("%s is not a PNG" % path)
	at, packed, w, h, channels = 8, b"", 0, 0, 0
	while at < len(data):
		size, kind = struct.unpack(">I4s", data[at:at + 8])
		body = data[at + 8:at + 8 + size]
		if kind == b"IHDR":
			w, h, depth, colour, _, _, interlace = struct.unpack(">IIBBBBB", body)
			channels = {2: 3, 6: 4}.get(colour, 0)
			if depth != 8 or not channels or interlace:
				raise ValueError("%s: not 8-bit RGB or RGBA, not interlaced" % path)
		elif kind == b"IDAT":
			packed += body
		at += 12 + size
	raw = zlib.decompress(packed)
	stride = w * channels
	out = bytearray(h * stride)
	before = bytearray(stride)
	for y in range(h):
		kind = raw[y * (stride + 1)]
		row = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
		if kind == 1:
			for i in range(channels, stride):
				row[i] = (row[i] + row[i - channels]) & 255
		elif kind == 2:
			for i in range(stride):
				row[i] = (row[i] + before[i]) & 255
		elif kind == 3:
			for i in range(stride):
				row[i] = (row[i] + (((row[i - channels] if i >= channels else 0) + before[i]) >> 1)) & 255
		elif kind == 4:
			for i in range(stride):
				a = row[i - channels] if i >= channels else 0
				b = before[i]
				c = before[i - channels] if i >= channels else 0
				p = a + b - c
				pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
				row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
		out[y * stride:(y + 1) * stride] = row
		before = row
	return w, h, channels, bytes(out)


def apart(a, b):
	"""Two pictures' pixels that differ (a channel SEEN of 255 apart or more), and the pixels in all; None where they
	are not one size."""
	wa, ha, ca, pa = png_pixels(a)
	wb, hb, cb, pb = png_pixels(b)
	if (wa, ha) != (wb, hb):
		return None
	if pa == pb and ca == cb:
		return 0, wa * ha
	count = 0
	for y in range(ha):
		ra, rb = pa[y * wa * ca:(y + 1) * wa * ca], pb[y * wb * cb:(y + 1) * wb * cb]
		if ca == cb and ra == rb:
			continue
		for x in range(wa):
			i, j = x * ca, x * cb
			if abs(ra[i] - rb[j]) >= SEEN or abs(ra[i + 1] - rb[j + 1]) >= SEEN or abs(ra[i + 2] - rb[j + 2]) >= SEEN:
				count += 1
	return count, wa * ha


def stamp(path):
	one = os.stat(path)
	return [one.st_mtime_ns, one.st_size]


def counted(pairs, kept):
	"""Each pair's pixels apart ({(a, b): apart's}), read from the kept file where neither picture changed since, the
	rest counted four at a time: a picture's rows are unpacked in Python, a second or two each."""
	try:
		known = json.load(open(kept))
	except (OSError, ValueError):
		known = {}
	out, asked = {}, []
	for a, b in pairs:
		was = known.get(a + "|" + b)
		if was and was[0] == stamp(a) + stamp(b):
			out[(a, b)] = tuple(was[1]) if was[1] is not None else None
		else:
			asked.append((a, b))
	if asked:
		import multiprocessing
		with multiprocessing.Pool(min(4, len(asked))) as pool:
			for pair, count in zip(asked, pool.starmap(apart, asked)):
				out[pair] = count
				known[pair[0] + "|" + pair[1]] = [stamp(pair[0]) + stamp(pair[1]), count]
		os.makedirs(os.path.dirname(kept), exist_ok=True)
		with open(kept, "w") as file:
			json.dump(known, file)
	return out


def times(folder):
	"""Every kept table of the limits' runs: {play: {mode: {version label: {mark: mean ms}}}}, and each comparison's
	verdicts {play: {mode: {label: {mark: (difference, verdict)}}}}."""
	means, verdicts = {}, {}
	for name in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
		if not (name.startswith("pass_times_limits_") and name.endswith(".json")):
			continue
		table = json.load(open(os.path.join(folder, name)))
		play = os.path.splitext(os.path.basename(table["play"]))[0]
		mode = table["mode"]
		for version in table["versions"]:
			of = means.setdefault(play, {}).setdefault(mode, {}).setdefault(version["label"], {})
			for mark, one in version["marks"].items():
				value = one.get("mean", one.get("sum", one.get("list", one.get("frame"))))
				if value is not None:
					of[mark] = value
		for compared in table["compared"]:
			of = verdicts.setdefault(play, {}).setdefault(mode, {}).setdefault(compared["new"], {})
			for row in compared["marks"]:
				of[row["mark"]] = (row["base"], row["new"], row["verdict"])
	return means, verdicts


def slug(label):
	import re
	return re.sub(r"[^A-Za-z0-9_=.-]+", "_", label) # (as pass_times.py names a version's pictures' folder)


PAGE = """<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>Ray limits: the pictures</title>
<style>
body { font: 15px/1.45 -apple-system, "Helvetica Neue", sans-serif; margin: 24px; background: #f4f3f0; color: #1d1d1f; }
h1 { font-size: 22px; margin: 0 0 4px; } h2 { font-size: 18px; margin: 36px 0 6px; } h3 { font-size: 15px; margin: 22px 0 6px; }
p { max-width: 70em; margin: 6px 0; } .dim { color: #666; }
table { border-collapse: collapse; margin: 8px 0 14px; } td, th { padding: 3px 10px; text-align: right; border-bottom: 1px solid #ddd; }
th:first-child, td:first-child { text-align: left; } .gain { color: #0a6b2d; font-weight: 600; } .none { color: #888; }
.pair { display: flex; gap: 8px; margin: 6px 0 2px; } .pair figure { margin: 0; flex: 1; min-width: 0; }
.pair img { width: 100%; display: block; background: #000; cursor: pointer; } figcaption { font-size: 12px; color: #555; padding: 2px 0; }
.flip { margin: 6px 0 2px; max-width: 1280px; } .flip img { width: 100%; display: block; cursor: pointer; }
.shot { margin: 0 0 22px; padding: 10px 12px; background: #fff; border: 1px solid #ddd; border-radius: 6px; }
.bar { position: sticky; top: 0; background: #f4f3f0; padding: 8px 0; z-index: 2; border-bottom: 1px solid #ccc; }
button { font: inherit; padding: 3px 12px; margin-right: 8px; } nav a { margin-right: 14px; }
</style></head><body>
<h1>Ray limits: today's picture and each limit's</h1>
<p class="dim">Stage 465. Each limit is a study's knob; nothing is taken until you choose. Pictures are the GPU's own, settled, at each zoom level of the play.</p>
<div class="bar"><button id="mode">Flip in place</button><span class="dim">In "flip" a click on a picture (or the space bar) puts the other in its place; in "side by side" a click opens the picture whole.</span>
<nav>__NAV__</nav></div>
__BODY__
<script>
let flip = false;
const button = document.getElementById("mode");
function show() {
	document.querySelectorAll(".pair").forEach(e => e.style.display = flip ? "none" : "flex");
	document.querySelectorAll(".flip").forEach(e => e.style.display = flip ? "block" : "none");
	button.textContent = flip ? "Side by side" : "Flip in place";
}
function turn(img) {
	const now = img.dataset.now === "b" ? "a" : "b";
	img.dataset.now = now;
	img.src = img.dataset[now];
	img.nextElementSibling.textContent = now === "a" ? "today (click: the limit)" : img.dataset.name + " (click: today)";
}
button.onclick = () => { flip = !flip; show(); };
document.querySelectorAll(".flip img").forEach(img => img.onclick = () => turn(img));
document.querySelectorAll(".pair img").forEach(img => img.onclick = () => window.open(img.src));
document.addEventListener("keydown", e => {
	if (e.code !== "Space" || !flip) return;
	e.preventDefault();
	let best = null, least = 1e9;
	document.querySelectorAll(".flip img").forEach(img => { const r = img.getBoundingClientRect(); const d = Math.abs(r.top + r.height / 2 - innerHeight / 2); if (d < least) { least = d; best = img; } });
	if (best) turn(best);
});
show();
</script></body></html>
"""


def page(shots, times_folder, out):
	"""The page written: a section a limit, in it each play's shots as pairs. Returns the pairs it shows."""
	means, verdicts = times(times_folder)
	plays = sorted(p for p in os.listdir(shots) if os.path.isdir(os.path.join(shots, p, BASE))) if os.path.isdir(shots) else []
	labels = []
	for play in plays:
		for folder in sorted(os.listdir(os.path.join(shots, play))):
			if folder != BASE and os.path.isdir(os.path.join(shots, play, folder)) and folder not in labels:
				labels.append(folder)
	body, nav, pairs = [], [], 0
	here = os.path.dirname(os.path.abspath(out))
	every = []
	for folder in labels:
		for play in plays:
			if os.path.isdir(os.path.join(shots, play, folder)):
				for shot in sorted(f for f in os.listdir(os.path.join(shots, play, BASE)) if f.endswith(".png")):
					if os.path.exists(os.path.join(shots, play, folder, shot)):
						every.append((os.path.join(shots, play, BASE, shot), os.path.join(shots, play, folder, shot)))
	counts = counted(every, os.path.join(here, "apart.json"))
	# first, every limit at a glance: a play and a mode a table, a version a row, the marks where the view rests
	for play in sorted(means, key=lambda p: (FIRST.index(p) if p in FIRST else len(FIRST), p)):
		for mode in sorted(means[play], key=lambda m: (m != "plain", m)):
			base = means[play][mode].get("the tree", {})
			# (a table keeps its marks by name: the fitted view first, then the views as they close, then the closest's
			# arrival and settling, where a picture that does not change pays)
			marks = [m for m in base if m.startswith("hold")]
			marks = sorted(marks, key=lambda m: (m != "hold fit", m)) + [m for m in ("arrive 6x", "settle 6x") if m in base and marks] or list(base)
			rows = ["<tr><th>%s, %s (mean ms a frame)</th>%s</tr>" % (html.escape(play), html.escape(MODES.get(mode, mode)), "".join("<th>%s</th>" % html.escape(m) for m in marks))]
			for label, of in means[play][mode].items():
				cells = []
				for m in marks:
					if m not in of:
						cells.append("<td></td>")
						continue
					said = verdicts.get(play, {}).get(mode, {}).get(label, {}).get(m, (0, 0, ""))[2]
					gain = label != "the tree" and said == "apart" and of[m] < base[m]
					cells.append('<td class="%s">%.1f</td>' % ("gain" if gain else "", of[m]))
				rows.append("<tr><td>%s</td>%s</tr>" % ('<a href="#%s">%s</a>' % (html.escape(slug(label)), html.escape(label.replace("with ", "", 1))) if slug(label) in labels else html.escape("today" if label == "the tree" else label.replace("with ", "", 1)), "".join(cells)))
			body.append("<table>%s</table>" % "".join(rows))
	if means:
		body.append('<p class="dim">Green: apart from today beyond the turns\' own spread. 120 frames a second is 8.3 ms.</p>')
	for folder in labels:
		name = folder.replace("with_", "", 1)
		body.append('<h2 id="%s">%s</h2>' % (html.escape(folder), html.escape(name)))
		nav.append('<a href="#%s">%s</a>' % (html.escape(folder), html.escape(name)))
		for play in plays:
			if not os.path.isdir(os.path.join(shots, play, folder)):
				continue
			# the play's milliseconds with and without, a mode a table
			for mode in sorted(means.get(play, {})):
				base = means[play][mode].get("the tree", {})
				new = next((v for label, v in means[play][mode].items() if slug(label) == folder), None)
				verdict = next((v for label, v in verdicts.get(play, {}).get(mode, {}).items() if slug(label) == folder), {})
				if not new:
					continue
				rows = ["<tr><th>%s, %s: mark</th><th>today, ms</th><th>the limit, ms</th><th>difference</th><th></th></tr>" % (html.escape(play), html.escape(MODES.get(mode, mode)))]
				for mark, value in base.items():
					if mark not in new:
						continue
					a, b, said = verdict.get(mark, (value, new[mark], ""))
					gain = said == "apart" and b < a
					rows.append('<tr><td>%s</td><td>%.2f</td><td>%.2f</td><td class="%s">%+.2f (%+.0f %%)</td><td class="none">%s</td></tr>' % (html.escape(mark), a, b,
							"gain" if gain else "none", b - a, 100.0 * (b - a) / a if a > 0 else 0.0, html.escape(said)))
				body.append("<table>%s</table>" % "".join(rows))
			for shot in sorted(f for f in os.listdir(os.path.join(shots, play, BASE)) if f.endswith(".png")):
				a, b = os.path.join(shots, play, BASE, shot), os.path.join(shots, play, folder, shot)
				if not os.path.exists(b):
					continue
				count = counts.get((a, b))
				said = "pictures of two sizes" if count is None else "the same picture, bit for bit" if count[0] == 0 else "%d of %d pixels differ by %d/255 or more (%.2f %%)" % (count[0], count[1], SEEN, 100.0 * count[0] / count[1])
				ra, rb = os.path.relpath(a, here), os.path.relpath(b, here)
				body.append('<div class="shot"><h3>%s: %s</h3><p class="dim">%s</p>' % (html.escape(play), html.escape(shot[:-4]), said)
						+ '<div class="pair"><figure><img src="%s" loading="lazy"><figcaption>today</figcaption></figure><figure><img src="%s" loading="lazy"><figcaption>%s</figcaption></figure></div>' % (ra, rb, html.escape(name))
						+ '<div class="flip"><img src="%s" data-a="%s" data-b="%s" data-name="%s" data-now="a" loading="lazy"><figcaption>today (click: the limit)</figcaption></div></div>' % (ra, ra, rb, html.escape(name)))
				pairs += 1
	os.makedirs(here, exist_ok=True)
	with open(out, "w") as file:
		file.write(PAGE.replace("__NAV__", "".join(nav)).replace("__BODY__", "\n".join(body) if body else "<p>No pictures yet.</p>"))
	return pairs


def png_made(path, w, h, pixel):
	"""A PNG written (RGB, rows unfiltered but the second, by Paeth: the reader's filters met)."""
	raw = b""
	before = bytes(w * 3)
	for y in range(h):
		row = bytes(c for x in range(w) for c in pixel(x, y))
		if y == 1:
			out = bytearray(len(row))
			for i in range(len(row)):
				a = row[i - 3] if i >= 3 else 0
				b = before[i]
				c = before[i - 3] if i >= 3 else 0
				p = a + b - c
				pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
				out[i] = (row[i] - (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
			raw += b"\x04" + bytes(out)
		else:
			raw += b"\x00" + row
		before = row

	def chunk(kind, body):
		return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
	with open(path, "wb") as file:
		file.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def self_test():
	import tempfile
	with tempfile.TemporaryDirectory() as folder:
		shots = os.path.join(folder, "shots")
		for version, shift in ((BASE, 0), ("with_LAB_NODES=1", 40)):
			os.makedirs(os.path.join(shots, "zoom", version))
			# the limit's picture: three pixels of sixteen another colour
			png_made(os.path.join(shots, "zoom", version, "zoom-6x.png"), 4, 4, lambda x, y: (10 * x + (shift if y == 2 and x < 3 else 0), 20 * y, 7))
		count = apart(os.path.join(shots, "zoom", BASE, "zoom-6x.png"), os.path.join(shots, "zoom", "with_LAB_NODES=1", "zoom-6x.png"))
		if count != (3, 16):
			print("limits_page: self-test: the pictures differ in %s, not (3, 16)" % (count,))
			return 1
		os.makedirs(os.path.join(folder, "profile"))
		with open(os.path.join(folder, "profile", "pass_times_limits_zoom_plain.json"), "w") as file:
			json.dump({"play": "data/plays/zoom.json", "mode": "plain", "versions": [{"label": "the tree", "marks": {"hold 6x": {"mean": 20.0}}},
				{"label": "with LAB_NODES=1", "marks": {"hold 6x": {"mean": 15.0}}}],
				"compared": [{"base": "the tree", "new": "with LAB_NODES=1", "marks": [{"mark": "hold 6x", "base": 20.0, "new": 15.0, "difference": -5.0, "verdict": "apart"}]}]}, file)
		out = os.path.join(folder, "limits", "index.html")
		pairs = page(shots, os.path.join(folder, "profile"), out)
		text = open(out).read()
		for want in ("LAB_NODES=1", "3 of 16 pixels differ", "-5.00 (-25 %)", 'class="gain"', "../shots/zoom/the_tree/zoom-6x.png", "time, the governor off", '<td class="gain">15.0</td>'):
			if want not in text:
				print("limits_page: self-test: the page lacks %r" % want)
				return 1
		if pairs != 1:
			print("limits_page: self-test: %d pairs, not 1" % pairs)
			return 1
		# the counts are kept: a picture changed is counted again
		kept = json.load(open(os.path.join(folder, "limits", "apart.json")))
		if len(kept) != 1 or list(kept.values())[0][1] != [3, 16]:
			print("limits_page: self-test: the kept counts are %s" % kept)
			return 1
		png_made(os.path.join(shots, "zoom", "with_LAB_NODES=1", "zoom-6x.png"), 4, 4, lambda x, y: (10 * x + (40 if y == 2 else 0), 20 * y, 7))
		page(shots, os.path.join(folder, "profile"), out)
		if "4 of 16 pixels differ" not in open(out).read():
			print("limits_page: self-test: a picture changed is not counted again")
			return 1
	print("limits_page: self-test ok")
	return 0


def main():
	args = sys.argv[1:]
	if "--self-test" in args:
		return self_test()

	def value(flag, otherwise):
		return args[args.index(flag) + 1] if flag in args and args.index(flag) + 1 < len(args) else otherwise
	shots = value("--shots", os.path.join(ROOT, "build", "limits", "shots"))
	out = value("--out", os.path.join(ROOT, "build", "limits", "index.html"))
	pairs = page(shots, value("--times", os.path.join(ROOT, "build", "profile")), out)
	print("limits_page: %d pairs of pictures in %s" % (pairs, out))
	return 0 if pairs else 1


if __name__ == "__main__":
	sys.exit(main())
