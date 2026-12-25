// A gas's layer (GAME_SPEC §6 Gas layers, Stage 753; plumes P3): a vessel's gas one cell with a profile by height, a
// heavy gas pooled on its floor and a light one under its top, read at its mouth's height by its exchange.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

// a bench of a jar (250 mL) holding `jar` and a beaker (1000 mL) beside it holding `beaker`
std::unique_ptr<lab::Lab> bench(const std::string &jar, const std::string &beaker) {
	std::string why;
	auto lab = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 22], "contents": {)" + jar + R"(}}, {"id": "catch", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [30, 22], "contents": {)" + beaker + R"(}}]})", why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	return lab;
}

double gas_in(lab::Lab &lab, const char *item, const char *species) {
	for (const lab::ItemView &v : lab.view().items) {
		if (v.id != item) {
			continue;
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

TEST_CASE("a gas's layer: carbon dioxide poured from a jar lands in the beaker under it and lies there, kept as it would be by a beaker's walls (Stage 753)") {
	auto lab = bench(R"("carbon_dioxide": {"mol": 0.008})", "");
	std::string why;
	REQUIRE_MESSAGE(lab->advance(120, why), why); // (what the jar's gas put in over the room's pressure let out first)
	const double before = gas_in(*lab, "jar", "carbon_dioxide");
	REQUIRE_MESSAGE(lab->command(R"({"do": "hold", "item": "jar", "over": "catch"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "jar", "rate": 1.0})", why), why);
	REQUIRE_MESSAGE(lab->advance(600, why), why);
	const double poured = before - gas_in(*lab, "jar", "carbon_dioxide"), caught = gas_in(*lab, "catch", "carbon_dioxide");
	REQUIRE_MESSAGE(lab->command(R"({"do": "unpour", "item": "jar"})", why), why);
	REQUIRE_MESSAGE(lab->advance(1800, why), why);
	const double kept = gas_in(*lab, "catch", "carbon_dioxide");
	MESSAGE("carbon dioxide: " << before << " mol in the jar, " << poured << " poured in 10 s, " << caught << " in the beaker; " << kept << " there 30 s after");
	CHECK(poured > 0.5 * before);
	CHECK(caught > 0.8 * poured);
	CHECK(kept > 0.8 * caught);
}

TEST_CASE("a gas's layer: a heavy gas in a beaker leaves its mouth slower than the same gas mixed, a light one faster (Stage 753)") {
	// (the jar alone; a dry beaker with a few per cent of the gas: in a layer at its floor or its top)
	for (const char *gas : { "carbon_dioxide", "hydrogen" }) {
		auto lab = bench(std::string(R"(")") + gas + R"(": {"mol": 0.001})", "");
		std::string why;
		const double at0 = gas_in(*lab, "jar", gas);
		REQUIRE_MESSAGE(lab->advance(600, why), why);
		const double left = gas_in(*lab, "jar", gas);
		MESSAGE(std::string(gas) << ": " << at0 << " mol, " << left << " after 10 s");
		if (std::string(gas) == "carbon_dioxide") {
			CHECK(left > 0.9 * at0);
		} else {
			CHECK(left < 0.2 * at0);
		}
	}
}

TEST_CASE("a gas's layer: a lab saved with a layer lying, loaded, goes on as the one not saved, digest for digest (Stage 753)") {
	// (what lies as the layer, its age and what was seen are its state; its gases, heights and mixing were set by the lab
	// only where they moved past what it reads, so as held, not as made again: a load that dropped either drifted)
	auto lab = bench(R"("carbon_dioxide": {"mol": 0.008})", "");
	std::string why;
	REQUIRE_MESSAGE(lab->advance(120, why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "hold", "item": "jar", "over": "catch"})", why), why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "pour", "from": "jar", "rate": 1.0})", why), why);
	REQUIRE_MESSAGE(lab->advance(120, why), why);
	const std::string saved = lab->save();
	CHECK(saved.find("\"gas_layer\"") != std::string::npos); // (a layer lies: the case is the one meant)
	auto loaded = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->save() == saved);
	CHECK(loaded->digest() == lab->digest());
	for (const char *command : { R"({"do": "unpour", "item": "jar"})", "" }) {
		for (lab::Lab *l : { lab.get(), loaded.get() }) {
			if (*command != '\0') {
				REQUIRE_MESSAGE(l->command(command, why), why);
			}
			REQUIRE_MESSAGE(l->advance(300, why), why);
		}
		CHECK(loaded->digest() == lab->digest());
	}
}
