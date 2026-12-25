// The calculators a puzzle gives and a player makes (GAME_SPEC §13.34, Stage 1432; docs/roadmap/CALCULATORS.md): the
// form, formulas, units, names completed, the constants, M(formula), CL1, and Stage 58's sums as given calculators.
#include "lab/calculators.hpp"
#include "lab/calculator.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>

using namespace lab::calcs;

namespace {

const chem::SpeciesTable &table() {
	return chem::builtin_species();
}

// puzzle 53's first given calculator, in the user's words; what dissolves per 1 mL is a mass per volume, g/mL (as "g",
// the product is a mass times a volume, refused: below)
Calculator chalk() {
	Calculator c;
	std::string why;
	const bool ok = read(R"j({"name": "Chalk in vinegar",
		"inputs": [{"name": "chalk dissolved per 1 mL of vinegar", "unit": "g/mL"}, {"name": "vinegar volume", "unit": "mL", "source": "reading"}],
		"results": [{"name": "chalk amount", "unit": "g", "formula": "chalk dissolved per 1 mL of vinegar (g/mL) × vinegar volume (mL)"}]})j",
		c, why);
	REQUIRE_MESSAGE(ok, why);
	return c;
}

Formula f(std::string_view text, const std::vector<Named> &values = {}) {
	return evaluate_formula(table(), text, values);
}

std::string refused(std::string_view text, const std::vector<Named> &values = {}) {
	const Formula out = f(text, values);
	CHECK_MESSAGE(!out.ok, text);
	return out.why;
}

bool holds(const std::string &why, std::string_view part) {
	return why.find(part) != std::string::npos;
}

// a deterministic stream of values in [lo, hi)
struct Stream {
	uint64_t s = 0x9E3779B97F4A7C15ull;
	double next(double lo, double hi) {
		s = s * 6364136223846793005ull + 1442695040888963407ull;
		return lo + (hi - lo) * static_cast<double>(s >> 11) / 9007199254740992.0;
	}
};

const Calculator &given_named(std::string_view name) {
	for (const Calculator &c : given()) {
		if (c.name == name) {
			return c;
		}
	}
	FAIL("no given calculator " << name);
	return given().front();
}

} // namespace

TEST_CASE("calculators: puzzle 53's chalk in vinegar, its names one token each and its units read past (Stage 1432)") {
	const Calculator c = chalk();
	CHECK(problems(c).empty());
	CHECK(c.inputs[1].source == Source::Reading);
	const std::vector<Shown> shown = evaluate(table(), c, { 0.0125, 25.0 });
	REQUIRE(shown.size() == 1);
	REQUIRE_MESSAGE(shown[0].ok, shown[0].why);
	CHECK(shown[0].value == doctest::Approx(0.3125));
	CHECK(check_CL1(table(), c, { 0.0125, 25.0 }, shown).empty());
	// the names without their units, the words apart by any spaces, * and x for ×
	for (const char *formula : { "chalk dissolved per 1 mL of vinegar × vinegar volume", "chalk dissolved per 1 mL of vinegar*vinegar volume",
			 "chalk  dissolved per 1 mL of vinegar x vinegar volume", "(chalk dissolved per 1 mL of vinegar) · vinegar volume" }) {
		Calculator d = c;
		d.results[0].formula = formula;
		const std::vector<Shown> s = evaluate(table(), d, { 0.0125, 25.0 });
		CHECK_MESSAGE(s[0].ok, formula, ": ", s[0].why);
		CHECK(s[0].value == doctest::Approx(0.3125));
	}
	// what dissolves in 1 mL stated as a mass: g × mL is no mass, and it is said
	Calculator grams = c;
	grams.inputs[0].unit = "g";
	grams.results[0].formula = "chalk dissolved per 1 mL of vinegar (g) × vinegar volume (mL)";
	CHECK(evaluate(table(), grams, { 0.0125, 25.0 })[0].why == "the formula gives a quantity in kg m^3, not a mass (g)");
	// an input not given: its results refused, naming it
	const std::vector<Shown> missing = evaluate(table(), c, { 0.0125, std::nullopt });
	CHECK_FALSE(missing[0].ok);
	CHECK(missing[0].why == "needs a value for vinegar volume");
	// the form written and read again is the same
	Calculator again;
	std::string why;
	REQUIRE(read(write(c), again, why));
	CHECK(write(again) == write(c));
	CHECK(holds(write(c), "\"source\":\"reading\""));
	// a result over the one above it
	Calculator two = c;
	two.results.push_back({ "chalk in mg", "mg", "chalk amount" });
	two.results.push_back({ "chalk moles", "mmol", "chalk amount ÷ M(CaCO3)" });
	const std::vector<Shown> s2 = evaluate(table(), two, { 0.0125, 25.0 });
	REQUIRE_MESSAGE(s2[2].ok, s2[2].why);
	CHECK(s2[1].value == doctest::Approx(312.5));
	CHECK(s2[2].value == doctest::Approx(0.3125 / 100.086 * 1000.0).epsilon(1e-4));
	CHECK(check_CL1(table(), two, { 0.0125, 25.0 }, s2).empty());
}

