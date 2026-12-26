// The calculators' inputs' sources (GAME_SPEC §13.34 "Sources", Stage 1485; docs/roadmap/CALCULATORS.md row B;
// docs/TDD_1485_CALCULATOR_SOURCES.md): a number typed, a reading the player took (as recorded, kept until picked
// again), a number shown in fixed words (a given label's, a met substance's sourced page fact, the puzzle's text); a
// secret vessel's kept quantities never; a result's ± by first-order propagation, in sensible figures; CA2.
#include "lab/calculators.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include "repo_root.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>

using namespace lab::calcs;

namespace {

const chem::SpeciesTable &table() {
	return chem::builtin_species();
}

Calculator calc_of(std::string_view json) {
	Calculator c;
	std::string why;
	const bool ok = read(json, c, why);
	REQUIRE_MESSAGE(ok, why);
	return c;
}

// puzzle 53's first given calculator (Stage 1432's test: what dissolves per 1 mL in g/mL)
Calculator chalk() {
	return calc_of(R"j({"name": "Chalk in vinegar",
		"inputs": [{"name": "chalk dissolved per 1 mL of vinegar", "unit": "g/mL"}, {"name": "vinegar volume", "unit": "mL", "source": "reading"}],
		"results": [{"name": "chalk amount", "unit": "g", "formula": "chalk dissolved per 1 mL of vinegar × vinegar volume"}]})j");
}

// a notebook entry by an instrument, with what it states
Seen::Entry entry(std::string label, int64_t ticks, std::string item, std::string what, double value, std::string unit, double error, double resolution) {
	Seen::Entry e;
	e.label = std::move(label);
	e.ticks = ticks;
	e.item = std::move(item);
	e.what = std::move(what);
	e.value = value;
	e.unit = std::move(unit);
	e.instrument = true;
	e.stated = true;
	e.error = error;
	e.resolution = resolution;
	return e;
}

lab::page::SubstancePage chalk_page() {
	lab::page::SubstancePage p;
	p.species = "calcium_carbonate";
	p.first = "chalk";
	p.formula = "CaCO3";
	lab::page::Fact m;
	m.id = "molar_mass";
	m.label = "molar mass";
	m.value = "100.086 g/mol";
	p.facts.push_back(m);
	lab::page::Fact d;
	d.id = "density";
	d.label = "density";
	d.value = "2.71 g/cm3";
	p.facts.push_back(d);
	return p;
}

// a bench as the screen has shown it: a balance's reading of a cup, a glass's marks, a thermometer; a given label, a
// mystery label, chalk's page, the puzzle's summary
Seen seen_bench() {
	Seen s;
	s.notebook.push_back(entry("cup A weight", 1000, "balance", "reads_g", 14.23, "g", 0.02, 0.01));
	s.notebook.back().of = "cup_a";
	s.notebook.push_back(entry("vinegar volume", 2000, "cylinder", "liquid_ml", 24.8, "mL", 0.2, 0.1));
	s.notebook.push_back(entry("cup A temperature", 3000, "cup_a", "celsius", 21.3, "°C", 0.2, 0.1));
	s.vessels.push_back({ "jug_acid", { { "given", "0.10 M HCl" } } });
	s.vessels.push_back({ "cup_b", { { "mystery", "salt water 1.0 M" } } });
	s.pages.push_back(chalk_page());
	s.texts.push_back({ "summary", "Three cups of 75 mmol acid, and 2.5 g of chalk in each." });
	return s;
}

const Pick *find_pick(const std::vector<Pick> &picks, Pick::Kind kind, std::string_view label) {
	const auto it = std::find_if(picks.begin(), picks.end(), [&](const Pick &p) { return p.kind == kind && p.label == label; });
	return it == picks.end() ? nullptr : &*it;
}

Pick reading_pick(std::string input, const Seen::Entry &e) {
	Pick p;
	p.input = std::move(input);
	p.kind = Pick::Kind::Reading;
	p.label = e.label;
	p.ticks = e.ticks;
	p.value = e.value;
	p.unit = e.unit;
	p.error = e.error + e.resolution / 2.0;
	return p;
}

