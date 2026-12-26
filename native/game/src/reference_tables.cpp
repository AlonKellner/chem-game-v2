// The reference tables a bench gives (Stage 1433, GAME_SPEC §13.35, §18 RT1): lab/reference_tables.hpp.
#include "lab/reference_tables.hpp"

#include "lab/acid_chart.hpp"
#include "lab/calculator.hpp"
#include "lab/colour.hpp"
#include "lab/colour_names.hpp"
#include "lab/compendium.hpp"
#include "lab/name_cards.hpp"
#include "lab/tables.hpp"

#include "chem/math.hpp"
#include "chem/optics.hpp"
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
		Row r{ c.species, c.species, c.first, {}, {}, {}, {} };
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
			Row r{ key, std::string(s.salt), key + ", " + printed_with("%.0f", percent) + " %", {}, {}, {}, {} };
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
		Row r{ c.species, c.species, c.first, {}, {}, {}, {} };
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

std::string signed_text(const char *format, double x) {
	std::string out = printed_with(format, x);
	if (!out.empty() && out[0] == '-') {
		out = "\xE2\x88\x92" + out.substr(1); // (a minus, not a hyphen)
	}
	return out;
}

// the words of the designs a number rests on, for its `how`
std::string designs_said(const std::vector<std::string> &designs) {
	if (designs.empty()) {
		return {};
	}
	std::string out = "; resting on the game's own conventions (not cited): ";
	for (size_t k = 0; k < designs.size(); ++k) {
		out += (k > 0 ? ", " : "") + designs[k];
	}
	return out;
}

// (Stage 1433, from Stage 1368's acid chart) each step of the engine's acids and bases whose two forms the optics colour
// differently: its acid form's colour, its base form's, and the pH it changes over (its pKa, the engine's own, +- 1); a
// step whose two colours have one name (hydrogen chromate's: both yellow) is left off, said in left_off
RefTable dyes(const Tables &tables, const chemdata::Sources *sources, const page::Works &works) {
	const chem::SpeciesTable &table = *tables.species;
	RefTable t;
	t.which = Table::dyes;
	t.title = "Dyes' colours";
	t.heading = "each indicator's colour in acid and in base, and the pH it changes over, at 25 " + std::string(DEGREES) + "C";
	// (Stage 1486) a colour's name depends on strength: each form is told at a few drops and strong, the two stacked in its cell
	const std::string both = "a few drops / strong";
	t.columns = { Column{ "in acid", both, true }, Column{ "in base", both, true }, Column{ "changes over", "pH" } };
	t.note = "a few drops: strong enough that its strongest absorbance across a tube is " + printed_with("%.0f", DYE_PEAK_ABSORBANCE) + "; strong: " + printed_with("%.0f", DYE_STRONG_ABSORBANCE);
	const AcidChart &chart = builtin_acid_chart();
	const std::string colour_how = "the model's own: daylight through it as the bench's optics have it (data/optics/media.json), at the strength that takes its strongest absorbance to " + printed_with("%.0f", DYE_PEAK_ABSORBANCE) + ", named as the readout names a liquid's colour";
	const std::string deep_how = "the model's own: daylight through it as the bench's optics have it (data/optics/media.json), at the strength that takes its strongest absorbance to " + printed_with("%.0f", DYE_STRONG_ABSORBANCE) + ", named as the readout names a liquid's colour";
	for (const AcidRow &row : chart.rows) {
		size_t changes = 0;
		for (const AcidStep &step : row.steps) {
			changes += step.colour ? 1 : 0;
		}
		size_t k = 0;
		for (const AcidStep &step : row.steps) {
			if (!step.colour || !table.has(table.find(step.acid)) || !table.has(table.find(step.base))) {
				continue;
			}
			++k;
			const std::string in_acid = dye_colour(table, step.acid), in_base = dye_colour(table, step.base);
			const std::string deep_acid = dye_colour(table, step.acid, DYE_STRONG_ABSORBANCE), deep_base = dye_colour(table, step.base, DYE_STRONG_ABSORBANCE);
			if (in_acid == in_base && deep_acid == deep_base) { // (its spectra differ, but a reader would see one colour by its name at either strength: no dye to them)
				t.left_off.push_back(step.acid + ": its two forms' colours are both " + in_acid);
				continue;
			}
			Row r{ step.acid, step.acid, changes > 1 ? row.name + ", its " + (k == 1 ? "first" : k == 2 ? "second" : "third") + " change" : row.name, {}, {}, {}, {} };
			r.cells.push_back(page::Fact{ "acid_colour", "in acid", in_acid, colour_how, {} });
			r.cells.push_back(page::Fact{ "base_colour", "in base", in_base, colour_how, {} });
			r.deep.push_back(page::Fact{ "acid_colour_strong", "in acid, strong", deep_acid, deep_how, {} });
			r.deep.push_back(page::Fact{ "base_colour_strong", "in base, strong", deep_base, deep_how, {} });
			r.colour = { dye_rgba(table, step.acid), dye_rgba(table, step.base) };
			r.colour_deep = { dye_rgba(table, step.acid, DYE_STRONG_ABSORBANCE), dye_rgba(table, step.base, DYE_STRONG_ABSORBANCE) };
			std::vector<std::string> paths, designs;
			gibbs_paths(step.acid, sources, paths, designs);
			gibbs_paths(step.base, sources, paths, designs);
			gibbs_paths("hydrogen_ion", sources, paths, designs);
			const double from = std::max(step.pka - AcidChart::CHANGE_HALF, 0.0), to = std::min(step.pka + AcidChart::CHANGE_HALF, chart.most_ph);
			std::vector<page::Fact> one;
			if (page::keep(page::fact("change", "changes over", "pH " + printed_with("%.1f", from) + " to " + printed_with("%.1f", to), paths, sources,
								   "the model's own: its pKa at 25 " + std::string(DEGREES) + "C, " + printed_with("%.2f", step.pka) + ", from its two forms' standard free energies (Stage 1368's acid chart), plus and minus one" + designs_said(designs)),
						works, one, t.left_off)) {
				r.cells.push_back(std::move(one.front()));
			} else {
				r.cells.push_back(page::Fact{ "change", "changes over", "", "", {} });
			}
			t.rows.push_back(std::move(r));
		}
	}
	return t;
}

