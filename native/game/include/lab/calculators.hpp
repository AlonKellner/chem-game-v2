#pragma once

#include "chem/species.hpp"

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

} // namespace lab::calcs