TEST_CASE("calculators: the form is strict, naming where; names are words, their units apart (Stage 1432)") {
	Calculator c;
	std::string why;
	CHECK_FALSE(read("{", c, why));
	CHECK(why == "not JSON");
	CHECK_FALSE(read(R"j({"name": "a", "inputs": [{"name": "m", "unit": "g", "colour": "red"}], "results": []})j", c, why));
	CHECK(why == "calculator.inputs[0].colour: not a key of a calculator's input");
	CHECK_FALSE(read(R"j({"name": "a", "inputs": [], "results": [{"name": "m", "unit": "g"}]})j", c, why));
	CHECK(why == "calculator.results[0].formula: missing");
	CHECK_FALSE(read(R"j({"name": "a", "inputs": [{"name": "m", "unit": "g", "source": "guessed"}], "results": []})j", c, why));
	CHECK(holds(why, "typed, reading or shown"));
	for (const char *bad : { "chalk amount (g)", "2 beakers", "a + b", " mass", "mass ", "two  spaces", "R", "log10", "M", "x", "mass×volume" }) {
		CHECK_MESSAGE(!valid_name(bad, why), bad);
	}
	for (const char *good : { "chalk dissolved per 1 mL of vinegar", "mass", "Mass 2", "T1", "temperature's rise", "élan" }) {
		CHECK_MESSAGE(valid_name(good, why), good, ": ", why);
	}
	REQUIRE(read(R"j({"name": "a", "inputs": [{"name": "m", "unit": "g"}, {"name": "m", "unit": "furlong"}], "results": [{"name": "m (g)", "unit": "g", "formula": "m"}]})j", c, why));
	const std::vector<std::string> p = problems(c);
	REQUIRE(p.size() == 3);
	CHECK(holds(p[0], "a name the calculator has already"));
	CHECK(holds(p[1], "'furlong' is no unit the lab knows"));
	CHECK(holds(p[2], "brackets"));
	CHECK_FALSE(evaluate(table(), c, { 1.0, 1.0 })[0].ok);
}

