// A bench supply and a multimeter's mA input in the lab (GAME_SPEC §9 "Cells and circuits", §13; Stage 151): copper
// plated from acid copper sulfate, worked by commands. The supply set to 6 V with its current held at 0.2 A drives it
// through two copper rods and the meter in series; the meter reads the current, the supply reads back its voltage and
// its current; the cathode, weighed before and after on the balance, gains Faraday's Q M / 2F.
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
