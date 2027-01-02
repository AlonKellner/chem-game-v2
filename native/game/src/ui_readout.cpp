// the view's mapping, probes' readings, the readout, the editor's and the panel's paint (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "lab/names.hpp"
#include "lab/mixtures.hpp"
#include "lab/actions.hpp"
#include "lab/shock.hpp"
#include "lab/scan.hpp"
#include "ui_kinds.hpp"

namespace lab {

auto Ui::Impl::at_view(const std::vector<OpticsBody> &bodies, float s) const -> std::vector<OpticsBody> {
	relays_at_view.clear();
	prints_at_view.clear();
	std::vector<OpticsBody> out;
	out.reserve(bodies.size());
	// (Stage 547) what is in hand: about the pointer, at the hand's scale
	const float held = hand_scale();
	const float hx = hand_x(), hy = hand_y(); // (Stage 647: where the hand holds it)
	float at_x = hx, at_y = hy;
	to_screen(at_x, at_y);
	from_panel(at_x, at_y); // (Stage 679) over an open panel, the hand's point is of its space: where it is on the screen
	for (OpticsBody b : bodies) {
		// (Stage 290) a body by where its middle is: the view's within VIEWED, the panels' (and what is in hand over them)
		// as they are
		// (Stage 320) a bar by its ends' middle: its rectangle is none
		// (Stage 369) a cloud by its foot's middle, its mouth: its box reaches far over it, and by its own middle it went
		// in and out of the view's part as it grew, drawn at the view and then not, a frame to the next
		const bool bar = b.shape == OpticsBody::Bar;
		// (Stage 679) the tubing box's stock: Supplies', laid out from the bench's origin (its path from there)
		const bool stock = b.tubing != nullptr && (static_cast<uint32_t>(b.hidden) & PANEL_BIT) != 0;
		const bool by_view = !stock && (bar ? in_view(0.5f * (b.x0 + b.x1), 0.5f * (b.y0 + b.y1)) : in_view(b.x + b.w / 2.0f, b.field_cloud ? b.y + b.h : b.y + b.h / 2.0f));
		const float scale = (b.carried ? held : by_view ? vw.scale : 1.0f) * s;
		// (Stage 679) a panel's: from its own space onto the screen where it is open (shut, it stays past the screen's edge)
		const Drawer in = b.carried || by_view ? Drawer::None : stock ? Drawer::Supplies : drawer_in(bar ? 0.5f * (b.x0 + b.x1) : b.x + b.w / 2.0f);
		const float shift = drawn_shown(in) ? drawn_shift(in) : 0.0f; // (Stage 1326: where it is drawn, sliding)
		const auto qx = [&](float x) { return s * (b.carried ? at_x + (x - hx) * held : by_view ? sx(x) : x - shift); };
		const auto qy = [&](float y) { return s * (b.carried ? at_y + (y - hy) * held : by_view ? sy(y) : y); };
		// (Stage 721) its shimmer's own box (a tipped vessel's lip) as its body is; where its gas lands, on the bench's
		// own view (what it falls onto is not in hand)
		if (b.shimmer_box[2] > 0.0f) {
			const float bx = b.shimmer_box[0], by = b.shimmer_box[1];
			b.shimmer_box = { qx(bx), qy(by), b.shimmer_box[2] * scale, b.shimmer_box[3] * scale };
		}
		if (b.shimmer_ground[0] > 0.0) {
			const float gy = static_cast<float>(b.shimmer_ground[0]);
			b.shimmer_ground[0] = s * (in_view(b.x + b.w / 2.0f, gy) ? sy(gy) : gy);
		}
		b.x = qx(b.x);
		b.y = qy(b.y);
		b.axis_off *= scale;
		b.w *= scale;
		b.h *= scale;
		b.x0 = qx(b.x0);
		b.y0 = qy(b.y0);
		b.x1 = qx(b.x1);
		b.y1 = qy(b.y1);
		b.pivot_x = qx(b.pivot_x);
		b.pivot_y = qy(b.pivot_y);
		if (b.shape != OpticsBody::Grating) {
			b.size *= scale; // (a grating's is its ruling's pitch, in nanometres)
		}
		b.dash *= scale;
		b.depth *= scale; // (Stage 83: pixels away from the eye)
		if (b.relay != nullptr) {
			// a sensor's display (Stage 48): its frame where the view puts it
			relays_at_view.push_back(*b.relay);
			relays_at_view.back().frame_x = qx(b.relay->frame_x);
			relays_at_view.back().frame_y = qy(b.relay->frame_y);
			b.relay = &relays_at_view.back();
		}
		if (b.print != nullptr) {
			// (Stage 345) a vessel's print: its strokes where the view puts them
			OpticsPrint &at = prints_at_view.emplace_back(*b.print);
			for (std::array<float, 8> &st : at.strokes) {
				st = { qx(st[0]), qy(st[1]), qx(st[2]), qy(st[3]), st[4] * scale, st[5], st[6], st[7] };
			}
			if (at.look != 0) { // (Stage 518) and as large as the view draws it
				at.look = (at.look * 0x9e3779b97f4a7c15ull ^ std::hash<float>{}(scale)) | 1u;
			}
			coat::move_block(at.coat, scale, qx(0.0f), qy(0.0f)); // (Stage 441) a coat's texture: its place on the screen
			b.print = &at;
		}
		out.push_back(b); // (Stage 46: every body, on the screen or off it: a sensor's frame may be anywhere in the room)
	}
	return out;
}

auto Ui::Impl::clip_rectangles() -> void {
	std::vector<float> kept;
	std::vector<int> bodies_kept;
	std::vector<int32_t> groups_kept;
	const float s = pass_scale; // (Stage 255)
	for (size_t k = 0; k + 3 < scene.rectangles.size(); k += 4) {
		const float l = std::max(scene.rectangles[k], std::floor(s * ROOM.x)), t = std::max(scene.rectangles[k + 1], std::floor(s * ROOM.y));
		const float r = std::min(scene.rectangles[k + 2], std::ceil(s * (ROOM.x + ROOM.w))), b = std::min(scene.rectangles[k + 3], std::ceil(s * (ROOM.y + ROOM.h)));
		if (r > l && b > t) {
			kept.insert(kept.end(), { l, t, r, b });
			bodies_kept.push_back(scene.rectangle_bodies[k / 4]);
			groups_kept.push_back(k / 4 < scene.rectangle_groups.size() ? scene.rectangle_groups[k / 4] : 0);
		}
	}
	scene.rectangles = kept;
	scene.rectangle_bodies = bodies_kept;
	scene.rectangle_groups = groups_kept; // (Stage 114)
}

auto Ui::Impl::covers() const -> std::vector<std::array<float, 4>> {
	std::vector<std::array<float, 4>> out;
	const auto hides = [&](bool open, const Rect &r) {
		constexpr float ACROSS = 8.0f, DOWN = 32.0f; // (a kept beam's tile across, the passes' group down)
		const float l = std::ceil((pass_scale * r.x + 1.0f) / ACROSS) * ACROSS, t = std::ceil((pass_scale * r.y + 1.0f) / DOWN) * DOWN;
		const float right = std::floor((pass_scale * (r.x + r.w) - 1.0f) / ACROSS) * ACROSS, b = std::floor((pass_scale * (r.y + r.h) - 1.0f) / DOWN) * DOWN;
		if (open && right > l && b > t) {
			out.push_back({ l, t, right, b });
		}
	};
	hides(drawn_shown(Drawer::Details), drawn_open(Drawer::Details)); // (Stage 679: the details open over the room; Stage 1326: as drawn)
	hides(notebook_open, NOTEBOOK);
	hides(tab_live(), tab_rect()); // (Stage 1649)
	hides(notices_open, NOTICES);
	hides(debug_shown(), DEBUG);
	hides(draft.edit != Draft::None, EDITOR);
	if (panel) { // (Stage 738: its header and its chips, the element in their ring seen)
		const ChipRing ring = chip_ring();
		hides(true, ring.head);
		for (const auto &[name, r] : ring.chips) {
			hides(true, r);
		}
	}
	hides(menu && !(catalogue.empty() && journals_listed.empty()), menu_rect());
	return out;
}

auto Ui::Impl::read_probes(const std::vector<OpticsBody> &bodies, size_t probes_from, size_t probes_to, const OpticsRoom &room) -> void {
	std::vector<int> showing, cams;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (kind_takes(view.items[static_cast<size_t>(i)].kind, "probe") && view.items[static_cast<size_t>(i)].place == "bench") { // (Stage 185: a viewer, by its lab entry's commands)
			showing.push_back(i); // (switched on: on the bench)
		}
		if (kind_takes(view.items[static_cast<size_t>(i)].kind, "frame") && view.items[static_cast<size_t>(i)].place == "bench") {
			cams.push_back(i); // a thermal camera (Stage 48), switched on
		}
	}
	const int coloured = colour_item(); // (Stage 273)
	if (showing.empty() && cams.empty() && coloured < 0) {
		colour_reader.item = -1;
		return;
	}
	const double now = screen_ms(); // (Stage 280: the scene made again by the screen's time; the rays below by the machine's)
	bool moved_any = false;
	std::vector<std::pair<float, float>> at;
	for (const int i : showing) {
		float x = 0, y = 0;
		probe_point(i, x, y);
		at.emplace_back(x, y);
		const Spectrometer &p = viewers[id(i)].probe;
		moved_any = moved_any || x != p.x() || y != p.y();
	}
	if (moved_any || now - reading_ms >= READING_EVERY_MS || reading.table.empty()) {
		// (Stage 922, §13.18 D29) the bench alone: what a panel shows over it (Storage open over the flask, its glass and
		// its card) is not what stands there, and was read and said as the flask's colour ("white, lightness 87")
		std::vector<OpticsBody> seen;
		seen.reserve(bodies.size());
		for (size_t k = 0; k < bodies.size(); ++k) {
			if ((k < probes_from || k >= probes_to) && (static_cast<uint32_t>(bodies[k].hidden) & PANEL_BIT) == 0) {
				seen.push_back(bodies[k]);
			}
		}
		OpticsRoom on_bench = room;
		for (float(&p)[4] : on_bench.panels) {
			p[0] = p[1] = p[2] = p[3] = 0.0f;
		}
		optics_compose(reading, on_bench, seen);
		reading_ms = now;
	}
	// (the time is the rays' own, from when the scene they read is made: a sweep of every nanometre first, whatever
	// the time, so a probe carried shows the whole spectrum at every frame)
	const double start = clock_ms();
	for (size_t n = 0; n < showing.size(); ++n) {
		ViewerState &st = viewers[id(showing[n])];
		st.probe.aim(reading, at[n].first, at[n].second, PROBE_RADIUS_PX);
		const double share = start + PROBE_BUDGET_MS * static_cast<double>(n + 1) / static_cast<double>(showing.size());
		int read = st.probe.read(reading, SPECTRUM_NM);
		read += st.probe.read(reading, PROBE_RAYS_MOST / static_cast<int64_t>(showing.size()) - SPECTRUM_NM, [&] { return clock_ms() < share; });
		if (read > 0 || !st.plotted) {
			plot_spectrum(st.probe.curve(), st.probe.read_count(), st.picture);
			st.plotted = true;
		}
	}
	for (const int i : cams) {
		camera_read(i); // a step of each camera's search (Stage 48)
	}
	read_colour(coloured);
}

