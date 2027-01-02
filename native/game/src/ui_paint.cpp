// painting: parts, circuits, signals, slots, items, the room's overlays, the tutorial, the guide (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_kinds.hpp"
#include "chem/math.hpp"
#include "lab/look_b.hpp"
#include "lab/names.hpp"
#include "lab/text_spans.hpp"
#include "lab/breath.hpp"
#include "lab/burn.hpp"
#include "lab/colour.hpp"
#include "lab/text_metrics.hpp"

#include <set>

namespace lab {

namespace {
// (Stage 1644, found in the second review) the screen's two colour helpers, as ui_goal_strip.cpp and eight other files
// of the screen keep them: a colour at a share of its own alpha, and a colour eased toward another.
uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}
uint32_t mix(uint32_t a, uint32_t b, float t) {
	t = std::clamp(t, 0.0f, 1.0f);
	uint32_t out = 0;
	for (int s = 0; s < 32; s += 8) {
		const float ca = static_cast<float>((a >> s) & 0xffu), cb = static_cast<float>((b >> s) & 0xffu);
		out |= static_cast<uint32_t>(std::lround(ca + (cb - ca) * t)) << s;
	}
	return out;
}
} // namespace

auto Ui::Impl::paint_part(int index, const Rect &r) -> void {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const Part &p = v.part;
	bool ringing = v.kind == "alarm" && p.ringing;
	if (v.place == "bench") {
		// its face (its kind's colour), its lamp, its port, a timer's strip are bodies of the pass (Stage 22):
		// nothing is written on it. While it is chosen its name and what it is set to are a label above it;
		// a highlight round it while it (or an alarm in it) rings
		if (v.kind == "circuit") {
			for (const ItemView &o : view.items) {
				ringing = ringing || (o.kind == "alarm" && o.part.ringing && holds(v.id, o.id));
			}
		}
		if (chosen(index) && index != drag) {
			std::string says = v.id;
			if (v.kind == "timer") {
				const auto seconds = static_cast<int64_t>(std::ceil(seconds_of_ticks(p.left)));
				says += "  " + text_of("%.0f:", static_cast<double>(seconds / 60)) + text_of("%02.0f", static_cast<double>(seconds % 60));
			} else if (v.kind == "monitor") {
				says += p.watching ? "  " + std::string(op_name(p.comparison.op)) : "  unset";
			} else if (v.kind == "controller") {
				says += "  " + controller_state(p);
			} else if (v.kind == "notice" || v.kind == "writer") {
				says += "  " + std::string(level_name(static_cast<lab::Notice::Level>(p.notice_level)));
			}
			text(r.x, r.y - 8, says, WALL_INK, 14);
		}
		if (ringing) {
			outline(Rect{ r.x - 3, r.y - 3, r.w + 6, r.h + 6 }, WARN, 2.0f);
		}
		return;
	}
	if (v.kind == "circuit") {
		int held = 0;
		for (const ItemView &o : view.items) {
			held += o.part.in == v.id ? 1 : 0;
			ringing = ringing || (o.kind == "alarm" && o.part.ringing && holds(v.id, o.id));
		}
		const bool lit = circuit_out(v.id);
		rect_fill(r, ringing ? rgba(110, 70, 30) : rgba(40, 60, 80));
		outline(r, lit ? GOOD : WALL_INK, lit ? 2.0f : 1.0f);
		outline(Rect{ r.x + 2, r.y + 2, r.w - 4, r.h - 4 }, rgba(90, 110, 140), 1);
		text(r.x + 4, r.y + 15, short_name(v), INK, 13);
		text(r.x + 3, r.y + r.h - 4, text_of("%.0f in", held), DIM, 10);
		circle(r.x + r.w - 8, r.y + 8, 4, ringing ? WARN : lit ? GOOD : BUTTON);
		return;
	}
	rect_fill(r, ringing ? rgba(110, 70, 30) : PANEL_FILL);
	outline(r, p.out ? GOOD : WALL_INK, p.out ? 2.0f : 1.0f);
	text(r.x + 4, r.y + 15, short_name(v), INK, 13);
	if (v.kind == "timer") {
		const auto seconds = static_cast<int64_t>(std::ceil(seconds_of_ticks(p.left)));
		text(r.x + 3, r.y + r.h - 4, text_of("%.0f:", static_cast<double>(seconds / 60)) + text_of("%02.0f", static_cast<double>(seconds % 60)), DIM, 10);
	} else if (v.kind == "monitor") {
		text(r.x + 3, r.y + r.h - 4, p.watching ? op_name(p.comparison.op) : "unset", DIM, 9);
	} else if (v.kind == "controller") {
		text(r.x + 3, r.y + r.h - 4, controller_state(p), DIM, 9);
	} else if (v.kind == "notice" || v.kind == "writer") {
		text(r.x + 3, r.y + r.h - 4, level_name(static_cast<lab::Notice::Level>(p.notice_level)), DIM, 9);
	}
	circle(r.x + r.w - 8, r.y + 8, 4, ringing ? WARN : p.out ? GOOD : BUTTON);
	Rect port;
	if (port_rect(index, port)) {
		circle(port.cx(), port.cy(), 5, p.out ? GOOD : WALL_INK);
	}
	if (sense_rect(index, port)) {
		circle(port.cx(), port.cy(), 4, p.watching ? SENSE : WALL_INK);
	}
}

auto Ui::Impl::paint_circuit() -> void {
	const Rect p = circuit_panel(), g = circuit_grid();
	rect_fill(p, rgba(52, 56, 62));
	outline(p, GLASS, 1);
	const ItemView &k = view.items[static_cast<size_t>(opened_index())];
	text(p.x + 20, p.y + 36, "inside " + k.id + (k.part.in.empty() ? "" : ", in " + k.part.in), INK, 20);
	text(p.x + 20, p.y + 58, "move parts in it; wire them in and out", DIM, 13);
	button(circuit_close(), "close");
	if (!k.part.in.empty()) {
		button(circuit_up(), "up");
	}
	for (int c = 0; c <= k.part.inner_w; ++c) {
		line(g.x + static_cast<float>(c) * 40, g.y, g.x + static_cast<float>(c) * 40, g.y + g.h, GRID, 1);
	}
	for (int r = 0; r <= k.part.inner_h; ++r) {
		line(g.x, g.y + static_cast<float>(r) * 40, g.x + g.w, g.y + static_cast<float>(r) * 40, GRID, 1);
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (i != drag && view.items[static_cast<size_t>(i)].place == "circuit" && visible(i)) {
			paint_item(i, drawn(i));
		}
	}
}

auto Ui::Impl::out_point(int index, float &x, float &y) const -> bool {
	const int shown = shown_as(index);
	if (shown < 0) {
		return false;
	}
	Rect r;
	if (shown == index && port_rect(index, r)) {
		x = r.cx();
		y = r.cy();
		return true;
	}
	r = seen_now(shown); // (Stage 1899)
	x = r.x + r.w;
	y = r.cy();
	return true;
}

auto Ui::Impl::sensing_ends(int part, float &x0, float &y0, float &x1, float &y1) const -> bool {
	Rect port;
	if (!is_part(part) || !on_bench(part) || !sense_rect(part, port)) {
		return false;
	}
	const int item = item_index(view.items[static_cast<size_t>(part)].part.quantity.item);
	if (item < 0 || !on_bench(item) || is_part(item)) {
		return false;
	}
	x0 = port.cx();
	y0 = port.cy();
	sensed_point(part, item, x1, y1);
	return true;
}

auto Ui::Impl::rig_ends(const Rig &r, float &x0, float &y0, float &x1, float &y1) const -> bool {
	const int a = item_index(r.from);
	if (a < 0 || !out_point(a, x0, y0)) {
		return false;
	}
	const int target = item_index(r.item);
	if (target >= 0 && is_part(target) && shown_as(target) != target) { // a timer's reset, in a closed circuit
		if (shown_as(target) == shown_as(a)) {
			return false;
		}
		in_point(shown_as(target), x1, y1);
	} else {
		control_point(r.item, r.control, x1, y1);
	}
	return true;
}

auto Ui::Impl::paint_signals() -> void {
	const double pulse = 0.5 + 0.5 * chem::portable::sin(clock * 5.0);
	const uint32_t alarm_colour = (WARN & 0xffffff00u) | static_cast<uint32_t>(140.0 + 115.0 * pulse);
	const auto on = [&](const std::string &part) {
		const int i = item_index(part);
		return i >= 0 && view.items[static_cast<size_t>(i)].part.out;
	};
	const auto in_chain = [&](const std::string &part) { return std::find(chain.begin(), chain.end(), part) != chain.end(); };
	for (const Wire &w : view.wires) {
		const int a = item_index(w.from), b = shown_as(item_index(w.to));
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (a < 0 || b < 0 || shown_as(a) == b || !out_point(a, x0, y0)) {
			continue; // inside one closed circuit: not on the screen
		}
		in_point(b, x1, y1);
		const bool lit = in_chain(w.from), standing = on_bench(shown_as(a)) && on_bench(b);
		if (!standing || lit || on(w.from)) {
			line(x0, y0, x1, y1, lit ? alarm_colour : on(w.from) ? GOOD : WALL_INK, lit ? 3.0f : standing ? 1.0f : 2.0f);
		}
	}
	for (const Rig &r : view.rigs) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (!rig_ends(r, x0, y0, x1, y1)) {
			continue;
		}
		const bool standing = on_bench(shown_as(item_index(r.from)));
		if (!standing) {
			line(x0, y0, x1, y1, on(r.from) ? rgba(90, 140, 230) : rgba(110, 130, 160, 200), 2);
			circle(x1, y1, 4, rgba(90, 140, 230));
		} else if (on(r.from)) {
			line(x0, y0, x1, y1, rgba(90, 140, 230), 1); // a highlight: it is working its control
		}
	}
	// a wire in hand, and a part out of the cabinet
	Rect port;
	if (wiring >= 0 && port_rect(wiring, port)) {
		line(port.cx(), port.cy(), hand_x(), hand_y(), GUIDE, 2);
	}
	if (sensing >= 0 && sense_rect(sensing, port)) {
		line(port.cx(), port.cy(), hand_x(), hand_y(), SENSE, 2);
	}
	if (draining >= 0 && outlet_rect(draining, port)) {
		line(port.cx(), port.cy(), hand_x(), hand_y(), rgba(70, 120, 190, 230), 2);
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (view.items[static_cast<size_t>(i)].part.watching && sensing_ends(i, x0, y0, x1, y1)) {
			line(x0, y0, x1, y1, (SENSE & 0xffffff00u) | 0x70u, 1); // a highlight: it is reading
		}
	}
	if (making >= 0) {
		const Rect ghost{ hand_x() - 18, hand_y() - 18, 36, 36 }; // (Stage 647: the hand's point)
		rect_fill(ghost, PANEL_FILL);
		outline(ghost, GUIDE, 2);
		text(ghost.x + 4, ghost.y + 15, std::string(1, static_cast<char>(DRAWN[making][0] - 'a' + 'A')), INK, 13);
	}
	// what set an alarm off, pulsing, until the clock plays
	for (const std::string &part : chain) {
		const int i = item_index(part);
		if (i < 0 || shown_as(i) < 0) {
			continue;
		}
		const Rect r = drawn(shown_as(i));
		outline(Rect{ r.x - 6, r.y - 6, r.w + 12, r.h + 12 }, alarm_colour, 3);
		const Part &x = view.items[static_cast<size_t>(i)].part;
		const int watched = x.kind == PartKind::Monitor ? item_index(x.quantity.item) : -1;
		if (watched >= 0) {
			const Rect w = drawn(watched);
			outline(Rect{ w.x - 10, w.y - 10, w.w + 20, w.h + 20 }, alarm_colour, 4);
		}
	}
	for (const std::string &alarm : rung) {
		const int i = shown_as(item_index(alarm));
		if (i >= 0) {
			const Rect r = drawn(i);
			outline(Rect{ r.x - 8, r.y - 8, r.w + 16, r.h + 16 }, alarm_colour, 4);
		}
	}
}

// (Stage 1517, GAME_SPEC §13.10) which of a secret's classes a goal term reads: "" for what the eye or the bench tells
// freely (a colour by name, a label, a temperature, the apparatus' own settings), else contents, volume, ph, pressure,
// conductivity or mass; what is not named here is contents (a species' amount, a spectrum), the strict side
std::string secret_class(const Quantity &q) {
	static const std::set<std::string> free{ "colour", "labelled", "celsius", "tap", "valve", "holder", "hand_n", "tubes" };
	const std::string &w = q.what;
	if (free.count(w) > 0) {
		return "";
	}
	if (w == "ph") {
		return "ph";
	}
	if (w == "kpa" || w == "pressure") {
		return "pressure";
	}
	if (w == "conductivity" || w == "us_cm") {
		return "conductivity";
	}
	if (w == "reads_g" || w == "mass") {
		return "mass";
	}
	if (q.measure == "mL" || (w.size() > 3 && w.compare(w.size() - 3, 3, "_ml") == 0)) {
		return "volume";
	}
	return "contents";
}

auto Ui::Impl::paint_slots() -> void {
	for (const int k : shown_slots()) {
		const Rect r = slot_rect(k);
		const Goal *g = goal_of(k);
		std::string held; // what is handed in there
		for (const ItemView &v : view.items) {
			held = v.place == "outbox" && v.slot == k ? v.id : held;
		}
		// its state at a glance: a green band and border while met; amber while what is there falls short
		const bool met = g != nullptr && g->met, short_of = g != nullptr && !g->met && !held.empty();
		if (met || short_of) {
			rect_fill(Rect{ r.x + 1, r.y + 1, r.w - 2, 26 }, met ? rgba(46, 125, 70) : rgba(150, 105, 30));
		}
		outline(r, met ? GOOD : short_of ? WARN : GRID, met || short_of ? 3.0f : 1.0f);
		text(r.x + 6, r.y + 19, std::to_string(k), INK, 15);
		if (g == nullptr || !g->game || author_goals()) { // (Stage 240: in the author mode the bench's goals are the author's own)
			button(goal_button(k), g == nullptr ? "+ goal" : "edit", false, 12);
		} else {
			text(r.x + 22, r.y + 19, "game", INK, 11);
		}
		if (g == nullptr) {
			continue;
		}
		// (Stage 1644, found in review) a slot whose goal is lost says so: it read "open" or "not met" of a goal that
		// can never be met again, and a handed-in one could read its "now 100 %" in green from a bar that has healed.
		// (found in the SECOND review) by the EASED share the chip and the pill read, not by the raw flag: with Storage
		// open on a failed bench the raw flag turned the word, the dot and the "now" line over in ONE frame at every
		// set-down and pick-up, while the pill beside them eased (SM1). The word cannot cross-fade as a colour can, so
		// the two words are drawn over each other, each at its own share, as the goal chip's own words are.
		const float lost_share = lost_eased(*g);
		circle(r.x + r.w - 10, r.y + 14, 5, mix(g->met ? look_b::GOOD_INK : look_b::LINE, look_b::BAD_INK, lost_share));
		// both words, each at its own share: "lost" fading in as the old one fades out, so no frame turns either over
		const std::string was_word = met ? "met" : short_of ? "not met" : "open";
		if (lost_share < 1.0f) {
			text(r.x + 6, r.y + 44, was_word, faded(met ? GOOD : short_of ? WARN : DIM, 1.0f - lost_share), 13);
		}
		if (lost_share > 0.0f) { // (Stage 779: light, on the dark card)
			text(r.x + 6, r.y + 44, "lost", faded(BAD, lost_share), 13);
		}
		float y = r.y + 60;
		for (const std::string &line : wrapped(g->name, 15)) {
			text(r.x + 6, y, line, DIM, 12);
			y += 14;
		}
		if (goal_asks_name(*g)) { // (Stage 1760)
			continue;
		}
		for (const GoalTerm &t : g->terms) {
			y += 4;
			for (const std::string &line : wrapped(term_name(t), 17)) {
				text(r.x + 6, y, line, DIM, 10);
				y += 12;
			}
			// (Stage 1223) a colour by name, in plain words: "is blue", "is not blue"
			std::string says = t.quantity.what == "colour" || t.quantity.what == "labelled" ? "is " + shown(t.quantity, meets(t.comparison, 1.0, std::nullopt) ? 1.0 : 0.0) : std::string(op_name(t.comparison.op)) + " " + shown(t.quantity, t.comparison.a);
			text(r.x + 6, y, says, DIM, 10);
			y += 12;
			// (Stage 1517) nor a value a secret bench keeps of what was handed in: 52's slot told its calcium
			const std::string kept = secret_class(t.quantity);
			const bool keeps = view.secret && !kept.empty() && view.limits.hides(held, kept);
			if (!held.empty() && view.limits.card_values && !keeps) { // (Stage 214: none where the open file keeps card values)
				const std::optional<double> now = measure(view, Quantity{ held, t.quantity.what, t.quantity.measure });
				const bool ok = now && meets(t.comparison, *now, std::nullopt);
				const auto it = std::find_if(view.items.begin(), view.items.end(), [&](const ItemView &v) { return v.id == held; });
				const bool words = t.quantity.what == "colour" || t.quantity.what == "labelled"; // (Stage 1223: the colour it is; 1249: its label)
				const ItemView *in = words && it != view.items.end() ? &*it : nullptr;
				const std::string is = in == nullptr || !now ? (now ? shown(t.quantity, *now) : std::string("-"))
								   : t.quantity.what == "colour"	? colour_named(*in)
								   : in->second_label.empty()	   ? std::string("unlabelled")
																   : "\"" + in->second_label + "\"";
				// never green on a lost goal: the reading may be right again while the goal cannot be (Stage 1644)
				text(r.x + 6, y, "now " + is, mix(ok ? look_b::GOOD_INK : look_b::NEXT_INK, look_b::BAD_INK, lost_share), 10);
				y += 12;
			}
		}
	}
}

