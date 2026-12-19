// A spirit burner's wick and its fuels (GAME_SPEC §13, The spirit burner; Stage 587): its wick turned up or down on the
// burner's slider (the `valve` command), its burning surface the wick's top and sides, Spalding's rate going as the
// radius of a sphere of that surface; its bottle filled with ethanol, methanol or propan-2-ol, each its own film.
#include "lab/flame.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

std::string bench(const std::string &burner = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30)" + burner + R"(, "at": [10, 12]}]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
}

lab::ItemView lamp(const lab::Lab &l) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == "lamp") {
			return i;
		}
	}
	FAIL("no lamp");
	return lab::ItemView{};
}

// what its bottle and wick hold of its fuel, liquid and vapour, g
double fuel_g(const lab::Lab &l) {
	const lab::ItemView v = lamp(l);
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == v.fuel || s.species == v.fuel + "_vapour" ? s.g : 0.0;
	}
	return g;
}

// its burning over a minute lit, g/s
double burns(lab::Lab &l) {
	must(l, R"({"do": "light", "burner": "lamp"})");
	run(l, 20.0);
	REQUIRE(lamp(l).lit);
	const double before = fuel_g(l);
	run(l, 60.0);
	return (before - fuel_g(l)) / 60.0;
}

} // namespace

TEST_CASE("spirit burner: its wick as it is made burns at Spalding's rate to the bit; turned up it burns faster, down slower, as its surface's sphere (Stage 587)") {
	const lab::flame::Spirit &s = lab::flame::spirit();
	CHECK(lab::flame::wick_share(s, s.wick_mm) == 1.0);
	// (the wick's top and sides, pi r^2 + 2 pi r h, as a sphere's 4 pi R^2: the rate goes as R)
	const double r = s.wick_radius * 1e3;
	for (const double h : { 1.0, 2.5, 7.0, 9.0 }) {
		CHECK(lab::flame::wick_share(s, h) == doctest::Approx(std::sqrt(r * r / 4.0 + r * h / 2.0) / std::sqrt(r * r / 4.0 + r * s.wick_mm / 2.0)).epsilon(1e-12));
	}
	auto made = open(bench());
	const double rate = burns(*made);
	CHECK(rate == doctest::Approx(lab::flame::wick_kg_s(s) * 1000.0).epsilon(1e-3));
	CHECK(lamp(*made).wick_mm == s.wick_mm);
	// a bench that names its wick at the height it is made at burns as one that names none, to the bit
	auto named = open(bench(R"(, "wick_mm": 4.5)"));
	CHECK(burns(*named) == rate);
	auto high = open(bench(R"(, "wick_mm": 9)")), low = open(bench(R"(, "wick_mm": 1)"));
	const double up = burns(*high), down = burns(*low);
	MESSAGE("a minute's burning, g: 1 mm " << down * 60.0 << ", 4.5 mm " << rate * 60.0 << ", 9 mm " << up * 60.0);
	CHECK(up / rate == doctest::Approx(lab::flame::wick_share(s, 9.0)).epsilon(5e-3));
	CHECK(down / rate == doctest::Approx(lab::flame::wick_share(s, 1.0)).epsilon(5e-3));
	CHECK(lamp(*high).burning > lamp(*made).burning); // (its flame drawn taller)
	std::string why;
	CHECK(lab::Lab::open(bench(R"(, "wick_mm": 12)"), why) == nullptr);
}

TEST_CASE("spirit burner: its wick turned on the burner's slider while it burns, the rate follows, and a save keeps the wick (Stage 587)") {
	const lab::flame::Spirit &s = lab::flame::spirit();
	auto l = open(bench());
	const double rate = burns(*l);
	CHECK(lamp(*l).valve == doctest::Approx((s.wick_mm - s.wick_least_mm) / (s.wick_most_mm - s.wick_least_mm)).epsilon(1e-12));
	must(*l, R"({"do": "valve", "burner": "lamp", "to": 1})");
	CHECK(lamp(*l).wick_mm == s.wick_most_mm);
	run(*l, 20.0);
	const double before = fuel_g(*l);
	run(*l, 60.0);
	CHECK((before - fuel_g(*l)) / 60.0 / rate == doctest::Approx(lab::flame::wick_share(s, s.wick_most_mm)).epsilon(5e-3));
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(lamp(*again).wick_mm == s.wick_most_mm);
	run(*l, 5.0);
	run(*again, 5.0);
	CHECK(l->digest() == again->digest());
}
