// The report's quantity picker's steps (Stage 240, GAME_SPEC §13.11; lab/quantity_pick.hpp).
#include "lab/quantity_pick.hpp"

#include "lab/conditions.hpp"
#include "lab/search.hpp"

#include <algorithm>
#include <utility>

namespace lab {

namespace {

// (Stage 302, GAME_SPEC §13.20) "ideal.flask": a pair's ideal lab's item, as an expression reads it; the lab it is of
// and its own id
const LabView &lab_of(const LabView &view, const std::string &name, std::string &id) {
	const bool of_ideal = view.ideal != nullptr && name.compare(0, 6, "ideal.") == 0 && item_of(view, "ideal") == nullptr;
	id = of_ideal ? name.substr(6) : name;
	return of_ideal ? *view.ideal : view;
}

const TubingView *tubing_of(const LabView &whole, const std::string &named) {
	std::string name;
	const LabView &view = lab_of(whole, named, name);
	for (const TubingView &t : view.tubings) {
		if (t.id == name) {
			return &t;
		}
	}
	return nullptr;
}

// an item on the bench by its id, or a supply by the id its first copy takes (Stage 61)
const ItemView *picked(const LabView &whole, const std::string &named) {
	std::string name;
	const LabView &view = lab_of(whole, named, name);
	if (const ItemView *v = item_of(view, name); v != nullptr) {
		return v;
	}
	for (const ItemView &v : view.supplies) {
		if (v.id == name) {
			return &v;
		}
	}
	return nullptr;
}

// a name an expression reads: a word of lowercase letters, digits and underscores (a tubing laid between two items
// unnamed is "a~b": no quantity's name)
bool plain(const std::string &name) {
	return !name.empty() && std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }) && !(name[0] >= '0' && name[0] <= '9');
}

// a vessel's quantities by its kind, with what it reads once it holds a liquid (Stages 43, 45, 65)
std::vector<std::string> vessel_whats(const ItemView &item) {
	std::vector<std::string> out = quantities_of_kind(item, QuantityKind::Vessel);
	if (item.kind != "vessel") {
		return out;
	}
	static const char *const ORDER[] = { "celsius", "reading_c", "kpa", "plunger_ml", "ph", "us_cm", "bubbles_cm", "lightness", "scale_ml", "mark_off_ml", "mass_g", "liquid_ml", "solid_ml", "suspended", "cloud_ml", "boundary_ml", "condensed_ml", "gas_ml" };
	std::vector<std::string> ordered;
	for (const char *w : ORDER) {
		const std::string what(w);
		if (std::find(out.begin(), out.end(), what) != out.end() || what == "ph" || what == "us_cm" || what == "bubbles_cm" || what == "suspended" || what == "cloud_ml") { // (Stage 474: solids held up, once it holds some)
			ordered.push_back(what);
		}
	}
	return ordered;
}

} // namespace

std::vector<std::string> pick_items(const LabView &view) {
	std::vector<std::string> out;
	const auto add = [&](const std::string &id) {
		if (plain(id) && std::find(out.begin(), out.end(), id) == out.end()) {
			out.push_back(id);
		}
	};
	for (const ItemView &v : view.items) {
		if (v.place != "trash") {
			add(v.id);
		}
	}
	for (const ItemView &v : view.supplies) {
		add(v.id);
	}
	for (const TubingView &t : view.tubings) {
		add(t.id);
	}
	// (Stage 302) a pair's ideal lab's, after this lab's: "ideal.flask"
	if (view.ideal != nullptr && item_of(view, "ideal") == nullptr) {
		for (const std::string &id : pick_items(*view.ideal)) {
			out.push_back("ideal." + id);
		}
	}
	return out;
}

std::vector<std::string> pick_kinds(const LabView &view, const std::string &name) {
	std::vector<std::string> out;
	const ItemView *item = picked(view, name);
	if (item == nullptr) {
		if (tubing_of(view, name) != nullptr) {
			out.emplace_back("other");
		}
		return out;
	}
	if (item->kind == "vessel" || item->kind == "balloon" || !materials_of(*item).empty()) { // (a spirit burner's fuel)
		out.emplace_back("material");
	}
	if (!vessel_whats(*item).empty()) {
		out.emplace_back("vessel");
	}
	if (!quantities_of_kind(*item, QuantityKind::Other).empty()) {
		out.emplace_back("other");
	}
	return out;
}

std::vector<std::string> pick_whats(const LabView &view, const std::string &name, const std::string &kind, const chem::SpeciesTable &table, const std::string &search, size_t most) {
	const ItemView *item = picked(view, name);
	if (item == nullptr) {
		return tubing_of(view, name) != nullptr && kind == "other" ? std::vector<std::string>{ "rise_mm", "column_mm", "head_mm" } : std::vector<std::string>{};
	}
	if (kind == "vessel") {
		return vessel_whats(*item);
	}
	if (kind == "other") {
		return quantities_of_kind(*item, QuantityKind::Other);
	}
	if (kind != "material") {
		return {};
	}
	std::vector<std::string> out = materials_of(*item);
	if (search.empty()) {
		return out;
	}
	std::vector<std::pair<int, std::string>> found;
	for (const chem::SpeciesDef &s : table.all_species()) {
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
		if (search::matches(search, keys)) {
			found.emplace_back(search::rank(search, keys), std::string(s.id));
		}
	}
	// the nearest first; among equals the shorter id ("iron" before "iron_oxide"), then the table's order
	std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first != b.first ? a.first < b.first : a.second.size() < b.second.size(); });
	size_t added = 0;
	for (const auto &[rank, id] : found) {
		if (added >= most) {
			break;
		}
		if (std::find(out.begin(), out.end(), id) == out.end()) {
			out.push_back(id);
			++added;
		}
	}
	return out;
}

std::vector<std::string> pick_measures(const LabView &view, const std::string &name, const std::string &kind, const std::string &what, const chem::SpeciesTable &table) {
	const ItemView *item = picked(view, name);
	if (item == nullptr || kind != "material") {
		return {};
	}
	std::vector<std::string> out = measures_of(*item, what);
	const chem::SpeciesId id = table.find(what);
	if (table.has(id) && table.species(id).phase == chem::Phase::Solid && std::find(out.begin(), out.end(), "count") == out.end()) {
		out.insert(out.end(), { "count", "size" }); // crystals that form later (Stage 130)
	}
	if (table.has(id) && table.species(id).phase == chem::Phase::Solid && item->kind == "vessel" && std::find(out.begin(), out.end(), "rests_ml") == out.end()) {
		out.emplace_back("rests_ml"); // (Stage 485) where a solid put in later rests
	}
	return out;
}

std::string pick_name(const std::string &item, const std::string &what, const std::string &measure) {
	return item + "." + what + (measure.empty() ? std::string() : "." + measure);
}

} // namespace lab
