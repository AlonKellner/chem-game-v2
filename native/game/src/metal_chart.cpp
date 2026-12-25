// The notebook's metal chart (Stage 1173, GAME_SPEC §13.29; lab/metal_chart.hpp): made by the engine's own speciation at
// build, read in play; and the memory of what the player has met.
#include "lab/metal_chart.hpp"

#include "lab/metal_chart_data.hpp"
#include "lab/names.hpp"
#include "lab/tables.hpp"

#include "chem/equilibrium.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

namespace {

using chem::Phase;
using chem::Reaction;
using chem::SpeciesDef;
using chem::SpeciesId;
using chem::SpeciesTable;

// the element a bare metal ion is of ("Cu+2": Cu's index), -1 for any other species
int metal_of(const SpeciesDef &d, const SpeciesTable &table) {
	if (d.phase != Phase::Aqueous || d.charge <= 0) {
		return -1;
	}
	int element = -1;
	for (int e = 0; e < table.element_count(); ++e) {
		if (d.atoms[static_cast<size_t>(e)] == 0) {
			continue;
		}
		if (element >= 0 || d.atoms[static_cast<size_t>(e)] != 1 || table.element(e).symbol == "H") {
			return -1;
		}
		element = e;
	}
	return element;
}

// whether a solid is of one metal, oxygen and hydrogen alone, and holds them all but hydrogen (a hydroxide, an oxide)
bool hydroxide_of(const SpeciesDef &d, const SpeciesTable &table, int metal) {
	if (d.phase != Phase::Solid || d.wall || d.atoms[static_cast<size_t>(metal)] <= 0) {
		return false;
	}
	bool oxygen = false;
	for (int e = 0; e < table.element_count(); ++e) {
		const std::string_view s = table.element(e).symbol;
		if (d.atoms[static_cast<size_t>(e)] == 0 || e == metal || s == "H") {
			continue;
		}
		if (s != "O") {
			return false;
		}
		oxygen = true;
	}
	return oxygen;
}

std::vector<Reaction> fast_of(std::span<const Reaction> reactions) {
	std::vector<Reaction> fast;
	for (const Reaction &r : reactions) {
		if (r.kinetics().law == chem::Kinetics::Law::Equilibrium) {
			fast.push_back(r); // (the simulation's own equilibria: chem::Simulation's split)
		}
	}
	return fast;
}

// to `per` parts of a unit (1000: three decimals), written as short as it reads
double rounded(double v, double per) {
	return std::round(v * per) / per;
}

struct Mixture {
	bool ok = false;
	double ph = 0.0, share = 0.0;
};

// one mixture solved, held at CELSIUS
Mixture solve(const SpeciesTable &table, std::span<const Reaction> fast, SpeciesId ion, SpeciesId solid, double base_mol, std::string &why) {
	Mixture out;
	const SpeciesId water = table.find("water"), proton = table.find("hydrogen_ion"), hydroxide = table.find("hydroxide_ion"), sodium = table.find("sodium_ion"),
					nitrate = table.find("nitrate_ion");
	for (const SpeciesId s : { water, proton, hydroxide, sodium, nitrate }) {
		if (!table.has(s)) {
			why = "the table has not water, H+, OH-, Na+ and NO3-";
			return out;
		}
	}
	const SpeciesDef &metal = table.species(ion);
	const double kelvin = MetalChart::CELSIUS + 273.15;
	const auto quanta = [](double mol) { return std::llround(mol / chem::MOL_PER_QUANTUM); };
	chem::CellState cell;
	cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
	const double kg_water_mol = 1.0 / (static_cast<double>(table.molar_mass_ug(water)) * 1e-9);
	const double acid = std::max(0.0, -base_mol), base = std::max(0.0, base_mol);
	cell.amount[static_cast<size_t>(water.index)] = quanta(kg_water_mol);
	cell.amount[static_cast<size_t>(ion.index)] = quanta(MetalChart::MOLALITY);
	cell.amount[static_cast<size_t>(nitrate.index)] = quanta(MetalChart::MOLALITY * metal.charge + acid);
	cell.amount[static_cast<size_t>(proton.index)] += quanta(acid);
	cell.amount[static_cast<size_t>(sodium.index)] += quanta(base);
	cell.amount[static_cast<size_t>(hydroxide.index)] += quanta(base);
	const double metal_quanta = static_cast<double>(quanta(MetalChart::MOLALITY));
	chem::Equilibrium solved;
	for (int pass = 0; pass < 2; ++pass) {
		// its enthalpy what its amounts have at CELSIUS: the first pass mixed, the second at the first's answer (a mixing's
		// heat would otherwise warm it by a few tenths of a kelvin)
		double joule = 0.0;
		if (!chem::energy_at(table, cell, nullptr, kelvin, joule)) {
			why = "no energy at 25 C for " + std::string(metal.id);
			return out;
		}
		cell.energy = std::llround(joule / chem::JOULE_PER_QUANTUM);
		solved = chem::equilibrium_open(table, fast, cell);
		if (!solved.converged) {
			why = std::string(metal.id) + " with " + std::to_string(base_mol) + " mol of base: " + solved.why;
			return out;
		}
		if (pass == 0) {
			for (size_t s = 0; s < solved.quanta.size(); ++s) {
				cell.amount[s] = std::max<int64_t>(0, std::llround(solved.quanta[s]));
			}
		}
	}
	if (!chem::ph(table, solved.quanta, solved.temperature, out.ph)) {
		why = std::string(metal.id) + " with " + std::to_string(base_mol) + " mol of base: no pH";
		return out;
	}
	const int element = metal_of(metal, table);
	out.share = solved.quanta[static_cast<size_t>(solid.index)] * static_cast<double>(table.species(solid).atoms[static_cast<size_t>(element)]) / metal_quanta;
	out.ok = true;
	return out;
}

} // namespace

