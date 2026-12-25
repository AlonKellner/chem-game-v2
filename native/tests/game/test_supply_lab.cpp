// A bench supply and a multimeter's mA input in the lab (GAME_SPEC §9 "Cells and circuits", §13; Stage 151): copper
// plated from acid copper sulfate, worked by commands. The supply set to 6 V with its current held at 0.2 A drives it
// through two copper rods and the meter in series; the meter reads the current, the supply reads back its voltage and
// its current; the cathode, weighed before and after on the balance, gains Faraday's Q M / 2F.
#include "chem/optics.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"

#include <nlohmann/json.hpp>

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <memory>
#include <string>

using lab::ItemView;

namespace {

std::unique_ptr<lab::Lab> open() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/electroplating.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

void refused(lab::Lab &l, const std::string &c) {
	std::string why;
	CHECK_MESSAGE(!l.command(c, why), c);
	MESSAGE(c, " refused: ", why);
}

ItemView item(lab::Lab &l, const std::string &id) {
	for (const ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return ItemView{};
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(static_cast<int64_t>(seconds * lab::TICKS_PER_SECOND), why), why);
}

nlohmann::json reported(lab::Lab &l, const std::string &id) {
	const nlohmann::json report = nlohmann::json::parse(l.report()); // (held: the loop's range is a part of it)
	for (const auto &x : report.at("items")) {
		if (x.at("id") == id) {
			return x;
		}
	}
	FAIL("no " << id << " in the report");
	return {};
}

// the rods stood, the supply's positive on the anode, its negative through the meter's mA input to the cathode
void wire(lab::Lab &l) {
	ok(l, R"({"do": "stand", "item": "anode", "in": "beaker"})");
	ok(l, R"({"do": "stand", "item": "cathode", "in": "beaker"})");
	ok(l, R"({"do": "lead", "a": "psu.pos", "b": "anode"})");
	ok(l, R"({"do": "lead", "a": "cathode", "b": "meter.a"})");
	ok(l, R"({"do": "lead", "a": "meter.com", "b": "psu.neg"})");
}

double grams(lab::Lab &l, const std::string &rod) {
	ok(l, R"({"do": "weigh", "balance": "scale", "vessel": ")" + rod + R"(", "onto": true})");
	run(l, 1.0);
	const ItemView scale = item(l, "scale");
	REQUIRE(scale.display_g);
	const double g = *scale.display_g;
	ok(l, R"({"do": "unweigh", "balance": "scale"})");
	return g;
}

} // namespace

TEST_CASE("supply lab: set to 6 V and 0.2 A it drives two copper rods in acid copper sulfate at its limit; the meter in series reads 200 mA, the supply reads back its current and the voltage the cell takes (Stage 151)") {
	auto l = open();
	wire(*l);
	run(*l, 1.0);
	CHECK(item(*l, "psu").amps == doctest::Approx(0.0)); // (set to nought volts: nothing)
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6})");
	run(*l, 2.0);
	const ItemView meter = item(*l, "meter"), psu = item(*l, "psu");
	REQUIRE(meter.amps);
	REQUIRE(psu.volts);
	REQUIRE(psu.amps);
	MESSAGE("the meter reads ", 1000.0 * *meter.amps, " mA; the supply ", *psu.volts, " V, ", *psu.amps, " A");
	CHECK(!meter.volts); // (on its mA input it shows no volts)
	CHECK(*meter.amps == doctest::Approx(0.2).epsilon(0.03));
	CHECK(*psu.amps == doctest::Approx(0.2).epsilon(0.05));
	CHECK(*psu.volts > 0.1);
	CHECK(*psu.volts < 3.0); // (held at its current: the cell takes far less than 6 V)
	CHECK(reported(*l, "psu").at("constant_current").get<bool>());
	CHECK(l->view().conserved);
}

