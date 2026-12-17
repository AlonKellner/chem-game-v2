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
	CHECK(v.step - from < 4000);
	CHECK(layers <= 8);
}

TEST_CASE("freezing: what freezes fills the pores it froze in: a tube frozen through stands as tall as its solid, level and one piece, with no jump on the way (Stage 554)") {
	for (const std::string &liquid : { std::string("cyclohexane"), std::string("water") }) {
		const std::string solid = liquid == "water" ? "ice" : "solid_cyclohexane";
		CAPTURE(liquid);
		const auto l = in_a_freezing_bath(liquid);
		double was = 0.0, most = 0.0, share = 0.0, highest = 0.0, lowest = 1.0;
		bool first = true;
		for (int k = 0; k < (liquid == "water" ? 1200 : 480); ++k) {
			ok(*l, { { "do", "wait" }, { "seconds", 1 } });
			const lab::LabView v = l->view();
			const lab::ItemView &t = item(v, "tube");
			const double bed = t.solid_ml / t.bed_share;
			if (!first && share > 0.5) { // (the first of a supercooled water's ice comes at once)
				most = std::max(most, std::abs(bed - was) / t.condensed_ml);
			}
			highest = std::max(highest, t.condensed_ml);
			if (share > 0.5) {
				lowest = std::min(lowest, t.bed_share - share); // (it fills)
			}
			first = false;
			was = bed;
			share = t.bed_share;
			if (k % 60 == 0) {
				MESSAGE(liquid << " " << k << " s: " << t.solid_ml << " mL solid of " << t.condensed_ml << ", share " << t.bed_share << ", bed " << bed << " mL, " << t.celsius << " C, off " << t.off_ml);
			}
		}
		const lab::LabView v = l->view();
		const lab::ItemView &t = item(v, "tube");
		MESSAGE(liquid << ": " << grams(t, solid) << " g solid, bed " << t.solid_ml / t.bed_share << " mL of " << t.condensed_ml << ", the most in a second " << most);
		MESSAGE("its most condensed " << highest << " mL, its share's least step " << lowest);
		CHECK(t.bed_share > 0.95); // (cyclohexane shrinks by a twentieth as it freezes: the gaps that leaves stay in it)
		CHECK(lowest > -0.001);
		CHECK(most < 0.1);
		CHECK(t.solid_ml / t.bed_share <= highest * (1.0 + 1e-4)); // (the room's frost on it lies as a heap)
		CHECK(t.block);
		CHECK(t.solid_ml / t.bed_share == doctest::Approx(t.condensed_ml).epsilon(0.04));
	}
}

TEST_CASE("freezing: frozen in place it pours nothing, however far it is tipped; saved and loaded it goes on as it would have (Stage 554)") {
	const auto l = in_a_freezing_bath("cyclohexane");
	std::string why;
	// half frozen: saved, and both gone on with
	double share = 0.0;
	for (int k = 0; k < 480 && !(share > 0.55); ++k) {
		ok(*l, { { "do", "wait" }, { "seconds", 1 } });
		share = item(l->view(), "tube").bed_share;
	}
	REQUIRE(share > 0.55);
	const auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(l->digest() == again->digest());
	ok(*l, { { "do", "wait" }, { "seconds", 20 } });
	ok(*again, { { "do", "wait" }, { "seconds", 20 } });
	CHECK(l->digest() == again->digest());
	CHECK(item(again->view(), "tube").bed_share == item(l->view(), "tube").bed_share);
	// frozen through, and held over a beaker at the full tilt
	ok(*l, { { "do", "wait" }, { "seconds", 420 } });
	REQUIRE(item(l->view(), "tube").block);
	const double solid = grams(item(l->view(), "tube"), "solid_cyclohexane");
	ok(*l, { { "do", "place" }, { "item", "tube" }, { "at", { 40, 23 } } });
	ok(*l, { { "do", "hold" }, { "item", "tube" }, { "over", "salt" } });
	ok(*l, { { "do", "pour" }, { "from", "tube" }, { "rate", 1.0 } });
	REQUIRE(l->advance(60 * 3, why));
	CHECK(grams(item(l->view(), "salt"), "solid_cyclohexane") == 0.0);
	CHECK(grams(item(l->view(), "tube"), "solid_cyclohexane") == doctest::Approx(solid).epsilon(0.05)); // (it melts a little, in the room)
	CHECK_FALSE(l->failed());
}