// (Stage 1433) each metal the tables hold as a solid element and as a bare ion in water: the ion it goes into water as
// most willingly (of its ions, the least standard potential), the electrons it gives up, and that potential; the rows in
// the order of their potentials, the most willing (the least) first. The engine's own: its standard free energies
RefTable metals(const Tables &tables, const chemdata::Sources *sources, const page::Works &works) {
	const chem::SpeciesTable &table = *tables.species;
	RefTable t;
	t.which = Table::metals;
	t.title = "Metals' willingness";
	t.heading = "the order in which metals go into water as ions, most willing first, at 25 " + std::string(DEGREES) + "C";
	t.columns = { Column{ "goes into water as", "", true }, Column{ "standard potential", "V" } };
	// (Stage 1486) the order first, in plain words; a press opens the electrons each gives up and its potential
	t.ends = { "gives up its electrons most readily", "gives up its electrons least readily" };
	t.why = Why{ 0, "why? the electrons \xE2\x80\xBA", "why: hide the electrons",
		"E\xC2\xB0: the standard potential of each metal's ion, from the tables' own energies; the lower, the more readily its electrons go" };
	const auto symbol_of = [](std::string_view formula, int &charge) {
		size_t n = formula.size() > 1 && formula[1] >= 'a' && formula[1] <= 'z' ? 2 : 1;
		if (formula.empty() || formula[0] < 'A' || formula[0] > 'Z') {
			return std::string();
		}
		const std::string symbol(formula.substr(0, n));
		charge = 0;
		if (n == formula.size()) {
			return symbol;
		}
		if (formula[n] != '+' || n + 1 >= formula.size()) {
			return std::string();
		}
		for (size_t k = n + 1; k < formula.size(); ++k) {
			if (formula[k] < '0' || formula[k] > '9') {
				return std::string();
			}
			charge = charge * 10 + (formula[k] - '0');
		}
		return symbol;
	};
	struct Found {
		Row row;
		double volts = 0.0;
	};
	std::vector<Found> found;
	for (const compendium::Row &c : substances(table)) {
		const chem::SpeciesDef &metal = table.species(table.find(c.species));
		int none = 0;
		const std::string symbol = symbol_of(metal.formula, none);
		if (metal.phase != chem::Phase::Solid || metal.wall || symbol.empty() || none != 0 || !metal.has_thermo) {
			continue;
		}
		// its ions: each bare cation of it in water; it goes in as the one of least potential
		const chem::SpeciesDef *ion = nullptr;
		double volts = 0.0;
		for (const chem::SpeciesDef &d : table.all_species()) {
			int charge = 0;
			if (d.phase != chem::Phase::Aqueous || d.retired || !d.has_thermo || symbol_of(d.formula, charge) != symbol || charge <= 0) {
				continue;
			}
			const double e = standard_potential(table, d.id, metal.id);
			if (std::isfinite(e) && (ion == nullptr || e < volts)) {
				ion = &d;
				volts = e;
			}
		}
		if (ion == nullptr) {
			continue;
		}
		Row r{ c.species, c.species, c.first, {}, {}, {}, {} };
		r.cells.push_back(page::Fact{ "ion", "goes into water as", chem::written(ion->formula) + ", giving up " + std::to_string(ion->charge) + (ion->charge == 1 ? " electron" : " electrons"), "the model's own: of its ions in the tables, the one it goes into water as most willingly (the least standard potential)", {} });
		std::vector<std::string> paths, designs;
		gibbs_paths(ion->id, sources, paths, designs);
		gibbs_paths(metal.id, sources, paths, designs);
		gibbs_paths("hydrogen", sources, paths, designs);
		gibbs_paths("hydrogen_ion", sources, paths, designs);
		std::vector<page::Fact> one;
		if (page::keep(page::fact("potential", "standard potential", signed_text("%.2f", volts) + " V", paths, sources,
							   "the model's own: " + std::string(chem::written(ion->formula)) + " + " + std::to_string(ion->charge) + "/2 H2 -> " + std::string(metal.formula) + " + " + std::to_string(ion->charge) + " H+, its standard free energy at 25 " + std::string(DEGREES) + "C over -nF" + designs_said(designs)),
					works, one, t.left_off)) {
			r.cells.push_back(std::move(one.front()));
		} else {
			r.cells.push_back(page::Fact{ "potential", "standard potential", "", "", {} });
		}
		found.push_back(Found{ std::move(r), volts });
	}
	std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.volts < b.volts; });
	for (Found &f : found) {
		t.rows.push_back(std::move(f.row));
	}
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
	case Table::dyes: return dyes(tables, sources, works);
	case Table::metals: return metals(tables, sources, works);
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