TEST_CASE("measured: the multimeter's mA input reads within a Fluke 177's stated accuracy, and the supply's within a Korad KA3003's (Stage 151)") {
	// Fluke 175/177/179 User's Manual, specifications: DC amps 60.00 mA (0.01 mA) and 400.0 mA (0.1 mA), +/-(1.0 % + 3);
	// burden 2 mV/mA on its 400 mA input. Korad KA3000 series datasheet: set and read back to 10 mV and 1 mA, +/-(0.5 %
	// + 20 mV), +/-(0.5 % + 5 mA)
	auto l = open();
	wire(*l);
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6, "amps": 0.15})");
	run(*l, 2.0);
	const lab::instruments::Multimeter m = lab::instruments::multimeter();
	const auto meter = reported(*l, "meter"), psu = reported(*l, "psu");
	const double truth = meter.at("amps").get<double>(), shown = meter.at("display_a").get<double>();
	MESSAGE("truth ", 1000.0 * truth, " mA, shown ", 1000.0 * shown, " mA");
	const double step = m.amps_step(truth);
	CHECK(std::abs(shown - truth) <= m.accuracy_a * std::abs(truth) + m.counts_a * step + 0.5 * step + 1e-12);
	CHECK(std::abs(shown / step - std::round(shown / step)) < 1e-6);
	CHECK(m.burden_ohms == doctest::Approx(2.0));
	const lab::instruments::Supply ps = lab::instruments::supply();
	const double set_a = psu.at("set_amps").get<double>(), now_a = psu.at("amps").get<double>(), read_a = psu.at("display_a").get<double>();
	CHECK(std::abs(now_a - set_a) <= ps.accuracy_a * set_a + ps.offset_a + 1e-9); // (its output within its setting's accuracy)
	CHECK(std::abs(read_a - now_a) <= ps.accuracy_a * now_a + ps.offset_a + 0.5 * ps.step_a + 1e-9);
	CHECK(std::abs(truth - now_a) < 1e-6); // (one loop: the same current through both)
}

TEST_CASE("supply lab: the cathode weighed before and after ten minutes at 0.2 A gains Faraday's Q M / 2F, the anode loses it (Stage 151)") {
	auto l = open();
	const double cathode_before = grams(*l, "cathode"), anode_before = grams(*l, "anode");
	const double metal_before = reported(*l, "cathode").at("metal_g").get<double>();
	wire(*l);
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6})");
	run(*l, 600.0);
	const double amps = reported(*l, "psu").at("amps").get<double>();
	ok(*l, R"({"do": "unlead", "a": "psu.pos", "b": "anode"})");
	ok(*l, R"({"do": "place", "item": "cathode", "at": [17, 20]})");
	ok(*l, R"({"do": "place", "item": "anode", "at": [16, 20]})");
	const double gained = grams(*l, "cathode") - cathode_before, lost = anode_before - grams(*l, "anode");
	const double faraday = amps * 600.0 * 63.546 / (2.0 * 96485.332);
	MESSAGE("the cathode's metal ", metal_before, " g before, ", reported(*l, "cathode").at("metal_g").get<double>(), " g after; on the balance ", cathode_before, " g before");
	MESSAGE("at ", amps, " A the cathode gained ", 1000.0 * gained, " mg, the anode lost ", 1000.0 * lost, " mg; Faraday's ", 1000.0 * faraday, " mg");
	CHECK(gained == doctest::Approx(faraday).epsilon(0.02));
	CHECK(lost == doctest::Approx(faraday).epsilon(0.02));
	CHECK(l->view().conserved);
}

TEST_CASE("supply lab: refused: a supply set past its range or to nothing, a lead to a terminal it has not (Stage 151)") {
	auto l = open();
	refused(*l, R"({"do": "supply", "item": "psu", "volts": 31})");
	refused(*l, R"({"do": "supply", "item": "psu", "amps": 0})");
	refused(*l, R"({"do": "supply", "item": "psu"})");
	refused(*l, R"({"do": "supply", "item": "meter", "volts": 1})");
	refused(*l, R"({"do": "lead", "a": "psu.x", "b": "anode"})");
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 12.345, "amps": 0.5})");
	CHECK(item(*l, "psu").set_volts == doctest::Approx(12.35)); // (to its 10 mV)
}

