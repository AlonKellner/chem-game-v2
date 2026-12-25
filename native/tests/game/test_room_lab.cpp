// The room's pressure in the lab (GAME_SPEC §6, The room's pressure; §13.7; Stage 101): a bench's `room.kpa`, an open
// vessel standing at it, saved and loaded; the experiment `mountain`.
#include "lab/bubbles.hpp"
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
	// (the table's 89.95: Stage 101's core test; Stage 514: 89.98, where the reservoir's heat held it at 90.27; Stage 1042:
	// 89.53, 0.3 K under the table's 89.83 as it stood under its 90.27, steam a real gas whose residual is taken at one bar,
	// not 70 kPa's: T-GEN-13a)
	CHECK(boils == doctest::Approx(89.5).epsilon(3e-3));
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
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment mountain: played as a person plays it, strict, it completes (Stage 101)") {
	pupil::Pupil p("data/benches/mountain.json", "data/tutorials/mountain.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}

namespace {

const char *JAR = R"({"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [2, 2]})";
const char *WARM = R"({"id": "beaker", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 25, "at": [14, 7], "celsius": 40, "contents": {"water": {"g": 30.0}}})";

} // namespace

TEST_CASE("bell jar: its stopcock open, its pump cannot draw it down; shut, the pump draws it to a few kPa in 20 s as a displacement pump does; pumped, it is not lifted; let air in, it comes back to the room's; saved pumping and loaded, the same lab; every invariant on every step (Stage 101)") {
	auto l = open(bench("", std::string(JAR) + ", " + WARM));
	l->set_checking(true);
	ItemView jar = item(*l, "jar");
	CHECK(jar.chamber);
	CHECK(jar.sealed); // (its stopcock a conduit: the jar a node of the closure, at the room's while it is open)
	CHECK_FALSE(jar.screwed);
	ok(*l, R"({"do":"pump","item":"jar","on":true})");
	ok(*l, R"({"do":"wait","seconds":5})");
	const double open_kpa = item(*l, "jar").pressure_kpa;
	MESSAGE("pumped with its stopcock open: " << open_kpa << " kPa");
	CHECK(open_kpa > 90.0);
	ok(*l, R"({"do":"cap","item":"jar","to":0})");
	ok(*l, R"({"do":"wait","seconds":20})");
	jar = item(*l, "jar");
	MESSAGE("shut and pumped 20 s: " << jar.pressure_kpa << " kPa");
	CHECK(jar.pumping);
	CHECK(jar.pressure_kpa < 10.0);
	CHECK(jar.pressure_kpa > 0.5);
	std::string why;
	CHECK_FALSE(l->command(R"({"do":"stand","item":"beaker","in":"jar"})", why));
	CHECK(why.find("holds") != std::string::npos);
	const std::string saved = l->save();
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do":"wait","seconds":5})");
	ok(*again, R"({"do":"wait","seconds":5})");
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "jar").pumping);
	ok(*l, R"({"do":"pump","item":"jar","on":false})");
	ok(*l, R"({"do":"cap","item":"jar","to":1})");
	ok(*l, R"({"do":"wait","seconds":30})");
	MESSAGE("let air in 30 s: " << item(*l, "jar").pressure_kpa << " kPa");
	CHECK(item(*l, "jar").pressure_kpa == doctest::Approx(101.325).epsilon(1e-3));
	ok(*l, R"({"do":"stand","item":"beaker","in":"jar"})");
	CHECK_FALSE(l->failed());
	CHECK(l->view().conserved);
}

