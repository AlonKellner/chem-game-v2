// Boiling over (GAME_SPEC §11 Boiling over, Stage 768; T-MISHAP-2): a boiling liquid swells with its own vapour (Zuber
// and Findlay's drift flux), and what that lifts past its brim runs over it; warned of before it boils, as it nears its
// brim, and when it boils over.
#include "lab/bubbles.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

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
lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}
bool said(const lab::Lab &l, const std::string &item, const std::string &part, lab::Notice::Level level) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.item == item && n.level == level && n.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}
// a vessel of hot water on a burner at its full valve
std::string on_flame(const std::string &glassware, double ml, double water_g) {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "it", "at": [8, 7], "kind": "vessel", "volume_ml": )" + std::to_string(ml) + R"(, "wall": "glass", "glassware": ")" + glassware +
		R"(", "wall_g": 25, "celsius": 60, "contents": {"water": {"g": )" + std::to_string(water_g) + R"(}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
}

} // namespace

TEST_CASE("measured: a boiling liquid's vapour share is Zuber and Findlay's drift flux, its drift Harmathy's or a slug's (Stage 768)") {
	using lab::bubbles::vapour_share;
	// water at 100 C: Harmathy's bubbly drift 1.53 (g sigma drho / rho_l^2)^(1/4), 0.240 m/s; a little vapour's share j / v
	const double j = 1e-4;
	CHECK(j / vapour_share(j, 0.01, 100.0) == doctest::Approx(1.2 * j + 0.240).epsilon(0.005));
	// a slug's in a wide bore, 0.35 sqrt(g D): 0.347 m/s in 100 mm, the faster
	CHECK(j / vapour_share(j, 0.1, 100.0) == doctest::Approx(1.2 * j + 0.35 * std::sqrt(9.80665 * 0.1)).epsilon(1e-6));
	// much vapour: its share tends to 1 / C0
	CHECK(vapour_share(1e3, 0.02, 100.0) == doctest::Approx(1.0 / 1.2).epsilon(1e-3));
	CHECK(vapour_share(0.0, 0.02, 100.0) == 0.0);
}

TEST_CASE("boilover: a test tube two thirds full of water boiled on a full flame is warned of, then boils over down its outside; all conserved (Stage 768)") {
	auto l = open(on_flame("test_tube", 18, 12));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double over_s = -1.0, most_swell = 0.0;
	for (int s = 1; s <= 240 && over_s < 0.0; s += 1) {
		REQUIRE(l->advance(30, why));
		most_swell = std::max(most_swell, item(*l, "it").swell_ml);
		if (said(*l, "it", "boiled over", lab::Notice::Danger)) {
			over_s = 0.5 * s;
		}
	}
	CHECK(said(*l, "it", "boils over once it boils", lab::Notice::Warning));
	REQUIRE(over_s > 0.0);
	// (what is left is read a second after the overflow is said: at that moment itself the level falls 1 mL each half
	// second, and the reading was of the moment, not of what boils over; the user's choice, 2026-12-24, question 1235)
	REQUIRE(l->advance(60, why));
	const lab::ItemView v = item(*l, "it");
	MESSAGE("boiled over at " << over_s << " s, its swell at most " << most_swell << " mL, held " << v.liquid_ml << " mL a second later");
	CHECK(v.liquid_ml < 12.0);
	CHECK(l->view().conserved);
}

TEST_CASE("boilover: a 250 mL beaker of water to its mark boiled on a full flame swells a little and never boils over, warned of nothing (Stage 768)") {
	auto l = open(on_flame("beaker", 250, 200));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double most_swell = 0.0;
	for (int s = 1; s <= 60; ++s) {
		REQUIRE(l->advance(60, why));
		most_swell = std::max(most_swell, item(*l, "it").swell_ml);
	}
	MESSAGE("its swell at most " << most_swell << " mL");
	CHECK(most_swell > 0.0);
	CHECK(most_swell < 50.0); // (about a centimetre over its 200 mL, under its brim's 4 cm)
	CHECK(!said(*l, "it", "boiled over", lab::Notice::Danger));
	CHECK(!said(*l, "it", "boils over", lab::Notice::Warning));
	CHECK(!said(*l, "it", "from its brim", lab::Notice::Warning));
}

TEST_CASE("boilover: a boiling tube saved and loaded swells as the one not saved, and goes on as it (Stage 768)") {
	auto l = open(on_flame("test_tube", 18, 8));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double swell = 0.0;
	for (int s = 0; s < 120 && !(swell > 0.0); ++s) {
		REQUIRE(l->advance(30, why));
		swell = item(*l, "it").swell_ml;
	}
	REQUIRE(swell > 0.0);
	auto back = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(back != nullptr, why);
	CHECK(item(*back, "it").swell_ml == swell);
	REQUIRE(l->advance(60 * 5, why));
	REQUIRE(back->advance(60 * 5, why));
	CHECK(item(*back, "it").liquid_ml == item(*l, "it").liquid_ml);
	CHECK(item(*back, "it").swell_ml == item(*l, "it").swell_ml);
}