bool metal_mixture(const SpeciesTable &table, std::span<const Reaction> reactions, std::string_view ion, std::string_view solid, double base_mol, double &ph, double &solid_share,
		std::string &why) {
	const SpeciesId i = table.find(ion), s = table.find(solid);
	if (!table.has(i) || !table.has(s) || metal_of(table.species(i), table) < 0) {
		why = "no metal ion " + std::string(ion) + " and solid " + std::string(solid);
		return false;
	}
	const std::vector<Reaction> fast = fast_of(reactions);
	const Mixture m = solve(table, fast, i, s, base_mol, why);
	ph = m.ph;
	solid_share = m.share;
	return m.ok;
}

bool make_metal_chart(const SpeciesTable &table, std::span<const Reaction> reactions, MetalChart &out, std::string &why) {
	const std::vector<Reaction> fast = fast_of(reactions);
	// each ion and solid an equilibrium joins, in the reactions' order; and each solid an equilibrium dissolves in ammonia
	std::vector<std::pair<SpeciesId, SpeciesId>> pairs;
	std::set<int32_t> in_ammonia;
	for (const Reaction &r : fast) {
		std::vector<SpeciesId> ions, solids;
		bool ammonia = false;
		for (const chem::Term &t : r.terms()) {
			const SpeciesDef &d = table.species(t.species);
			ammonia = ammonia || (d.formula == "NH3" && d.phase == Phase::Aqueous);
			if (metal_of(d, table) >= 0) {
				ions.push_back(t.species);
			} else if (d.phase == Phase::Solid) {
				solids.push_back(t.species);
			}
		}
		if (solids.size() == 1 && ammonia) {
			in_ammonia.insert(solids[0].index);
		}
		if (ions.size() != 1 || solids.size() != 1 || !hydroxide_of(table.species(solids[0]), table, metal_of(table.species(ions[0]), table))) {
			continue;
		}
		if (std::find_if(pairs.begin(), pairs.end(), [&](const auto &p) { return p.first == ions[0] && p.second == solids[0]; }) == pairs.end()) {
			pairs.emplace_back(ions[0], solids[0]);
		}
	}
	MetalChart chart;
	for (const std::pair<SpeciesId, SpeciesId> &pair : pairs) {
		const SpeciesId ion = pair.first, solid = pair.second;
		const SpeciesDef &metal = table.species(ion);
		const double eq = MetalChart::MOLALITY * metal.charge; // the base that brings it all out, mol a kg
		// the base added, from strong acid to past MOST_PH
		std::vector<double> grid{ -1.0, -0.3, -0.1, -0.03, -0.01, -0.003, -0.001, 0.0 };
		for (int k = 1; k <= 30; ++k) {
			grid.push_back(eq * 0.05 * k);
		}
		for (const double b : { 0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 1.5, 2.0 }) {
			grid.push_back(eq * 1.5 + b);
		}
		std::vector<Mixture> at;
		for (const double b : grid) {
			at.push_back(solve(table, fast, ion, solid, b, why));
			if (!at.back().ok) {
				return false;
			}
			if (at.back().ph > MetalChart::MOST_PH + 0.5) {
				break; // (past the bar's end)
			}
		}
		const auto stands = [](const Mixture &m) { return m.share >= MetalChart::SOLID_SHARE; };
		// an edge between two of the grid's: bisected until their pH differ by less than a ten-thousandth
		const auto edge = [&](double lo, double hi, double &ph, double &base) {
			Mixture a = solve(table, fast, ion, solid, lo, why), b = solve(table, fast, ion, solid, hi, why);
			const bool rising = !stands(a);
			for (int k = 0; k < 60 && a.ok && b.ok && std::fabs(b.ph - a.ph) > 1e-4; ++k) {
				const double mid = 0.5 * (lo + hi);
				const Mixture m = solve(table, fast, ion, solid, mid, why);
				if (!m.ok) {
					return false;
				}
				(stands(m) == rising ? hi : lo) = mid;
				(stands(m) == rising ? b : a) = m;
			}
			if (!a.ok || !b.ok) {
				return false;
			}
			const Mixture m = solve(table, fast, ion, solid, 0.5 * (lo + hi), why);
			ph = m.ph;
			base = 0.5 * (lo + hi);
			return m.ok;
		};
		size_t first = at.size();
		for (size_t k = 0; k < at.size(); ++k) {
			if (stands(at[k])) {
				first = k;
				break;
			}
		}
		if (first == at.size()) {
			continue; // (never out at this molality under MOST_PH: no row)
		}
		MetalRow row;
		row.id = std::string(metal.id);
		row.element = std::string(table.element(metal_of(metal, table)).symbol);
		const SubstanceName *n = name_of(metal.id);
		row.name = n != nullptr ? n->scientific : std::string(metal.id);
		if (row.name.size() > 4 && row.name.ends_with(" ion")) {
			row.name.resize(row.name.size() - 4);
		}
		row.solid = std::string(table.species(solid).id);
		row.ammonia = in_ammonia.count(solid.index) > 0;
		if (first == 0) {
			row.forms_ph = at[0].ph; // (standing in the strongest acid given)
			row.forms_base_mol = grid[0];
		} else if (!edge(grid[first - 1], grid[first], row.forms_ph, row.forms_base_mol)) {
			return false;
		}
		// where it is gone again: the last that stands with one after it that does not, at or under MOST_PH
		size_t last = first;
		while (last + 1 < at.size() && stands(at[last + 1])) {
			++last;
		}
		if (last + 1 < at.size()) {
			double ph = 0.0, base = 0.0;
			if (!edge(grid[last], grid[last + 1], ph, base)) {
				return false;
			}
			if (ph <= MetalChart::MOST_PH) {
				row.dissolves_ph = ph;
				row.dissolves_base_mol = base;
			}
		}
		row.forms_ph = rounded(row.forms_ph, 1e3);
		row.forms_base_mol = rounded(row.forms_base_mol, 1e7);
		if (row.dissolves_ph) {
			row.dissolves_ph = rounded(*row.dissolves_ph, 1e3);
			row.dissolves_base_mol = rounded(*row.dissolves_base_mol, 1e7);
		}
		chart.rows.push_back(std::move(row));
	}
	std::stable_sort(chart.rows.begin(), chart.rows.end(), [](const MetalRow &a, const MetalRow &b) { return a.forms_ph < b.forms_ph; });
	out = std::move(chart);
	why.clear();
	return true;
}

