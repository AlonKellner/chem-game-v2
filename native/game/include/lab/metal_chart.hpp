#pragma once
// The notebook's metal chart (Stage 1173, GAME_SPEC §13.29 The reaction log and the metal chart): a row a metal ion the
// engine brings out of water as a solid (its hydroxide or oxide, whichever its equilibria hold), at what pH that solid
// stands and where it dissolves again in strong base, from the engine's own speciation at 0.01 mol/kg and 25 °C. Made at
// build, never in play: `chem_tool metal-chart --write` writes data/metal_chart.json, embedded; invariant MC1 holds the
// file to a fresh making. And the small memory of what the player has met that chooses the rows shown.
#include "lab/lab.hpp"

#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
class Reaction;
} // namespace chem

namespace lab {

// a precipitation pH measured, where data/ holds one (none does yet): its pH and its reference's id
struct MeasuredPh {
	double ph = 0.0;
	std::string ref;
	bool operator==(const MeasuredPh &) const = default;
};

struct MetalRow {
	std::string id; // the metal ion's species ("copper_ion")
	std::string element; // its element's symbol ("Cu")
	std::string name; // as the chart says it ("copper(II)", "aluminium")
	std::string solid; // the solid its equilibria bring out ("copper_hydroxide", "silver_oxide")
	// where its solid first stands as base is added (0.1 % of the metal in it), and the base that takes it there: mol of
	// sodium hydroxide a kilogram of water beyond the salt (negative: nitric acid)
	double forms_ph = 0.0, forms_base_mol = 0.0;
	// where it is all dissolved again in strong base (0.1 % left), at or under MOST_PH; none: it stands to MOST_PH
	std::optional<double> dissolves_ph, dissolves_base_mol;
	bool ammonia = false; // the engine holds an equilibrium dissolving its solid in ammonia (an ammine)
	std::optional<MeasuredPh> measured;
	bool operator==(const MetalRow &) const = default;
};

struct MetalChart {
	static constexpr double MOLALITY = 0.01; // mol of the metal a kilogram of water, its salt the nitrate
	static constexpr double CELSIUS = 25.0;
	static constexpr double MOST_PH = 14.0; // the bar's end
	static constexpr double SOLID_SHARE = 1e-3; // an edge: this share of the metal in the solid
	double molality = MOLALITY, celsius = CELSIUS, most_ph = MOST_PH;
	std::vector<MetalRow> rows; // by forms_ph, the first to come out first
	bool operator==(const MetalChart &) const = default;
};

// (§13.29) the chart made by the engine: each metal ion and solid that one of `reactions`' equilibria join (the solid of
// that metal, oxygen and hydrogen alone), a kilogram of water holding MOLALITY of its nitrate at CELSIUS, sodium hydroxide
// or nitric acid added, each mixture solved by chem::equilibrium_open (held at CELSIUS: its enthalpy set again at the
// answer's amounts), the edges found by bisection on the base added. False, with the reason, where a solve fails.
bool make_metal_chart(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, MetalChart &out, std::string &why);
// one mixture of make_metal_chart's: the metal ion's id, the base added (mol a kg; negative, nitric acid); its pH and
// the share of the metal in `solid`; false where the solve fails
bool metal_mixture(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, std::string_view ion, std::string_view solid, double base_mol, double &ph,
		double &solid_share, std::string &why);

// data/metal_chart.json (chem-metal-chart/1), and back
std::string metal_chart_json(const MetalChart &chart);
bool parse_metal_chart(std::string_view json, MetalChart &out, std::string &why);
// the build's (data/metal_chart.json, embedded)
const MetalChart &builtin_metal_chart();

// MC1 (§18): a chart is a fresh making's: the same rows, ions and solids, each edge within `ph_within` of its pH (both
// there or neither), the ammonia note the same. "" when it holds, else what fails (starting "MC1")
std::string check_MC1(const MetalChart &file, const MetalChart &fresh, double ph_within = 0.01);

// (§13.29) what the player has met: the elements and species of what each vessel they handled held. Small and in one
// place: the compendium's fuller memory (Stage 1277) may take it over
struct MetMemory {
	std::set<std::string> elements; // symbols
	std::set<std::string> species; // ids
	// a vessel handled: its contents met; true where something was new
	bool meet(const ItemView &v, const chem::SpeciesTable &table);
	// whether a species of this formula was met (ammonia: "NH3", in water or as gas)
	bool met_formula(std::string_view formula, const chem::SpeciesTable &table) const;
	bool empty() const { return elements.empty() && species.empty(); }
	bool operator==(const MetMemory &) const = default;
};

// the chart's rows for a metal met, in its order
std::vector<const MetalRow *> rows_met(const MetalChart &chart, const MetMemory &met);
// a row as a sentence (the tree's value of its element; what the puzzles read off it): "copper(II): its solid,
// copper hydroxide, forms at pH 5.2 and stands to 14", "... dissolves again at pH 12.3 in strong base"; the ammonia note
// where `ammonia_seen`; a measured pH beside it
std::string row_said(const MetalRow &row, bool ammonia_seen);

} // namespace lab