Pick typed_pick(std::string input, std::string text, std::string unit) {
	Pick p;
	std::string why;
	const bool ok = typed(input, text, unit, p, why);
	CHECK_MESSAGE(ok, why);
	return p;
}

} // namespace

TEST_CASE("calculator sources: a number as written, the place of its last digit and the unit after it (Stage 1485)") {
	const Written a = written("14.20");
	REQUIRE_MESSAGE(a.ok, a.why);
	CHECK(a.value == doctest::Approx(14.2));
	CHECK(a.last == doctest::Approx(0.01)); // its last digit kept: 14.20 is to the hundredth
	CHECK(a.unit.empty());
	const Written label = written("0.10 M HCl"); // the longest run of words after it that is a unit: "M"
	REQUIRE(label.ok);
	CHECK(label.value == doctest::Approx(0.10));
	CHECK(label.last == doctest::Approx(0.01));
	CHECK(label.unit == "M");
	const Written text = written("Three cups of 75 mmol acid, and 2.5 g of chalk in each.", 1); // the second number
	REQUIRE(text.ok);
	CHECK(text.value == doctest::Approx(2.5));
	CHECK(text.last == doctest::Approx(0.1));
	CHECK(text.unit == "g");
	CHECK(written("Three cups of 75 mmol acid").unit == "mmol");
	CHECK(written("Three cups of 75 mmol acid").last == doctest::Approx(1.0));
	const Written cp = written("4.18 J/(g °C) at 25 °C"); // a unit of several words, its brackets whole
	REQUIRE(cp.ok);
	CHECK(cp.unit == "J/(g °C)");
	const Written power = written("1.1 × 10^\u221210"); // a page's power, its minus U+2212 (page::figures)
	REQUIRE(power.ok);
	CHECK(power.value == doctest::Approx(1.1e-10));
	CHECK(power.last == doctest::Approx(1e-11));
	CHECK(written("100.086 g/mol").last == doctest::Approx(0.001));
	CHECK(written("for x = 0.5").unit.empty()); // no unit after it: a plain number
	CHECK(!written("chalk").ok);
	CHECK(!written("0.10 M HCl", 1).ok); // there is no second number
	CHECK(!written("0.10 M HCl", 1).why.empty());
}

TEST_CASE("calculator sources: a typed number's error is half its last digit, its unit any that converts (Stage 1485)") {
	Pick p;
	std::string why;
	REQUIRE_MESSAGE(typed("vinegar volume", "25.0", "mL", p, why), why);
	CHECK(p.kind == Pick::Kind::Typed);
	CHECK(p.typed == "25.0");
	CHECK(p.value == doctest::Approx(25.0));
	CHECK(p.error == doctest::Approx(0.05));
	REQUIRE(typed("vinegar volume", "25", "mL", p, why));
	CHECK(p.error == doctest::Approx(0.5)); // "25" says no more than to the unit
	CHECK(!typed("vinegar volume", "twenty", "mL", p, why));
	CHECK(why.find("number") != std::string::npos);
	// a typed value in L into an input in mL: converted, its error with it
	const Calculator c = chalk();
	Filled f{ c.name, { typed_pick("chalk dissolved per 1 mL of vinegar", "0.0124", "g/mL"), typed_pick("vinegar volume", "0.0250", "L") } };
	const std::vector<Taken> t = taken(c, f);
	REQUIRE(t.size() == 2);
	REQUIRE_MESSAGE(t[1].ok, t[1].why);
	CHECK(t[1].value == doctest::Approx(25.0));
	CHECK(t[1].error == doctest::Approx(0.05));
	// a typed mass into a volume: refused, saying why
	Filled wrong{ c.name, { f.picks[0], typed_pick("vinegar volume", "25.0", "g") } };
	const std::vector<Taken> w = taken(c, wrong);
	REQUIRE(w.size() == 2);
	CHECK(!w[1].ok);
	CHECK(w[1].why.find("a volume") != std::string::npos);
	// an input not picked: needs a value
	Filled half{ c.name, { f.picks[0] } };
	const std::vector<Taken> h = taken(c, half);
	REQUIRE(h.size() == 2);
	CHECK(!h[1].ok);
	CHECK(h[1].why == "needs a value for vinegar volume");
}

