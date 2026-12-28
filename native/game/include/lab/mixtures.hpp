#pragma once

#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The named mixtures (Stage 1622, GAME_SPEC §13.27, docs/TDD_1622_MIXTURES_DATA.md, docs/roadmap/COMPENDIUM_VIEWS.md §3): the blends with
// no single formula that the compendium will name (data/mixtures.json, chem-mixtures/1), each a row with a source and two or more
// components that are species of the table, and the recognizer of each kind that says whether a vessel's contents are one.
namespace chem {
class SpeciesTable;
}

namespace lab {

struct SubstanceView;

namespace mixtures {

struct Component {
	std::string species; // a species id of the table
	std::string part; // solvent, solute or gas
};

struct Fraction {
	std::string species;
	double x = 0.0; // its mole fraction, the source's own
	double tolerance = 0.0; // how far a vessel's share may lie from the row's, relative to it (a stated choice, data/sources.json)
};

struct Omitted {
	std::string constituent; // a constituent of the source's the row does not hold
	double x = 0.0;
};

// How a blend is made, by kind: a solution's named solute in a range of its basis (mass_fraction or molality), either end open where
// the source states one end; a gas's fractions
struct Proportions {
	std::string solute, basis;
	std::optional<double> min, max;
	std::vector<Fraction> fractions;
	std::vector<Omitted> omitted;
	std::vector<std::string> ignore; // gases not counted (the dry basis)
	double ignored_at_most = 1.0; // (Stage 1704) the most of the gas's moles the ignored may be (0.5: more than half is the ignored gas's own, mostly steam is steam, not air); 1: no limit
	double foreign = 0.0; // the most of a vessel's gas, or of its dissolved mass, that is none of the row's (a stated choice)
	double total = 0.0; // the source's own sum of fractions and omitted
};

struct Mixture {
	std::string id, everyday, scientific, kind; // kind: solution or gas
	std::vector<Component> components;
	Proportions proportions;
	std::vector<std::string> source; // data/references.json's works
	std::string rule;
};

// A trace in a vessel, g: under it a substance is not held (§13.27's 0.05 mg, the readout's own test of what a vessel holds, a design choice of Stage 63 held by no
// measurement). The ONE place of it (Stage 1704): the screen's meeting, the names, the readout and the booknotes all read this.
inline constexpr double TRACE_G = 0.00005;

// JSON read as the file's rows against TABLE: a row with no source, with fewer than two components, with a component TABLE lacks, with an id
// that is a species' or another row's, of no known kind or with proportions its kind cannot read is REFUSED (nothing returned, WHY says
// which and why: a solution's components are each a solvent or a solute, each substance once; a gas's `total` is the sum of its fractions and `omitted` within 1e-6). A row is never filled in.
std::optional<std::vector<Mixture>> read(std::string_view json, const chem::SpeciesTable &table, std::string &why, const std::set<std::string> *works = nullptr);
// the build's rows (data/mixtures.json, embedded) against the lab's table
const std::vector<Mixture> &all();
const Mixture *find(std::string_view id);

// Whether CONTENTS (a vessel's, as its view lists them) are the mixture, by the recognizer of its kind: no branch for a mixture.
// A solution: the vessel's liquids are the solvent, what is dissolved is the solutes alone (but `foreign` of the dissolved mass), and the named solute's amount lies in the range.
// A gas: every component's mole fraction, of the gas held less the ignored, is within its tolerance (relative) of the row's share of the components, and the rest at most `foreign`.
bool recognizes(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table);
bool recognizes_solution(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table);
bool recognizes_gas(const Mixture &row, const std::vector<SubstanceView> &contents, const chem::SpeciesTable &table);

// a row's components as links to their pages: the species ids, in the row's order
std::vector<std::string> links(const Mixture &row);

// CV2 (§18): each row has a source (each a work of WORKS, the ids of data/references.json, where given), two or more components each a species of TABLE, and an id no species has (nor another row);
// "" where it holds, else what fails (starting "CV2")
std::string check_CV2(const chem::SpeciesTable &table, std::span<const Mixture> rows, const std::set<std::string> *works = nullptr);

} // namespace mixtures
} // namespace lab