std::string metal_chart_json(const MetalChart &chart) {
	nlohmann::ordered_json rows = nlohmann::ordered_json::array();
	const auto maybe = [](const std::optional<double> &v) { return v ? nlohmann::ordered_json(*v) : nlohmann::ordered_json(nullptr); };
	for (const MetalRow &r : chart.rows) {
		nlohmann::ordered_json j{ { "id", r.id }, { "element", r.element }, { "name", r.name }, { "solid", r.solid }, { "forms_ph", r.forms_ph }, { "forms_base_mol", r.forms_base_mol },
			{ "dissolves_ph", maybe(r.dissolves_ph) }, { "dissolves_base_mol", maybe(r.dissolves_base_mol) }, { "ammonia", r.ammonia } };
		if (r.measured) {
			j["measured"] = { { "ph", r.measured->ph }, { "ref", r.measured->ref } };
		}
		rows.push_back(std::move(j));
	}
	const nlohmann::ordered_json j{ { "format", "chem-metal-chart/1" },
		{ "note",
				"Made by chem_tool metal-chart --write from the engine's own equilibria (Stage 1173, GAME_SPEC 13.29): each metal ion's nitrate at 0.01 mol/kg in water at 25 C, sodium hydroxide or nitric "
				"acid added (base_mol, mol a kg; negative: the acid), solved by chem::equilibrium_open; forms_ph where 0.1 % of the metal is in the solid, dissolves_ph where 0.1 % is left in it in "
				"strong base (null: it stands to pH 14). Not edited by hand; ctest lab_tests holds it to a fresh making (MC1)." },
		{ "molality", chart.molality }, { "celsius", chart.celsius }, { "most_ph", chart.most_ph }, { "rows", rows } };
	return j.dump(1, '\t') + "\n";
}

