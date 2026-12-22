// A burner stood in a vessel (GAME_SPEC §6, §7 A flame put out; Stage 783, plumes): any item with an outside profile
// stands in a vessel as a vessel does, and a burner's flame draws the gas it stands in, read at its flame's height:
// carbon dioxide poured into a beaker a lit spirit burner stands in puts it out.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

// a jar (1000 mL) of `co2_mol` of carbon dioxide, a beaker (1000 mL) and a spirit burner beside them
std::unique_ptr<lab::Lab> candle_bench(double co2_mol) {
	std::string why;
	auto lab = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)"
		R"({"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [16, 22], "contents": {"carbon_dioxide": {"mol": )" + std::to_string(co2_mol) + R"(}}},)"
		R"({"id": "catch", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [30, 22]},)"
		R"({"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})", why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	return lab;
}

const lab::ItemView *of(lab::Lab &lab, const char *id) {
	for (const lab::ItemView &v : lab.view().items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

} // namespace

TEST_CASE("a candle: a spirit burner stands in a beaker as a vessel stands in another, and burns on there in air (Stage 783)") {
	auto lab = candle_bench(0.0);
	std::string why;
	REQUIRE_MESSAGE(lab->command(R"({"do": "stand", "item": "lamp", "in": "catch"})", why), why);
	REQUIRE(of(*lab, "lamp") != nullptr);
	CHECK(of(*lab, "lamp")->place == "in");
	CHECK(of(*lab, "lamp")->stands_in == "catch");
	REQUIRE_MESSAGE(lab->command(R"({"do": "light", "burner": "lamp"})", why), why);
	for (int s = 0; s < 60; ++s) {
		REQUIRE(lab->advance(60, why));
	}
	MESSAGE("in the beaker, at 60 s: lit " << of(*lab, "lamp")->lit << ", its zone " << of(*lab, "lamp")->celsius << " C, the beaker's gas " << of(*lab, "catch")->celsius << " C");
	CHECK(of(*lab, "lamp")->lit);
	// taken out, it stands on the bench again
	REQUIRE_MESSAGE(lab->command(R"({"do": "place", "item": "lamp", "at": [44, 22]})", why), why);
	CHECK(of(*lab, "lamp")->place == "bench");
}

TEST_CASE("a candle: carbon dioxide poured into the beaker a lit spirit burner stands in puts it out (Stage 783)") {
	auto lab = candle_bench(0.03);
	std::string why;
	REQUIRE_MESSAGE(lab->command(R"({"do": "stand", "item": "lamp", "in": "catch"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "light", "burner": "lamp"})", why), why);
	for (int s = 0; s < 10; ++s) {
		REQUIRE(lab->advance(60, why));
	}
	REQUIRE(of(*lab, "lamp")->lit);
	REQUIRE_MESSAGE(lab->command(R"({"do": "hold", "item": "jar", "over": "catch"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "jar", "rate": 1.0})", why), why);
	int out_at = -1;
	for (int s = 0; s < 30 && out_at < 0; ++s) {
		REQUIRE(lab->advance(60, why));
		out_at = of(*lab, "lamp")->lit ? -1 : s;
		double co2_catch = 0.0, co2_jar = 0.0, gas_catch = 0.0;
		for (const lab::SubstanceView &sv : of(*lab, "catch")->contents) {
			gas_catch += sv.phase == 'g' ? sv.mol : 0.0;
			co2_catch += sv.phase == 'g' && sv.species == "carbon_dioxide" ? sv.mol : 0.0;
		}
		for (const lab::SubstanceView &sv : of(*lab, "jar")->contents) {
			co2_jar += sv.phase == 'g' && sv.species == "carbon_dioxide" ? sv.mol : 0.0;
		}
		MESSAGE("PROBE " << s << " s: lit " << of(*lab, "lamp")->lit << " zone " << of(*lab, "lamp")->celsius << " C; catch " << of(*lab, "catch")->celsius << " C, CO2 " << co2_catch << " of " << gas_catch << " mol; jar CO2 " << co2_jar);
	}
	MESSAGE("poured: out after " << out_at << " s");
	CHECK(out_at >= 0);
}
