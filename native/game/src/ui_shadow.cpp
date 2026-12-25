// (Stage 300, GAME_SPEC §13.20; docs/TDD_300_SHADOW_LAB.md) The shadow lab on the screen: while the lab is a pair, the
// room's corner shows "real | ideal", the one pressed the one drawn; the settings' presets make the pair, or end it.
// (Stage 301, docs/TDD_301_SHADOW_SIDES.md) And "both": the two at once, side by side, each half a face of this screen.
#include "ui_impl.hpp"
#include "lab/converge.hpp"
#include "lab/knobs.hpp"

#include <algorithm>
#include <set>

namespace lab {

namespace {

constexpr const char *SIDES_TITLE = "Side by side: the real lab and its ideal lab, one input";

} // namespace

// (Stage 301) a face swapped in: what the screen draws of the lab shown, for the other lab's, and back
auto Ui::Impl::swap_face() -> void {
	Face &f = other_face;
	using std::swap;
	swap(ideal_shown, f.ideal_shown);
	swap(message, f.message);
	swap(viewed, f.viewed);
	swap(lab_view, f.lab_view);
	swap(view, f.view);
	swap(supply_base, f.supply_base);
	swap(cabinet_count, f.cabinet_count);
	swap(cabinet_tabs, f.cabinet_tabs);
	swap(cabinet_parts, f.cabinet_parts);
	swap(list, f.list);
	swap(scene, f.scene);
	swap(phase_was, f.phase_was);
	swap(composed_at, f.composed_at);
	swap(falls, f.falls);
	swap(flat_composed, f.flat_composed);
	swap(flat_bodies, f.flat_bodies);
	swap(viewers, f.viewers);
	swap(colour_reader, f.colour_reader);
	swap(balances, f.balances);
	swap(meters, f.meters);
	swap(spectro_shows, f.spectro_shows);
	swap(flame_glows, f.flame_glows);
	swap(flame_spikes, f.flame_spikes);
	swap(flame_fields, f.flame_fields); // (Stage 664: a body points into its own face's; a map swapped keeps its places)
	swap(flames_shown, f.flames_shown);
	swap(leads_shown, f.leads_shown); // (Stage 1495)
	swap(leads_looked, f.leads_looked);
	swap(cloud_fields, f.cloud_fields);
	swap(cameras, f.cameras);
	swap(relays_at_view, f.relays_at_view);
	swap(prints, f.prints); // (Stage 345: a face's bodies point into its own)
	swap(prints_at_view, f.prints_at_view);
	swap(reading, f.reading);
	swap(reading_ms, f.reading_ms);
	swap(room_was, f.room_was);
	swap(room_drawn, f.room_drawn);
	swap(streams, f.streams);
	swap(tubing_glass, f.tubing_glass);
	swap(stream_tubes, f.stream_tubes);
	swap(tubing_tubes, f.tubing_tubes);
	swap(flowing, f.flowing);
	swap(flows_found, f.flows_found);
}

auto Ui::Impl::same_items() const -> bool {
	if (view.items.size() != other_face.view.items.size()) {
		return false;
	}
	for (size_t k = 0; k < view.items.size(); ++k) {
		if (view.items[k].id != other_face.view.items[k].id) {
			return false;
		}
	}
	return true;
}

auto Ui::Impl::show_ideal(bool on) -> void {
	if (!faced || on == ideal_shown) {
		return;
	}
	swap_face(); // (Stage 301: the other lab's face, kept in step; each lab's refusal said on its own screen)
}

// (the settings' presets tab) a preset's "ideal": the pair made with its knobs off, the ideal lab made from here; pressed
// where it is the pair's preset already, the pair ended
auto Ui::Impl::set_ideal(const std::string &preset) -> void {
	const std::string made = lab->shadow_made();
	const json was = made.empty() ? json() : json::parse(made, nullptr, false);
	const bool same = was.is_object() && was.value("preset", "") == preset && !was.contains("knobs");
	if (same) {
		act({ { "do", "shadow" }, { "off", true } });
		show_ideal(false);
		return;
	}
	act({ { "do", "shadow" }, { "preset", preset } });
}

namespace {

// "ideal: no losses", as the pair was made
std::string ideal_words(const std::string &made_text) {
	const json made = json::parse(made_text, nullptr, false);
	const knobs::Preset *p = made.is_object() && made.contains("preset") ? knobs::find_preset(made.value("preset", "")) : nullptr;
	return p != nullptr ? "ideal: " + p->label : "ideal: its own knobs";
}

} // namespace

auto Ui::Impl::paint_shadow() -> void {
	// (Stage 164: painted while a frame's steps run; the pair and how it was made change by commands alone, never by steps)
	if (!lab || lab.held->ideal() == nullptr) {
		return;
	}
	const bool ideal = ideal_shown;
	button(shadow_rect(0), "real", !ideal, 15);
	button(shadow_rect(1), "ideal", ideal, 15);
	button(shadow_rect(2), "both", pair_sides, 15); // (Stage 301)
	if (ideal && !pair_sides) {
		text(shadow_rect(2).x + shadow_rect(2).w + 10, shadow_rect(2).y + 20, ideal_words(lab.held->shadow_made()), INK, 15);
	}
}

// ---- (Stage 301, GAME_SPEC §13.20 Side by side)

auto Ui::Impl::face_screen(int k) -> Ui * {
	if (!pair_sides || (k != 0 && k != 1)) {
		return nullptr;
	}
	if (!face_ui[static_cast<size_t>(k)]) {
		auto face = std::make_unique<Impl>();
		face->face_parent = this;
		face->face_k = k;
		face_ui[static_cast<size_t>(k)] = std::unique_ptr<Ui>(new Ui(std::move(face)));
	}
	return face_ui[static_cast<size_t>(k)].get();
}

// (Stage 302, GAME_SPEC §13.20) a pair opens as its bench's "shadow" says: the ideal lab shown, or both side by side (a
// resume point's own after it)
auto Ui::Impl::show_as_made() -> void {
	if (!lab || lab->ideal() == nullptr) {
		return;
	}
	const json made = json::parse(lab->shadow_made(), nullptr, false);
	const std::string show = made.is_object() ? made.value("show", std::string()) : std::string();
	if (show.empty()) {
		return; // (none said: the screen as it was)
	}
	show_sides(show == "both");
	show_ideal(show == "ideal");
}

auto Ui::Impl::show_sides(bool on) -> void {
	on = on && faced;
	if (on == pair_sides) {
		return;
	}
	pair_sides = on;
	// (each half's pass at half the pixels each way, §13.17; this screen's own pass not run while they are shown)
	pass_scale = on ? SIDE_SCALE : 1.0f;
	scene.table.clear(); // (both scenes made again, at the pass's scale)
	other_face.scene.table.clear();
	flat_composed = other_face.flat_composed = ~0ull;
	pointer_half = -1;
}

auto Ui::Impl::half_to_window(int k, float &x, float &y) -> void {
	float ox = 0, oy = 0, scale = 1;
	Ui::side_place(k, ox, oy, scale);
	x = ox + x * scale;
	y = oy + y * scale;
}

auto Ui::Impl::window_to_half(float &x, float &y, int &k) const -> bool {
	const bool held = down && pointer_half >= 0; // (a drag keeps the half it began in)
	k = held ? pointer_half : x >= 960.0f ? 1 : 0;
	float ox = 0, oy = 0, scale = 1;
	Ui::side_place(k, ox, oy, scale);
	const float hx = (x - ox) / scale, hy = (y - oy) / scale;
	if (!held && !(hx >= 0.0f && hx < 1920.0f && hy >= 0.0f && hy < 1080.0f)) {
		return false;
	}
	x = hx;
	y = hy;
	return true;
}

// a half's draw: this screen's, the half's face swapped in. Another lab's items, index for index not this one's (a
// command one lab refused that made or took an item), are drawn with nothing chosen and nothing in hand
auto Ui::Impl::draw_face(int k, bool flat_asked) -> const DrawList & {
	const bool swapped = faced && (k == 1) != ideal_shown;
	if (swapped) {
		swap_face();
	}
	const bool apart_items = swapped && !same_items();
	const int was_selected = selected, was_hover = hover, was_drag = drag, was_from = from, was_to = to, was_probing = probing, was_plunging = plunging, was_valve = valve_drag;
	std::vector<int> was_group;
	if (apart_items) {
		was_group.swap(group);
		selected = hover = drag = from = to = probing = plunging = valve_drag = -1;
	}
	const bool was_flat = flat;
	flat = flat_asked;
	draw_lab();
	paint_ghost();
	flat = was_flat;
	if (apart_items) {
		group.swap(was_group);
		selected = was_selected;
		hover = was_hover;
		drag = was_drag;
		from = was_from;
		to = was_to;
		probing = was_probing;
		plunging = was_plunging;
		valve_drag = was_valve;
	}
	if (swapped) {
		swap_face();
		return other_face.list;
	}
	return list;
}

auto Ui::Impl::optics_face(int k, bool flat_asked) -> const OpticsScene & {
	const bool swapped = faced && (k == 1) != ideal_shown;
	if (swapped) {
		swap_face();
	}
	const bool was_flat = flat;
	flat = flat_asked;
	compose();
	flat = was_flat;
	if (swapped) {
		swap_face();
		return other_face.scene;
	}
	return scene;
}

// the other half's pointer: an arrow where this screen's pointer is, on the half it is not over
auto Ui::Impl::paint_ghost() -> void {
	if (!pair_sides || pointer_half < 0 || pointer_half == (ideal_shown ? 1 : 0)) {
		return;
	}
	const float x = pointer_sx, y = pointer_sy;
	polygon({ x, y, x, y + 34, x + 9, y + 26, x + 16, y + 40, x + 22, y + 37, x + 15, y + 23, x + 26, y + 23 }, 0x000000aa);
	polygon({ x + 2, y + 5, x + 2, y + 29, x + 9, y + 22, x + 16, y + 35, x + 19, y + 33, x + 12, y + 20, x + 21, y + 20 }, 0xffffffcc);
}

namespace {

// a reading's name ("beaker celsius", "beaker water l g") in words, its quantity as a level withholds it, and its unit
struct ReadingWords {
	std::string name, what, unit;
};

ReadingWords reading_words(const std::string &key) {
	const size_t space = key.find(' ');
	const std::string item = key.substr(0, space), rest = space == std::string::npos ? std::string() : key.substr(space + 1);
	if (rest == "celsius") {
		return { item + ": temperature", "celsius", " °C" };
	}
	if (rest == "kPa") {
		return { item + ": pressure", "kpa", " kPa" };
	}
	if (rest == "pH") {
		return { item + ": pH", "ph", "" };
	}
	if (rest == "uS/cm") {
		return { item + ": conductivity", "us_cm", " µS/cm" };
	}
	// "<species> <phase> g"
	std::string what = rest.size() > 2 ? rest.substr(0, rest.size() - 2) : rest;
	const size_t last = what.rfind(' ');
	if (last != std::string::npos) {
		what = what.substr(0, last) + " (" + what.substr(last + 1) + ")";
	}
	return { item + ": " + what, "mass_g", " g" };
}

std::string reading_text(const ConvergeReading &r, const std::string &unit) {
	if (r.relative) {
		return text_of("%.4g", r.value) + unit;
	}
	const char *f = r.resolution >= 1.0 ? "%.0f" : r.resolution >= 0.1 ? "%.1f" : r.resolution >= 0.01 ? "%.2f" : "%.3f";
	return text_of(f, r.value) + unit;
}

} // namespace

auto Ui::Impl::readings_apart() -> const std::vector<Apart> & {
	if (!faced) {
		apart_rows.clear();
		return apart_rows;
	}
	const LabView &real = ideal_shown ? other_face.lab_view : lab_view, &ideal = ideal_shown ? lab_view : other_face.lab_view;
	const uint64_t real_at = ideal_shown ? other_face.viewed : viewed, ideal_at = ideal_shown ? viewed : other_face.viewed;
	if (real_at == apart_real && ideal_at == apart_ideal) {
		return apart_rows;
	}
	apart_real = real_at;
	apart_ideal = ideal_at;
	apart_rows.clear();
	const ConvergeReadings a = converge_readings(real), b = converge_readings(ideal);
	std::set<std::string> names;
	for (const auto &[k, r] : a) {
		names.insert(k);
	}
	for (const auto &[k, r] : b) {
		names.insert(k);
	}
	const Limits &limits = real.limits;
	for (const std::string &k : names) {
		const ReadingWords w = reading_words(k);
		const bool mass = w.what == "mass_g";
		if (limits.withholds(w.what) || (mass && (limits.instruments || real.secret))) { // (Stage 1170)
			continue; // (what the level keeps from view; a vessel's contents where readings are by instruments alone)
		}
		const auto ra = a.find(k), rb = b.find(k);
		if ((ra == a.end() || rb == b.end()) && !mass) {
			continue; // (a pH or a conductivity one of them has none of: not read, as converge_apart's)
		}
		const ConvergeReading one = ra != a.end() ? ra->second : ConvergeReading{ 0.0, rb->second.resolution, rb->second.relative };
		const ConvergeReading two = rb != b.end() ? rb->second : ConvergeReading{ 0.0, ra->second.resolution, ra->second.relative };
		const double resolution = one.relative ? one.resolution * std::max(std::fabs(one.value), 1e-9) : one.resolution;
		const double d = std::fabs(one.value - two.value) / resolution;
		if (d >= 1.0) {
			apart_rows.push_back(Apart{ w.name, reading_text(one, w.unit), reading_text(two, w.unit), d });
		}
	}
	std::stable_sort(apart_rows.begin(), apart_rows.end(), [](const Apart &x, const Apart &y) { return x.resolutions > y.resolutions; });
	return apart_rows;
}

// the frame around the halves: what each is, the half the pointer is over, and where the two labs differ
auto Ui::Impl::paint_sides() -> void {
	list.commands.clear();
	list.points.clear();
	list.text.clear();
	list.images.clear();
	room_paint = 0;
	rect_fill(Rect{ 0, 0, 1920, 1080 }, BACKGROUND);
	list.above = static_cast<int32_t>(list.commands.size()); // (the two halves painted here, by the host)
	text(20, 50, SIDES_TITLE, INK, 22);
	text(20, 80, "the pointer over either half is the pointer of both; a gesture goes to both labs; \"both\" in a half's corner shows one", DIM, 15);
	const int active = ideal_shown ? 1 : 0;
	for (int k = 0; k < 2; ++k) {
		float x = 0, y = 0, scale = 1;
		Ui::side_place(k, x, y, scale);
		const uint32_t colour = k == 0 ? RUN_A : RUN_B;
		rect_fill(Rect{ x + 20, y - 30, 14, 14 }, colour);
		text(x + 42, y - 17, k == 0 ? std::string("real") : ideal_words(lab.held->shadow_made()), INK, 16);
		outline(Rect{ x, y, 1920 * scale, 1080 * scale }, colour, k == active ? 3.0f : 1.0f);
	}
	// where they differ
	const float top = SIDE_TOP + 1080 * SIDE_SCALE + 24;
	text(40, top + 18, "where they differ", INK, 18);
	text(300, top + 18, "the readings a resolution or more apart, the farthest first", DIM, 14);
	const std::vector<Apart> &rows = readings_apart();
	if (rows.empty()) {
		text(40, top + 52, "the two labs read the same", DIM, 16);
		return;
	}
	text(760, top + 52, "real", RUN_A, 15);
	text(1060, top + 52, "ideal", RUN_B, 15);
	const size_t most = 9;
	for (size_t r = 0; r < std::min(rows.size(), most); ++r) {
		const float y = top + 82 + static_cast<float>(r) * 30;
		text(40, y, rows[r].name, INK, 16);
		text(760, y, rows[r].real, INK, 16);
		text(1060, y, rows[r].ideal, INK, 16);
	}
	if (rows.size() > most) {
		text(1400, top + 82, text_of("and %.0f more", static_cast<double>(rows.size() - most)), DIM, 14);
	}
}

} // namespace lab
