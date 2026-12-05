// the author mode's inspector (Stage 227, GAME_SPEC §13.11; docs/TDD_227_INSPECTOR.md): a chosen bench item's label,
// temperature and contents, the file's own values, edited in the readout; each edit the file's, opened again
#include "ui_impl.hpp"

#include "lab/search.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <string_view>

namespace lab {

namespace {

using json = nlohmann::json;

constexpr int MATCHES_MOST = 8;
constexpr size_t LABEL_MOST = 60;
constexpr float ROW_H = 80.0f; // a species' row: its name, then its field and nudges

// where the inspector's rows begin, under its title, label and temperature
constexpr float TOP = READOUT.y;
constexpr float CONTENTS_Y = TOP + 204.0f;

// a number as the file keeps it: whole where it is whole, else its value
json number_of(double x) {
	if (std::fabs(x) < 1e15 && x == std::floor(x)) {
		return static_cast<int64_t>(x);
	}
	return x;
}

// a number as the field shows it: six figures at most
std::string shown_number(double x) {
	return text_of("%.6g", x);
}

bool parse_number(const std::string &text, double &out) {
	if (text.empty()) {
		return false;
	}
	char *end = nullptr;
	out = std::strtod(text.c_str(), &end);
	return end != nullptr && *end == '\0' && std::isfinite(out);
}

// the amount's unit ("g" or "mol") and whether it is a range: an unknown, edited in the unknowns' stage
std::string unit_of(const json &amount) {
	return amount.is_object() && amount.contains("mol") ? "mol" : "g";
}

bool ranged(const json &amount) {
	const std::string u = unit_of(amount);
	return amount.is_object() && amount.contains(u) && amount.at(u).is_array();
}

// a matter's keys an item holds other than its contents: its layers, its sides, its alternatives
std::string other_matter(const json &spec) {
	return spec.contains("layers") ? "layers" : spec.contains("sides") ? "sides" : spec.contains("one_of") ? "alternatives" : "";
}

// the nudges' steps, largest first (GAME_SPEC §13.3's)
void steps_of(const std::string &unit, double out[3]) {
	scales(Quantity{ "", unit == "mol" ? "mol" : "mass_g", unit == "mol" ? "mol" : "g" }, out);
}

std::string utf8_of(uint32_t codepoint) {
	std::string ch;
	if (codepoint < 0x80) {
		ch = std::string(1, static_cast<char>(codepoint));
	} else if (codepoint < 0x800) {
		ch = { static_cast<char>(0xC0 | (codepoint >> 6)), static_cast<char>(0x80 | (codepoint & 0x3F)) };
	} else if (codepoint < 0x10000) {
		ch = { static_cast<char>(0xE0 | (codepoint >> 12)), static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)), static_cast<char>(0x80 | (codepoint & 0x3F)) };
	} else {
		ch = { static_cast<char>(0xF0 | (codepoint >> 18)), static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)), static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)),
			static_cast<char>(0x80 | (codepoint & 0x3F)) };
	}
	return ch;
}

} // namespace