auto Ui::Impl::paint_parts() -> void {
	// (Stage 241, GAME_SPEC §13.1) the cabinet's tabs: two rows under its title, the chosen one lit; one with nothing in
	// it on this bench leaves its place empty
	for (int k = 0; k < themes::COUNT; ++k) {
		if (tab_shown(k)) {
			button(tab_rect(k), themes::KEYS[k], k == cabinet_tab, 13);
		}
	}
	// the parts' boxes, after the supplies' (the drawer's until Stage 241): (Stage 246) each drawn by the pass as the bench
	// shows it (compose), named under its box as a supply is; the glass tubing's its bore while one is laid, its box lit
	for (size_t j = 0; j < cabinet_parts.size(); ++j) {
		const std::optional<Rect> box = part_box(static_cast<int>(j));
		if (!box) {
			continue;
		}
		const int k = cabinet_parts[j];
		if (k == DRAWN_KINDS) {
			if (laying) { // (Stage 98) its bore, pressed again: the next
				outline(*box, GOOD, 2.0f);
			}
			const std::string says = laying ? text_of("tubing %g mm", 10.0 * (laying_bore > 0.0 ? laying_bore : glass::glass_tubing().bore)) : std::string("glass tubing");
			paint_tile_name(*box, says);
			continue;
		}
		paint_tile_name(*box, DRAWN[k]);
	}
	// under the parts in their own tab, where room is left over the trash: how one is wired
	if (cabinet_tab == themes::Parts && cabinet_from == 0) {
		const float y = CAB_TOP + static_cast<float>(cabinet_rows()) * CAB_ROW + 4;
		static const char *const HINTS[] = { "press one, then where it goes;", "wire a part from its port, on", "its right: into another part,",
			"or onto a vessel, a burner or", "a timer to rig its stirring,", "its valve or its reset" };
		for (int k = 0; k < static_cast<int>(std::size(HINTS)) && y + 18.0f * static_cast<float>(k + 1) < CAB_BOTTOM; ++k) {
			text(CABINET.x + 12, y + 18.0f * static_cast<float>(k), HINTS[k], DIM, 13);
		}
	}
}

auto Ui::Impl::name_tiles() -> void {
	const auto told = [&](const ItemView &v) { return !view.instruments && !(view.secret && view.limits.hides(v.id, "contents")); };
	std::string of;
	for (const ItemView &v : lab_view.supplies) {
		of += v.id + '\n' + v.label + (told(v) ? "\n+" : "\n-");
		for (const SubstanceView &s : v.contents) {
			of += s.wall ? "" : s.species + ' ';
		}
	}
	if (of == tile_said.of) {
		return;
	}
	tile_said = { std::move(of), {} };
	const std::vector<std::string> names = tile_names(lab_view.supplies, told);
	for (size_t k = 0; k < names.size(); ++k) {
		tile_said.names[lab_view.supplies[k].id] = names[k];
	}
}

auto Ui::Impl::paint_tile_name(const Rect &box, const std::string &name) -> void {
	const float room = box.w - 6.0f;
	const auto wide = [](const std::string &words, float size) {
		typeset::Run run;
		run.text = words;
		run.face = typeset::Face::Bold;
		return static_cast<float>(typeset::width_of(run, size));
	};
	std::vector<std::string> words; // a number keeps its unit beside it ("2 M", "250 mL")
	for (size_t start = 0; start < name.size();) {
		const size_t end = std::min(name.find(' ', start), name.size());
		const std::string word = name.substr(start, end - start);
		if (!words.empty() && words.back().front() >= '0' && words.back().front() <= '9' && words.back().find(' ') == std::string::npos) {
			words.back() += " " + word;
		} else if (!word.empty()) {
			words.push_back(word);
		}
		start = end + 1;
	}
	// two lines from 13 px down to 11, then three; smaller yet only for what fits no other way
	std::vector<std::string> lines;
	float size = 13.0f;
	const auto fits = [&](float at, size_t most) {
		size = at;
		lines.clear();
		for (const std::string &word : words) {
			if (!lines.empty() && wide(lines.back() + " " + word, size) <= room) {
				lines.back() += " " + word;
			} else {
				lines.push_back(word);
			}
		}
		return lines.size() <= most && std::all_of(lines.begin(), lines.end(), [&](const std::string &l) { return wide(l, size) <= room; });
	};
	if (!fits(13.0f, 2) && !fits(12.0f, 2) && !fits(11.0f, 2) && !fits(11.0f, 3)) {
		for (float at = 10.0f; !fits(at, 3) && at > 7.0f; at -= 1.0f) {
		}
	}
	float y = box.y + box.h - 6.0f - size * static_cast<float>(lines.size() - 1);
	for (const std::string &line : lines) {
		bold(box.cx() - wide(line, size) / 2, y, line, WALL_INK, size);
		y += size;
	}
}

auto Ui::Impl::paint_item(int index, Rect r) -> void {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (is_part_kind(v.kind)) {
		paint_part(index, r);
		return;
	}
	if (v.kind == "burner") {
		// its body and its flame are the pass's (Stage 22)
	} else if (v.kind == "balloon") {
		// all of it is the optical pass's: rubber, and what condensed inside
	} else {
		// All of it is the optical pass's (§12): its glass, what is in it, its liquid's surface, a condenser's
		// outlet. No outline is drawn over the pass (Stage 21): a line the screen draws is not bent by what is
		// held before it.
	}
	const std::string label = v.kind == "burner" || bare_kind(v.kind) ? v.id : v.id + text_of("  %.0f C", v.celsius); // (Stage 185: a viewer, a camera: their entries')
	if (index == drag) {
		return;
	}
	// on the bench a name is a label the screen writes over the pass: only for what is chosen (Stage 22). The
	// cabinet and the outbox are the screen's own panels, and name what they hold
	if ((v.place == "on" || v.place == "under" || v.place == "bench" || v.place == "in") && !chosen(index)) {
		return;
	}
	if (v.place == "in") { // (Stage 71) standing in a vessel: beside its top
		text(r.x + r.w + 6, r.y + 16, label, WALL_INK, 14);
	} else if (v.place == "on") {
		text(r.x, r.y - 8, label, WALL_INK, 15);
	} else if (v.place == "under") {
		const Rect c = rect(index);
		text(c.x, c.y + c.h + 18, label, WALL_INK, 14);
	} else if (v.place == "bench" && v.inverted && v.pours_into >= 0) {
		text(r.x + r.w + 6, r.y + 16, label, WALL_INK, 14); // upside down over another: beside it, where it is (Stage 27)
	} else if (v.place == "bench") {
		if (!strip_title().empty()) { // (Stage 1799) a puzzle's plates stand at the foot and name it: nothing is written under a label
			return;
		}
		const Rect c = foot(v);
		text(c.x + 2, c.y + c.h - 10, label, WALL_INK, 14);
	} else if (v.place == "cabinet") {
		const std::optional<Rect> box = cabinet_box(slot(index, "cabinet"));
		if (box) {
			const auto said = tile_said.names.find(v.id); // (Stage 48: under its picture; Stage 1917: its everyday name, whole)
			paint_tile_name(*box, said != tile_said.names.end() ? said->second : v.id);
		}
	} else {
		text(r.x, r.y + r.h + 18, label, WALL_INK, 15);
	}
}

// (Stage 779, the mockup; inbox q335 b) a reagent's own colour, as the optics give it: its liquid seen through 2 cm by
// each species' molar absorptivity, or its solids by their reflectance by mass; none for an empty vessel or a thing
std::optional<uint32_t> contents_rgb(const chem::SpeciesTable &table, const ItemView &v) {
	const chem::optics::Media &media = table.media();
	chem::optics::Spectrum factor{};
	factor.fill(1.0);
	double liquid = 0.0, solid_g = 0.0;
	chem::optics::Spectrum reflect{};
	for (const SubstanceView &c : v.contents) {
		if (c.wall) {
			continue;
		}
		if (c.phase == 'l' || c.phase == 'a') {
			liquid += c.phase == 'l' ? c.ml : 0.0;
		} else if (c.phase == 's' && c.g > 0.0) {
			const chem::SpeciesId id = table.find(c.species);
			if (id.index >= 0 && media.kind(id) == chem::optics::Kind::Reflect) {
				const auto &r = media.spectrum(id);
				for (size_t k = 0; k < r.size(); ++k) {
					reflect[k] += c.g * r[k];
				}
				solid_g += c.g;
			}
		}
	}
	if (liquid > 0.0) {
		for (const SubstanceView &c : v.contents) {
			const chem::SpeciesId id = c.wall || (c.phase != 'l' && c.phase != 'a') ? chem::SpeciesId{} : table.find(c.species);
			if (id.index < 0 || media.kind(id) != chem::optics::Kind::Absorb || !(c.mol > 0.0)) {
				continue;
			}
			const auto &e = media.spectrum(id);
			const double molar = c.mol / (liquid / 1000.0);
			for (size_t k = 0; k < e.size(); ++k) {
				factor[k] *= chem::portable::pow(10.0, -e[k] * molar * 2.0);
			}
		}
	} else if (solid_g > 0.0) {
		for (size_t k = 0; k < factor.size(); ++k) {
			factor[k] = reflect[k] / solid_g;
		}
	} else {
		return std::nullopt;
	}
	int code[3] = { 0, 0, 0 };
	shown(chem::optics::colour(factor), code);
	return (static_cast<uint32_t>(code[0]) << 24) | (static_cast<uint32_t>(code[1]) << 16) | (static_cast<uint32_t>(code[2]) << 8) | 0xffu;
}

// (Stage 779) a reagent's tile: a tube, its contents in their colour (a liquid two thirds up, a solid a heap at its foot)
auto Ui::Impl::paint_reagent(const Rect &box, uint32_t rgb, bool solid) -> void {
	const Rect tube{ box.cx() - 15, box.y + 16, 30, 46 };
	const float fill = solid ? 0.3f : 0.55f;
	if (rgb != 0u) { // (0: empty)
		card(Rect{ tube.x, tube.y + tube.h * (1 - fill), tube.w, tube.h * fill }, rgb, 8.0f);
	}
	line(tube.x, tube.y, tube.x, tube.y + tube.h - 8, rgba(120, 124, 130), 2.0f);
	line(tube.x + tube.w, tube.y, tube.x + tube.w, tube.y + tube.h - 8, rgba(120, 124, 130), 2.0f);
	line(tube.x + 6, tube.y + tube.h, tube.x + tube.w - 6, tube.y + tube.h, rgba(120, 124, 130), 2.0f);
	line(tube.x, tube.y + tube.h - 8, tube.x + 6, tube.y + tube.h, rgba(120, 124, 130), 2.0f);
	line(tube.x + tube.w, tube.y + tube.h - 8, tube.x + tube.w - 6, tube.y + tube.h, rgba(120, 124, 130), 2.0f);
}

// what lies under the pass: the room's wall as it is ruled, the panels' pictures (Stage 502: alone, for who composes the
// scene and reads the wall, ui_compose.cpp's room_now; the screen's own paint goes on from it)
auto Ui::Impl::paint_under() -> void {
	list.commands.clear();
	focus_cards_from = focus_cards_to = 0;
	list.points.clear();
	list.text.clear();
	list.images.clear();
	list.above = 0;
	list.panel_first = list.panel_end = 0;
	room_paint = 0;
	rect_fill(Rect{ 0, 0, 1920, 1080 }, WALL); // (Stage 779, the mockup: no bar; the clock's and the goals' pills over the wall)
	rect_fill(ROOM, WALL); // (Stage 290: one colour, the panels' and the view's alike: the screen's own)
	room_paint = 1; // the room's paint, as the view lays it out (Stage 42; Stage 290: the panels' as they are)
	// the bench and its grid
	// (each line a pixel's strip, on the pixel that a line a pixel wide on its whole coordinate is painted on: so
	// the room seen closer is the same ruling larger, not one moved by half a pixel; Stage 42)
	const float sq = square();
	const auto ruled = [&](float x0, float y0, float x1, float y1) { rect_fill(Rect{ x0 - 1, y0 - 1, std::max(x1 - x0, 0.0f) + 1, std::max(y1 - y0, 0.0f) + 1 }, WALL_GRID); };
	for (int c = 0; c <= view.cols; ++c) {
		ruled(BENCH.x + static_cast<float>(c) * sq, BENCH.y, BENCH.x + static_cast<float>(c) * sq, BENCH.y + static_cast<float>(view.rows) * sq);
	}
	for (int r = 0; r <= view.rows; ++r) {
		ruled(BENCH.x, BENCH.y + static_cast<float>(r) * sq, BENCH.x + static_cast<float>(view.cols) * sq, BENCH.y + static_cast<float>(r) * sq);
	}
	// (Stage 679) the panels over the room, under the pass (what stands in them is the pass's): each its own wall, the
	// room's ruling not continued over it (laid out in its own space: onto the screen where it is open)
	room_paint = 0;
	card(CABINET, look_b::CARD, look_b::corner_of(CABINET.h), static_cast<int>(CARD_SHADOW)); // (Stage 779: floating cards; Stage 1878: look B's, white)
	card(OUTBOX, look_b::CARD, look_b::corner_of(OUTBOX.h), static_cast<int>(CARD_SHADOW));
	room_paint = 1;
	// (Stage 61) the supplies' pictures, under the pass: the screen's own, never in the way of a ray (what is held
	// over them is drawn by the pass, over them, seeing the room's wall)
	for (int i = supply_base; i < static_cast<int>(view.items.size()); ++i) {
		const auto pic = pictures.find(picture_key(view.items[static_cast<size_t>(i)]));
		const bool tile = view.items[static_cast<size_t>(i)].kind == "vessel"; // (Stage 779: a tube, painted; no picture needed)
		const std::optional<Rect> box = (tile || pic != pictures.end()) && capture_only.empty() ? cabinet_box(slot(i, "cabinet")) : std::nullopt;
		if (box) {
			// (Stage 779, the mockup) a light tile: a reagent a tube in its own colour, an empty vessel or a thing its picture
			card(*box, WALL, look_b::corner_of(box->h));
			const ItemView &v = view.items[static_cast<size_t>(i)];
			if (v.kind == "vessel") { // (an empty one the tube alone)
				paint_reagent(*box, contents_rgb(lab_table(), v).value_or(0u), !(v.liquid_ml > 0.0));
			} else {
				image(tile_picture(*box), pic->second);
			}
		}
	}
	for (size_t j = 0; j < cabinet_parts.size() && capture_only.empty(); ++j) { // (Stage 246) the parts' boxes alike
		const auto pic = pictures.find(part_picture_key(cabinet_parts[j]));
		if (const std::optional<Rect> box = part_box(static_cast<int>(j)); box && pic != pictures.end()) {
			card(*box, WALL, look_b::corner_of(box->h));
			image(tile_picture(*box), pic->second);
		}
	}
	// ---- the optical pass goes here: what is in the vessels and the balloons
	list.above = static_cast<int32_t>(list.commands.size());
	room_paint = 0;
	paint_rectangles(); // (Stage 1799) the first of what is over the pass: under the vessels' overlays, tags, labels and cards (under the pass its colours were lit grey)
}

auto Ui::Impl::paint() -> void {
	paint_under();
	name_tiles();
	const auto ruled = [&](float x0, float y0, float x1, float y1) { rect_fill(Rect{ x0 - 1, y0 - 1, std::max(x1 - x0, 0.0f) + 1, std::max(y1 - y0, 0.0f) + 1 }, WALL_GRID); };
	room_paint = 2; // over the room: its names and highlights, placed by the view
	// (Stage 61) the panels' outlines over it: the panels are the screen's, no part of the wall seen through glass
	(void)ruled; // (Stage 779: the cards' own edges, no ruling)
	const size_t panels_from = list.commands.size();
	bold(CABINET.x + 16, CABINET.y + 37, "supplies", INK, 22); // (Stage 61: never runs out)
	for (int i = supply_base; i < static_cast<int>(view.items.size()) && capture_only.empty(); ++i) { // (Stage 1206) a stock's count
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (const std::optional<Rect> box = v.left >= 0 ? cabinet_box(slot(i, "cabinet")) : std::nullopt) {
			text(box->x + 4, box->y + 14, v.left == 0 ? "none left" : std::to_string(v.left) + " left", v.left == 0 ? DIM : WALL_INK, 13); // (Stage 1917: at the tile's top, clear of its name)
		}
	}
	paint_search(1);
	paint_parts(); // (Stage 241) its tabs, and the parts after its supplies
	if (cabinet_most_from() > 0) {
		// its scroll bar (Stage 48): where its rows on the screen are among all of them
		rect_fill(cabinet_track(), GRID);
		rect_fill(cabinet_thumb(), cabinet_scrolling ? look_b::LINK : look_b::SECTION); // (Stage 1878: as the list's)
	}
	// the trash (Stage 34): what was put away last stands in it, and may be taken up again
	outline(TRASH, GRID, 1);
	text(TRASH.x + 8, TRASH.y + 20, view.trash.empty() ? std::string("trash") : text_of("trash (%.0f)", static_cast<double>(view.trash.size())), INK);
	if (!view.trash.empty()) {
		button(empty_rect(), "empty", false, 13);
	}
	if (view.trash.empty()) {
		text(TRASH.x + 8, TRASH.y + 44, "Backspace puts what is chosen here;", DIM, 12);
		text(TRASH.x + 8, TRASH.y + 60, "Ctrl+Z brings the last back", DIM, 12);
	}
	bold(OUTBOX.x + 16, OUTBOX.y + 28, "storage", INK, 20); // (Stage 61: the outbox)
	text(OUTBOX.x + 110, OUTBOX.y + 27, "set aside, or handed in to a goal", DIM, 15);
	if (!circuit_parts().empty()) {
		// (Stage 241: on Storage's top, the drawer's until then) what the parts chosen on the bench are made into
		const Rect c = create_circuit_rect();
		rect_fill(c, rgba(40, 60, 80));
		outline(c, GRID, 1);
		const size_t n = circuit_parts().size();
		text(c.x + 8, c.y + 20, text_of(n == 1 ? "create circuit of %.0f part" : "create circuit of %.0f parts", static_cast<double>(n)), INK, 16);
	}
	paint_search(2);
	paint_slots();
	if (storage_most_from() > 0) {
		rect_fill(storage_track(), look_b::LINE);
		rect_fill(storage_thumb(), storage_scrolling ? look_b::LINK : look_b::SECTION);
	}
	look_b_from(panels_from); // (Stage 1878) the two panels' words and buttons, on their white cards
	paint_room_overlays();
	room_paint = 0; // (the room seen closer: what of it lies past the view's part of the screen is not drawn, Stage 290)
	paint_focus_card(); // (Stage 779) over the room, under the screen's own panels
	paint_screen_own();
	const size_t bars_from = list.commands.size();
	paint_pour_bar(); // (Stage 345: over everything while a hand pours)
	bars_gone_follow(bars_from);
}