TEST_CASE("supply lab: saved with its supply set and its circuit running, and loaded, the lab is the same to its digest, and goes on alike (Stage 151)") {
	auto l = open();
	wire(*l);
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6, "amps": 0.1})");
	run(*l, 2.0);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	run(*l, 2.0);
	run(*again, 2.0);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "meter").amps == item(*l, "meter").amps);
	CHECK(item(*again, "psu").set_volts == 6.0);
}

// ---- the experiment electroplating (data/tutorials/electroplating.json), played through the screen

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

} // namespace

TEST_CASE("experiment electroplating: followed with its own gestures, strict, the cathode gains Faraday's copper for the charge (Stage 151)") {
	pupil::Pupil p("data/benches/electroplating.json", "data/tutorials/electroplating.json");
	CHECK(pupil::follow_through(p, 1200) > 10);
	completed(p);
	CHECK(p.item("cathode").stands_in.empty()); // (on the balance)
	MESSAGE("the cathode's copper: ", p.grams("cathode", "copper"), " g");
}

TEST_CASE("experiment electroplating: played as a person plays it, strict, it completes (Stage 151)") {
	pupil::Pupil p("data/benches/electroplating.json", "data/tutorials/electroplating.json");
	pupil::play_as_person(p, 1200);
	completed(p);
}

TEST_CASE("experiment electroplating: followed with its own gestures, free, it completes (Stage 151)") {
	pupil::Pupil p("data/benches/electroplating.json", "data/tutorials/electroplating.json", false);
	pupil::follow_through(p, 1200);
	completed(p);
}

// ---- potassium iodide split by a current: its two sides

namespace {

double side_mol(const ItemView &v, bool right, const std::string &species) {
	double mol = 0.0;
	for (const lab::LayerView &l : right ? v.layers_right : v.layers) {
		for (const lab::SubstanceView &s : l.contents) {
			mol += s.species == species ? s.mol : 0.0;
		}
	}
	return mol;
}

} // namespace

TEST_CASE("supply lab: two graphite rods in potassium iodide with phenolphthalein at 6 V: within 20 s the indicator's pink gathers on the cathode's side, triiodide on the anode's (Stage 151)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/iodide_electrolysis.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, R"({"do": "stand", "item": "anode", "in": "beaker"})");
	ok(*l, R"({"do": "stand", "item": "cathode", "in": "beaker"})");
	ok(*l, R"({"do": "lead", "a": "psu.pos", "b": "anode"})");
	ok(*l, R"({"do": "lead", "a": "psu.neg", "b": "cathode"})");
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6})");
	run(*l, 20.0);
	const ItemView b = item(*l, "beaker"), psu = item(*l, "psu");
	REQUIRE(b.split == doctest::Approx(0.5));
	MESSAGE("the supply: ", *psu.volts, " V, ", *psu.amps, " A");
	for (const bool right : { false, true }) {
		MESSAGE(std::string(right ? "right (cathode)" : "left (anode)"), ": OH- ", side_mol(b, right, "hydroxide_ion"), ", I3- ", side_mol(b, right, "triiodide_ion"), ", pink ", side_mol(b, right, "phenolphthalein_dianion"),
				", H2 ", side_mol(b, right, "hydrogen"));
	}
	CHECK(*psu.amps > 0.05);
	// (the two sides of an undivided beaker exchange by their densities: a few times the difference while it runs; Stage
	// 112's sides, mixed within minutes)
	CHECK(side_mol(b, true, "phenolphthalein_dianion") > 3.0 * side_mol(b, false, "phenolphthalein_dianion"));
	CHECK(side_mol(b, false, "triiodide_ion") > 3.0 * side_mol(b, true, "triiodide_ion"));
	MESSAGE("the plume: its extinction ", b.plume_extinction, " a cm about ", b.plume_rod, ", ", b.plume_radius_cm, " cm across");
	CHECK(b.plume_extinction > 0.0); // (Stage 159: the cathode's hydrogen, rising about its rod)
	CHECK(b.plume_rod == "cathode");
	CHECK(l->view().conserved);
}