auto Ui::Impl::colour_item() const -> int {
	const int i = drag >= 0 ? drag : selected >= 0 ? selected : hover; // (what the readout shows)
	return i >= 0 && i < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(i)].kind == "vessel" && visible(i) && !hidden(i) ? i : -1;
}

auto Ui::Impl::colour_point(int index, float &x, float &y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	double mid = 0.5;
	double depth = 0.5; // (its body's middle, empty)
	if (const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml); g != nullptr && g->height > 0.0) {
		const double held = v.liquid_ml + v.solid_ml;
		if (held > 0.0) {
			const double top = std::min(g->level(held), g->height); // (cm over its base)
			const double middle = 0.5 * (g->floor + top);
			depth = 1.0 - middle / g->height; // (the middle of what it holds)
			// (Stage 345) beside its print, not through it: the scale's lines start half a label left of its middle and
			// run right, so it is read halfway between its inside's left and where they start, through clear glass
			const Rect r = drawn(index);
			if (!g->marks.empty() && !g->print.ink.empty() && !g->print.ring && r.w > 0.0f) {
				const double outside = std::max(g->radius_outside(middle), 1e-6), starts = -outside * chem::portable::sin(std::min(0.5 * g->print.label / outside, 0.5 * M_PI)) - 0.5 * g->print.line;
				const double at = 0.5 * (-g->radius_inside(middle) + starts);
				if (at < starts) {
					mid = 0.5 + at * static_cast<double>(r.h) / g->height / static_cast<double>(r.w);
				}
			}
		}
	}
	place_on(index, mid, depth, x, y);
	return true;
}

auto Ui::Impl::read_colour(int index) -> void {
	if (index < 0) {
		colour_reader.item = -1;
		return;
	}
	float x = 0.0f, y = 0.0f;
	colour_point(index, x, y);
	if (index != colour_reader.item) {
		colour_reader = ColourReader{};
		colour_reader.item = index;
	}
	colour_reader.probe.aim(reading, x, y, PROBE_RADIUS_PX);
	if (colour_reader.probe.restarts() != colour_reader.restarts) {
		colour_reader.restarts = colour_reader.probe.restarts(); // (moved, or what it looks through changed: read again)
		// (Stage 922) its count of sweeps that named it alike kept: a liquid changing a little at every reading (a reaction
		// at 10x) is named alike sweep after sweep though its scene is made again each time, and settles; reset, it never
		// did while the flask reacted, and nothing was told of its colour
		colour_reader.settled = false;
	}
	// (Stage 312) Settled, and nothing it looks through changed since (aim restarts it where anything does): its name is
	// read, and no ray more is sent until something changes. Read on, each frame's sweep and its millisecond were a
	// tenth of composing ksp's scene, and a third once the rest was kept (TDD 312).
	if (colour_reader.settled) {
		return;
	}
	// (Stage 312) Its millisecond, and at least COLOUR_RAYS_FRAME rays, where it read every nanometre first at every
	// frame whatever the time: nothing of it is drawn at a frame (a probe's spectrum is: read_probes sweeps for it), its
	// name is the one it read last until a whole sweep reads again, and what it looks through changes the reading scene
	// up to ten times a second (READING_EVERY_MS), each a sweep it never finished settling before the next (dumas' flask
	// heating: 4.5 ms a frame).
	const double until = clock_ms() + COLOUR_BUDGET_MS;
	int read = colour_reader.probe.read(reading, COLOUR_RAYS_FRAME);
	read += colour_reader.probe.read(reading, COLOUR_RAYS_MOST - COLOUR_RAYS_FRAME, [&] { return clock_ms() < until; });
	if (read == 0 || colour_reader.probe.read_count() < SPECTRUM_NM) {
		return;
	}
	const std::array<double, SPECTRUM_NM> curve = colour_reader.probe.curve();
	chem::optics::Spectrum factor{};
	std::copy(curve.begin(), curve.end(), factor.begin());
	colour_reader.lab = to_lab(chem::optics::colour(factor));
	const ColourName named = colour_name(colour_reader.lab);
	colour_reader.same = named.name == colour_reader.named.name && named.lightness == colour_reader.named.lightness ? colour_reader.same + 1 : 0;
	colour_reader.named = named;
	const int least = *std::min_element(colour_reader.probe.counts().begin(), colour_reader.probe.counts().end());
	// (Stage 922) or named alike for COLOUR_SAME_LONG frames running, its scene made again between: a liquid that changes at
	// every reading (a reaction at 10x) has its rays begun again each time, and never gathered COLOUR_RAYS_LEAST a
	// nanometre while the copper dissolved
	colour_reader.settled = colour_reader.settled || (colour_reader.same >= 3 && least >= COLOUR_RAYS_LEAST) || colour_reader.same >= COLOUR_SAME_LONG;
	if (colour_reader.settled) {
		colour_reader.ever = true;
		colour_reader.told = colour_reader.named;
	}
}

Ui::ColourRead Ui::colour_read() const {
	const Impl &m = *impl_;
	ColourRead out;
	if (m.colour_reader.item < 0 || m.colour_reader.item >= static_cast<int>(m.view.items.size())) {
		return out;
	}
	out.item = m.view.items[static_cast<size_t>(m.colour_reader.item)].id;
	out.x = m.colour_reader.probe.x();
	out.y = m.colour_reader.probe.y();
	out.settled = m.colour_reader.settled;
	out.lab = m.colour_reader.lab;
	out.named = m.colour_reader.named;
	out.told = m.colour_reader.ever ? m.colour_reader.told : ColourName{};
	out.scene = &m.reading;
	return out;
}

auto Ui::Impl::paint_spectrum(const ItemView &v, float x, float y) -> void {
	// (Stage 288, GAME_SPEC §13.18) a small curve, drawn flat: absorbance up, 380 to 780 nm along, to the larger of 1 and its peak
	const float w = SPECTRUM_W, h = SPECTRUM_H;
	const double top = std::max(1.0, v.peak_a);
	line(x, y + h, x + w, y + h, GRID, 1);
	line(x, y, x, y + h, GRID, 1);
	const int n = static_cast<int>(v.spectrum.size());
	float last_x = x, last_y = y + h;
	for (int i = 0; i < n; i += 5) {
		const float qx = x + w * static_cast<float>(i) / static_cast<float>(n - 1);
		const float qy = y + h - h * static_cast<float>(std::clamp(v.spectrum[static_cast<size_t>(i)] / top, 0.0, 1.0));
		if (i > 0) {
			line(last_x, last_y, qx, qy, INK, 1.5f);
		}
		last_x = qx;
		last_y = qy;
	}
	text(x + w + 8, y + 12, top > 1.0 ? text_of("A %.1f", top) : std::string("A 1"), DIM, 11);
	text(x + w + 8, y + h, "380-780 nm", DIM, 11);
	details_foot = std::max(details_foot, y + h);
}

// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge, Its scan) absorbance up against radius along, the axis of rotation to
// the left: drawn flat, to the least of 0.1, 0.2, 0.5, 1 and 2 that holds it up to the foot's pile; its cursor, and a
// boundary's middle
auto Ui::Impl::paint_scan() -> void {
	ScanControls c;
	if (!scan_rects(scanning(), c)) {
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(selected)];
	rect_fill(SCAN, PANEL_FILL);
	outline(SCAN, GLASS, 1);
	text(SCAN.x + 14, c.shorter.y + 20, "scan", INK, 15);
	button(c.shorter, "-", false, 15);
	text(c.shorter.x + 40, c.shorter.y + 20, text_of("%.0f nm", v.nm), INK, 15);
	button(c.longer, "+", false, 15);
	button(c.inner, "-", false, 15);
	text(c.inner.x + 36, c.inner.y + 20, text_of("at %.1f mm", v.scan.mm), INK, 15);
	button(c.outer, "+", false, 15);
	const Rect &r = c.plot;
	// what it reads: the absorbance at its cursor, the boundary
	const bool scans = !v.scan.a.empty();
	text(SCAN.x + 14, r.y + r.h + 44,
			!scans ? std::string("no scan: a cell in place 1, and its rotor at 3000 rpm or more")
				: v.overload ? text_of("at %.1f mm: past its range of absorbance", v.scan.mm)
				: v.absorbance ? text_of("at %.1f mm: ", v.scan.mm) + text_of(v.read_exact ? "A %.5f" : "A %.3f", *v.absorbance)
							   : text_of("at %.1f mm: no liquid", v.scan.mm),
			scans && v.absorbance ? INK : DIM, 16);
	if (v.scan.front_mm) {
		text(SCAN.x + 14, r.y + r.h + 68, text_of("boundary at %.2f mm, ", *v.scan.front_mm) + text_of("spread %.2f mm", v.scan.spread_mm.value_or(0.0)), INK, 16);
	}
	const scan::Model &s = scan::model();
	const std::vector<double> &mm = scan::radii();
	line(r.x, r.y + r.h, r.x + r.w, r.y + r.h, GRID, 1);
	line(r.x, r.y, r.x, r.y + r.h, GRID, 1);
	const auto along = [&](double at) { return r.x + r.w * static_cast<float>((at - s.inner_mm) / (s.outer_mm - s.inner_mm)); };
	for (const double tick : { 58.0, 60.0, 62.0, 64.0, 66.0, 68.0, 70.0, 72.0 }) {
		line(along(tick), r.y + r.h, along(tick), r.y + r.h + 4, GRID, 1);
		text(along(tick) - 7, r.y + r.h + 16, text_of("%.0f", tick), DIM, 11);
	}
	text(r.x + r.w - 10, r.y + r.h - 4, "mm", DIM, 11);
	double most = 0.0;
	for (size_t i = 0; i < v.scan.a.size() && i < mm.size(); ++i) {
		most = mm[i] <= s.outer_mm - 1.5 ? std::max(most, v.scan.a[i]) : most;
	}
	double top = s.most;
	for (const double t : { 1.0, 0.5, 0.2, 0.1 }) {
		top = most < 0.9 * t ? t : top;
	}
	text(r.x - 40, r.y + 8, text_of("A %g", top), DIM, 11);
	text(r.x - 14, r.y + r.h, "0", DIM, 11);
	const float cursor = along(v.scan.mm);
	line(cursor, r.y, cursor, r.y + r.h, BUTTON_ON, 1.5f);
	if (v.scan.front_mm) {
		const float at = along(*v.scan.front_mm);
		line(at, r.y + r.h - 8, at, r.y + r.h, WARN, 2);
	}
	// the cell by daylight, as it is seen through its windows at each radius
	const float part = r.w / static_cast<float>(mm.size() - 1) * static_cast<float>(scan::SEEN_EVERY);
	for (size_t i = 0; i < v.scan.seen.size(); ++i) {
		if (v.scan.seen[i] != 0u) {
			const float left = std::max(r.x + (static_cast<float>(i) - 0.5f) * part, r.x), right = std::min(r.x + (static_cast<float>(i) + 0.5f) * part, r.x + r.w);
			rect_fill(Rect{ left, r.y - 20, right - left, 14 }, v.scan.seen[i]);
		}
	}
	bool drawn = false;
	float last_x = 0.0f, last_y = 0.0f;
	for (size_t i = 0; i < v.scan.a.size() && i < mm.size(); ++i) {
		if (!(v.scan.a[i] >= 0.0)) {
			drawn = false;
			continue;
		}
		const float qx = along(mm[i]), qy = r.y + r.h - r.h * static_cast<float>(std::min(v.scan.a[i] / top, 1.0));
		if (drawn) {
			line(last_x, last_y, qx, qy, INK, 1.5f);
		}
		last_x = qx;
		last_y = qy;
		drawn = true;
	}
}

auto Ui::Impl::colour_said(int index) const -> std::string {
	if (index < 0 || index != colour_reader.item) {
		return std::string();
	}
	return colour_reader.ever ? colour_words(colour_reader.told) : std::string("reading"); // (Stage 922: the last settled, while it reads again)
}

// (Stage 679, GAME_SPEC §13.1) What may be told of a vessel: the readout's lines under its controls, in their order; the
// one door the readout draws through and the element tree reads its value from (no longer the drawn text read back).
// false for an item whose readout its kind writes (an instrument's entry, a burner's, a stopper's)
// a vessel's substances, a line each: its formula, phase and mass
std::vector<std::string> Ui::Impl::held_lines(const std::vector<SubstanceView> &contents) {
	std::vector<std::string> out;
	for (const SubstanceView &s : contents) {
		if (s.wall || (s.phase == 'a' && s.g < lab::mixtures::TRACE_G)) {
			continue; // (Stage 63) a dissolved trace that reads nothing here: water's own ions, a hydrolysis's
		}
		for (std::string &line : content_rows(s)) { // (Stage 1163) its names for a reader, before its formula
			out.push_back(std::move(line));
		}
	}
	return out;
}

// (Stage 1246) the same in one line, for a solved mystery's answer: with the masses, or the formulas alone
std::string Ui::Impl::held_words(const std::vector<SubstanceView> &contents, bool grams) const {
	std::string out;
	for (const std::string &line : held_lines(contents)) {
		const std::string one = grams ? line : line.substr(0, line.find("  "));
		out += (out.empty() ? "" : ", ") + one;
	}
	return out.empty() ? std::string("nothing") : out;
}

// what a signal part is set to and how it stands, in two lines (the details', and its hover card's)
auto Ui::Impl::part_lines(const ItemView &v) const -> std::vector<Told> {
	const Part &p = v.part;
	std::vector<Told> out;
	const auto row = [&](const std::string &s, uint32_t color, float size) { out.push_back(Told{ s, color, size, false }); };
	const bool kept = view.secret && view.limits.hides(p.quantity.item, p.quantity.what); // (as its display: part_figure)
	if (v.kind == "monitor") {
		row(p.watching ? label(view, p.quantity) + " " + op_name(p.comparison.op) + " " + shown(p.quantity, p.comparison.a) +
						(two_values(p.comparison.op) ? " and " + shown(p.quantity, p.comparison.b) : "")
					   : "watches nothing yet: edit it",
				DIM, 15);
		row(p.watching && !kept ? "now " + shown(p.quantity, now(p.quantity)) : "", DIM, 15);
	} else if (v.kind == "controller") {
		// what it holds, at what, how far it has it; and what its trial found (§13.3, Stage 26)
		row(p.watching ? label(view, p.quantity) + " held at " + shown(p.quantity, p.target) + ", " + SPEEDS_NAMED[std::clamp(p.speed, 0, 2)]
					   : "holds nothing yet: sense an item, then edit it",
				DIM, 15);
		row(!p.watching || kept ? ""
				: p.tuned ? "now " + shown(p.quantity, now(p.quantity)) + text_of(", level %.0f%%; ", 100.0 * p.level) + text_of("gain %.3g, ", p.kc) + text_of("integral %.0f s", p.ti)
				: p.trying ? "now " + shown(p.quantity, now(p.quantity)) + "; trying what it controls, to tune itself"
						  : "now " + shown(p.quantity, now(p.quantity)) + "; untuned: rig it to a valve or stirring",
				DIM, 15);
	} else if (v.kind == "circuit") {
		int held = 0;
		for (const ItemView &o : view.items) {
			held += o.part.in == v.id ? 1 : 0;
		}
		row(text_of(held == 1 ? "holds %.0f part" : "holds %.0f parts", held) + (v.part.in.empty() ? "" : ", in " + v.part.in), DIM, 15);
		row(circuit_out(v.id) ? "something in it signals out of it" : "nothing in it signals out of it", DIM, 15);
	} else if (v.kind == "timer") {
		row(clock_text(seconds_of_ticks(p.left)) + " left of " + clock_text(seconds_of_ticks(p.preset)), DIM, 15);
		row(p.left == 0 ? "at zero: on until it is reset" : "", DIM, 15);
	} else if (v.kind == "notice" || v.kind == "writer") {
		const std::string level = level_name(static_cast<lab::Notice::Level>(p.notice_level));
		const std::string about = p.quantity.item.empty() ? (v.kind == "notice" ? "anything" : "itself") : p.quantity.item;
		const std::string a = level == "event" ? "an " : "a ";
		row(v.kind == "notice" ? "hears " + level + " notices and above, about " + about : "writes " + a + level + " notice about " + about + " when its input turns on", DIM, 15);
		row(v.kind == "writer" ? "\"" + (p.says.empty() ? v.id + " was signalled" : p.says) + "\"" : "", DIM, 15);
	} else {
		row(p.ringing ? "ringing: play on to answer it" : "rings when its input turns on", p.ringing ? WARN : DIM, 15);
		row("", DIM, 15);
	}
	return out;
}