TEST_CASE("calculators: a formula's refusals name the place and the reason (Stage 1432)") {
	const std::vector<Named> v = { { "mass", 2.0, "g" }, { "volume", 4.0, "mL" }, { "molar mass", 100.0, "g/mol" } };
	CHECK(refused("", v) == "col 1: no formula");
	CHECK(refused("mass +", v) == "col 7: the formula ends where a value is wanted");
	CHECK(refused("mass ÷ (volume", v) == "col 8: a '(' not closed");
	CHECK(refused("mass ÷ volume)", v) == "col 14: a ')' with no '(' before it");
	CHECK(refused("mass volume", v) == "col 6: two values side by side: put × or ÷ between them");
	CHECK(refused("2 mass", v) == "col 3: two values side by side: put × or ÷ between them");
	CHECK(refused("mass ÷ chalk", v) == "col 8: 'chalk' is no name here: the inputs, the results above, R, F, N_A, log10, ln, exp, sqrt, M(formula)");
	CHECK(holds(refused("Mass ÷ volume", v), "(did you mean 'mass'?)"));
	CHECK(refused("mass ÷ volume (L)", v) == "col 15: volume is in mL, not L");
	CHECK(refused("sqrt mass", v) == "col 1: sqrt needs its argument in brackets: sqrt(...)");
	CHECK(holds(refused("M(Xq2)", v), "col 1: M(Xq2): "));
	CHECK(refused("mass ÷ (volume − volume)", v) == "col 6: divided by nought");
	CHECK(refused("log10(1 − 2)") == "col 1: log10 of a number that is not above nought");
	CHECK(refused("(0 − 8)^0.5") == "col 8: a negative number to a power that is not whole");
	CHECK(refused("mass # 2", v) == "col 6: '#' is not a part of a formula");
	// a result reads the results above it, not those below
	Calculator c;
	std::string why;
	REQUIRE(read(R"j({"name": "a", "inputs": [{"name": "m", "unit": "g"}], "results": [{"name": "double", "unit": "g", "formula": "2 × triple"}, {"name": "triple", "unit": "g", "formula": "3 × m"}]})j", c, why));
	const std::vector<Shown> s = evaluate(table(), c, { 1.0 });
	CHECK(s[0].why == "col 5: 'triple' is a result below this one: a formula reads only the inputs and the results above it");
	CHECK(s[1].ok);
	// numbers, powers, brackets, unary minus, precedence
	CHECK(f("2 + 3 × 4").si == 14.0);
	CHECK(f("(2 + 3) × 4").si == 20.0);
	CHECK(f("2 ^ 3 ^ 2").si == 512.0);
	CHECK(f("−2^2").si == -4.0);
	CHECK(f("-(1 - 3) / 4").si == 0.5);
	CHECK(f("6.02e23 ÷ 2").si == doctest::Approx(3.01e23));
	CHECK(f("1.5E-3 * 2").si == doctest::Approx(3e-3));
	CHECK(f("sqrt(16) + ln(exp(2)) + log10(1000)").si == doctest::Approx(9.0));
	CHECK(f(".5 x 4").si == 2.0);
}

