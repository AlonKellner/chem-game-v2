// The reference tables a bench gives (Stage 1433, GAME_SPEC §13.35, §18 RT1): lab/reference_tables.hpp.
#include "lab/reference_tables.hpp"

#include "lab/calculator.hpp"
#include "lab/compendium.hpp"
#include "lab/name_cards.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "chemdata/provenance.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace lab::reftab {

namespace {

const char *const DEGREES = "\xC2\xB0"; // °
// a bench's "tools" word for each table, in TABLE_NAMES's order (its schema's words: schema_tables.cpp)
constexpr std::array<std::string_view, 4> TOOL_WORDS = { "reference:densities", "reference:solubility", "reference:dyes", "reference:metals" };

std::string printed_with(const char *format, double x) {
	char buf[64];
	std::snprintf(buf, sizeof buf, format, x);
	return buf;
}

// a value of the data to its own places: the fewest figures that give it back (2.7, 7.874, 0.997048)
std::string own_places(double x) {
	for (int p = 1; p <= 12; ++p) {
		char format[16];
		std::snprintf(format, sizeof format, "%%.%dg", p);
		const std::string s = printed_with(format, x);
		if (std::fabs(std::stod(s) - x) <= 1e-9 * std::fabs(x)) {
			return s;
		}
	}
	return printed_with("%.12g", x);
}

std::string celsius_words(double c) {
	return printed_with("%.0f", c) + " " + DEGREES + "C";
}

// each element's standard atomic weight under the formulas of TERMS (what a molar mass stands on), each once
void weight_paths(const chem::SpeciesTable &table, std::span<const chem::SpeciesId> species, std::vector<std::string> &paths) {
	for (const chem::SpeciesId id : species) {
		for (const std::string &e : elements_in(table.species(id).formula)) {
			const std::string p = "elements.json/elements/" + e + "/mass";
			if (std::find(paths.begin(), paths.end(), p) == paths.end()) {
				paths.push_back(p);
			}
		}
	}
}

// the rows' names and order: the compendium's (first names, then phase, then id), of every species it may show
std::vector<compendium::Row> substances(const chem::SpeciesTable &table) {
	std::set<std::string> all;
	for (const chem::SpeciesDef &d : table.all_species()) {
		if (!d.retired && compendium::keepable(table, d.id)) {
			all.insert(std::string(d.id));
		}
	}
	return compendium::rows(table, all);
}

RefTable densities(const Tables &tables, const chemdata::Sources *sources, const page::Works &works) {
	const chem::SpeciesTable &table = *tables.species;
	RefTable t;
	t.which = Table::densities;
	t.title = "Densities";
	t.heading = "g in each mL, at " + celsius_words(DENSITY_C);
	t.columns = { Column{ "density", "g/mL" } };
	for (const compendium::Row &c : substances(table)) {
		const chem::SpeciesId id = table.find(c.species);
		const chem::SpeciesDef &d = table.species(id);
		if ((d.phase != chem::Phase::Solid && d.phase != chem::Phase::Liquid) || d.wall || !(d.molar_volume > 0.0)) {
			continue;
		}
		// (as the compendium's page has it) the table keeps its molar volume, made from the density the data gives
		const double g_ml = static_cast<double>(table.molar_mass_ug(id)) * 1e-6 / (d.molar_volume * 1e6);
		Row r{ c.species, c.species, c.first, {} };
		if (page::keep(page::fact("density", "density", own_places(g_ml) + " g/mL", { page::species_path(c.species, "density") }, sources), works, r.cells, t.left_off)) {
			t.rows.push_back(std::move(r));
		}
	}
	// the solutions, the model's own: a bench's liquid of that much salt in that much water, its density as the bench
	// has it (chem::liquid_density: the water's and the salt's ions' masses over their volumes)
	const chem::SpeciesId water = table.find("water");
	for (const Solution &s : SOLUTIONS) {
		const chem::SpeciesId salt = table.find(s.salt);
		const chem::Reaction *way = table.has(salt) && table.has(water) ? calc::crystallization_of(table, tables.reactions, salt) : nullptr;
		if (way == nullptr) {
			t.left_off.push_back(std::string(s.key) + ": the tables have no " + std::string(s.salt) + " that dissolves");
			continue;
		}
		const double salt_g_mol = static_cast<double>(table.molar_mass_ug(salt)) * 1e-6;
		std::vector<std::string> paths{ page::species_path("water", "density") };
		std::vector<chem::SpeciesId> weighed{ water, salt };
		for (const chem::Term &term : way->terms()) {
			if (term.species.index != salt.index && term.species.index != water.index) {
				paths.push_back(page::species_path(table.species(term.species).id, "volume_cm3"));
			}
		}
		weight_paths(table, weighed, paths);
		for (const double percent : s.percent) {
			chem::CellState state;
			state.amount.assign(static_cast<size_t>(table.species_count()), 0);
			bool ok = true;
			const double salt_mol = percent / salt_g_mol, water_mol = (100.0 - percent) / (static_cast<double>(table.molar_mass_ug(water)) * 1e-6);
			state.amount[static_cast<size_t>(water.index)] = chem::amount_from_mol(water_mol, ok).quanta;
			for (const chem::Term &term : way->terms()) { // (the salt as what it is in water: its dissolved terms)
				if (term.species.index != salt.index && term.species.index != water.index) {
					chem::put_amount(table, state, term.species, chem::amount_from_mol(salt_mol * std::abs(term.nu), ok).quanta);
				}
			}
			double rho = 0.0;
			const std::string key(s.key);
			if (!chem::liquid_density(table, state, DENSITY_C + 273.15, rho) || !(rho > 0.0)) {
				t.left_off.push_back(key + ": the model gives it no density");
				continue;
			}
			Row r{ key, std::string(s.salt), key + ", " + printed_with("%.0f", percent) + " %", {} };
			if (page::keep(page::fact("density", "density", printed_with("%.4g", rho / 1000.0) + " g/mL", paths, sources,
								   "the model's own: " + printed_with("%.0f", percent) + " g of the salt in 100 g of the solution, its density as the bench has it (the water's density and the salt's ions' volumes)"),
						works, r.cells, t.left_off)) {
				t.rows.push_back(std::move(r));
			}
		}
	}
	return t;
}

RefTable solubility(const Tables &tables, const chemdata::Sources *sources, const page::Works &works) {
	const chem::SpeciesTable &table = *tables.species;
	const chem::SpeciesId water = table.find("water");
	RefTable t;
	t.which = Table::solubility;
	t.title = "Solubility";
	t.heading = "g in 100 g of water";
	for (const double c : SOLUBILITY_C) {
		t.columns.push_back(Column{ celsius_words(c), "g/100 g" });
	}
	for (const compendium::Row &c : substances(table)) {
		const chem::SpeciesId id = table.find(c.species);
		const chem::Reaction *way = calc::crystallization_of(table, tables.reactions, id);
		if (way == nullptr) {
			continue;
		}
		// what dissolves, by mass: each dissolved term's molar mass at its count (a hydrate's water is the water's), as
		// Stage 58's page gives copper sulfate in g of CuSO4
		double g_per_mol = 0.0;
		std::vector<chem::SpeciesId> dissolved;
		for (const chem::Term &term : way->terms()) {
			if (term.species.index != id.index && term.species.index != water.index) {
				g_per_mol += static_cast<double>(std::abs(term.nu)) * static_cast<double>(table.molar_mass_ug(term.species)) * 1e-6;
				dissolved.push_back(term.species);
			}
		}
		std::vector<std::string> paths = page::dissolving_paths(table, *way, sources);
		weight_paths(table, dissolved, paths);
		Row r{ c.species, c.species, c.first, {} };
		bool any = false;
		for (const double celsius : SOLUBILITY_C) {
			const double m = calc::solubility_of(table, *way, id, celsius + 273.15); // mol/kg of water
			std::vector<page::Fact> one;
			if (m > 0.0 && page::keep(page::fact("solubility", celsius_words(celsius), page::figures(m * g_per_mol / 10.0) + " g", paths, sources, "the model's own: where its crystals neither grow nor dissolve, in g of what dissolves"), works, one, t.left_off)) {
				r.cells.push_back(std::move(one.front()));
				any = true;
			} else {
				r.cells.push_back(page::Fact{ "solubility", celsius_words(celsius), "", "", {} }); // (the model has none there)
			}
		}
		if (any) {
			t.rows.push_back(std::move(r));
		}
	}
	return t;
}

// (declared) the tables whose data the build does not yet hold
RefTable dyes() {
	RefTable t;
	t.which = Table::dyes;
	t.title = "Dyes' colours";
	t.heading = "each indicator's colour in acid and in base, and the pH it changes over";
	t.columns = { Column{ "in acid", "" }, Column{ "in base", "" }, Column{ "changes", "pH" } };
	t.waits = "waits for Stage 1368's acid chart (lab/acid_chart.hpp, data/acid_chart.json): each indicator's colours and change range, the engine's own spectra";
	return t;
}

RefTable metals() {
	RefTable t;
	t.which = Table::metals;
	t.title = "Metals' willingness";
	t.heading = "the order in which metals go into water as ions, most willing first";
	t.columns = { Column{ "order", "" }, Column{ "electrons given up", "" }, Column{ "standard potential", "V" } };
	t.waits = "waits for Stage 1173's metal chart (lab/metal_chart.hpp): the order from the engine's own reactions with acid, and the sourced standard potentials";
	return t;
}

const std::string *named_in(std::span<const std::string> named, std::string_view key) {
	const auto at = std::find(named.begin(), named.end(), key);
	return at == named.end() ? nullptr : &*at;
}

} // namespace