TEST_CASE("measured: graphite's normal reflectance is Djurisic and Li's, 0.29 in the blue to 0.37 in the red (Stage 151)") {
	// Djurisic and Li 1999 (J. Appl. Phys. 85, 7404), the ordinary ray (refractiveindex.info, Djurisic-o): n and k at
	// 398, 501, 597 and 706 nm; R = ((n - 1)^2 + k^2) / ((n + 1)^2 + k^2) at normal incidence
	const chem::optics::Spectrum *rod = chem::optics::surface("graphite_rod");
	REQUIRE(rod != nullptr);
	struct Row {
		double nm, n, k;
	};
	for (const Row r : { Row{ 398, 2.654, 1.222 }, Row{ 501, 2.653, 1.400 }, Row{ 597, 2.785, 1.552 }, Row{ 706, 2.931, 1.670 } }) {
		const double truth = ((r.n - 1.0) * (r.n - 1.0) + r.k * r.k) / ((r.n + 1.0) * (r.n + 1.0) + r.k * r.k);
		const double drawn = (*rod)[static_cast<size_t>(r.nm - 380.0)];
		INFO(r.nm << " nm: drawn " << drawn << ", Djurisic and Li " << truth);
		CHECK(drawn == doctest::Approx(truth).epsilon(0.06));
	}
}

TEST_CASE("experiment iodide_electrolysis: followed with its own gestures, strict, the cathode's side pink, the anode's yellow-brown (Stage 151)") {
	pupil::Pupil p("data/benches/iodide_electrolysis.json", "data/tutorials/iodide_electrolysis.json");
	CHECK(pupil::follow_through(p, 600) > 5);
	completed(p);
	const ItemView b = p.item("beaker");
	MESSAGE("pink: ", side_mol(b, true, "phenolphthalein_dianion"), " mol on the cathode's side, ", side_mol(b, false, "phenolphthalein_dianion"), " on the anode's");
	CHECK(b.divider_mm > 0.0); // (Stage 155: behind a divider, the colours kept apart)
	CHECK(side_mol(b, true, "phenolphthalein_dianion") > 10.0 * side_mol(b, false, "phenolphthalein_dianion"));
	CHECK(side_mol(b, false, "triiodide_ion") > 10.0 * side_mol(b, true, "triiodide_ion"));
}

TEST_CASE("experiment iodide_electrolysis: played as a person plays it, strict, it completes (Stage 151)") {
	pupil::Pupil p("data/benches/iodide_electrolysis.json", "data/tutorials/iodide_electrolysis.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment iodide_electrolysis: followed with its own gestures, free, it completes (Stage 151)") {
	pupil::Pupil p("data/benches/iodide_electrolysis.json", "data/tutorials/iodide_electrolysis.json", false);
	pupil::follow_through(p, 600);
	completed(p);
}

TEST_CASE("measured: the LED's forward voltage follows the Kingbright WP7113ID's curve from 1 to 20 mA, within 20 mV (Stage 140)") {
	// its datasheet's (DSAF0012 Rev V.14A, p. 3) forward curve at 25 C, digitised: (mA, V)
	const lab::instruments::Led led = lab::instruments::led();
	struct Point {
		double ma, v;
	};
	for (const Point p : { Point{ 1.0, 1.64 }, Point{ 2.0, 1.70 }, Point{ 3.0, 1.735 }, Point{ 5.0, 1.803 }, Point{ 8.0, 1.867 }, Point{ 10.0, 1.903 }, Point{ 15.0, 1.952 }, Point{ 20.0, 2.00 } }) {
		double lo = 1.0, hi = 3.0; // (the voltage at which the model passes that current)
		for (int k = 0; k < 80; ++k) {
			const double mid = 0.5 * (lo + hi);
			(lab::instruments::led_amps(led, mid, 298.15) < p.ma / 1000.0 ? lo : hi) = mid;
		}
		INFO(p.ma << " mA: the model at " << lo << " V, the datasheet's " << p.v);
		CHECK(std::abs(lo - p.v) < 0.020);
	}
	CHECK(led.peak_nm == 627.0);
	CHECK(led.fwhm_nm == 45.0);
}

// ---- a battery of Daniell cells and an LED (data/benches/battery.json)

TEST_CASE("battery lab: one Daniell cell leaves a red LED dark; two in series light it, a few milliamperes (Stage 140)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/battery.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const char *c : { R"({"do": "stand", "item": "zinc1", "in": "pot1"})", R"({"do": "stand", "item": "copper1", "in": "pot1"})", R"({"do": "stand", "item": "zinc2", "in": "pot2"})",
				 R"({"do": "stand", "item": "copper2", "in": "pot2"})", R"({"do": "lead", "a": "led.anode", "b": "copper1"})", R"({"do": "lead", "a": "led.cathode", "b": "zinc1"})" }) {
		ok(*l, c);
	}
	run(*l, 5.0);
	const double one = *item(*l, "led").amps;
	ok(*l, R"({"do": "unlead", "a": "led.anode", "b": "copper1"})");
	ok(*l, R"({"do": "lead", "a": "copper1", "b": "zinc2"})");
	ok(*l, R"({"do": "lead", "a": "led.anode", "b": "copper2"})");
	run(*l, 5.0);
	const double two = *item(*l, "led").amps;
	MESSAGE("one cell: ", 1000.0 * one, " mA through the LED; two: ", 1000.0 * two, " mA");
	CHECK(one < 1e-5);
	CHECK(two > 2e-4);
	CHECK(l->view().conserved);
}