TEST_CASE("calculators: units are checked and converted, the refusals saying why (Stage 1432)") {
	const std::vector<Named> v = { { "mass", 2.0, "g" }, { "volume", 4.0, "mL" }, { "litres", 0.5, "L" }, { "density", 1.25, "g/mL" },
		{ "c", 0.1, "M" }, { "T1", 20.0, "°C" }, { "T2", 25.0, "°C" }, { "rise", 3.0, "Δ°C" }, { "heat", 1.0, "kJ" } };
	CHECK(refused("mass + volume", v) == "col 6: mass (g) + volume (mL): a mass and a volume cannot be added");
	CHECK(refused("mass − c", v) == "col 6: mass (g) − c (M): a mass and a concentration cannot be subtracted");
	CHECK(holds(refused("log10(c)", v), "log10 of a concentration, c (M): it takes a plain number"));
	CHECK(holds(refused("sqrt(volume)", v), "its unit has no square root"));
	CHECK(holds(refused("mass ^ volume", v), "a power is a plain number, not a volume"));
	CHECK(holds(refused("volume ^ (mass ÷ mass)", v), "a quantity with a unit takes a number as its power"));
	// mL with L: converted (SI inside)
	const Formula sum = f("volume + litres", v);
	REQUIRE_MESSAGE(sum.ok, sum.why);
	CHECK(sum.si == doctest::Approx(504e-6));
	CHECK(words(sum.dim) == "a volume");
	// mL × g/mL gives a mass
	const Formula m = f("volume × density", v);
	REQUIRE(m.ok);
	CHECK(words(m.dim) == "a mass");
	CHECK(m.si == doctest::Approx(5e-3));
	CHECK(f("sqrt(volume × volume)", v).si == doctest::Approx(4e-6));
	CHECK(words(f("volume ^ (1 ÷ 3)", v).dim) == "a length");
	// conversions by name
	double out = 0.0;
	std::string why;
	CHECK((convert(250.0, "mL", "L", out, why) && out == doctest::Approx(0.25)));
	CHECK((convert(1.0, "g/mL", "kg/m3", out, why) && out == doctest::Approx(1000.0)));
	CHECK((convert(1.0, "M", "mmol/mL", out, why) && out == doctest::Approx(1.0)));
	CHECK((convert(1.0, "atm", "kPa", out, why) && out == doctest::Approx(101.325)));
	CHECK((convert(4.184, "J/(g °C)", "J/(g K)", out, why) && out == doctest::Approx(4.184)));
	CHECK((convert(1.0, "kJ/mol", "J mol^-1", out, why) && out == doctest::Approx(1000.0)));
	CHECK((convert(1.0, "cm³", "mL", out, why) && out == doctest::Approx(1.0)));
	CHECK((convert(1.0, "s-1", "1/min", out, why) && out == doctest::Approx(60.0)));
	CHECK((convert(0.5, "", "%", out, why) && out == doctest::Approx(50.0)));
	CHECK_FALSE(convert(1.0, "g", "mL", out, why));
	CHECK(why == "g to mL: a mass is not a volume");
	Unit u;
	CHECK_FALSE(parse_unit("g/", u, why));
	CHECK(holds(why, "nothing under the line"));
	CHECK_FALSE(parse_unit("J/(mol K", u, why));
	CHECK(parse_unit("J/mol K", u, why)); // all after the "/" is under the line
	CHECK(si(u.dim) == "kg m^2 s^-2 mol^-1 K^-1");
	// °C: a temperature alone is a point (273.15 K at 0 °C); inside a compound unit, a kelvin's size
	CHECK((convert(25.0, "°C", "K", out, why) && out == doctest::Approx(298.15)));
	CHECK((convert(300.0, "K", "°C", out, why) && out == doctest::Approx(26.85)));
	CHECK((convert(5.0, "Δ°C", "K", out, why) && out == doctest::Approx(5.0)));
	Calculator c;
	REQUIRE(read(R"j({"name": "heat", "inputs": [{"name": "T1", "unit": "°C"}, {"name": "T2", "unit": "°C"}, {"name": "rise", "unit": "Δ°C"}, {"name": "m", "unit": "g"}, {"name": "specific heat", "unit": "J/(g °C)"}],
		"results": [{"name": "warmed", "unit": "K", "formula": "T2 − T1"},
			{"name": "warmed by", "unit": "Δ°C", "formula": "T2 − T1"},
			{"name": "end", "unit": "°C", "formula": "T1 + rise"},
			{"name": "mean", "unit": "°C", "formula": "(T1 + T2) ÷ 2"},
			{"name": "heat", "unit": "J", "formula": "m × specific heat × warmed"},
			{"name": "RT", "unit": "J/mol", "formula": "R × T1"},
			{"name": "bad end", "unit": "°C", "formula": "T2 − T1"},
			{"name": "bad sum", "unit": "°C", "formula": "T1 + T2"},
			{"name": "bad rise", "unit": "Δ°C", "formula": "T1"},
			{"name": "bad product", "unit": "°C", "formula": "T1 × T2 ÷ T1"},
			{"name": "Charles", "unit": "°C", "formula": "T1 × m ÷ m"},
			{"name": "by a law", "unit": "K", "formula": "m × specific heat × warmed ÷ (m × specific heat)"},
			{"name": "by a law in °C", "unit": "°C", "formula": "heat ÷ (m × specific heat)"}]})j",
		c, why));
	const std::vector<Shown> s = evaluate(table(), c, { 20.0, 25.0, 3.0, 10.0, 4.184 });
	CHECK(s[0].value == doctest::Approx(5.0));
	CHECK(s[1].value == doctest::Approx(5.0));
	CHECK(s[2].value == doctest::Approx(23.0));
	CHECK(s[3].value == doctest::Approx(22.5));
	CHECK(s[4].value == doctest::Approx(209.2));
	CHECK(s[5].value == doctest::Approx(8.314462618 * 293.15).epsilon(1e-9)); // R T in kelvin
	CHECK(s[6].why == "the formula gives a difference of temperatures (or a kelvin temperature by a law): state it in Δ°C or K");
	CHECK(holds(s[7].why, "the formula adds temperatures"));
	CHECK(s[8].why == "the formula gives a temperature, not a difference: state it in °C or K");
	CHECK(s[9].why == "the formula multiplies temperatures: state it in K");
	CHECK(s[10].value == doctest::Approx(20.0)); // a temperature scaled by a ratio is one: its kelvin
	CHECK(s[11].value == doctest::Approx(5.0));
	CHECK(holds(s[12].why, "the formula gives a difference of temperatures (or a kelvin temperature by a law)"));
	CHECK(check_CL1(table(), c, { 20.0, 25.0, 3.0, 10.0, 4.184 }, s).empty());
	// the stated unit is the formula's dimension, converted to it
	REQUIRE(read(R"j({"name": "u", "inputs": [{"name": "volume", "unit": "mL"}, {"name": "density", "unit": "g/mL"}],
		"results": [{"name": "mass", "unit": "kg", "formula": "volume × density"}, {"name": "wrong", "unit": "mL", "formula": "volume × density"}]})j",
		c, why));
	const std::vector<Shown> u2 = evaluate(table(), c, { 250.0, 1.2 });
	CHECK(u2[0].value == doctest::Approx(0.3));
	CHECK(u2[1].why == "the formula gives a mass (kg), not a volume (mL)");
	CHECK(check_CL1(table(), c, { 250.0, 1.2 }, u2).empty());
}

