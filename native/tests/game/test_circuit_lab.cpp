// Electrodes, leads, a multimeter and a salt bridge in the lab (GAME_SPEC §9 "Cells and circuits", §13; Stage 110):
// the galvanic cell's bench, worked by commands. A rod stood in each beaker, the meter's leads clipped to them and the
// bridge laid, the meter reads the cell's 1.10 V; without the bridge, nothing; its leads reversed, the sign turned.
// Saved and loaded, the lab is the same to its digest.
#include "lab/conditions.hpp"
#include "lab/flame.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "chem/error.hpp"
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

// ---- (Stage 673) a bridge taken off, and the experiment nernst

TEST_CASE("circuit lab: a salt bridge taken off keeps its gel: neither beaker gains what it held, four times over, and nothing is lost to the count (Stage 673)") {
	auto l = open();
	wire(*l);
	const double zinc_was = item(*l, "zinc_beaker").liquid_ml, copper_was = item(*l, "copper_beaker").liquid_ml;
	for (int k = 0; k < 4; ++k) {
		ok(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "copper_beaker"})");
		run(*l, 1.0);
		ok(*l, R"({"do": "untube", "tubing": "bridge"})");
		run(*l, 1.0);
	}
	const double zinc_now = item(*l, "zinc_beaker").liquid_ml, copper_now = item(*l, "copper_beaker").liquid_ml;
	MESSAGE("zinc's ", zinc_was, " mL to ", zinc_now, ", copper's ", copper_was, " to ", copper_now);
	// (Stage 110 to 672: some 3.5 mL into each at every bridge taken off, its gel poured out as a liquid)
	CHECK(std::abs(zinc_now - zinc_was) < 0.05);
	CHECK(std::abs(copper_now - copper_was) < 0.05);
	CHECK(l->view().conserved);
}

TEST_CASE("circuit lab: saved after a salt bridge was taken off, and another laid, and loaded, the lab is the same to its digest, and goes on alike (Stage 689)") {
	auto l = open();
	wire(*l);
	ok(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "copper_beaker"})");
	run(*l, 1.0);
	ok(*l, R"({"do": "untube", "tubing": "bridge"})");
	for (const bool laid : { false, true }) {
		if (laid) {
			ok(*l, R"({"do": "bridge", "item": "bridge", "from": "zinc_beaker", "to": "copper_beaker"})");
		}
		run(*l, 1.0);
		std::string why;
		auto again = lab::Lab::load(l->save(), why);
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->digest() == l->digest());
		run(*l, 1.0);
		run(*again, 1.0);
		CHECK(again->digest() == l->digest());
	}
}

TEST_CASE("circuit lab: a tubing of water let go into a beaker full to its brim spills over it with no invariant broken (Stage 673)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [20, 22], "contents": {"water": {"g": 51}}}]})",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	std::vector<std::string> said;
	chem::set_error_sink([&said](const char *m) { said.emplace_back(m); });
	for (int k = 0; k < 4; ++k) {
		// a tubing stood in the dish full of water, its top closed: let go, its lower half runs into the dish
		const ItemView d = item(*l, "dish");
		const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
		const double x = (static_cast<double>(d.col) + 0.5 * static_cast<double>(d.w)) * lab::glass::square_cm();
		const double foot = static_cast<double>(30 - (d.row + d.h)) * lab::glass::square_cm() + g->floor + 1.0;
		const std::string at = std::to_string(x);
		std::string refused_why;
		const bool laid = l->command(R"({"do": "tubing", "id": "u", "bore_mm": 6, "path": [[)" + at + ", " + std::to_string(foot) + "], [" + at + ", " + std::to_string(foot + 40.0) + R"(]], "fill": [{"species": "water", "from_cm": 0, "to_cm": 40}], "closed": ["b"]})", refused_why);
		REQUIRE_MESSAGE(laid, refused_why);
		ok(*l, R"({"do": "untube", "tubing": "u"})");
		run(*l, 1.0);
	}
	chem::set_error_sink(nullptr);
	CHECK_MESSAGE(said.empty(), (said.empty() ? std::string() : said.front()));
	CHECK(l->view().conserved);
	bool over = false;
	for (const auto &n : l->view().notices) {
		over = over || n.says.find("over its brim") != std::string::npos;
	}
	const lab::glass::Vessel *beaker = lab::glass::find("beaker", 50.0);
	const double at_once = item(*l, "dish").liquid_ml;
	run(*l, 20.0);
	MESSAGE("the dish holds ", at_once, " mL a second after the last, then ", item(*l, "dish").liquid_ml, " mL, its brim at ", beaker->capacity());
	CHECK(item(*l, "dish").liquid_ml < beaker->capacity() + 6.1); // (its brim's own bulge over it: Stage 264)
	CHECK(over); // (it did come over, or this says nothing)
}

namespace {

// the voltages recorded, in the notebook's order
std::vector<double> voltages(pupil::Pupil &p) {
	std::vector<double> v;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "volts") {
			v.push_back(e.value);
		}
	}
	return v;
}

} // namespace

TEST_CASE("experiment nernst: followed with its own gestures, strict, the voltage falls 29 mV a decade; copper against copper reads 59 mV in potassium nitrate and half of it without (Stage 673)") {
	pupil::Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json");
	CHECK(pupil::follow_through(p, 600) > 10);
	completed(p);
	const std::vector<double> v = voltages(p);
	REQUIRE(v.size() == 6);
	MESSAGE(v[0], " ", v[1], " ", v[2], " ", v[3], " V; the cells ", v[4], " and ", v[5], " V");
	const double nernst = 1000.0 * 8.314462618 * 298.15 * std::log(10.0) / (2.0 * 96485.33212); // 29.58 mV
	for (int k = 0; k < 3; ++k) {
		CHECK(std::abs(1000.0 * (v[static_cast<size_t>(k)] - v[static_cast<size_t>(k) + 1]) - nernst) < 1.6); // (each reading to a millivolt)
	}
	CHECK(std::abs(1000.0 * v[4] - 2.0 * nernst) < 2.0);
	CHECK(v[5] < 0.6 * v[4]);
	CHECK(v[5] > 0.45 * v[4]);
	// the zinc's beaker holds what it held: no bridge emptied into it, and it never came to its brim
	CHECK(p.item("zinc_beaker").liquid_ml < 32.0);
	CHECK(!p.drawn("ran over its brim"));
}

TEST_CASE("experiment nernst: played as a person plays it, strict, it completes (Stage 673)") {
	pupil::Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment nernst: followed with its own gestures, free, it completes (Stage 673)") {
	pupil::Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json", false);
	pupil::follow_through(p, 600);
	completed(p);
}