TEST_CASE("experiment battery: followed with its own gestures, strict, one cell leaves the LED dark and two light it; discharged, the zinc weighs less (Stage 140)") {
	pupil::Pupil p("data/benches/battery.json", "data/tutorials/battery.json");
	CHECK(pupil::follow_through(p, 900) > 10);
	completed(p);
	// (Stage 155) the zinc back on the balance after ten minutes through 10 ohm: some 6 mg lighter than its 30-odd g
	CHECK(p.item("scale").under >= 0);
	REQUIRE(p.item("scale").display_g);
	MESSAGE("zinc1 weighs ", *p.item("scale").display_g, " g after the discharge");
	pupil::Pupil fresh("data/benches/battery.json", "data/tutorials/battery.json");
	const double lost = fresh.grams("zinc1", "zinc") - p.grams("zinc1", "zinc");
	MESSAGE("it lost ", 1000.0 * lost, " mg");
	CHECK(lost > 0.004);
	CHECK(lost < 0.009);
}

TEST_CASE("experiment battery: played as a person plays it, strict, it completes (Stage 140)") {
	pupil::Pupil p("data/benches/battery.json", "data/tutorials/battery.json");
	pupil::play_as_person(p, 900);
	completed(p);
}

TEST_CASE("experiment battery: followed with its own gestures, free, it completes (Stage 140)") {
	pupil::Pupil p("data/benches/battery.json", "data/tutorials/battery.json", false);
	pupil::follow_through(p, 900);
	completed(p);
}

TEST_CASE("supply lab: potassium iodide split by a current behind a porous divider keeps its two colours apart for minutes (Stage 155)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/iodide_electrolysis.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, R"({"do": "stand", "item": "anode", "in": "beaker"})");
	ok(*l, R"({"do": "stand", "item": "cathode", "in": "beaker"})");
	ok(*l, R"({"do": "divider", "vessel": "beaker", "on": true})");
	ok(*l, R"({"do": "lead", "a": "psu.pos", "b": "anode"})");
	ok(*l, R"({"do": "lead", "a": "psu.neg", "b": "cathode"})");
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6})");
	for (const double s : { 60.0, 120.0 }) {
		run(*l, s);
		const ItemView b = item(*l, "beaker"), psu = item(*l, "psu");
		const double pink = side_mol(b, true, "phenolphthalein_dianion") / std::max(side_mol(b, false, "phenolphthalein_dianion"), 1e-15);
		const double brown = side_mol(b, false, "triiodide_ion") / std::max(side_mol(b, true, "triiodide_ion"), 1e-15);
		MESSAGE("behind a divider, ", *psu.amps, " A: pink ", pink, " times on the cathode's side, triiodide ", brown, " times on the anode's");
		CHECK(pink > 10.0);
		CHECK(brown > 10.0);
	}
	CHECK(l->view().conserved);
}

