// The inspector's unknowns (Stage 230, GAME_SPEC §13.11; §18 D14; the redesign's T-ED-4): a range and alternatives
// authored, what a seed rolls of them shown as the lab holds it, the bench's own values, and the bench as a student
// opens it.
#include "lab/lab.hpp"
#include "lab/unknowns.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

json salt_bench(const json &grams, uint64_t seed) {
	return json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "seed", seed },
		{ "items", json::array({ { { "id", "b" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 30 }, { "at", { 20, 18 } },
				{ "contents", { { "sodium_chloride", { { "g", grams } } } } } } }) } };
}

double salt_g(const lab::Lab &l) {
	for (const lab::ItemView &v : l.view().items) {
		for (const lab::SubstanceView &s : v.contents) {
			if (v.id == "b" && s.species == "sodium_chloride") {
				return s.g;
			}
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("unknowns: a range is rolled within its low and high as the lab holds it, a value is itself; alternatives are picked among all; another seed is a fixed sequence (Stage 230)") {
	CHECK(lab::rolled(json(2.5), 7, "b:x") == 2.5);
	std::set<size_t> picked;
	uint64_t seed = 12;
	for (int i = 0; i < 40; ++i) {
		const double r = lab::rolled(json::array({ 1.0, 2.0 }), seed, "b:sodium_chloride");
		CHECK(r >= 1.0);
		CHECK(r <= 2.0);
		std::string why;
		auto l = lab::Lab::open(salt_bench(json::array({ 1.0, 2.0 }), seed).dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		CHECK(salt_g(*l) == doctest::Approx(r).epsilon(1e-9));
		picked.insert(lab::rolled_pick(4, seed, "unknown"));
		const uint64_t next = lab::next_seed(seed);
		CHECK(next != seed);
		CHECK(next > 0);
		CHECK(next < (uint64_t{ 1 } << 31));
		seed = next;
	}
	CHECK(picked.size() == 4);
	CHECK(lab::next_seed(12) == 1243610366); // (the sequence fixed: a play rolls the seeds a test reads)
	CHECK(lab::next_seed(1243610366) == 2141601290);
}
