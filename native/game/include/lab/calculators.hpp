#pragma once

#include "chem/species.hpp"
#include "lab/compendium_page.hpp"
#include "lab/limits.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The calculators a puzzle gives and a player makes (GAME_SPEC §13.34, Stage 1432; docs/roadmap/CALCULATORS.md, the
// user's q1479; docs/TDD_1432_CALCULATORS_FORM.md), pure and engine-free. A calculator is data in one JSON form: its
// name, its inputs (each a name, a unit and a source) and its results (each a name, a unit and a formula over the
// inputs and the results above it). Formulas are typed; units are checked and converted; CA1 (§18) holds each result to
// its formula.
namespace lab::calcs {

// ---- Units (§13.34 "Units")

// A dimension: the exponents of the SI base units kg, m, s, mol, K, A
struct Dim {
	std::array<int8_t, 6> e{};
	bool operator==(const Dim &) const = default;
	bool none() const { return *this == Dim{}; }
};
// A unit: a value v in it is v * scale + offset in SI. A temperature alone ("°C", "K") is a point on the scale (point:
// °C's offset 273.15); "Δ°C" and "ΔK" are differences; inside a compound unit (J/(g °C)) a degree is a kelvin's size.
struct Unit {
	Dim dim;
	double scale = 1.0;
	double offset = 0.0;
	bool point = false; // a temperature, °C or K alone
	bool difference = false; // Δ°C or ΔK alone
	std::string text; // as written
};
// "g/mL", "J/(mol K)", "mol/L", "cm3", "m^3", "s^-1", "%", "" or "1" (a plain number); false with why
bool parse_unit(std::string_view text, Unit &out, std::string &why);
// a dimension in words where it has a name ("a mass", "a volume", "a concentration"), else "kg m^-1 s^-2"
std::string words(const Dim &d);
// a dimension as SI base units ("kg m^-3"; "" for none)
std::string si(const Dim &d);
// v in `from` as a value in `to`; false with why where their dimensions differ (temperatures as points, °C to K)
bool convert(double v, std::string_view from, std::string_view to, double &out, std::string &why);

// ---- The form (§13.34 "The form")

// Where an input's value comes from. Stage 1432 declares it alone; stage B fills readings and shown properties.
enum class Source { Typed, Reading, Shown };
struct Input {
	std::string name, unit;
	Source source = Source::Typed;
};
struct Result {
	std::string name, unit, formula;
};
struct Calculator {
	std::string name;
	std::vector<Input> inputs;
	std::vector<Result> results;
};
// {"name", "inputs": [{"name", "unit", "source"?: "typed" | "reading" | "shown"}], "results": [{"name", "unit",
// "formula"}]}: strict, a key it does not know refused naming where
bool read(std::string_view json, Calculator &out, std::string &why);
std::string write(const Calculator &calc);

// A sourced constant a formula may name (data/calculators.json, its values CODATA 2018's)
struct Constant {
	std::string symbol, name, unit;
	double value = 0.0;
};
const std::vector<Constant> &constants();
// The given calculators (data/calculators.json): Stage 58's fixed sums in this form
const std::vector<Calculator> &given();

// ---- Names
// A name is one or more words: it starts with a letter, and holds no + - * / ^ ( ) = × ÷ − · and no two spaces in a row;
// its unit is apart (a label "chalk amount (g)" is the name "chalk amount" and the unit "g"). In a formula a name is one
// token whatever its words, matched whole (the longest that fits, ending at a word's end), and it may be followed by its
// own unit in brackets, which is read past. The constants' symbols and the functions' names are taken.
bool valid_name(std::string_view name, std::string &why);

// The names that complete what is typed at the end of `typed`, for result `result` (the inputs, the results above it,
// the constants, the functions): `from` is where the completed part starts (bytes), `names` the full names, in that order
struct Completion {
	size_t from = 0;
	std::vector<std::string> names;
};
Completion complete(const Calculator &calc, int result, std::string_view typed);

// ---- Formulas and their evaluation

// A result's value, in its stated unit, or why it has none ("col 12: mass (g) + volume (mL): a mass and a volume cannot
// be added"; "needs a value for vinegar volume")
struct Shown {
	bool ok = false;
	double value = 0.0;
	std::string why;
};
// What the calculator itself says is wrong with it (a duplicate name, a unit not known), before any formula
std::vector<std::string> problems(const Calculator &calc);
// Each result in order over the inputs' values (each in its input's unit; none: not given). The table for M(formula)
std::vector<Shown> evaluate(const chem::SpeciesTable &table, const Calculator &calc, const std::vector<std::optional<double>> &inputs);
// A formula alone over named values (each a value and its unit): its value in SI and its dimension, or why not
struct Named {
	std::string name;
	double value = 0.0;
	std::string unit;
};
struct Formula {
	bool ok = false;
	std::string why;
	double si = 0.0;
	Dim dim;
};
Formula evaluate_formula(const chem::SpeciesTable &table, std::string_view formula, const std::vector<Named> &values);

// CA1 (§18): every result shown equals its formula evaluated over the inputs and the results shown above it, in its
// stated unit (within 1e-12 of it, relative), and its unit is the formula's dimension; every name a formula names is
// there; a result refused is one whose formula cannot be evaluated. "" where it holds, else a message starting "CA1"
std::string check_CA1(const chem::SpeciesTable &table, const Calculator &calc, const std::vector<std::optional<double>> &inputs, const std::vector<Shown> &shown);

// ---- The inputs' sources (§13.34 "Sources", Stage 1485; docs/TDD_1485_CALCULATOR_SOURCES.md)
// An input is filled by a pick: a number typed, a reading the player took (the notebook's entry, as recorded: its
// offset and resolution, never the truth), or a number the screen shows in words that do not change (a given label's,
// a met substance's sourced page fact, the puzzle's text). Whatever changes with time (a vessel's details too: its
// weight "N g in it", its temperature) comes in through the notebook, so every pick can be held to what was shown
// (CA2). A pick keeps what it took until the player picks again: no calculator in the notebook is live.

// A number as written ("14.20", "0.10 M HCl", "75 mmol", "100.086 g/mol", "1.1 × 10^−10 mol²/L²"): its value, the place
// of its last digit (0.01; 1e-11) and the unit written right after it ("" where none parse_unit reads)
struct Written {
	bool ok = false;
	double value = 0.0, last = 0.0;
	std::string unit, why;
};
// the `nth` number (from 0) in `text`, as written; why where there is none
Written written(std::string_view text, int nth = 0);

// What the screen has shown the player, as the screen gives it (stage C fills it from the lab's view): CA2's ground
struct Seen {
	// a notebook entry as recorded, and what its instrument states (no instrument: none; a details line taken into the
	// notebook states its own last digit as its resolution)
	struct Entry {
		std::string label;
		int64_t ticks = 0;
		std::string item, what, measure = "g"; // its quantity
		std::string of; // the item whose sample it read ("": the quantity's own item)
		double value = 0.0;
		std::string unit;
		bool instrument = false;
		bool stated = false; // what its instrument states is known
		double error = 0.0, resolution = 0.0; // as `lab::Stated` states them
	};
	std::vector<Entry> notebook; // oldest first, as the lab keeps it (at most `notebook_most`)
	size_t notebook_most = 2000; // (lab::NOTEBOOK_MOST)
	// each vessel's declared labels (type and text), as it wears them now
	struct Vessel {
		std::string item;
		std::vector<std::pair<std::string, std::string>> labels;
	};
	std::vector<Vessel> vessels;
	std::vector<lab::page::SubstancePage> pages; // the met substances' pages (their sourced facts alone)
	// the puzzle's words shown so far, each where it stands ("summary", "tutorial 2", "hint 1") and its text
	std::vector<std::pair<std::string, std::string>> texts;
	Limits limits; // the bench's (its secret rules)
	bool solved = false; // a secret bench solved tells all
};

// The secret word that keeps a notebook entry's quantity from view on a secret vessel ("contents" for a species' or a
// spectrum's, "mass" for a balance's display, "volume" for a level, "ph", "pressure", "conductivity"; "" for one always
// told: a temperature, a valve, a circuit's)
std::string secret_word(const Seen::Entry &entry);

// One input's pick, and what it took (kept until the next pick). JSON, by kind:
//   {"input", "typed": "25.0", "unit": "mL"}
//   {"input", "reading": {"label", "ticks"}, "value", "unit", "error"}
//   {"input", "label": {"item", "type", "nth"}, "value", "unit", "error"}
//   {"input", "page": {"species", "fact"}, "value", "unit", "error"}
//   {"input", "text": {"where", "nth"}, "value", "unit", "error"}
// "value", "unit" and "error" are what was taken, in the unit it was shown in (a typed one's are its text's)
struct Pick {
	std::string input; // the input's name
	enum class Kind { Typed, Reading, Label, Page, Text };
	Kind kind = Kind::Typed;
	std::string typed; // Typed: as typed
	std::string label; // Reading: the entry's label; Label: the vessel; Page: the species; Text: where
	int64_t ticks = 0; // Reading: the entry's moment
	std::string type; // Label: the label's type; Page: the fact's id
	int nth = 0; // Label, Text: which number in the words
	double value = 0.0, error = 0.0; // what was taken, ± in `unit`
	std::string unit;
	bool operator==(const Pick &) const = default;
};
// A calculator's picks, saved with the screen's work (not digested): {"calculator", "picks": [...]}
struct Filled {
	std::string calculator;
	std::vector<Pick> picks;
	bool operator==(const Filled &) const = default;
};
bool read_filled(std::string_view json, Filled &out, std::string &why);
std::string write_filled(const Filled &filled);

// What the pickers offer input `input` (its unit's dimension; a temperature point for a point): the notebook's entries,
// the given labels' numbers, the met pages' facts and the texts' numbers, each a pick with what it would take, in that
// order (the newest entry first); a secret vessel's kept quantities never
std::vector<Pick> offers(const Calculator &calc, int input, const Seen &seen);
// A typed pick: its value and error (half its last digit) from its text, in `unit`; why where the text is no number
bool typed(std::string_view input, std::string_view text, std::string_view unit, Pick &out, std::string &why);

// An input's value from its pick, in the input's unit, with its error (± in the input's unit; a temperature's error a
// difference)
struct Taken {
	bool ok = false;
	double value = 0.0, error = 0.0;
	std::string why; // "needs a value for vinegar volume"; "vinegar volume is a volume, not a mass (g)"
	std::string from; // its source in words: "the balance, 14:02 (± 0.025 g)"
};
std::vector<Taken> taken(const Calculator &calc, const Filled &filled);

// A result with its ± (§13.34 "Uncertainty"): first-order propagation of the inputs' errors, independent inputs added
// in quadrature, inputs that picked the same source moved together: δR = sqrt(Σ_s (Σ_{i∈s} ∂R/∂x_i δx_s)²)
struct Uncertain {
	Shown shown; // the value, as `evaluate` gives it
	double error = 0.0; // ± in the result's unit
	std::string text; // "2.47 ± 0.03 g"
};
std::vector<Uncertain> evaluate_uncertain(const chem::SpeciesTable &table, const Calculator &calc, const Filled &filled);
// A value and its ± in sensible figures: the ± to one significant figure (two where its first is 1), the value to the
// same place; far from 1, "(1.23 ± 0.05) × 10^−4 mol/L"; no ± (0): three significant figures
std::string with_error(double value, double error, std::string_view unit);

// CA2 (§18): no input reads what the screen has not shown: a reading's pick is an entry of the notebook (or one the full
// notebook has since let go), holding its value and unit as recorded and its instrument's stated error, and of no
// quantity its secret vessel keeps; a label's pick is a number in the words of a declared label of an offered type the
// vessel wears; a page's a sourced fact of a met substance's page; a text's a number in a text shown; a typed one its
// own text's. "" where it holds, else a message starting "CA2"
std::string check_CA2(const Calculator &calc, const Filled &filled, const Seen &seen);

} // namespace lab::calcs