// (Stage 345, GAME_SPEC §13, To a mark; the user, 2026-12-08: "Basically it's a simplified view of the vessel itself,
// including the markings") The pour bar: a straight column beside the vessel in hand, linear in mL from nothing at its
// foot to the vessel's brim at its top; its liquid's layers in their colours, each to its own volume; the vessel's own
// marks in its own enamel at their true volumes, numbered as on the glass (none past its last); the target. (Stage 381)
// And its companion, the target bar: the vessel poured into, drawn the same, its target what it will hold after.
// (Stage 1736) the target's maximum mark at its true volume, in the bar's mL: its nominal volume over its print's scale where it carries marks at all, or its one ring (a volumetric flask's: past it the solution is spoilt);
// none (0) on a vessel with no printed marks (a test tube, a round flask, ...): its green runs to the brim, with no yellow
static double top_mark_ml(const Ui::Impl::Bar &into) {
	return into.g != nullptr && into.marked() && (!into.g->marks.empty() || into.g->mark) && into.g->nominal_ml > 0.0 ? into.g->nominal_ml / into.scale : 0.0;
}

// (Stage 1757; SM1) the pair of pour bars as the last frame drew them, kept while it stands, and drawn again as it goes (the let-go, the pour's end): over
// VEIL_EASE_S/0.75 (a whole bar's alpha steps by 5 % a frame at most), the veil of its own bars carried down with it
auto Ui::Impl::bars_gone_follow(size_t first_cmd) -> void {
	const double gap = a11y_clock - bars_gone_at; // (unclamped: a screen not painted for a while has let the pair go long since)
	const double dt = std::clamp(gap, 0.0, 0.1);
	bars_gone_at = a11y_clock;
	if (tap_fill < 0 && pour_bar()) { // (the pair stands: kept as drawn)
		bars_gone.clear();
		for (size_t k = first_cmd; k < list.commands.size(); ++k) {
			GhostCmd g;
			g.c = list.commands[k];
			if (g.c.type == DrawCommand::Text) {
				g.text = list.text.c_str() + g.c.first;
			} else if (g.c.type == DrawCommand::Polygon) {
				g.points.assign(list.points.begin() + 2 * g.c.first, list.points.begin() + 2 * (g.c.first + g.c.count));
			}
			bars_gone.push_back(std::move(g));
		}
		bars_gone_level = 1.0f;
		if (const std::optional<Bar> now = pour_bar()) { // (Stage 1830: the faint pair's rectangle, of the pair that stood)
			constexpr float PAD = 8.0f;
			bars_gone_rect = Rect{ now->left - BAR_WRITE - PAD, now->top() - PAD, BAR_WRITE + BAR_FULL + RAIL_PAD + 2 * PAD, now->px + 2 * PAD };
			bars_gone_foot = now->foot;
		}
		bars_gone_view = vw;
		bars_gone_step = view.step;
		bars_gone_from = view.items[static_cast<size_t>(drag)].id;
		bars_gone_into = pour_over >= 0 && pour_over < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(pour_over)].id : std::string();
		return;
	}
	bars_gone_level = std::max(0.0f, bars_gone_level - static_cast<float>(dt / VEIL_EASE_S * 0.75));
	if (gap > 0.5) {
		bars_gone_level = 0.0f; // (Stage 1757: read after a long wait it is already gone, however few the paints were)
	}
	if (bars_gone_level <= 0.0f || tap_fill >= 0 || faint_last || !bars_gone_same()) { // (the view moved, the bench changed, a press elsewhere: gone at once, never standing at the old place)
		bars_gone.clear();
		bars_gone_level = 0.0f;
		return;
	}
	for (const GhostCmd &g : bars_gone) {
		DrawCommand c = g.c;
		if (c.type == DrawCommand::Text) {
			c.first = static_cast<int32_t>(list.text.size());
			list.text += g.text;
			list.text.push_back('\0');
		} else if (c.type == DrawCommand::Polygon) {
			c.first = static_cast<int32_t>(list.points.size() / 2);
			list.points.insert(list.points.end(), g.points.begin(), g.points.end());
		}
		c.color = (c.color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c.color & 0xffu) * bars_gone_level));
		list.commands.push_back(c);
	}
}

auto Ui::Impl::bars_gone_takes(float x, float y) const -> bool {
	return !bars_gone.empty() && bars_gone_level > 0.0f && bars_gone_rect.has(x, y) && y < bars_gone_foot && bars_gone_same();
}

auto Ui::Impl::bars_gone_same() const -> bool {
	if (bars_gone.empty() || bars_gone_view != vw || view.step < bars_gone_step) {
		return false;
	}
	const auto id_of = [&](int k) { return k >= 0 && k < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(k)].id : std::string(); };
	for (const std::string *id : { &bars_gone_from, &bars_gone_into }) { // (the vessels still on the bench)
		if (!id->empty() && std::none_of(view.items.begin(), view.items.end(), [&](const ItemView &it) { return it.id == *id; })) {
			return false;
		}
	}
	return !pour_bar() || (id_of(drag) == bars_gone_from && id_of(pour_over) == bars_gone_into);
}

auto Ui::Impl::paint_pour_bar() -> void {
	if (!bars_gone.empty() && bars_gone_level < 1.0f && tap_fill < 0 && pour_bar()) { // (pressed again while the last pair goes: the live one rises from the level the old one had, the kept one dropped)
		if (bars_gone_same()) {
			for (auto &row : bar_veil) {
				for (float &v : row) {
					v *= bars_gone_level;
				}
			}
			solid_lift = bars_gone_level;
		}
		bars_gone.clear();
		bars_gone_level = 0.0f;
	}
	if (bars_gone.empty() && !(tap_fill < 0 && pour_bar()) && !faint_bars() && faint_level <= 0.0f) {
		for (auto &row : bar_veil) {
			row[0] = row[1] = 1.0f; // (Stage 1757: no pair stands and none goes: the next press begins whole, as it did, not at a level the last one ended at)
		}
	}
	const std::optional<Bar> pour = pour_bar();
	// (Stage 1685) the veil follows a running pour, eased over VEIL_EASE_S on the screen's clock (no frame changes it by more than its share)
	if (!pouring && faint_bars()) {
		faint_follow();
	}
	{
		float want[2][2];
		veil_goals(want); // (while the stream runs: all at POUR_VEIL; else the nearest bar whole, the others at NEAR_VEIL)
		const double dt = std::clamp(a11y_clock - bar_veil_at, 0.0, 0.1);
		bar_veil_at = a11y_clock;
		const float step = static_cast<float>(dt / VEIL_EASE_S) * (1.0f - POUR_VEIL);
		solid_lift = std::min(1.0f, solid_lift + step);
		for (int p = 0; p < 2; ++p) {
			for (int c = 0; c < 2; ++c) {
				float &v = bar_veil[p][c];
				v = v < want[p][c] ? std::min(want[p][c], v + step) : std::max(want[p][c], v - step);
			}
		}
	}
	{
		// (Stage 1745) the faint pair before the press: eased in and out on the screen's clock (SM1), a pair of the pouring vessel alone, its line at the foot ("all")
		const std::optional<Bar> faint = faint_bar();
		const double dt = std::clamp(a11y_clock - faint_at, 0.0, 0.1);
		faint_at = a11y_clock;
		const float step = static_cast<float>(dt / VEIL_EASE_S);
		faint_level = faint ? std::min(1.0f, faint_level + step) : std::max(0.0f, faint_level - step);
		if (faint_last && (faint_last->item < 0 || faint_last->item >= static_cast<int>(view.items.size()) || view.items[static_cast<size_t>(faint_last->item)].id != faint_last_id)) {
			faint_last.reset(); // (the lab was rolled back or another opened: the item it stood for is gone)
		}
		if (faint) {
			faint_last = faint;
			faint_last_id = view.items[static_cast<size_t>(faint->item)].id;
		} else if (faint_level <= 0.0f || pour) {
			faint_last.reset(); // (gone; or the press has the full pair in its place)
			faint_level = pour ? 0.0f : faint_level;
		}
		if (faint_last && !pour) { // (the last pair stands while it eases out)
			BarOpts opts; // (Stage 1776: the faint bar writes a bed's and a surface's mL only where the bench tells the volume: paint_bar adds the item's own reason)
			opts.faint = true;
			paint_bar(*faint_last, 0.0, "all", GOOD, GUIDE, bar_colours, bar_bed, -1, false, nullptr, opts);
		}
		// (the press that kept it: its pair 62 % to whole, the target's in, over VEIL_EASE_S)
		const double pdt = std::clamp(a11y_clock - press_ease_at, 0.0, 0.1);
		press_ease_at = a11y_clock;
		press_ease = std::min(1.0f, press_ease + static_cast<float>(pdt / VEIL_EASE_S));
	}
	const auto press_scale = [&](size_t begin, float lo, bool faint_solid) { // (commands from `begin`: alpha lo to whole as the press's ease runs)
		const float f = lo + (1.0f - lo) * press_ease;
		if (f >= 1.0f) {
			return;
		}
		for (size_t k = begin; k < list.commands.size(); ++k) {
			DrawCommand &c = list.commands[k];
			const bool whole = faint_solid && std::any_of(bar_solid_cmds.begin(), bar_solid_cmds.end(), [&](const auto &r) { return k >= r.first && k < r.second; });
			const bool rail = faint_solid && ((k >= bar_rail_cmds.first && k < bar_rail_cmds.second) || (k >= bar_wedge_cmds.first && k < bar_wedge_cmds.second));
			const float share = whole ? 1.0f : rail ? press_ease : f; // (Stage 1745: the faint pair's line and words were whole, its rails not there: no frame jumps)
			c.color = (c.color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c.color & 0xffu) * share));
		}
	};
	if (!pour) {
		// (Stage 1400) a standing vessel's fill bar: its line where the pointer is over it, or what it fills to, or what
		// it holds
		if (const std::optional<Bar> stand = tap_fill < 0 ? tap_bar() : std::nullopt) {
			const double has = std::min(view.items[static_cast<size_t>(stand->item)].held_ml(), stand->capacity);
			const double line = stand_running ? stand_to : stand_preview_y >= 0.0f ? bar_line(*stand, has, stand_preview_y) : std::max(bar_ml, has);
			paint_bar(*stand, line, text_of("%.0f mL after", line * stand->scale), stand_running ? BAR_WRITING : GOOD, GUIDE, bar_colours, bar_bed, -1, true);
			pour_said.target = lab_view.secret && lab_view.limits.hides(view.items[static_cast<size_t>(stand->item)].id, "volume") ? std::string("to be held: hidden") : text_of("to be held: %.0f mL", line * stand->scale); // (Stage 1809)
		}
		return;
	}
	if (tap_fill >= 0) { // (Stage 1398) what it is to hold: waiting its second, or filling to it
		const uint32_t line = tap_running ? BAR_WRITING : GOOD;
		paint_bar(*pour, bar_ml, text_of("%.0f mL after", bar_ml * pour->scale), line, GUIDE, bar_colours, bar_bed, -1, true);
		pour_said.target = lab_view.secret && lab_view.limits.hides(view.items[static_cast<size_t>(pour->item)].id, "volume") ? std::string("to be held: hidden") : text_of("to be held: %.0f mL", bar_ml * pour->scale); // (Stage 1809)
		return;
	}
	// the target: waiting its second, or pouring to it; (Stage 1736) with rails both lines take their region's colour from the first frame of the aim, waiting or pouring: the old
	// colours stay where there are no rails
	const bool held_back = hand != Hand::Pours;
	const uint32_t mark = held_back ? GOOD : BAR_WRITING;
	const double held = view.items[static_cast<size_t>(drag)].held_ml(); // (Stage 475: its bed as it stands too)
	// (Stage 1736) the regions of what can be poured, from what both held at the press: one function for the rails, the line and the words
	const std::optional<Bar> into_for_range = into_bar();
	RailSpec pour_rail, into_rail;
	bool ranged = false;
	if (into_for_range) {
		const double mark_ml = top_mark_ml(*into_for_range);
		const ItemView &src = view.items[static_cast<size_t>(drag)];
		const double drop = src.drop_ml > 0.0 ? src.drop_ml : RAIL_DROP_ML; // (the lip's own drop where the lab has one, else the bar's own resolution)
		pour_rail.range = lab::pour_range(from0, into0, mark_ml, into_for_range->capacity, drop);
		pour_rail.base = from0;
		pour_rail.pours = true;
		into_rail = pour_rail;
		into_rail.base = into0;
		into_rail.pours = false;
		ranged = true;
	}
	const auto region_tint = [&](double p, uint32_t otherwise) {
		const lab::Region r = ranged ? pour_rail.range.at(p) : lab::Region::None;
		return r == lab::Region::Green ? RAIL_GREEN : r == lab::Region::Yellow ? RAIL_YELLOW : r == lab::Region::Red ? RAIL_RED : otherwise;
	};
	const size_t pour_from = list.commands.size();
	const bool source_keeps_volume = lab_view.secret && lab_view.limits.hides(view.items[static_cast<size_t>(drag)].id, "volume"); // (Stage 1809)
	paint_bar(*pour, std::min(bar_ml, held), bar_ml <= 0.0 ? std::string("all") : text_of("%.0f mL left", bar_ml * pour->scale), region_tint(from0 - bar_ml, mark), GUIDE, bar_colours, bar_bed, -1, true, ranged ? &pour_rail : nullptr);
	press_scale(pour_from, FAINT_ALPHA, true);
	pour_said.target = bar_ml <= 0.0 ? std::string("to be left: none") : source_keeps_volume ? std::string("to be left: hidden") : text_of("to be left: %.0f mL", bar_ml * pour->scale);
	const std::optional<Bar> into = into_bar();
	if (!into) {
		return;
	}
	// (Stage 381; the user, 2026-12-09: "If the liquid will overflow, the target line should visually indicate so") past
	// its brim, the line at the brim in red, the bar's outline red, a warning over it and what spills; past its last
	// printed mark, amber (its marks will not read it)
	double over = 0.0;
	const bool spills = into_spills(over);
	const double expected = into_expected();
	const double top_mark = top_mark_ml(*into);
	const bool unmarked = !spills && top_mark > 0.0 && expected > top_mark + 1e-9;
	const uint32_t line = ranged ? region_tint(expected - into0, spills ? BAD : unmarked ? WARN : mark) : spills ? BAD : unmarked ? WARN : mark;
	const size_t into_from = list.commands.size();
	BarOpts into_opts; // (Stage 1809) what it gets is what the source gave: the target's "after" and beds tell it by difference
	into_opts.hides_mL = source_keeps_volume;
	paint_bar(*into, std::min(expected, into->capacity), spills ? text_of("%.0f mL over the brim", over) : unmarked ? text_of("%.0f mL after, past its mark", expected * into->scale) : text_of("%.0f mL after", expected * into->scale), line, spills ? BAD : GUIDE, into_colours, into_bed, -1, true, ranged ? &into_rail : nullptr, into_opts);
	press_scale(into_from, 0.0f, false);
	const bool into_hides = source_keeps_volume || (lab_view.secret && lab_view.limits.hides(view.items[static_cast<size_t>(into->item)].id, "volume")); // (Stage 1809)
	into_said.target = spills ? (into_hides ? std::string("the pour would spill") : text_of("the pour would spill %.0f mL", over)) : into_hides ? std::string("after the pour: hidden") : text_of("after the pour: %.0f mL", expected * into->scale);
	if (spills) {
		const float cx = into->left + 0.5f * BAR_W, top = into->top();
		polygon({ cx, top - 26, cx - 12, top - 5, cx + 12, top - 5 }, BAR_EDGE);
		polygon({ cx, top - 23, cx - 9.5f, top - 6.5f, cx + 9.5f, top - 6.5f }, BAD);
		text(cx - 2.5f, top - 9, "!", BAR_EDGE, 14);
	}
}

// (Stage 1678, S2c; GAME_SPEC §13.26) a bar's volumes as it draws them, from the foot: each layer's liquid over its bed (the liquid in the bed's
// gaps taken from the lowest layers up, what stands over it filling the rest to what it holds), and the bed's own
auto Ui::Impl::bar_volumes(const Bar &bar, std::vector<double> &layers, double &bed_ml) const -> void {
	const ItemView &v = view.items[static_cast<size_t>(bar.item)];
	layers.clear();
	if (!v.layers.empty()) {
		for (auto it = v.layers.rbegin(); it != v.layers.rend(); ++it) {
			layers.push_back(it->liquid_ml);
		}
	} else {
		layers.push_back(v.liquid_ml);
	}
	bed_ml = std::min(v.bed_ml(), v.held_ml());
	const double over_bed = std::max(v.held_ml() - bed_ml, 0.0);
	double gaps = std::max(bed_ml - (v.off_ml > 0.0 ? v.sediment_ml() : (1.0 - std::min(std::max(v.suspended, 0.0), 1.0)) * v.solid_ml), 0.0), liquids = 0.0;
	for (double &ml : layers) {
		const double in_gaps = std::min(std::max(ml, 0.0), gaps);
		ml = std::max(ml, 0.0) - in_gaps;
		gaps -= in_gaps;
		liquids += ml;
	}
	for (double &ml : layers) {
		ml = liquids > 0.0 ? ml * over_bed / liquids : 0.0;
	}
}

// the layers' column's slot edges, true mL from the foot: its foot, the bed's top, each liquid's top, then the brim (the air over
// the liquid, a slot unfilled, when there is room over it); `bed`: its first slot is the bed's, `air`: its last is the air's
auto Ui::Impl::bar_edges(const Bar &bar, bool *bed, bool *air) const -> std::vector<double> {
	std::vector<double> layers;
	double bed_ml = 0.0;
	bar_volumes(bar, layers, bed_ml);
	std::vector<double> edges{ 0.0 };
	double under = 0.0;
	if (bed_ml > 0.0) {
		under = bed_ml;
		edges.push_back(std::min(under, bar.capacity));
	}
	for (const double ml : layers) {
		under += ml;
		if (ml > 0.0) {
			edges.push_back(std::min(under, bar.capacity));
		}
	}
	const bool room = edges.back() < bar.capacity - 1e-9;
	if (room) {
		edges.push_back(bar.capacity);
	}
	if (bed != nullptr) {
		*bed = bed_ml > 0.0;
	}
	if (air != nullptr) {
		*air = room;
	}
	return edges;
}