auto Ui::Impl::inspected() const -> int {
	if (!author.on || selected < 0 || selected >= supply_base || selected >= static_cast<int>(view.items.size()) || draft.edit != Draft::None) {
		return -1;
	}
	const ItemView &v = view.items[static_cast<size_t>(selected)];
	if (v.kind != "vessel" && v.kind != "balloon" && v.kind != "stopper") {
		return -1;
	}
	return inspected_spec() != nullptr ? selected : -1;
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

// the species of its contents, as the file's keys are (none where its matter is layers, sides or alternatives)
auto Ui::Impl::inspect_species() const -> std::vector<std::string> {
	std::vector<std::string> out;
	const json *spec = inspected_spec();
	if (spec == nullptr || !other_matter(*spec).empty() || !spec->contains("contents") || !spec->at("contents").is_object()) {
		return out;
	}
	for (const auto &entry : spec->at("contents").items()) {
		out.push_back(entry.key());
	}
	return out;
}

// the species a jar holds whose id, its words or its formula match what is typed in the add's field, nearest first
auto Ui::Impl::inspect_matches() const -> std::vector<std::string> {
	std::vector<std::string> out;
	if (author.inspect.focus != Author::Inspect::Add || author.inspect.typed.empty()) {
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

// each of the inspector's places by its locate name: "inspect:label", "inspect:celsius", "inspect:celsius:nudge:K"
// (K -2, -1, 1, 2), "inspect:amount:S", "inspect:unit:S", "inspect:nudge:S:K" (K -3..-1, 1..3), "inspect:remove:S",
// "inspect:add", "inspect:add:S"
auto Ui::Impl::inspect_rect(std::string_view what, Rect &r) const -> bool {
	const int index = inspected();
	if (index < 0 || what.substr(0, 8) != "inspect:") {
		return false;
	}
	const float x = READOUT.x;
	const json &spec = *inspected_spec();
	const bool vessel = view.items[static_cast<size_t>(index)].kind == "vessel";
	const std::string_view rest = what.substr(8);
	if (rest == "label") {
		r = Rect{ x + 130, TOP + 74, 374, 32 };
		return true;
	}
	if (vessel && rest == "celsius") {
		r = Rect{ x + 130, TOP + 118, 110, 32 };
		return true;
	}
	if (vessel && rest.substr(0, 14) == "celsius:nudge:") {
		const int k = std::atoi(std::string(rest.substr(14)).c_str());
		if (k < -2 || k > 2 || k == 0) {
			return false;
		}
		const int slot = k < 0 ? k + 2 : k + 1; // -2 -1 | 1 2
		r = Rect{ x + 250 + static_cast<float>(slot) * 64, TOP + 118, 58, 32 };
		return true;
	}
	const std::vector<std::string> rows = inspect_species();
	const float add_y = CONTENTS_Y + static_cast<float>(rows.size()) * ROW_H + (other_matter(spec).empty() ? 0.0f : 40.0f);
	if (rest == "add") {
		r = Rect{ x + 16, add_y + 26, 488, 32 };
		return other_matter(spec).empty();
	}
	if (rest.substr(0, 4) == "add:") {
		const std::vector<std::string> found = inspect_matches();
		for (size_t i = 0; i < found.size(); ++i) {
			const Rect row{ x + 16, add_y + 66 + static_cast<float>(i) * 34, 488, 30 };
			if (found[i] == rest.substr(4) && row.y + row.h <= READOUT.y + READOUT.h) {
				r = row;
				return true;
			}
		}
		return false;
	}
	for (size_t i = 0; i < rows.size(); ++i) {
		const float y = CONTENTS_Y + static_cast<float>(i) * ROW_H;
		const std::string &s = rows[i];
		const bool fixed = ranged(spec.at("contents").at(s));
		if (rest == "remove:" + s) {
			r = Rect{ x + 448, y, 56, 28 };
			return true;
		}
		if (fixed) {
			continue;
		}
		if (rest == "unit:" + s) {
			r = Rect{ x + 384, y, 56, 28 };
			return true;
		}
		if (rest == "amount:" + s) {
			r = Rect{ x + 16, y + 36, 150, 32 };
			return true;
		}
		const std::string nudge = "nudge:" + s + ":";
		if (rest.substr(0, nudge.size()) == nudge) {
			const int k = std::atoi(std::string(rest.substr(nudge.size())).c_str());
			if (k < -3 || k > 3 || k == 0) {
				return false;
			}
			const int slot = k < 0 ? k + 3 : k + 2; // -3 -2 -1 | 1 2 3
			r = Rect{ x + 176 + static_cast<float>(slot) * 55, y + 36, 50, 32 };
			return true;
		}
	}
	return false;
}

// an edit of the chosen item's spec: the file with it, opened again; refused (by the change, or by the opening), the
// file before it stays and why is said
auto Ui::Impl::inspect_edit(const std::function<bool(json &item, std::string &why)> &change) -> bool {
	const json *spec = inspected_spec();
	if (spec == nullptr) {
		return false;
	}
	const std::string id = spec->value("id", "");
	json next = author.file;
	std::string why;
	for (json &j : next.at("items")) {
		if (j.value("id", "") == id && j.contains("at")) {
			if (!change(j, why)) {
				message = why;
				return false;
			}
			break;
		}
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

auto Ui::Impl::inspect_press(float x, float y) -> bool {
	const int index = inspected();
	if (index < 0) {
		author.inspect = Author::Inspect{};
		return false;
	}
	const std::string id = view.items[static_cast<size_t>(index)].id;
	const auto hit = [&](const std::string &name) {
		Rect r;
		return inspect_rect(name, r) && r.has(x, y);
	};
	const auto focus_on = [&](Author::Inspect::Field f, const std::string &species, const std::string &text) {
		author.inspect = Author::Inspect{ id, f, species, text, text.empty() || f != Author::Inspect::Add };
		return true;
	};
	const json &spec = *inspected_spec();
	if (hit("inspect:label")) {
		return focus_on(Author::Inspect::Label, "", spec.value("label", ""));
	}
	if (hit("inspect:celsius")) {
		return focus_on(Author::Inspect::Celsius, "", spec.contains("celsius") ? shown_number(spec.at("celsius").get<double>()) : std::string());
	}
	for (const int k : { -2, -1, 1, 2 }) {
		if (hit("inspect:celsius:nudge:" + std::to_string(k))) {
			author.inspect = Author::Inspect{};
			const double room = lab_view.room_celsius;
			inspect_edit([&](json &item, std::string &) {
				const double was = item.contains("celsius") ? item.at("celsius").get<double>() : room;
				item["celsius"] = number_of(std::round((was + (k == -2 ? -10.0 : k == -1 ? -1.0 : k == 1 ? 1.0 : 10.0)) * 1e6) / 1e6);
				return true;
			});
			return true;
		}
	}
	if (hit("inspect:add")) {
		return focus_on(Author::Inspect::Add, "", author.inspect.focus == Author::Inspect::Add ? author.inspect.typed : std::string());
	}
	for (const std::string &s : inspect_matches()) {
		if (hit("inspect:add:" + s)) {
			author.inspect = Author::Inspect{};
			const json jar = jar_amount(*lab->tables().species, s);
			inspect_edit([&](json &item, std::string &) {
				if (!item.contains("contents") || !item.at("contents").is_object()) {
					item["contents"] = json::object();
				}
				if (!item.at("contents").contains(s)) {
					item["contents"][s] = jar;
				}
				return true;
			});
			Rect r;
			if (inspect_rect("inspect:amount:" + s, r)) {
				const json *now = inspected_spec();
				const json &a = now->at("contents").at(s);
				author.inspect = Author::Inspect{ id, Author::Inspect::Amount, s, shown_number(a.at(unit_of(a)).get<double>()), true };
			}
			return true;
		}
	}
	for (const std::string &s : inspect_species()) {
		const json &held = spec.at("contents").at(s);
		if (hit("inspect:remove:" + s)) {
			author.inspect = Author::Inspect{};
			inspect_edit([&](json &item, std::string &) {
				item.at("contents").erase(s);
				if (item.at("contents").empty()) {
					item.erase("contents");
				}
				return true;
			});
			return true;
		}
		if (hit("inspect:amount:" + s)) {
			return focus_on(Author::Inspect::Amount, s, shown_number(held.at(unit_of(held)).get<double>()));
		}
		if (hit("inspect:unit:" + s)) {
			author.inspect = Author::Inspect{};
			const chem::SpeciesTable &table = *lab->tables().species;
			const chem::SpeciesId sid = table.find(s);
			const double molar_g = table.has(sid) ? static_cast<double>(table.molar_mass_ug(sid)) / 1e6 : 0.0;
			inspect_edit([&](json &item, std::string &why) {
				json &a = item.at("contents").at(s);
				const std::string from = unit_of(a), to = from == "g" ? "mol" : "g";
				if (!(molar_g > 0.0)) {
					why = s + " has no molar mass to turn its unit by";
					return false;
				}
				const double value = a.at(from).get<double>();
				const double turned = from == "g" ? value / molar_g : value * molar_g;
				a.erase(from);
				a[to] = number_of(std::stod(text_of("%.6g", turned)));
				return true;
			});
			return true;
		}
		for (const int k : { -3, -2, -1, 1, 2, 3 }) {
			if (hit("inspect:nudge:" + s + ":" + std::to_string(k))) {
				author.inspect = Author::Inspect{};
				inspect_edit([&](json &item, std::string &why) {
					json &a = item.at("contents").at(s);
					const std::string unit = unit_of(a);
					double steps[3];
					steps_of(unit, steps);
					const double step = steps[k < 0 ? k + 3 : 3 - k];
					const double next = std::round((a.at(unit).get<double>() + (k < 0 ? -step : step)) / step) * step;
					if (!(next > 0.0)) {
						why = "an amount above 0: take a species out by its x";
						return false;
					}
					a[unit] = number_of(std::stod(text_of("%.10g", next)));
					return true;
				});
				return true;
			}
		}
	}
	// a press elsewhere: the field left, what was typed in it dropped
	author.inspect = Author::Inspect{};
	return false;
}

auto Ui::Impl::type_inspector(Ui::Key key, uint32_t codepoint) -> bool {
	Author::Inspect &in = author.inspect;
	const int index = inspected();
	if (in.focus == Author::Inspect::None || index < 0 || view.items[static_cast<size_t>(index)].id != in.item) {
		in = Author::Inspect{};
		return false;
	}
	if (key == Ui::KeyEscape) {
		in = Author::Inspect{};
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
		const bool number = in.focus == Author::Inspect::Celsius || in.focus == Author::Inspect::Amount;
		if (number) {
			if (((codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == 'e' || (codepoint == '-' && in.focus == Author::Inspect::Celsius)) && in.typed.size() < 16) {
				in.typed += static_cast<char>(codepoint);
			}
			return true;
		}
		if (codepoint < 32 || codepoint == 127 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
			return true;
		}
		const std::string typed = in.typed + utf8_of(codepoint);
		if (typed.size() <= LABEL_MOST && allowed_text(typed)) {
			in.typed = typed;
		}
		return true;
	}
	if (key != Ui::KeyEnter) {
		return true;
	}
	const Author::Inspect was = in;
	in = Author::Inspect{};
	switch (was.focus) {
	case Author::Inspect::Label:
		inspect_edit([&](json &item, std::string &) {
			if (was.typed.empty()) {
				item.erase("label");
			} else {
				item["label"] = was.typed;
			}
			return true;
		});
		break;
	case Author::Inspect::Celsius:
		inspect_edit([&](json &item, std::string &why) {
			double c = 0.0;
			if (was.typed.empty()) {
				item.erase("celsius"); // (the room's)
				return true;
			}
			if (!parse_number(was.typed, c)) {
				why = "\"" + was.typed + "\" is not a temperature";
				return false;
			}
			item["celsius"] = number_of(c);
			return true;
		});
		break;
	case Author::Inspect::Amount:
		inspect_edit([&](json &item, std::string &why) {
			double v = 0.0;
			if (!parse_number(was.typed, v) || !(v > 0.0)) {
				why = "an amount above 0: take a species out by its x";
				return false;
			}
			json &a = item.at("contents").at(was.species);
			a[unit_of(a)] = number_of(v);
			return true;
		});
		break;
	case Author::Inspect::Add: {
		in = was; // (Enter: the first found, as a press on it)
		const std::vector<std::string> found = inspect_matches();
		if (Rect r; !found.empty() && inspect_rect("inspect:add:" + found.front(), r)) {
			inspect_press(r.x + r.w / 2, r.y + r.h / 2);
		}
		break;
	}
	case Author::Inspect::None:
		break;
	}
	return true;
}

auto Ui::Impl::paint_inspector() -> void {
	const int index = inspected();
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const json &spec = *inspected_spec();
	const Author::Inspect &in = author.inspect;
	const float x = READOUT.x;
	const auto field = [&](const std::string &name, const std::string &value, bool focused, const std::string &empty) {
		Rect r;
		if (!inspect_rect(name, r)) {
			return;
		}
		rect_fill(r, focused ? rgba(30, 30, 30) : rgba(24, 24, 24));
		outline(r, focused ? GUIDE : GRID, focused ? 2.0f : 1.0f);
		text(r.x + 8, r.y + r.h / 2 + 6, value.empty() && !focused ? empty : value + (focused && !author.inspect.fresh ? "_" : ""), value.empty() && !focused ? DIM : INK, 16);
	};
	const auto pressable = [&](const std::string &name, const std::string &label) {
		Rect r;
		if (inspect_rect(name, r)) {
			button(r, label, false, 15);
		}
	};
	const auto focused = [&](Author::Inspect::Field f, const std::string &species = {}) { return in.focus == f && in.item == v.id && in.species == species; };
	text(x + 16, TOP + 40, v.id + " (" + (v.glassware.empty() ? v.kind : v.glassware) + (v.kind == "vessel" ? text_of(", %.0f mL)", v.nominal_ml) : std::string(")")), INK, 20);
	text(x + 16, TOP + 62, "its file's values: click one to type it; Enter keeps it, Escape leaves it", DIM, 14);
	text(x + 16, TOP + 96, "label", INK, 16);
	field("inspect:label", focused(Author::Inspect::Label) ? in.typed : spec.value("label", ""), focused(Author::Inspect::Label), "none");
	if (v.kind == "vessel") {
		text(x + 16, TOP + 140, "temperature", INK, 16);
		field("inspect:celsius", focused(Author::Inspect::Celsius) ? in.typed : spec.contains("celsius") ? shown_number(spec.at("celsius").get<double>()) + " C" : std::string(),
				focused(Author::Inspect::Celsius), text_of("the room's (%.0f C)", lab_view.room_celsius));
		pressable("inspect:celsius:nudge:-2", "-10");
		pressable("inspect:celsius:nudge:-1", "-1");
		pressable("inspect:celsius:nudge:1", "+1");
		pressable("inspect:celsius:nudge:2", "+10");
	}
	text(x + 16, CONTENTS_Y - 14, "contents", INK, 16);
	if (const std::string other = other_matter(spec); !other.empty()) {
		text(x + 16, CONTENTS_Y + 16, "its matter is in " + other + ": edited with the unknowns, a later stage", DIM, 14);
	}
	const chem::SpeciesTable &table = *lab->tables().species;
	const auto named = [&](const std::string &s) {
		const chem::SpeciesId id = table.find(s);
		if (!table.has(id)) {
			return s;
		}
		const chem::SpeciesDef &d = table.species(id);
		const char *phase = d.phase == chem::Phase::Solid ? "s" : d.phase == chem::Phase::Liquid ? "l" : d.phase == chem::Phase::Aqueous ? "aq" : "g";
		return std::string(d.formula) + "(" + phase + ")  " + s;
	};
	const std::vector<std::string> rows = inspect_species();
	for (size_t i = 0; i < rows.size(); ++i) {
		const float y = CONTENTS_Y + static_cast<float>(i) * ROW_H;
		const std::string &s = rows[i];
		const json &a = spec.at("contents").at(s);
		const std::string unit = unit_of(a);
		text(x + 16, y + 20, named(s), INK, 16);
		pressable("inspect:remove:" + s, "x");
		if (ranged(a)) {
			text(x + 16, y + 58, shown_number(a.at(unit).at(0).get<double>()) + " to " + shown_number(a.at(unit).at(1).get<double>()) + " " + unit + ": an unknown, edited later", DIM, 15);
			continue;
		}
		pressable("inspect:unit:" + s, unit);
		field("inspect:amount:" + s, focused(Author::Inspect::Amount, s) ? in.typed : shown_number(a.at(unit).get<double>()) + " " + unit, focused(Author::Inspect::Amount, s), "");
		double steps[3];
		steps_of(unit, steps);
		for (const int k : { -3, -2, -1, 1, 2, 3 }) {
			const double step = steps[k < 0 ? k + 3 : 3 - k];
			std::string label = text_of(step >= 1.0 ? "%.0f" : "%g", step);
			label = label.rfind("0.", 0) == 0 ? label.substr(1) : label;
			pressable("inspect:nudge:" + s + ":" + std::to_string(k), (k < 0 ? "-" : "+") + label);
		}
	}
	Rect add;
	if (inspect_rect("inspect:add", add)) {
		text(x + 16, add.y - 10, "add a species: type its name or formula", INK, 15);
		field("inspect:add", focused(Author::Inspect::Add) ? in.typed : std::string(), focused(Author::Inspect::Add), "search");
		for (const std::string &s : inspect_matches()) {
			Rect r;
			if (inspect_rect("inspect:add:" + s, r)) {
				button(r, named(s), false, 15);
			}
		}
	}
}

} // namespace lab
