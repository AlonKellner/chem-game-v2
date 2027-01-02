// the author mode's inspector (Stage 227, GAME_SPEC §13.11; docs/TDD_227_INSPECTOR.md): a chosen bench item's label,
// temperature and contents, the file's own values, edited in the readout; each edit the file's, opened again.
// (Stage 230, docs/TDD_230_UNKNOWNS.md) its unknowns: ranges, alternatives, the seed rolled; with nothing chosen the
// bench's own values. Each is laid out once as widgets (inspector_layout), from which it is painted, pressed, typed and
// located.
#include "ui_impl.hpp"

#include "lab/knobs.hpp"
#include "lab/search.hpp"
#include "lab/unknowns.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <string_view>

namespace lab {

namespace {

using json = nlohmann::json;
using Widget = Ui::Impl::InspectWidget;

constexpr int MATCHES_MOST = 8;
constexpr size_t TEXT_MOST = 60;
constexpr float TOP = READOUT.y;

// a number as the file keeps it: whole where it is whole, else its value to ten figures
json number_of(double x) {
	if (std::fabs(x) < 1e15 && x == std::floor(x)) {
		return static_cast<int64_t>(x);
	}
	return std::stod(text_of("%.10g", x));
}

// a number as the field shows it: six figures at most
std::string shown_number(double x) {
	return text_of("%.6g", x);
}

double six_figures(double x) {
	return std::stod(text_of("%.6g", x));
}

bool parse_number(const std::string &text, double &out) {
	if (text.empty()) {
		return false;
	}
	char *end = nullptr;
	out = std::strtod(text.c_str(), &end);
	return end != nullptr && *end == '\0' && std::isfinite(out);
}

// the amount's unit ("g" or "mol"), and whether it is a range
std::string unit_of(const json &amount) {
	return amount.is_object() && amount.contains("mol") ? "mol" : "g";
}

bool ranged(const json &amount) {
	const std::string u = unit_of(amount);
	return amount.is_object() && amount.contains(u) && amount.at(u).is_array();
}

// what the rows edit: its contents, or the alternative shown (none for layers or sides)
const json *matter_of(const json &spec, int alt) {
	if (spec.contains("layers") || spec.contains("sides")) {
		return nullptr;
	}
	if (spec.contains("one_of") && spec.at("one_of").is_array() && !spec.at("one_of").empty()) {
		const json &alts = spec.at("one_of");
		return &alts.at(static_cast<size_t>(std::clamp(alt, 0, static_cast<int>(alts.size()) - 1)));
	}
	return spec.contains("contents") && spec.at("contents").is_object() ? &spec.at("contents") : nullptr;
}

json *matter_of(json &spec, int alt) {
	return const_cast<json *>(matter_of(static_cast<const json &>(spec), alt));
}

// the nudges' steps, largest first (GAME_SPEC §13.3's)
void steps_of(const std::string &unit, double out[3]) {
	scales(Quantity{ "", unit == "mol" ? "mol" : "mass_g", unit == "mol" ? "mol" : "g" }, out);
}

std::vector<std::string> split(std::string_view s, char by) {
	std::vector<std::string> out;
	size_t from = 0;
	for (size_t i = 0; i <= s.size(); ++i) {
		if (i == s.size() || s[i] == by) {
			out.emplace_back(s.substr(from, i - from));
			from = i + 1;
		}
	}
	return out;
}

std::string letter(size_t i) {
	return std::string(1, static_cast<char>('A' + static_cast<int>(i % 26)));
}

// a field typed as a number (the rest are words)
bool numeric(std::string_view field) {
	return field == "inspect:celsius" || field.rfind("inspect:amount:", 0) == 0 || field == "inspect:bench:seed" || field == "inspect:bench:limit:speed_most";
}

// a limit's choices, its default first (left out of the file at it)
struct Choice {
	const char *key;
	const char *label;
	std::vector<std::string> values;
	std::vector<std::string> shown;
};

const std::vector<Choice> &limit_choices() {
	static const std::vector<Choice> alts = {
		{ "readings", "readings", { "truth", "instruments" }, { "the truth", "by instruments" } },
		{ "sensing", "sensing", { "truth", "instruments" }, { "the truth", "by instruments" } },
		{ "report_truth", "report's truth", { "after_check", "never" }, { "after its check", "never" } },
		{ "debug", "debug panel", { "true", "false" }, { "shown", "hidden" } },
	};
	return alts;
}

// (Stage 269, GAME_SPEC §13.19) a knob as a file sets it: true, false, or none (null)
json knob_in(const json &spec, const std::string &id) {
	return spec.contains("knobs") && spec.at("knobs").is_object() && spec.at("knobs").contains(id) && spec.at("knobs").at(id).is_boolean() ? spec.at("knobs").at(id) : json();
}

std::string limit_value(const json &limits, const Choice &c) {
	if (!limits.is_object() || !limits.contains(c.key)) {
		return c.values.front();
	}
	const json &v = limits.at(c.key);
	return v.is_boolean() ? (v.get<bool>() ? "true" : "false") : v.is_string() ? v.get<std::string>() : c.values.front();
}

} // namespace

auto Ui::Impl::inspects_number(std::string_view field) -> bool {
	return numeric(field);
}

auto Ui::Impl::inspected() const -> int {
	if (!author.on || author.as_student || author.tutoring || testing.shown || selected < 0 || selected >= supply_base || selected >= static_cast<int>(view.items.size()) || draft.edit != Draft::None) {
		return -1;
	}
	const ItemView &v = view.items[static_cast<size_t>(selected)];
	if (v.kind != "vessel" && v.kind != "balloon" && v.kind != "stopper") {
		return -1;
	}
	return inspected_spec() != nullptr ? selected : -1;
}

// (Stage 230) the bench's own values: authoring, nothing chosen
auto Ui::Impl::bench_inspected() const -> bool {
	return author.on && !author.as_student && !author.tutoring && !testing.shown && selected < 0 && draft.edit == Draft::None; // (Stage 237: nor while the tutorial is shown)
}

auto Ui::Impl::inspected_spec() const -> const json * {
	if (selected < 0 || selected >= static_cast<int>(view.items.size()) || !author.file.contains("items")) {
		return nullptr;
	}
	const std::string &id = view.items[static_cast<size_t>(selected)].id;
	for (const json &j : author.file.at("items")) {
		if (j.value("id", "") == id && j.contains("at")) {
			return &j;
		}
	}
	return nullptr;
}

// the species a jar holds whose id, its words or its formula match what is typed in the add's field, nearest first
auto Ui::Impl::inspect_matches() const -> std::vector<std::string> {
	std::vector<std::string> out;
	if (author.inspect.field != "inspect:add" || author.inspect.typed.empty()) {
		return out;
	}
	const chem::SpeciesTable &table = *lab->tables().species;
	std::vector<std::pair<int, std::string>> found;
	for (const chem::SpeciesDef &s : table.all_species()) {
		if (!jar_holds(s)) {
			continue;
		}
		std::vector<std::string> keys = search::words(std::string(s.id));
		std::string spaced(s.id);
		for (char &c : spaced) {
			c = c == '_' ? ' ' : c;
		}
		for (const std::string &w : search::words(spaced)) {
			keys.push_back(w);
		}
		for (const std::string &w : search::words(std::string(s.formula))) {
			keys.push_back(w);
		}
		if (search::matches(author.inspect.typed, keys)) {
			found.emplace_back(search::rank(author.inspect.typed, keys), std::string(s.id));
		}
	}
	std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
	for (size_t i = 0; i < found.size() && static_cast<int>(i) < MATCHES_MOST; ++i) {
		out.push_back(found[i].second);
	}
	return out;
}

// the inspector as widgets, top down. The item's: "inspect:roll", "inspect:label", "inspect:celsius" and
// "inspect:celsius:nudge:K" (K -2, -1, 1, 2), "inspect:alternatives", "inspect:alt:I", "inspect:alt:remove:I",
// "inspect:alt:add", a species S's "inspect:range:S", "inspect:unit:S", "inspect:remove:S", "inspect:amount:S" and
// "inspect:nudge:S:K" (K -3..-1, 1..3), or a range's "inspect:amount:S:lo|hi" and "inspect:nudge:S:lo|hi:K",
// "inspect:add", "inspect:add:S". The bench's: "inspect:bench:seed", "inspect:bench:roll", and each limit's
// "inspect:bench:limit:KEY".
auto Ui::Impl::inspector_layout() const -> std::vector<InspectWidget> {
	std::vector<Widget> out;
	const float x = READOUT.x;
	const Author::Inspect &in = author.inspect;
	const auto text_at = [&](float tx, float ty, const std::string &s, uint32_t color, float size) {
		Widget w;
		w.r = Rect{ tx, ty, 0, 0 };
		w.label = s;
		w.color = color;
		w.size = size;
		out.push_back(std::move(w));
	};
	const auto field = [&](const std::string &name, Rect r, const std::string &shown, const std::string &value) {
		Widget w;
		w.name = name;
		w.r = r;
		w.kind = Widget::Field;
		w.label = shown;
		w.value = value;
		w.on = in.field == name;
		out.push_back(std::move(w));
	};
	const auto pressable = [&](const std::string &name, Rect r, const std::string &label, bool on = false) {
		Widget w;
		w.name = name;
		w.r = r;
		w.kind = Widget::Button;
		w.label = label;
		w.on = on;
		out.push_back(std::move(w));
	};
	// (Stage 270) a tab a group of knobs: the group shown, the others to press
	const auto knob_tabs = [&](const std::string &prefix, float at) {
		for (size_t g = 0; g <= knobs::KNOB_GROUPS; ++g) { // (Stage 271: and the presets' after them)
			const char *id = g < knobs::KNOB_GROUPS ? knobs::GROUP_IDS[g] : knobs::PRESETS_TAB;
			pressable(prefix + id, Rect{ x + 16 + 72 * static_cast<float>(g), at, 68, 30 }, id, knob_group == id); // (Stage 362: six; Stage 405: seven)
		}
	};
	// (Stage 271) the presets' rows, while their tab is shown: each set (all its knobs off in `knobs_of`) or not
	const auto preset_rows = [&](const std::string &prefix, float &at, const std::function<bool(const std::string &)> &off_in) {
		if (knob_group != knobs::PRESETS_TAB) {
			return;
		}
		for (const knobs::Preset &p : knobs::presets()) {
			bool all_off = true;
			for (const std::string &k : p.off) {
				all_off = all_off && off_in(k);
			}
			text_at(x + 16, at + 22, p.label, INK, 15);
			pressable(prefix + p.id, Rect{ x + 330, at, 174, 32 }, all_off ? "set: all off" : "set", all_off);
			at += 38;
		}
	};
	const uint64_t seed = lab_view.seed;
	if (bench_inspected()) {
		// the bench's own values (Stage 230)
		const json &file = author.file;
		const uint64_t own = file.contains("seed") && file.at("seed").is_number_unsigned() ? file.at("seed").get<uint64_t>() : 0;
		text_at(x + 16, TOP + 40, "the bench", INK, 20);
		text_at(x + 16, TOP + 62, "its own values (choose an item to inspect it); Enter keeps a typed one", DIM, 14);
		text_at(x + 16, TOP + 96, "seed", INK, 16);
		field("inspect:bench:seed", Rect{ x + 150, TOP + 74, 130, 32 }, std::to_string(own), std::to_string(own));
		pressable("inspect:bench:roll", Rect{ x + 290, TOP + 74, 214, 32 }, "roll another seed");
		const std::string bench_readings = file.value("readings", "truth");
		text_at(x + 16, TOP + 164, "readings", INK, 16);
		pressable("inspect:bench:readings", Rect{ x + 150, TOP + 142, 200, 32 }, bench_readings == "instruments" ? "by instruments" : "the truth", bench_readings == "instruments");
		text_at(x + 16, TOP + 214, "rules (limits): what the level holds while it is played", INK, 16);
		const json limits = file.contains("limits") ? file.at("limits") : json::object();
		float y = TOP + 228;
		for (const Choice &c : limit_choices()) {
			const std::string v = limit_value(limits, c);
			size_t i = 0;
			while (i < c.values.size() && c.values[i] != v) {
				++i;
			}
			text_at(x + 16, y + 22, c.label, INK, 16);
			pressable(std::string("inspect:bench:limit:") + c.key, Rect{ x + 200, y, 200, 32 }, i < c.shown.size() ? c.shown[i] : v, i > 0);
			y += 42;
		}
		{ // (Stage 231: a course and an assignment no longer)
			const std::string v = limits.contains("speed_most") ? shown_number(limits.at("speed_most").get<double>()) : std::string();
			text_at(x + 16, y + 22, "speed at most", INK, 16);
			field("inspect:bench:limit:speed_most", Rect{ x + 200, y, 304, 32 }, v.empty() ? "no limit" : v, v);
		}
		// (Stage 269, GAME_SPEC §13.19) its knobs: each phenomenon on, or off as its ideal limit
		y += 46;
		// (Stage 360, GAME_SPEC §13.19) the knobs of: the bench, or one of its areas (its own over the bench's)
		const int scope = scope_shown();
		const json *area = scope >= 0 && file.contains("areas") && file.at("areas").is_array() && scope < static_cast<int>(file.at("areas").size())
			? &file.at("areas").at(static_cast<size_t>(scope))
			: nullptr;
		text_at(x + 16, y + 22, "knobs of", INK, 16);
		pressable("inspect:bench:scope", Rect{ x + 100, y, 150, 32 }, area == nullptr ? std::string("the bench") : "area " + std::to_string(scope + 1) + " of " + std::to_string(file.at("areas").size()), area != nullptr);
		pressable("inspect:bench:scope:new", Rect{ x + 256, y, 120, 32 }, "+ an area", brushing);
		if (area != nullptr) {
			pressable("inspect:bench:scope:remove", Rect{ x + 382, y, 122, 32 }, "remove");
		}
		y += 44;
		knob_tabs("inspect:bench:knobs:", y); // (Stage 270: a group at a time)
		y += 42;
		// a knob as the scope has it: the area's own, else the bench's
		const auto off_in = [&](const std::string &k) {
			const json v = area != nullptr && knob_in(*area, k).is_boolean() ? knob_in(*area, k) : knob_in(file, k);
			return v.is_boolean() && !v.get<bool>();
		};
		// (Stage 362) an area's preset leaves the model's knobs to the bench: all its own off is all off
		preset_rows("inspect:bench:preset:", y, [&](const std::string &k) { return (area != nullptr && knobs::is_model(k)) || off_in(k); });
		const float pitch = knob_pitch(y);
		for (const knobs::Def &d : knobs::catalogue()) {
			if (!knob_shown(d)) {
				continue;
			}
			const bool on = !off_in(d.id);
			const bool its = area == nullptr || knob_in(*area, d.id).is_boolean();
			text_at(x + 16, y + 22, d.label, INK, 15);
			pressable("inspect:bench:knob:" + d.id, Rect{ x + 330, y, 174, 32 }, std::string(on ? "on" : "off: ideal") + (its ? "" : " (bench)"), !on);
			y += pitch;
		}
		return out;
	}
	const int index = inspected();
	if (index < 0) {
		return out;
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const json &spec = *inspected_spec();
	text_at(x + 16, TOP + 40, v.id + " (" + (v.glassware.empty() ? v.kind : v.glassware) + (v.kind == "vessel" ? text_of(", %.0f mL)", v.nominal_ml) : std::string(")")), INK, 20);
	pressable("inspect:roll", Rect{ x + 344, TOP + 14, 160, 30 }, "roll another seed");
	text_at(x + 16, TOP + 62, "its file's values: click one to type it; Enter keeps it, Escape leaves it", DIM, 14);
	text_at(x + 16, TOP + 96, "label", INK, 16);
	field("inspect:label", Rect{ x + 130, TOP + 74, 374, 32 }, spec.value("label", "") == "" ? "none" : spec.value("label", ""), spec.value("label", ""));
	if (v.kind == "vessel") {
		text_at(x + 16, TOP + 140, "temperature", INK, 16);
		const std::string c = spec.contains("celsius") ? shown_number(spec.at("celsius").get<double>()) : std::string();
		field("inspect:celsius", Rect{ x + 130, TOP + 118, 110, 32 }, c.empty() ? text_of("the room's (%.0f C)", lab_view.room_celsius) : c + " C", c);
		for (const int k : { -2, -1, 1, 2 }) {
			const int slot = k < 0 ? k + 2 : k + 1;
			pressable("inspect:celsius:nudge:" + std::to_string(k), Rect{ x + 250 + static_cast<float>(slot) * 64, TOP + 118, 58, 32 }, k == -2 ? "-10" : k == -1 ? "-1" : k == 1 ? "+1" : "+10");
		}
	}
	float y = TOP + 176;
	// (Stage 269, GAME_SPEC §13.19) its own knobs, over the bench's, in its contents' place while shown
	const bool knobs_shown = in.knobs && in.item == v.id;
	pressable("inspect:knobs", Rect{ x + 250, y - 2, 86, 28 }, "knobs", knobs_shown);
	if (knobs_shown) {
		text_at(x + 16, y + 16, "its knobs, over the bench's", INK, 16);
		y += 34;
		knob_tabs("inspect:knobs:", y); // (Stage 270: a group at a time)
		y += 42;
		preset_rows("inspect:preset:", y, [&](const std::string &k) {
			const json v = knobs::is_model(k) ? knob_in(author.file, k) : knob_in(spec, k); // (Stage 362: the model's, the bench's)
			return v.is_boolean() && !v.get<bool>();
		});
		if (knob_group == knobs::GROUP_IDS[4]) { // (Stage 362) the model's: the bench's alone
			text_at(x + 16, y + 22, "the model's knobs are the whole bench's: set them on the bench", DIM, 14);
		}
		const float pitch = knob_pitch(y);
		for (const knobs::Def &d : knobs::catalogue()) {
			if (!knob_shown(d) || knobs::is_model(d)) {
				continue;
			}
			const json own = knob_in(spec, d.id), bench_k = knob_in(author.file, d.id);
			const bool bench_on = !bench_k.is_boolean() || bench_k.get<bool>();
			const std::string shown = own.is_boolean() ? (own.get<bool>() ? "on (its own)" : "off: ideal (its own)") : bench_on ? "as the bench: on" : "as the bench: off";
			text_at(x + 16, y + 22, d.label, INK, 15);
			pressable("inspect:knob:" + d.id, Rect{ x + 290, y, 214, 32 }, shown, own.is_boolean());
			y += pitch;
		}
		return out;
	}
	text_at(x + 16, y + 16, "contents", INK, 16);
	if (spec.contains("layers") || spec.contains("sides")) {
		text_at(x + 16, y + 46, std::string("its matter is in ") + (spec.contains("layers") ? "layers" : "sides") + ": not edited here", DIM, 14);
		return out;
	}
	const bool alternatives = spec.contains("one_of") && spec.at("one_of").is_array() && !spec.at("one_of").empty();
	int alt = 0;
	if (alternatives) {
		const json &alts = spec.at("one_of");
		alt = std::clamp(in.alt, 0, static_cast<int>(alts.size()) - 1);
		const size_t pick = rolled_pick(alts.size(), seed, v.id);
		float tx = x + 16, ty = y + 26; // (the tabs in rows of five, "+ alternative" after them)
		for (size_t i = 0; i <= alts.size(); ++i) {
			const float w = i < alts.size() ? 80 : 130;
			if (tx + w > x + 504) {
				tx = x + 16;
				ty += 36;
			}
			if (i == alts.size()) {
				pressable("inspect:alt:add", Rect{ tx, ty, w, 30 }, "+ alternative");
				break;
			}
			pressable("inspect:alt:" + std::to_string(i), Rect{ tx, ty, 50, 30 }, letter(i) + (i == pick ? "*" : ""), static_cast<int>(i) == alt);
			pressable("inspect:alt:remove:" + std::to_string(i), Rect{ tx + 52, ty, 26, 30 }, "x");
			tx += 96;
		}
		text_at(x + 16, ty + 52, "alternatives: this seed holds " + letter(pick) + " (*); the rows edit " + letter(static_cast<size_t>(alt)), DIM, 14);
		y = ty + 66;
	} else {
		pressable("inspect:alternatives", Rect{ x + 344, y - 2, 160, 28 }, "alternatives");
		y += 34;
	}
	const json *matter = matter_of(spec, alt);
	if (matter != nullptr) {
		const chem::SpeciesTable &table = *lab->tables().species;
		for (const auto &entry : matter->items()) {
			const std::string &s = entry.key();
			const json &a = entry.value();
			const std::string unit = unit_of(a);
			const chem::SpeciesId id = table.find(s);
			std::string name = s;
			if (table.has(id)) {
				const chem::SpeciesDef &d = table.species(id);
				const char *phase = d.phase == chem::Phase::Solid ? "s" : d.phase == chem::Phase::Liquid ? "l" : d.phase == chem::Phase::Aqueous ? "aq" : "g";
				name = std::string(d.formula) + "(" + phase + ")  " + s;
			}
			text_at(x + 16, y + 20, name, INK, 16);
			const bool range = ranged(a);
			pressable("inspect:range:" + s, Rect{ x + 280, y, 64, 28 }, "range", range);
			pressable("inspect:unit:" + s, Rect{ x + 352, y, 56, 28 }, unit);
			pressable("inspect:remove:" + s, Rect{ x + 448, y, 56, 28 }, "x");
			double steps[3];
			steps_of(unit, steps);
			const auto amount_row = [&](const std::string &end, float ry, double value) {
				const std::string suffix = end.empty() ? "" : ":" + end;
				field("inspect:amount:" + s + suffix, Rect{ x + 16, ry, 150, 32 }, (end.empty() ? "" : end == "lo" ? "low " : "high ") + shown_number(value) + " " + unit, shown_number(value));
				for (const int k : { -3, -2, -1, 1, 2, 3 }) {
					const double step = steps[k < 0 ? k + 3 : 3 - k];
					std::string label = text_of(step >= 1.0 ? "%.0f" : "%g", step);
					label = label.rfind("0.", 0) == 0 ? label.substr(1) : label;
					const int slot = k < 0 ? k + 3 : k + 2;
					pressable("inspect:nudge:" + s + suffix + ":" + std::to_string(k), Rect{ x + 176 + static_cast<float>(slot) * 55, ry, 50, 32 }, (k < 0 ? "-" : "+") + label);
				}
			};
			if (range) {
				const json &ends = a.at(unit);
				amount_row("lo", y + 36, ends.at(0).get<double>());
				amount_row("hi", y + 76, ends.at(1).get<double>());
				text_at(x + 16, y + 132, "rolled: " + shown_number(rolled(ends, seed, v.id + ":" + s)) + " " + unit + text_of(" (seed %.0f)", static_cast<double>(seed)), DIM, 14);
				y += 146;
			} else {
				amount_row("", y + 36, a.at(unit).get<double>());
				y += 80;
			}
		}
	}
	text_at(x + 16, y + 16, "add a species: type its name or formula", INK, 15);
	field("inspect:add", Rect{ x + 16, y + 26, 488, 32 }, in.field == "inspect:add" ? in.typed : "search", in.field == "inspect:add" ? in.typed : std::string());
	const std::vector<std::string> found = inspect_matches();
	for (size_t i = 0; i < found.size(); ++i) {
		const Rect r{ x + 16, y + 66 + static_cast<float>(i) * 34, 488, 30 };
		if (r.y + r.h > READOUT.y + READOUT.h) {
			break;
		}
		pressable("inspect:add:" + found[i], r, found[i]);
	}
	return out;
}

auto Ui::Impl::inspect_rect(std::string_view what, Rect &r) const -> bool {
	if (what.substr(0, 8) != "inspect:") {
		return false;
	}
	for (const Widget &w : inspector_layout()) {
		if (!w.name.empty() && w.name == what) {
			r = w.r;
			return true;
		}
	}
	return false;
}

// an edit of the file: opened again; refused (by the change, or by the opening), the file before it stays and why is
// said
auto Ui::Impl::file_edit(const std::function<bool(json &file, std::string &why)> &change) -> bool {
	json next = author.file;
	std::string why;
	if (!change(next, why)) {
		message = why;
		return false;
	}
	if (next == author.file) {
		return true;
	}
	if (!author_reopen(next, why)) {
		std::string no;
		author_reopen(author.file, no);
		message = why;
		return false;
	}
	author.file = std::move(next);
	author.changed = true;
	author.leaving = false;
	return true;
}

// an edit of the chosen item's spec
auto Ui::Impl::inspect_edit(const std::function<bool(json &item, std::string &why)> &change) -> bool {
	const json *spec = inspected_spec();
	if (spec == nullptr) {
		return false;
	}
	const std::string id = spec->value("id", "");
	return file_edit([&](json &file, std::string &why) {
		for (json &j : file.at("items")) {
			if (j.value("id", "") == id && j.contains("at")) {
				return change(j, why);
			}
		}
		return true;
	});
}

// a button pressed, by its name
auto Ui::Impl::inspect_button(const std::string &name) -> bool {
	const std::vector<std::string> part = split(name, ':'); // inspect:WHAT:...
	if (part.size() < 2) {
		return false;
	}
	const int alt = author.inspect.alt;
	const std::string item = inspected() >= 0 ? view.items[static_cast<size_t>(inspected())].id : std::string();
	if (name == "inspect:roll" || name == "inspect:bench:roll") {
		return file_edit([&](json &file, std::string &) {
			const uint64_t own = file.contains("seed") && file.at("seed").is_number_unsigned() ? file.at("seed").get<uint64_t>() : 0;
			file["seed"] = next_seed(own);
			return true;
		});
	}
	// (Stage 269, GAME_SPEC §13.19) the bench's knob: on (left out) or off; an item's: as the bench's (left out) or its own,
	// the other way (an item's own on where the bench's is on is none: Lab::open leaves it out)
	if (part.size() >= 3 && part[part.size() - 2] == "knobs" && (part.size() == 3 || part[1] == "bench")) { // (Stage 270: a group's tab)
		knob_group = part.back();
		return true;
	}
	// (Stage 271) a preset: each of its knobs off (the bench's, or the item's own), or, all off already, each as it was
	// before (the bench's left out; the item's as the bench)
	// (Stage 360) the knobs' scope: the bench's, then each area's in turn; a new area by the brush; the area taken away
	if (name == "inspect:bench:scope") {
		const int n = static_cast<int>(areas_now().size());
		knob_scope = n == 0 ? -1 : scope_shown() + 1 >= n ? -1 : scope_shown() + 1;
		return true;
	}
	if (name == "inspect:bench:scope:new") {
		start_brush();
		return true;
	}
	if (name == "inspect:bench:scope:remove") {
		remove_area();
		return true;
	}
	// (Stage 360) the scope's area's knobs (the bench's rows, where the scope is an area): the file's areas[N]
	const int scope = part.size() >= 3 && part[1] == "bench" ? scope_shown() : -1;
	const auto area_edit = [&](const std::function<bool(json &area, const json &file)> &change) {
		return file_edit([&](json &file, std::string &) {
			if (!file.contains("areas") || !file.at("areas").is_array() || scope >= static_cast<int>(file.at("areas").size())) {
				return false;
			}
			const json whole = file;
			return change(file["areas"][static_cast<size_t>(scope)], whole);
		});
	};
	// an area's knob set off, or on: on over nothing off (the bench's, another area's) is none, as the lab keeps it
	const auto area_flip = [scope](json &area, const json &file, const std::string &id, bool off) {
		json k = area.contains("knobs") && area.at("knobs").is_object() ? area.at("knobs") : json::object();
		const json bench_k = knob_in(file, id);
		bool under = bench_k.is_boolean() && !bench_k.get<bool>();
		for (size_t a = 0; a < file.at("areas").size(); ++a) {
			const json other = knob_in(file.at("areas").at(a), id);
			under = under || (static_cast<int>(a) != scope && other.is_boolean() && !other.get<bool>());
		}
		if (!off && !under) {
			k.erase(id);
		} else {
			k[id] = !off;
		}
		if (k.empty()) {
			area.erase("knobs");
		} else {
			area["knobs"] = k;
		}
	};
	if (scope >= 0 && part.size() == 4 && part[2] == "knob" && !knobs::is_model(part[3])) { // (Stage 362: the model's, the bench's)
		const std::string id = part[3];
		return area_edit([&](json &area, const json &file) {
			const json own = knob_in(area, id), bench_k = knob_in(file, id);
			const bool on = own.is_boolean() ? own.get<bool>() : !bench_k.is_boolean() || bench_k.get<bool>();
			area_flip(area, file, id, on);
			return true;
		});
	}
	if (scope >= 0 && part.size() == 4 && part[2] == "preset") {
		const knobs::Preset *p = knobs::find_preset(part[3]);
		if (p == nullptr) {
			return false;
		}
		return area_edit([&](json &area, const json &file) {
			bool all_off = true;
			for (const std::string &id : p->off) {
				const json own = knob_in(area, id), bench_k = knob_in(file, id);
				all_off = all_off && (knobs::is_model(id) || !(own.is_boolean() ? own.get<bool>() : !bench_k.is_boolean() || bench_k.get<bool>()));
			}
			for (const std::string &id : p->off) {
				if (!knobs::is_model(id)) { // (Stage 362) the model's left to the bench
					area_flip(area, file, id, !all_off);
				}
			}
			return true;
		});
	}
	if (part.size() >= 3 && part[part.size() - 2] == "preset" && (part.size() == 3 || part[1] == "bench")) {
		const knobs::Preset *p = knobs::find_preset(part.back());
		if (p == nullptr) {
			return false;
		}
		const bool item_s = part[1] != "bench"; // (Stage 362) an item's preset leaves the model's knobs to the bench
		const auto toggle = [&](json &target) {
			json k = target.contains("knobs") && target.at("knobs").is_object() ? target.at("knobs") : json::object();
			bool all_off = true;
			for (const std::string &id : p->off) {
				all_off = all_off && ((item_s && knobs::is_model(id)) || (k.contains(id) && k.at(id).is_boolean() && !k.at(id).get<bool>()));
			}
			for (const std::string &id : p->off) {
				if (item_s && knobs::is_model(id)) {
					continue;
				}
				if (all_off) {
					k.erase(id);
				} else {
					k[id] = false;
				}
			}
			if (k.empty()) {
				target.erase("knobs");
			} else {
				target["knobs"] = k;
			}
			return true;
		};
		if (part[1] == "bench") {
			return file_edit([&](json &file, std::string &) { return toggle(file); });
		}
		return inspect_edit([&](json &spec, std::string &) { return toggle(spec); });
	}
	if (name == "inspect:knobs") {
		author.inspect.knobs = !(author.inspect.knobs && author.inspect.item == item);
		author.inspect.item = item;
		return true;
	}
	if (part.size() == 4 && part[1] == "bench" && part[2] == "knob") {
		const std::string id = part[3];
		return file_edit([&](json &file, std::string &) {
			json k = file.contains("knobs") && file.at("knobs").is_object() ? file.at("knobs") : json::object();
			if (knob_in(file, id).is_boolean() && !k.at(id).get<bool>()) {
				k.erase(id);
			} else {
				k[id] = false;
			}
			if (k.empty()) {
				file.erase("knobs");
			} else {
				file["knobs"] = k;
			}
			return true;
		});
	}
	if (part.size() == 3 && part[1] == "knob") {
		const std::string id = part[2];
		if (knobs::is_model(id)) {
			return false; // (Stage 362) the model's knobs are the bench's alone
		}
		const json bench_k = knob_in(author.file, id);
		const bool bench_on = !bench_k.is_boolean() || bench_k.get<bool>();
		return inspect_edit([&](json &spec, std::string &) {
			json k = spec.contains("knobs") && spec.at("knobs").is_object() ? spec.at("knobs") : json::object();
			if (k.contains(id)) {
				k.erase(id);
			} else {
				k[id] = !bench_on;
			}
			if (k.empty()) {
				spec.erase("knobs");
			} else {
				spec["knobs"] = k;
			}
			return true;
		});
	}
	if (name == "inspect:bench:readings") {
		return file_edit([&](json &file, std::string &) {
			if (file.value("readings", "truth") == "instruments") {
				file.erase("readings");
			} else {
				file["readings"] = "instruments";
			}
			return true;
		});
	}
	if (part.size() == 4 && part[1] == "bench" && part[2] == "limit") {
		for (const Choice &c : limit_choices()) {
			if (part[3] != c.key) {
				continue;
			}
			return file_edit([&](json &file, std::string &) {
				json limits = file.contains("limits") ? file.at("limits") : json::object();
				const std::string now = limit_value(limits, c);
				size_t i = 0;
				while (i < c.values.size() && c.values[i] != now) {
					++i;
				}
				const std::string next = c.values[(i + 1) % c.values.size()];
				if (next == c.values.front()) {
					limits.erase(c.key);
				} else if (next == "true" || next == "false") {
					limits[c.key] = next == "true";
				} else {
					limits[c.key] = next;
				}
				if (limits.empty()) {
					file.erase("limits");
				} else {
					file["limits"] = limits;
				}
				return true;
			});
		}
		return false;
	}
	if (part[1] == "celsius" && part.size() == 4) {
		const int k = std::atoi(part[3].c_str());
		const double room = lab_view.room_celsius;
		return inspect_edit([&](json &spec, std::string &) {
			const double was = spec.contains("celsius") ? spec.at("celsius").get<double>() : room;
			spec["celsius"] = number_of(std::round((was + (k == -2 ? -10.0 : k == -1 ? -1.0 : k == 1 ? 1.0 : 10.0)) * 1e6) / 1e6);
			return true;
		});
	}
	if (name == "inspect:alternatives") {
		author.inspect.alt = 0;
		return inspect_edit([&](json &spec, std::string &) {
			json first = spec.contains("contents") ? spec.at("contents") : json::object();
			spec.erase("contents");
			spec["one_of"] = json::array({ first });
			return true;
		});
	}
	if (name == "inspect:alt:add") {
		const bool added_one = inspect_edit([&](json &spec, std::string &) {
			json &alts = spec.at("one_of");
			alts.push_back(alts.at(static_cast<size_t>(std::clamp(alt, 0, static_cast<int>(alts.size()) - 1))));
			return true;
		});
		if (added_one) {
			author.inspect.alt = static_cast<int>(inspected_spec()->at("one_of").size()) - 1;
		}
		return true;
	}
	if (part[1] == "alt" && part.size() == 4 && part[2] == "remove") {
		const size_t i = static_cast<size_t>(std::atoi(part[3].c_str()));
		inspect_edit([&](json &spec, std::string &) {
			json &alts = spec.at("one_of");
			if (i < alts.size()) {
				alts.erase(i);
			}
			if (alts.size() == 1) {
				spec["contents"] = alts.at(0);
				spec.erase("one_of");
			} else if (alts.empty()) {
				spec.erase("one_of");
			}
			return true;
		});
		author.inspect.alt = std::max(0, alt - (static_cast<int>(i) <= alt ? 1 : 0));
		return true;
	}
	if (part[1] == "alt" && part.size() == 3) {
		author.inspect.alt = std::atoi(part[2].c_str());
		return true;
	}
	if (part[1] == "add" && part.size() == 3) {
		const std::string s = part[2];
		const json jar = jar_amount(*lab->tables().species, s);
		inspect_edit([&](json &spec, std::string &) {
			json *matter = matter_of(spec, alt);
			if (matter == nullptr) {
				spec["contents"] = json::object();
				matter = &spec.at("contents");
			}
			if (!matter->contains(s)) {
				(*matter)[s] = jar;
			}
			return true;
		});
		if (const json *spec = inspected_spec(); spec != nullptr && matter_of(*spec, alt) != nullptr && matter_of(*spec, alt)->contains(s)) {
			const json &a = matter_of(*spec, alt)->at(s);
			if (!ranged(a)) {
				author.inspect = Author::Inspect{ item, "inspect:amount:" + s, shown_number(a.at(unit_of(a)).get<double>()), true, alt };
			}
		}
		return true;
	}
	if (part.size() < 3) {
		return false;
	}
	const std::string s = part[2];
	const chem::SpeciesTable &table = *lab->tables().species;
	const auto on_amount = [&](const std::function<bool(json &amount, std::string &why)> &change) {
		return inspect_edit([&](json &spec, std::string &why) {
			json *matter = matter_of(spec, alt);
			if (matter == nullptr || !matter->contains(s)) {
				return true;
			}
			return change(matter->at(s), why);
		});
	};
	if (part[1] == "remove") {
		return inspect_edit([&](json &spec, std::string &) {
			json *matter = matter_of(spec, alt);
			if (matter != nullptr) {
				matter->erase(s);
				if (matter->empty() && spec.contains("contents")) {
					spec.erase("contents");
				}
			}
			return true;
		});
	}
	if (part[1] == "range") {
		return on_amount([&](json &a, std::string &) {
			const std::string unit = unit_of(a);
			if (ranged(a)) {
				a[unit] = number_of(six_figures((a.at(unit).at(0).get<double>() + a.at(unit).at(1).get<double>()) / 2.0));
			} else {
				const double v = a.at(unit).get<double>();
				a[unit] = json::array({ number_of(v), number_of(six_figures(1.5 * v)) });
			}
			return true;
		});
	}
	if (part[1] == "unit") {
		const chem::SpeciesId sid = table.find(s);
		const double molar_g = table.has(sid) ? static_cast<double>(table.molar_mass_ug(sid)) / 1e6 : 0.0;
		return on_amount([&](json &a, std::string &why) {
			const std::string from = unit_of(a), to = from == "g" ? "mol" : "g";
			if (!(molar_g > 0.0)) {
				why = s + " has no molar mass to turn its unit by";
				return false;
			}
			const auto turn = [&](double value) { return number_of(six_figures(from == "g" ? value / molar_g : value * molar_g)); };
			json turned = ranged(a) ? json::array({ turn(a.at(from).at(0).get<double>()), turn(a.at(from).at(1).get<double>()) }) : turn(a.at(from).get<double>());
			a.erase(from);
			a[to] = turned;
			return true;
		});
	}
	if (part[1] == "nudge") {
		const bool end = part.size() == 5;
		const std::string which = end ? part[3] : std::string();
		const int k = std::atoi(part[end ? 4 : 3].c_str());
		if (k < -3 || k > 3 || k == 0) {
			return false;
		}
		return on_amount([&](json &a, std::string &why) {
			const std::string unit = unit_of(a);
			double steps[3];
			steps_of(unit, steps);
			const double step = steps[k < 0 ? k + 3 : 3 - k];
			json &value = end ? a.at(unit).at(which == "lo" ? 0 : 1) : a.at(unit);
			const double next = std::round((value.get<double>() + (k < 0 ? -step : step)) / step) * step;
			if (!(next > 0.0)) {
				why = "an amount above 0: take a species out by its x";
				return false;
			}
			value = number_of(next);
			if (end && a.at(unit).at(0).get<double>() > a.at(unit).at(1).get<double>()) {
				why = "its low is above its high";
				return false;
			}
			return true;
		});
	}
	return false;
}

// a field's Enter: what was typed, kept
auto Ui::Impl::inspect_commit(const Author::Inspect &was) -> void {
	const std::vector<std::string> part = split(was.field, ':');
	const int alt = was.alt;
	if (was.field == "inspect:label") {
		inspect_edit([&](json &spec, std::string &) {
			if (was.typed.empty()) {
				spec.erase("label");
			} else {
				spec["label"] = was.typed;
			}
			return true;
		});
	} else if (was.field == "inspect:celsius") {
		inspect_edit([&](json &spec, std::string &why) {
			double c = 0.0;
			if (was.typed.empty()) {
				spec.erase("celsius"); // (the room's)
				return true;
			}
			if (!parse_number(was.typed, c)) {
				why = "\"" + was.typed + "\" is not a temperature";
				return false;
			}
			spec["celsius"] = number_of(c);
			return true;
		});
	} else if (part.size() >= 3 && part[1] == "amount") {
		const std::string s = part[2], end = part.size() == 4 ? part[3] : std::string();
		inspect_edit([&](json &spec, std::string &why) {
			double v = 0.0;
			if (!parse_number(was.typed, v) || !(v > 0.0)) {
				why = "an amount above 0: take a species out by its x";
				return false;
			}
			json *matter = matter_of(spec, alt);
			if (matter == nullptr || !matter->contains(s)) {
				return true;
			}
			json &a = matter->at(s);
			const std::string unit = unit_of(a);
			if (end.empty()) {
				a[unit] = number_of(v);
				return true;
			}
			a[unit][end == "lo" ? 0 : 1] = number_of(v);
			if (a.at(unit).at(0).get<double>() > a.at(unit).at(1).get<double>()) {
				why = "its low is above its high";
				return false;
			}
			return true;
		});
	} else if (was.field == "inspect:add") {
		const Author::Inspect now = author.inspect;
		author.inspect = was;
		const std::vector<std::string> found = inspect_matches(); // (Enter: the first found, as a press on it)
		author.inspect = now;
		if (!found.empty()) {
			inspect_button("inspect:add:" + found.front());
		}
	} else if (was.field == "inspect:bench:seed") {
		file_edit([&](json &file, std::string &why) {
			char *stop = nullptr;
			const unsigned long long seed = std::strtoull(was.typed.c_str(), &stop, 10);
			if (was.typed.empty() || stop == nullptr || *stop != '\0') {
				why = "a seed is a whole number, 0 or more";
				return false;
			}
			if (seed == 0) {
				file.erase("seed");
			} else {
				file["seed"] = static_cast<uint64_t>(seed);
			}
			return true;
		});
	} else if (part.size() == 4 && part[1] == "bench" && part[2] == "limit") {
		const std::string key = part[3];
		file_edit([&](json &file, std::string &why) {
			json limits = file.contains("limits") ? file.at("limits") : json::object();
			if (was.typed.empty()) {
				limits.erase(key);
			} else if (key == "speed_most") {
				double v = 0.0;
				if (!parse_number(was.typed, v)) {
					why = "\"" + was.typed + "\" is not a speed";
					return false;
				}
				limits[key] = number_of(v);
			} else {
				limits[key] = was.typed;
			}
			if (limits.empty()) {
				file.erase("limits");
			} else {
				file["limits"] = limits;
			}
			return true;
		});
	}
}

auto Ui::Impl::inspect_press(float x, float y) -> bool {
	if (inspected() < 0 && !bench_inspected()) {
		author.inspect = Author::Inspect{};
		return false;
	}
	const std::string item = inspected() >= 0 ? view.items[static_cast<size_t>(inspected())].id : std::string();
	const int alt = author.inspect.alt;
	const bool knobs = author.inspect.knobs && author.inspect.item == item; // (Stage 269: its knobs stay shown)
	for (const Widget &w : inspector_layout()) {
		if (w.name.empty() || !w.r.has(x, y)) {
			continue;
		}
		if (w.kind == Widget::Field) {
			const bool again = w.name == "inspect:add" && author.inspect.field == "inspect:add";
			author.inspect = Author::Inspect{ item, w.name, again ? author.inspect.typed : w.value, !again && w.name != "inspect:add", alt, knobs };
			return true;
		}
		author.inspect = Author::Inspect{ item, "", "", true, alt, knobs };
		inspect_button(w.name);
		return true;
	}
	// a press elsewhere: the field left, what was typed in it dropped
	author.inspect = Author::Inspect{ item, "", "", true, alt, knobs };
	return false;
}

auto Ui::Impl::type_inspector(Ui::Key key, uint32_t codepoint) -> bool {
	Author::Inspect &in = author.inspect;
	const int index = inspected();
	const std::string item = index >= 0 ? view.items[static_cast<size_t>(index)].id : std::string();
	if (in.field.empty() || (index < 0 && !bench_inspected()) || item != in.item) {
		in.field.clear();
		return false;
	}
	if (key == Ui::KeyEscape) {
		in.field.clear();
		in.typed.clear();
		return true;
	}
	if (in.fresh && (key == Ui::KeyBackspace || key == Ui::KeyText)) {
		in.fresh = false;
		in.typed.clear(); // (the first key: what was shown makes way)
		if (key == Ui::KeyBackspace) {
			return true;
		}
	}
	if (key == Ui::KeyBackspace) {
		while (!in.typed.empty() && (static_cast<unsigned char>(in.typed.back()) & 0xC0) == 0x80) {
			in.typed.pop_back();
		}
		if (!in.typed.empty()) {
			in.typed.pop_back();
		}
		return true;
	}
	if (key == Ui::KeyText) {
		if (numeric(in.field)) {
			const bool sign = in.field == "inspect:celsius";
			if (((codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == 'e' || (codepoint == '-' && sign)) && in.typed.size() < 16) {
				in.typed += static_cast<char>(codepoint);
			}
			return true;
		}
		if (codepoint < 32 || codepoint == 127 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
			return true;
		}
		const std::string typed = in.typed + utf8_text(codepoint);
		if (typed.size() <= TEXT_MOST && allowed_text(typed)) {
			in.typed = typed;
		}
		return true;
	}
	if (key != Ui::KeyEnter) {
		return true;
	}
	const Author::Inspect was = in;
	in.field.clear();
	in.typed.clear();
	inspect_commit(was);
	return true;
}

auto Ui::Impl::paint_inspector() -> void {
	const Author::Inspect &in = author.inspect;
	for (const Widget &w : inspector_layout()) {
		switch (w.kind) {
		case Widget::Text:
			text(w.r.x, w.r.y, w.label, w.color, w.size);
			break;
		case Widget::Button:
			button(w.r, w.label, w.on, 15);
			break;
		case Widget::Field: {
			const bool typing = in.field == w.name;
			rect_fill(w.r, typing ? rgba(30, 30, 30) : rgba(24, 24, 24));
			outline(w.r, typing ? GUIDE : GRID, typing ? 2.0f : 1.0f);
			const std::string shown = typing ? (in.fresh ? w.value : in.typed) + (in.fresh ? "" : "_") : w.label;
			text(w.r.x + 8, w.r.y + w.r.h / 2 + 6, shown, typing || !w.value.empty() ? INK : DIM, 16);
			break;
		}
		}
	}
}

} // namespace lab
