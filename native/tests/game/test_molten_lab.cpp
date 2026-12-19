// Molten metals on the bench (GAME_SPEC §8 "A substance's phases"; Stage 582, docs/TDD_582_MOLTEN.md): lead, zinc and
// aluminium shot in a porcelain crucible over a burner melt to a liquid of their own, and freeze again off the heat, every
// invariant held at every step (the lab checks them all).
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

// 5 g of a metal in the magnesium experiment's crucible (shot some 1.5 mm across, or a melt), its burner beside it
std::unique_ptr<lab::Lab> open(const std::string &species, double celsius = 20.0) {
	const std::string grains = species.rfind("molten_", 0) == 0 ? "" : R"(, "particles": 300)";
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "crucible", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [12, 7], "celsius": )" +
			std::to_string(celsius) + R"(, "contents": {")" + species + R"(": {"g": 5)" + grains + R"(}}},
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}
		]})";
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

struct Held {
	double celsius = 0.0, solid = 0.0, liquid = 0.0; // g
};
Held held(const lab::Lab &l, const std::string &metal) {
	Held h;
	for (const lab::ItemView &i : l.view().items) {
		if (i.id != "crucible") {
			continue;
		}
		h.celsius = i.celsius;
		for (const lab::SubstanceView &s : i.contents) {
			h.solid += s.species == metal ? s.g : 0.0;
			h.liquid += s.species == "molten_" + metal ? s.g : 0.0;
		}
	}
	return h;
}

} // namespace

TEST_CASE("molten: lead and zinc shot in a crucible over a burner melt at their points, all of it liquid; off the heat they freeze again, all of it solid (Stage 582)") {
	struct Metal {
		const char *id;
		double melts; // C
	};
	// (aluminium's 660 C is past what a bed of shot comes to on the crucible's red-hot floor, some 470 C: what lies in a
	// vessel takes its walls' heat by contact alone, not by their radiation; docs/TDD_582_MOLTEN.md "Open")
	for (const Metal m : { Metal{ "lead", 327.462 }, Metal{ "zinc", 419.527 } }) {
		INFO(std::string(m.id));
		auto l = open(m.id);
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
		must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
		// heated: solid until its point, held there while it melts, then liquid and hotter
		double first = -1.0, hottest_solid = -1e9;
		for (int k = 0; k < 120 && first < 0.0; ++k) {
			run(*l, 10.0);
			const Held h = held(*l, m.id);
			if (h.solid > 0.01) {
				hottest_solid = std::max(hottest_solid, h.celsius);
			}
			if (h.liquid > 0.0 && first < 0.0 && h.liquid >= 4.99) {
				first = 10.0 * (k + 1);
			}
		}
		REQUIRE_MESSAGE(first > 0.0, m.id << " never all molten in 20 minutes: " << held(*l, m.id).celsius << " C, " << held(*l, m.id).liquid << " g molten");
		const Held hot = held(*l, m.id);
		MESSAGE(std::string(m.id) << ": all molten by " << first << " s, at " << hot.celsius << " C; solid seen up to " << hottest_solid << " C");
		CHECK(hot.liquid + hot.solid == doctest::Approx(5.0).epsilon(1e-9));
		CHECK(hottest_solid < m.melts + 2.0); // (no solid well past its point: it melts as the heat reaches it)
		CHECK(hot.celsius > m.melts);
		// off the heat: it freezes again, all of it
		must(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
		double solid_at = -1.0;
		for (int k = 0; k < 180 && solid_at < 0.0; ++k) {
			run(*l, 10.0);
			if (held(*l, m.id).solid >= 4.99) {
				solid_at = 10.0 * (k + 1);
			}
		}
		REQUIRE_MESSAGE(solid_at > 0.0, m.id << " never all solid in 30 minutes off the heat");
		const Held cold = held(*l, m.id);
		MESSAGE(std::string(m.id) << ": all solid " << solid_at << " s off the heat, at " << cold.celsius << " C");
		CHECK(cold.celsius < m.melts);
		CHECK(cold.liquid + cold.solid == doctest::Approx(5.0).epsilon(1e-9));
	}
}

TEST_CASE("molten: aluminium poured molten into a crucible at 700 C freezes at its point as it cools, all of it solid, its heat of fusion holding it there (Stage 582)") {
	auto l = open("molten_aluminium", 700.0);
	double solid_at = -1.0, held_at = 0.0;
	for (int k = 0; k < 180 && solid_at < 0.0; ++k) {
		run(*l, 10.0);
		const Held h = held(*l, "aluminium");
		if (h.solid > 0.5 && h.solid < 4.5) {
			held_at = h.celsius; // (half frozen: at its point, the heat of freezing holding it)
		}
		if (h.solid >= 4.99) {
			solid_at = 10.0 * (k + 1);
		}
	}
	REQUIRE_MESSAGE(solid_at > 0.0, "never all solid in 30 minutes: " << held(*l, "aluminium").celsius << " C");
	const Held cold = held(*l, "aluminium");
	MESSAGE("aluminium: all solid by " << solid_at << " s, at " << cold.celsius << " C; while freezing " << held_at << " C");
	CHECK(held_at == doctest::Approx(660.323).scale(0.0).epsilon(0.01));
	CHECK(cold.celsius < 660.323);
	CHECK(cold.liquid + cold.solid == doctest::Approx(5.0).epsilon(1e-9));
}

TEST_CASE("molten: a lump of a metal under boiling water stays solid, none of it going into the water as a melt (Stage 582)") {
	// (with no pair a molten metal and water mixed ideally, and 30 g of aluminium in water at 80 C went into it as a melt in
	// ten seconds: specific_heat's lump; with mercury's pairs a trace of melt went into the water)
	for (const char *metal : { "aluminium", "lead", "zinc" }) {
		INFO(std::string(metal));
		std::string why;
		auto l = lab::Lab::open(std::string(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
			"items": [{"id": "crucible", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 99, "at": [37, 23],
				"contents": {"water": {"g": 150}, ")") + metal + R"(": {"g": 30, "particles": 1}}}]})",
				why);
		REQUIRE_MESSAGE(l != nullptr, why);
		run(*l, 120.0);
		const Held h = held(*l, metal);
		CHECK(h.liquid == 0.0);
		CHECK(h.solid == doctest::Approx(30.0).epsilon(1e-9));
	}
}