TEST_CASE("calculator sources: a reading is the notebook's entry as recorded, its error its instrument's, kept until picked again (Stage 1485)") {
	const Calculator c = chalk();
	Seen s = seen_bench();
	const std::vector<Pick> offered = offers(c, 1, s); // vinegar volume (mL): the volumes only
	const Pick *v = find_pick(offered, Pick::Kind::Reading, "vinegar volume");
	REQUIRE(v != nullptr);
	CHECK(v->ticks == 2000);
	CHECK(v->value == doctest::Approx(24.8)); // as recorded: its offset and resolution, never the truth
	CHECK(v->unit == "mL");
	CHECK(v->error == doctest::Approx(0.25)); // its stated error and half its resolution: the band I1 holds it to
	CHECK(find_pick(offered, Pick::Kind::Reading, "cup A weight") == nullptr); // a mass is no volume
	CHECK(find_pick(offered, Pick::Kind::Reading, "cup A temperature") == nullptr);
	// the newest first
	s.notebook.push_back(entry("vinegar volume", 9000, "cylinder", "liquid_ml", 12.1, "mL", 0.2, 0.1));
	const std::vector<Pick> again = offers(c, 1, s);
	REQUIRE(!again.empty());
	CHECK(again.front().ticks == 9000);
	// a pick keeps what it took: the newer entry moves nothing until it is picked
	Filled f{ c.name, { typed_pick("chalk dissolved per 1 mL of vinegar", "0.0124", "g/mL"), *v } };
	const std::vector<Taken> t = taken(c, f);
	REQUIRE(t.size() == 2);
	REQUIRE_MESSAGE(t[1].ok, t[1].why);
	CHECK(t[1].value == doctest::Approx(24.8));
	CHECK(t[1].error == doctest::Approx(0.25));
	CHECK(t[1].from.find("vinegar volume") != std::string::npos);
	CHECK(check_CA2(c, f, s).empty());
}

TEST_CASE("calculator sources: shown words offer their numbers: a given label's, a met page's sourced fact, the puzzle's text (Stage 1485)") {
	const Calculator conc = calc_of(R"j({"name": "Acid", "inputs": [{"name": "acid concentration", "unit": "mol/L", "source": "shown"}, {"name": "acid volume", "unit": "mL"}],
		"results": [{"name": "acid amount", "unit": "mmol", "formula": "acid concentration × acid volume"}]})j");
	const Seen s = seen_bench();
	const std::vector<Pick> o = offers(conc, 0, s);
	const Pick *given = find_pick(o, Pick::Kind::Label, "jug_acid");
	REQUIRE(given != nullptr);
	CHECK(given->type == "given");
	CHECK(given->nth == 0);
	CHECK(given->value == doctest::Approx(0.10));
	CHECK(given->unit == "M");
	CHECK(given->error == doctest::Approx(0.005)); // the label's last digit, as a typed one's
	CHECK(find_pick(o, Pick::Kind::Label, "cup_b") == nullptr); // a mystery label is a guess, not a fact
	// a page's fact of a met substance: the molar mass as the page shows it
	const Calculator moles = calc_of(R"j({"name": "Moles", "inputs": [{"name": "mass", "unit": "g"}, {"name": "molar mass", "unit": "g/mol", "source": "shown"}],
		"results": [{"name": "amount", "unit": "mol", "formula": "mass ÷ molar mass"}]})j");
	const std::vector<Pick> m = offers(moles, 1, s);
	const Pick *fact = find_pick(m, Pick::Kind::Page, "calcium_carbonate");
	REQUIRE(fact != nullptr);
	CHECK(fact->type == "molar_mass");
	CHECK(fact->value == doctest::Approx(100.086));
	CHECK(fact->error == doctest::Approx(0.0005));
	// the puzzle's text: "2.5 g" offered to a mass, "75 mmol" not
	const std::vector<Pick> g = offers(moles, 0, s);
	const Pick *said = find_pick(g, Pick::Kind::Text, "summary");
	REQUIRE(said != nullptr);
	CHECK(said->nth == 1);
	CHECK(said->value == doctest::Approx(2.5));
	CHECK(said->unit == "g");
	// and the balance's reading of cup A, also a mass
	CHECK(find_pick(g, Pick::Kind::Reading, "cup A weight") != nullptr);
	Filled f{ moles.name, { *said, *fact } };
	CHECK(check_CA2(moles, f, s).empty());
	// nothing is offered that CA2 refuses
	for (const auto &[calc, offered] : { std::pair{ conc, o }, std::pair{ moles, m }, std::pair{ moles, g } }) {
		for (const Pick &p : offered) {
			CHECK_MESSAGE(check_CA2(calc, Filled{ calc.name, { p } }, s).empty(), std::string(p.input + " from " + p.label));
		}
	}
	const std::vector<Uncertain> u = evaluate_uncertain(table(), moles, f);
	REQUIRE(u.size() == 1);
	REQUIRE(u[0].shown.ok);
	CHECK(u[0].shown.value == doctest::Approx(2.5 / 100.086));
}

