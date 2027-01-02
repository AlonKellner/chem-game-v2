// A substance's names for a reader (Stage 1163): lab/names.hpp.
#include "lab/names.hpp"
#include "lab/mixtures.hpp"

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/name_cards.hpp"
#include "lab/names_data.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <unordered_map>

namespace lab {

namespace {

struct Table {
	std::vector<SubstanceName> names;
	std::unordered_map<std::string, size_t> of; // species id -> its row
};

const Table &table() {
	static const Table made = [] {
		Table out;
		const nlohmann::json file = nlohmann::json::parse(names_data::NAMES_JSON); // (kept: a range over a temporary's member dangles)
		for (const nlohmann::json &row : file.at("names")) {
			out.names.push_back(SubstanceName{ row.value("everyday", std::string()), row.at("scientific").get<std::string>(),
				row.at("species").get<std::vector<std::string>>(), row.value("plain", std::string()) });
			for (const std::string &id : out.names.back().species) {
				out.of.emplace(id, out.names.size() - 1);
			}
		}
		return out;
	}();
	return made;
}

} // namespace

const std::vector<SubstanceName> &substance_names() {
	return table().names;
}

const SubstanceName *name_of(std::string_view species) {
	const auto it = table().of.find(std::string(species));
	if (it != table().of.end()) {
		return &table().names[it->second];
	}
	for (const std::string_view made : { std::string_view("solid_"), std::string_view("molten_") }) {
		if (species.starts_with(made)) { // a frozen liquid's, a melted solid's, which the table's build makes: its substance's
			return name_of(species.substr(made.size()));
		}
	}
	return nullptr;
}

std::string name_words(const SubstanceName &name) {
	return name.everyday.empty() ? name.scientific : name.everyday + " (" + name.scientific + ")";
}

bool names_written(std::string &text, const chem::SpeciesTable &table, std::set<const SubstanceName *> &told, std::string &why, std::string *marked) {
	static constexpr std::string_view OPENS = "{name:", ELEMENT = "{element:";
	std::string out, kept;
	size_t at = 0;
	const auto next = [&] { return std::min(text.find(OPENS, at), text.find(ELEMENT, at)); };
	for (size_t open = next(); open != std::string::npos; open = next()) {
		const bool element = text.compare(open, ELEMENT.size(), ELEMENT) == 0;
		const size_t close = text.find('}', open);
		if (close == std::string::npos) {
			why = element ? "a \"{element:\" has no \"}\"" : "a \"{name:\" has no \"}\"";
			return false;
		}
		const size_t from = open + (element ? ELEMENT.size() : OPENS.size());
		const std::string inside = text.substr(from, close - from);
		const size_t bar = inside.find('|'); // (Stage 1254) the words shown, as written
		const std::string id = inside.substr(0, bar);
		if (element) { // (Stage 1254, §13.26) an element by its symbol: its name (data/elements.json), or the words shown
			const ElementFacts *e = element_of(id);
			if (e == nullptr) {
				why = "no element \"" + id + "\"";
				return false;
			}
			const std::string before = text.substr(at, open - at), said = bar != std::string::npos ? inside.substr(bar + 1) : e->name;
			out += before + said;
			kept += before + "{element:" + id + "|" + said + "}";
			at = close + 1;
			continue;
		}
		const SubstanceName *name = name_of(id);
		const chem::SpeciesId species = table.find(id);
		if (name == nullptr || !table.has(species)) {
			why = "no name for \"" + id + "\"";
			return false;
		}
		const std::string before = text.substr(at, open - at);
		out += before;
		kept += before;
		std::string said, runs; // what the text says, and the name's words in runs (its formula theirs)
		if (bar != std::string::npos) {
			said = runs = inside.substr(bar + 1);
		} else if (told.insert(name).second) {
			const std::string formula = chem::written(table.species(species).formula);
			said = name->everyday.empty() ? name->scientific + " (" + formula + ")" : name->everyday + " (" + name->scientific + ", " + formula + ")";
			runs = name_words(*name);
		} else {
			said = runs = name->first();
		}
		out += said;
		kept += "{name:" + id + "|" + runs + "}";
		at = close + 1;
	}
	const std::string rest = text.substr(at);
	text = out + rest;
	if (marked != nullptr) {
		*marked = kept + rest;
	}
	return true;
}

std::vector<std::string> content_rows(const SubstanceView &s) {
	char grams[64], grains[96] = "";
	std::snprintf(grams, sizeof grams, "  %.4f g", s.g);
	if (s.particles > 0) {
		std::snprintf(grains, sizeof grains, "  %.0f particles, %.0f um", static_cast<double>(s.particles), s.size_um);
	}
	const std::string what = s.formula + "(" + (s.phase == 'a' ? std::string("aq") : std::string(1, s.phase)) + ")" + grams;
	const SubstanceName *name = name_of(s.species);
	std::vector<std::string> rows;
	std::string row; // (each part goes on the row it fits, else on one of its own)
	const auto add = [&](const std::string &part, const char *between) {
		if (!row.empty() && row.size() + std::string_view(between).size() + part.size() > READOUT_CHARS) {
			rows.push_back(row);
			row = "  " + part;
		} else {
			row += (row.empty() ? "" : between) + part;
		}
	};
	if (name != nullptr) {
		if (name->everyday.empty()) {
			add(name->scientific + ",", "");
		} else {
			add(name->everyday, "");
			add("(" + name->scientific + "),", " ");
		}
	}
	add(what, " ");
	if (grains[0] != '\0') {
		add(std::string(grains + 2), "  ");
	}
	rows.push_back(row);
	return rows;
}

std::string made_label(const ItemView &item) {
	if (!item.label.empty() || item.kind != "vessel") {
		return "";
	}
	const chem::SpeciesTable &table = table_of(item.table);
	std::set<const SubstanceName *> held; // its solids and liquids
	const SubstanceName *const water = name_of("water");
	std::string_view formula;
	double most = 0.0;
	for (const SubstanceView &s : item.contents) {
		if (!s.wall && (s.phase == 's' || s.phase == 'l')) {
			most = std::max(most, s.g);
		}
	}
	bool dissolved = false;
	for (const SubstanceView &s : item.contents) {
		dissolved = dissolved || (!s.wall && s.phase == 'a' && s.g >= lab::mixtures::TRACE_G); // (as the readout's rows: a trace tells nothing)
		if (s.wall || (s.phase != 's' && s.phase != 'l') || s.g < 1e-3 * most) {
			continue;
		}
		const SubstanceName *name = name_of(s.species);
		if (name == nullptr) {
			return "";
		}
		held.insert(name);
		formula = s.formula;
	}
	if (held.size() != 1) {
		return "";
	}
	const SubstanceName *what = *held.begin();
	bool in_water = false;
	if (dissolved) { // one salt, acid or base in water: the unit its ions make, alone
		if (what != water) {
			return "";
		}
		int units = 0;
		for (const chem::SpeciesDef &d : table.all_species()) {
			if (d.retired && mol_of(item.contents, std::string(d.id), &table) > 1e-6) {
				++units;
				what = name_of(d.id);
				formula = d.formula;
			}
		}
		if (units != 1 || what == nullptr) {
			return "";
		}
		in_water = true;
	}
	const std::string written = chem::written(std::string(formula));
	return (what->everyday.empty() ? what->scientific + " (" + written + ")" : what->everyday + " (" + what->scientific + ", " + written + ")") + (in_water ? " in water" : "");
}

namespace {

// SAID as its everyday name, where it is one substance's scientific or everyday name ("water" is ice's and steam's too: as it is)
std::string everyday_of(const std::string &said) {
	static const std::unordered_map<std::string, std::string> first = [] {
		std::unordered_map<std::string, std::string> out;
		for (const SubstanceName &n : substance_names()) {
			const auto [at, fresh] = out.emplace(n.scientific, n.first());
			if (!fresh && at->second != n.first()) {
				at->second = n.scientific;
			}
		}
		return out;
	}();
	const auto it = first.find(said);
	return it == first.end() ? said : it->second;
}

// a label's first words: to its first comma, colon or bracket that stands apart ("iron(III) chloride, 0.1 M": "iron(III) chloride")
std::string head_of(const std::string &label) {
	size_t end = label.size();
	for (const char *stop : { ", ", ": ", " (" }) {
		end = std::min(end, label.find(stop));
	}
	return label.substr(0, end);
}

// the strength a label tells, its number and unit ("hydrochloric acid, concentrated (about 12 M)": "12 M"); "" for none
std::string strength_of(const std::string &label) {
	for (const char *unit : { " M", " g/L", " %" }) {
		const std::string_view u(unit);
		for (size_t at = label.find(u); at != std::string::npos; at = label.find(u, at + 1)) {
			const size_t after = at + u.size();
			size_t from = at;
			while (from > 0 && ((label[from - 1] >= '0' && label[from - 1] <= '9') || label[from - 1] == '.')) {
				--from;
			}
			if (from < at && (after == label.size() || label[after] == ')' || label[after] == ',' || label[after] == ' ')) {
				return label.substr(from, after - from);
			}
		}
	}
	return "";
}

// an id in words: "beaker_250ml", "beaker 250 mL"; "lamp_hg", "mercury lamp"; "electrode_zinc", "zinc electrode"
std::string id_words(const ItemView &item) {
	if (!item.lamp.empty() && item.id.starts_with("lamp_")) {
		const ElementFacts *const e = element_of(item.lamp);
		return (e != nullptr ? e->name : item.lamp) + " lamp";
	}
	if (!item.material.empty() && item.id == "electrode_" + item.material) {
		return item.material + " electrode";
	}
	std::string out;
	for (size_t from = 0; from <= item.id.size();) {
		const size_t end = std::min(item.id.find('_', from), item.id.size());
		std::string word = item.id.substr(from, end - from);
		from = end + 1;
		const size_t digits = std::min(word.find_first_not_of("0123456789"), word.size());
		if (digits > 0 && (word.substr(digits) == "ml" || word.substr(digits) == "ul")) {
			word = word.substr(0, digits) + (word[digits] == 'm' ? " mL" : " uL");
		} else if (word == "led") {
			word = "LED";
		}
		if (!word.empty()) {
			out += (out.empty() ? "" : " ") + word;
		}
	}
	return out;
}

} // namespace

std::vector<std::string> tile_names(const std::vector<ItemView> &supplies, const std::function<bool(const ItemView &)> &told) {
	std::vector<std::string> out;
	std::unordered_map<std::string, int> alike;
	for (const ItemView &v : supplies) {
		std::string name;
		if (!v.label.empty()) {
			name = everyday_of(head_of(v.label));
		} else if (v.kind == "vessel" && told(v)) {
			name = head_of(made_label(v));
			for (const SubstanceView &s : v.contents) { // (a jar of one gas, which a made label does not name)
				const SubstanceName *const own = name.empty() && !s.wall && s.species == v.id ? name_of(s.species) : nullptr;
				name = own != nullptr ? own->first() : name;
			}
		}
		out.push_back(name.empty() ? id_words(v) : name);
		++alike[out.back()];
	}
	for (size_t k = 0; k < supplies.size(); ++k) {
		if (const std::string strong = alike[out[k]] > 1 ? strength_of(supplies[k].label) : ""; !strong.empty()) {
			out[k] += ", " + strong;
		}
	}
	return out;
}

} // namespace lab
