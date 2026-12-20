// Molten metals on the bench (GAME_SPEC §8 "A substance's phases"; Stage 582, docs/TDD_582_MOLTEN.md): lead, zinc and
// aluminium shot in a porcelain crucible over a burner melt to a liquid of their own, and freeze again off the heat, every
// invariant held at every step (the lab checks them all).
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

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

TEST_CASE("molten: lead, zinc and aluminium shot in a crucible over a burner melt at their points, all of it liquid; off the heat they freeze again, all of it solid (Stages 582, 589)") {
	struct Metal {
		const char *id;
		double melts; // C
	};
	// (Stage 589) aluminium's 660 C too: its bed takes the heat of the crucible's red-hot floor and of the wall beside it
	// through its grains' own conduction (a metal's, measured), and the wall over it radiates to it (Stage 582: some 470 C,
	// a bed of shot in its gas alone, against the floor alone)
	for (const Metal m : { Metal{ "lead", 327.462 }, Metal{ "zinc", 419.527 }, Metal{ "aluminium", 660.323 } }) {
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

TEST_CASE("walls: a crucible's lid keeps in what its contents radiate out of its mouth: a bed of magnesium oxide under it comes hotter (Stage 589)") {
	// the magnesium experiment's lid, its bore open: what of the contents' top sees the room through the mouth is what of the
	// mouth the bore leaves open, the rest given back. An oxide's top radiates as a non-metal does (0.9); a metal's hardly
	const auto heated = [](bool lid) {
		std::string why;
		auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
			"items": [
				{"id": "crucible", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [12, 7],
					"contents": {"magnesium_oxide": {"g": 5}}},
				{"id": "lid", "kind": "stopper", "lid_mm": 52, "bore_mm": 10, "bore_length_mm": 3, "wall": "porcelain", "wall_g": 8, "hold_n": 0.08, "at": [18, 13]},
				{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
		REQUIRE_MESSAGE(l != nullptr, why);
		if (lid) {
			must(*l, R"({"do": "attach", "item": "lid", "to": "crucible"})");
		}
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
		must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
		run(*l, 1200.0);
		for (const lab::ItemView &i : l->view().items) {
			if (i.id == "crucible") {
				return i.celsius;
			}
		}
		return 0.0;
	};
	const double open_c = heated(false), lid_c = heated(true);
	MESSAGE("magnesium oxide over the burner 20 minutes: lid off " << open_c << " C, lid on " << lid_c << " C");
	CHECK(lid_c > open_c + 10.0);
}