TEST_CASE("calculator sources: a secret vessel offers what its details tell, never what it keeps (Stage 1485)") {
	Seen::Entry e;
	e.item = "cup_a";
	e.what = "celsius";
	CHECK(secret_word(e) == "");
	e.what = "reads_g";
	CHECK(secret_word(e) == "mass");
	e.what = "liquid_ml";
	CHECK(secret_word(e) == "volume");
	e.what = "ph";
	CHECK(secret_word(e) == "ph");
	e.what = "kpa";
	CHECK(secret_word(e) == "pressure");
	e.what = "us_cm";
	CHECK(secret_word(e) == "conductivity");
	e.what = "absorbance";
	CHECK(secret_word(e) == "contents"); // its spectrum
	e.what = "sodium_chloride"; // a species' own
	CHECK(secret_word(e) == "contents");

	const Calculator weigh = calc_of(R"j({"name": "Weigh", "inputs": [{"name": "weight", "unit": "g", "source": "reading"}], "results": [{"name": "twice", "unit": "g", "formula": "2 × weight"}]})j");
	Seen s = seen_bench();
	s.limits.secret = true; // `true`: contents, volume, ph, pressure, conductivity kept; its weight told (Stage 1424)
	Seen::Entry salt = entry("cup A salt", 4000, "cup_a", "sodium_chloride", 1.25, "g", 0.0, 0.0);
	salt.instrument = false;
	salt.stated = false;
	s.notebook.push_back(salt); // (a notebook that should never have taken it: CA2's self-test, below)
	const std::vector<Pick> o = offers(weigh, 0, s);
	CHECK(find_pick(o, Pick::Kind::Reading, "cup A weight") != nullptr); // "N g in it", by instrument too
	CHECK(find_pick(o, Pick::Kind::Reading, "cup A salt") == nullptr); // what it holds
	const Calculator level = calc_of(R"j({"name": "Level", "inputs": [{"name": "level", "unit": "mL"}], "results": [{"name": "same", "unit": "mL", "formula": "level"}]})j");
	CHECK(find_pick(offers(level, 0, s), Pick::Kind::Reading, "vinegar volume") == nullptr); // `true` covers every vessel: its room kept
	s.limits.secret_rules.push_back({ { "cup_a" }, {} }); // a rule covering cup A alone: the cylinder tells its level
	CHECK(find_pick(offers(level, 0, s), Pick::Kind::Reading, "vinegar volume") != nullptr);
	CHECK(find_pick(o, Pick::Kind::Reading, "cup A temperature") == nullptr); // (a temperature is no mass)
	s.solved = true; // a solved bench tells all
	CHECK(find_pick(offers(level, 0, s), Pick::Kind::Reading, "vinegar volume") != nullptr);
	CHECK(find_pick(offers(weigh, 0, s), Pick::Kind::Reading, "cup A salt") != nullptr);
}