TEST_CASE("bell jar: a beaker of 30 g of water at 40 C stood under it, the jar shut and pumped down, boils away at its steam's pressure, cooling as it boils (a gram of it gone, 17 C cooler: its latent heat its own); let air in and taken out, it is open to the room again (Stage 101)") {
	auto l = open(bench("", std::string(JAR) + ", " + WARM));
	l->set_checking(true);
	ok(*l, R"({"do":"stand","item":"beaker","in":"jar"})");
	CHECK(item(*l, "beaker").sealed); // (its mouth in the jar's air: sealed with it)
	ok(*l, R"({"do":"cap","item":"jar","to":0})");
	ok(*l, R"({"do":"pump","item":"jar","on":true})");
	const auto water_g = [&] {
		double g = 0.0;
		for (const lab::SubstanceView &s : item(*l, "beaker").contents) {
			g += s.species == "water" && s.phase == 'l' ? s.g : 0.0;
		}
		return g;
	};
	const double before = water_g();
	ok(*l, R"({"do":"wait","seconds":60})");
	const ItemView beaker = item(*l, "beaker"), jar = item(*l, "jar");
	const double steam_kpa = 0.6112 * std::exp(17.62 * beaker.celsius / (243.12 + beaker.celsius)); // (Magnus, WMO: within 0.5 % from 0 to 50 C)
	MESSAGE("after 60 s the water at " << beaker.celsius << " C, the jar at " << jar.pressure_kpa << " kPa, the water's steam " << steam_kpa << " kPa");
	const double gone = before - water_g(), latent = gone * 2420.0 / ((before - gone) * 4.18 + 25.0 * 0.75); // (its glass's 25 g with it)
	MESSAGE(gone << " g of it boiled away: its latent heat, as its own and its glass's, " << latent << " K");
	CHECK(gone > 0.5);
	CHECK(beaker.celsius < 40.0 - 10.0); // (it cools, boiling)
	CHECK(40.0 - beaker.celsius == doctest::Approx(latent).epsilon(0.25)); // (what warmed it from the jar's glass and air besides)
	CHECK(jar.pressure_kpa == doctest::Approx(steam_kpa).epsilon(0.25));
	ok(*l, R"({"do":"pump","item":"jar","on":false})");
	ok(*l, R"({"do":"cap","item":"jar","to":1})");
	ok(*l, R"({"do":"wait","seconds":30})");
	ok(*l, R"({"do":"place","item":"beaker","at":[14, 7]})");
	CHECK_FALSE(item(*l, "beaker").sealed);
	CHECK_FALSE(l->failed());
	CHECK(l->view().conserved);
}

TEST_CASE("bell jar: pumped down with warm water boiling under it, the guide's steps are not held short by the gas it lets out or takes in: 20 s of it in under 2000 steps (4077 when that flow work was hidden heat to the guide) (Stage 101)") {
	auto l = open(bench("", std::string(JAR) + ", " + WARM));
	ok(*l, R"({"do":"stand","item":"beaker","in":"jar"})");
	ok(*l, R"({"do":"cap","item":"jar","to":0})");
	ok(*l, R"({"do":"pump","item":"jar","on":true})");
	ok(*l, R"({"do":"wait","seconds":2})");
	const int64_t before = l->step();
	ok(*l, R"({"do":"wait","seconds":20})");
	const int64_t steps = l->step() - before;
	MESSAGE("20 s pumped in " << steps << " steps; the jar at " << item(*l, "jar").pressure_kpa << " kPa");
	CHECK(steps < 2000);
	CHECK_FALSE(l->failed());
}

TEST_CASE("experiment bell_jar: followed with its own gestures, strict, it completes: the water boils under the pumped jar and cools; its report holds, read from the screen (Stage 101)") {
	pupil::Pupil p("data/benches/bell_jar.json", "data/tutorials/bell_jar.json");
	pupil::follow_through(p, 1800);
	completed(p);
	ItemView beaker, jar;
	for (const ItemView &v : p.ui->lab().view().items) {
		(v.id == "beaker" ? beaker : v.id == "jar" ? jar : beaker) = v.id == "beaker" || v.id == "jar" ? v : beaker;
	}
	MESSAGE("the water at " << beaker.celsius << " C, the jar at " << jar.pressure_kpa << " kPa");
	CHECK(beaker.celsius < 30.0);
	CHECK(jar.pressure_kpa < 5.0);
	char typed[32];
	p.click("report:0");
	std::snprintf(typed, sizeof typed, "%.1f", beaker.celsius);
	p.type(typed);
	p.click("report:1");
	std::snprintf(typed, sizeof typed, "%.2f", jar.pressure_kpa);
	p.type(typed);
	p.click("report:2:0");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment bell_jar: played as a person plays it, strict, it completes (Stage 101)") {
	pupil::Pupil p("data/benches/bell_jar.json", "data/tutorials/bell_jar.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}