TEST_CASE("battery lab: two Daniell cells discharged through 10 ohm for ten minutes: the first zinc loses Q M / 2F, weighed (Stage 155)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/battery.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const double before = grams(*l, "zinc1");
	for (const char *c : { R"({"do": "stand", "item": "zinc1", "in": "pot1"})", R"({"do": "stand", "item": "copper1", "in": "pot1"})", R"({"do": "stand", "item": "zinc2", "in": "pot2"})",
				 R"({"do": "stand", "item": "copper2", "in": "pot2"})", R"({"do": "lead", "a": "copper1", "b": "zinc2"})", R"({"do": "lead", "a": "r.a", "b": "copper2"})",
				 R"({"do": "lead", "a": "r.b", "b": "meter.a"})", R"({"do": "lead", "a": "meter.com", "b": "zinc1"})" }) {
		ok(*l, c);
	}
	double coulombs = 0.0;
	for (int k = 0; k < 60; ++k) {
		run(*l, 10.0);
		coulombs += 10.0 * *item(*l, "r").amps;
	}
	const double shown = *item(*l, "meter").amps;
	ok(*l, R"({"do": "unlead", "a": "meter.com", "b": "zinc1"})");
	ok(*l, R"({"do": "place", "item": "zinc1", "at": [6, 20]})");
	const double lost = before - grams(*l, "zinc1");
	const double faraday = coulombs * 65.38 / (2.0 * 96485.332);
	MESSAGE("through 10 ohm: the meter reads ", 1000.0 * shown, " mA at the end; ", coulombs, " C; the zinc lost ", 1000.0 * lost, " mg, Faraday's ", 1000.0 * faraday, " mg");
	CHECK(lost == doctest::Approx(faraday).epsilon(0.05));
	CHECK(l->view().conserved);
}

TEST_CASE("supply lab: potassium iodide split at 0.3 A for three minutes holds every invariant, its thin layers' heat conducted within their networks (Stage 155)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/iodide_electrolysis.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, R"({"do": "stand", "item": "anode", "in": "beaker"})");
	ok(*l, R"({"do": "stand", "item": "cathode", "in": "beaker"})");
	ok(*l, R"({"do": "lead", "a": "psu.pos", "b": "anode"})");
	ok(*l, R"({"do": "lead", "a": "psu.neg", "b": "cathode"})");
	ok(*l, R"({"do": "supply", "item": "psu", "volts": 6, "amps": 0.3})");
	run(*l, 180.0);
	MESSAGE("at ", *item(*l, "psu").amps, " A");
	CHECK(l->view().conserved);
}

TEST_CASE("supply lab: potassium iodide split with the supply asked for more than graphite passes, 1 A and 3 A at its 30 V: it runs at its voltage, every invariant held (Stage 1303)") {
	// (its anode has iodine's couple alone, at its limit under 1 A: the supply's light says constant voltage. A solve left
	// unsolved is an assertion, GAME_SPEC §9: the run would end there)
	for (const char *asked : { R"({"do": "supply", "item": "psu", "volts": 30, "amps": 1})", R"({"do": "supply", "item": "psu", "volts": 30, "amps": 3})" }) {
		CAPTURE(asked);
		std::string why;
		auto l = lab::Lab::open(pupil::read("data/benches/iodide_electrolysis.json"), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		ok(*l, R"({"do": "stand", "item": "anode", "in": "beaker"})");
		ok(*l, R"({"do": "stand", "item": "cathode", "in": "beaker"})");
		ok(*l, R"({"do": "divider", "vessel": "beaker", "on": true})");
		ok(*l, R"({"do": "lead", "a": "psu.pos", "b": "anode"})");
		ok(*l, R"({"do": "lead", "a": "psu.neg", "b": "cathode"})");
		ok(*l, asked);
		run(*l, 20.0);
		const auto psu = reported(*l, "psu");
		const double amps = psu.at("amps").get<double>(), set = psu.at("set_amps").get<double>();
		MESSAGE("asked for ", set, " A: passes ", amps, " A, constant current ", psu.at("constant_current").get<bool>());
		CHECK(amps > 0.0);
		CHECK(amps < set);
		CHECK_FALSE(psu.at("constant_current").get<bool>());
		CHECK(l->view().conserved);
	}
}