// (Stage 1678) the scale a pointer reads by (see `frozen_scale`): the live one until a pour or a tap's fill begins, then as it was then
auto Ui::Impl::scale_edges(const Bar &bar, bool *bed, bool *air) const -> std::vector<double> {
	if (!pouring && tap_fill < 0) {
		frozen_scale.clear();
		return bar_edges(bar, bed, air);
	}
	auto at = frozen_scale.find(bar.item);
	if (at == frozen_scale.end()) {
		bool b = false, a = false;
		std::vector<double> e = bar_edges(bar, &b, &a);
		at = frozen_scale.emplace(bar.item, std::make_pair(std::move(e), std::make_pair(b, a))).first;
	}
	if (bed != nullptr) {
		*bed = at->second.second.first;
	}
	if (air != nullptr) {
		*air = at->second.second.second;
	}
	return at->second.first;
}

// the pointer over the layers' column (it and the half gap either side); a pour's pairs: the side of the centre line the pointer is on
// (the user's 2026-12-27 23:53Z "right of the bars' centre line"), kept by `side_follow`
auto Ui::Impl::pointer_on_layers(const Bar &bar) const -> bool {
	const float rx = bar.left + (BAR_W + bar.wide) + BAR_SIDE_GAP;
	if (tap_fill < 0 && drag >= 0 && pouring && (bar.item == drag || bar.item == pour_over)) { // (Stage 1685) a pour's pairs: the side of the centre line the pointer is on
		return pour_layers;
	}
	return pointer_screen_x >= rx - 0.5f * BAR_SIDE_GAP && pointer_screen_x <= rx + (BAR_W + bar.wide) + 0.5f * BAR_SIDE_GAP;
}

// the volume at a height on the layers' column, true mL: evenly spaced slots, a volume linear up each, to a whole share of it;
// `lock`: within a slot's third (15 px at most, LAYER_SNAP_PX) of a boundary the boundary itself ("a pour aimed at it stops exactly at it")
auto Ui::Impl::layers_ml_at(const Bar &bar, float y, bool lock) const -> double {
	const std::vector<double> edges = scale_edges(bar);
	const size_t slots = edges.size() - 1;
	const float slot_px = bar.px / static_cast<float>(std::max<size_t>(slots, 1));
	const float t = std::clamp((bar.foot - y) / slot_px, 0.0f, static_cast<float>(slots));
	const size_t k = static_cast<size_t>(std::lround(t));
	if (lock && std::fabs(t - static_cast<float>(k)) * slot_px <= std::min(LAYER_SNAP_PX, slot_px / 3.0f)) {
		return edges[std::min(k, slots)];
	}
	const size_t i = std::min(static_cast<size_t>(t), slots - 1);
	const double share = lock ? std::round((t - static_cast<float>(i)) * 100.0) / 100.0 : static_cast<double>(t - static_cast<float>(i));
	return edges[i] + share * (edges[i + 1] - edges[i]);
}

// what a volume is on the layers' column: the slot it lies in (a boundary belongs to the slot under it), its share up it, what it is
auto Ui::Impl::layers_share(const Bar &bar, double ml, size_t &slot, int &kind) const -> double {
	bool bed = false, air = false;
	const std::vector<double> edges = scale_edges(bar, &bed, &air);
	const size_t slots = edges.size() - 1;
	slot = 0;
	while (slot + 1 < slots && ml > edges[slot + 1] + 1e-9) {
		++slot;
	}
	kind = bed && slot == 0 ? 1 : air && slot + 1 == slots ? 2 : 0; // (0 a layer, 1 the bed, 2 the air)
	const double span = edges[slot + 1] - edges[slot];
	return span > 0.0 ? std::clamp((ml - edges[slot]) / span, 0.0, 1.0) : 0.0;
}

auto Ui::Impl::layers_y_of(const Bar &bar, double ml) const -> float {
	size_t slot = 0;
	int kind = 0;
	const double share = layers_share(bar, ml, slot, kind);
	const size_t slots = scale_edges(bar).size() - 1;
	return bar.foot - (static_cast<float>(slot) + static_cast<float>(share)) * bar.px / static_cast<float>(std::max<size_t>(slots, 1));
}