std::string_view name_of(Table t) {
	return TABLE_NAMES[static_cast<size_t>(t)];
}

bool table_named(std::string_view name, Table &out) {
	for (size_t k = 0; k < TABLE_NAMES.size(); ++k) {
		if (TABLE_NAMES[k] == name) {
			out = static_cast<Table>(k);
			return true;
		}
	}
	return false;
}

const Row *RefTable::row(std::string_view key) const {
	for (const Row &r : rows) {
		if (r.key == key) {
			return &r;
		}
	}
	return nullptr;
}

RefTable make(Table which, const Tables &tables, const chemdata::Sources *sources, const page::Works &works) {
	switch (which) {
	case Table::densities: return densities(tables, sources, works);
	case Table::solubility: return solubility(tables, sources, works);
	case Table::dyes: return dyes();
	case Table::metals: return metals();
	}
	return RefTable{};
}

RefTable given_rows(RefTable table, std::span<const std::string> named) {
	std::erase_if(table.rows, [&](const Row &r) { return named_in(named, r.key) == nullptr; });
	return table;
}

std::string unknown_rows(const RefTable &table, std::span<const std::string> named) {
	std::string out;
	for (const std::string &n : named) {
		if (table.row(n) == nullptr) {
			out += (out.empty() ? "" : ", ") + n;
		}
	}
	return out;
}

