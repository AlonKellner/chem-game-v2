#pragma once
// The notebook's acid chart (Stage 1368, GAME_SPEC §13.30 The acid chart): a row an acid or a base of the tables, the
// share of each of its forms against pH from 0 to 14, each pKa marked, and where an indicator the player has met changes
// colour. The rows are the engine's own: each equilibrium of the simulation that moves one hydrogen ion between a
// dissolved species and its conjugate joins them, and the joined forms of one parent make a row (H3PO4 / H2PO4- /
// HPO4 2- / PO4 3-); each pKa is the tables' own free energy of that step at 25 °C. Made at build, never in play:
// `chem_tool acid-chart --write` writes data/acid_chart.json, embedded; invariant AB1 holds the file to a fresh making.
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

// a pKa measured, where data/acid_constants.json holds one: its value, its reference's id (data/references.json) and
// what the source says it of (its conditions where they are not the engine's: 25 °C, no ionic strength)
struct MeasuredPka {
	double pka = 0.0;
	std::string ref, note;
	bool operator==(const MeasuredPka &) const = default;
};

// one step of a row: `acid` gives a hydrogen ion and is `base`
struct AcidStep {
	std::string id; // the equilibrium's (data/reactions.json)
	std::string acid, base;
	double pka = 0.0; // the engine's, at 25 °C: the step's standard free energy over RT ln 10, to three decimals
	// its two forms are coloured differently by the optics (data/optics/media.json): one absorbs and the other not, or
	// each by a spectrum of its own. An indicator's change: its range is pka ± 1
	bool colour = false;
	std::optional<MeasuredPka> measured;
	bool operator==(const AcidStep &) const = default;
};

struct AcidRow {
	std::string id; // its most acid form, the row's key ("phosphoric_acid_aq")
	std::string name; // as the chart says it: that form's scientific name ("phosphoric acid")
	std::vector<std::string> forms; // the most acid first
	std::vector<std::string> formulas; // each form's, as the table writes it ("H2PO4-1")
	std::vector<AcidStep> steps; // forms.size() - 1: steps[k] joins forms[k] and forms[k + 1]
	bool operator==(const AcidRow &) const = default;
};

struct AcidChart {
	static constexpr double CELSIUS = 25.0;
	static constexpr double MOST_PH = 14.0; // the plot's end
	static constexpr double CHANGE_HALF = 1.0; // an indicator's colour changes over its pKa ± this
	double celsius = CELSIUS, most_ph = MOST_PH;
	std::vector<AcidRow> rows; // by their first pKa
	bool operator==(const AcidChart &) const = default;
};

// (§13.30) the chart made from the engine's tables: each equilibrium of `reactions` whose terms besides water, H+ and
// OH- are one dissolved species on each side, and which moves one hydrogen ion between them (an acid giving it, or a base
// taking it from water by OH-), is a step; the steps joined by their forms make the rows. A form holding an element the
// tables hold as a bare cation (a metal's: copper's, iron's hydroxo ions) is the metal chart's (§13.29), and its row is
// left out. `measured`: data/acid_constants.json (chem-acid-constants/1), each step's measured pKa by its acid's id.
// False, with the reason, where the tables do not make one.
bool make_acid_chart(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, std::string_view measured, AcidChart &out, std::string &why);
// the build's measured constants (data/acid_constants.json, embedded)
std::string_view builtin_acid_constants();

// the share of each of a row's forms at `ph`, the most acid first, by its steps' pKa (an ideal dilute solution: each
// step's ratio 10^(pH - pKa)); they sum to 1
std::vector<double> form_shares(const AcidRow &row, double ph);

// data/acid_chart.json (chem-acid-chart/1), and back
std::string acid_chart_json(const AcidChart &chart);
bool parse_acid_chart(std::string_view json, AcidChart &out, std::string &why);
// the build's (data/acid_chart.json, embedded)
const AcidChart &builtin_acid_chart();

// AB1 (§18): a chart is a fresh making's: the same rows, forms and steps in the same order, each pKa within `within` of
// the fresh one's, each colour change and measured pKa the same. "" when it holds, else what fails (starting "AB1")
std::string check_AB1(const AcidChart &file, const AcidChart &fresh, double within = 0.01);

// (§13.30) the chart's rows for what was met, in its order: a row one of whose forms a met species is (`met`, the
// compendium's memory, lab::compendium::Memory::met), or a met formula unit's ions hold (a card's "sodium acetate": its
// masters in `table`, acetate's)
std::vector<const AcidRow *> acid_rows_met(const AcidChart &chart, const std::set<std::string> &met, const chem::SpeciesTable &table);
// an indicator's colour change: the row it is a step of, its pKa, and its range (pKa ± CHANGE_HALF, within 0 and 14)
struct ColourChange {
	const AcidRow *row = nullptr;
	const AcidStep *step = nullptr;
	double from = 0.0, to = 0.0;
};
// every colour change of a row met (one of the indicator's forms met), in the chart's order
std::vector<ColourChange> colour_changes_met(const AcidChart &chart, const std::set<std::string> &met, const chem::SpeciesTable &table);
// a row as a sentence (the tree's value of its element): "acetic acid: CH3COOH below pH 4.77, CH3COO- above; pKa
// 4.77 (measured 4.76)"; the colour changes `changes` mark on it after
std::string acid_row_said(const AcidRow &row, std::span<const ColourChange> changes);

} // namespace lab