auto Ui::Impl::paint_bar(const Bar &bar, double target_ml, const std::string &says_in, uint32_t line, uint32_t frame, const std::vector<uint32_t> &colours, uint32_t bed, int outlined, bool driven, const RailSpec *rails, const BarOpts &opts) -> void {
	const ItemView &v = view.items[static_cast<size_t>(bar.item)];
	const glass::Vessel *g = bar.g;
	const double capacity = bar.capacity;
	// (Stage 1809, GAME_SPEC §13.10 secret) a bar writes no mL of what its own vessel holds where the bench keeps the volume, whoever asked
	// for it (the card's, the faint pair's, the pour's, the fill's); a caller may add a reason (the pour's target: its source keeps it)
	const bool bar_hides_mL = opts.hides_mL || (lab_view.secret && lab_view.limits.hides(v.id, "volume")); // (the caller's reason, and the own item's)
	const bool bar_tagged = opts.tagged;
	const bool faint_paint = opts.faint;
	// (Stage 1685; the user, 2026-12-28 07:46Z "when the pouring is in progression, the bars should be semi transparent ... maybe 25% opacity")
	// everything of a pour's bar but its target's line and words is drawn through `bar_veil` (eased between 1 and POUR_VEIL); the
	// commands from here to the end are scaled after, but the solid ranges
	const size_t cmd0 = list.commands.size();
	std::vector<std::pair<size_t, size_t>> solid;
	const auto solid_from = [&]() { return list.commands.size(); };
	const auto solid_to = [&](size_t begin) { solid.emplace_back(begin, list.commands.size()); };
	(void)cmd0;
	// (the user, 2026-12-09: "Only keep the bar outline and the liquid colors. The bar fill should be see through where
	// it's empty", and its text "white with a black outline") Nothing behind it: what is written is white edged in
	// black, what is marked edged in black, so each is read on the wall and on the bench alike
	const float left = bar.left, top = bar.top(), bw = bar.w();
	// (Stage 1665, the user) its writing always left of the mL column, as the screen's font has a text's width, near
	// enough: 0.58 of its size a character
	const float rx = left + bw + BAR_SIDE_GAP; // (Stage 1665) the layers' column, right of the mL column; the writing is out of the pair
	const auto out_x = [&](float off, const std::string &s, float size) {
		return std::max(VIEWED.x + 2.0f, left - off - (rails != nullptr || faint_paint ? RAIL_PAD : 0.0f) - 0.58f * size * static_cast<float>(s.size())); // (Stage 1736: a rail's room; Stage 1665, the user: every mL word left of the mL column)
	};
	const auto edged_text = [&](float x, float y, const std::string &s, uint32_t colour, float size) {
		for (int dx = -1; dx <= 1; ++dx) {
			for (int dy = -1; dy <= 1; ++dy) {
				if (dx != 0 || dy != 0) {
					text(x + static_cast<float>(dx), y + static_cast<float>(dy), s, BAR_EDGE, size);
				}
			}
		}
		text(x, y, s, colour, size);
	};
	const auto edged_line = [&](float x, float y, float w, uint32_t colour) {
		rect_fill(Rect{ x - 1, y - 1.5f, w + 2, 3 }, BAR_EDGE);
		rect_fill(Rect{ x, y - 0.5f, w, 1 }, colour);
	};
	// (Stage 779, inbox request 587, the user: "I like the pouring bar better ... make it look more aligned with the look of the
	// rest of the mockup") its outline the mockup's soft white, two pixels, its corners rounded as the cards' are; see-through
	// where it is empty, as the user asked of it (2026-12-09)
	const uint32_t frame_colour = bar_tagged ? BAR_FRAME_HOVER : frame == GUIDE ? BAR_FRAME_POUR : frame; // (Stage 1798: no card behind the hover bar: its outline dark)
	if (bar_tagged) { // (Stage 1798: no card behind the hover bar, but its columns are backed inside, so a neighbour's glass does not shine through as a layer)
		rect_fill(Rect{ left + 2.0f, top + 2.0f, bw - 4.0f, bar.px - 4.0f }, rgba(238, 241, 245, 225));
		rect_fill(Rect{ rx + 2.0f, top + 2.0f, bw - 4.0f, bar.px - 4.0f }, rgba(238, 241, 245, 225));
	}
	rounded_outline(Rect{ left, top, bw, bar.px }, frame_colour, 6.0f, 2.0f); // (first: what follows is the bar's own)
	rounded_outline(Rect{ rx, top, bw, bar.px }, frame_colour, 6.0f, 2.0f);
	// its liquid: its layers from the bottom (the view's are from the top), each its colour as the pass has it; (Stage 475, GAME_SPEC §13
	// To a mark) under them its bed as it stands, its gaps and all (`bar_volumes`)
	std::vector<double> layers;
	double bed_ml = 0.0;
	bar_volumes(bar, layers, bed_ml);
	struct Band {
		int k;
		float hi, lo;
		uint32_t colour;
		size_t slot; // its place in the layers' column from the bottom
	};
	std::vector<uint32_t> bound_colours; // (the colour of what ends at each bound)
	std::vector<Band> bands;
	double under = 0.0;
	std::vector<double> bounds; // (each layer's top: the boundaries between its liquids, and its surface)
	if (bed_ml > 0.0) {
		const float lo = bar.y_of(0.0), hi = bar.y_of(std::min(bed_ml, capacity));
		if (lo - hi > 0.0f) {
			rect_fill(Rect{ left + 1, hi, bw - 2, lo - hi }, bed);
		}
		under = bed_ml;
		bounds.push_back(std::min(under, capacity));
		bound_colours.push_back(bed);
	}
	for (size_t k = 0; k < layers.size(); ++k) {
		// (Stage 381) each layer its band's colour from the bottom; where the scene was made with a layer more or fewer
		// (a step's change since), the nearest band to its place from the bottom, never the top's for all of them
		const uint32_t colour = !colours.empty() ? colours[std::min(k, colours.size() - 1)] : 0xc8dcf0ffu;
		const float lo = bar.y_of(under), hi = bar.y_of(std::min(under + layers[k], capacity));
		if (lo - hi > 0.0f) {
			rect_fill(Rect{ left + 1, hi, bw - 2, lo - hi }, colour);
		}
		under += layers[k];
		if (layers[k] > 0.0) {
			bounds.push_back(std::min(under, capacity));
			bands.push_back(Band{ static_cast<int>(k), std::min(hi, lo), lo, colour, bounds.size() - 1 });
			bound_colours.push_back(colour);
		}
	}
	// (Stage 1658, the user's play of 2026-12-27, item 5d: "clear boundaries even between same-colour layers") a 1 px line of
	// the ink that contrasts with the two layers it divides between every two of them (and the bed and the liquid over it):
	// the layers' colours may be one, their boundary is not; the layer the pointer is on is outlined in the same ink
	const auto luma = [](uint32_t c) { return (0.299 * static_cast<double>(c >> 24) + 0.587 * static_cast<double>((c >> 16) & 0xff) + 0.114 * static_cast<double>((c >> 8) & 0xff)) / 255.0; };
	const auto ink_for = [&](uint32_t a, uint32_t b) { return 0.5 * (luma(a) + luma(b)) > 0.5 ? rgba(24, 28, 34, 230) : rgba(250, 250, 252, 230); };
	for (size_t k = 0; k + 1 < bounds.size(); ++k) {
		const float y = bar.y_of(bounds[k]);
		rect_fill(Rect{ left + 1, y - 0.5f, bw - 2, 1.0f }, ink_for(bound_colours[k], bound_colours[k + 1]));
	}
	// (Stage 1665, the user, 2026-12-27: "each bar to have two copies or sides, with a small gap ... the other has evenly spaced
	// layers") the right side: the bed, each layer and the air over them one slot each, all of one height, each filled to its
	// colour, a line between every two; `layer_y` is a volume's height on it
	std::vector<double> edges{ 0.0 };
	for (double b : bounds) {
		edges.push_back(b);
	}
	if (edges.back() < capacity - 1e-9) {
		edges.push_back(capacity); // (the air over the liquid: a slot unfilled)
	}
	// (Stage 1678) while a pour or a tap's fill runs, the pointer reads the layers' scale as it was at its start: the column is drawn by it
	// too (a layer poured away leaves its slot empty, the rest where they were), so the line, the wedges and the words agree with the slots
	const bool held_scale = driven && (pouring || tap_fill >= 0);
	bool held_air = false;
	const std::vector<double> held_edges = held_scale ? scale_edges(bar, nullptr, &held_air) : std::vector<double>();
	const bool hold = held_scale && held_edges.size() > 1;
	if (hold) {
		edges = held_edges;
	}
	const size_t slots = edges.size() - 1;
	const float slot_px = bar.px / static_cast<float>(std::max<size_t>(slots, 1));
	// (Stage 1678, SM1) the slots' edges, each a share of the bar's height from its foot: evenly spaced, and where a layer appears, vanishes
	// or merges (the count changes) eased over SLOT_EASE_S from where each was (an edge from the foot keeps its place, the brim's too)
	std::vector<float> frac(slots + 1);
	if (hold) {
		for (size_t i = 0; i <= slots; ++i) {
			frac[i] = static_cast<float>(i) / static_cast<float>(slots);
		}
		SlotEase &e = slot_ease[bar.item]; // (not eased while held; on its release the count's change eases from where it was drawn, its colours
		e.from = e.to = frac; // those the slots had when the hold began)
		e.n = slots + 1;
		e.ghost.clear();
		e.since = a11y_clock - SLOT_EASE_S;
		e.seen = a11y_clock;
	} else {
		SlotEase &e = slot_ease[bar.item];
		std::vector<float> want(slots + 1);
		for (size_t i = 0; i <= slots; ++i) {
			want[i] = static_cast<float>(i) / static_cast<float>(slots);
		}
		const auto shown = [&](const SlotEase &z) {
			std::vector<float> now(z.to.size());
			const float t = static_cast<float>(std::clamp((a11y_clock - z.since) / SLOT_EASE_S, 0.0, 1.0)), u = t * t * (3.0f - 2.0f * t);
			for (size_t i = 0; i < now.size(); ++i) {
				now[i] = z.from[i] + (z.to[i] - z.from[i]) * u;
			}
			return now;
		};
		if (e.to.empty() || a11y_clock - e.seen > 0.5 || a11y_clock < e.seen) {
			e.from = e.to = want; // (first seen, or not for a while: nothing eases)
			e.n = want.size();
			e.ghost.clear();
			e.since = a11y_clock - SLOT_EASE_S;
		} else if (e.n != want.size()) {
			std::vector<float> was = shown(e);
			was.resize(std::min(was.size(), e.n)); // (the padding of a collapse that has ended is no edge)
			if (was.size() < want.size()) {
				// (slots appear: each with no height, where the new layer lies among the old: at the first colour that differs, else on top)
				size_t at = 0;
				while (at < e.cols.size() && at < bound_colours.size() && e.cols[at] == bound_colours[at]) {
					++at;
				}
				was.insert(was.begin() + static_cast<std::ptrdiff_t>(std::min(at, was.size() - 1)), want.size() - was.size(), was[std::min(at, was.size() - 1)]);
			}
			const size_t n = std::max(was.size(), want.size());
			std::vector<float> start(n), stop(n);
			for (size_t i = 0; i < n; ++i) {
				start[i] = was[std::min(i, was.size() - 1)];
				stop[i] = i < want.size() ? want[i] : 1.0f; // (a slot poured away collapses into the brim, its colour with it)
			}
			e.ghost.clear();
			for (size_t i = bound_colours.size(); i < e.cols.size(); ++i) {
				e.ghost.push_back(e.cols[i]);
			}
			e.from = start;
			e.to = stop;
			e.n = want.size();
			e.since = a11y_clock;
		}
		if (a11y_clock - e.since >= SLOT_EASE_S) {
			e.ghost.clear();
		}
		e.cols = bound_colours;
		e.seen = a11y_clock;
		frac = shown(e);
	}
	const auto edge_y = [&](size_t i) { return bar.foot - frac[std::min(i, slots)] * bar.px; };
	// (Stage 1665) what each slot holds, from the foot, for the pointer to read as drawn: the bed's slot the lowest layer's, a layer's
	// slot its index in the view's layers (from the top; 0 for one liquid), the air's slot -1
	{
		std::vector<int> &held = slot_layers[bar.item];
		held.assign(slots, -1);
		slot_bed[bar.item] = false;
		const int count = static_cast<int>(layers.size());
		for (const Band &b : bands) {
			held[std::min(b.slot, slots - 1)] = v.layers.empty() ? 0 : count - 1 - b.k;
		}
		if (bed_ml > 0.0 && !held.empty()) {
			// (the bed's slot: the lowest layer with liquid, or the lowest layer when none; 0 for one liquid)
			int lowest = v.layers.empty() ? 0 : count - 1;
			for (size_t k = v.layers.size(); k-- > 0;) {
				if (v.layers[k].liquid_ml > 0.0) {
					lowest = static_cast<int>(k);
					break;
				}
			}
			held[0] = lowest;
			slot_bed[bar.item] = true;
		}
	}
	const auto layer_y = [&](double ml) {
		ml = std::clamp(ml, 0.0, capacity);
		size_t i = 0;
		while (i + 1 < slots && ml > edges[i + 1]) {
			++i;
		}
		const double span = edges[i + 1] - edges[i];
		const float f = span > 0.0 ? static_cast<float>(std::clamp((ml - edges[i]) / span, 0.0, 1.0)) : 0.0f;
		return edge_y(i) + (edge_y(i + 1) - edge_y(i)) * f;
	};
	// (held: each live layer is placed by its own volumes, from and to, on the held scale; a layer poured away leaves its slot
	// drained, one filled into the air fills up through it, as the line and the words read it)
	for (size_t i = 0; i < bound_colours.size() && (hold || i < slots); ++i) {
		if (hold) {
			const double lo = i > 0 && i - 1 < bounds.size() ? bounds[i - 1] : 0.0, hi = i < bounds.size() ? bounds[i] : lo;
			if (hi > lo) {
				rect_fill(Rect{ rx + 1, layer_y(hi), bw - 2, layer_y(lo) - layer_y(hi) }, bound_colours[i]);
			}
			continue;
		}
		rect_fill(Rect{ rx + 1, edge_y(i + 1), bw - 2, edge_y(i) - edge_y(i + 1) }, bound_colours[i]);
	}
	{ // (a layer poured away: its slot, in its own colour, shrinking into the liquid's top as the others reach their places)
		const SlotEase &ze = slot_ease[bar.item];
		const float t = static_cast<float>(std::clamp((a11y_clock - ze.since) / SLOT_EASE_S, 0.0, 1.0)), u = t * t * (3.0f - 2.0f * t);
		for (size_t gh = 0; !hold && gh < ze.ghost.size(); ++gh) {
			const size_t i = bound_colours.size() + gh;
			if (i + 1 < ze.from.size() && i < frac.size()) {
				const float height = (ze.from[i + 1] - ze.from[i]) * (1.0f - u) * bar.px;
				rect_fill(Rect{ rx + 1, edge_y(i) - height, bw - 2, height }, ze.ghost[gh]);
			}
		}
	}
	for (size_t i = 0; hold && i < bounds.size() && i < bound_colours.size(); ++i) { // (held: a line at every live layer's top)
		const uint32_t over = i + 1 < bound_colours.size() ? bound_colours[i + 1] : bound_colours[i];
		rect_fill(Rect{ rx + 1, layer_y(bounds[i]) - 0.5f, bw - 2, 1.0f }, ink_for(bound_colours[i], over));
	}
	for (size_t i = 0; !hold && i < bound_colours.size() && i + 1 < slots; ++i) { // (the top layer and the air over it included)
		const uint32_t over = i + 1 < bound_colours.size() ? bound_colours[i + 1] : bound_colours[i];
		rect_fill(Rect{ rx + 1, edge_y(i + 1) - 0.5f, bw - 2, 1.0f }, ink_for(bound_colours[i], over));
	}
	if (outlined >= 0 && v.layers.size() > 1) {
		const int want = static_cast<int>(v.layers.size()) - 1 - outlined;
		for (const Band &b : bands) {
			if (b.k == want && slot_px >= 2.0f) {
				outline(Rect{ rx + 2, edge_y(b.slot + 1) + 1, bw - 4, edge_y(b.slot) - edge_y(b.slot + 1) - 1 }, ink_for(b.colour, b.colour), 2.0f);
			}
		}
	}
	if (outlined >= 0 && v.layers.size() > 1) {
		const int want = static_cast<int>(v.layers.size()) - 1 - outlined; // (the view's layers are from the top, the bar's from the bottom)
		for (const Band &b : bands) {
			if (b.k == want && b.lo - b.hi >= 2.0f) {
				outline(Rect{ left + 2, b.hi + 1, bw - 4, b.lo - b.hi - 1 }, ink_for(b.colour, b.colour), 2.0f);
			}
		}
	}
	// the target: a level line across the bar, inside it (the user, 2026-12-09: "always horizontal ... on the bar, along
	// its width")
	// (Stage 1678, S2c; the user, 2026-12-27: "the target line follows the cursor's side: mL on the left, a percentage of the layer at that
	// height on the right") a bar a pointer drives words its target by the side the pointer is on; the line eased (SM1) from where it was
	// drawn when the pointer crossed to the other side, its two columns reading the one volume
	const bool pour_pair = driven && tap_fill < 0 && drag >= 0 && pouring && (bar.item == drag || bar.item == pour_over);
	// (Stage 1709, Judge) a pour's pair reads its side by the pointer's x alone, as its words and bar_target's column do: the pointer's height
	// above or under the pair is no crossing
	const bool right = driven && pointer_on_layers(bar) && (pour_pair || tap_fill >= 0 || (pointer_screen_y >= bar.top() - 1.0f && pointer_screen_y <= bar.foot + 1.0f)); // (a tap's fill is pressed on the tap, over the bar)
	float side_f = right ? 1.0f : 0.0f; // (Stage 1685) how far the target's words have eased to the layers' side
	if (driven) {
		BarCross &c = bar_cross[bar.item];
		const bool fresh_bar = a11y_clock - c.seen > 0.5 || a11y_clock < c.seen;
		if (fresh_bar) {
			c.side = right;
			c.since = a11y_clock - CROSS_EASE_S;
			c.shown = target_ml;
		} else if (c.side != right) {
			c.side = right;
			c.from = c.shown;
			c.since = a11y_clock;
		}
		const double t = std::clamp((a11y_clock - c.since) / CROSS_EASE_S, 0.0, 1.0), u = t * t * (3.0 - 2.0 * t);
		c.seen = a11y_clock;
		c.shown = t < 1.0 ? c.from + (target_ml - c.from) * u : target_ml;
		target_ml = c.shown;
		side_f = static_cast<float>(c.side ? u : 1.0 - u);
		// (Stage 1685, the review) a pour's pairs: the words stand on the pointer's side of the centre line whatever the pointer's height,
		// each pair's own, eased across on its own
		if (tap_fill < 0 && drag >= 0 && pouring && (bar.item == drag || bar.item == pour_over)) {
			const bool wr = pointer_on_layers(bar);
			if (fresh_bar) {
				c.wright = wr;
				c.wsince = a11y_clock - CROSS_EASE_S;
			} else if (c.wright != wr) {
				c.wright = wr;
				c.wsince = a11y_clock;
			}
			const double wt = std::clamp((a11y_clock - c.wsince) / CROSS_EASE_S, 0.0, 1.0), wu = wt * wt * (3.0 - 2.0 * wt);
			side_f = static_cast<float>(c.wright ? wu : 1.0 - wu);
		}
	}
	std::string says = says_in;
	if (bar_hides_mL && says != "hidden") { // (Stage 1809) "30 mL after" tells "after", "12 mL over the brim" tells "over the brim"
		const size_t at = says.find(" mL ");
		if (at != std::string::npos && at > 0 && std::all_of(says.begin(), says.begin() + static_cast<std::ptrdiff_t>(at), [](char ch) { return ch >= '0' && ch <= '9'; })) {
			says.erase(0, at + 4);
		}
	}
	// (Stage 1709) the words' unit agrees with their place: a percentage once they have eased to the layers' column's side (half way), mL before,
	// whatever the pointer's height (a pour's pair keeps its words on the pointer's side beyond the pair's height)
	const bool words_right = driven ? side_f >= 0.5f : right;
	if (words_right && says.find("over the brim") == std::string::npos) {
		size_t slot = 0;
		int kind = 0;
		const double share = layers_share(bar, target_ml, slot, kind);
		says = text_of("%.0f%% of ", std::round(100.0 * share)) + (kind == 1 ? "the bed" : kind == 2 ? "the air" : "the layer");
	}
	const float ty = bar.y_of(target_ml);
	const size_t line_from = solid_from();
	edged_line(left + 1, ty, bw - 2, line);
	edged_line(rx + 1, layer_y(target_ml), bw - 2, line); // (the same target on the layers' side)
	solid_to(line_from);
	// (Stage 1678, the user's play note 7: "a visible mark around any value where the target line will snap") a boundary between two
	// layers is where a pour's line locks: a small wedge each side of it on both columns, in the line's own edge and ink
	// (Stage 1685, the review of 1678) a wedge only where the line can lock: a fill's bar (a tap's, a standing vessel's) never goes below what
	// the vessel holds, so only the boundary at its top; a pour's bar anywhere in what it pours; the target bar's mL column at what a boundary
	// of the vessel in hand would leave (the stops `bar_target` reads), its layers' column at its own slots' edges that fall within the pour
	const bool fill_bar = tap_fill >= 0 || drag < 0, into_bar_role = !fill_bar && bar.item != drag;
	const double has = fill_bar && bar.item >= 0 && bar.item < static_cast<int>(view.items.size()) ? std::min(view.items[static_cast<size_t>(bar.item)].held_ml(), capacity) : 0.0;
	const double pour_most = !fill_bar && drag >= 0 && drag < static_cast<int>(view.items.size()) ? std::min(capacity, view.items[static_cast<size_t>(drag)].held_ml()) : 0.0;
	const double near_ml = capacity / BAR_PX; // (a pixel's worth: the scene's layers and the view's differ by a hundredth of a mL)
	const auto locks = [&](double ml_at, bool mL_column) { // (a volume on this bar, a lock on its layers' column)
		if (fill_bar) {
			return ml_at >= has - 1e-9;
		}
		if (into_bar_role) {
			const double left_ml = into0 + from0 - ml_at;
			return left_ml >= -1e-9 && left_ml <= pour_most + 1e-9;
		}
		// (the review) the pouring pair's mL column: where `bar_target` locks it, the boundaries between the layers it holds and its
		// surface; its layers' column locks at every slot's edge that is still within what the vessel holds (`bar_target` clamps to
		// `most`: once a layer has poured away, the edges above the surface are no stops)
		if (!mL_column) {
			return ml_at <= pour_most + near_ml;
		}
		if (std::fabs(ml_at - pour_most) < near_ml) {
			return true;
		}
		for (const double at : bar_layers()) {
			if (std::fabs(ml_at - at) < near_ml) {
				return true;
			}
		}
		return false;
	};
	std::vector<float> wedge_left, wedge_right;
	if (driven) {
		if (into_bar_role) {
			for (const double at : bar_layers()) {
				if (at > 0.0 && at < pour_most) {
					wedge_left.push_back(bar.y_of(into0 + from0 - at));
				}
			}
		} else {
			for (const double b : bounds) {
				if (locks(b, true)) {
					wedge_left.push_back(bar.y_of(b));
				}
			}
		}
		const size_t wedges_right = hold ? slots - (held_air ? 1 : 0) : bounds.size();
		for (size_t k = 0; k < wedges_right && k + 1 < edges.size(); ++k) {
			if (locks(edges[k + 1], false)) {
				wedge_right.push_back(edge_y(k + 1));
			}
		}
	}
	const size_t wedges_from = list.commands.size();
	for (int c = 0; driven && c < 2; ++c) {
		const float x0 = (c == 0 ? left : rx) + 1.0f, x1 = (c == 0 ? left : rx) + bw - 1.0f;
		for (const float y0 : c == 0 ? wedge_left : wedge_right) {
			polygon({ x0, y0 - 4.5f, x0 + 5.0f, y0, x0, y0 + 4.5f }, BAR_EDGE);
			polygon({ x1, y0 - 4.5f, x1 - 5.0f, y0, x1, y0 + 4.5f }, BAR_EDGE);
			polygon({ x0, y0 - 3.0f, x0 + 3.5f, y0, x0, y0 + 3.0f }, line);
			polygon({ x1, y0 - 3.0f, x1 - 3.5f, y0, x1, y0 + 3.0f }, line);
		}
	}
	bar_wedge_cmds = { wedges_from, list.commands.size() }; // (Stage 1745: the press eases these in from nothing too)
	// (the user, 2026-12-09) beyond its numbers: the target's volume, each boundary between its liquids and its surface,
	// and what it holds to its brim; each as its marks read it, the nearer to another left out (the target's first)
	struct Note {
		float y;
		std::string says;
		uint32_t colour;
	};
	std::vector<Note> notes;
	const auto note = [&](float y, const std::string &said, uint32_t colour) {
		for (const Note &n : notes) {
			if (std::fabs(n.y - y) < (bar_tagged ? 20.0f : 14.0f)) {
				return;
			}
		}
		notes.push_back(Note{ y, said, colour });
	};
	note(ty, says, line == BAD ? BAD : BAR_WRITING); // (its line says whether it waits)
	// (the user, 2026-12-09) its capacity as it is printed on it (250 on a 250 mL beaker), where its print has it
	if (g->nominal_ml > 0.0) {
		note(bar.y_of(g->nominal_ml / bar.scale), bar_tagged ? text_of("%g", g->nominal_ml) : text_of("max %g mL", g->nominal_ml), BAR_WRITING); // (Stage 1798: at the brim the figure alone)
	}
	for (auto it = bounds.rbegin(); it != bounds.rend() && !bar_hides_mL; ++it) {
		note(bar.y_of(*it), text_of("%.0f mL", *it * bar.scale), BAR_WRITING);
	}
	BarSaid &told = bar.item == drag ? pour_said : into_said; // (Stage 1231) as painted, for who reads the screen
	told.held = bar_hides_mL ? 0.0 : v.held_ml() * bar.scale;
	told.bounds.clear();
	for (size_t k = 0; !bar_hides_mL && k + 1 < bounds.size(); ++k) {
		told.bounds.push_back(bounds[k] * bar.scale);
	}
	// (Stage 1798, the user, 2026-12-31: "mL and max as tags inside the liquid ... no words on the left") on the hover bar the volumes at each boundary and the
	// brim's print are tags over the mL column at their height (the screen's tag look); the pour bars keep their words, as before
	for (const Note &n : notes) {
		const size_t note_from = solid_from();
		if (!bar_tagged && n.y != ty) {
			edged_line(left - 4, n.y, 4, BAR_WRITING); // (a stub out of the mL column, on its left: never over its numbers; Stage 1798: the pour bars keep their words, the hover bar's are tags)
		}
		if (bar_tagged) { // (the target line's own words too: a tag, none out on the left)
			const float fit = bw - 12.0f; // (a tag wider than the column's room is set smaller, never out of its box)
			const float at12 = static_cast<float>(lab::typeset::width(n.says, 12.0f, lab::typeset::Face::Bold));
			const int size = at12 > fit ? 10 : 12;
			const float tw = std::min(bw - 4.0f, (size == 12 ? at12 : at12 * 10.0f / 12.0f) + 8.0f);
			const Rect box{ left + 2.0f, n.y - 10.0f, tw, 20.0f }; // (in the mL column, over the liquid: as wide as its widest tag)
			inset_box(box);
			bold(box.x + 4.0f, n.y + 5.0f, n.says, INK, static_cast<float>(size));
			continue;
		}
		float wx = out_x(BAR_LABELS, n.says, 13), wy = n.y;
		if (n.y == ty && driven) { // (Stage 1685) the target's words stand on the pointer's side, eased across as the line is
			wx += (rx + bw + 8.0f + (rails != nullptr || faint_paint ? RAIL_PAD : 0.0f) - wx) * side_f; // (Stage 1736: out past the layers' rail and its drops)
			wy += (layer_y(target_ml) - ty) * side_f;
		}
		edged_text(wx, wy + 5, n.says, n.colour, 13);
		if (n.y == ty) {
			solid_to(note_from); // (the target's own words stay whole)
		}
	}
	// (the user, 2026-12-09: "The extra markers can hide the base markers") its own marks last, over all of the above
	// its marks, in its enamel, as printed: a plain line, a longer, the longest numbered (a vessel's volumes alone)
	const uint32_t ink = ink_colour(g->print.ink);
	if (bar.marked()) {
		const float px_apart = g->marks.size() > 1 ? std::fabs(bar.y_of(g->marks[1].ml) - bar.y_of(g->marks[0].ml)) : bar.px;
		for (const glass::Vessel::Mark &m : g->marks) {
			const float y = bar.y_of(m.ml / bar.scale);
			const float long_px = m.rank == 2 ? bw * 0.6f : m.rank == 1 ? bw * 0.42f : bw * 0.25f;
			if (m.rank == 0 && px_apart < 2.0f) {
				continue; // (lines closer than two pixels: the longer ones alone)
			}
			const bool under_tag = bar_tagged && std::any_of(notes.begin(), notes.end(), [&](const Note &n) { return std::fabs(n.y - y) < 11.0f; }); // (Stage 1798: no tick where a tag lies)
			if (!under_tag) {
				edged_line(left, y, long_px, ink);
			}
			if (m.label >= 0.0 && !bar_tagged) { // (Stage 1798: the hover bar has no figures beside it)
				const std::string number = text_of("%g", m.label);
				edged_text(out_x(5, number, 12), y + 4, number, BAR_WRITING, 12);
			}
		}
	}
	// (Stage 1736; the user, 2026-12-28 18:24Z and 18:29Z "I like rail option A") each column's rail on its outer side: the range the pour can
	// give, green within the target's mark, yellow past it, red where it spills, none where it cannot be; the ends of the green marked by a
	// drop and three drops. Each column maps its own volumes to heights (the mL column's by `y_of`, the layers' by `layer_y`).
	const size_t rails_from = list.commands.size();
	if (rails != nullptr && rails->range.any()) {
		const lab::PourRange &pr = rails->range;
		const auto level = [&](double p) { return rails->pours ? rails->base - p : rails->base + p; };
		std::vector<double> cuts{ pr.least };
		for (double c : { pr.green_end, pr.yellow_end }) {
			if (c > pr.least + 1e-12 && c < pr.most - 1e-12) {
				cuts.push_back(c);
			}
		}
		cuts.push_back(pr.most);
		const auto rail_of = [&](float x, float outer, const std::function<float(double)> &y_on) {
			for (size_t k = 0; k + 1 < cuts.size(); ++k) {
				const lab::Region reg = pr.at(0.5 * (cuts[k] + cuts[k + 1]));
				if (reg == lab::Region::None) {
					continue;
				}
				const double a = level(cuts[k]), b = level(cuts[k + 1]);
				float top = y_on(std::clamp(std::max(a, b), 0.0, capacity)), foot = y_on(std::clamp(std::min(a, b), 0.0, capacity));
				if (std::max(a, b) > capacity + 1e-9) {
					top -= RAIL_STUB; // (past its top: the red a fixed stub over the bar)
				}
				// (the colours meet at their boundary, a pixel between them centred on it)
				const float gap = k > 0 ? 1.0f : 0.0f, gap_end = k + 2 < cuts.size() ? 1.0f : 0.0f;
				const float up = rails->pours ? top + gap_end : top + gap, lower = rails->pours ? foot - gap : foot - gap_end;
				if (lower - up > 0.0f) {
					rect_fill(Rect{ x - 1, up - 1, RAIL_W + 2, lower - up + 2 }, rgba(30, 34, 40, 200));
					rect_fill(Rect{ x, up, RAIL_W, lower - up }, reg == lab::Region::Green ? RAIL_GREEN : reg == lab::Region::Yellow ? RAIL_YELLOW : RAIL_RED);
				}
			}
			if (!pr.green()) {
				return; // (no effective range: no icons)
			}
			// the least (one drop) and the most (three) at the green's ends, outside it; never over each other
			const float yl = y_on(std::clamp(level(pr.least), 0.0, capacity)), ym = y_on(std::clamp(level(pr.green_end), 0.0, capacity));
			const float dir_l = yl >= ym ? 1.0f : -1.0f; // (the least's icon on its own side of the green)
			const float cl = yl + dir_l * 6.0f, cm = ym - dir_l * 6.0f; // (never nearer than 12 px: the green's height and both offsets are on one side)
			// real drops, 11 px high, beside the rail on its outer side, level with the end they mark: one, and three side by side
			const auto drops = [&](float y, int n) {
				for (int i = 0; i < n; ++i) {
					const float cx = (outer < 0.0f ? x - 8.0f : x + RAIL_W + 8.0f) + outer * 9.0f * static_cast<float>(i);
					for (int pass = 0; pass < 2; ++pass) {
						const float e = pass == 0 ? 1.5f : 0.0f; // (edge first, the drop over it)
						polygon({ cx, y - 6.0f - e, cx - 3.6f - e, y + 1.0f, cx + 3.6f + e, y + 1.0f }, pass == 0 ? BAR_EDGE : rgba(236, 240, 246));
						circle(cx, y + 2.6f, 3.8f + e, pass == 0 ? BAR_EDGE : rgba(236, 240, 246));
					}
				}
			};
			drops(cl, 1);
			drops(cm, 3);
		};
		rail_of(left - 2.0f - RAIL_W, -1.0f, [&](double ml) { return bar.y_of(ml); });
		rail_of(rx + bw + 2.0f, 1.0f, [&](double ml) { return layer_y(ml); });
	}
	bar_rail_cmds = { rails_from, list.commands.size() }; // (Stage 1745: the press eases these in from nothing)
	bar_solid_cmds = solid; // (and these it leaves whole)
	// (Stage 1745) the faint pair: all of it, the line and the words too, at FAINT_ALPHA of its alpha, eased in
	if (faint_paint) { // (the target's line and words, "all", whole once eased in; the rest at FAINT_ALPHA)
		for (size_t k = cmd0; k < list.commands.size(); ++k) {
			const bool whole = std::any_of(solid.begin(), solid.end(), [&](const auto &r) { return k >= r.first && k < r.second; });
			DrawCommand &c = list.commands[k];
			c.color = (c.color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c.color & 0xffu) * (whole ? faint_level : FAINT_ALPHA * faint_level)));
		}
	}
	// (Stage 1685) the veil: where a pour runs, all of the bar but the solid ranges is drawn at the veil's share of its alpha
	// (Stage 1757) one veil per column: a command belongs to the mL column's side or the layers' by where it stands against the gap between them
	if ((driven || faint_paint) && tap_fill < 0 && (faint_paint || bar.item == drag || bar.item == pour_over)) {
		const float *veils = bar_veil[faint_paint || bar.item == drag ? 0 : 1]; // (Stage 1757: the faint pair easing out with nothing in the hand keeps its veil)
		const float split = rx - 0.5f * BAR_SIDE_GAP;
		for (size_t k = cmd0; k < list.commands.size(); ++k) {
			if (std::any_of(solid.begin(), solid.end(), [&](const auto &r) { return k >= r.first && k < r.second; })) {
				if (solid_lift < 1.0f) { // (pressed again as the last pair went: the line and words rise with the rest)
					DrawCommand &s = list.commands[k];
					s.color = (s.color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(s.color & 0xffu) * solid_lift));
				}
				continue;
			}
			DrawCommand &c = list.commands[k];
			float x = c.x;
			if (c.type == DrawCommand::Rect || c.type == DrawCommand::Outline || c.type == DrawCommand::Image) {
				x += 0.5f * c.w;
			} else if (c.type == DrawCommand::Line) {
				x = 0.5f * (c.x + c.w);
			} else if (c.type == DrawCommand::Polygon && c.count > 0) {
				x = list.points[static_cast<size_t>(c.first)];
			}
			const float veil = veils[x >= split ? 1 : 0];
			if (veil < 1.0f) {
				c.color = (c.color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c.color & 0xffu) * veil));
			}
		}
	}
}

