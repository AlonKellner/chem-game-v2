// A mouth turned from upright (GAME_SPEC §6, Stage 721; plumes P2): the gas a vessel tipped pours out over its lip, the
// room's air in over the other, by buoyancy (lab/walls.hpp's exchange_flow_turned).
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

namespace {

constexpr double PI = 3.14159265358979323846, G = 9.80665;

// the orifice's exchange over an opening's height by sum: each strip at z from its middle passes its width there at
// Cd (2 g' |z|)^1/2, each side's fluid through its own half (one way's half of the whole)
template <class Width>
double orifice_sum(double half_height, double reduced, Width width) {
	const int n = 200000;
	double q = 0.0;
	for (int i = 0; i < n; ++i) {
		const double z = (i + 0.5) / n * half_height;
		q += width(z) * 0.61 * std::sqrt(2.0 * reduced * z) * half_height / n;
	}
	return q;
}

} // namespace

TEST_CASE("measured: a mouth on its side exchanges as Linden's doorway, each fluid through its half at the orifice's speed (Stage 721)") {
	const double rho_in = 1.84, rho_room = 1.20, reduced = G * (rho_in - rho_room) / (0.5 * (rho_in + rho_room));
	// Linden 1999 (Annu. Rev. Fluid Mech. 31, 201), a rectangular opening W wide, H high: Q = (Cd / 3) W H (g' H)^1/2, the
	// same sum over its height
	const double w = 0.8, h = 2.0;
	CHECK(orifice_sum(0.5 * h, reduced, [&](double) { return w; }) == doctest::Approx(0.61 / 3.0 * w * h * std::sqrt(reduced * h)).epsilon(1e-4));
	// a round mouth on its side: its sum, the closed form
	const double a = 0.033;
	const double sum = orifice_sum(a, reduced, [&](double z) { return 2.0 * std::sqrt(std::max(a * a - z * z, 0.0)); });
	CHECK(lab::walls::exchange_flow_turned(2.0 * a, 0.0, rho_in, rho_room, 0.5 * PI) == doctest::Approx(sum).epsilon(1e-3));
}

TEST_CASE("a mouth turned: upright as before bit for bit, upside down its sides swapped, a heavy gas poured the more the further it is tipped, and no step as it turns (Stage 721)") {
	const double w = 0.066, heavy = 1.84, light = 0.80, room = 1.20;
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, light, room, 0.0) == lab::walls::exchange_flow(w, 0.0, light, room));
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, heavy, room, 0.0) == 0.0); // (a heavy gas upright: it stays)
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, heavy, room, PI) == doctest::Approx(lab::walls::exchange_flow(w, 0.0, room, heavy)));
	CHECK(lab::walls::exchange_flow_turned(w, 0.0, light, room, PI) < 1e-9); // (a light gas upside down: kept)
	double last = 0.0, step = 0.0, most = 0.0;
	for (int i = 0; i <= 1800; ++i) {
		const double q = lab::walls::exchange_flow_turned(w, 0.0, heavy, room, PI * i / 1800.0);
		if (i > 0) {
			step = std::max(step, std::abs(q - last));
		}
		most = std::max(most, q);
		if (i > 0 && i <= 900) {
			CHECK(q >= last * (1.0 - 1e-12)); // (the further tipped, to its side, the more)
		}
		last = q;
	}
	CHECK(step < 0.05 * most);
}

#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

// a 250 mL beaker holding `contents` (at `celsius`), and another to hold it over; its gas's moles of `species` after
// `seconds`, held tipped at `rate` (0: upright); `celsius_after`: its temperature then
double left_after(const std::string &contents, const char *species, double seconds, double rate, double celsius = 20.0, double *celsius_after = nullptr) {
	std::string why;
	auto lab = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 22], "celsius": )" + std::to_string(celsius) + R"(, "contents": {)" + contents + R"(}}, {"id": "catch", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [30, 22]}]})", why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	if (rate > 0.0) {
		REQUIRE_MESSAGE(lab->command(R"({"do": "hold", "item": "jar", "over": "catch"})", why), why);
		REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "jar", "rate": )" + std::to_string(rate) + "}", why), why);
	}
	REQUIRE_MESSAGE(lab->advance(static_cast<int64_t>(seconds * 60.0), why), why);
	for (const lab::ItemView &v : lab->view().items) {
		if (v.id != "jar") {
			continue;
		}
		if (celsius_after != nullptr) {
			*celsius_after = v.celsius;
		}
		for (const lab::SubstanceView &s : v.contents) {
			if (s.species == species && s.phase == 'g') {
				return s.mol;
			}
		}
	}
	return 0.0;
}

} // namespace

TEST_CASE("a vessel's gas by buoyancy: carbon dioxide kept upright and poured out tipped, hydrogen over water gone as from a dry beaker, the water's own vapour held as before (the user, 2026-12-22) (Stage 721)") {
	const double co2_up = left_after(R"("carbon_dioxide": {"mol": 0.008})", "carbon_dioxide", 5.0, 0.0);
	const double co2_tipped = left_after(R"("carbon_dioxide": {"mol": 0.008})", "carbon_dioxide", 5.0, 1.0);
	const double co2_up_later = left_after(R"("carbon_dioxide": {"mol": 0.008})", "carbon_dioxide", 30.0, 0.0);
	// the first seconds let out what the gas put in over the room's pressure; after that a heavy gas upright stays
	MESSAGE("carbon dioxide after 5 s: upright " << co2_up << " mol (" << co2_up_later << " after 30 s), tipped " << co2_tipped << " mol");
	CHECK(co2_up_later > 0.9 * co2_up);
	CHECK(co2_tipped < 0.5 * co2_up);
	const double h2_dry = left_after(R"("hydrogen": {"mol": 0.008})", "hydrogen", 5.0, 0.0);
	const double h2_wet = left_after(R"("water": {"g": 5}, "hydrogen": {"mol": 0.008})", "hydrogen", 5.0, 0.0);
	MESSAGE("hydrogen after 5 s: dry " << h2_dry << " mol, over water " << h2_wet << " mol");
	CHECK(h2_wet < 0.002);
	const double steam_still = left_after(R"("water": {"g": 5})", "steam", 30.0, 0.0);
	const double steam_with = left_after(R"("water": {"g": 5}, "hydrogen": {"mol": 0.008})", "steam", 30.0, 0.0);
	MESSAGE("steam after 30 s: alone " << steam_still << " mol, with hydrogen gone " << steam_with << " mol");
	CHECK(steam_with == doctest::Approx(steam_still).epsilon(0.1));
}

TEST_CASE("a hot wet vessel's air is not swapped for the room's by a trace of another gas: only its own gases beyond the room's air cross by buoyancy (Stage 721)") {
	// (the first form of the narrowed rule let every species but the vapours cross at the exchange a trace of carbon
	// dioxide drove, by the root of its weight: a heated beaker's whole air swapped, copper_cycle's beaker 18 C colder)
	double plain = 0.0, traced = 0.0;
	(void)left_after(R"("water": {"g": 50})", "steam", 60.0, 0.0, 80.0, &plain);
	const double co2 = left_after(R"("water": {"g": 50}, "carbon_dioxide": {"mol": 0.0002})", "carbon_dioxide", 60.0, 0.0, 80.0, &traced);
	MESSAGE("a beaker of water at 80 C after 60 s: " << plain << " C alone, " << traced << " C with a trace of carbon dioxide (" << co2 << " mol of it left)");
	CHECK(std::abs(traced - plain) < 0.2);
}