bool model_own(const page::Fact &cell) {
	return !cell.how.empty();
}

const Given::Named *Given::table(Table t) const {
	for (const Named &n : tables) {
		if (n.table == t) {
			return &n;
		}
	}
	return nullptr;
}

Given given(std::string_view bench_json, Where where) {
	Given g;
	const nlohmann::json bench = nlohmann::json::parse(bench_json, nullptr, false);
	if (!bench.is_object() || !bench.contains("tools") || !bench["tools"].is_array()) {
		if (where != Where::puzzle) {
			g.calculator = true;
			for (size_t k = 0; k < TABLE_NAMES.size(); ++k) {
				g.tables.push_back(Given::Named{ static_cast<Table>(k), true, {} });
			}
		}
		return g;
	}
	const auto table_of = [&](const std::string &word, Table &t) {
		for (size_t k = 0; k < TOOL_WORDS.size(); ++k) {
			if (TOOL_WORDS[k] == word) {
				t = static_cast<Table>(k);
				return true;
			}
		}
		return false;
	};
	std::vector<Given::Named> found;
	const auto give = [&](Table t, bool all, std::vector<std::string> rows) {
		for (Given::Named &n : found) {
			if (n.table == t) { // (given twice: all its rows if either gives all, else the rows of both)
				n.all = n.all || all;
				n.rows.insert(n.rows.end(), rows.begin(), rows.end());
				return;
			}
		}
		found.push_back(Given::Named{ t, all, std::move(rows) });
	};
	for (const nlohmann::json &tool : bench["tools"]) {
		Table t{};
		if (tool.is_string()) {
			const std::string word = tool.get<std::string>();
			if (word == "calculator") {
				g.calculator = true;
			} else if (table_of(word, t)) {
				give(t, true, {});
			}
		} else if (tool.is_object()) {
			for (const auto &[word, rows] : tool.items()) {
				if (!table_of(word, t) || !rows.is_array()) {
					continue;
				}
				std::vector<std::string> names;
				for (const nlohmann::json &r : rows) {
					if (r.is_string()) {
						names.push_back(r.get<std::string>());
					}
				}
				give(t, false, std::move(names));
			}
		}
	}
	for (size_t k = 0; k < TABLE_NAMES.size(); ++k) { // (in the tables' own order)
		for (Given::Named &n : found) {
			if (n.table == static_cast<Table>(k)) {
				if (n.all) {
					n.rows.clear();
				}
				g.tables.push_back(std::move(n));
			}
		}
	}
	return g;
}

