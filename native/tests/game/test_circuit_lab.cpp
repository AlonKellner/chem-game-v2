// Electrodes, leads, a multimeter and a salt bridge in the lab (GAME_SPEC §9 "Cells and circuits", §13; Stage 110):
// the galvanic cell's bench, worked by commands. A rod stood in each beaker, the meter's leads clipped to them and the
// bridge laid, the meter reads the cell's 1.10 V; without the bridge, nothing; its leads reversed, the sign turned.
// Saved and loaded, the lab is the same to its digest.
#include "lab/conditions.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "chem/world.hpp"

#include <nlohmann/json.hpp>

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <memory>
#include <optional>
#include <string>

using lab::ItemView;

namespace {

std::unique_ptr<lab::Lab> open() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/galvanic_cell.json"), why);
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
	REQUIRE_MESSAGE(l.run(static_cast<int64_t>(seconds * chem::TICKS_PER_SECOND), why), why);
}

// the cell made: each rod in its beaker, the meter's com on the zinc and its v on the copper
void wire(lab::Lab &l) {
	ok(l, R"({"do": "stand", "item": "zinc", "in": "zinc_beaker"})");
	ok(l, R"({"do": "stand", "item": "copper", "in": "copper_beaker"})");
	ok(l, R"({"do": "lead", "a": "zinc", "b": "meter.com"})");
	ok(l, R"({"do": "lead", "a": "copper", "b": "meter.v"})");
}

} // namespace

TEST_CASE("circuit lab: a galvanic cell reads nothing until its bridge is laid, then its halves' difference, 1.10 V; its leads reversed, the sign turned (Stage 110)") {
	auto l = open();
	CHECK(!item(*l, "meter").volts); // (no lead: it reads nothing)
	wire(*l);
	run(*l, 1.0);
	REQUIRE(item(*l, "meter").volts);
	MESSAGE("without a bridge the meter reads ", *item(*l, "meter").volts, " V");
	CHECK(std::abs(*item(*l, "meter").volts) < 0.01);
	ok(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "copper_beaker"})");
	run(*l, 2.0);
	const double volts = *item(*l, "meter").volts;
	MESSAGE("with the bridge it reads ", volts, " V");
	CHECK(volts == doctest::Approx(1.10).epsilon(0.01));
	ok(*l, R"({"do": "unlead", "a": "copper", "b": "meter.v"})");
	CHECK(!item(*l, "meter").volts);
	ok(*l, R"({"do": "unlead", "a": "zinc", "b": "meter.com"})");
	ok(*l, R"({"do": "lead", "a": "zinc", "b": "meter.v"})");
	ok(*l, R"({"do": "lead", "a": "copper", "b": "meter.com"})");
	run(*l, 1.0);
	MESSAGE("reversed it reads ", *item(*l, "meter").volts, " V");
	CHECK(*item(*l, "meter").volts == doctest::Approx(-volts).epsilon(0.01));
}

TEST_CASE("circuit lab: refused: a lead to nothing, one twice, a rod in a rod, a bridge to the same beaker (Stage 110)") {
	auto l = open();
	refused(*l, R"({"do": "lead", "a": "zinc", "b": "meter.x"})");
	refused(*l, R"({"do": "lead", "a": "zinc", "b": "zinc"})");
	ok(*l, R"({"do": "lead", "a": "zinc", "b": "meter.com"})");
	refused(*l, R"({"do": "lead", "a": "meter.com", "b": "zinc"})");
	refused(*l, R"({"do": "unlead", "a": "copper", "b": "meter.v"})");
	refused(*l, R"({"do": "stand", "item": "zinc", "in": "copper"})");
	refused(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "zinc_beaker"})");
}

TEST_CASE("measured: the multimeter reads a Daniell cell within Fluke's stated accuracy, to its last digit (Stage 110)") {
	// Fluke 115, DC volts: its 6.000 V range at 0.001 V, +/-(0.5 % of the reading + 2 counts)
	auto l = open();
	wire(*l);
	ok(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "copper_beaker"})");
	run(*l, 2.0);
	const ItemView meter = item(*l, "meter");
	REQUIRE(meter.volts);
	std::string why;
	const auto report = nlohmann::json::parse(l->report());
	double truth = 0.0;
	for (const auto &x : report.at("items")) {
		if (x.at("id") == "meter") {
			truth = x.at("volts").get<double>();
		}
	}
	const lab::instruments::Multimeter m = lab::instruments::multimeter();
	MESSAGE("truth ", truth, " V, shown ", *meter.volts, " V");
	CHECK(std::abs(*meter.volts - truth) <= m.accuracy * std::abs(truth) + m.counts * m.resolution_v + 0.5 * m.resolution_v + 1e-12);
	CHECK(std::abs(*meter.volts / m.resolution_v - std::round(*meter.volts / m.resolution_v)) < 1e-6);
	CHECK(m.input_ohms == doctest::Approx(1.0e7));
}