auto Ui::Impl::paint_room_overlays() -> void {
	paint_areas(); // (Stage 360) the knobs' areas, under the items
	// the items, those in hand last
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (view.items[static_cast<size_t>(i)].kind == "tray" || i == drag || view.items[static_cast<size_t>(i)].place == "circuit" || hidden(i)) {
			continue;
		}
		paint_item(i, drawn(i));
		// what stands under a condenser's outlet is joined to it by a drip (Stage 59: a condenser's alone; a burette, a
		// pipette or a funnel delivers from its tip, in the mouth under it)
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.drains_to >= 0 && v.condenser) {
			const Rect a = rect(i), b = rect(v.drains_to);
			line(a.x + a.w + 26, a.y + a.h + 14, b.cx(), b.y, rgba(70, 120, 190, 200), 1);
		}
	}
	if (drag >= 0) {
		paint_item(drag, drawn(drag));
		paint_tip_mark(); // (Stage 474)
	}
	paint_focus_outline(); // (Stage 679, §13.1 In focus: what is chosen, by its own shape and what moves with it; Stage 1749: a pour panel's source too, with its turn)
	if (marquee && down) {
		outline(marquee_rect(), WALL_INK, 1);
	}
	paint_tubing(); // (Stage 97)
	paint_signals();
}

// (Stage 474, GAME_SPEC §13 `fill` at a height) an empty pipette's tip in a vessel's liquid: a line across the vessel
// at its height, and the height over its floor, mm (an overlay: flat)
auto Ui::Impl::paint_tip_mark() -> void {
	const Rect a = drawn(drag); // (in hand)
	const int target = tip_in(drag, a.cx(), a.y + a.h);
	const std::optional<double> at = tip_mm(drag, target, a.y + a.h);
	if (!at) {
		return;
	}
	const Rect b = rect(target);
	line(b.x - 6, a.y + a.h, b.x + b.w + 6, a.y + a.h, WALL_INK, 1);
	text(b.x + b.w + 10, a.y + a.h - 8, text_of("%.0f mm", *at), INK, 15);
}

auto Ui::Impl::paint_speed() -> void {
	const Rect r = speed_rect();
	const float mid = r.cy();
	rect_fill(Rect{ r.x, mid - 3, r.w, 6 }, BUTTON);
	for (int k = -6; k <= 6; ++k) {
		const float at = speed_x(chem::portable::pow(10.0, k));
		rect_fill(Rect{ at - 1, mid - (k == 0 ? 9.0f : 6.0f), 2, k == 0 ? 18.0f : 12.0f }, k == 0 ? INK : DIM);
	}
	const double most = lab_view.limits.speed_most; // (Stage 214) the open file's most: the track past it shut
	if (most < SPEED_MOST) {
		const float shut = speed_x(most);
		rect_fill(Rect{ shut, mid - 3, r.x + r.w - shut, 6 }, PANEL_FILL);
	}
	const float at = speed_x(speed_now());
	rect_fill(Rect{ at - 6, r.y + 2, 12, r.h - 4 }, paused ? DIM : BUTTON_ON);
	outline(Rect{ at - 6, r.y + 2, 12, r.h - 4 }, INK, 1);
	const std::string shown = speed_text(speed_now()) + (hand_working() && pouring && drag >= 0 ? "  (its pour: " + speed_text(clock_speed()) + ")" : hand_working() && speed_now() > 1.0 ? "  (hand: 1x)" : "") + // (Stage 1673: the one speed a hand's pour runs the lab at)
			(most < SPEED_MOST ? "  (" + speed_text(most) + " at most: the file's)" : "");
	text(r.x + 12, r.y + r.h + 14, shown, paused ? DIM : INK, 14); // (Stage 1918: in line with the buttons)
}

// (Stage 1220, GAME_SPEC §13.24) the person at the bench: their lungs' health and the room's air, each a bar that
// empties; where one is empty it says so (LabView::unsafe; the bench stops for it with the hood's stage). (Stage 1570,
// q1664 A) the person's four bars, each beside the piece of gear that guards it; the room's air in a pill apart
auto Ui::Impl::gear_worn(int k) const -> bool {
	return k >= 0 && std::find(view.worn.begin(), view.worn.end(), GEAR[k].piece) != view.worn.end();
}

auto Ui::Impl::part_left(int k) const -> double {
	switch (k) {
	case 0:
		return view.eyes;
	case 1:
		return view.body;
	case 2:
		return view.hands;
	default:
		return view.lungs;
	}
}

// (Stage 1957) the red warning pointed at (or clicked) is stopped by this piece, and it is not on: the burn law's own guards of heat
auto Ui::Impl::gear_warned(int k) const -> bool {
	if (k < 0 || gear_worn(k) || tags.lit.empty()) {
		return false;
	}
	const auto at = std::find_if(view.items.begin(), view.items.end(), [&](const ItemView &v) { return v.id == tags.lit; });
	const std::vector<std::string> by = burn::guards(tags.lit_hazard == 0 ? "heat" : "corrosive"); // (Stage 1952: each line its own hazard's)
	return at != view.items.end() && (tags.lit_hazard == 0 ? at->burns_bare : at->corrodes_bare) && std::find(by.begin(), by.end(), GEAR[k].piece) != by.end();
}

// a piece of gear, drawn: worn, solid with a tick; not worn, its outline (no glow). (Stage 1957: none is greyed, each can be worn)
// (Stage 1713) a goal that is not met, not lost, and has a term reading this piece worn (`worn`) that does not hold now
auto Ui::Impl::gear_pointed(int k) const -> bool {
	if (gear_worn(k)) {
		return false;
	}
	if (gear_warned(k)) {
		return true;
	}
	return std::any_of(view.goals.begin(), view.goals.end(), [&](const Goal &g) {
		return !g.met && !g.lost && std::any_of(g.terms.begin(), g.terms.end(), [&](const GoalTerm &t) {
			return t.quantity.what == "worn" && t.quantity.measure == GEAR[k].piece && !meets(t.comparison, 0.0, std::nullopt); // (asked worn: not holding with it off)
		});
	});
}
auto Ui::Impl::ease_gear_hint(double seconds) -> void {
	for (int k = 0; k < 4; ++k) { // 0.4 s each way, a straight ease of the level (the ring's alpha is its square-smoothed form)
		float &h = gear_hint[static_cast<size_t>(k)];
		const float step = static_cast<float>(std::clamp(seconds, 0.0, 0.05) / 0.4); // (clamped as the goal strip's is: a hitch does not put the ring up in one frame)
		h = gear_pointed(k) ? std::min(1.0f, h + step) : std::max(0.0f, h - step);
		float &w = gear_way[static_cast<size_t>(k)];
		w = gear_warned(k) ? std::min(1.0f, w + step) : std::max(0.0f, w - step);
	}
}
auto Ui::Impl::gear_hint_moving() const -> bool {
	if (a11y_clock < tags.told_until) { // (Stage 1957: a clicked warning is still to go)
		return true;
	}
	for (int k = 0; k < 4; ++k) {
		const float w = gear_way[static_cast<size_t>(k)];
		if (gear_warned(k) ? w < 1.0f : w > 0.0f) {
			return true;
		}
		const float h = gear_hint[static_cast<size_t>(k)];
		if (gear_pointed(k) ? h < 1.0f : h > 0.0f) { // (moving: its level is not yet its target)
			return true;
		}
	}
	return false;
}

// (Stage 1957) from the warning to the pill, under each piece that stops it: a thin red line and its arrow (the goal's pointer's look, Stage 1799)
auto Ui::Impl::paint_gear_way() -> void {
	const int was = room_paint;
	room_paint = 0; // (the screen's own pixels, as paint_rectangles')
	for (int k = 0; k < 4; ++k) {
		const float w = gear_way[static_cast<size_t>(k)];
		if (w <= 0.0f) {
			continue;
		}
		const float s = w * w * (3.0f - 2.0f * w);
		const uint32_t red = 0xc0262c00u | static_cast<uint32_t>(255.0f * s), on_card = (look_b::BAD_INK & 0xffffff00u) | static_cast<uint32_t>(255.0f * s);
		// slanted to the pill's foot, then up beside the piece's column to the piece itself: two stand in a column, and it names one.
		// Over the pill (drawn after it) in the white card's own red (look B, Stage 1941)
		const Rect r = gear_rect(k);
		const float tx = r.x - 10.0f, tip = r.x - 4.0f, edge = SAFETY_PILL.y + SAFETY_PILL.h, foot = edge + 6.0f, ty = r.cy();
		line(gear_way_x, gear_way_y, tx, foot, red, 2.0f);
		line(tx, foot, tx, edge, red, 2.0f);
		line(tx, edge, tx, ty, on_card, 2.0f);
		line(tip - 5.0f, ty - 4.0f, tip, ty, on_card, 2.0f);
		line(tip - 5.0f, ty + 4.0f, tip, ty, on_card, 2.0f);
		line(tx, ty, tip, ty, on_card, 2.0f);
	}
	room_paint = was;
}

auto Ui::Impl::paint_gear(int k) -> void {
	const Rect r = gear_rect(k);
	const bool worn = gear_worn(k); // (Stage 1957: every piece is out on every bench)
	const uint32_t ink = worn ? look_b::HEADING_INK : look_b::INK; // (Stage 1918, look B)
	const uint32_t hollow = worn ? look_b::HEADING : look_b::CARD;
	const float cx = r.cx(), cy = r.cy();
	// a stroke as a filled quad (the HUD's, not a line of the bench's)
	const auto stroke = [&](float x1, float y1, float x2, float y2, float w, uint32_t c) {
		const float dx = x2 - x1, dy = y2 - y1, len = std::max(std::sqrt(dx * dx + dy * dy), 1e-3f); // (sqrt is exact: IEEE)
		const float nx = -dy / len * w / 2, ny = dx / len * w / 2;
		polygon({ x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny }, c);
	};
	if (worn) {
		card(r, look_b::HEADING, look_b::corner_of(r.h), 0);
	}
	if (const float h = gear_hint[static_cast<size_t>(k)]; h > 0.0f) { // (Stage 1713) a goal asks this piece worn: a ring, eased
		const float s = h * h * (3.0f - 2.0f * h);
		outline(Rect{ r.x - 3, r.y - 3, r.w + 6, r.h + 6 }, (look_b::ROW_NEXT & 0xffffff00u) | static_cast<uint32_t>(255.0f * s), 3.0f);
	}
	switch (k) {
	case 0: // goggles: two lenses on a strap
		rect_fill(Rect{ r.x + 1, cy - 1, r.w - 2, 2 }, ink);
		circle(cx - 5, cy, 4.5f, ink);
		circle(cx + 5, cy, 4.5f, ink);
		if (!worn) {
			circle(cx - 5, cy, 3.0f, hollow);
			circle(cx + 5, cy, 3.0f, hollow);
		}
		break;
	case 1: // a lab coat: shoulders, a body, its front
		stroke(cx - 8, cy - 5, cx + 8, cy - 5, 2.0f, ink);
		stroke(cx - 8, cy - 5, cx - 6, cy + 8, 2.0f, ink);
		stroke(cx + 8, cy - 5, cx + 6, cy + 8, 2.0f, ink);
		stroke(cx - 6, cy + 8, cx + 6, cy + 8, 2.0f, ink);
		rect_fill(Rect{ cx - 0.5f, cy - 5, 1, 13 }, ink);
		break;
	case 2: // a glove: a palm and its thumb
		outline(Rect{ cx - 5, cy - 7, 10, 14 }, ink, 2.0f);
		stroke(cx - 5, cy, cx - 9, cy - 4, 2.0f, ink);
		break;
	default: // a gas mask: its face and its filter
		circle(cx, cy - 1, 7.0f, ink);
		circle(cx, cy - 1, 5.0f, hollow);
		rect_fill(Rect{ cx - 3, cy + 4, 6, 5 }, ink);
		break;
	}
	if (worn) { // its tick (colour is never alone)
		stroke(r.x + r.w - 8, r.y + 4, r.x + r.w - 5, r.y + 7, 2.0f, look_b::HEADING_INK);
		stroke(r.x + r.w - 5, r.y + 7, r.x + r.w - 1, r.y + 1, 2.0f, look_b::HEADING_INK);
	}
}

auto Ui::Impl::paint_safety() -> void {
	card(SAFETY_PILL, look_b::CARD, look_b::corner_of(SAFETY_PILL.h), 8); // (Stage 779) a pill of their own, as the clock's
	card(ROOM_PILL, look_b::CARD, look_b::corner_of(SAFETY_PILL.h), 8); // (Stage 1570) and the room's, apart
	const auto bar = [&](const Rect &r, double of, const std::string &label, double amber_under = lab::breath::law().warn_share, double red_under = lab::breath::law().danger_share) {
		rect_fill(r, look_b::LINE);
		const float wide = r.w * static_cast<float>(std::clamp(of, 0.0, 1.0));
		if (wide > 0.0f) {
			rect_fill(Rect{ r.x, r.y, wide, r.h }, of < red_under ? look_b::BAD_INK : of < amber_under ? look_b::ROW_NEXT : look_b::icon_colour(look_b::Property::Ph));
		}
		// (the user, inbox q1149) the line a bar is well above: at four fifths of it, green, drawn over the fill
		rect_fill(Rect{ r.x + 0.8f * r.w, r.y, 1.0f, r.h }, look_b::GOOD_INK);
		outline(r, look_b::INK_QUIET, 1);
		text(r.x + r.w + 6, r.y + r.h - 2, label, look_b::INK_QUIET, 13); // whose bar it is (the tree says it in words: ui_a11y)
	};
	// (the words are the tree's own: a11y's "not told" gap holds the screen to saying what it paints)
	for (int k = 0; k < 4; ++k) {
		paint_gear(k);
		bar(person_bar(k), part_left(k), GEAR[k].word);
	}
	bar(safety_bar(true), view.room_air, "air");
	bar(caution_rect(), view.caution, "caution", 0.995, 0.0); // (Stage 1874) amber while it is not full (to what its words round to), never red: no injury
	if (view.unsafe) { // where a bar is empty, said under them (the bench stops for it in the hood's stage)
		text(ROOM_PILL.x, SAFETY_PILL.y + SAFETY_PILL.h + 16,
			view.lungs <= 0.0 ? "your lungs' health is gone" : "the room's air is past what is safe to work in", look_b::BAD_INK, 14);
	}
	paint_gear_way(); // (Stage 1957: over the pill, whose card would hide where it ends)
}