void gibbs_paths(std::string_view species, const chemdata::Sources *sources, std::vector<std::string> &paths, std::vector<std::string> &designs) {
	for (const char *key : { "thermo/hf_kj", "thermo/s0" }) {
		std::string p = page::species_path(species, key);
		const chemdata::SourceEntry *e = sources != nullptr ? sources->of(p) : nullptr;
		if (e != nullptr && e->kind == chemdata::ValueClass::Design) {
			designs.push_back(std::move(p));
		} else if (std::find(paths.begin(), paths.end(), p) == paths.end()) {
			paths.push_back(std::move(p));
		}
	}
}

double standard_potential(const chem::SpeciesTable &table, std::string_view ion, std::string_view metal) {
	const chem::SpeciesId i = table.find(ion), m = table.find(metal), h2 = table.find("hydrogen"), h = table.find("hydrogen_ion");
	if (!table.has(i) || !table.has(m) || !table.has(h2) || !table.has(h)) {
		return std::nan("");
	}
	const double kelvin = 298.15;
	const auto g = [&](chem::SpeciesId s) {
		const chem::SpeciesDef &d = table.species(s);
		return d.has_thermo ? d.hf - kelvin * d.s0 : std::nan("");
	};
	const int n = table.species(i).charge;
	if (n <= 0) {
		return std::nan("");
	}
	const double dg = g(m) + n * g(h) - g(i) - 0.5 * n * g(h2); // M^n+ + n/2 H2 -> M + n H+
	return -dg / (n * chem::FARADAY);
}

namespace {

// the daylight through a dissolved species at the strength that takes its strongest absorbance across a tube to PEAK; false
// where it absorbs no visible light
bool dye_through(const chem::SpeciesTable &table, std::string_view species, double peak_absorbance, chem::optics::Spectrum &through) {
	const chem::SpeciesId id = table.find(species);
	const chem::optics::Media &media = table.media();
	if (!table.has(id) || media.kind(id) != chem::optics::Kind::Absorb) {
		return false;
	}
	const chem::optics::Spectrum &eps = media.spectrum(id);
	double most = 0.0;
	for (const double e : eps) {
		most = std::max(most, e);
	}
	if (!(most > 0.0)) {
		return false;
	}
	for (size_t k = 0; k < eps.size(); ++k) {
		through[k] = chem::portable::pow(10.0, -peak_absorbance * eps[k] / most);
	}
	return true;
}

} // namespace

std::string dye_colour(const chem::SpeciesTable &table, std::string_view species, double peak_absorbance) {
	chem::optics::Spectrum through{};
	if (!dye_through(table, species, peak_absorbance, through)) {
		return "colourless";
	}
	return colour_name(to_lab(chem::optics::colour(through))).name;
}

uint32_t dye_rgba(const chem::SpeciesTable &table, std::string_view species, double peak_absorbance) {
	chem::optics::Spectrum through{};
	if (!dye_through(table, species, peak_absorbance, through)) {
		return 0;
	}
	int code[3] = { 0, 0, 0 };
	shown(chem::optics::colour(through), code);
	return (static_cast<uint32_t>(code[0]) << 24) | (static_cast<uint32_t>(code[1]) << 16) | (static_cast<uint32_t>(code[2]) << 8) | 0xffu;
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
		size_t cells = 0;
		for (size_t k = 0; k < r.cells.size(); ++k) {
			const page::Fact &c = r.cells[k];
			if (c.value.empty()) {
				continue;
			}
			++cells;
			if (k < t.columns.size() && t.columns[k].words) {
				if (!model_own(c)) { // (words: the model's own, saying how; no number in them to cite)
					return of + r.key + ": its " + t.columns[k].label + " says not how the model makes it";
				}
				continue;
			}
			shown.push_back(c);
		}
		for (size_t k = 0; k < r.deep.size(); ++k) { // (Stage 1486: a second strength's words: the model's own, saying how)
			if (!r.deep[k].value.empty() && !model_own(r.deep[k])) {
				return of + r.key + ": its " + r.deep[k].label + " says not how the model makes it";
			}
		}
		if (cells == 0) {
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
