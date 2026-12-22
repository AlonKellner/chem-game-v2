// Sand (Stage 727, GAME_SPEC §20 sand_inert): pure quartz, a second SiO2 solid beside the glass wall, inert in water,
// acid and base, lying on its vessel's floor
#include <doctest/doctest.h>
#include "lab/lab.hpp"
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
double grams(const lab::ItemView &v, const std::string &species) {
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == species ? s.g : 0.0;
	}
	return g;
}

} // namespace

TEST_CASE("sand: quartz lies on its floor and stays as it was in water, in hydrochloric acid and in sodium hydroxide, an hour long (Stage 727)") {
	const auto beaker = [](const char *id, int x, json contents) {
		contents["quartz"] = { { "g", 20 }, { "sizes", json::array({ { { "um", 300 }, { "share", 1 } } }) } };
		return json{ { "id", id }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 40 }, { "celsius", 25 }, { "at", { x, 4 } }, { "contents", contents } };
	};
	auto l = open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 25 }, { "air_mol", 1000 } } },
		{ "items", { beaker("water", 4, json{ { "water", { { "g", 100 } } } }),
				beaker("acid", 10, json{ { "water", { { "g", 100 } } }, { "hydrochloric_acid_aq", { { "mol", 0.1 } } } }),
				beaker("base", 16, json{ { "water", { { "g", 100 } } }, { "sodium_hydroxide_aq", { { "mol", 0.1 } } } }) } } }
					.dump());
	const double put = grams(item(*l, "water"), "quartz"); // (20 g, to the quantum)
	CHECK(put == doctest::Approx(20.0).epsilon(1e-9));
	ok(*l, json{ { "do", "wait" }, { "seconds", 3600 } });
	for (const std::string id : { "water", "acid", "base" }) {
		const lab::ItemView v = item(*l, id);
		CAPTURE(id);
		CHECK(grams(v, "quartz") == put); // (none of it dissolved or reacted, to the quantum)
		CHECK(grams(v, "glass") > 0.0); // (its glass wall, the other SiO2 solid, is its own)
		CHECK(v.sediment_ml() == doctest::Approx(20.0 / 2.65).epsilon(1e-6)); // (all of it on its floor: denser than its liquid)
	}
}