bool Ui::Impl::told_of(int i, std::vector<Told> &out) const {
	out.clear();
	if (i < 0 || i >= static_cast<int>(view.items.size())) {
		return false;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	if (const UiKind *kind = ui_kind(v.kind); (kind != nullptr && kind->readout != nullptr) || v.kind == "burner" || v.kind == "stopper") {
		return false;
	}
	const auto told = [&](const std::string &s, uint32_t color = INK, float size = 17) { out.push_back(Told{ s, color, size, false }); };
	// (Stage 1170, R-LESSON-2) the player's own label, under its own; a secret vessel tells no more than an eye and a
	// thermometer find
	// (Stage 1402) what this vessel keeps, as its bench's data says, until the bench is solved
	const auto keeps = [&](const char *what) { return lab_view.secret && lab_view.limits.hides(v.id, what); };
	const bool secret = keeps("contents");
	if (is_part(i)) { // (Stage 1905) a part holds nothing and has no temperature of its own: what it is set to
		told(v.kind == "circuit" ? std::string("a circuit") : std::string(v.part.out ? "signalling" : "quiet"), v.part.out ? GOOD : INK);
		for (const Told &line : part_lines(v)) {
			if (!line.text.empty()) {
				out.push_back(line);
			}
		}
		return true;
	}
	const auto told_second = [&] {
		if (!v.second_label.empty()) {
			told("your label: \"" + v.second_label + "\"", INK, 16);
		}
	};
	if (v.kind == "vessel" && v.glassware == "thermometer") {
		// (Stage 100) a mercury thermometer: what its own thread reads on its scale
		if (!v.label.empty()) {
			told("\"" + v.label + "\"", INK, 16);
		}
		told_second();
		if (v.burst) {
			told("broken: its glass burst", WARN, 15);
		} else if (v.thermometer) {
			told(text_of("mercury thermometer: it reads %.1f C", v.reads_c), INK, 16);
			told(text_of("its thread %.1f mm up its stem", 10.0 * v.thread_cm), DIM, 15);
			if (!view.instruments) {
				told(text_of("its bulb %.2f C", v.celsius), DIM, 15);
			}
		} else {
			told("mercury thermometer", INK, 16);
		}
	} else {
		// by instruments (Stage 50): its label and its instruments' readings, not what it holds
		const bool measured = view.instruments && v.kind == "vessel";
		if (!v.label.empty()) {
			told("\"" + v.label + "\"", INK, 16);
		} else if (const std::string made = measured ? std::string() : made_label(v); !made.empty()) { // (Stage 1163)
			for (const std::string &line : wrapped("\"" + made + "\"", 48)) {
				told(line, INK, 16);
			}
		}
		told_second();
		// (Stage 214, GAME_SPEC §13.10) a quantity the open file withholds: no part of the line
		const Limits &limits = lab_view.limits;
		const auto joined = [](std::vector<std::string> parts) {
			std::string line;
			for (const std::string &p : parts) {
				line += p.empty() ? std::string() : (line.empty() ? "" : ", ") + p;
			}
			return line;
		};
		if (measured) {
			// (Stage 405, I1b off: two places more)
			told(joined({ v.read_c && !limits.withholds("celsius") ? text_of(v.read_exact ? "thermometer %.3f C" : "thermometer %.1f C", *v.read_c) : std::string(),
					v.read_ph && !limits.withholds("ph") ? text_of(v.read_exact ? "pH meter %.4f" : "pH meter %.2f", *v.read_ph) : std::string(),
					v.read_us_cm && !keeps("conductivity") && !limits.withholds("us_cm") ? shown(Quantity{ v.id, "us_cm", "g" }, *v.read_us_cm) : std::string() })); // (Stage 65: its conductivity meter's)
		} else {
			told(joined({ !limits.withholds("celsius") ? text_of("%.2f C", v.celsius) : std::string(),
					v.kind == "vessel" && !keeps("pressure") && !limits.withholds("kpa") ? text_of("%.1f kPa", v.pressure_kpa) : std::string(),
					v.ph && !keeps("ph") && !limits.withholds("ph") ? text_of("pH %.2f", *v.ph) : std::string(),
					v.us_cm && !keeps("conductivity") && !limits.withholds("us_cm") ? shown(Quantity{ v.id, "us_cm", "g" }, *v.us_cm) : std::string() })); // (Stage 1362: a secret vessel's pH as told, unmeasured, is its answer told; a meter's reading stays)
		}
		if (v.kind == "vessel") {
			told("colour: " + (colour_said(i).empty() ? std::string("reading") : colour_said(i)), DIM, 15); // (Stage 273, §13.18)
		}
		if (!v.spectrum.empty() && !secret) { // (Stage 288, §13.18) its liquid's absorbance from 380 to 780 nm, and its peak
			out.push_back(Told{ "", DIM, 15.0f, true }); // (its absorbance, drawn: SPECTRUM_H)
			told(peak_words(v.peak_nm, v.peak_a), DIM, 15);
		}
		if (v.layers.size() > 1 && measured) {
			told(text_of("layered: %.0f layers", static_cast<double>(v.layers.size())), DIM, 15);
		} else if (v.layers.size() > 1) { // its column (Stage 47)
			told(text_of("layered: %.0f layers, ", static_cast<double>(v.layers.size())) + text_of("%.1f C at the top, ", v.layers.front().celsius) + text_of("%.1f C at the bottom", v.layers.back().celsius), DIM, 15);
		}
		if (v.boiling) { // its bubbles (Stage 45)
			told(v.bubbles_surface ? text_of("boiling: bubbles of %.1f mm reach the surface", v.bubble_mm) : text_of("bubbles from the floor, gone %.1f mm up", v.bubbles_end_cm * 10.0), DIM, 15);
		} else if (v.gas_extinction > 0.0) {
			told("bubbles of gas rise through it", DIM, 15);
		}
		if (!v.burst && v.kind == "vessel" && v.cracked) {
			// (Stage 714, GAME_SPEC §6 "Glass that cracks")
			told(v.crack_cm > 0.0 ? text_of("cracked: it leaks below %.1f cm", v.crack_cm) : std::string("cracked: its floor leaks"), WARN, 15);
		} else if (!v.burst && v.kind == "vessel" && v.strain >= shock::warn_share()) {
			told(text_of("its glass strained: %.0f %% of what cracks it", 100.0 * v.strain), WARN, 15);
		}
		if (v.burst && v.kind == "vessel") {
			told("broken: its glass burst", WARN, 15);
		} else if (v.sealed) {
			// (Stage 269, W3 off: its glass unbreakable)
			told(std::isfinite(v.gives_way_kpa) ? text_of("sealed: it gives way past %.0f kPa", v.gives_way_kpa) : std::string("sealed: its glass unbreakable"), v.pressure_kpa > 0.8 * v.gives_way_kpa ? WARN : DIM, 15);
		}
		if (v.syringe) { // (Stage 79) its plunger: where it stands, held or free
			const std::string at = measured && v.read_ml ? text_of(v.read_exact ? "plunger at %.3f mL" : "plunger at %.1f mL", *v.read_ml) : text_of("plunger at %.2f mL", v.plunger_ml);
			told(at + (v.plunger_held ? text_of(", held: the hand %.0f N", std::fabs(v.plunger_force_n)) : std::string(", free")) + (v.tube >= 0 ? ", tubed" : ""), INK, 16);
		}
		// volumetric glass (Stage 52): a burette's reading from its zero line; a mark, and how the liquid stands to it
		if (v.scale_ml) {
			told(measured && v.read_ml ? text_of(v.read_exact ? "reads %.4f mL from its zero line" : "reads %.2f mL from its zero line", *v.read_ml) + (v.glass_true ? std::string(" (true)") : !v.classed ? text_of(" (+-%.2f)", v.tolerance_ml) : text_of(" (class A, +-%.2f)", v.tolerance_ml))
									  : text_of("%.3f mL from its zero line", *v.scale_ml),
					INK, 16);
		}
		if (v.mark_ml) {
			const double off = v.condensed_ml - *v.mark_ml;
			const double near = 0.002; // (as close as an eye sets a meniscus on a mark)
			std::string says = std::fabs(off) <= near ? (measured ? text_of("at its mark: %.2f mL", v.nominal_ml) + (v.glass_true ? std::string(" (true)") : !v.classed ? text_of(" (+-%.2f)", v.tolerance_ml) : text_of(" (class A, +-%.2f)", v.tolerance_ml)) : text_of("at its mark: %.4f mL", *v.mark_ml))
					: off < 0.0 ? (measured ? std::string("under its mark") : text_of("%.3f mL under its mark", -off))
								: (measured ? std::string("over its mark") : text_of("%.3f mL over its mark", off));
			if (!(v.condensed_ml > 0.0)) {
				says = "empty";
			}
			told(says, INK, 16);
		}
		if (secret && !keeps("mass")) { // (Stage 1402) what it holds kept, its weight told (Stage 1424: by instrument too, R-LESSON-2)
			double g = 0.0;
			for (const SubstanceView &sv : v.contents) {
				g += sv.wall || sv.phase == 'g' ? 0.0 : sv.g;
			}
			told(text_of("%.2f g in it", g), INK, 16);
		}
		if (measured) {
			// what its marks read of its liquid; what it holds is for the student to find out
			if (v.read_ml && v.graduation_ml > 0.0 && !v.scale_ml) {
				// (Stage 288: its places by the format, text_of's arguments being doubles; "%.*f" read its int from
				// what a register held, on x86-64 a precision in the millions: a frame of minutes)
				told(text_of(v.read_exact ? (v.graduation_ml >= 1.0 ? "reads %.3f mL" : "reads %.4f mL") : v.graduation_ml >= 1.0 ? "reads %.1f mL" : "reads %.2f mL", *v.read_ml) +
								text_of(" (divisions of %g mL)", v.graduation_ml),
						DIM, 15);
			} else if (v.read_ml && !v.scale_ml && !v.mark_ml) {
				told(!(v.liquid_ml > 0.0) ? "no liquid"
						: v.read_exact && *v.read_ml > 0.0 ? text_of("liquid to %.2f mL by its marks", *v.read_ml) + text_of(" (every %.0f mL)", v.marks_ml)
						: *v.read_ml > 0.0 ? text_of("liquid to about %.0f mL by its marks", *v.read_ml) + text_of(" (every %.0f mL)", v.marks_ml)
										   : text_of("liquid under its first mark (%.0f mL)", v.marks_ml),
						DIM, 15);
			}
			if (v.solid_ml > 0.0) {
				told("a solid in it", DIM, 15);
			}
		} else {
		if (!keeps("volume")) { // (Stage 1402: a bench may keep how much room a vessel's contents take)
			told(v.kind == "vessel" ? text_of("%.1f mL gas, %.2f mL solids and liquids", v.gas_ml, v.condensed_ml)
								   : text_of("%.1f mL of %.0f mL", v.gas_ml + v.condensed_ml, v.capacity_ml));
		}
		for (const std::string &line : secret ? std::vector<std::string>() : held_lines(v.contents)) { // (Stage 1170: not told)
			told(line, DIM, 15);
		}
		}
	}
	return true;
}

auto Ui::Impl::paint_readout() -> void {
	told_shown = -1;
	if (report_active()) {
		paint_report(); // (Stage 54) in place of the readout, once a tutorial with a report is complete
		return;
	}
	if (predict_shown()) {
		paint_predict(); // (Stage 55) in place of the readout, until the predictions are made
		return;
	}
	if (rec.ending) {
		paint_recorder_panel(); // (Stage 234) a recorded step's checks, ticked
		return;
	}
	if (author.on && author.tutoring) {
		paint_tutor(); // (Stage 237) the tutorial's texts, in the inspector's place
		return;
	}
	if (author.on && testing.shown) {
		paint_test(); // (Stage 237) the author's test: its progress, then its verdict
		return;
	}
	if (inspected() >= 0 || bench_inspected()) {
		outline(READOUT, GRID, 1);
		paint_inspector(); // (Stage 227) the author's inspector, in place of what play shows of the item (230: or of the bench)
		return;
	}
	float y = tutorial ? TUTOR.y + TUTOR.h + 30 : READOUT.y + 30;
	details_foot = 0.0f;
	const auto row = [&](const std::string &s, uint32_t color = INK, float size = 17) {
		y = std::max(y, details_foot + ROW_GAP + 0.8f * size); // (Stage 1274) y is its baseline: its letters stand under what is drawn over it
		text(READOUT.x + 16, y, s, color, size);
		y += size + 8;
	};
	outline(READOUT, GRID, 1);
	row(view.conserved ? "every element, mass and energy: unchanged" : "THE TOTALS MOVED", view.conserved ? rgba(120, 200, 140) : rgba(240, 90, 90));
	row(text_of("world: %.3f g, %.3f kJ", view.mass_g, view.energy_j / 1000.0), DIM, 15);
	y += 10;
	const int pointed = drag >= 0 ? drag : selected >= 0 ? selected : hover;
	const bool there = pointed < static_cast<int>(view.items.size());
	CHEM_ASSERT(there, "the details read a thing the screen has"); // (Stage 1438)
	const int showing = there ? pointed : -1; // (a release build reports and goes on: nothing is read)
	const KindReadout::Row row_of = row; // (Stage 183) what a kind's entry writes its readout with
	// (Stage 246, GAME_SPEC §13.1 Supplies) what a cabinet's entry chosen with the right button is, and how it is used
	const auto described = [&](std::string_view says) {
		if (says.empty()) {
			return;
		}
		y += 10;
		row("what it is", INK, 17);
		for (const std::string &line : wrapped(std::string(says), 54)) {
			row(line, DIM, 15);
		}
	};
	if (about_of.rfind("drawer:", 0) == 0 || about_of == "tubing:new") {
		const std::string kind = about_of == "tubing:new" ? std::string("tubing") : about_of.substr(7);
		if (kind == "tubing") {
			row(text_of("glass tubing: bore %g mm", 10.0 * glass::glass_tubing().bore), INK, 20);
			row("in the cabinet's parts and glass", DIM, 15);
		} else {
			int k = 0;
			while (k < DRAWN_KINDS && kind != DRAWN[k]) {
				++k;
			}
			row(kind + ": a signal part", INK, 20);
			row(k < DRAWN_KINDS ? std::string(DRAWN_SAYS[k][0]) + " " + DRAWN_SAYS[k][1] : std::string(), DIM, 15);
		}
		described(about::of_key("kind:" + kind));
	} else if (showing >= 0 && is_part(showing)) {
		const ItemView &v = view.items[static_cast<size_t>(showing)];
		const Part &p = v.part;
		row(v.kind == "circuit" ? v.id + ": a circuit" : v.id + (p.out ? ": signalling" : ": quiet"), p.out ? GOOD : INK, 20);
		for (const Told &line : part_lines(v)) { // (its hover card's too)
			row(line.text, line.color, line.size);
		}
		const auto buttons = showing == selected ? part_buttons() : std::vector<std::pair<std::string, Rect>>{};
		for (const auto &[name, r] : buttons) {
			if (name == "part:edit" || name == "part:reset") {
				button(r, name == "part:edit" ? "edit" : "reset");
			}
		}
		y += 46;
		std::vector<std::string> inputs;
		for (const Wire &w : view.wires) {
			if (w.to == v.id) {
				inputs.push_back(w.from);
			}
		}
		std::string named = "inputs: ";
		for (size_t i = 0; i < inputs.size(); ++i) {
			named += (i > 0 ? ", " : "") + inputs[i];
		}
		if (v.kind != "circuit") {
			const bool takes = !sends(v.part.kind); // an alarm, a writer: its input turning on is what it acts on
			row(inputs.empty() ? (takes ? "no inputs: wire one in, or it never acts" : "no inputs: it signals freely")
							   : named + (takes ? " (any turning on sets it off)" : " (any on lets it signal)"),
					DIM, 15);
		}
		for (const Wire &w : view.wires) {
			if (w.from == v.id) {
				row("wired into " + w.to, INK, 15);
				y += 5;
			}
		}
		for (const Rig &r : view.rigs) {
			if (r.from == v.id) {
				const auto say = [&](const std::optional<double> &x) {
					return !x ? std::string("leave") : r.control == "valve" ? text_of("%.0f%%", 100.0 * *x) : r.control == "stir" ? (*x > 0.5 ? "stir" : "stop") : std::string("reset");
				};
				row(r.follow ? "rigged to " + r.item + "'s " + r.control + (r.control == "valve" ? ": it follows the level" : ": by PWM, on for the level's share")
							 : "rigged to " + r.item + "'s " + r.control + ": " + (r.change ? "on a change " + say(r.any) : "on " + say(r.on) + ", off " + say(r.off)),
						INK, 15);
				y += 5;
			}
		}
		for (const auto &[name, r] : buttons) {
			if (name.rfind("part:unwire:", 0) == 0 || name.rfind("part:unrig:", 0) == 0) {
				button(r, " x");
			}
		}
	} else if (showing >= 0) {
		const ItemView &v = view.items[static_cast<size_t>(showing)];
		row(v.id + " (" + v.kind + (v.condenser ? ", condenser" : "") + ", " + v.place + ")", INK, 20);
		if (Rect r; (relabel_of != v.id || relabel_at.empty()) && relabel_rect(showing, r)) { // (Stage 1170) the player's own label: its button, or its field
			if (relabel_of == v.id) {
				rect_fill(r, rgba(30, 30, 30));
				outline(r, GUIDE, 2);
				text(r.x + 8, r.y + 20, "your label: " + relabel_text + "_", INK, 16);
			} else {
				button(r, "label", false, 14);
			}
		}
		// its controls, while it is selected (GAME_SPEC §13.1: not on the bench)
		Rect control;
		if (valve_rect(showing, control)) {
			const bool tuned = slider_kind(v.kind) != nullptr; // (Stage 185: its entry's slider)
			const double open = v.kind == "burner" ? v.valve : tuned ? nm_share(v.nm) : v.cap;
			text(READOUT.x + 16, control.y + 15, v.kind == "burner" ? (v.spirit ? "wick" : v.lamp.empty() ? "valve" : "power") : tuned ? "nm" : has_outlet(v) || v.kind == "water_tap" ? "tap" : "cap", INK, 16); // (Stage 85: a lamp's power; Stage 587: a spirit burner's wick)
			rect_fill(control, BUTTON);
			const float knob = control.x + control.w * static_cast<float>(open);
			rect_fill(Rect{ control.x, control.y, knob - control.x, control.h }, BUTTON_ON);
			rect_fill(Rect{ knob - 4, control.y - 4, 8, control.h + 8 }, INK);
			text(control.x + control.w + 12, control.y + 15, tuned ? text_of("%.0f nm", v.nm) : v.spirit ? text_of("%.1f mm", v.wick_mm) : text_of("%.0f%%", 100.0 * open), DIM, 15);
			y += 42;
			if (Rect air; collar_rect(showing, air)) { // (Stage 523) its air collar, with its gas until it is turned
				text(READOUT.x + 16, air.y + 15, "air", INK, 16);
				rect_fill(air, BUTTON);
				const float at = air.x + air.w * static_cast<float>(v.air);
				rect_fill(Rect{ air.x, air.y, at - air.x, air.h }, v.collared ? BUTTON_ON : GRID);
				rect_fill(Rect{ at - 4, air.y - 4, 8, air.h + 8 }, v.collared ? INK : DIM);
				text(air.x + air.w + 12, air.y + 15, text_of("%.0f%%", 100.0 * v.air), DIM, 15);
				Rect follow;
				collar_follow_rect(showing, follow);
				button(follow, "with gas", !v.collared, 14);
				y += 36;
			}
			for (const auto &[name, b] : spectro_buttons(showing)) {
				const bool on = v.holder_c.has_value();
				button(b, name == "blank" ? "blank" : name == "-" ? "-1" : name == "+" ? "+1" : name == "holder" ? (on ? text_of("holder %.0f C", *v.holder_c) : std::string("holder off")) : name == "h-" ? "-5" : "+5",
					name == "holder" && on, 15);
			}
			y += spectro_buttons(showing).empty() ? 0 : 52;
		} else if (stir_rect(showing, control)) {
			button(control, v.stirred ? "stirring" : "stir", v.stirred, 15);
			Rect screw;
			if (screw_rect(showing, screw)) {
				button(screw, v.screwed ? "cap on" : "cap off", v.screwed, 15);
			}
			if (Rect divider; divider_rect(showing, divider)) { // (Stage 112)
				button(divider, v.divider_mm > 0.0 ? "lift divider" : "divider", v.divider_mm > 0.0, 15);
			}
			y += 42;
		} else if (screw_rect(showing, control)) {
			button(control, v.chamber ? (v.screwed ? "stopcock shut" : "stopcock open") : v.screwed ? "cap on" : "cap off", v.screwed, 15);
			if (Rect pump; pump_rect(showing, pump)) { // (Stage 101) a bell jar's pump
				button(pump, v.pumping ? "pumping" : "pump", v.pumping, 15);
			}
			y += 42;
		}
		if (Rect lock; lock_rect(showing, lock)) { // (Stage 79) in the row of its stirring and its cap
			button(lock, v.plunger_locked ? "plunger locked" : "lock plunger", v.plunger_locked, 15);
			Rect other;
			if (!stir_rect(showing, other) && !screw_rect(showing, other)) {
				y += 42;
			}
			if (Rect hold, free; hold_rects(showing, hold, free)) { // (Stage 278) its plunger held at a typed volume
				button(hold, supply_text.empty() ? std::string("type mL, then hold") : "hold at " + supply_text + " mL", false, 15);
				if (v.plunger_held) {
					button(free, "let go", false, 15);
				}
				y += 42;
			}
		}
		for (const ControlSetting &c : view.controls) {
			if (c.item == v.id) {
				row((c.control == "collar" ? std::string("air") : c.control) + (c.control == "valve" || c.control == "collar" ? text_of(" %.0f%%", 100.0 * c.value) : c.control == "cap" ? text_of(" %.0f%% open", 100.0 * c.value) : c.value > 0.5 ? " on" : " off") +
								", set by " + c.by +
								text_of(" at %.1f s", static_cast<double>(c.ticks) / TICKS_PER_SECOND),
						DIM, 14);
			}
		}
		readings_y = y; // (Stage 686) its controls are over this, what it reads under it
		told_shown = showing;
		if (const UiKind *kind = ui_kind(v.kind); kind != nullptr && kind->readout != nullptr) {
			kind->readout(*this, KindReadout{ row_of, y, v, showing }); // (Stage 183) its entry's; (Stage 185) an instrument's
		} else if (v.kind == "burner" && v.spirit) {
			// (Stage 124) a spirit burner: a match, its cap; its flame, what its bottle holds
			Rect light, snuff;
			if (spirit_rects(showing, light, snuff)) {
				button(light, "light", v.striking, 15);
				button(snuff, "cap", v.capped, 15);
				y += 42;
			}
			double fuel = 0.0;
			for (const SubstanceView &s : v.contents) {
				fuel += s.species == v.fuel ? s.g : 0.0; // (Stage 587: its own fuel)
			}
			if (v.lit && v.unburnt) { // (Stage 1152) lit, the lab not yet stepped: no temperature of a flame to say
				row("lit, not yet burning: it burns as the clock runs");
			} else {
				row(v.lit ? text_of("lit: its flame %.0f C", v.celsius) : v.capped ? std::string("capped") : std::string("out: strike a match to light it"));
			}
			row(v.fuel + text_of(" %.1f g in its bottle", fuel), DIM, 15);
		} else if (v.kind == "burner") {
			if (Rect light, snuff; spirit_rects(showing, light, snuff)) { // (Stage 531) a Bunsen's: a match, its flame blown out
				button(light, "light", false, 15);
				button(snuff, "blow out", v.blown_out, 15);
				y += 40;
			}
			if (Rect held; safety_button_rect(showing, held)) { // (Stage 608) its flame-failure valve's button
				button(held, v.button_held ? "button held" : "hold its button", v.button_held, 15);
				y += 40;
				if (v.button_held && v.blown_out) {
					row("held, unlit: its gas goes unburnt into the room", WARN, 15); // (Stage 613)
				}
				row(v.safety_holds ? text_of("its thermocouple %.0f C holds its gas's valve open", v.tip_c) : v.button_held ? text_of("its button holds its valve open; its thermocouple %.0f C", v.tip_c) : text_of("its gas's valve shut: hold its button to light it; its thermocouple %.0f C", v.tip_c),
					v.gas_shut ? WARN : DIM, 15);
			}
			if (v.struck_back) {
				row("struck back: it burns inside its barrel; shut its gas", WARN, 15);
			} else if (v.blown_out) {
				row("out, its gas on: light it, or shut its gas", WARN, 15);
			}
			if (v.flame_shows() && v.unburnt) { // (Stage 1152) lit, the lab not yet stepped: no temperature of a flame to say
				row("lit, not yet burning: it burns as the clock runs");
				row(v.collared ? text_of("valve %.0f%%, ", 100.0 * v.valve) + text_of("air %.0f%%", 100.0 * v.air) : text_of("valve %.0f%%", 100.0 * v.valve));
			} else {
				row(v.collared ? text_of("flame %.0f C, valve %.0f%%, ", v.celsius, 100.0 * v.valve) + text_of("air %.0f%%", 100.0 * v.air) : text_of("flame %.0f C, valve %.0f%%", v.celsius, 100.0 * v.valve));
			}
			if (v.make == "meker") { // (Stage 595)
				row(text_of("its grid of %.0f holes, a small cone over each", static_cast<double>(flame_field::grid_of("meker") != nullptr ? flame_field::grid_of("meker")->holes : 0)), DIM, 15);
			}
			if (v.make == "cartridge") { // (Stage 565) its can
				row(text_of("its can %.1f C, %.0f kPa", v.can_c, v.can_kpa), DIM, 15);
				row(v.fuel_left_g > 0.05 ? text_of("butane %.1f g left", v.fuel_left_g) : std::string("empty: its butane is gone"), v.fuel_left_g > 0.05 ? DIM : WARN, 15);
			}
		} else if (v.kind == "stopper") {
			row(v.on >= 0 ? "in the neck of " + view.items[static_cast<size_t>(v.on)].id + ": pull it out by picking it up" : "put it on a narrow neck to seal it", DIM, 15);
			row(text_of("holds %.0f N", v.hold_n), DIM, 15);
		} else {
			// (Stage 679) what is told of it, through the one door (`told_of`)
			std::vector<Told> lines;
			told_of(showing, lines);
			for (const Told &t : lines) {
				if (t.spectrum) {
					paint_spectrum(v, READOUT.x + 16, y);
					y += SPECTRUM_H + 8;
				} else {
					row(t.text, t.color, t.size);
				}
			}
		}
	} else if (const std::string on = !tubing_chosen.empty() ? tubing_chosen : tubing_at(px, py); !on.empty()) {
		// (Stage 100) a laid tubing, chosen or pointed at: its bore, what lies in it, and how its liquid stands
		for (const TubingView &t : view.tubings) {
			if (t.id != on) {
				continue;
			}
			row(t.id + text_of(": glass tubing, bore %g mm", t.bore_mm), INK, 20);
			row(text_of("%.1f cm long; ", t.length_cm) + (t.column_cm > 0.0 ? text_of("%.1f mm of liquid in it", 10.0 * t.column_cm) : std::string("no liquid in it")), DIM, 15);
			if (t.dips) {
				row(t.rise_cm >= 0.0 ? text_of("its liquid stands %.1f mm over the liquid around it", 10.0 * t.rise_cm) : text_of("its liquid stands %.1f mm under the liquid around it", -10.0 * t.rise_cm), DIM, 15);
			}
		}
	} else {
		row("point at something to read it", DIM);
		row("the right button on a supply: what it is", DIM, 15); // (Stage 246)
	}
	if (showing >= supply_base && showing < static_cast<int>(view.items.size()) && about_of == "item:" + id(showing)) {
		if (!(lab_view.secret && lab_view.limits.hides(view.items[static_cast<size_t>(showing)].id, "contents"))) { // (Stage 1170) neither what it is nor where its numbers come from
			described(about::of(view.items[static_cast<size_t>(showing)])); // (Stage 246) under what it holds
			// (Stage 510, GAME_SPEC §4.1 Where a value comes from) and where the numbers of what it holds come from: each
			// substance's own, the first three
			if (!sources_read && !trust_data.sources.empty()) {
				std::string why;
				sources_read = chemdata::read_sources(trust_data.sources, chemdata::OFFICIAL, why);
			}
			int told = 0;
			for (const SubstanceView &s : view.items[static_cast<size_t>(showing)].contents) {
				if (!sources_read || s.wall || s.phase == 'g' || (s.phase == 'a' && s.g < lab::mixtures::TRACE_G) || told >= 3) {
					continue;
				}
				const std::vector<std::string> lines = provenance::lines_of(*sources_read, s.species);
				if (lines.empty()) {
					continue;
				}
				if (told++ == 0) {
					y += 10;
					row("where its numbers come from", INK, 17);
				}
				row(s.formula + (s.phase == 'a' ? " (aq)" : ""), DIM, 15);
				for (const std::string &line : lines) {
					for (const std::string &part : wrapped(line, 52)) {
						row("  " + part, DIM, 15);
					}
				}
			}
		}
	}
	y += 10;
	for (const std::string &e : view.events) {
		row(e, WARN, 15);
	}
	for (const auto &[what, r] : record_buttons()) {
		button(r, record_name(what), false, 14); // (Stage 54) a reading into the notebook
	}
	if (!message.empty()) {
		// wrapped at about 52 characters
		float below = 0.0f;
		for (size_t at = 0; at < message.size(); below += 24.0f) {
			const std::string line = typeset::start_of(std::string_view(message).substr(at), 52); // (Stage 1882: at a character, TX2)
			text(READOUT.x + 16, READOUT.y + READOUT.h - 120 + below, line, WARN, 16);
			at += std::max<size_t>(line.size(), 1);
		}
	}
}

auto Ui::Impl::paint_editor() -> void {
	rect_fill(EDITOR, PANEL_FILL);
	outline(EDITOR, GLASS, 1);
	button(edit_cancel(), "cancel");
	const auto field = [&](const Rect &r, const std::string &value, bool focused) {
		rect_fill(r, focused ? rgba(30, 30, 30) : rgba(24, 24, 24));
		outline(r, focused ? GUIDE : GRID, focused ? 2.0f : 1.0f);
		text(r.x + 8, r.y + r.h / 2 + 6, value + (focused && !fresh ? "_" : ""), INK, 17);
	};
	const auto nudge_label = [](double step) {
		std::string amount = text_of(step >= 1.0 ? "%.0f" : "%g", step);
		return amount.rfind("0.", 0) == 0 ? amount.substr(1) : amount; // ".01"
	};
	if (draft.edit == Draft::Choose) {
		text(EDITOR.x + 20, EDITOR.y + 40, "from " + draft.part + " to the timer " + draft.item + ":", INK, 22);
		button(choose_rect(0), "its input (a wire)");
		button(choose_rect(1), "its reset (a rig)");
		text(EDITOR.x + 20, EDITOR.y + 150, "A wire lets the timer signal only while this part does.", DIM, 15);
		text(EDITOR.x + 20, EDITOR.y + 174, "A rig resets it when this part's signal changes as you say.", DIM, 15);
		return;
	}
	button(edit_done(), draft.edit == Draft::Rig ? "rig" : "set");
	text(edit_done().x + 160, edit_done().y + 24, "click a value to type it; enter sets, escape cancels", DIM, 14);
	if (sensing_edit()) {
		// guided (§13.3, Stage 26): each step a short list of what the item has now, the next once it is chosen
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + (draft.edit == Draft::Controller ? " holds " : " watches ") + draft.quantity.item, INK, 22);
		if (quantity_chosen()) {
			text(EDITOR.x + 340, EDITOR.y + 40, "now " + shown(draft.quantity, now(draft.quantity)), DIM, 15);
		}
		const std::vector<QuantityKind> kinds = kinds_now();
		for (int k = 0; k < static_cast<int>(kinds.size()); ++k) {
			const QuantityKind kind = kinds[static_cast<size_t>(k)];
			button(kind_rect(k), kind == QuantityKind::Material ? "a material" : kind == QuantityKind::Vessel ? "the " + sensed().kind : "other", draft.kind == static_cast<int>(kind), 15);
		}
		if (draft.kind < 0) {
			text(EDITOR.x + 20, EDITOR.y + 114, "what kind of quantity should it watch?", DIM, 15);
			return;
		}
		const std::vector<std::string> choices = choices_now();
		for (int i = 0; i < static_cast<int>(choices.size()); ++i) {
			const std::string &c = choices[static_cast<size_t>(i)];
			button(choice_at(i), what_name(c), draft.quantity.what == c, 13);
		}
		const std::vector<std::string> measures = measures_now();
		for (int k = 0; k < static_cast<int>(measures.size()); ++k) {
			button(measure_at(k), measure_name(measures[static_cast<size_t>(k)]), draft.quantity.measure == measures[static_cast<size_t>(k)], 14);
		}
		if (!quantity_chosen()) {
			text(EDITOR.x + 20, lower_y() + 20, material() && !draft.quantity.what.empty() ? "measured how?" : material() ? "which material?" : "which quantity?", DIM, 15);
			return;
		}
		if (draft.edit == Draft::Controller) {
			// its speed and its target: the game tunes it, by trying what it controls (§13.3, Stage 26)
			text(EDITOR.x + 20, pace_rect(0).y + 20, "speed", DIM, 15);
			for (int k = 0; k < 3; ++k) {
				button(pace_rect(k), SPEEDS_NAMED[k], draft.speed == k);
			}
			text(edit_field(0).x + 146, edit_field(0).y + 21, "the target", DIM, 14);
		}
		for (int k = 0; draft.edit == Draft::Monitor && k < 7; ++k) {
			button(edit_compare(k), op_name(OPS[k]), draft.op == OPS[k]);
		}
		const int fields = value_fields();
		for (int f = 0; f < fields; ++f) {
			field(edit_field(f), draft.text[static_cast<size_t>(f)], focus == f);
		}
		if (fields == 2) {
			text(edit_field(0).x + 146, edit_field(0).y + 21, "and", DIM, 15);
		}
		double scale[3];
		scales(draft.quantity, scale);
		for (int k : { -3, -2, -1, 1, 2, 3 }) {
			button(edit_nudge(k), (k < 0 ? "-" : "+") + nudge_label(scale[3 - (k < 0 ? -k : k)]));
		}
	} else if (draft.edit == Draft::Goal) {
		text(EDITOR.x + 20, EDITOR.y + 40, text_of("a goal for slot %.0f", draft.slot), INK, 22);
		if (draft.existing) {
			button(goal_remove(), "take it off", false, 15);
		}
		field(goal_name_field(), draft.says.empty() && focus != 6 ? std::string("(its name: click to type)") : draft.says, focus == 6);
		for (int r = 0; r < static_cast<int>(draft.terms.size()); ++r) {
			const GoalTerm &t = draft.terms[static_cast<size_t>(r)];
			button(term_what(r), what_name(t.quantity.what) + "  v", false, 15);
			if (goal_species(r)) {
				button(term_measure(r), t.quantity.measure, false, 15);
			}
			button(term_compare(r), op_name(t.comparison.op), false, 15);
			field(term_value(r), draft.values[static_cast<size_t>(r)], focus == 10 + r);
			if (draft.terms.size() > 1) {
				button(term_remove(r), "x", false, 15);
			}
		}
		if (draft.terms.size() < 3) {
			button(term_add(), "+ term", false, 15);
		}
		text(EDITOR.x + 20, EDITOR.y + 232, "Met while what is handed in to the slot meets every term.", DIM, 14);
		if (pick_row >= 0) {
			const std::vector<std::string> all = goal_quantities(lab_table());
			for (int i = 0; i < static_cast<int>(all.size()); ++i) {
				const Rect e = goal_pick(i);
				rect_fill(e, rgba(20, 20, 20));
				outline(e, GRID, 1);
				text(e.x + 8, e.y + 17, what_name(all[static_cast<size_t>(i)]), INK, 14);
			}
		}
	} else if (draft.edit == Draft::Writer) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " writes a notice about", INK, 22);
		const std::vector<std::string> items = about_list();
		button(edit_item(0), "itself", draft.quantity.item.empty(), 14);
		for (int k = 0; k < static_cast<int>(items.size()); ++k) {
			button(edit_item(k + 1), items[static_cast<size_t>(k)], items[static_cast<size_t>(k)] == draft.quantity.item, 14);
		}
		for (int k = 0; k < 4; ++k) {
			button(level_rect(k), level_name(static_cast<lab::Notice::Level>(k)), draft.level == k);
		}
		field(says_field(), draft.says.empty() && focus != 6 ? std::string("(its words: click to type)") : draft.says, focus == 6);
		static const char *const WRITES[] = { "when it turns on", "when it turns off", "on either change" };
		for (int k = 0; k < 3; ++k) {
			button(writes_rect(k), WRITES[k], draft.writes == k, 14);
		}
		text(EDITOR.x + 20, EDITOR.y + 270, "When its input changes so, it writes these words at that level; notice parts hear it.", DIM, 14);
	} else if (draft.edit == Draft::Notice) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " hears notices about", INK, 22);
		const std::vector<std::string> items = about_list();
		button(edit_item(0), "any", draft.quantity.item.empty(), 14);
		for (int k = 0; k < static_cast<int>(items.size()); ++k) {
			button(edit_item(k + 1), items[static_cast<size_t>(k)], items[static_cast<size_t>(k)] == draft.quantity.item, 14);
		}
		for (int k = 0; k < 4; ++k) {
			button(level_rect(k), std::string(level_name(static_cast<lab::Notice::Level>(k))) + (k < 3 ? " up" : ""), draft.level == k);
		}
		field(says_field(), draft.says.empty() && focus != 6 ? std::string("(containing: click to type, or any words)") : draft.says, focus == 6);
		text(EDITOR.x + 20, EDITOR.y + 235, "signals for", INK, 16);
		field(hold_field(), draft.preset, focus == 2);
		text(EDITOR.x + 260, EDITOR.y + 235, "seconds", INK, 16);
		text(EDITOR.x + 20, EDITOR.y + 270, "It signals when a notice at that level or above is written, with those words in it.", DIM, 15);
		text(EDITOR.x + 20, EDITOR.y + 292, "Wire it to an alarm to stop the clock on, say, every warning.", DIM, 15);
	} else if (draft.edit == Draft::Timer) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " counts down from", INK, 22);
		field(preset_field(), draft.preset, focus == 2);
		const char *labels[] = { "-1m", "-10s", "-1s", "+1s", "+10s", "+1m" };
		int i = 0;
		for (int k : { -3, -2, -1, 1, 2, 3 }) {
			button(preset_nudge(k), labels[i++]);
		}
		text(EDITOR.x + 20, EDITOR.y + 170, "At 00:00:00.000 it signals, until it is reset: by hand, or by a rig.", DIM, 15);
	} else if (draft.edit == Draft::Rig) {
		text(EDITOR.x + 20, EDITOR.y + 40, draft.part + " rigged to the " + draft.control + " of " + draft.item, INK, 22);
		button(form_button(0), "when on / when off", !draft.change);
		button(form_button(1), "on any change", draft.change);
		static const char *const SAYS[] = { "when on", "when off", "on a change" };
		const auto options = choices();
		for (const int side : sides()) {
			text(EDITOR.x + 20, side_y(side) + 21, SAYS[side], INK, 16);
			const std::optional<double> &now_set = draft.setting[static_cast<size_t>(side)];
			for (int k = 0; k < static_cast<int>(options.size()); ++k) {
				button(choice_rect(side, k), options[static_cast<size_t>(k)].first, options[static_cast<size_t>(k)].second == now_set);
			}
			if (draft.control == "valve") {
				field(percent_field(side), draft.percent[static_cast<size_t>(side)] + " %", focus == 3 + side);
				const char *labels[] = { "-10", "-1", "+1", "+10" };
				int i = 0;
				for (int k : { -2, -1, 1, 2 }) {
					button(percent_nudge(side, k), labels[i++]);
				}
			}
		}
		text(EDITOR.x + 20, EDITOR.y + 236, "The control keeps what the last event set: a rig's, or your own hand's.", DIM, 14);
	}
}