TEST_CASE("calculator sources: a result carries the ± of its inputs' errors, first order, the same source moved together (Stage 1485)") {
	const Calculator c = chalk();
	const Seen s = seen_bench();
	Filled f{ c.name, { typed_pick("chalk dissolved per 1 mL of vinegar", "0.0124", "g/mL"), typed_pick("vinegar volume", "25.0", "mL") } };
	std::vector<Uncertain> u = evaluate_uncertain(table(), c, f);
	REQUIRE(u.size() == 1);
	REQUIRE_MESSAGE(u[0].shown.ok, u[0].shown.why);
	CHECK(u[0].shown.value == doctest::Approx(0.31));
	// δ = sqrt((25.0 × 0.00005)² + (0.0124 × 0.05)²)
	CHECK(u[0].error == doctest::Approx(std::sqrt(std::pow(25.0 * 0.00005, 2) + std::pow(0.0124 * 0.05, 2))).epsilon(1e-6));
	CHECK(u[0].text == "0.3100 ± 0.0014 g");
	// the same reading in two inputs moves as one: an area's ± twice a side's share, not √2 times
	const Calculator area = calc_of(R"j({"name": "Area", "inputs": [{"name": "width", "unit": "cm"}, {"name": "height", "unit": "cm"}], "results": [{"name": "area", "unit": "cm2", "formula": "width × height"}]})j");
	Seen sides;
	sides.notebook.push_back(entry("side", 10, "ruler", "scan_mm", 2.0, "cm", 0.05, 0.1));
	sides.notebook.push_back(entry("other side", 20, "ruler", "scan_mm", 2.0, "cm", 0.05, 0.1));
	Filled one{ area.name, { reading_pick("width", sides.notebook[0]), reading_pick("height", sides.notebook[0]) } };
	Filled two{ area.name, { reading_pick("width", sides.notebook[0]), reading_pick("height", sides.notebook[1]) } };
	u = evaluate_uncertain(table(), area, one);
	REQUIRE(u.size() == 1);
	CHECK(u[0].error == doctest::Approx(2.0 * 2.0 * 0.1));
	u = evaluate_uncertain(table(), area, two);
	REQUIRE(u.size() == 1);
	CHECK(u[0].error == doctest::Approx(std::sqrt(2.0) * 2.0 * 0.1));
	// a rise between two thermometer readings: a difference, its ± theirs in quadrature, no 273.15 in it
	const Calculator rise = calc_of(R"j({"name": "Rise", "inputs": [{"name": "before", "unit": "°C"}, {"name": "after", "unit": "°C"}], "results": [{"name": "rise", "unit": "Δ°C", "formula": "after − before"}]})j");
	Seen temps;
	temps.notebook.push_back(entry("before", 10, "cup", "celsius", 21.3, "°C", 0.2, 0.1));
	temps.notebook.push_back(entry("after", 20, "cup", "celsius", 27.9, "°C", 0.2, 0.1));
	Filled r{ rise.name, { reading_pick("before", temps.notebook[0]), reading_pick("after", temps.notebook[1]) } };
	u = evaluate_uncertain(table(), rise, r);
	REQUIRE(u.size() == 1);
	CHECK(u[0].shown.value == doctest::Approx(6.6));
	CHECK(u[0].error == doctest::Approx(std::sqrt(2.0) * 0.25));
	CHECK(u[0].text == "6.6 ± 0.4 Δ°C");
	// a result over a result above it carries its ± through
	const Calculator chain = calc_of(R"j({"name": "Chain", "inputs": [{"name": "sample", "unit": "g"}], "results": [{"name": "twice", "unit": "g", "formula": "2 × sample"}, {"name": "total", "unit": "g", "formula": "twice + sample"}]})j");
	Filled cx{ chain.name, { typed_pick("sample", "1.00", "g") } };
	u = evaluate_uncertain(table(), chain, cx);
	REQUIRE(u.size() == 2);
	CHECK_MESSAGE(u[0].shown.ok, u[0].shown.why);
	CHECK(u[0].error == doctest::Approx(0.01));
	CHECK(u[1].error == doctest::Approx(0.015)); // 3 × 0.005: twice moves with sample
	// a refused result has no ±, and says why as `evaluate` does
	Filled none{ c.name, { typed_pick("chalk dissolved per 1 mL of vinegar", "0.0124", "g/mL") } };
	u = evaluate_uncertain(table(), c, none);
	REQUIRE(u.size() == 1);
	CHECK(!u[0].shown.ok);
	CHECK(u[0].shown.why.find("vinegar volume") != std::string::npos);
	CHECK(u[0].text.empty());
	(void)s;
}