TEST_CASE("calculators: names complete what is typed, the longest part that any name begins (Stage 1432)") {
	const Calculator c = chalk();
	Completion k = complete(c, 0, "chalk dissolved per 1 mL of vinegar × vin");
	CHECK(k.names == std::vector<std::string>{ "vinegar volume" });
	CHECK(k.from == std::string_view("chalk dissolved per 1 mL of vinegar × ").size());
	k = complete(c, 0, "ch");
	CHECK(k.names == std::vector<std::string>{ "chalk dissolved per 1 mL of vinegar" });
	CHECK(k.from == 0);
	k = complete(c, 0, "Chalk dissolved p"); // a name's words, any case
	CHECK(k.names == std::vector<std::string>{ "chalk dissolved per 1 mL of vinegar" });
	k = complete(c, 0, "2 × ");
	CHECK(k.names.size() == 2 + 3 + 5); // the inputs, the constants, the functions
	CHECK(k.from == std::string_view("2 × ").size());
	CHECK(complete(c, 0, "vinegar volume × zz").names.empty());
	// a result's completion holds the results above it, never its own or those below
	Calculator two = c;
	two.results.push_back({ "chalk moles", "mol", "chalk amount ÷ M(CaCO3)" });
	CHECK(complete(two, 1, "chalk a").names == std::vector<std::string>{ "chalk amount" });
	CHECK(complete(two, 0, "chalk a").names.empty());
	k = complete(two, 1, "m");
	CHECK(k.names == std::vector<std::string>{ "M" });
	k = complete(two, 1, "N");
	CHECK(k.names == std::vector<std::string>{ "N_A" });
}

TEST_CASE("calculators: the constants are CODATA 2018's, R and F from the SI's defining constants, and M(formula) the tables' molar mass (Stage 1432)") {
	// the SI's defining constants (exact since 2019): N_A, k and e; R = N_A k and F = N_A e
	const double n_a = 6.02214076e23, k_b = 1.380649e-23, e = 1.602176634e-19;
	REQUIRE(constants().size() == 3);
	for (const Constant &k : constants()) {
		INFO(k.symbol);
		if (k.symbol == "N_A") {
			CHECK(k.value == n_a);
			CHECK(k.unit == "1/mol");
		} else if (k.symbol == "R") {
			CHECK(k.value == doctest::Approx(n_a * k_b).epsilon(1e-15));
			CHECK(k.unit == "J/(mol K)");
		} else {
			CHECK(k.symbol == "F");
			CHECK(k.value == doctest::Approx(n_a * e).epsilon(1e-15));
			CHECK(k.unit == "C/mol");
		}
	}
	const Formula rt = f("R × T", { { "T", 25.0, "°C" } });
	CHECK(words(rt.dim) == "an energy per mole");
	CHECK(rt.si == doctest::Approx(8.31446261815324 * 298.15).epsilon(1e-12));
	CHECK(f("F ÷ N_A").si == doctest::Approx(e).epsilon(1e-15));
	CHECK(words(f("F ÷ N_A").dim) == "a charge");
	CHECK(words(f("R").dim) == "a molar heat capacity");
	// M(formula): the tables' molar mass, in g/mol, as Stage 58's calculator gives it
	const Formula chalk_m = f("M(CaCO3)");
	REQUIRE_MESSAGE(chalk_m.ok, chalk_m.why);
	CHECK(words(chalk_m.dim) == "a molar mass");
	CHECK(chalk_m.si * 1e3 == doctest::Approx(lab::calc::molar_mass(table(), "CaCO3").g_per_mol).epsilon(1e-15));
	CHECK(chalk_m.si * 1e3 == doctest::Approx(100.086).epsilon(1e-4));
	CHECK(f("M( Cu2CO3(OH)2 ) ÷ M(CuO)").si == doctest::Approx(221.11 / 79.545).epsilon(1e-4));
	CHECK(f("M(CuSO4.5H2O) × 2").si == doctest::Approx(2 * 0.24968).epsilon(1e-4));
	CHECK(holds(refused("M(AuCl3)"), "the tables know no Au"));
}