bool parse_metal_chart(std::string_view json, MetalChart &out, std::string &why) {
	const nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
	if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-metal-chart/1" || !j.contains("rows") || !j.at("rows").is_array()) {
		why = "metal chart: not chem-metal-chart/1";
		return false;
	}
	MetalChart chart;
	chart.molality = j.value("molality", MetalChart::MOLALITY);
	chart.celsius = j.value("celsius", MetalChart::CELSIUS);
	chart.most_ph = j.value("most_ph", MetalChart::MOST_PH);
	for (const nlohmann::json &r : j.at("rows")) {
		if (!r.is_object() || !r.contains("id") || !r.contains("forms_ph") || !r.at("forms_ph").is_number()) {
			why = "metal chart: a row is {id, element, name, solid, forms_ph, ...}";
			return false;
		}
		MetalRow row;
		row.id = r.value("id", "");
		row.element = r.value("element", "");
		row.name = r.value("name", row.id);
		row.solid = r.value("solid", "");
		row.forms_ph = r.at("forms_ph").get<double>();
		row.forms_base_mol = r.value("forms_base_mol", 0.0);
		if (r.contains("dissolves_ph") && r.at("dissolves_ph").is_number()) {
			row.dissolves_ph = r.at("dissolves_ph").get<double>();
		}
		if (r.contains("dissolves_base_mol") && r.at("dissolves_base_mol").is_number()) {
			row.dissolves_base_mol = r.at("dissolves_base_mol").get<double>();
		}
		row.ammonia = r.value("ammonia", false);
		if (r.contains("measured") && r.at("measured").is_object()) {
			row.measured = MeasuredPh{ r.at("measured").value("ph", 0.0), r.at("measured").value("ref", "") };
		}
		chart.rows.push_back(std::move(row));
	}
	out = std::move(chart);
	return true;
}

const MetalChart &builtin_metal_chart() {
	static const MetalChart chart = [] {
		MetalChart c;
		std::string why;
		if (!parse_metal_chart(metal_chart_data::METAL_CHART_JSON, c, why)) {
			c = MetalChart{};
		}
		return c;
	}();
	return chart;
}

