#pragma once
// The reference tables a bench gives (Stage 1433, GAME_SPEC §13.35; docs/roadmap/REFERENCE_TABLES.md stage RT-A; the
// user's "tools ... with more technical info more often"): tables a player looks things up in, each made from the data
// and the model, never typed in for the table. Each heads its numbers with what they are ("g in each mL, at 25 °C"); a
// row is a kind of substance (a species of the tables, or a solution of one at a stated strength), never what one
// vessel holds; each number has its unit and stands on values of the data, each with its source, as a compendium page's
// facts do (lab::page's sourced rule, PG1): a value as given, or the model's own computation from such values (its
// `how` says which). A table a bench gives may name its rows (a puzzle's: only those). RT1 (§18). The screen's side (the
// notebook's reference pages) is RT-B's.
//
// The bench's "tools" (Stage 1391's, §13.32) is read here for every study aid it gives: the calculator and the tables.
#include "lab/compendium_page.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
class Reaction;
} // namespace chem

namespace lab {
struct Tables;
}

namespace lab::reftab {

// ---- the tables
enum class Table { densities, solubility, dyes, metals };
inline constexpr std::array<std::string_view, 4> TABLE_NAMES = { "densities", "solubility", "dyes", "metals" };
std::string_view name_of(Table t);
// false where NAME is none of TABLE_NAMES
bool table_named(std::string_view name, Table &out);

// the solubility table's temperatures, C: the model's own equilibrium at each (water liquid at 1 atm)
inline constexpr std::array<double, 4> SOLUBILITY_C = { 0.0, 20.0, 60.0, 100.0 };
// the densities' temperature, C: the table's molar volumes are at 25 C, and the bench's solution density there
inline constexpr double DENSITY_C = 25.0;
// (dyes) each form's colour is daylight through it at the strength that takes its strongest absorbance to this, over a
// tube's width: the hue it shows where it is plain to see, the table's choice
inline constexpr double DYE_PEAK_ABSORBANCE = 1.0;
// (Stage 1486; Chem, 2026-12-25) a colour's name depends on strength: at DYE_PEAK_ABSORBANCE (a few drops in a flask)
// methyl orange's and methyl red's acid forms read pink, at this they read red and crimson, the textbook's words. The
// table shows each form at both strengths, and its page says which is which (RefTable::note)
inline constexpr double DYE_STRONG_ABSORBANCE = 4.0;
// the solutions the densities table shows, each a salt dissolved in water at mass percents (the strengths a row is
// made at, the table's choice; the density at each the model's own, chem::liquid_density, as the bench has it)
struct Solution {
	std::string_view key; // the rows' name, as a puzzle names them ("salt water")
	std::string_view salt; // the solid dissolved, a species id
	std::array<double, 3> percent; // g of it in 100 g of the solution
};
inline constexpr std::array<Solution, 1> SOLUTIONS = { Solution{ "salt water", "sodium_chloride", { 5.0, 10.0, 20.0 } } };

struct Column {
	std::string label; // "density", "20 °C"
	std::string unit; // "g/mL"
	// (dyes, metals) a column of words, not numbers: what the engine shows or names (a colour by daylight, the ion a metal
	// goes into water as), each the model's own, with how it is made; no number stands in it, so none is cited
	bool words = false;
};
struct Row {
	std::string key; // what a bench names it by: its species' id, or a solution's key ("salt water")
	std::string species; // the kind of substance it is: a species id (a solution's: its salt's)
	std::string name; // as a reader reads it: its first name (data/names.json), a solution's "salt water, 5 %"
	std::vector<page::Fact> cells; // one a column, in order; a cell with no value is one the model has not
	// (Stage 1486; dyes) a column of words' second reading, at the deeper strength (DYE_STRONG_ABSORBANCE): `deep[k]` for
	// column k, drawn under `cells[k]`; fewer than the columns, or a cell with no value, where a column has none
	std::vector<page::Fact> deep;
	// (Stage 1486; dyes) each words cell's colour as the screen shows it (sRGB 0xRRGGBBff; 0 where colourless or none), and its
	// deeper reading's: the swatch drawn by its name
	std::vector<uint32_t> colour, colour_deep;
};
// (Stage 1486; metals) a reading a press opens: the columns from `from` on are shut until asked (the table's own words for
// the button shut and open, and the line that tells what the columns are, shown with them)
struct Why {
	size_t from = 0;
	std::string shut, open, note;
};
struct RefTable {
	Table which = Table::densities;
	std::string title; // "Densities"
	std::string heading; // what its numbers are: "g in each mL, at 25 °C"
	std::vector<Column> columns;
	std::vector<Row> rows;
	std::vector<std::string> left_off; // "<key>: why" for each cell the data has that was left off for want of a source
	std::string note; // (Stage 1486) a line under the rows, where the numbers need one: the dyes' two strengths ("" none)
	std::optional<Why> why; // (Stage 1486) the metals' electrons, shut until asked
	std::array<std::string, 2> ends; // (Stage 1486) an ordered table's plain words by its first row and its last ("" none)
	std::string waits; // a table declared whose data is not yet in the build: what it waits for ("" where made; none now)
	const Row *row(std::string_view key) const; // the first of KEY's rows; null where none
};

// a table made from TABLES and its data's SOURCES (null: no fact is shown, each left off) and WORKS
RefTable make(Table which, const Tables &tables, const chemdata::Sources *sources, const page::Works &works);
// THE table as a bench gives it: only the rows NAMED (by key) where it names them
RefTable given_rows(RefTable table, std::span<const std::string> named);
// the names of NAMED that are no row's key in TABLE ("" where every one is): what a bench may not name
std::string unknown_rows(const RefTable &table, std::span<const std::string> named);
// one cell's value is the model's own computation (else a value of the data as given)
bool model_own(const page::Fact &cell);
// (dyes, metals) what a species' standard free energy at 25 C stands on, appended to PATHS: its entropy and its enthalpy
// of formation, each by its path; one whose entry is a design (the game's own choice: a convention, H+'s nought, an
// element's; an anchor, an indicator's form with no heat of ionisation) is not cited but said, in DESIGNS ("<path>")
void gibbs_paths(std::string_view species, const chemdata::Sources *sources, std::vector<std::string> &paths, std::vector<std::string> &designs);
// (metals) a metal's standard potential, V, for its ion ION and the solid METAL: M^n+ + n/2 H2(g) -> M(s) + n H+, its
// standard free energy over -n F at 25 C, from the tables' own enthalpies and entropies (NaN where a term has none)
double standard_potential(const chem::SpeciesTable &table, std::string_view ion, std::string_view metal);
// (dyes) a dissolved species' colour by daylight, named as the readout names a liquid's (ISCC-NBS Level 2), at the
// strength that takes its strongest absorbance across a tube to PEAK_ABSORBANCE (Stage 1486: DYE_STRONG_ABSORBANCE too); "colourless" where it absorbs no visible light
std::string dye_colour(const chem::SpeciesTable &table, std::string_view species, double peak_absorbance = DYE_PEAK_ABSORBANCE);
// (Stage 1486) the same colour as the screen shows it: sRGB, 0xRRGGBBff; 0 where the species is colourless (an outlined box)
uint32_t dye_rgba(const chem::SpeciesTable &table, std::string_view species, double peak_absorbance = DYE_PEAK_ABSORBANCE);

// ---- what a bench gives (its "tools"): the calculator and the tables, each with the rows it names
enum class Where { free_lab, tutorial, puzzle };
struct Given {
	bool calculator = false;
	struct Named {
		Table table = Table::densities;
		bool all = true; // every row; else only `rows`
		std::vector<std::string> rows;
	};
	std::vector<Named> tables; // in TABLE_NAMES's order
	const Named *table(Table t) const; // null where it is not given
};
// a bench's "tools" where it says (each "calculator" or "reference:<table>", a string or {"reference:<table>": [rows]}),
// else every aid but in a puzzle, where none (§13.32's rule, one for every aid)
Given given(std::string_view bench_json, Where where);
// what names a vessel on a bench: each item's id and each of its labels' texts
std::vector<std::string> vessels_of(std::string_view bench_json);

// ---- RT1 (§18): every row stands on sourced data or the model's own computation (each cell shown passes PG1, and a row
// shows at least one; a cell of a column of words is the model's own, saying how); a bench's table shows only the rows it names (NAMED, where given); a row is a kind of substance (a
// species of TABLE, keyed by its id or as a solution of it), never what one vessel holds (a row keyed otherwise is
// refused, and named as a vessel where its key or name is one of VESSELS). "" where it holds
std::string check_RT1(const RefTable &t, const chem::SpeciesTable &table, const page::Works &works, const std::vector<std::string> *named, std::span<const std::string> vessels);

// the table as lines of text: its title and heading, its columns, a row a line (each cell its value and its source's
// class, or "model"), then the works its cells cite
std::string printed(const RefTable &t, const page::Works &works);

} // namespace lab::reftab