// (Stage 1570) a click on a piece: worn, taken off; else worn. On every bench (Stage 1957)
auto Ui::Impl::gear_press(float x, float y) -> bool {
	for (int k = 0; k < 4; ++k) {
		if (!gear_rect(k).has(x, y)) {
			continue;
		}
		std::string why;
		const char *verb = gear_worn(k) ? "take_off" : "wear";
		const std::string c = std::string(R"({"do": ")") + verb + R"(", "gear": ")" + GEAR[k].piece + "\"}";
		if (!lab->command(c, why)) {
			message = why;
		} else if (commands_seen) {
			commands_seen->insert(verb); // (Stage 1615) a command the hand gave, told as the others (Stage 1438)
		}
		refresh();
		return true;
	}
	return false;
}

// (Stage 1559, GAME_SPEC §13.24 "A marked place on the bench") a mark's letter: the author's words (its label), a dark
// chip in the middle of its square at the screen's own size at every zoom, the same whatever stands there
auto Ui::Impl::mark_chip(int i) const -> Rect {
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const Rect r = drawn(i);
	float x = r.cx(), y = r.cy();
	to_screen(x, y);
	const float w = std::max(MARK_CHIP_H, 10.0f * static_cast<float>(v.label.size()) + 12.0f);
	return Rect{ x - 0.5f * w, y - 0.5f * MARK_CHIP_H, w, MARK_CHIP_H };
}

// (Stage 1799) the rectangles of the marks: painted FIRST, under the vessels, their tags, the labels and the cards
auto Ui::Impl::paint_rectangles() -> void {
	const int was = room_paint;
	room_paint = 0;
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "mark" || v.place != "bench" || v.label.empty() || !(v.w > 1 || v.h > 1)) {
			continue;
		}
		{ // a dashed outline in its goal's colour, its name a label at its foot
			uint32_t colour = 0x8a8a8affu;
			for (const Goal &g : view.goals) {
				colour = g.sort.place == v.id ? goal_colour(g) : colour; // (Stage 1825)
				for (const GoalTerm &t : g.terms) {
					if (t.quantity.what == "on_mark" && t.quantity.measure == v.id) {
						colour = goal_colour(g);
					}
				}
			}
			const Rect d = drawn(static_cast<int>(i));
			float x0 = d.x, y0 = d.y, x1 = d.x + d.w, y1 = d.y + d.h;
			to_screen(x0, y0);
			to_screen(x1, y1);
			const auto dashed = [&](float ax, float ay, float bx, float by) {
				const float len = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay)), dx = (bx - ax) / len, dy = (by - ay) / len;
				for (float s = 0.0f; s < len; s += 16.0f) {
					const float e = std::min(s + 9.0f, len);
					line(ax + dx * s, ay + dy * s, ax + dx * e, ay + dy * e, colour, 3.0f);
				}
			};
			dashed(x0, y0, x1, y0);
			dashed(x1, y0, x1, y1);
			dashed(x1, y1, x0, y1);
			dashed(x0, y1, x0, y0);
			continue;
		}
	}
	{ // (Stage 1850) the goals of the level stand on a rectangle round the grid, dashed in their colour as the other rectangles are (the first goal not met, else the first)
		const Goal *first = nullptr;
		for (const GoalPlate &p : goal_plates()) {
			if (p.kind == GoalPlate::Grid && (first == nullptr || (first->met && !p.g->met))) {
				first = p.g;
			}
		}
		if (first != nullptr) {
			const Rect d = goal_grid_rect();
			const uint32_t colour = faded(goal_colour(*first), goal_strip_alpha);
			const auto dashed = [&](float ax, float ay, float bx, float by) {
				const float len = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
				if (len <= 0.0f) {
					return;
				}
				const float dx = (bx - ax) / len, dy = (by - ay) / len;
				for (float s = 0.0f; s < len; s += 16.0f) {
					const float e = std::min(s + 9.0f, len);
					line(ax + dx * s, ay + dy * s, ax + dx * e, ay + dy * e, colour, 3.0f);
				}
			};
			dashed(d.x, d.y, d.x + d.w, d.y);
			dashed(d.x + d.w, d.y, d.x + d.w, d.y + d.h);
			dashed(d.x + d.w, d.y + d.h, d.x, d.y + d.h);
			dashed(d.x, d.y + d.h, d.x, d.y);
		}
	}
	room_paint = was;
}

auto Ui::Impl::paint_marks() -> void {
	const int was = room_paint;
	room_paint = 0;
	for (size_t i = 0; i < view.items.size(); ++i) {
		const ItemView &v = view.items[i];
		if (v.kind != "mark" || v.place != "bench" || v.label.empty()) {
			continue;
		}
		if (v.w > 1 || v.h > 1) { // (Stage 1799) a rectangle: painted first (paint_rectangles)
			continue;
		}
		const Rect c = mark_chip(static_cast<int>(i));
		card(c, BACKGROUND, 6.0f);
		text(c.x + 6.0f, c.y + c.h - 6.0f, v.label, INK, 16);
	}
	room_paint = was;
}

auto Ui::Impl::paint_screen_own() -> void {
	// (Stage 779) the clock's menu, a card in its own space (onto the screen under the clock's pill while it is open)
	const size_t own_from = list.commands.size();
	card(MENU_CARD, BACKGROUND, CARD_RADIUS, static_cast<int>(CARD_SHADOW));
	if (author.on) {
		paint_author(); // (Stage 220) the author's bar in the clock's place: the clock is held
	} else {
		button(pause_rect(), paused ? "play" : "pause", paused);
		paint_speed();
		button(check_rect(), check_every_step ? "check every step: on" : "check every step: off", check_every_step);
		button(reset_rect(), "reset");
		paint_safety(); // (Stage 1220) the person's two bars
	}
	if (rec.on) {
		paint_recorder_bar(); // (Stage 234) recording a tutorial: its bar after the notebook's
	}
	// (Stage 290) the view's buttons in its corner, its scale beside them
	const size_t view_from = list.commands.size();
	if (view_button_shown()) {
		button(view_rect(), "whole", false, 15); // back to all of the bench (Stage 42)
	}
	if (fit_button_shown()) {
		button(fit_rect(), "fit", false, 15); // to what is placed, close (Stage 1669: fit_view)
	}
	paint_shadow(); // (Stage 300) a pair's toggle, in the room's other corner
	if (view_button_shown() || fit_button_shown()) {
		text((fit_button_shown() ? fit_rect().x : view_rect().x) - 46, view_rect().y + 20, text_of("%.1fx", vw.scale), INK, 14);
	}
	look_b_from(view_from); // (Stage 1918) white words on the wall could not be read
	// where the frame's budget holds the clock back (Stage 36): the speed it keeps (Stage 251: not while a tutorial holds
	// the clock, whose speed is none: it read "keeping 1/infkx"; Stage 779: in the clock's menu, under its speed)
	if (budget_ms > 0.0 && !paused && !held() && achieved < 0.9 * clock_speed()) {
		text(SPEED_TRACK.x + 180, SPEED_TRACK.y + SPEED_TRACK.h + 14, "keeping " + speed_text(achieved), WARN, 14);
	}
	paint_marks(); // (Stage 1559) each mark's letter, on its square
	paint_sorted(); // (Stage 1825)
	paint_labels(); // (Stage 1245) over the room, under every panel
	if (!pour_bar()) { // (Stage 1736: the signs give way while a pour's bars stand: their words need the room)
		paint_signs(); // (Stage 1367) each vessel's reaction signs, beside its top-right corner
	}
	paint_goal_strip(); // (Stage 1513) the bench's handed-in goals, in the room's top-left corner
	paint_held_back(); // (Stage 1663) what the lab held back of a command it took, above the bench, over the room
	paint_booknotes(); // (Stage 679) over the room, under every panel opened by a press
	if (!opened.empty()) {
		paint_circuit();
	}
	card(READOUT, BACKGROUND, CARD_RADIUS, static_cast<int>(CARD_SHADOW)); // (Stage 679: the details open over the room; Stage 779: a card)
	if (tutorial) {
		paint_tutorial();
	}
	paint_readout();
	paint_notices();
	paint_scan(); // (Stage 546)
	paint_notebook();
	paint_tables_panel(); // (Stage 1712) the tables' tab's panel, its buttons; its body under them
	paint_reference_tab(); // (Stage 1649) the compendium's body in the rectangle the screen gave it, if it did
	paint_debug();
	if (chips_shown() && !pour_bar()) { // (Stage 1736: not under a pour's bars: the words by them need the room)
		paint_panel(); // (Stage 738: pinned, or the hovered pair's)
	}
	if (!pour_bar()) { // (Stage 1736: the hazard icons give way while a pour's bars stand: their words need the room)
		paint_label_ring(); // (Stage 1246)
	}
	if (pouring && chip_from_ml >= 0.0 && drag >= 0 && pour_over >= 0) {
		// (Stage 738) a chip held: what has gone, counted as it goes
		const Rect r = rect(pour_over);
		text(r.x, r.y - 12, text_of("%.1f mL poured", std::max(0.0, chip_from_ml - view.items[static_cast<size_t>(drag)].liquid_ml)), INK, 16);
	}
	if (draft.edit != Draft::None) {
		paint_editor();
	}
	paint_help(); // (Stage 1171) a puzzle's help, a section's summary
	paint_next(); // (Stage 1670) a solved puzzle's way on, over the card's blank tab row where it is pinned open
	paint_menu();
	if (tutorial && !menu) {
		// (Stage 1773, the review) the hover cards stand over a lesson's arrows and frames and under the panels: the guide's commands
		// are put in before the cards (drawn once, their fades would darken twice); the tables' panel range moves with them
		const size_t guide_from = list.commands.size();
		paint_guide();
		const size_t guide_to = list.commands.size();
		if (!notebook_open && draft.edit == Draft::None && focus_cards_from < focus_cards_to && focus_cards_to <= guide_from && guide_from < guide_to) { // (a frame round a part of the notebook or of an open editor stays over its panel, as on main)
			const auto first = list.commands.begin() + static_cast<std::ptrdiff_t>(focus_cards_from);
			std::rotate(first, list.commands.begin() + static_cast<std::ptrdiff_t>(guide_from), list.commands.begin() + static_cast<std::ptrdiff_t>(guide_to));
			if (static_cast<size_t>(list.panel_first) >= focus_cards_from) {
				list.panel_first += static_cast<int32_t>(guide_to - guide_from);
				list.panel_end += static_cast<int32_t>(guide_to - guide_from);
			}
		}
	}
	paint_replay(); // (Stage 200) a replay's bar and hand, over all
	paint_keep(); // and the closing question over that
	look_b_from(own_from, &MENU_CARD); // (Stage 1918) the clock's menu, by whoever painted its buttons
}

auto Ui::Impl::signal_rect(std::string_view what, Rect &out) const -> bool {
	const auto number = [](std::string_view t) { return std::atoi(std::string(t).c_str()); };
	const auto after = [&](std::string_view prefix, std::string_view &rest) {
		if (what.substr(0, prefix.size()) != prefix) {
			return false;
		}
		rest = what.substr(prefix.size());
		return true;
	};
	const auto found = [&](const Rect &r) {
		out = r;
		return true;
	};
	std::string_view rest;
	if (what == "pourbar" || what == "pourbar:target" || after("pourbar:mark@", rest) || what == "intobar" || what == "intobar:target" || what == "intobar:spill" ||
			after("intobar:mark@", rest) || what == "pourbar:bed" || what == "intobar:bed") {
		// (Stage 345) a hand's pour bar: the bar; its target's line; a mark, by the volume printed on it; (Stage 381) and
		// the target bar's, and its warning where the pour would spill; (Stage 475) either's bed, as it stands
		const bool into = what.substr(0, 7) == "intobar";
		const std::optional<Bar> bar = into ? into_bar() : pour_bar();
		if (!bar) {
			return false;
		}
		if (what == "pourbar" || what == "intobar") {
			return found(bar->box());
		}
		if (what == "pourbar:target") {
			return found(Rect{ bar->left + 1, bar_target_y() - 1, BAR_W - 2, 2 });
		}
		if (what == "intobar:target") {
			return found(Rect{ bar->left + 1, into_target_y() - 1, BAR_W - 2, 2 });
		}
		if (what == "pourbar:bed" || what == "intobar:bed") {
			const ItemView &v = view.items[static_cast<size_t>(bar->item)];
			const double bed = std::min(std::min(v.bed_ml(), v.held_ml()), bar->capacity);
			const float lo = bar->y_of(0.0), hi = bar->y_of(bed);
			return bed > 0.0 && found(Rect{ bar->left + 1, hi, BAR_W - 2, lo - hi });
		}
		if (what == "intobar:spill") {
			double over = 0.0;
			return into_spills(over) && found(Rect{ bar->left + 0.5f * BAR_W - 12, bar->top() - 26, 24, 21 });
		}
		const double printed = std::atof(std::string(rest).c_str());
		for (size_t k = 0; bar->marked() && k < bar->g->marks.size(); ++k) {
			if (std::fabs(bar->g->marks[k].ml - printed) < 1e-9) {
				const float y = bar->y_of(bar->g->marks[k].ml / bar->scale);
				return found(Rect{ bar->left, y - 1, BAR_W, 2 });
			}
		}
		return false;
	}
	if (after("drawer:", rest)) { // (Stage 241) a part's box in the cabinet (named for the drawer it was in)
		for (int k = 0; k < DRAWN_KINDS; ++k) {
			if (rest == DRAWN[k]) {
				const std::optional<Rect> box = drawn_box(k);
				return box && found(*box);
			}
		}
		return false;
	}
	if (after("port:", rest)) {
		Rect r;
		return port_rect(item_index(std::string(rest)), r) && found(r);
	}
	if (after("sense:", rest)) {
		Rect r;
		return sense_rect(item_index(std::string(rest)), r) && found(r);
	}
	if (after("outlet:", rest)) {
		Rect r;
		return outlet_rect(item_index(std::string(rest)), r) && found(r);
	}
	if (what.substr(0, 5) == "part:") {
		for (const auto &[name, r] : part_buttons()) {
			if (name == what) {
				return found(r);
			}
		}
		return false;
	}
	if (after("choose:", rest)) {
		return draft.edit == Draft::Choose && (rest == "wire" || rest == "reset") && found(choose_rect(rest == "wire" ? 0 : 1));
	}
	if (after("slot:", rest)) {
		const int k = number(rest);
		return k >= 1 && k <= storage_count() && found(slot_rect(k));
	}
	if (after("tubing-point:", rest)) { // (Stage 97) a place of the bench's plane, cm: "x,z"
		const size_t comma = rest.find(',');
		if (comma == std::string_view::npos) {
			return false;
		}
		const double cx = std::atof(std::string(rest.substr(0, comma)).c_str()), cz = std::atof(std::string(rest.substr(comma + 1)).c_str());
		return found(Rect{ bench_px_x(cx) - 1, bench_px_y(cz) - 1, 2, 2 });
	}
	if (after("tubing:", rest)) { // its button; a laid one, at the middle of its stretch between vessels; a chosen one's "take off"
		if (rest == "new") {
			const std::optional<Rect> box = tubing_button();
			return box && found(*box);
		}
		const size_t colon = rest.find(':');
		const std::string_view name = rest.substr(0, colon);
		if (colon != std::string_view::npos) {
			return rest.substr(colon + 1) == "off" && tubing_chosen == name && found(tubing_menu);
		}
		for (const TubingView &t : view.tubings) {
			if (t.id != name) {
				continue;
			}
			std::vector<tubing::Point> points;
			for (const std::array<double, 2> &p : t.path) {
				points.push_back(tubing::Point{ p[0], p[1] });
			}
			const chem::Path path = tubing::plane_path(points, 0.1 * t.bend_mm);
			const double begins = t.a.item >= 0 ? t.a.rim_cm : 0.0, ends = t.length_cm - (t.b.item >= 0 ? t.b.rim_cm : 0.0);
			const chem::Point3 at = path.point(0.005 * (begins + ends));
			return path.good() && found(Rect{ bench_px_x(at.x * 100.0) - 1, bench_px_y(at.z * 100.0) - 1, 2, 2 });
		}
		return false;
	}
	if (after("goal:", rest)) {
		const int k = number(rest);
		const Goal *g = k >= 1 && k <= storage_count() ? goal_of(k) : nullptr;
		return k >= 1 && k <= storage_count() && draft.edit == Draft::None && (g == nullptr || !g->game || author_goals()) && found(goal_button(k));
	}
	if (draft.edit == Draft::Goal && after("edit:", rest)) {
		if (pick_row >= 0) {
			const std::vector<std::string> all = goal_quantities(lab_table());
			for (int i = 0; rest.substr(0, 5) == "pick:" && i < static_cast<int>(all.size()); ++i) {
				if (rest.substr(5) == all[static_cast<size_t>(i)]) {
					return found(goal_pick(i));
				}
			}
			return false;
		}
		if (rest == "name") {
			return found(goal_name_field());
		}
		if (rest == "remove") {
			return draft.existing && found(goal_remove());
		}
		if (rest == "set") {
			return found(edit_done());
		}
		if (rest == "cancel") {
			return found(edit_cancel());
		}
		if (rest == "term:add") {
			return draft.terms.size() < 3 && found(term_add());
		}
		if (rest.substr(0, 5) == "term:") {
			const std::string_view more = rest.substr(5);
			const int r = number(more);
			const size_t colon = more.find(':');
			if (r < 0 || r >= static_cast<int>(draft.terms.size()) || colon == std::string_view::npos) {
				return false;
			}
			const std::string_view field_name = more.substr(colon + 1);
			return field_name == "what"		? found(term_what(r))
					: field_name == "measure" ? goal_species(r) && found(term_measure(r))
					: field_name == "compare" ? found(term_compare(r))
					: field_name == "value"	? found(term_value(r))
					: field_name == "remove"	? draft.terms.size() > 1 && found(term_remove(r))
											: false;
		}
		return false;
	}
	if (!after("edit:", rest) || draft.edit == Draft::None || draft.edit == Draft::Choose) {
		return false;
	}
	if (rest == "cancel") {
		return found(edit_cancel());
	}
	if (rest == "set") {
		return found(edit_done());
	}
	std::string_view more;
	const auto sub = [&](std::string_view prefix) {
		if (rest.substr(0, prefix.size()) != prefix) {
			return false;
		}
		more = rest.substr(prefix.size());
		return true;
	};
	if (draft.edit == Draft::Notice || draft.edit == Draft::Writer) {
		if ((draft.edit == Draft::Writer && rest == "says") || (draft.edit == Draft::Notice && rest == "contains")) {
			return found(says_field());
		}
		if (draft.edit == Draft::Notice && rest == "seconds") {
			return found(hold_field());
		}
		for (int k = 0; draft.edit == Draft::Writer && sub("writes:") && k < 3; ++k) {
			if (more == lab::writes_name(k)) {
				return found(writes_rect(k));
			}
		}
		for (int k = 0; sub("level:") && k < 4; ++k) {
			if (more == level_name(static_cast<lab::Notice::Level>(k))) {
				return found(level_rect(k));
			}
		}
		if (sub("item:")) {
			if (more == (draft.edit == Draft::Writer ? "itself" : "any")) {
				return found(edit_item(0));
			}
			const std::vector<std::string> items = about_list();
			for (int k = 0; k < static_cast<int>(items.size()); ++k) {
				if (items[static_cast<size_t>(k)] == more) {
					return found(edit_item(k + 1));
				}
			}
		}
		return false;
	}
	if (sensing_edit()) {
		if (sub("kind:")) {
			const std::vector<QuantityKind> kinds = kinds_now();
			for (int k = 0; k < static_cast<int>(kinds.size()); ++k) {
				if (more == kind_name(kinds[static_cast<size_t>(k)])) {
					return found(kind_rect(k));
				}
			}
			return false;
		}
		if (sub(material() ? "material:" : "quantity:")) {
			const std::vector<std::string> choices = choices_now();
			for (int i = 0; i < static_cast<int>(choices.size()); ++i) {
				if (more == choices[static_cast<size_t>(i)]) {
					return found(choice_at(i));
				}
			}
			return false;
		}
		if (sub("measure:")) {
			const std::vector<std::string> measures = measures_now();
			for (int k = 0; k < static_cast<int>(measures.size()); ++k) {
				if (more == measures[static_cast<size_t>(k)]) {
					return found(measure_at(k));
				}
			}
			return false;
		}
		if (!quantity_chosen()) {
			return false;
		}
		if (sub("speed:")) {
			for (int k = 0; draft.edit == Draft::Controller && k < 3; ++k) {
				if (more == SPEEDS_NAMED[k]) {
					return found(pace_rect(k));
				}
			}
			return false;
		}
		if (sub("compare:")) {
			for (int k = 0; draft.edit == Draft::Monitor && k < 7; ++k) {
				if (more == OP_KEYS[k]) {
					return found(edit_compare(k));
				}
			}
			return false;
		}
		if (sub("value:")) {
			const int f = number(more);
			return f >= 0 && f < value_fields() && found(edit_field(f));
		}
		if (sub("nudge:")) {
			const int k = number(more);
			return k != 0 && k >= -3 && k <= 3 && found(edit_nudge(k));
		}
		return false;
	}
	if (draft.edit == Draft::Timer) {
		if (rest == "value") {
			return found(preset_field());
		}
		if (sub("nudge:")) {
			const int k = number(more);
			return k != 0 && k >= -3 && k <= 3 && found(preset_nudge(k));
		}
		return false;
	}
	// a rig: edit:form:<onoff|change>, edit:<on|off|change>:<stir|stop|reset|leave|value|nudge:k>
	if (rest == "form:onoff" || rest == "form:change") {
		return found(form_button(rest == "form:change" ? 1 : 0));
	}
	const size_t colon = rest.find(':');
	if (colon == std::string_view::npos) {
		return false;
	}
	int side = -1;
	for (int k = 0; k < 3; ++k) {
		side = rest.substr(0, colon) == SIDES[k] ? k : side;
	}
	const std::vector<int> open_sides = sides();
	if (side < 0 || std::find(open_sides.begin(), open_sides.end(), side) == open_sides.end()) {
		return false;
	}
	const std::string_view choice = rest.substr(colon + 1);
	const auto options = choices();
	for (int k = 0; k < static_cast<int>(options.size()); ++k) {
		if (choice == options[static_cast<size_t>(k)].first) {
			return found(choice_rect(side, k));
		}
	}
	if (draft.control == "valve" && choice == "value") {
		return found(percent_field(side));
	}
	if (draft.control == "valve" && choice.substr(0, 6) == "nudge:") {
		const int k = number(choice.substr(6));
		return (k == -2 || k == -1 || k == 1 || k == 2) && found(percent_nudge(side, k));
	}
	return false;
}