std::string check_MC1(const MetalChart &file, const MetalChart &fresh, double ph_within) {
	if (file.rows.size() != fresh.rows.size()) {
		return "MC1: the chart has " + std::to_string(file.rows.size()) + " rows, a fresh making " + std::to_string(fresh.rows.size());
	}
	char text[160];
	for (size_t k = 0; k < file.rows.size(); ++k) {
		const MetalRow &a = file.rows[k], &b = fresh.rows[k];
		if (a.id != b.id || a.solid != b.solid || a.element != b.element) {
			return "MC1: row " + std::to_string(k) + " is " + a.id + " (" + a.solid + "), a fresh making's " + b.id + " (" + b.solid + ")";
		}
		if (!(std::fabs(a.forms_ph - b.forms_ph) <= ph_within)) {
			std::snprintf(text, sizeof text, "MC1: %s's solid forms at pH %.3f, a fresh making's %.3f", a.id.c_str(), a.forms_ph, b.forms_ph);
			return text;
		}
		if (a.dissolves_ph.has_value() != b.dissolves_ph.has_value() || (a.dissolves_ph && !(std::fabs(*a.dissolves_ph - *b.dissolves_ph) <= ph_within))) {
			std::snprintf(text, sizeof text, "MC1: %s's solid dissolves again at pH %.3f, a fresh making's %.3f (-1: never)", a.id.c_str(), a.dissolves_ph.value_or(-1.0),
					b.dissolves_ph.value_or(-1.0));
			return text;
		}
		if (a.ammonia != b.ammonia) {
			return "MC1: " + a.id + "'s ammonia note is not a fresh making's";
		}
	}
	return {};
}

bool MetMemory::meet(const ItemView &v, const SpeciesTable &table) {
	bool fresh = false;
	for (const SubstanceView &c : v.contents) {
		if (c.wall) {
			continue;
		}
		const SpeciesId s = table.find(c.species);
		if (!table.has(s)) {
			continue;
		}
		fresh = species.insert(c.species).second || fresh;
		const SpeciesDef &d = table.species(s);
		for (int e = 0; e < table.element_count(); ++e) {
			if (d.atoms[static_cast<size_t>(e)] > 0) {
				fresh = elements.insert(std::string(table.element(e).symbol)).second || fresh;
			}
		}
	}
	return fresh;
}

bool MetMemory::met_formula(std::string_view formula, const SpeciesTable &table) const {
	return std::any_of(species.begin(), species.end(), [&](const std::string &id) {
		const SpeciesId s = table.find(id);
		return table.has(s) && table.species(s).formula == formula;
	});
}

std::vector<const MetalRow *> rows_met(const MetalChart &chart, const MetMemory &met) {
	std::vector<const MetalRow *> out;
	for (const MetalRow &r : chart.rows) {
		if (met.elements.count(r.element) > 0) {
			out.push_back(&r);
		}
	}
	return out;
}

std::string row_said(const MetalRow &row, bool ammonia_seen) {
	char text[96];
	const SubstanceName *n = name_of(row.solid);
	std::string solid = n != nullptr ? n->first() : row.solid;
	std::replace(solid.begin(), solid.end(), '_', ' ');
	std::snprintf(text, sizeof text, "forms at pH %.1f", row.forms_ph);
	std::string out = row.name + ": " + solid + " " + text;
	if (row.dissolves_ph) {
		std::snprintf(text, sizeof text, " and dissolves again at pH %.1f in strong base", *row.dissolves_ph);
	} else {
		std::snprintf(text, sizeof text, " and stays solid to pH %.0f", MetalChart::MOST_PH);
	}
	out += text;
	if (row.ammonia && ammonia_seen) {
		out += "; dissolves in much ammonia (as its ammine)";
	}
	if (row.measured) {
		std::snprintf(text, sizeof text, "; measured: pH %.1f (", row.measured->ph);
		out += text + row.measured->ref + ")";
	}
	return out;
}

} // namespace lab