TEST_CASE("calculator sources: a value and its ± in sensible figures (Stage 1485)") {
	CHECK(with_error(2.4712, 0.0263, "g") == "2.47 ± 0.03 g");
	CHECK(with_error(2.4712, 0.0148, "g") == "2.471 ± 0.015 g"); // a ± whose first figure is 1 keeps two
	CHECK(with_error(1234.4, 12.0, "g") == "1234 ± 12 g");
	CHECK(with_error(1234.4, 23.0, "g") == "1230 ± 20 g");
	CHECK(with_error(0.000123456, 0.0000052, "mol/L") == "(1.23 ± 0.05) × 10^\u22124 mol/L"); // far from 1: a power
	CHECK(with_error(52345.0, 300.0, "Pa") == "(5.23 ± 0.03) × 10^4 Pa");
	CHECK(with_error(2.4712, 0.0, "g") == "2.47 g"); // exact inputs: three figures, no ±
	CHECK(with_error(-6.62, 0.36, "Δ°C") == "−6.6 ± 0.4 Δ°C"); // a minus as the page writes it
	CHECK(with_error(0.31, 0.0034, "") == "0.310 ± 0.003"); // a plain number
}

TEST_CASE("calculator sources: a calculator's picks are kept in one JSON form, strictly (Stage 1485)") {
	const Seen s = seen_bench();
	Filled f;
	f.calculator = "Chalk in vinegar";
	f.picks.push_back(typed_pick("chalk dissolved per 1 mL of vinegar", "0.0124", "g/mL"));
	f.picks.push_back(reading_pick("vinegar volume", s.notebook[1]));
	Pick label;
	label.input = "acid concentration";
	label.kind = Pick::Kind::Label;
	label.label = "jug_acid";
	label.type = "given";
	label.value = 0.10;
	label.unit = "M";
	label.error = 0.005;
	f.picks.push_back(label);
	const std::string text = write_filled(f);
	CHECK(text.find("\"reading\"") != std::string::npos);
	Filled back;
	std::string why;
	REQUIRE_MESSAGE(read_filled(text, back, why), why);
	CHECK(back == f);
	CHECK(!read_filled(R"j({"calculator": "x", "picks": [{"input": "a", "typed": "1", "unit": "g", "colour": "red"}]})j", back, why));
	CHECK(why.find("colour") != std::string::npos);
	CHECK(why.find("picks[0]") != std::string::npos);
	CHECK(!read_filled(R"j({"calculator": "x", "picks": [{"input": "a", "typed": "1", "unit": "g", "reading": {"label": "b", "ticks": 1}}]})j", back, why)); // two kinds
	CHECK(!read_filled(R"j({"calculator": "x", "picks": [{"input": "a", "reading": {"label": "b", "ticks": 1}, "unit": "g", "error": 0}]})j", back, why)); // its value missing
	CHECK(why.find("value") != std::string::npos);
}