TEST_CASE("calculators: the given calculators are Stage 58's sums, equal to them over many values (Stage 1432)") {
	REQUIRE(given().size() == 5);
	for (const Calculator &c : given()) {
		INFO(c.name);
		CHECK(problems(c).empty());
	}
	Stream r;
	for (int i = 0; i < 400; ++i) {
		const double g = r.next(0.001, 500.0), mm = r.next(1.0, 500.0), mol = r.next(1e-6, 5.0);
		const double c1 = r.next(0.01, 18.0), c2 = r.next(1e-4, 1.0) * c1, ml = r.next(1.0, 2000.0), theo = r.next(0.01, 100.0);
		const auto one = [&](std::string_view name, const std::vector<std::optional<double>> &in, double want) {
			const Calculator &c = given_named(name);
			const std::vector<Shown> s = evaluate(table(), c, in);
			REQUIRE_MESSAGE(s[0].ok, name, ": ", s[0].why);
			CHECK_MESSAGE(s[0].value == doctest::Approx(want).epsilon(1e-12), name);
			CHECK(check_CL1(table(), c, in, s).empty());
		};
		one("Amount from a mass", { g, mm }, lab::calc::moles(g, mm));
		one("Mass from an amount", { mol, mm }, lab::calc::grams(mol, mm));
		one("Making a solution", { c1, ml, mm }, lab::calc::solution_grams(c1, ml, mm));
		one("Dilution", { c1, c2, ml }, lab::calc::dilution_ml(c1, c2, ml));
		const double got = theo * r.next(0.0, 1.2);
		one("Percent yield", { got, theo }, lab::calc::percent_yield(got, theo));
	}
	// a molar mass by M(formula) into Stage 58's moles, over the tables' species' formulas
	const Calculator &amount = given_named("Amount from a mass");
	const double m = lab::calc::molar_mass(table(), "CuSO4.5H2O").g_per_mol;
	CHECK(evaluate(table(), amount, { 2.497, m })[0].value == doctest::Approx(lab::calc::moles(2.497, m)).epsilon(1e-14));
}

TEST_CASE("calculators: CL1 holds a calculator's results to its formulas and fires on one corrupted (Stage 1432)") {
	const Calculator c = chalk();
	const std::vector<std::optional<double>> in = { 0.0125, 25.0 };
	const std::vector<Shown> shown = evaluate(table(), c, in);
	REQUIRE(check_CL1(table(), c, in, shown).empty());
	// a result's value changed
	std::vector<Shown> moved = shown;
	moved[0].value *= 1.0 + 1e-9;
	CHECK(check_CL1(table(), c, in, moved).rfind("CL1: Chalk in vinegar: chalk amount (g) shows", 0) == 0);
	// a unit of the wrong dimension
	Calculator unit = c;
	unit.results[0].unit = "mL";
	CHECK(holds(check_CL1(table(), unit, in, shown), "but its formula gives none: the formula gives a mass (kg), not a volume (mL)"));
	// a unit of the right dimension, not converted
	unit.results[0].unit = "mg";
	CHECK(holds(check_CL1(table(), unit, in, shown), "its formula gives 312.5"));
	// a formula naming a name that does not exist
	Calculator name = c;
	name.results[0].formula = "chalk × vinegar volume";
	CHECK(holds(check_CL1(table(), name, in, shown), "'chalk' is no name here"));
	// a result refused that its formula gives
	std::vector<Shown> dropped = shown;
	dropped[0] = Shown{ false, 0.0, "needs a value for vinegar volume" };
	CHECK(holds(check_CL1(table(), c, in, dropped), "is refused (needs a value for vinegar volume) but its formula gives 0.3125"));
	// a result missing
	CHECK(check_CL1(table(), c, in, {}) == "CL1: 0 results shown of 1");
	// a later result is held over the one shown above it: an earlier result moved shows in the later one's check
	Calculator two = c;
	two.results.push_back({ "chalk in mg", "mg", "chalk amount" });
	std::vector<Shown> s2 = evaluate(table(), two, in);
	REQUIRE(check_CL1(table(), two, in, s2).empty());
	s2[1].value += 1.0;
	CHECK(holds(check_CL1(table(), two, in, s2), "chalk in mg (mg) shows 313.5, its formula gives 312.5"));
}
