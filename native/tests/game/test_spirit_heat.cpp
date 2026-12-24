// The lab's spirit lamp beside a measured one (docs/TDD_1096_SPIRIT_HEAT_BY_ITS_PLUME.md): 100 g of water over it, its
// temperature, the fuel burnt and the heats of its flame, printed; and the gate on the share of its fuel's heat the water
// takes, its limits set before the change (Stage 1096).
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>

namespace {

std::string heating_bench(const std::string &glassware, int ml, int wall_g) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [10, 12]},
			{"id": "flask", "kind": "vessel", "glassware": ")" + glassware + R"(", "volume_ml": )" + std::to_string(ml) +
			R"(, "wall": "glass", "wall_g": )" + std::to_string(wall_g) + R"(, "at": [16, 7], "contents": {"water": {"g": 100}}}
		]})";
}

lab::ItemView of(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double ethanol_g(const lab::Lab &l) {
	double g = 0.0;
	for (const lab::SubstanceView &s : of(l, "lamp").contents) {
		g += s.species == "ethanol" || s.species == "ethanol_vapour" ? s.g : 0.0;
	}
	return g;
}

// eight minutes of the lab's time, its heats taken each second
void heat(const std::string &name, const std::string &text, double wick) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "flask"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	if (wick > 0.0) {
		REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "lamp", "to": 1})", why), why);
	}
	const double cold = of(*l, "flask").celsius, fuel = ethanol_g(*l);
	double released = 0.0, vessel = 0.0, plume = 0.0;
	double next = 20.0;
	for (int s = 1; s <= 480; ++s) {
		REQUIRE_MESSAGE(l->advance(60, why), why);
		const lab::ItemView lamp = of(*l, "lamp"), flask = of(*l, "flask");
		released += lamp.released_w, vessel += lamp.vessel_w, plume += lamp.plume_w;
		const bool reached = next <= 60.0 && flask.celsius - cold >= next;
		if (reached || s % 30 == 0) {
			MESSAGE(name << std::string(reached ? " REACHED" : "") << " t " << s << " s: water " << flask.celsius << " C (+" << flask.celsius - cold << " K), burnt "
					<< fuel - ethanol_g(*l) << " g; mean W released " << released / s << ", to the vessel " << vessel / s << ", plume " << plume / s);
		}
		next += reached ? 20.0 : 0.0;
	}
	CHECK(of(*l, "flask").celsius > cold);
}

} // namespace

TEST_CASE("spirit burner: 100 g of water over it, its temperature, fuel and heats printed beside a measured lamp's (Stage 1096)") {
	const std::string flask = heating_bench("conical_flask", 250, 110);
	heat("flask, wick as made", flask, 0.0);
	heat("flask, wick up", flask, 1.0);
	heat("beaker, wick up", heating_bench("beaker", 250, 100), 1.0);
}

TEST_CASE("measured: a spirit lamp under 100 g of water in a conical flask puts 0.6 to 1.6 times the Open University's 0.56 of its fuel's heat into the water (Stage 1096)") {
	// (the Open University, OpenSTEM Africa, "Calorimetry: combustion of alcohols", 2019, Appendix 2: 100 mL of water in a
	// conical flask over a spirit burner, +20 K on 0.56 g of ethanol, five trials' mean; docs/DATA_SOURCES.md, "A spirit
	// lamp's heating, measured". The limits set before the lab's number under the change was read)
	constexpr double WATER_G = 100.0, RISE_K = 20.0, THEIR_G = 0.56, WATER_J_G_K = 4.184;
	constexpr double J_PER_G = 1235.5e3 / 46.068; // ethanol's lower heat (its vapour's, the table's)
	const double theirs = WATER_G * WATER_J_G_K * RISE_K / (THEIR_G * J_PER_G);
	CHECK(theirs == doctest::Approx(0.56).epsilon(0.01));
	std::string why;
	auto l = lab::Lab::open(heating_bench("conical_flask", 250, 110), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "flask"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "lamp", "to": 1})", why), why);
	const double cold = of(*l, "flask").celsius, fuel = ethanol_g(*l);
	int s = 0;
	for (; s < 600 && of(*l, "flask").celsius - cold < RISE_K; ++s) {
		REQUIRE_MESSAGE(l->advance(60, why), why);
		REQUIRE(!l->failed());
	}
	const double rose = of(*l, "flask").celsius - cold, burnt = fuel - ethanol_g(*l);
	const double share = WATER_G * WATER_J_G_K * rose / (burnt * J_PER_G);
	MESSAGE("+" << rose << " K in " << s << " s on " << burnt << " g: " << share << " of its heat into the water (theirs " << theirs << ")");
	CHECK(rose >= RISE_K);
	CHECK(share >= 0.6 * 0.56);
	CHECK(share <= 1.6 * 0.56);
}