auto Ui::Impl::paint_panel() -> void {
	// (Stage 738, GAME_SPEC §13.3; the user's look, inbox request 354) the pair's chips held in space in a ring about the
	// placed element: its header (what goes into what, the amount typed, the slider) over it, a chip for each thing the
	// pair can do (lab::actions) about it, a thin line from each to it
	const int a_at = pair_from(), b_at = pair_to();
	const ItemView &source = view.items[static_cast<size_t>(a_at)];
	const ChipRing ring = chip_ring();
	const Rect p = ring.head;
	for (const auto &[name, r] : ring.chips) {
		line(r.cx(), r.cy(), ring.target.cx(), ring.target.cy(), rgba(60, 62, 66, 90), 1.5f);
	}
	const bool head = !faint_bars(); // (Stage 1745: the faint pair of bars stands where the grey card did)
	if (head) {
		rect_fill(p, PANEL_FILL);
		outline(p, GLASS, 1);
		text(p.x + 10, p.y + 26, source.id + (source.kind == "burner" ? " and " : " into ") + id(b_at), INK, 17);
	}
	// the amount typed (Stage 50): what a pour or a tip aims at; by instruments, a hand's
	const Rect field = amount_field();
	const std::optional<double> asked = typed();
	if (head && source.liquid_ml > 0.0 && source.kind != "burner" && !has_chip("drop")) { // (Stage 783: a burner's fuel is not poured; Stage 1664: nor a dropper's, which lets drops go)
		const Rect s = pour_slider();
		const double shown = asked ? std::min(*asked, source.liquid_ml) / source.liquid_ml : pour_fraction;
		rect_fill(s, BUTTON);
		rect_fill(Rect{ s.x, s.y, s.w * static_cast<float>(shown), s.h }, rgba(90, 140, 220));
		if (view.instruments) {
			// (by instruments the vessel's liquid is what its marks say)
			const double whole = source.read_ml.value_or(0.0);
			text(s.x, s.y - 6, asked ? text_of("about %.1f mL, by hand", *asked) : whole > 0.0 ? text_of("about %.0f mL", whole * pour_fraction) + text_of(" of about %.0f mL", whole) : text_of("%.0f%% of its liquid", 100.0 * pour_fraction), DIM, 14);
		} else {
			text(s.x, s.y - 6, asked ? text_of("%.1f mL", *asked) + text_of(" of %.1f mL", source.liquid_ml) : text_of("%.1f mL of %.1f mL", source.liquid_ml * pour_fraction, source.liquid_ml), DIM, 14);
		}
	}
	if (panel && source.kind != "burner" && !has_chip("drop")) { // (hovered: an amount is typed once they are pinned; Stage 783: a burner has none, Stage 1664: nor a dropper)
		rect_fill(field, rgba(24, 24, 24));
		outline(field, amount.empty() ? GRID : GUIDE, amount.empty() ? 1.0f : 2.0f);
		text(field.x + 8, field.y + 21, amount.empty() ? (amount_in_ml() ? "type mL" : "type g") : amount + (amount_in_ml() ? " mL" : " g") + "_", amount.empty() ? DIM : INK, 15);
	}
	const std::vector<PairAction> acts = lab::actions(source, view.items[static_cast<size_t>(b_at)], view.instruments || lab_view.secret);
	for (const auto &[name, r] : ring.chips) {
		button(r, chip_words(name));
		for (const PairAction &a : acts) {
			if (a.name == name && !a.warn.empty()) {
				outline(r, GUIDE, 2.0f); // (warned, never refused: its why where the pointer is, below)
			}
		}
	}
}

} // namespace lab