TEST_CASE("calculator sources: CA2 holds every input to what the screen has shown, and fires on one corrupted (Stage 1485)") {
	const Calculator c = chalk();
	Seen s = seen_bench();
	const Pick volume = reading_pick("vinegar volume", s.notebook[1]);
	const Pick per = typed_pick("chalk dissolved per 1 mL of vinegar", "0.0124", "g/mL");
	const Filled honest{ c.name, { per, volume } };
	REQUIRE(check_CA2(c, honest, s).empty());
	const auto fires = [&](const Calculator &calc, const Filled &f, const Seen &seen, std::string_view why) {
		const std::string got = check_CA2(calc, f, seen);
		CHECK_MESSAGE(got.rfind("CA2", 0) == 0, why);
		return got;
	};
	// the truth behind the reading, not the reading
	Filled truth = honest;
	truth.picks[1].value = 24.8317;
	fires(c, truth, s, "a reading's truth");
	// a reading's error narrower than its instrument states
	Filled narrow = honest;
	narrow.picks[1].error = 0.05;
	fires(c, narrow, s, "an error narrower than stated");
	// a reading no notebook recorded: an entry not there, the notebook not full
	Filled ghost = honest;
	ghost.picks[1].ticks = 1500;
	fires(c, ghost, s, "an entry the notebook never had");
	// ...but one a full notebook has let go, older than its oldest, is kept as it was taken
	Seen full = s;
	full.notebook_most = full.notebook.size();
	Filled old = honest;
	old.picks[1].label = "first volume";
	old.picks[1].ticks = 500;
	CHECK(check_CA2(c, old, full).empty());
	// a typed value that is not its own text's
	Filled typed_wrong = honest;
	typed_wrong.picks[0].value = 0.0125;
	fires(c, typed_wrong, s, "a typed value not its text's");
	// a secret vessel's contents: an entry of a quantity its vessel keeps, however the notebook came to hold it
	const Calculator weigh = calc_of(R"j({"name": "Weigh", "inputs": [{"name": "weight", "unit": "g"}], "results": [{"name": "twice", "unit": "g", "formula": "2 × weight"}]})j");
	Seen secret = s;
	secret.limits.secret = true;
	Seen::Entry salt = entry("cup A salt", 4000, "cup_a", "sodium_chloride", 1.25, "g", 0.0, 0.0);
	salt.instrument = false;
	salt.stated = false;
	secret.notebook.push_back(salt);
	Pick held = reading_pick("weight", salt);
	held.error = 0.0;
	const std::string kept = fires(weigh, Filled{ weigh.name, { held } }, secret, "a secret vessel's contents");
	CHECK(kept.find("cup_a") != std::string::npos);
	CHECK(check_CA2(weigh, Filled{ weigh.name, { reading_pick("weight", secret.notebook[0]) } }, secret).empty()); // its weight is told
	secret.solved = true;
	CHECK(check_CA2(weigh, Filled{ weigh.name, { held } }, secret).empty()); // solved: it tells all
	// a label not shown: one the vessel does not wear, a mystery's guess, a number not in its words, a value not its number's
	const Calculator conc = calc_of(R"j({"name": "Acid", "inputs": [{"name": "acid concentration", "unit": "mol/L"}], "results": [{"name": "same", "unit": "mol/L", "formula": "acid concentration"}]})j");
	Pick label;
	label.input = "acid concentration";
	label.kind = Pick::Kind::Label;
	label.label = "jug_acid";
	label.type = "given";
	label.value = 0.10;
	label.unit = "M";
	label.error = 0.005;
	REQUIRE(check_CA2(conc, Filled{ conc.name, { label } }, s).empty());
	Pick unworn = label;
	unworn.label = "cup_c";
	fires(conc, Filled{ conc.name, { unworn } }, s, "a label the vessel does not wear");
	Pick guess = label;
	guess.label = "cup_b";
	guess.type = "mystery";
	guess.value = 1.0;
	guess.error = 0.05;
	fires(conc, Filled{ conc.name, { guess } }, s, "a mystery label's guess");
	Pick beyond = label;
	beyond.nth = 1;
	fires(conc, Filled{ conc.name, { beyond } }, s, "a number its words do not hold");
	Pick moved = label;
	moved.value = 0.1012;
	fires(conc, Filled{ conc.name, { moved } }, s, "a value not the label's number");
	// a page's fact of a substance not met, or one its page left off
	const Calculator moles = calc_of(R"j({"name": "Moles", "inputs": [{"name": "molar mass", "unit": "g/mol"}], "results": [{"name": "same", "unit": "g/mol", "formula": "molar mass"}]})j");
	Pick fact;
	fact.input = "molar mass";
	fact.kind = Pick::Kind::Page;
	fact.label = "calcium_carbonate";
	fact.type = "molar_mass";
	fact.value = 100.086;
	fact.unit = "g/mol";
	fact.error = 0.0005;
	REQUIRE(check_CA2(moles, Filled{ moles.name, { fact } }, s).empty());
	Pick unmet = fact;
	unmet.label = "sodium_chloride";
	unmet.value = 58.44;
	unmet.error = 0.005;
	fires(moles, Filled{ moles.name, { unmet } }, s, "a substance not met");
	Pick off = fact;
	off.type = "ksp";
	fires(moles, Filled{ moles.name, { off } }, s, "a fact its page left off");
	// a text not shown
	const Calculator mass = calc_of(R"j({"name": "Mass", "inputs": [{"name": "m", "unit": "g"}], "results": [{"name": "same", "unit": "g", "formula": "m"}]})j");
	Pick said;
	said.input = "m";
	said.kind = Pick::Kind::Text;
	said.label = "summary";
	said.nth = 1;
	said.value = 2.5;
	said.unit = "g";
	said.error = 0.05;
	REQUIRE(check_CA2(mass, Filled{ mass.name, { said } }, s).empty());
	Pick hint = said;
	hint.label = "hint 2";
	fires(mass, Filled{ mass.name, { hint } }, s, "a hint not yet shown");
	// a pick for an input the calculator has not
	Filled stray = honest;
	stray.picks[0].input = "chalk";
	fires(c, stray, s, "an input it has not");
}