std::vector<std::string> vessels_of(std::string_view bench_json) {
	std::vector<std::string> out;
	const nlohmann::json bench = nlohmann::json::parse(bench_json, nullptr, false);
	if (!bench.is_object() || !bench.contains("items") || !bench["items"].is_array()) {
		return out;
	}
	for (const nlohmann::json &item : bench["items"]) {
		if (!item.is_object()) {
			continue;
		}
		for (const char *key : { "id", "label" }) {
			if (item.contains(key) && item[key].is_string()) {
				out.push_back(item[key].get<std::string>());
			}
		}
		if (item.contains("labels") && item["labels"].is_array()) {
			for (const nlohmann::json &l : item["labels"]) {
				if (l.is_object() && l.contains("text") && l["text"].is_string()) {
					out.push_back(l["text"].get<std::string>());
				}
			}
		}
	}
	return out;
}

std::string check_RT1(const RefTable &t, const chem::SpeciesTable &table, const page::Works &works, const std::vector<std::string> *named, std::span<const std::string> vessels) {
	const std::string of = "RT1: " + std::string(name_of(t.which)) + ": ";
	for (const Row &r : t.rows) {
		if (named != nullptr && named_in(*named, r.key) == nullptr) {
			return of + r.key + " is shown, and the bench did not name it";
		}
		if (!table.has(table.find(r.species))) {
			return of + r.key + " is no substance the tables have (" + r.species + ")";
		}
		// a kind's key: its species' id, or a solution's name of its salt (a vessel named for what it holds, "water",
		// shares a kind's key and is no matter)
		const bool kind = r.key == r.species || std::any_of(SOLUTIONS.begin(), SOLUTIONS.end(), [&](const Solution &s) { return s.key == r.key && s.salt == r.species; });
		if (!kind) {
			if (named_in(vessels, r.key) != nullptr || named_in(vessels, r.name) != nullptr) {
				return of + r.key + " (" + r.name + ") names a vessel on the bench, not a kind of substance";
			}
			return of + r.key + " (" + r.name + ") is not named as a kind of substance (" + r.species + ")";
		}
		std::vector<page::Fact> shown;
		for (const page::Fact &c : r.cells) {
			if (!c.value.empty()) {
				shown.push_back(c);
			}
		}
		if (shown.empty()) {
			return of + r.key + " shows no number";
		}
		if (const std::string pg1 = page::check_PG1(shown, works); !pg1.empty()) {
			return of + r.key + ": stands on no sourced data or computation of the model (" + pg1 + ")";
		}
	}
	return {};
}

std::string printed(const RefTable &t, const page::Works &works) {
	std::string out = t.title + " (" + t.heading + ")\n";
	if (!t.waits.empty()) {
		return out + "  not yet made: " + t.waits + "\n";
	}
	out += "  substance";
	for (const Column &c : t.columns) {
		out += " | " + c.label + (c.unit.empty() ? "" : " (" + c.unit + ")");
	}
	out += "\n";
	std::vector<page::Fact> all;
	for (const Row &r : t.rows) {
		out += "  " + r.name;
		for (const page::Fact &c : r.cells) {
			if (c.value.empty()) {
				out += " | -";
				continue;
			}
			out += " | " + c.value + " [" + (model_own(c) ? std::string("model") : c.sources.empty() || c.sources[0].entry == nullptr ? std::string("?") : std::string(chemdata::name_of(c.sources[0].entry->kind))) + "]";
			all.push_back(c);
		}
		out += "\n";
	}
	const std::vector<std::string> cited = page::sources_of(all, works);
	if (!cited.empty()) {
		out += "Sources:\n";
		for (const std::string &s : cited) {
			out += "  " + s + "\n";
		}
	}
	return out;
}

} // namespace lab::reftab
