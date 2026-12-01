// The room's pressure in the lab (GAME_SPEC §6, The room's pressure; §13.7; Stage 101): a bench's `room.kpa`, an open
// vessel standing at it, saved and loaded; the experiment `mountain`.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <memory>
#include <string>

using lab::ItemView;
using lab::LabView;

namespace {

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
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

std::string bench(const std::string &kpa, const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, 14], "room": {"celsius": 20, "air_mol": 1000)" + (kpa.empty() ? std::string() : ", \"kpa\": " + kpa) + R"(}, "items": [)" + items + "]}";
}

const char *BEAKER = R"({"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7], "contents": {"water": {"g": 200.0}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [20, 7]})";

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
}

} // namespace

TEST_CASE("room lab: a bench's room.kpa is where the laboratory is, from 1 to 1000 kPa; an open beaker stands at it; a bench that says none is at one atmosphere (Stage 101)") {
	{
		auto l = open(bench("", BEAKER));
		CHECK(item(*l, "beaker").pressure_kpa == doctest::Approx(101.325));
	}
	{
		auto l = open(bench("70", BEAKER));
		ok(*l, R"({"do":"wait","seconds":2})");
		const ItemView v = item(*l, "beaker");
		CHECK(v.pressure_kpa == doctest::Approx(70.0));
		CHECK_FALSE(v.sealed);
		CHECK(l->view().conserved);
	}
	for (const char *wrong : { "0.5", "2000" }) {
		std::string why;
		CHECK(lab::Lab::open(bench(wrong, BEAKER), why) == nullptr);
		CHECK(why.find("kpa") != std::string::npos);
	}
}

TEST_CASE("room lab: at 70 kPa a beaker of water at full flame comes to its boil at 90 C and stays there; saved boiling and loaded, the same lab, at 70 kPa still; every invariant on every step (Stage 101)") {
	auto l = open(bench("70", BEAKER));
	l->set_checking(true);
	ok(*l, R"({"do":"heat","burner":"burner","vessel":"beaker"})");
	ok(*l, R"({"do":"valve","burner":"burner","to":1})");
	double most = 0.0;
	for (int k = 0; k < 40 && most < 89.0; ++k) {
		ok(*l, R"({"do":"wait","seconds":30})");
		most = item(*l, "beaker").celsius;
	}
	ok(*l, R"({"do":"wait","seconds":60})");
	const double boils = item(*l, "beaker").celsius;
	ok(*l, R"({"do":"wait","seconds":60})");
	const ItemView v = item(*l, "beaker");
	MESSAGE("at 70 kPa it boils at " << boils << " C, a minute on " << v.celsius << " C; " << v.liquid_ml << " mL left");
	CHECK(boils == doctest::Approx(90.27).epsilon(3e-3)); // (the table's: Stage 101's core test)
	CHECK(v.celsius == doctest::Approx(boils).epsilon(1e-3));
	CHECK(v.boiling);
	CHECK_FALSE(l->failed());
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do":"wait","seconds":5})");
	ok(*again, R"({"do":"wait","seconds":5})");
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "beaker").pressure_kpa == doctest::Approx(70.0));
}

TEST_CASE("experiment mountain: followed with its own gestures, strict, it completes: the water boils at 90 C; its report holds (Stage 101)") {
	pupil::Pupil p("data/benches/mountain.json", "data/tutorials/mountain.json");
	pupil::follow_through(p, 1800);
	completed(p);
	MESSAGE("it boils at " << p.ui->lab().view().items.front().celsius << " C");
	p.click("report:0");
	p.type("90.3");
	p.click("report:1:0");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
}

TEST_CASE("experiment mountain: played as a person plays it, strict, it completes (Stage 101)") {
	pupil::Pupil p("data/benches/mountain.json", "data/tutorials/mountain.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}