auto Ui::Impl::paint_tutorial() -> void {
	const TutorialView &t = tutorial->view();
	rect_fill(TUTOR, PANEL_FILL);
	outline(TUTOR, GRID, 1);
	const float x = TUTOR.x + 18, right = TUTOR.x + TUTOR.w - 18;
	if (!puzzle_shown()) { // (Stage 1171: a puzzle's steps are free, with no switch)
		button(strict_rect(), strict ? "strict: on" : "strict: off (free)", strict, 15);
	}
	float y = TUTOR.y + 56;
	const auto lines = [&](const std::string &s, size_t width, uint32_t color, float size, float gap) {
		for (const std::string &l : wrapped(s, width)) {
			text(x, y, l, color, size);
			y += size + gap;
		}
	};
	text(x, y, t.part, DIM, 15);
	const int shown_step = t.step < t.steps ? t.step + 1 : t.steps;
	text(right - 110, y, text_of("step %.0f of %.0f", shown_step, t.steps), DIM, 15);
	text(x, TUTOR.y + 30, strictly() ? "Only what the step asks is taken" : "Free: anything is taken; the outline points", DIM, 13);
	y += 12;
	const float bar = right - x;
	rect_fill(Rect{ x, y, bar, 6 }, BUTTON);
	rect_fill(Rect{ x, y, bar * static_cast<float>(t.step) / static_cast<float>(t.steps > 0 ? t.steps : 1), 6 }, t.state == TutorialView::Failed ? BAD : GOOD);
	y += 40;
	if (t.state == TutorialView::Failed) {
		text(x, y, "This run cannot be completed", BAD, 22);
		y += 36;
		lines(t.failure, 44, INK, 17, 8);
		return;
	}
	if (t.state == TutorialView::Complete) {
		text(x, y, "Tutorial complete", GOOD, 24);
		y += 36;
		lines("Everything was made and handed in. What was measured:", 50, INK, 16, 7);
		y += 4;
		for (const std::string &r : t.results) {
			lines(r, 54, DIM, 15, 6);
		}
		y += 10;
	} else {
		lines(t.title, 40, INK, 22, 10);
		paint_lesson(t.text_marked, t.text, 46, x, y, right - x, INK, 17, 7); // (Stage 1254, §13.26: its names in runs)
		if (!t.why.empty()) {
			y += 4;
			paint_lesson(t.why_marked, t.why, 54, x, y, right - x, DIM, 15, 6);
		}
		y += 4;
		text(x, y + 14, tutor_clock(), WARN, 15);
		y += 38;
	}
	for (const TutorialCheck &c : t.checks) {
		const Rect tick{ x, y - 13, 14, 14 };
		if (c.done) {
			rect_fill(tick, GOOD);
		} else {
			outline(tick, INK, 1);
		}
		std::string label = c.text;
		if (!c.done && !c.now.empty()) {
			label += "  (now " + c.now + ")";
		}
		for (const std::string &l : wrapped(label, 52)) {
			text(x + 24, y, l, c.done ? GOOD : INK, 16);
			y += 22;
		}
	}
	if (t.state == TutorialView::Complete) {
		y += 8;
		text(x, y, "Reset (at the top) plays it again.", DIM, 15);
	}
}

auto Ui::Impl::box(std::string_view what, Rect &r) const -> bool {
	float x = 0, y = 0;
	if (!locate(what, x, y)) {
		return false;
	}
	Rect t;
	if (signal_rect(what, t)) {
		r = Rect{ t.x - 4, t.y - 4, t.w + 8, t.h + 8 };
		return true;
	}
	if (what.substr(0, 5) == "item:") {
		for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
			if (view.items[static_cast<size_t>(i)].id == what.substr(5)) {
				const Rect body = rect(i);
				r = Rect{ body.x - 8, body.y - 8, body.w + 16, body.h + 16 };
				return true;
			}
		}
	}
	if (what == "cabinet") {
		r = Rect{ CABINET.x, CABINET.y, CABINET.w, TRASH.y - CABINET.y - 8 }; // (over the trash)
		return true;
	}
	if (what == "search:supplies" || what == "search:storage") { // (Stage 61)
		r = search_rect(what == "search:supplies" ? 1 : 2);
		return true;
	}
	if (what == "trash") {
		r = TRASH;
		return true;
	}
	if (what == "outbox") {
		r = OUTBOX;
		return true;
	}
	if (what.substr(0, 7) == "square:") {
		r = square_rect(static_cast<int>((x - BENCH.x) / square()), static_cast<int>((y - BENCH.y) / square()));
		return true;
	}
	if (what.substr(0, 6) != "valve:" && what.substr(0, 7) != "collar:" && what.substr(0, 13) != "panel:slider@" && what.find('@') == std::string::npos) {
		std::vector<Rect> buttons{ pause_rect(), check_rect(), reset_rect(), notebook_button() };
		// (Stage 54, 55) the notebook's, the readout's "+", a spectrophotometer's, a prediction's and the report's
		if (notebook_open) {
			for (const char *n : { "close", "erase", "x", "tx", "y", "ty", "fit", "log:1", "log:5", "log:30", "unlog", "write:label", "write:value", "write" }) {
				buttons.push_back(notebook_rect(n));
			}
			// (Stage 58) its tabs, the calculator's kinds, arrows, note and fields, the reference's pages
			for (const char *n : TABS) {
				buttons.push_back(notebook_rect(n));
			}
			for (const char *n : KINDS) {
				buttons.push_back(notebook_rect(std::string("calc:") + n));
			}
			for (int k = 0; k < PAGE_COUNT; ++k) {
				if (Rect strip; ref_button(k, strip)) {
					buttons.push_back(strip); // (Stage 1486: the pages the bench gives)
				}
			}
			for (const char *n : { "plan:target", "plan:grams", "plan:purity", "plan:add", "plan:remove", "plan:goal" }) {
				buttons.push_back(notebook_rect(n));
			}
			for (size_t k = 0; k < plan_reactions.size(); ++k) {
				for (const char *n : { "plan:prev:", "plan:next:", "plan:yield:" }) {
					buttons.push_back(notebook_rect(n + std::to_string(k)));
				}
			}
			for (const char *n : { "calc:prev", "calc:next", "calc:note", "calc:compendium" }) {
				buttons.push_back(notebook_rect(n));
			}
			for (int k = 0; k < 8; ++k) {
				buttons.push_back(notebook_rect("calc:field:" + std::to_string(k)));
			}
		}
		for (const auto &[w, b] : record_buttons()) {
			buttons.push_back(b);
		}
		if (predict_shown()) {
			for (size_t n = 0; n < predicted_items().size(); ++n) {
				buttons.push_back(guess_field(static_cast<int>(n)));
			}
			buttons.push_back(guess_make());
		}
		if (report_active()) {
			for (size_t k = 0; k < tutorial->report().size(); ++k) {
				if (tutorial->report()[k].choices.empty()) {
					buttons.push_back(report_field(static_cast<int>(k)));
				}
				for (size_t i = 0; i < tutorial->report()[k].choices.size(); ++i) {
					buttons.push_back(report_chip(static_cast<int>(k), static_cast<int>(i))); // (Stage 85)
				}
			}
			buttons.push_back(report_check());
		}
		buttons.push_back(speed_rect());
		for (const auto &[name, b] : chips()) { // (Stage 738: the pair's chips, each)
			buttons.push_back(b);
		}
		for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
			Rect b;
			if (stir_rect(i, b)) {
				buttons.push_back(b);
			}
			if (screw_rect(i, b)) {
				buttons.push_back(b);
			}
			if (lock_rect(i, b)) {
				buttons.push_back(b);
			}
			if (Rect f; hold_rects(i, b, f)) { // (Stage 278)
				buttons.push_back(b);
				buttons.push_back(f);
			}
			if (pump_rect(i, b)) { // (Stage 101)
				buttons.push_back(b);
			}
			for (const auto &[n, sb] : spectro_buttons(i)) {
				buttons.push_back(sb);
			}
		}
		for (const Rect &b : buttons) {
			if (b.has(x, y)) {
				r = Rect{ b.x - 4, b.y - 4, b.w + 8, b.h + 8 };
				return true;
			}
		}
	}
	r = Rect{ x - 20, y - 14, 40, 28 };
	return true;
}

auto Ui::Impl::done_in_editor(const std::vector<TutorialGesture> &gestures, size_t i) const -> bool {
	const std::string &w = gestures[i].what;
	const std::string *typed = i + 1 < gestures.size() && !gestures[i + 1].type.empty() ? &gestures[i + 1].type : nullptr;
	const auto after = [&](const std::string &prefix, std::string &rest) {
		if (w.rfind(prefix, 0) != 0) {
			return false;
		}
		rest = w.substr(prefix.size());
		return true;
	};
	std::string rest;
	if (sensing_edit()) {
		if (after("edit:speed:", rest)) {
			return draft.speed >= 0 && draft.speed < 3 && rest == SPEEDS_NAMED[draft.speed];
		}
		if (after("edit:kind:", rest)) {
			return draft.kind >= 0 && rest == kind_name(static_cast<QuantityKind>(draft.kind));
		}
		if (after("edit:material:", rest) || after("edit:quantity:", rest)) {
			return draft.quantity.what == rest;
		}
		if (after("edit:measure:", rest)) {
			return draft.quantity.measure == rest;
		}
		if (after("edit:compare:", rest)) {
			for (int k = 0; k < 7; ++k) {
				if (rest == OP_KEYS[k]) {
					return draft.op == OPS[k];
				}
			}
			return false;
		}
		if (after("edit:value:", rest)) {
			return typed != nullptr && draft.text[static_cast<size_t>(rest == "1" ? 1 : 0)] == *typed;
		}
	}
	if (draft.edit == Draft::Timer && w == "edit:value") {
		return typed != nullptr && draft.preset == *typed;
	}
	if (draft.edit == Draft::Rig) {
		if (w == "edit:form:onoff" || w == "edit:form:change") {
			return draft.change == (w == "edit:form:change");
		}
		for (int side = 0; side < 3; ++side) {
			if (!after(std::string("edit:") + SIDES[side] + ":", rest)) {
				continue;
			}
			const std::optional<double> &now_set = draft.setting[static_cast<size_t>(side)];
			if (rest == "value") {
				char *end = nullptr;
				const double v = typed != nullptr ? std::strtod(typed->c_str(), &end) : -1.0;
				return typed != nullptr && draft.percent[static_cast<size_t>(side)] == *typed && now_set && std::fabs(*now_set - v / 100.0) < 1e-12;
			}
			for (const auto &[name, value] : choices()) {
				if (rest == name) {
					return now_set == value;
				}
			}
		}
	}
	return false;
}

auto Ui::Impl::paint_guide() -> void {
	const std::vector<TutorialGesture> &gestures = tutorial->gestures();
	const double pulse = 0.5 + 0.5 * chem::portable::sin(clock * 5.0);
	const uint32_t colour = (GUIDE & 0xffffff00u) | static_cast<uint32_t>(140.0 + 115.0 * pulse);
	// in the part editor: the first of the step's gestures it does not show done yet
	if (draft.edit != Draft::None) {
		for (size_t i = 0; i < gestures.size(); ++i) {
			Rect a;
			if (gestures[i].type.empty() && !gestures[i].drag && gestures[i].what.rfind("edit:", 0) == 0 && !done_in_editor(gestures, i) && box(gestures[i].what, a)) {
				outline(a, colour, 3);
				return;
			}
		}
	}
	for (auto g = gestures.rbegin(); g != gestures.rend(); ++g) {
		Rect a, b;
		if (!box(g->what, a) || (g->drag && !box(g->to, b))) {
			continue;
		}
		// where the view shows them (Stage 42)
		a = room_name(g->what) ? on_screen(a) : a;
		b = g->drag && room_name(g->to) ? on_screen(b) : b;
		// (Stage 679, GAME_SPEC §13.1) in a shut panel: its booknote stands for it, where the hand opens it
		for (Rect *r : { &a, &b }) {
			if (const Drawer d = drawer_in(r->cx()); d != Drawer::None && !drawer_shown(d)) {
				*r = booknote_rect(d);
			}
		}
		if (drag >= 0 && g->drag) {
			outline(b, colour, 3); // the item is in hand: only where it goes
			return;
		}
		outline(a, colour, 3);
		if (g->drag) {
			outline(b, colour, 3);
			const float x0 = a.cx(), y0 = a.cy(), x1 = b.cx(), y1 = b.cy();
			const float dx = x1 - x0, dy = y1 - y0, length = std::sqrt(dx * dx + dy * dy);
			if (length > 30) {
				const float ux = dx / length, uy = dy / length, tip_x = x1 - ux * 10, tip_y = y1 - uy * 10;
				line(x0, y0, tip_x - ux * 16, tip_y - uy * 16, colour, 4);
				polygon({ tip_x, tip_y, tip_x - ux * 22 - uy * 11, tip_y - uy * 22 + ux * 11, tip_x - ux * 22 + uy * 11, tip_y - uy * 22 - ux * 11 }, colour);
			}
		}
		return;
	}
}

} // namespace lab