TEST_CASE("circuit lab: saved with its rods stood, its leads and its bridge, and loaded, the lab is the same to its digest, and goes on alike (Stage 110)") {
	auto l = open();
	wire(*l);
	ok(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "copper_beaker"})");
	run(*l, 1.0);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	run(*l, 1.0);
	run(*again, 1.0);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "meter").volts == item(*l, "meter").volts);
}

// ---- the experiment galvanic_cell (data/tutorials/galvanic_cell.json), played through the screen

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

TEST_CASE("experiment galvanic_cell: followed with its own gestures, strict, the meter reads nothing until the bridge is laid, then 1.10 V (Stage 110)") {
	pupil::Pupil p("data/benches/galvanic_cell.json", "data/tutorials/galvanic_cell.json");
	CHECK(pupil::follow_through(p, 600) > 3);
	completed(p);
	REQUIRE(p.item("meter").volts);
	CHECK(*p.item("meter").volts == doctest::Approx(1.10).epsilon(0.01));
	CHECK(p.item("zinc").stands_in == "zinc_beaker");
	CHECK(p.item("copper").stands_in == "copper_beaker");
}

TEST_CASE("experiment galvanic_cell: played as a person plays it, strict, it completes (Stage 110)") {
	pupil::Pupil p("data/benches/galvanic_cell.json", "data/tutorials/galvanic_cell.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment galvanic_cell: followed with its own gestures, free, it completes (Stage 110)") {
	pupil::Pupil p("data/benches/galvanic_cell.json", "data/tutorials/galvanic_cell.json", false);
	pupil::follow_through(p, 600);
	completed(p);
}

TEST_CASE("circuit lab: two rods stood in one beaker split it at its middle and hold its sides apart; one lifted out, its sides are let go and run together (Stage 139)") {
	auto l = open();
	ok(*l, R"({"do": "stand", "item": "zinc", "in": "copper_beaker"})");
	CHECK(item(*l, "copper_beaker").split == 0.0); // (one rod: the beaker whole)
	ok(*l, R"({"do": "stand", "item": "copper", "in": "copper_beaker"})");
	run(*l, 1.0);
	CHECK(item(*l, "copper_beaker").split == doctest::Approx(0.5));
	// the zinc on the left (stood first), the copper on the right: led to the meter, the cell reads across them
	ok(*l, R"({"do": "lead", "a": "zinc", "b": "meter.com"})");
	ok(*l, R"({"do": "lead", "a": "copper", "b": "meter.v"})");
	run(*l, 2.0);
	REQUIRE(item(*l, "meter").volts);
	MESSAGE("zinc and copper in one split beaker of copper sulfate: ", *item(*l, "meter").volts, " V");
	CHECK(*item(*l, "meter").volts > 0.5);
	// the zinc lifted out: one rod left, the sides let go
	ok(*l, R"({"do": "place", "item": "zinc", "at": [16, 20]})");
	CHECK(item(*l, "zinc").stands_in.empty());
	for (int i = 0; i < 60 && item(*l, "copper_beaker").split > 0.0; ++i) {
		run(*l, 1.0);
	}
	CHECK(item(*l, "copper_beaker").split == 0.0);
	CHECK(l->view().conserved);
}

TEST_CASE("circuit lab: saved with two rods splitting a beaker, and loaded, the lab is the same to its digest, and goes on alike (Stage 139)") {
	auto l = open();
	ok(*l, R"({"do": "stand", "item": "zinc", "in": "copper_beaker"})");
	ok(*l, R"({"do": "stand", "item": "copper", "in": "copper_beaker"})");
	ok(*l, R"({"do": "lead", "a": "zinc", "b": "meter.com"})");
	ok(*l, R"({"do": "lead", "a": "copper", "b": "meter.v"})");
	run(*l, 1.0);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	run(*l, 1.0);
	run(*again, 1.0);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "meter").volts == item(*l, "meter").volts);
}
