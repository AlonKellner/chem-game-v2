// Liquids frozen in a cold bath on the bench (GAME_SPEC §8 "A substance's phases"; Stage 532,
// docs/TDD_532_PHASE_SIBLINGS.md): the whole of a tube's freezing under the room's damp air, every invariant at every
// step, and what its last films of melt and dew ask of the column and of the steps.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

using nlohmann::json;

void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &x : v.items) {
		if (x.id == id) {
			return x;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}
double grams(const lab::ItemView &v, const std::string &species) {
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == species ? s.g : 0.0;
	}
	return g;
}

// 110 g of crushed ice with 40 g of salt, and a test tube of 8 g of a liquid in it
std::unique_ptr<lab::Lab> in_a_freezing_bath(const std::string &liquid) {
	const json tube = { { "id", "tube" }, { "kind", "vessel" }, { "glassware", "test_tube" }, { "volume_ml", 18 }, { "wall", "glass" }, { "wall_g", 25 }, { "at", { 33, 23 } },
		{ "contents", { { liquid, { { "g", 8 } } } } } };
	const json bath = { { "id", "bath" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 26, 22 } },
		{ "contents", { { "ice", { { "g", 110 }, { "particles", 2000 } } }, { "water", { { "g", 15 } } } } } };
	const json salt = { { "id", "salt" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 22, 23 } },
		{ "contents", { { "sodium_chloride", { { "g", 40 }, { "particles", 1000000 } } } } } };
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", { bath, salt, tube } } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, { { "do", "tip" }, { "from", "salt" }, { "to", "bath" }, { "species", "sodium_chloride" }, { "all", true } });
	ok(*l, { { "do", "stir" }, { "vessel", "bath" }, { "on", true } });
	ok(*l, { { "do", "wait" }, { "seconds", 60 } });
	ok(*l, { { "do", "stand" }, { "item", "tube" }, { "in", "bath" } });
	return l;
}

} // namespace

TEST_CASE("freezing: a tube of cyclohexane in ice and salt freezes solid, its last films of melt and dew no layers of their own (Stage 532)") {
	// (the bench's own invariants, at every step: a failed one refuses the command after it)
	const auto l = in_a_freezing_bath("cyclohexane");
	const int64_t from = l->view().step;
	double plateau = 0.0; // s within half a kelvin of its melting point, some of it solid
	size_t layers = 0;
	for (int k = 0; k < 24; ++k) {
		ok(*l, { { "do", "wait" }, { "seconds", 20 } });
		const lab::LabView v = l->view();
		const lab::ItemView &t = item(v, "tube");
		plateau += grams(t, "solid_cyclohexane") > 0.1 && std::abs(t.celsius - 6.67) < 0.5 ? 20.0 : 0.0;
		layers = std::max(layers, t.layers.size());
	}
	const lab::LabView v = l->view();
	const lab::ItemView &t = item(v, "tube");
	MESSAGE("after 480 s: " << grams(t, "solid_cyclohexane") << " g solid, " << grams(t, "cyclohexane") << " g liquid at " << t.celsius << " C; " << plateau << " s at its melting point; "
							<< (v.step - from) << " steps, " << layers << " layers at most");
	CHECK(grams(t, "solid_cyclohexane") > 7.9);
	CHECK(grams(t, "cyclohexane") < 0.01);
	CHECK(t.celsius < 0.0);
	CHECK(plateau >= 20.0);
	// what its last films cost: 24,000 steps with their two liquids in one sum and a layer of every quantum (1,600 before
	// it froze at all)
	CHECK(v.step - from < 6000);
	CHECK(layers <= 8);
}