// Puzzle 53's own bench is not in data yet (stage E writes it); a bench of the same kind stands in for it: the data's
// "heavier for size" hides its trays' room (volume) and its cylinder's weight (mass) from their details
TEST_CASE("calculator sources: no pick offers what the bench's limits hide, and a details line's weight is no more than its line (Stage 1485)") {
	std::ifstream in(std::string(chem_repo_root()) + "/data/puzzles/heavier_for_size.json");
	REQUIRE(static_cast<bool>(in));
	const nlohmann::json bench = nlohmann::json::parse(in);
	Seen s;
	std::string why;
	REQUIRE_MESSAGE(lab::limits_from(bench["limits"], s.limits, why), why);
	REQUIRE(s.limits.secret);
	REQUIRE(s.limits.hides("tray_al", "volume"));
	REQUIRE(s.limits.hides("cylinder", "mass"));
	s.notebook.push_back(entry("tray room", 100, "tray_al", "liquid_ml", 12.34, "mL", 0.0, 0.0));
	s.notebook.back().instrument = false;
	s.notebook.back().stated = false;
	s.notebook.push_back(entry("cylinder weight", 200, "balance", "reads_g", 55.55, "g", 0.0, 0.0));
	s.notebook.back().of = "cylinder";
	s.notebook.push_back(entry("tray weight", 300, "balance", "reads_g", 7.0, "g", 0.0, 0.0));
	s.notebook.back().of = "tray_al";
	const Calculator vol = calc_of(R"j({"name": "V", "inputs": [{"name": "room", "unit": "mL"}], "results": [{"name": "same", "unit": "mL", "formula": "room"}]})j");
	const Calculator mass = calc_of(R"j({"name": "M", "inputs": [{"name": "weight", "unit": "g"}], "results": [{"name": "same", "unit": "g", "formula": "weight"}]})j");
	CHECK(find_pick(offers(vol, 0, s), Pick::Kind::Reading, "tray room") == nullptr);
	CHECK(find_pick(offers(mass, 0, s), Pick::Kind::Reading, "cylinder weight") == nullptr);
	CHECK(find_pick(offers(mass, 0, s), Pick::Kind::Reading, "tray weight") != nullptr); // the tray's weight is told
	// CA2 refuses the same, were a pick made of them
	CHECK(check_CA2(vol, Filled{ vol.name, { reading_pick("room", s.notebook[0]) } }, s).rfind("CA2", 0) == 0);
	CHECK(check_CA2(mass, Filled{ mass.name, { reading_pick("weight", s.notebook[1]) } }, s).rfind("CA2", 0) == 0);
	s.solved = true;
	CHECK(check_CA2(vol, Filled{ vol.name, { reading_pick("room", s.notebook[0]) } }, s).empty());
	// a details line's weight taken into the notebook (contents_g): as the line rounds it, to 0.01 g, no error
	Seen line;
	line.notebook.push_back(entry("tray contents", 400, "tray_al", "contents_g", 7.25, "g", 0.0, 0.01));
	line.notebook.back().instrument = false;
	CHECK(check_CA2(mass, Filled{ mass.name, { reading_pick("weight", line.notebook[0]) } }, line).empty());
	line.notebook.push_back(entry("tray contents, more", 500, "tray_al", "contents_g", 7.2537, "g", 0.0, 0.01)); // more than its line
	CHECK(check_CA2(mass, Filled{ mass.name, { reading_pick("weight", line.notebook[1]) } }, line).rfind("CA2", 0) == 0);
	line.notebook.push_back(entry("tray contents, finer", 600, "tray_al", "contents_g", 7.25, "g", 0.0, 0.001)); // finer than its line
	CHECK(check_CA2(mass, Filled{ mass.name, { reading_pick("weight", line.notebook[2]) } }, line).rfind("CA2", 0) == 0);
}
